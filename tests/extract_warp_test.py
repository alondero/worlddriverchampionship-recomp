"""Extract the Quick Race setup helpers and fade setters, and stub the boot scene's callees."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
functions = {m[1]: m[0] for path in sorted(source.glob("*.c"))
             for m in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                                  path.read_text(encoding="utf-8"), re.S)}
# The race constructor is native (src/game_race_setup.cpp); its helpers are not.
pending = ["career_car_paint", "career_track_course", "career_track_layout", "career_track_direction", "career_track_laps",
             "career_track_best_race", "career_car_by_model", "career_car_name", "memory_copy", "career_car_model",
             "race_exit_scene", "race_leave",
             "career_quick_race_car", "career_car_team_id", "career_team_by_id"]
natives = {"sdk_rmonPrintf_empty"}  # Only guest debug printing is stubbed.
seen = set()
while pending:
    name = pending.pop()
    if name in seen:
        continue
    seen.add(name)
    if name in natives:
        continue
    if name not in functions or "LOOKUP_FUNC" in functions[name]:
        raise SystemExit(f"Warp test requires a direct translated body for {name}")
    pending.extend(re.findall(r"\b(\w+)\(rdram, ctx\);", functions[name]))
# The loader, race frame and boot scene are native; tests/test_recovered_rom.cpp
# covers their warp queries.
# Execute the boot scene (src/game_boot.cpp) with presentation, allocation, input and
# SDK scan boundaries replaced. Count scan/dialog calls: pending launch must
# retain the former and skip the latter, even with B held. The Pak filesystem
# itself has separate ROM-backed coverage and is not validated by this fixture.
src = Path(__file__).resolve().parents[1] / "src"
boot_calls = {name for path in ("game_boot.cpp", "blank_screen.h") for name in re.findall(
    r"^void ((?!wdc_)\w+(?<!_recomp))\(uint8_t\*, recomp_context\*\);", (src / path).read_text(encoding="utf-8"), re.M)}
boot_stubs = []
for name in sorted(boot_calls - seen):
    counter = "++wdc_boot_scan_calls;" if name == "pak_manager_scan_ports" else (
        "++wdc_boot_dialog_calls;" if name in {"boot_show_warning", "pak_manager_run", "boot_show_new_pak_notice",
            "boot_ask_damaged_pak", "boot_ask_no_pak", "boot_ask_no_pak_room", "input_take_press"} else "")
    boot_stubs.append(f"void {name}(uint8_t* rdram, recomp_context* ctx) {{ {counter} ctx->r2 = 0; }}")
destination.write_text('#include "recomp.h"\n' +
    "unsigned wdc_boot_scan_calls = 0, wdc_boot_dialog_calls = 0;\n" +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(seen | boot_calls)) + "\n" +
    "\n".join(functions[name] for name in sorted(seen - natives)) + "\n" +
    "\n".join(boot_stubs) + "\n", encoding="utf-8")
