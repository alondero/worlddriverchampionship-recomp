"""Extract the warped-exit menu chain, native warp constructor and selection setup."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
functions = {m[1]: m[0] for path in sorted(source.glob("*.c"))
             for m in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                                  path.read_text(encoding="utf-8"), re.S)}
# The menu frame menu_run_frame and the page drawer menu_page_draw are native, so
# the translated chain has two parts: into the drawer, and on to the accessor.
chains = [["screen_draw_page", "screen_draw_page_without_tickers", "menu_page_draw"],
          ["details_draw", "details_draw_car", "career_car_is_available"]]
control = {"menu_show_other_series", "career_select_quick_race_team", "career_quick_race_team", "career_team_select_car",
             "career_quick_race_car", "career_car_team_id", "career_team_by_id"}
# The race constructor (src/game_race_setup.cpp) and its helpers are real, as in
# the warp fixture. Rendering,
# presentation, input, SDK and preview boundaries are stubs in this focused seam.
pending = ["career_car_paint", "career_track_course", "career_track_layout", "career_track_direction", "career_track_laps",
           "career_track_best_race", "career_car_by_model", "career_car_name", "memory_copy", "career_car_model",
           "race_exit_scene", "race_leave"]
# The accessor closing the chain and its siblings are native (src/game_career.cpp).
natives = {"career_car_is_available", "career_car_companion_flag", "career_team_is_available", "career_team_class", "career_track_is_available",
           "career_event_is_available", "career_restarts_left", "career_set_restarts", "career_race_select_flag", "career_ending_flag",
           "career_gt1_events_offered", "career_gt1_teams_offered", "menu_page_draw", "menu_page_move_selection", "menu_page_open",
           "menu_page_leave", "career_setup_quick_race", "sdk_rmonPrintf_empty"}
declared = {name for path in ("game_menu.h", "game_menu_frame.cpp", "game_menu_pages.cpp")
            for name in re.findall(r"^void ((?!wdc_)\w+(?<!_recomp))\(uint8_t\*, recomp_context\*\);",
                                   (Path(__file__).parents[1] / "src" / path).read_text(encoding="utf-8"), re.M)}
seen = set()
while pending:
    name = pending.pop()
    if name in seen or name in natives:
        continue
    seen.add(name)
    if name not in functions or "LOOKUP_FUNC" in functions[name]:
        raise SystemExit(f"Warp exit test requires a direct translated body for {name}")
    pending.extend(re.findall(r"\b(\w+)\(rdram, ctx\);", functions[name]))
chain = {name for part in chains for name in part} - natives
actual = chain | control | seen
missing = [name for name in sorted(chain | control) if name not in functions]
if missing:
    raise SystemExit(f"Missing translated bodies: {missing}")
for parent, child in (edge for part in chains for edge in zip(part, part[1:])):
    if not re.search(rf"\b{child}\(rdram, ctx\);", functions[parent]):
        raise SystemExit(f"Missing required chain edge {parent} -> {child}")
calls = set(declared)
for name in actual:
    if "LOOKUP_FUNC" in functions[name]:
        raise SystemExit(f"Unresolved computed control flow in {name}")
    calls.update(re.findall(r"\b(\w+)\(rdram, ctx\);", functions[name]))
stubs = sorted(calls - actual - natives)
destination.write_text('#include "recomp.h"\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(actual | calls)) + "\n" +
    "\n".join(functions[name] for name in sorted(actual - natives)) + "\n" +
    "\n".join(f"void {name}(uint8_t* rdram, recomp_context* ctx) {{ (void)rdram; (void)ctx; }}" for name in stubs) + "\n",
    encoding="utf-8")
