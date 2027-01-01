"""Extract the ROM's menu transitions, and count every call they make in tests/test_menu_speed_rom.cpp."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
roots = {"screen_update", "screen_transition_step", "screen_transition_to_title", "screen_transition_into_menus",
         "screen_transition_out_of_menus", "screen_transition_under_same_title", "screen_transition_reopen_page",
         "screen_transition_to_page", "screen_move_tickers_to_line", "keyboard_move_cursor"}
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
callees = sorted(calls - roots)
destination.write_text('#include "recomp.h"\nvoid wdc_test_called(const char*, uint8_t*, recomp_context*);\n' +
    "\n".join(f"void {name}(uint8_t*, recomp_context*);" for name in sorted(roots)) + "\n" +
    "\n".join(f'static void {name}(uint8_t* rdram, recomp_context* ctx) {{ wdc_test_called("{name}", rdram, ctx); }}' for name in callees) + "\n" +
    "\n".join(functions[name] for name in sorted(roots)), encoding="utf-8")
