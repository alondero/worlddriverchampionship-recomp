"""Translate the original depth-sort setup with stock and frozen port policy."""

import hashlib
import json
import re
import shutil
import struct
import subprocess
import sys
import tomllib
from pathlib import Path

from extract_projection_reference import CALL, closure, declaration, read_functions
from native_entries import verified


ENTRY = "scene_setup_depth_buckets"
HELPERS = ("scene_memory_allocate", "scene_empty_depth_buckets")
CALLS = {"scene_memory_allocate": 0, "scene_empty_depth_buckets": 1, "sdk_rmonPrintf_empty": 2}
FROZEN_WORDS = {0x80010DD4: 0xAC28EDA0, 0x80010E38: 0x0C00B384, 0x80010E3C: 0x01002025}
HOOKS = {
    0x80010DD4: "{ extern void depth_sort_reference_range(uint8_t*, recomp_context*); depth_sort_reference_range(rdram, ctx); }",
    0x80010E3C: "{ extern _Bool depth_sort_reference_reserve(uint8_t*, recomp_context*); if (!depth_sort_reference_reserve(rdram, ctx)) scene_memory_allocate(rdram, ctx); }",
}


def validate_rom_contract(data, analysis):
    """Fail extraction if the reviewed entry boundary or direct edges move."""
    entry = 0x80010DA0
    end = 0x80010EA0
    caller = 0x80010EAC
    base = analysis["entrypoint"] - analysis["section_rom"]
    start = entry - base
    stop = end - base
    code_start = analysis["code_rom_start"]
    code_end = analysis["code_rom_end"]
    word = lambda offset: struct.unpack_from(">I", data, offset)[0]
    if word(start) != 0x27BDFFE0 or word(start + 4) != 0xAFBF0014 or word(start + 8) != 0xAFA40020:
        raise SystemExit("Depth-sort entry prologue does not match the reviewed USA ROM")
    returns = [offset for offset in range(start, stop, 4) if word(offset) == 0x03E00008]
    if returns != [stop - 8]:
        raise SystemExit(f"Depth-sort return boundary moved: {[hex(x + base) for x in returns]}")
    if word(caller - base) != 0x0C004368:
        raise SystemExit("Depth-sort direct caller no longer targets the reviewed entry")

    incoming = []
    outgoing = []
    branch_ops = (4, 5, 6, 7, 20, 21, 22, 23)
    for offset in range(code_start, code_end, 4):
        instruction = word(offset)
        pc = offset + base
        op = instruction >> 26
        target = None
        if op in (2, 3):
            target = ((pc + 4) & 0xF0000000) | ((instruction & 0x03FFFFFF) << 2)
        elif (op in branch_ops or (op == 1 and ((instruction >> 16) & 31) in
              (0, 1, 2, 3, 16, 17, 18, 19)) or (op == 17 and ((instruction >> 21) & 31) == 8)):
            immediate = instruction & 0xFFFF
            delta = immediate - 0x10000 if immediate & 0x8000 else immediate
            target = pc + 4 + delta * 4
        if target is None:
            continue
        source_inside = entry <= pc < end
        target_inside = entry <= target < end
        if target_inside and not source_inside:
            incoming.append((pc, target))
        if source_inside and not target_inside and op in (2, 3):
            outgoing.append((pc, target))
    if incoming != [(caller, entry)]:
        raise SystemExit(f"Unexpected direct depth-sort incoming edges: {incoming!r}")
    if outgoing != [(0x80010E38, 0x8002CE10), (0x80010E5C, 0x8000DF70)]:
        raise SystemExit(f"Unexpected direct depth-sort callees: {outgoing!r}")
    if data.find(entry.to_bytes(4, "big")) != -1:
        raise SystemExit("Unexpected byte-aligned raw pointer to the depth-sort entry")


