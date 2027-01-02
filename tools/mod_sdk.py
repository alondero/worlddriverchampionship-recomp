"""Make and check mods for the player. docs/modding.md is the guide.

  new FOLDER           an empty mod with a mod.json to fill in
  validate FOLDER...   what the game would refuse or leave out, and why
  list-cars            the cars' numbers, sizes and hubs
  list-props TRACK     a track's props, to name in "props"
  make-test-car FOLDER a mod with a race car made by this tool

Sizes and props are read from your own copy of the game; nothing of it is written.
"""
from __future__ import annotations

import argparse
import base64
import json
import math
from pathlib import Path
import re
import struct
import sys
import urllib.parse
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "rom")]  # also when imported as tools.*

CARS, TRACKS = 35, 13
TRACK_NAMES = ["Les Gets", "Hawaii", "Las Vegas", "New Zealand", "Lisbon", "Rome", "Sydney", "Zurich", "Kyoto", "Black Forest", "Oval", "Win 1", "Win 2"]
WHEELS = ("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")
PARTS = ("body", *WHEELS, "caliper_fl", "caliper_fr", "caliper_rl", "caliper_rr", "headlight_l", "headlight_r", "taillight_l", "taillight_r", "cockpit_interior", "steering_wheel")
# The same limits as src/mod_manager.cpp, src/game_tuning.cpp and src/asset_mesh_loader.h; tests/test_mod_sdk.py compares them.
CAMERA = {"fov_offset": (-15, 25), "speed_fov": (0, 100), "chase_distance": (60, 160), "chase_height": (-60, 150), "chase_pitch": (-10, 10),
          "chase_stiffness": (50, 300), "camera_sway": (0, 100), "camera_shake": (0, 100), "mirror": (0, 1), "mirror_size": (0, 2), "mirror_fov": (-10, 30)}
HUD = {"hud_style": (0, 1), "hud_radar": (0, 1), "hud_delta": (0, 1), "hud_telemetry_bars": (0, 1), "hud": (0, 2)}
SETUP = {"front_spring": (-30, 40), "rear_spring": (-30, 40), "front_damper": (-30, 40), "rear_damper": (-30, 40), "ride_height": (-30, 30), "front_downforce": (-25, 40), "rear_downforce": (-25, 40), "final_drive": (-20, 25), "brake_balance": (-25, 25), "brake_pressure": (-30, 30), "steering_lock": (-20, 25),
         **{f"gear_{i}": (-10, 10) for i in range(1, 8)}}
EXTENSIONS = ("KHR_mesh_quantization", "KHR_texture_transform", "KHR_materials_clearcoat", "KHR_materials_emissive_strength", "KHR_materials_transmission")
MOST_VERTICES, MOST_INDICES, MOST_PIXELS, MOST_IMAGES, MOST_NODES = 4_000_000, 24_000_000, 8192, 256, 8192
MANY_TRIANGLES = 400_000  # eight cars of this may be too much for a small graphics card


class Wrong(Exception):
    """Something that makes the game refuse a file."""


# glTF
SIZES = {5120: ("b", 1), 5121: ("B", 1), 5122: ("h", 2), 5123: ("H", 2), 5125: ("I", 4), 5126: ("f", 4)}
WIDTHS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT2": 4, "MAT3": 9, "MAT4": 16}


def beside(folder: Path, name: str) -> Path:
    """A file of a mod: below the folder, and not through a link."""
    steps = name.replace("\\", "/").split("/")
    if not name or name.startswith(("/", "\\")) or ":" in name or "\0" in name or ".." in steps:
        raise Wrong(f"{name} is outside the folder")
    path = folder
    for step in steps:
        path = path / step
        if path.is_symlink(): raise Wrong(f"{name} is a link, which the game does not follow")
    if not path.resolve().is_relative_to(folder.resolve()): raise Wrong(f"{name} is outside the folder")
    return path


