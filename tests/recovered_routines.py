"""Give ROM test closures the small recovered routines they call.

The extractors copy translated bodies out of RecompiledFuncs. The routines in
SOURCES are no longer there. `add_recovered` fills in a body that
forwards to the recovered one under another name, so a test can still trace,
replace or leave out any of them. The command writes the source that defines
those names.
"""
import re
import sys
from pathlib import Path

SOURCES = [Path(__file__).resolve().parents[1] / "src" / name for name in ("game_vector.cpp", "game_race_exit.cpp")]


def recovered_names():
    return [name for source in SOURCES for name in
            re.findall(r'^extern "C" void (func_[0-9A-F]{8})\(', source.read_text(encoding="utf-8"), re.M)]


def add_recovered(functions):
    """Extend a map of function name to translated C body."""
    for name in recovered_names():
        if name in functions:
            raise SystemExit(f"{name} is both recovered and translated")
        # The space keeps extractors from following the call.
        functions[name] = (f"RECOMP_FUNC void {name}(uint8_t* rdram, recomp_context* ctx) {{\n"
                           f"    extern void recovered_{name}(uint8_t*, recomp_context*);\n"
                           f"    recovered_{name} (rdram, ctx);\n}}\n")
    return functions


if __name__ == "__main__":
    lines = [f"#define {name} recovered_{name}" for name in recovered_names()]
    Path(sys.argv[1]).write_text("\n".join([*lines, *(f'#include "{source.as_posix()}"' for source in SOURCES), ""]), encoding="utf-8")
