"""Extract the real drivetrain helpers. The drivetrain entry
(src/game_drivetrain.cpp), engine (src/game_engine.cpp), steering
(src/game_steering.cpp) and pad mapper (src/game_input.cpp) are native."""
import re
import sys
from pathlib import Path

from recovered_routines import add_recovered

source, destination = map(Path, sys.argv[1:3])
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        functions[match[1]] = match[0]
add_recovered(functions)
# What the native bodies still call.
pending = ["func_80003598", "func_80003658", "func_80019D98", "func_8001A2B0"]
seen = set()
while pending:
    name = pending.pop()
    if name in seen:
        continue
    seen.add(name)
    if name not in functions or "LOOKUP_FUNC" in functions[name]:
        raise SystemExit(f"Driving test requires a direct translated body for {name}")
    pending.extend(re.findall(r"\b(\w+)\(rdram, ctx\);", functions[name]))
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(seen | {"func_80002F58", "func_80016DF8"})) + "\n" +
    "\n".join(functions[name] for name in sorted(seen)), encoding="utf-8")