def image_size(data: bytes) -> tuple[int, int] | None:
    if data.startswith(b"\x89PNG\r\n\x1a\n") and len(data) >= 24: return struct.unpack_from(">II", data, 16)
    if not data.startswith(b"\xff\xd8"): return None
    at = 2
    while at + 9 < len(data) and data[at] == 0xFF:
        kind = data[at + 1]
        if kind in (0xC0, 0xC1, 0xC2): return struct.unpack_from(">HH", data, at + 5)[::-1]
        at += 2 + struct.unpack_from(">H", data, at + 2)[0]
    return None


class Gltf:
    """What is needed to tell a modder about a model."""

    def __init__(self, path: Path):
        self.path, self.notes = path, []
        try:
            data = path.read_bytes()
        except OSError as error:
            raise Wrong(f"it cannot be read: {error.strerror}") from None
        self.chunk = b""
        try:
            if data[:4] == b"glTF":
                version, length = struct.unpack_from("<II", data, 4)
                if version != 2: raise Wrong("it is not glTF 2.0")
                if length > len(data): raise Wrong("it is cut off")
                at, text = 12, None
                while at + 8 <= length:
                    size, kind = struct.unpack_from("<I4s", data, at)
                    body = data[at + 8:at + 8 + size]
                    if len(body) != size: raise Wrong("it is cut off")
                    if kind == b"JSON" and text is None: text = body
                    elif kind == b"BIN\0" and not self.chunk: self.chunk = body
                    at += 8 + size
                data = text or b""
            self.root = json.loads(data.decode("utf-8-sig"))
        except (ValueError, struct.error) as error:
            raise Wrong("it is not a glTF file, or it is damaged") from error
        try:
            self.examine()
        except (KeyError, IndexError, TypeError, AttributeError, ValueError, struct.error) as error:
            raise Wrong(f"it is damaged ({type(error).__name__}: {error})") from error

    def all(self, name): return self.root.get(name, [])

    def fetch(self, uri: str) -> bytes:
        if uri.startswith("data:"): return base64.b64decode(uri.split(",", 1)[1])
        name = urllib.parse.unquote(uri)
        file = beside(self.path.parent, name)
        if not file.is_file(): raise Wrong(f"{name} is missing")
        return file.read_bytes()

    def part(self, list_name: str, index: int):
        if index < 0: raise IndexError(f"{list_name} {index}")
        return self.all(list_name)[index]

    def view(self, index: int) -> bytes:
        view = self.part("bufferViews", index)
        start, size = view.get("byteOffset", 0), view["byteLength"]
        data = self.buffers[view["buffer"]]
        if start < 0 or size < 0 or start + size > len(data): raise Wrong("it points past the end of its data")
        return data[start:start + size]

    def accessor(self, index: int) -> tuple[str, int, int, memoryview, int]:
        """(number format, width, count, bytes, stride), checked against the data."""
        entry = self.part("accessors", index)
        code, size = SIZES[entry["componentType"]]
        width, count = WIDTHS[entry["type"]], entry["count"]
        if "bufferView" not in entry: return code, width, count, memoryview(bytes(size * width * count)), size * width
        stride = self.part("bufferViews", entry["bufferView"]).get("byteStride") or size * width
        start = entry.get("byteOffset", 0)
        data = memoryview(self.view(entry["bufferView"]))[max(start, 0):]
        if start < 0 or count < 1 or (count - 1) * stride + size * width > len(data): raise Wrong("it points past the end of its data")
        return code, width, count, data, stride

    def examine(self):
        root = self.root
        if not str(root["asset"]["version"]).startswith("2."): raise Wrong("it is not glTF 2.0")
        for name in root.get("extensionsRequired", []):
            if "draco" in name or "meshopt" in name: raise Wrong("it is compressed. Export it again without compression")
            if "texture_" in name and name != "KHR_texture_transform": raise Wrong("its pictures have to be PNG or JPEG")
            if name not in EXTENSIONS: raise Wrong(f"it needs {name}, which the game does not have")
        self.buffers = [self.fetch(b["uri"]) if "uri" in b else self.chunk for b in self.all("buffers")]
        for data, buffer in zip(self.buffers, self.all("buffers")):
            if buffer["byteLength"] > len(data): raise Wrong("it is cut off: its data is shorter than it says")
        if len(self.all("images")) > MOST_IMAGES: raise Wrong("it has too many pictures")
        for number, entry in enumerate(self.all("images")):
            name = entry.get("name") or entry.get("uri", "")[:60] or str(number)
            size = image_size(self.fetch(entry["uri"]) if "uri" in entry else self.view(entry["bufferView"]))
            if not size: raise Wrong(f"its picture {name} is not a PNG or JPEG")
            if max(size) > MOST_PIXELS: raise Wrong(f"its picture {name} is larger than {MOST_PIXELS} pixels")
        for material in self.all("materials"):
            for name in material.get("extensions", {}):
                if name not in EXTENSIONS: self.notes.append(f"material {material.get('name', '?')}: {name} is left out")
        self.walk()

    def walk(self):
        """Nodes of the scene with their place, what they draw and how large it is."""
        nodes = self.all("nodes")
        if len(nodes) > MOST_NODES: raise Wrong("it has too many nodes")
        scenes = self.all("scenes")
        children = {c for node in nodes for c in node.get("children", [])}
        starts = scenes[self.root.get("scene", 0)].get("nodes", []) if scenes else [i for i in range(len(nodes)) if i not in children]
        self.nodes, self.low, self.high = [], [math.inf] * 3, [-math.inf] * 3
        self.vertices = self.triangles = self.untextured = 0
        stored: dict[int, int] = {}
        seen, waiting = set(), [(i, IDENTITY, None) for i in reversed(starts)]
        while waiting:
            index, above, part = waiting.pop()
            if index in seen: raise Wrong("a node of it is in two places")
            seen.add(index)
            node = self.part("nodes", index)
            world = multiply(above, matrix_of(node))
            own = node.get("name", "").lower()
            part = own if own in PARTS else part or "body"
            low, high = [math.inf] * 3, [-math.inf] * 3
            if "mesh" in node:
                for primitive in self.part("meshes", node["mesh"])["primitives"]: self.draw(primitive, world, low, high, stored)
            for axis in range(3): self.low[axis], self.high[axis] = min(self.low[axis], low[axis]), max(self.high[axis], high[axis])
            self.nodes.append((own, part, [row[3] for row in world[:3]], low, high))
            waiting += [(child, world, part) for child in reversed(node.get("children", []))]
        self.vertices = sum(stored.values())
        if not self.triangles: raise Wrong("it has nothing to draw")
        if self.vertices > MOST_VERTICES: raise Wrong("it has too many vertices")
        if self.triangles * 3 > MOST_INDICES: raise Wrong("it has too many triangles")
        if self.all("animations"): self.notes.append("its animations are left out")
        if self.all("skins"): self.notes.append("its skins are left out: the mesh stands as it was made")

    def draw(self, primitive, world, low, high, stored):
        if primitive.get("mode", 4) not in (4, 5, 6):
            self.notes.append("its points and lines are left out")
            return
        place = primitive["attributes"]["POSITION"]
        code, width, count, data, stride = self.accessor(place)
        if width != 3: raise Wrong("its POSITION values have a wrong type")
        for name in ("NORMAL", "TANGENT", "TEXCOORD_0", "COLOR_0"):
            if name in primitive["attributes"] and self.accessor(primitive["attributes"][name])[2] < count: raise Wrong(f"its {name} values are fewer than its vertices")
        corners = count
        if "indices" in primitive:
            index_code, _, corners, indices, index_stride = self.accessor(primitive["indices"])
            size = struct.calcsize(index_code)
            values = struct.unpack_from(f"<{corners}{index_code}", indices) if index_stride == size else [struct.unpack_from("<" + index_code, indices, i * index_stride)[0] for i in range(corners)]
            if max(values) >= count: raise Wrong("it has a triangle with a corner that it does not have")
        self.triangles += corners // 3 if primitive.get("mode", 4) == 4 else max(corners - 2, 0)
        stored[place] = count
        entry = self.part("accessors", place)
        if "min" in entry and "max" in entry:
            box = [(x, y, z) for x in (entry["min"][0], entry["max"][0]) for y in (entry["min"][1], entry["max"][1]) for z in (entry["min"][2], entry["max"][2])]
        else:
            box = [struct.unpack_from("<3" + code, data, i * stride) for i in range(count)]
        for point in box:
            for axis in range(3):
                value = sum(world[axis][i] * point[i] for i in range(3)) + world[axis][3]
                low[axis], high[axis] = min(low[axis], value), max(high[axis], value)


