"""Extract the real sprite coordinate and packet builders that the native
results drawer (src/game_race_text.cpp) uses."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"text_draw_centered", "text_draw_right_aligned",
         "text_pixel_width", "text_font_check_empty", "image_draw_in_tiles", "draw_memory_display_list"}
# Texture loading, drawing setup and other menu branches are outside this seam.
# Text placement is native (src/game_text.cpp).
natives = {"text_draw", "image_load_part_to_tmem", "image_setup_rgba16", "image_setup_ci4",
           "image_setup_ci8", "image_setup_i4", "image_setup_ia4", "sdk_rmonPrintf_empty"}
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
