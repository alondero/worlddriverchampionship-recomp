"""Extract the ROM's own car_setup_dynamics, renamed, to compare the recovered one with."""
import re
import sys
from pathlib import Path

source, destination = map(Path, sys.argv[1:3])
name = "car_setup_dynamics"
for path in sorted(source.glob("*.c")):
    found = re.search(rf"RECOMP_FUNC void {name}\(.*?(?=RECOMP_FUNC void |\Z)", path.read_text(encoding="utf-8"), re.S)
    if found:
        body = found[0]
        break
else:
    raise SystemExit(f"No translated body for {name}")
callees = sorted(set(re.findall(r"\b(\w+)\(rdram, ctx\);", body)))
destination.write_text('#include "recomp.h"\n' + "".join(f"void {callee}(uint8_t*, recomp_context*);\n" for callee in callees) +
                       body.replace(f"void {name}(", f"void rom_{name}(", 1), encoding="utf-8")
