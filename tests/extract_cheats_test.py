"""Extract translated career progression, a caller of the recovered accessors (src/game_career.cpp)."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
ROOT, ACCESSOR = "career_team_open_if_car_open", "career_car_companion_flag"
bodies = [match[0] for path in sorted(source.glob("*.c")) for match in re.finditer(
    rf"RECOMP_FUNC void {ROOT}\(.*?(?=RECOMP_FUNC void |\Z)", path.read_text(encoding="utf-8"), re.S)]
if len(bodies) != 1:
    raise SystemExit(f"Expected one translated {ROOT}, found {len(bodies)}")
calls = set(re.findall(r"\b(\w+)\(rdram, ctx\);", bodies[0]))
if calls != {ACCESSOR} or "LOOKUP_FUNC" in bodies[0]:
    raise SystemExit(f"Unexpected callees in {ROOT}: {calls}")
destination.write_text('#include "recomp.h"\n' + "".join(
    f"void {name}(uint8_t*, recomp_context*);\n" for name in (ROOT, ACCESSOR)) + bodies[0], encoding="utf-8")
