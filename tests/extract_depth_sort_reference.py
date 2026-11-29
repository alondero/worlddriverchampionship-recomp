"""Translate the original depth-sort setup with stock and frozen port policy."""

import hashlib
import json
import re
import struct
import subprocess
import sys
import tomllib
from pathlib import Path

from extract_projection_reference import CALL, closure, declaration, read_functions


ENTRY = "func_80010DA0"
CALLS = {"func_8002CE10": 0, "func_8000DF70": 1, "func_8006F63C": 2}
FROZEN_WORDS = {0x80010DD4: 0xAC28EDA0, 0x80010E38: 0x0C00B384, 0x80010E3C: 0x01002025}
HOOKS = {
    0x80010DD4: "{ extern void depth_sort_reference_range(uint8_t*, recomp_context*); depth_sort_reference_range(rdram, ctx); }",
    0x80010E3C: "{ extern _Bool depth_sort_reference_reserve(uint8_t*, recomp_context*); if (!depth_sort_reference_reserve(rdram, ctx)) func_8002CE10(rdram, ctx); }",
}


def reference_source(config, work, recompiler, enhanced):
    # Remove only the depth-sort-specific edits. All other production
    # mappings, cache transforms and table relocation instructions survive.
    kept = []
    for block in re.split(r"(?=^\[\[patches\.)", config, flags=re.M):
        if f'\nfunc = "{ENTRY}"\n' in block:
            patches = tomllib.loads(block)["patches"]
            if (any(hook.get("before_vram") in HOOKS for hook in patches.get("hook", ())) or
                    any(patch["vram"] in (0x80010E38, 0x80010E3C) for patch in patches.get("instruction", ()))):
                continue
        kept.append(block)
    config = "".join(kept)
    config = re.sub(r'^output_func_path = .+$', 'output_func_path = "functions"', config, flags=re.M)
    if enhanced:
        for pc, word in ((0x80010E38, FROZEN_WORDS[0x80010E3C]), (0x80010E3C, 0)):
            config += f'\n[[patches.instruction]]\nfunc = "{ENTRY}"\nvram = {pc:#x}\nvalue = {word:#x}\n'
        for pc, hook in HOOKS.items():
            config += f'\n[[patches.hook]]\nfunc = "{ENTRY}"\nbefore_vram = {pc:#x}\ntext = {json.dumps(hook)}\n'
    work.mkdir(parents=True, exist_ok=True)
    path = work / "reference.toml"
    path.write_text(config, encoding="utf-8")
    subprocess.run([str(recompiler), str(path)], cwd=work, check=True)
    return work / "functions"


def traced_translation(source, variant, boundaries):
    bodies = closure(read_functions(source), ENTRY, boundaries)
    if set(bodies) != {ENTRY, *CALLS}:
        raise SystemExit(f"Unexpected depth-sort closure for {variant}: {sorted(bodies)}")
    if variant != "current" and any(re.search(r"\bwdc_\w+\b", body) for body in bodies.values()):
        raise SystemExit(f"{variant} depth-sort reference uses production hooks")
    names = {name: f"{variant}_{name}" for name in bodies}
    wrappers = {name: f"{names[name]}_traced" for name in CALLS}
    code = [declaration(name) for name in (*names.values(), *wrappers.values())]
    for name, body in bodies.items():
        body = body.replace(f"RECOMP_FUNC void {name}(", f"RECOMP_FUNC void {names[name]}(", 1)
        code.append(CALL.sub(lambda m: m[0].replace(m[1], wrappers[m[1]], 1)
                             if m[1] in wrappers else m[0], body))
    code.extend(f"void {wrappers[name]}(uint8_t* rdram, recomp_context* ctx) {{\n"
                f"    depth_sort_test_call(rdram, ctx, {event}, {names[name]});\n}}\n"
                for name, event in CALLS.items())
    return "".join(code)


def main():
    root, recompiler, destination = (Path(arg).resolve() for arg in sys.argv[1:])
    analysis = tomllib.loads((root / "rom-analysis.toml").read_text(encoding="utf-8"))["rom"]
    rom = root / analysis["filename"]
    data = rom.read_bytes()
    if hashlib.sha256(data).hexdigest() != analysis["sha256"]:
        raise SystemExit("Depth-sort reference requires the reviewed USA ROM")
    for pc, expected in FROZEN_WORDS.items():
        offset = pc - analysis["entrypoint"] + analysis["section_rom"]
        if struct.unpack_from(">I", data, offset)[0] != expected:
            raise SystemExit(f"Unexpected depth-sort instruction at {pc:#x}")

    config = (root / "worlddriverchampionship.us.toml").read_text(encoding="utf-8")
    for key, path in (("symbols_file_path", root / "worlddriverchampionship.syms.toml"), ("rom_file_path", rom)):
        config, count = re.subn(rf'(?m)^{key} = .+$', lambda _: f"{key} = {json.dumps(path.as_posix())}", config)
        if count != 1:
            raise SystemExit(f"Expected one {key} setting")
    stock = reference_source(config, destination / "stock", recompiler, False)
    enhanced = reference_source(config, destination / "enhanced", recompiler, True)
    header = ('#include "recomp.h"\n'
              'void depth_sort_test_call(uint8_t*, recomp_context*, unsigned, void (*)(uint8_t*, recomp_context*));\n')
    (destination / "depth_sort.c").write_text(header + "\n".join((
        traced_translation(stock, "stock", ()),
        traced_translation(enhanced, "frozen", ("depth_sort_reference_range", "depth_sort_reference_reserve")),
        traced_translation(root / "RecompiledFuncs", "current", ("wdc_depth_sort_range", "wdc_reserve_depth_sort_tails")),
    )), encoding="utf-8")


if __name__ == "__main__":
    main()
