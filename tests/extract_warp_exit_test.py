"""Extract the warped-exit menu chain, native warp constructor and selection setup."""
import re
import sys
from pathlib import Path

from recovered_routines import add_recovered

source, destination = map(Path, sys.argv[1:3])
functions = {m[1]: m[0] for path in sorted(source.glob("*.c"))
             for m in re.finditer(r"RECOMP_FUNC void (\w+)\(.*?(?=RECOMP_FUNC void |\Z)",
                                  path.read_text(encoding="utf-8"), re.S)}
add_recovered(functions)
# The menu frame func_8004E950 and the page drawer func_80057FD4 are native, so
# the translated chain has two parts: into the drawer, and on to the accessor.
chains = [["func_800525F8", "func_80053448", "func_80057FD4"],
          ["func_80069E30", "func_8006A64C", "func_800565E0"]]
control = {"func_80058650", "func_80069138", "func_80069144", "func_80056BC0",
             "func_800691B0", "func_800563FC", "func_80066C7C"}
# The race constructor (src/game_race_setup.cpp) and its helpers are real, as in
# the warp fixture. Rendering,
# presentation, input, SDK and preview boundaries are stubs in this focused seam.
pending = ["func_800563D8", "func_80056F88", "func_80056FB8", "func_80056FDC", "func_80057024",
           "func_80057100", "func_800673D0", "func_800563BC", "func_80019EC4", "func_800563F0",
           "func_8000A200", "func_8000A218"]
# The accessor closing the chain and its siblings are native (src/game_career.cpp).
natives = {"func_800565E0", "func_800565EC", "func_80056974", "func_80056B90", "func_80057000",
           "func_80057420", "func_8006663C", "func_80066648", "func_8006969C", "func_800696A8",
           "func_800664F4", "func_80066558", "func_80057FD4", "func_8005821C", "func_8005906C",
           "func_800598F4", "func_80068AA8", "func_8006F63C"}
declared = {name for path in ("game_menu.h", "game_menu_frame.cpp", "game_menu_pages.cpp")
            for name in re.findall(r"^void (func_\w+)\(uint8_t\*, recomp_context\*\);",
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
