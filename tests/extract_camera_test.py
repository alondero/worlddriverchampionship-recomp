"""Build real ROM camera and viewport closures with explicit native boundaries."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
functions = {}
for path in sorted(source.glob("*.c")):
    for match in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                             path.read_text(encoding="utf-8"), re.S):
        functions[match[1]] = match[0]
pending = ["rotation_view", "sdk_guPerspectiveF", "rotation_scale", "sdk_guMtxCatF",
           "scene_place", "memory_copy",
           "display_describe_modes", "display_descriptor_address", "display_request_mode"]
# The layout harness retains real viewport partition arithmetic and the scene
# rectangle writer, display initialization, descriptor lookup and mode selection.
# Framebuffer allocation, camera orientation and heap clearing are outside that
# seam. The layout itself is native (src/game_scene_layout.cpp). No projection/matrix calculation or descriptor construction is replaced.
natives = {"scene_memory_copy_matrix", "heap_free_all", "heap_reserve_frame_buffers", "scene_make_mirror", "scene_set_plain_background",
           "scene_set_visible", "scene_set_draw_range", "camera_set_lens_factor", "chase_camera_set_layout_offset",
           "chase_camera_set_layout_distance_scale", "glow_set_display_size"}
seen = set()
while pending:
    name = pending.pop()
    if name in seen:
        continue
    seen.add(name)
    if name in natives:
        continue
    if name not in functions or "LOOKUP_FUNC" in functions[name]:
        raise SystemExit(f"Camera test requires a direct translated body for {name}")
    pending.extend(re.findall(r"\b(\w+)\(rdram, ctx\);", functions[name]))
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(seen)) + "\n" +
    "\n".join(functions[name] for name in sorted(seen - natives)), encoding="utf-8")
