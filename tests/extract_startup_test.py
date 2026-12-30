"""Extract the real controller-ring initialization the recovered input-worker
startup (src/game_worker.cpp) runs."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"input_attach_records", "input_bind_record_to_pad",
         "recording_setup_recorder", "recording_set_player_stream", "recording_set_track_stream", "recording_setup_stream",
         "replay_start_playback", "recording_rewind_recorder", "recording_rewind_stream", "recording_rewind_player",
         "recording_rewind_track", "recording_open", "recording_play_step", "recording_play_player",
         "recording_play_track_sample", "stick_units_to_fraction"}
natives = {"input_worker_start", "osCreateMesgQueue_recomp", "osSendMesg_recomp", "rumble_effects_stop",
           "osCreateThread_recomp", "osStartThread_recomp"}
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
        raise SystemExit("Unexpected indirect startup call")
    calls.update(re.findall(r"\b(\w+)\(rdram, ctx\);", body))
if calls - roots - natives:
    raise SystemExit(f"Unexpected callees: {calls - roots - natives}")
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots | natives)) + "\n" +
    "\n".join(functions[name] for name in sorted(roots)), encoding="utf-8")
