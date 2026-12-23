"""Extract the real sprite coordinate and packet builders that the native
results drawer (src/game_race_text.cpp) uses."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"func_80051114", "func_80051164",
         "func_80050F64", "func_80050F70", "func_8006DA18", "func_8002D198"}
# Texture loading, drawing setup and other menu branches are outside this seam.
# Text placement is native (src/game_text.cpp).
natives = {"func_80051028", "func_8006E18C", "func_8006E39C", "func_8006E4E4",
           "func_8006E740", "func_8006E99C", "func_8006EB8C", "func_8006F63C"}
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        if match[1] in roots:
            functions[match[1]] = match[0]
if roots - functions.keys():
    raise SystemExit(f"Missing translated bodies: {roots - functions.keys()}")
calls = set()
for body in functions.values():
    calls.update(re.findall(r"\b(\w+)\(rdram, ctx\);", body))
if calls - roots - natives:
    raise SystemExit(f"Unexpected callees: {calls - roots - natives}")
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots | natives)) + "\n" +
    "\n".join(functions[name] for name in sorted(roots)), encoding="utf-8")
