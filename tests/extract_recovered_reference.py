"""Translate the original bodies of recovered functions for a differential test.

Two independent references come from the pinned recompiler and the reviewed ROM:
`stock` has no behavioral port edits in these functions, and `frozen` has the hooks each
one carried before recovery (tests/fixtures/recovered_hooks.toml). Calls that
leave the recovered set go to one recorder shared with the native bodies.
"""

import hashlib
import json
import re
import shutil
import struct
import subprocess
import sys
import tomllib
from pathlib import Path

from extract_projection_reference import CALL, declaration, read_functions

ENTRY = re.compile(r"X\((0x[0-9A-F]{8}), (\w+)\)")
BRANCHES = {4, 5, 6, 7, 20, 21, 22, 23}


def recovered(root):
    """Entry name -> address, from the list the player registers.

    Sources that tests/oracle/oracle.cpp verifies need no scenario here: like
    translated callees, they are recorded.
    """
    text = (root / "src" / "native_functions.h").read_text(encoding="utf-8")
    entries = {name: int(address, 0) for address, name in ENTRY.findall(text)}
    if not entries or any(
            name.startswith("func_") and int(name[5:], 16) != address for name, address in entries.items()):
        raise SystemExit("Native entry names must match their USA addresses")
    registry = tomllib.loads((root / "decompilation.toml").read_text(encoding="utf-8"))["replacement"]
    oracle = {entry["symbol"] for entry in registry if "wdc_rom_oracle" in entry["verification"]}
    return {name: address for name, address in entries.items() if name not in oracle}


def branch_target(word, pc):
    op, rt = word >> 26, (word >> 16) & 31
    if op in (2, 3):
        return ((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
    if op in BRANCHES or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)) or (op == 17 and (word >> 21) & 31 == 8):
        return pc + 4 + ((word & 0x7FFF) - (word & 0x8000)) * 4
    return None


def validate_boundaries(rom, analysis, entries, sizes):
    """No code outside a recovered body may enter it below its entry."""
    base = analysis["entrypoint"] - analysis["section_rom"]
    interior = {pc: name for name, start in entries.items() for pc in range(start + 4, start + sizes[name], 4)}
    first, last = analysis["code_rom_start"], analysis["code_rom_end"]
    for index, (word,) in enumerate(struct.iter_unpack(">I", rom[first:last])):
        pc = first + index * 4 + base
        target = branch_target(word, pc)
        owner = interior.get(target)
        if owner and not entries[owner] <= pc < entries[owner] + sizes[owner]:
            raise SystemExit(f"{pc:#x} enters {owner} at {target:#x}")


def translate(root, recompiler, analysis, work, entries, edits):
    config = (root / "worlddriverchampionship.us.toml").read_text(encoding="utf-8")
    ignored = [name for name in tomllib.loads(config)["patches"]["ignored"] if name not in entries]
    settings = {"ignored": ignored, "output_func_path": "functions",
                "symbols_file_path": (root / "worlddriverchampionship.syms.toml").as_posix(),
                "rom_file_path": (root / analysis["filename"]).as_posix()}
    for key, value in settings.items():
        config, count = re.subn(rf"(?m)^{key} = .+$", lambda _: f"{key} = {json.dumps(value)}", config)
        if count != 1:
            raise SystemExit(f"Expected one {key} setting")
    for patch in edits.get("instructions", ()):
        config += (f'\n[[patches.instruction]]\nfunc = "{patch["func"]}"\n'
                   f'vram = {patch["vram"]:#x}\nvalue = {patch["value"]:#x}\n')
    for hook in edits.get("hooks", ()):
        config += (f'\n[[patches.hook]]\nfunc = "{hook["func"]}"\n'
                   f'before_vram = {hook["before_vram"]:#x}\ntext = {json.dumps(hook["text"])}\n')
    work.mkdir(parents=True, exist_ok=True)
    (work / "reference.toml").write_text(config, encoding="utf-8")
    # The recompiler leaves files from a longer earlier run in place.
    shutil.rmtree(work / "functions", ignore_errors=True)
    subprocess.run([str(recompiler), "reference.toml"], cwd=work, check=True, stdout=subprocess.DEVNULL)
    return read_functions(work / "functions")


def main():
    root, recompiler, destination = (Path(arg).resolve() for arg in sys.argv[1:])
    analysis = tomllib.loads((root / "rom-analysis.toml").read_text(encoding="utf-8"))["rom"]
    rom = (root / analysis["filename"]).read_bytes()
    if hashlib.sha256(rom).hexdigest() != analysis["sha256"]:
        raise SystemExit("The recovered-function reference requires the reviewed USA ROM")
    entries = recovered(root)
    symbols = tomllib.loads((root / "worlddriverchampionship.syms.toml").read_text(encoding="utf-8"))
    sizes = {f["name"]: f["size"] for f in symbols["section"][0]["functions"] if f["name"] in entries}
    if set(sizes) != set(entries):
        raise SystemExit("A recovered entry has no reviewed function boundary")
    validate_boundaries(rom, analysis, entries, sizes)
    edits = tomllib.loads((root / "tests/fixtures/recovered_hooks.toml").read_text(encoding="utf-8"))
    for patch in edits["instructions"]:
        offset = patch["vram"] - analysis["entrypoint"] + analysis["section_rom"]
        if struct.unpack_from(">I", rom, offset)[0] != patch["expected"]:
            raise SystemExit(f"Frozen instruction mismatch at {patch['vram']:#x}")
    if not {patch["func"] for patch in edits["instructions"] + edits["hooks"]} <= set(entries):
        raise SystemExit("A frozen edit names a function that is not recovered")

    code, callees = [], set()
    stock = {"instructions": [patch for patch in edits["instructions"] if patch.get("stock")]}
    for variant, applied in (("stock", stock), ("frozen", edits)):
        functions = translate(root, recompiler, analysis, destination / variant, entries, applied)
        code.extend(declaration(f"{variant}_{name}") for name in entries)

        def route(match):
            name = match[1]
            if name in entries:
                return f"{variant}_{name}(rdram, ctx);"
            if not name.startswith("frozen_"):
                callees.add(name)
            return match[0]

        for name in entries:
            body = functions[name].replace(f"RECOMP_FUNC void {name}(", f"void {variant}_{name}(", 1)
            code.append(CALL.sub(route, body))
    recorders = [f'void {name}(uint8_t* rdram, recomp_context* ctx) {{ recovered_call(rdram, ctx, "{name}"); }}\n'
                 for name in sorted(callees)]
    header = ('#include "recomp.h"\n'
              'void recovered_call(uint8_t*, recomp_context*, const char*);\n')
    (destination / "recovered.c").write_text(
        header + "".join(declaration(name) for name in sorted(callees)) + "".join(code + recorders), encoding="utf-8")
    table = "".join(f"X({name})\n" for name in entries)
    (destination / "recovered_entries.inc").write_text(table, encoding="utf-8")


if __name__ == "__main__":
    main()
