"""Extract the real action decay.

OS queues and VI delivery are controlled by the test. The swap, input callback,
wheel animation and integrators are native (src/game_swap.cpp, src/game_input.cpp,
src/game_wheels.cpp, src/game_integrator.cpp). Wheel
geometry helpers are outside the angle-advance boundary. No instruction is rewritten.
"""
import re
import sys
from pathlib import Path

from recovered_routines import add_recovered

source, destination = map(Path, sys.argv[1:3])
roots = {"func_8000C164", "func_8001A4C4"}
natives = {
    "func_800013DC", "func_8000C0D0", "func_80017164",
    "func_8002AC60", "func_80000678", "func_800216D0", "func_80019E28",
    "func_80001304", "func_8002AE50", "func_8006F63C", "func_8006F1E0",
    "wdc_render_swap_wait", "wdc_render_swap_buffer",
    "osViBlack_recomp", "osSendMesg_recomp", "osRecvMesg_recomp",
    "osViSetMode_recomp", "osViSetSpecialFeatures_recomp",
    "osViSwapBuffer_recomp", "osViGetCurrentFramebuffer_recomp",
    "func_80019D98", "func_80013B78", "func_8001A000", "func_80013998",
}
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        if match[1] in roots:
            functions[match[1]] = match[0]
functions |= {name: body for name, body in add_recovered({}).items() if name in roots}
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
