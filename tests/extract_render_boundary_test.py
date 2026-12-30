"""Extract the race draw boundary and its persistent-state helpers unchanged.

Rendering, task submission and audio processing are observed test doubles.
The fixture does not claim that the complete draw graph is side-effect free.
"""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"race_draw_frame", "cars_forget_light_positions", "car_forget_light_positions", "frame_count_race_frame"}
# The sound-list rollover is native (src/game_sound_list.cpp).
natives = {"sound_requests_reset", "swap_call_once", "frame_begin_scene_list", "scene_queue_geometry",
           "countdown_play_sounds", "pause_panel_hook_empty", "results_draw_hook_empty",
           "frame_run_scene_list", "frame_begin_list", "frame_set_scissor",
           "frame_fill_picture", "scene_draw_nodes", "countdown_draw",
           "pause_panel_draw", "race_draw_text", "frame_blend_rectangle",
           "frame_request_full_clears", "frame_submit", "sound_requests_assign_voices"}
# The sound entries that skip a picture between two samples are recovered and
# check it themselves; tests/test_recovered_rom.cpp covers them.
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
    if "LOOKUP_FUNC" in body:
        raise SystemExit("Unexpected indirect render-boundary call")
    calls.update(re.findall(r"\b(\w+)\(rdram, ctx\);", body))
if calls - roots - natives:
    raise SystemExit(f"Unexpected callees: {calls - roots - natives}")
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots | natives)) + "\n" +
    "\n".join(functions[name] for name in sorted(roots)), encoding="utf-8")
