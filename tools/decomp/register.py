"""Register a recovered source file: the one place that edits the shared lists.

    python -B tools/decomp/register.py UNIT.toml...

UNIT.toml names the file and describes each entry it defines:

    source = "src/game_voices.cpp"
    unit = "voices"
    documentation = "docs/reference/audio.md"
    [labels]
    sound_channel_is_idle = "Channel idle"
    [notes]                                  # optional
    sound_channel_start_sample = "80042934 onwards is an uncalled variant"

A function takes its name from [unrecovered] in rom-symbols.toml. Name it there
for what it does and regenerate the build inputs before using this.

Removes the drafts and their verdicts, then updates decompilation.toml,
src/native_functions.h and WDC_ORACLE_SOURCES. Run the oracle on the file
first (tools/decomp/unit.py), and regenerate the build inputs afterwards.
"""
from __future__ import annotations

import json
import re
import sys
import tomllib
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from drafts import DRAFTS, ENTRY, RECORD, definitions  # noqa: E402
from unit import lint  # noqa: E402

REGISTRY, NATIVE, CMAKE = ROOT / "decompilation.toml", ROOT / "src/native_functions.h", ROOT / "CMakeLists.txt"
VERIFICATION = "automatic ROM differential oracle (wdc_rom_oracle)"


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def write(path: Path, text: str) -> None:
    path.write_text(text, encoding="utf-8", newline="\n")


@cache
def addresses() -> dict[str, int]:
    section = tomllib.loads(read(ROOT / "worlddriverchampionship.syms.toml"))["section"][0]
    return {entry["name"]: entry["vram"] for entry in section["functions"]}


def load(path: Path) -> dict:
    unit = tomllib.loads(read(path))
    source = ROOT / unit["source"]
    defined, labels = set(definitions(source)), unit["labels"]
    problems = lint(source)
    known = {entry["symbol"] for entry in tomllib.loads(read(REGISTRY))["replacement"]}
    # A unit may add functions to a source whose others are registered.
    defined -= known - set(labels)
    if defined != set(labels):
        problems.append(f"{path}: labels and {unit['source']} differ: {', '.join(sorted(defined ^ set(labels)))}")
    if stray := set(unit.get("notes", {})) - defined:
        problems.append(f"{path}: notes for {', '.join(sorted(stray))}")
    if both := defined & known:
        problems.append(f"{path}: already registered: {', '.join(sorted(both))}")
    if not (ROOT / unit["documentation"]).is_file():
        problems.append(f"{path}: no {unit['documentation']}")
    problems += [f"{path}: {symbol} is not in the symbol table" for symbol in defined
                 if symbol not in addresses()]
    if problems:
        raise SystemExit("\n".join(problems))
    return unit


def remove_drafts(symbols: set[str]) -> None:
    for source in sorted(DRAFTS.glob("*.cpp")):
        text = read(source)
        kept = re.sub(r"\n{3,}", "\n\n", ENTRY.sub(lambda match: "" if match[1] in symbols else match[0], text))
        if not ENTRY.search(kept):
            source.unlink()
        elif kept != text:
            write(source, kept.rstrip("\n") + "\n")
    record = DRAFTS / RECORD.name
    write(record, "".join(line for line in read(record).splitlines(True) if line.split()[0] not in symbols))


def register(unit: dict) -> int:
    symbols = set(unit["labels"])
    entries = ""
    for symbol in sorted(symbols, key=addresses().get):
        fields = {"symbol": symbol, "address": addresses()[symbol], "label": unit["labels"][symbol], "unit": unit["unit"], "status": "behavioral",
                  "source": unit["source"], "documentation": unit["documentation"], "verification": VERIFICATION}
        if note := unit.get("notes", {}).get(symbol):
            fields["notes"] = note
        entries += "\n[[replacement]]\n" + "".join(
            f"{key} = {f'0x{value:08X}' if key == 'address' else json.dumps(value, ensure_ascii=False)}\n" for key, value in fields.items())
    # Entries stay in address order, after the two the player registers by hand.
    first = ("scene_setup_depth_buckets", "camera_setup_projection")
    head, *blocks = re.split(r"^(?=\[\[replacement\]\]\n)", read(REGISTRY).rstrip("\n") + "\n" + entries, flags=re.M)
    def position(block: str) -> tuple[bool, int]:
        symbol = re.search(r'^symbol = "(\w+)"', block, re.M)[1]
        return symbol not in first, addresses()[symbol]
    blocks.sort(key=position)
    write(REGISTRY, head + "\n".join(block.rstrip("\n") + "\n" for block in blocks))

    text = read(NATIVE)
    names = set(re.findall(r"X\(0x[0-9A-F]{8}, (\w+)\)", text)) | symbols
    rows = list(re.finditer(r"^    X\(0x.*\n", text, re.M))
    head, tail = text[:rows[0].start()], text[rows[-1].end():]
    write(NATIVE, head + " \\\n".join(f"    X({addresses()[name]:#010X}, {name})".replace("0X", "0x") for name in sorted(names, key=addresses().get)) + "\n" + tail)

    def add(match: re.Match) -> str:
        line, lines = "set(WDC_ORACLE_SOURCES", []
        for source in sorted({*match[1].split(), unit["source"]}):
            if len(line) + 1 + len(source) > 110:
                lines.append(line)
                line = "   "
            line += " " + source
        return "\n".join([*lines, line + ")"])
    write(CMAKE, re.sub(r"set\(WDC_ORACLE_SOURCES ([^)]*)\)", add, read(CMAKE), count=1))
    remove_drafts(symbols)
    return len(symbols)


def main() -> int:
    units = [load(Path(item)) for item in sys.argv[1:]]
    for unit in units:
        print(f"{unit['source']}: {register(unit)} functions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
