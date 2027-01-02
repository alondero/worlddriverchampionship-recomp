# Making mods

A mod is a folder in `mods` in your [data folder](configuration.md), with a `mod.json`
that names what it has:

```text
mods/
  my-mod/
    mod.json
    car.glb
    textures/rt64.json ...
```

| In `provides` | What it does | Shows with |
| --- | --- | --- |
| `cars` | Replaces a car with a 3D model | The [modern renderer](configuration.md#renderer) |
| `props` | Replaces trees, signs and other things beside a track | The [modern renderer](configuration.md#renderer) |
| `liveries` | Another picture on a model of a mod | The [modern renderer](configuration.md#renderer) |
| `textures` | [Texture packs](configuration.md#texture-packs) | Texture packs on |
| `audio` | [Sound packs](configuration.md#sound) | Modern sound |
| `tunings` | Car setups to choose in the Garage | Always |
| `camera`, `hud` | View settings, used when the player presses **Use its view** | Always |

The **Mods** page says so when models do not show with the settings in use. A mod never
changes a race by itself: a car keeps its own size, weight and grip, so times and ghosts stay valid. A setup counts like one of
the player's own.

## Start

The tool needs Python 3.11 or newer and nothing else. Run it in a copy of this repository:

```text
python tools/mod_sdk.py new DATA/mods/my-mod --author "Your name"
python tools/mod_sdk.py validate DATA/mods/my-mod
python tools/mod_sdk.py make-test-car DATA/mods/test-car --car 3
```

`validate` says what the game would refuse or leave out, and what is likely a mistake.
`make-test-car` makes a complete race car, as an example of the names and materials below.
Open its `car.glb` in Blender to look around.

In the game, **Mods > Look for changes** reads your files again.

## mod.json

```json
{
  "schema": 1,
  "id": "my-mod",
  "name": "My mod",
  "version": "1.0.0",
  "author": "Me",
  "description": "What it does, for the player.",
  "game": ">=1.0",
  "dependencies": {"other-mod": ">=1.2 <2"},
  "conflicts": {"old-mod": "*"},
  "provides": {
    "cars": {"3": "car.glb"},
    "props": {
      "1": {
        "shape-8744468e": "palm.glb",
        "45.4": {"model": "sign.glb", "turn": 90},
        "object-0": "boat.glb"
      }
    },
    "liveries": [{"car": 3, "paint": 0, "image": "red.png"}],
    "textures": ["textures"],
    "audio": ["sounds"],
    "tunings": [{"name": "Wet", "car": 3, "setup": {"rear_downforce": 20, "ride_height": 10}}],
    "camera": {"fov_offset": 5},
    "hud": {"hud_style": 1}
  }
}
```

`schema`, `id`, `name` and `version` are needed. An `id` has small letters, digits, `-`, `_` and
`.`. Versions have up to three numbers. A range is one or more of `>=1.2`, `<2`, `1.0.3` and
`*`, and all of them have to hold; `game` is for the version of this port.

File names are inside the mod, with `/` between folders. The game refuses names that lead out of it,
and links.

The keys of a `setup` are those of `car-setups.json`, and those of `camera` and `hud` are in
`graphics.json`. `validate` knows their limits. A setup without a `car` is for every car.

## Order

Where two mods change the same thing, the upper one in the list wins. A mod always wins over
those that it depends on. The player's own texture packs and sound pack win over all mods.
The game keeps the order and the switches in `mods/mods.json`.

If a model cannot be loaded, the game uses that of the next mod, or its own, and the page says why.

## Models

Models are glTF 2.0: a `.glb`, or a `.gltf` with its files beside it. Export in metres.

- The car looks along **+z**, **+y** is up and **+x** is its left. In Blender, let it look along
  -Y and export with **+Y up**.
- The ground is at y = 0. The game moves the whole car so that the middle of its four wheels is
  where the original's is. `list-cars` shows the size of each car and where its axles are; keep
  close to it, as the car still collides with its original size.
- Triangles with normals. Without tangents the game works them out. Draco and meshopt compression,
  animations and skins are not supported.

### Parts of a car

The names of nodes tell the game what moves and what shines. Capitals do not count. A node with
another name belongs to the one above it, and at the top to the body.

| Node | What it is |
| --- | --- |
| `body` | Everything that stands still |
| `wheel_fl`, `wheel_fr`, `wheel_rl`, `wheel_rr` | Front left to rear right, turning around the sides' axis. Put the origin in the middle of the wheel. Include the brake disc |
| `caliper_fl` to `caliper_rr` | They steer with the wheel and do not roll. The same origin as the wheel |
| `headlight_l`, `headlight_r` | Shine when the lights are on |
| `taillight_l`, `taillight_r` | Shine brighter when braking |
| `cockpit_interior` | What the driver sees inside. With it and a `steering_wheel` the first camera looks from the driver's seat, 0.5 m behind the steering wheel and 0.26 m above its middle |
| `steering_wheel` | Turns around its own z axis, seven times as far as the front wheels. Put the origin in its middle |

All of them may be missing. Without the four wheels nothing turns, and the car is not moved to its place:
its origin then has to be that of the original.

### Materials

The usual metallic and roughness material, with these extensions: `KHR_materials_clearcoat`,
`KHR_materials_transmission`, `KHR_materials_emissive_strength`, `KHR_texture_transform` and
`KHR_mesh_quantization`. Others are left out, and the page says so.

- Pictures are PNG or JPEG. Base color and emissive are sRGB. Metallic (blue), roughness (green),
  occlusion (red) and normals are linear. Normal maps have +y up, as glTF says.
- All maps of a material use the same texture coordinates and the same transform.
- Car paint: a clearcoat of 1 with a roughness near 0.03, over a base with a roughness of 0.3 to 0.5.
- Glass: alpha mode blend with a dark color, and transmission.
- Call the paint's material `livery` to let `liveries` change its base color picture. Without
  `paint`, a livery is for every color of the car.

### Limits

| | Most |
| --- | --- |
| File with all that it names | 1 GiB |
| Vertices, triangles | 4 million, 8 million |
| Nodes, pictures | 8192, 256 |
| A picture | 8192 x 8192 |

Pictures wider or higher than 4096 are made smaller. Races have up to eight cars, so 50,000 to 300,000 triangles for a car are sensible.

## Numbers of cars and props

`python tools/mod_sdk.py list-cars` shows the cars, 0 to 34. A class or year of a car is a number of its own.

`python tools/mod_sdk.py list-props hawaii` shows what stands beside a track, read from your own copy of
the game. There are three kinds of names:

- `shape-...` is a model wherever it stands on that track, such as every palm of one kind.
- `45.4` is one place: section 45, number 4. It wins over a shape.
- `object-0` is one of the things that move, such as a boat.

`--json` adds where each one is. Tracks are 0 Les Gets, 1 Hawaii, 2 Las Vegas, 3 New Zealand, 4 Lisbon,
5 Rome, 6 Sydney, 7 Zurich, 8 Kyoto and 9 Black Forest.

The original's props are flat and always turn to the camera. A model does not, so say how it stands:
`turn` is in degrees to the left, seen from above, and `"turn": "vary"` gives each one its own turn, which
suits trees. `scale` makes it larger or smaller. The origin of the model is where the original stands.

## Code mods

The runtime's experimental `.nrm` mods are in the same folder. They are not on the page. At the
start of a game the runtime looks at every folder there and prints `Error opening mod` for those of this
page. That is harmless.