def reference_source(root, config, work, recompiler, enhanced):
    # Remove only legacy depth-sort-specific edits if an older generated input
    # is reused. All other production mappings, cache transforms and table
    # relocation instructions survive in the independent reference.
    kept = []
    for block in re.split(r"(?=^\[\[patches\.)", config, flags=re.M):
        if f'\nfunc = "{ENTRY}"\n' in block:
            patches = tomllib.loads(block)["patches"]
            if (any(hook.get("before_vram") in HOOKS for hook in patches.get("hook", ())) or
                    any(patch["vram"] in (0x80010E38, 0x80010E3C) for patch in patches.get("instruction", ()))):
                continue
        kept.append(block)
    config = "".join(kept)

    # The player supplies a native entry. Translate the original body under the
    # same ROM symbol in this isolated output, then rename it in the fixture.
    translated_here = {ENTRY} | verified(root)
    ignored = [name for name in tomllib.loads(config)["patches"]["ignored"]
               if name not in translated_here]
    config, count = re.subn(r"(?m)^ignored = .*?$", lambda _: f"ignored = {json.dumps(ignored)}", config)
    if count != 1:
        raise SystemExit("Depth-sort reference expected one ignored list")
    config = re.sub(r'^output_func_path = .+$', 'output_func_path = "functions"', config, flags=re.M)
    if enhanced:
        for pc, word in ((0x80010E38, FROZEN_WORDS[0x80010E3C]), (0x80010E3C, 0)):
            config += f'\n[[patches.instruction]]\nfunc = "{ENTRY}"\nvram = {pc:#x}\nvalue = {word:#x}\n'
        for pc, hook in HOOKS.items():
            config += f'\n[[patches.hook]]\nfunc = "{ENTRY}"\nbefore_vram = {pc:#x}\ntext = {json.dumps(hook)}\n'
    work.mkdir(parents=True, exist_ok=True)
    path = work / "reference.toml"
    path.write_text(config, encoding="utf-8")
    # The recompiler leaves files from a longer earlier run in place.
    shutil.rmtree(work / "functions", ignore_errors=True)
    subprocess.run([str(recompiler), str(path)], cwd=work, check=True)
    return work / "functions"


def traced_translation(source, variant, boundaries):
    bodies = closure(read_functions(source), ENTRY, boundaries)
    if set(bodies) != {ENTRY, *CALLS}:
        raise SystemExit(f"Unexpected depth-sort closure for {variant}: {sorted(bodies)}")
    if any(re.search(r"\bwdc_\w+\b", body) for body in bodies.values()):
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


def production_helpers(source):
    """Extract the generated helper closure behind original traced names."""
    functions = read_functions(source)
    bodies = {}
    for helper in HELPERS:
        bodies.update(closure(functions, helper))
    if set(bodies) != set(CALLS):
        raise SystemExit(f"Unexpected production depth-sort helper closure: {sorted(bodies)}")
    names = {name: f"production_{name}" for name in bodies}
    code = [declaration(name) for name in (*names.values(), *CALLS)]
    for name, body in bodies.items():
        code.append(body.replace(f"RECOMP_FUNC void {name}(", f"RECOMP_FUNC void {names[name]}(", 1))
    code.extend(f"void {name}(uint8_t* rdram, recomp_context* ctx) {{\n"
                f"    depth_sort_test_call(rdram, ctx, {event}, {names[name]});\n}}\n"
                for name, event in CALLS.items())
    return "".join(code)


def main():
    root, recompiler, destination, rom_functions = (Path(arg).resolve() for arg in sys.argv[1:])
    analysis = tomllib.loads((root / "rom-analysis.toml").read_text(encoding="utf-8"))["rom"]
    rom = root / analysis["filename"]
    data = rom.read_bytes()
    if hashlib.sha256(data).hexdigest() != analysis["sha256"]:
        raise SystemExit("Depth-sort reference requires the reviewed USA ROM")
    for pc, expected in FROZEN_WORDS.items():
        offset = pc - analysis["entrypoint"] + analysis["section_rom"]
        if struct.unpack_from(">I", data, offset)[0] != expected:
            raise SystemExit(f"Unexpected depth-sort instruction at {pc:#x}")
    validate_rom_contract(data, analysis)

    config = (root / "worlddriverchampionship.us.toml").read_text(encoding="utf-8")
    for key, path in (("symbols_file_path", root / "worlddriverchampionship.syms.toml"), ("rom_file_path", rom)):
        config, count = re.subn(rf'(?m)^{key} = .+$', lambda _: f"{key} = {json.dumps(path.as_posix())}", config)
        if count != 1:
            raise SystemExit(f"Expected one {key} setting")
    stock = reference_source(root, config, destination / "stock", recompiler, False)
    enhanced = reference_source(root, config, destination / "enhanced", recompiler, True)
    header = ('#include "recomp.h"\n'
              'void depth_sort_test_call(uint8_t*, recomp_context*, unsigned, void (*)(uint8_t*, recomp_context*));\n')
    (destination / "depth_sort.c").write_text(header + "\n".join((
        traced_translation(stock, "stock", ()),
        traced_translation(enhanced, "frozen", ("depth_sort_reference_range", "depth_sort_reference_reserve")),
        production_helpers(rom_functions),
    )), encoding="utf-8")


if __name__ == "__main__":
    main()
