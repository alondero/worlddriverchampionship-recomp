"""Extract the real action decay.

OS queues and VI delivery are controlled by the test. The swap, input callback,
wheel animation and integrators are native (src/game_swap.cpp, src/game_input.cpp,
src/game_wheels.cpp, src/game_integrator.cpp). Wheel
geometry helpers are outside the angle-advance boundary. No instruction is rewritten.
"""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"replay_count_down_brake_lights", "vec2_blend"}
natives = {
    "framebuffer_swap", "input_brake_light_callback", "wheels_spin_and_pose",
    "profiler_start_span", "rdp_wait", "sound_stop_all", "memory_fill",
    "display_unblank", "profiler_end_frame", "sdk_rmonPrintf_empty", "sdk_osWritebackDCacheAll",
    "wdc_render_swap_wait", "wdc_render_swap_buffer",
    "osViBlack_recomp", "osSendMesg_recomp", "osRecvMesg_recomp",
    "osViSetMode_recomp", "osViSetSpecialFeatures_recomp",
    "osViSwapBuffer_recomp", "osViGetCurrentFramebuffer_recomp",
    "vec3_rotate_back", "rotation_from_angles", "vec3_add_in_place", "affine_multiply_in_place",
}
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
