"""Verify the draft functions in src/drafts against the ROM and record it.

A draft is C++ with recovered control flow, calls and memory accesses, but no
recovered names or types. The record, src/drafts/verification.txt, says how
well each one agreed with the ROM body and holds a hash of the draft's text, so
an edited draft loses its status until it is verified again.

    python -B tools/decomp/drafts.py --check
    python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle
    python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle cartridge_next_request
    python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle --stale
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
DRAFTS = ROOT / "src/drafts"
RECORD = DRAFTS / "verification.txt"
ROM = "World Driver Championship (USA).z64"
# Below this a pass says too little about the function to count it.
MINIMUM_TRIALS = 20
MINIMUM_COVERAGE = 0.8
HEADER = f"""# Written by tools/decomp/drafts.py --verify. Do not edit.
# A draft counts when it agrees with the ROM on every clean input, on at least
# {MINIMUM_TRIALS} of them, and they reach {MINIMUM_COVERAGE:.0%} of its instructions.
# symbol verdict clean-inputs instructions-reached instructions source-hash
"""
ENTRY = re.compile(r'^extern "C" void (\w+)\(uint8_t\*(?: ?rdram)?, recomp_context\*(?: ?ctx)?\) \{(?:(?: [^\n]*)?\}|\n.*?^\})$',
                   re.MULTILINE | re.DOTALL)
# Anything that defines a guest entry, however it is laid out.
ANY_ENTRY = re.compile(r"\bextern\s+\"C\"\s+void\s+(\w+)\s*\(\s*uint8_t\s*\*[^;{}]*\brecomp_context\b[^;{}]*\)\s*\{")
VERDICT = re.compile(r"^(PASS|FAIL|THIN) (\w+) clean=(\d+) coverage=(\d+)/(\d+)")


def definitions(source: Path) -> dict[str, str]:
    """Every guest entry a source file defines, with a hash of its text."""
    text = source.read_text(encoding="utf-8").replace("\r\n", "\n")
    found = [(match[1], hashlib.sha256(match[0].encode()).hexdigest()[:12]) for match in ENTRY.finditer(text)]
    symbols = [symbol for symbol, _ in found]
    # An entry this misses would never be verified, and nothing else would say so.
    missed = sorted(set(ANY_ENTRY.findall(text)) - set(symbols))
    if missed:
        raise ValueError(f"{source}: cannot read the definition of {', '.join(missed)}")
    if len(set(symbols)) != len(symbols):
        raise ValueError(f"{source} defines a symbol twice")
    return dict(found)


def all_definitions(directory: Path = DRAFTS) -> dict[str, str]:
    found: dict[str, str] = {}
    for source in sorted(directory.glob("*.cpp")):
        for symbol, digest in definitions(source).items():
            if symbol in found:
                raise ValueError(f"{symbol} is defined twice in {directory}")
            found[symbol] = digest
    return found


def read_record(path: Path = RECORD) -> dict[str, tuple[str, int, int, int, str]]:
    record = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            symbol, verdict, clean, reached, size, digest = line.split()
            record[symbol] = (verdict, int(clean), int(reached), int(size), digest)
    return record


def verified(directory: Path = DRAFTS) -> set[str]:
    """Drafts whose recorded verdict counts and still describes their source."""
    current = all_definitions(directory)
    return {symbol for symbol, (verdict, _, _, _, digest) in read_record(directory / RECORD.name).items()
            if verdict == "verified" and current.get(symbol) == digest}


def judge(verdict: str, clean: int, reached: int, size: int) -> str:
    if verdict == "FAIL":
        return "failed"
    if verdict == "PASS" and clean >= MINIMUM_TRIALS and reached >= size * MINIMUM_COVERAGE:
        return "verified"
    return "partial"


def verify(oracle: Path, symbols: list[str], trials: int, seconds: float) -> int:
    current = all_definitions()
    unknown = sorted(set(symbols) - set(current))
    if unknown:
        raise SystemExit(f"no draft defines {', '.join(unknown)}")
    shards = os.cpu_count() or 1

    def run(index: int) -> str:
        command = [str(oracle), str(ROOT / ROM), "--trials", str(trials), "--seconds", str(seconds)]
        selected = symbols[index::shards]
        if symbols and not selected:
            return ""
        command += selected or ["--shard", f"{index}/{shards}"]
        return subprocess.run(command, capture_output=True, text=True).stdout

    with ThreadPoolExecutor(shards) as pool:
        output = "\n".join(pool.map(run, range(shards)))
    record = read_record() if RECORD.exists() else {}
    record = {symbol: entry for symbol, entry in record.items() if symbol in current}
    seen = set()
    for line in output.splitlines():
        match = VERDICT.match(line)
        # A run over every function also reports the recovered sources, which have no draft.
        if not match or match[2] not in current:
            continue
        verdict, symbol, clean, reached, size = match[1], match[2], *map(int, match.groups()[2:])
        seen.add(symbol)
        outcome = judge(verdict, clean, reached, size)
        record[symbol] = (outcome, clean, reached, size, current[symbol])
        if outcome == "failed":
            print(line)
    missing = sorted((set(symbols) or set(current)) - seen)
    if missing:
        raise SystemExit(f"the oracle did not report {', '.join(missing)}")
    RECORD.write_text(HEADER + "".join(
        " ".join(map(str, (symbol, *record[symbol]))) + "\n" for symbol in sorted(record)),
        encoding="utf-8", newline="\n")
    counts = {name: sum(entry[0] == name for entry in record.values()) for name in ("verified", "partial", "failed")}
    print(", ".join(f"{count} {name}" for name, count in counts.items()))
    return 1 if counts["failed"] else 0


def stale_symbols() -> list[str]:
    current, record = all_definitions(), read_record() if RECORD.exists() else {}
    return sorted(symbol for symbol in current.keys() | record.keys()
                  if symbol not in current or symbol not in record or record[symbol][-1] != current[symbol])


def check() -> int:
    current, stale = all_definitions(), stale_symbols()
    if stale:
        print(f"verify again: {', '.join(stale)}", file=sys.stderr)
        return 1
    print(f"{len(verified())} of {len(current)} drafts are verified")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true", help="the record describes the current source; needs no ROM")
    mode.add_argument("--verify", type=Path, metavar="ORACLE", help="run the built oracle and rewrite the record")
    parser.add_argument("--trials", type=int, default=4000)
    parser.add_argument("--seconds", type=float, default=3.0, help="limit for one function")
    parser.add_argument("--stale", action="store_true", help="verify only what --check complains about")
    parser.add_argument("symbols", nargs="*", help="verify only these")
    options = parser.parse_args()
    if options.check:
        return check()
    symbols = options.symbols
    if options.stale:
        current = all_definitions()
        symbols = [symbol for symbol in stale_symbols() if symbol in current]
        if not symbols:
            return check()
    return verify(options.verify, symbols, options.trials, options.seconds)


if __name__ == "__main__":
    sys.exit(main())
