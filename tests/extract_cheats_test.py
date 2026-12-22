"""Extract translated callers of the recovered career accessors (src/game_career.cpp)."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
callers = {
    "func_80066558": ("func_80056974", 0x80066584),
    "func_800664F4": ("func_80057420", 0x80066520),
    "func_80056B18": ("func_800565EC", 0x80056B50),
}
roots = callers.keys()
natives = {callee for callee, _ in callers.values()}
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        if match[1] in roots:
            functions[match[1]] = match[0]
if roots - functions.keys():
    raise SystemExit(f"Missing translated bodies: {roots - functions.keys()}")
for name, body in functions.items():
    if "LOOKUP_FUNC" in body:
        raise SystemExit(f"Unexpected indirect call in {name}")
    calls = set(re.findall(r"\b(\w+)\(rdram, ctx\);", body))
    if calls - roots - natives:
        raise SystemExit(f"Unexpected accessor callees: {calls - roots - natives}")
    callee, return_address = callers[name]
    marker = f"ctx->r31 = (int32_t)0x{return_address:08X}u;"
    call = f"{callee}(rdram, ctx);"
    if marker not in body or call not in body or body.index(marker) > body.index(call):
        raise SystemExit(f"Missing actual JAL link-register assignment in {name}")

# Keep every guest load, branch, store and call; the accessors link natively.
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots | natives)) + "\n" +
    "\n".join(functions[name] for name in sorted(functions)), encoding="utf-8")
