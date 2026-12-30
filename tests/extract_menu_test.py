"""Extract the ROM ticker pass drawn by the recovered menu art (src/game_menu_art.cpp)."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"ticker_draw"}
# Sprite blits and overlay predicates are outside the bracket placement under test.
natives = {"title_band_draw", "separator_bar_draw", "ticker_draw_news", "menu_draw_button_list",
           "image_draw_in_tiles", "image_draw", "career_gt1_events_offered", "career_gt1_teams_offered",
           "text_draw", "text_pixel_width", "text_font_check_empty", "text_set_color", "image_draw_part_of_width"}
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
if calls - natives - roots:
    raise SystemExit(f"Unexpected callees: {calls - natives - roots}")
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots | natives)) + "\n" +
    "\n".join(functions[name] for name in sorted(roots)), encoding="utf-8")