IDENTITY = [[float(i == j) for j in range(4)] for i in range(4)]


def multiply(a, b): return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def matrix_of(node):
    if "matrix" in node: return [[node["matrix"][j * 4 + i] for j in range(4)] for i in range(4)]
    x, y, z, w = node.get("rotation", (0, 0, 0, 1))
    length = math.sqrt(x * x + y * y + z * z + w * w)
    if length < 1e-6: raise Wrong("it has a wrong rotation")
    x, y, z, w = x / length, y / length, z / length, w / length
    turn = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
            [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    scale, move = node.get("scale", (1, 1, 1)), node.get("translation", (0, 0, 0))
    return [[*(turn[i][j] * scale[j] for j in range(3)), move[i]] for i in range(3)] + [[0.0, 0.0, 0.0, 1.0]]


def car_warnings(model: Gltf) -> list[str]:
    """What is likely a mistake in a car, although the game takes it."""
    places = {}
    for own, part, place, low, high in model.nodes:
        if own in PARTS: places.setdefault(own, (place, low, high))
    warnings = []
    missing = [name for name in WHEELS if name not in places]
    if missing: warnings.append(f"no node {', '.join(missing)}: its wheels will not turn, and it is not moved to the place of the game's wheels")
    else:
        (fl, *_), (fr, *_), (rl, *_), (rr, *_) = (places[name] for name in WHEELS)
        base, track = (fl[2] + fr[2] - rl[2] - rr[2]) / 2, (fl[0] - fr[0] + rl[0] - rr[0]) / 2
        if base < 0: warnings.append("its front wheels are behind the rear ones: in glTF a car looks along +z")
        elif track < 0: warnings.append("its left wheels are on the right: in glTF, +x is the left of a car that looks along +z")
        elif not 1.8 < base < 3.6: warnings.append(f"its axles are {base:.2f} m apart, the game's 2.2 to 2.7 m: is it in metres?")
        for name in WHEELS:
            place, low, high = places[name]
            if low[0] < high[0] and max(abs((low[a] + high[a]) / 2 - place[a]) for a in (1, 2)) > 0.03:
                warnings.append(f"the origin of {name} is not in the middle of the wheel, so it will wobble")
    for name in PARTS[9:]:
        if name not in places: warnings.append(f"no node {name}" + (": the cockpit view has nothing to show inside" if name == "cockpit_interior" else ""))
    if model.triangles > MANY_TRIANGLES: warnings.append(f"{model.triangles:,} triangles are many for a race with eight cars")
    return warnings


# mod.json
def parse_version(text: str) -> bool: return bool(re.fullmatch(r"\d{1,6}(\.\d{1,6}){0,2}", re.split(r"[-+]", text, maxsplit=1)[0], re.ASCII))


def parse_range(text: str) -> bool:
    parts = text.split()
    return bool(parts) and all(part == "*" or parse_version(re.sub(r"^(>=|<=|>|<|=)", "", part)) for part in parts)


def good_id(text) -> bool: return isinstance(text, str) and bool(re.fullmatch(r"[a-z0-9_-][a-z0-9._-]{0,63}", text, re.ASCII))


class Report:
    """What `validate` finds. An error makes the game refuse the mod, or the model."""

    def __init__(self, folder: Path):
        self.folder, self.errors, self.warnings, self.facts = folder, [], [], []
        self.models: dict[Path, Gltf | None] = {}

    def number(self, value, what, low, high, whole=False):
        if not isinstance(value, (int, float)) or not low <= value <= high or (whole and value != int(value)):
            self.errors.append(f"{what} has to be {'a whole number ' if whole else ''}from {low} to {high}")

    def table(self, value, what, kind=dict):
        if isinstance(value, kind): return value
        self.errors.append(f"{what} has to be {'an object' if kind is dict else 'a list'}")
        return kind()

    def file(self, name, what, endings, folder=False) -> Path | None:
        try:
            if not isinstance(name, str): raise Wrong("it is not a file name")
            path = beside(self.folder, name)
            if not path.exists(): raise Wrong(f"there is no {name}")
            if not (folder and path.is_dir()) and not (path.is_file() and path.suffix.lower() in endings):
                raise Wrong(f"{name} is not " + ("a folder" + (f" or a {' or '.join(endings)} file" if endings else "") if folder else f"a {' or '.join(endings)} file"))
            return path
        except Wrong as problem:
            self.errors.append(f"{what}: {problem}")
            return None

    def model(self, name, what) -> Gltf | None:
        path = self.file(name, what, (".glb", ".gltf"))
        if not path: return None
        if path not in self.models:
            self.models[path] = None
            try:
                model = self.models[path] = Gltf(path)
                size = [b - a for a, b in zip(model.low, model.high)]
                self.facts.append(f"{name}: {model.triangles:,} triangles, {model.vertices:,} vertices, {len(model.all('materials'))} materials, "
                                  f"{size[0]:.2f} m wide, {size[1]:.2f} m high, {size[2]:.2f} m long")
                self.warnings += [f"{name}: {note}" for note in dict.fromkeys(model.notes)]
            except Wrong as problem:
                self.errors.append(f"{name}: {problem}")
        return self.models[path]

    def read(self):
        try:
            data = json.loads((self.folder / "mod.json").read_text(encoding="utf-8"))
        except OSError:
            return self.errors.append("there is no mod.json")
        except ValueError as error:
            return self.errors.append(f"mod.json is not JSON: {error}")
        if not isinstance(data, dict): return self.errors.append("mod.json has to be an object")
        if type(data.get("schema")) is not int or data["schema"] != 1: self.errors.append('"schema" has to be 1')
        if not good_id(data.get("id")): self.errors.append('"id" needs 1 to 64 small letters, digits, "-", "_" and ".", and no "." in front')
        for key, most in (("name", 80), ("version", 40), ("author", 120), ("description", 2000), ("game", 80)):
            if key not in data and key in ("author", "description", "game"): continue
            if not isinstance(data.get(key), str) or (not data[key] and key in ("name", "version")): self.errors.append(f'"{key}" has to be a text')
            elif len(data[key].encode()) > most: self.warnings.append(f'"{key}" is cut off after {most} bytes')
        if isinstance(data.get("version"), str) and not parse_version(data["version"]): self.errors.append('"version" has to be like 1.0.2')
        if isinstance(data.get("game"), str) and data["game"] and not parse_range(data["game"]): self.errors.append('"game" has to be like ">=1.2 <2"')
        for key in ("dependencies", "conflicts"):
            for other, text in self.table(data.get(key, {}), f'"{key}"').items():
                if not good_id(other) or not isinstance(text, str) or not parse_range(text): self.errors.append(f'"{key}" has a wrong entry: {other}')
        for key in data.keys() - {"schema", "id", "name", "version", "author", "description", "game", "dependencies", "conflicts", "provides", "$schema"}:
            self.warnings.append(f'"{key}" means nothing to the game')
        provides = self.table(data.get("provides", {}), '"provides"')
        if not provides: self.warnings.append('"provides" is empty, so the mod changes nothing')
        readers = {"cars": self.cars, "props": self.props, "textures": self.textures, "audio": self.audio, "liveries": self.liveries, "tunings": self.tunings,
                   "camera": lambda value: self.theme(value, "camera", CAMERA), "hud": lambda value: self.theme(value, "hud", HUD)}
        for kind, value in provides.items():
            if kind in readers: readers[kind](value)
            else: self.warnings.append(f'the game has no use for "{kind}"')

    def cars(self, value):
        for number, name in self.table(value, '"cars"').items():
            if not number.isdecimal() or int(number) >= CARS: self.errors.append(f"there is no car {number}: list-cars shows them")
        for name in dict.fromkeys(name for name in value.values() if isinstance(name, str)) if isinstance(value, dict) else ():
            model = self.model(name, "cars")
            if model: self.warnings += [f"{name}: {text}" for text in car_warnings(model)]
        if isinstance(value, dict) and any(not isinstance(name, str) for name in value.values()): self.errors.append("cars: it is not a file name")

    def props(self, value):
        for track, props in self.table(value, '"props"').items():
            if not track.isdecimal() or int(track) >= TRACKS: self.errors.append(f"there is no track {track}")
            for name, prop in self.table(props, f"the props of track {track}").items():
                place = re.fullmatch(r"(\d+)\.(\d+)|object-(\d+)|shape-[0-9a-f]{8}", name, re.ASCII)
                if not place or int(place[1] or 0) > 4095 or int(place[2] or 0) > 255 or int(place[3] or 0) > 255: self.errors.append(f"{name} is not a prop: list-props shows them")
                if isinstance(prop, dict):
                    if prop.get("turn") != "vary": self.number(prop.get("turn", 0), f"the turn of {name}", -360, 360)
                    self.number(prop.get("scale", 1), f"the scale of {name}", 0.01, 100)
                    prop = prop.get("model")
                self.model(prop, f"prop {name}")

    def textures(self, value):
        for name in self.table(value, '"textures"', list):
            path = self.file(name, "textures", (".rtz",), True)
            if path and path.is_dir() and not (path / "rt64.json").is_file(): self.errors.append(f"textures: {name} has no rt64.json")

    def audio(self, value):
        for name in self.table(value, '"audio"', list): self.file(name, "audio", (), True)

    def liveries(self, value):
        for entry in self.table(value, '"liveries"', list):
            entry = self.table(entry, "a livery")
            self.number(entry.get("car"), "the car of a livery", 0, CARS - 1, True)
            if "paint" in entry: self.number(entry["paint"], "the paint of a livery", 0, 255, True)
            path = self.file(entry.get("image"), "liveries", (".png", ".jpg", ".jpeg"))
            size = image_size(path.read_bytes()) if path else (1, 1)
            if not size: self.errors.append(f"liveries: {entry['image']} is not a PNG or JPEG")
            elif max(size) > MOST_PIXELS: self.errors.append(f"liveries: {entry['image']} is larger than {MOST_PIXELS} pixels")

    def tunings(self, value):
        for entry in self.table(value, '"tunings"', list):
            entry = self.table(entry, "a tuning")
            if not isinstance(entry.get("name"), str) or not entry["name"]: self.errors.append("a tuning has no name")
            if "car" in entry: self.number(entry["car"], "the car of a tuning", 0, CARS - 1, True)
            if "setup" not in entry: self.errors.append("a tuning has no setup")
            for key, amount in self.table(entry.get("setup", {}), "a setup").items():
                if key in SETUP: self.number(amount, key, *SETUP[key], True)
                else: self.errors.append(f"a setup has an unknown value: {key}")

    def theme(self, value, what, known):
        for key, amount in self.table(value, f'"{what}"').items():
            if key in known: self.number(amount, key, *known[key])
            else: self.warnings.append(f'"{what}" has no option {key}')


def validate(folder: Path) -> Report:
    report = Report(folder)
    report.read()
    return report


# The game's own data
class Rom:
    def __init__(self, path=None):
        import romlib
        import tomllib
        import hashlib
        self.data = romlib.load_rom(path)
        if hashlib.sha256(self.data).hexdigest() != tomllib.loads(romlib.ANALYSIS_TOML.read_text(encoding="utf-8"))["rom"]["sha256"]:
            raise Wrong("this is not the USA version of the game that the port is for")
        self.offset = romlib.vram_to_rom
        header = (ROOT / "src" / "guest_globals.h").read_text(encoding="utf-8")
        self.cars, self.tracks = (self.offset(int(re.search(rf"\b{name}{{(0x[0-9A-Fa-f]+)}}", header)[1], 16)) for name in ("car_model_records", "track_records"))

    def word(self, at, data=None): return struct.unpack_from(">I", self.data if data is None else data, at)[0]

    def unpack(self, at) -> tuple[bytes, int]:
        """A packed file and how long it is packed."""
        packed, size = self.word(at), self.word(at + 4)
        result, at = b"", at + 8
        while len(result) < size:
            at += at & 1
            length = self.word(at)
            result += zlib.decompress(self.data[at + 4:at + 4 + length])
            at += 4 + length
        return result[:size], packed

    def name(self, record) -> str:
        at = self.offset(self.word(record))
        return self.data[at:self.data.index(0, at)].decode("ascii")

    def car(self, number: int) -> dict:
        """Hubs in metres from the car's origin, and the size of the body."""
        record = self.cars + number * 0x80
        data, _ = self.unpack(self.word(record + 0x14))
        low, high = [math.inf] * 3, [-math.inf] * 3
        for part in range(41):
            if part in (23, 24, 29, 30, 31, 32): continue  # shadows and wheels
            points, count = struct.unpack_from(">II", data, self.word(0xF4 + 16 * part, data))
            for i in range(max(count - 5, 0)):  # the last ones are the box around it
                for axis, value in enumerate(struct.unpack_from(">3h", data, points + 6 * i)):
                    low[axis], high[axis] = min(low[axis], value / 256), max(high[axis], value / 256)
        hubs = [[round(v, 3) for v in struct.unpack_from(">3f", data, 0x14 + 12 * i)] for i in range(4)]
        return {"id": number, "name": self.name(record), "length": round(high[0] - low[0], 2), "width": round(high[1] - low[1], 2), "height": round(high[2] - low[2], 2), "hubs": hubs}

    def props(self, track: int) -> list[dict]:
        """What stands beside a track, as in src/mod_manager.h."""
        start = self.word(self.tracks + track * 0x44 + 0x14)
        data, packed = self.unpack(start)
        others = start + packed + (packed & 1)
        result = []
        for section in range(self.word(0x38, data)):
            entry = self.word(0x44, data) + section * 12
            part, _ = self.unpack(others + self.word(entry, data))
            drawn = self.word(entry + 8, data)
            for index in range(part[drawn + 0x1E]):
                placed = self.word(drawn + 0x18, part) + index * 16
                model, *place = struct.unpack_from(">I3i", part, placed)
                points, point_count, polygons, polygon_count = struct.unpack_from(">4I", part, model)
                corners = list(struct.iter_unpack(">3h", part[points:points + 6 * point_count]))
                spans = [(max((c[a] for c in corners), default=0) - min((c[a] for c in corners), default=0)) / 32 for a in range(3)]
                shape = zlib.crc32(part[points:points + 6 * point_count] + part[polygons:polygons + 0x20 * polygon_count])
                result.append({"prop": f"{section}.{index}", "shape": f"shape-{shape:08x}", "place": [round(v / 65536, 1) for v in place],
                               "width": round(max(spans[:2]), 1), "height": round(spans[2], 1), "triangles": polygon_count})
        return result


def car_names() -> list[str]:
    text = (ROOT / "src" / "ui" / "game_names.h").read_text(encoding="utf-8")
    return re.findall(r'"([^"]+)"', text[text.index("car_names{"):text.index("};", text.index("car_names{"))])


# Commands
def write_mod(folder: Path, description: dict):
    try:
        folder.mkdir(parents=True)
    except FileExistsError:
        raise Wrong(f"{folder} is there already") from None
    (folder / "mod.json").write_text(json.dumps(description, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def new(args):
    made = args.id or re.sub(r"[^a-z0-9_-]+", "-", args.folder.name.lower()).strip("-") or "my-mod"
    if not good_id(made): raise Wrong(f"{made} is not a good id")
    write_mod(args.folder, {"schema": 1, "id": made, "name": args.name or args.folder.name, "version": "1.0.0", "author": args.author, "description": "", "provides": {}})
    print(f"Made {args.folder}. Put your files in it, name them under \"provides\" in mod.json, then run validate.")


def run_validate(args):
    failed = False
    for folder in args.folder:
        report = validate(folder)
        failed |= bool(report.errors)
        print(f"{folder}: " + ("the game will not use all of it" if report.errors else "good"))
        for mark, lines in (("  ", report.facts), ("  warning: ", report.warnings), ("  ERROR: ", report.errors)):
            for line in lines: print(mark + line)
    return int(failed)


def list_cars(args):
    try:
        rom = Rom(args.rom)
    except SystemExit:
        if args.rom or args.json: raise
        for number, name in enumerate(car_names()): print(f"{number:3}  {name}")
        print("With your copy of the game (--rom) this also shows sizes.")
        return
    cars = [rom.car(number) for number in range(CARS)]
    if args.json: return print(json.dumps(cars, indent=1))
    print("  #  name                            length  width  height  axles apart  wheels apart (front, rear)")
    for car in cars:
        fl, fr, rl, rr = car["hubs"]
        print(f"{car['id']:3}  {car['name']:30}  {car['length']:5.2f}  {car['width']:5.2f}   {car['height']:5.2f}  {(fl[0] + fr[0] - rl[0] - rr[0]) / 2:11.2f}  {fl[1] - fr[1]:12.2f}, {rl[1] - rr[1]:.2f}")
    print("Metres. The height is that of the body, without the gap to the road. Wheels have a radius of about 0.3.")


def list_props(args):
    track = int(args.track) if args.track.isdecimal() else next((i for i, name in enumerate(TRACK_NAMES) if name.lower() == args.track.lower()), -1)
    if not 0 <= track < TRACKS: raise Wrong("the tracks are " + ", ".join(f"{i} {name}" for i, name in enumerate(TRACK_NAMES)))
    props = Rom(args.rom).props(track)
    if args.json: return print(json.dumps(props, indent=1))
    groups = {}
    for prop in props: groups.setdefault(prop["shape"], []).append(prop)
    print(f"Track {track}, {TRACK_NAMES[track]}: {len(props)} props of {len(groups)} shapes. A shape names all that look alike, a number one of them.")
    for shape, same in sorted(groups.items(), key=lambda entry: -len(entry[1])):
        names = [prop["prop"] for prop in same]
        print(f"{shape}  {len(same):4} x  {same[0]['width']:5.1f} m wide, {same[0]['height']:5.1f} m high  {', '.join(names if args.all else names[:6])}{' ...' if len(names) > 6 and not args.all else ''}")


def make_test_car(args):
    import mod_sdk_car
    cars = args.car or range(CARS)
    write_mod(args.folder, {"schema": 1, "id": "test-car", "name": "Test car", "version": "1.0.0", "author": "tools/mod_sdk.py",
                            "description": "A race car made by the mod tools, to try the renderer and as an example of node names and materials.",
                            "provides": {"cars": {str(car): "car.glb" for car in cars}}})
    (args.folder / "car.glb").write_bytes(mod_sdk_car.car())
    print(f"Made {args.folder}. Copy it to the mods folder of the game.")


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(required=True, metavar="COMMAND")

    def command(name, run, text):
        made = commands.add_parser(name, help=text, description=text)
        made.set_defaults(run=run)
        return made
    made = command("new", new, "make an empty mod")
    made.add_argument("folder", type=Path)
    for option in ("--id", "--name"): made.add_argument(option)
    made.add_argument("--author", default="")
    command("validate", run_validate, "check mods").add_argument("folder", type=Path, nargs="+")
    made = command("list-cars", list_cars, "show the cars' numbers and sizes")
    made.add_argument("--rom")
    made.add_argument("--json", action="store_true")
    made = command("list-props", list_props, "show the props of a track")
    made.add_argument("track", help="its number or name")
    made.add_argument("--rom")
    made.add_argument("--json", action="store_true", help="every prop with its place")
    made.add_argument("--all", action="store_true", help="all numbers of a shape")
    made = command("make-test-car", make_test_car, "make a mod with a race car")
    made.add_argument("folder", type=Path)
    made.add_argument("--car", type=int, choices=range(CARS), action="append", metavar="NUMBER", help="the car that it replaces; may be repeated. All of them without it")
    args = parser.parse_args(argv)
    try:
        return args.run(args) or 0
    except Wrong as problem:
        print(f"error: {problem}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
