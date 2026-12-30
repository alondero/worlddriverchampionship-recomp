"""Look up what is known about a guest function or global while recovering it.

    python -B tools/decomp/context.py sound_channel_start_sample       # draft, callers, callees, texts
    python -B tools/decomp/context.py --brief sound_channel_start_sample
    python -B tools/decomp/context.py --code sound_channel_start_sample # the ROM's instructions
    python -B tools/decomp/context.py --data effects_volume 8 # ROM words of a named variable, table or text, and its users
    python -B tools/decomp/context.py --data 0x8009297C 8     # the same by address

Descriptions come from the comments beside `extern "C"` declarations and
definitions in src/. Needs the ROM and a generated RecompiledFuncs/.
"""
from __future__ import annotations

import argparse
import re
import struct
import sys
import tomllib
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from drafts import DRAFTS, ENTRY, ROM  # noqa: E402

OFFSET = 0x80000400 - 0x1000


@cache
def bodies() -> dict[str, tuple[Path, str]]:
    found = {}
    for source in [*sorted((ROOT / "src").glob("*.cpp")), *sorted(DRAFTS.glob("*.cpp"))]:
        for match in ENTRY.finditer(source.read_text(encoding="utf-8")):
            found.setdefault(match[1], (source, match[0]))
    return found


@cache
def descriptions() -> dict[str, str]:
    """The longest one-line description anyone wrote for each function."""
    found: dict[str, str] = {}
    for source in sorted((ROOT / "src").glob("*.[ch]*")):
        text = source.read_text(encoding="utf-8")
        for match in re.finditer(r"^void (\w+)\(uint8_t\*, recomp_context\*\); *// *(.+)$", text, re.M):
            if len(match[2]) > len(found.get(match[1], "")):
                found[match[1]] = match[2]
        for match in re.finditer(r"((?:^//.*\n)+)extern \"C\" void (\w+)\(", text, re.M):
            comment = " ".join(line.lstrip("/ ") for line in match[1].splitlines())
            found[match[2]] = comment[:160]
    return found


def called(body: str) -> list[str]:
    """Guest functions a body names, which every caller passes to frame.call or uses as an address."""
    return [name for name in re.findall(r"\b[a-z_]\w+\b", body) if name in bodies() or name.endswith("_recomp")]


def describe(symbol: str) -> str:
    where = bodies().get(symbol)
    state = "" if where is None else " [draft]" if where[0].parent == DRAFTS else f" [{where[0].name}]"
    return f"{symbol}{state} {descriptions().get(symbol, '')}".rstrip()


def words(address: int, count: int) -> list[int]:
    image = (ROOT / ROM).read_bytes()
    return list(struct.unpack_from(f">{count}I", image, address - OFFSET))


def text_at(address: int) -> str:
    if not 0x8007C6B0 <= address < 0x800A2BE0:
        return ""
    raw = (ROOT / ROM).read_bytes()[address - OFFSET:][:120].split(b"\0")[0]
    return raw.decode("ascii") if len(raw) > 1 and all(c in b"\t\n" or 32 <= c < 127 for c in raw) else ""


def show(symbol: str, brief: bool) -> None:
    if symbol not in bodies():
        raise SystemExit(f"{symbol}: no draft or source; try --code")
    source, body = bodies()[symbol]
    print(f"== {describe(symbol)}  ({source.relative_to(ROOT)})")
    callers = [name for name, (_, other) in bodies().items() if name != symbol and re.search(rf"\b{symbol}\b", other)]
    print("called by:", *(f"\n  {describe(name)}" for name in callers) or ["nobody by name (look for a table with --data)"])
    print("uses:", *(f"\n  {describe(name)}" for name in dict.fromkeys(called(body)) if name != symbol))
    for name in dict.fromkeys(re.findall(r"D_(8[0-9A-F]{7})", body)):
        if text := text_at(int(name, 16)):
            print(f"  D_{name} = {text!r}")
    if not brief:
        print(body)


def code(symbol: str) -> None:
    for source in sorted((ROOT / "RecompiledFuncs").glob("funcs_*.c")):
        text = source.read_text(encoding="utf-8")
        match = re.search(rf"^RECOMP_FUNC void {symbol}\(.*?^;}}", text, re.M | re.S)
        if match:
            print("\n".join(a or b for a, b in re.findall(r"^ *// (0x.*)$|^(L_\w+:)", match[0], re.M)))
            return
    raise SystemExit(f"{symbol} is not in RecompiledFuncs (already recovered, or native)")


@cache
def named_addresses() -> dict[int, str]:
    """What src/ calls each guest address: a variable, a text, a function or a place inside one."""
    found = {int(address, 16): name for address, name in re.findall(
        r"^\s*X\((0x[0-9A-F]+), (\w+)\)", (ROOT / "src/native_functions.h").read_text(encoding="utf-8"), re.M)}
    for header in ("guest_globals.h", "guest_texts.h"):
        text = (ROOT / "src" / header).read_text(encoding="utf-8")
        found |= {int(address, 16): name for name, address in re.findall(r"^inline constexpr \S+ (\w+)\{(0x[0-9A-F]+)\}", text, re.M)}
    for header in ("guest_entries.h", "guest_code.h"):
        text = (ROOT / "src" / header).read_text(encoding="utf-8")
        found |= {int(address, 16): name for name, address in re.findall(r"\b(\w+) = (0x8[0-9A-F]{7})\b", text)}
    return found


def resolve(item: str) -> int:
    """The address that a number or a name stands for."""
    if re.fullmatch(r"(?:0x)?8[0-9A-Fa-f]{7}", item):
        return int(item, 16)
    wanted = item.split("::")[-1]
    for address, name in named_addresses().items():
        if name == wanted:
            return address
    raise SystemExit(f"{item} is neither an address nor a name in src/native_functions.h or the src/guest_*.h headers")


def data(address: int, count: int) -> None:
    name = named_addresses().get(address, "")
    print(f"{address:08X} {name or 'has no name'}")
    if 0x80000400 <= address < 0x800A2BE0:
        for i, value in enumerate(words(address, count)):
            at = address + i * 4
            real = struct.unpack(">f", struct.pack(">I", value))[0]
            note = named_addresses().get(value) or text_at(value) or (f"{real:.6g}" if 1e-6 < abs(real) < 1e9 else "")
            print(f"{at:08X}: {value:08X}  {note!r}" if note else f"{at:08X}: {value:08X}")
    else:
        print("not in the ROM image: cleared at boot")
    spelled = re.compile(rf"(?:D_|0x){address:08X}\b" + (rf"|\b(?:globals|rom_text|entry|code)::{name}\b" if name else ""), re.I)
    for source in [*sorted((ROOT / "src").glob("*.[ch]*")), *sorted(DRAFTS.glob("*.cpp"))]:
        for number, line in enumerate(source.read_text(encoding="utf-8").splitlines(), 1):
            if spelled.search(line):
                print(f"{source.relative_to(ROOT)}:{number}: {line.strip()[:150]}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--brief", action="store_true", help="leave the body out")
    parser.add_argument("--code", action="store_true")
    parser.add_argument("--data", action="store_true")
    parser.add_argument("items", nargs="+")
    options = parser.parse_args()
    if options.data:
        data(resolve(options.items[0]), int(options.items[1], 0) if len(options.items) > 1 else 4)
    else:
        for symbol in options.items:
            code(symbol) if options.code else show(symbol, options.brief)
    return 0


if __name__ == "__main__":
    sys.exit(main())
