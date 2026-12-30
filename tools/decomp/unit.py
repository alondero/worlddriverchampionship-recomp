"""Check one recovered source file against the ROM without building the project.

Compiles only the given files, links them with a cached build of the oracle
(tests/oracle/oracle.cpp), and runs the functions they define. It also refuses
text that only a draft may contain, so a renamed draft cannot pass for source.

    python -B tools/decomp/unit.py src/game_tires.cpp
    python -B tools/decomp/unit.py --seconds 4 src/game_tires.cpp tire_cornering_stiffness
    python -B tools/decomp/unit.py --lint src/game_tires.cpp

Naming symbols makes the oracle explain a difference and list what it did not
reach. Needs Linux, the ROM and a configured build directory.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from drafts import ROM, definitions  # noqa: E402

CACHE = ROOT / "build/unit-oracle"
FLAGS = ["-std=c++20", "-O1", "-DWDC_ORACLE", "-fwrapv", "-fno-strict-aliasing", "-ffp-contract=off",
         "-Wall", "-Wno-parentheses", "-Wno-unused-variable", "-Isrc", "-Ilib/N64ModernRuntime/N64Recomp/include"]
VERDICT = re.compile(r"^(PASS|FAIL|THIN) (\w+) clean=(\d+) coverage=(\d+)/(\d+)", re.M)
LEFTOVERS = (
    (re.compile(r"\bD_8[0-9A-Fa-f]{7}\b"), "names a global by its address"),
    (re.compile(r"\b(?:temp|var|phi)_\w+|\barg[0-9]\b|\bresult[0-9]+\b|\bsp[0-9A-F]{2,}\b"), "keeps a decompiler name"),
    (re.compile(r"\bgoto\b|\bblock_\d+"), "keeps a decompiler jump"),
    (re.compile(r'#include "drafts'), "includes the drafts header"),
)


def lint(source: Path) -> list[str]:
    """What still reads like a draft: leftover names, or an entry nobody described."""
    lines = source.read_text(encoding="utf-8").splitlines()
    problems = [f"{source}:{number}: {what}" for number, line in enumerate(lines, 1)
                for pattern, what in LEFTOVERS if pattern.search(line.split("//")[0])]
    for number, line in enumerate(lines, 1):
        if line.startswith('extern "C" void ') and line.rstrip().endswith(("{", "}")):
            # One comment may describe several entries, or the head of the file its only one.
            name = re.match(r'extern "C" void (\w+)', line)[1]
            named = any(name in earlier for earlier in lines[:number - 1] if earlier.startswith("//"))
            if not named and (number < 2 or not lines[number - 2].startswith("//")):
                problems.append(f"{source}:{number}: no comment says what this entry does")
    return problems


def run(command: list[str]) -> str:
    done = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(done.stdout + done.stderr)
    return done.stdout


def oracle_object() -> Path:
    """The oracle compiled once for every function, whichever unit is linked in."""
    from signatures import load, table
    inputs = [ROOT / name for name in ("tests/oracle/oracle.cpp", "tools/decomp/signatures.py",
                                       "worlddriverchampionship.syms.toml", "src/guest_call.h")]
    key = hashlib.sha256(b"".join(path.read_bytes() for path in inputs)).hexdigest()[:16]
    target = CACHE / key / "oracle.o"
    if not target.exists():
        target.parent.mkdir(parents=True, exist_ok=True)
        rom = load()
        from signatures import entry_symbol
        everything = {entry_symbol(function.name): 2 for function in rom.functions.values()}
        (target.parent / "oracle_functions.inc").write_text(table(rom, everything), encoding="utf-8")
        partial = target.with_suffix(f".{os.getpid()}.o")
        run(["c++", *FLAGS, "-w", "-O2", f"-I{target.parent}", "-c", "tests/oracle/oracle.cpp", "-o", str(partial)])
        partial.replace(target)
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--lint", action="store_true", help="only look for draft leftovers; needs no ROM")
    parser.add_argument("--trials", type=int, default=2000)
    parser.add_argument("--seconds", type=float, default=1.0, help="limit for one function")
    parser.add_argument("--calls", type=int, default=48, help="calls after which one run ends")
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("items", nargs="+", help="source files, then optionally the symbols to run")
    options = parser.parse_args()
    sources = [Path(item) for item in options.items if item.endswith(".cpp")]
    symbols = [item for item in options.items if not item.endswith(".cpp")]
    problems = [problem for source in sources for problem in lint(source)]
    print("\n".join(problems))
    if options.lint:
        return bool(problems)
    defined = [symbol for source in sources for symbol in definitions(source)]
    unknown = sorted(set(symbols) - set(defined))
    if unknown:
        raise SystemExit(f"not defined here: {', '.join(unknown)}")
    oracle = oracle_object()
    work = CACHE / "units" / hashlib.sha256(" ".join(map(str, sources)).encode()).hexdigest()[:12]
    work.mkdir(parents=True, exist_ok=True)
    objects = [str(work / f"{source.stem}.o") for source in sources]
    for source, compiled in zip(sources, objects):
        run(["c++", *FLAGS, "-c", str(source), "-o", compiled])
    binary = work / "oracle"
    run(["c++", str(oracle), *objects, "-o", str(binary)])

    def check(symbol: str) -> str:
        done = subprocess.run([str(binary), str(ROOT / ROM), "--trials", str(options.trials),
                               "--seconds", str(options.seconds), "--calls", str(options.calls), symbol], capture_output=True, text=True)
        output = done.stdout
        # A one-symbol run is verbose. Show all of it only when it was asked for.
        return output if symbols or not VERDICT.search(output) or output.startswith("FAIL") else output.splitlines()[0] + "\n"

    with ThreadPoolExecutor(options.jobs) as pool:
        outputs = list(pool.map(check, symbols or defined))
    print("".join(outputs), end="")
    verdicts = [VERDICT.search(output) for output in outputs]
    bad = sum(verdict is None or verdict[1] != "PASS" for verdict in verdicts)
    low = [verdict[2] for verdict in verdicts if verdict and int(verdict[4]) < 0.8 * int(verdict[5])]
    print(f"{len(outputs) - bad} of {len(outputs)} agree with the ROM; {len(low)} reach under 80%: {' '.join(low)}")
    return bool(bad or problems)


if __name__ == "__main__":
    sys.exit(main())
