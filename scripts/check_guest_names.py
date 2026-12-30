#!/usr/bin/env python3
"""Check that src/ names the ROM's addresses and offsets instead of spelling them.

    python -B scripts/check_guest_names.py             # everything
    python -B scripts/check_guest_names.py src/game_car_draw.cpp ...

A finding is one of:
  function   a function or an entry of the registry that is named by its address
  address    a guest address written as a number outside the headers that name them
  offset     a field of a structure read or written at a number
  unknown    a name `unknown_...` that docs/reference/unknowns.md lacks, or lists
             although src/ no longer has it
A number that only looks like an address carries the words "not an address" in
its line's comment. docs/decompilation.md describes the rules.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# The headers whose purpose is to give an address its name.
NAMING_HEADERS = {"guest_globals.h", "guest_texts.h", "guest_code.h", "guest_entries.h", "native_functions.h", "guest_call.h"}
GENERATED = {"aspMain.cpp"}

NUMBER = r"(?:0[xX][0-9A-Fa-f]+|\d+)"
ADDRESS = re.compile(r"\b0[xX]80[0-7][0-9A-Fa-f]{5}[uU]?\b")
ADDRESS_NAME = re.compile(r"\b(?:func|sub|D|data)_80[0-9A-Fa-f]{6}\b")
# Which argument of an access is its offset, and which its base.
ACCESS = re.compile(r"\b(MEM_(?:W|WU|H|HU|B|BU)|LD|SD|load_float|store_float|load_double|store_double|load_unaligned|"
                    r"store_unaligned|ADD32)\(")
OFFSET_PLACE = {"LD": 0, "SD": 1}
INTEGER = r"(?:u?int(?:8|16|32|64)_t|unsigned|int|gpr)"
WRAPPER = re.compile(rf"(?:(?:wdc::guest::|guest::)?{INTEGER}|static_cast<{INTEGER}>)?\(")
ARRAY_STEPS = {1, 2, 4, 8}  # an index times the size of a scalar


def without_comments(text: str) -> str:
    """The text with comments and string contents blanked, positions unchanged."""
    def blank(match: re.Match[str]) -> str:
        return re.sub(r"[^\n]", " ", match[0])
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])\'', blank, text, flags=re.S)


def arguments(text: str, start: int) -> tuple[list[str], int]:
    """The arguments of a call whose parenthesis opens just before `start`."""
    depth, begin, found = 0, start, []
    for at in range(start, len(text)):
        character = text[at]
        if character in "([{":
            depth += 1
        elif character in ")]}":
            if depth == 0:
                found.append(" ".join(text[begin:at].split()))
                return found, at
            depth -= 1
        elif character == "," and depth == 0:
            found.append(" ".join(text[begin:at].split()))
            begin = at + 1
    return found, len(text)


def terms(expression: str) -> list[str]:
    """The operands of an expression's top-level sums, choices included."""
    depth, begin, found = 0, 0, []
    for at, character in enumerate(expression):
        if character in "([{":
            depth += 1
        elif character in ")]}":
            depth -= 1
        elif depth == 0 and character in "+-?:" and expression[at - 1:at + 1] != "::" and expression[at:at + 2] != "::":
            found.append(expression[begin:at].strip())
            begin = at + 1
    found.append(expression[begin:].strip())
    return [term for term in found if term]


def factors(term: str) -> list[str]:
    """The operands of a product, whose own parentheses stay whole."""
    depth, begin, found = 0, 0, []
    for at, character in enumerate(term):
        if character in "([{":
            depth += 1
        elif character in ")]}":
            depth -= 1
        elif depth == 0 and character == "*":
            found.append(term[begin:at].strip())
            begin = at + 1
    return [*found, term[begin:].strip()]


def unwrapped(expression: str) -> str:
    """The expression without the parentheses and integer casts around the whole of it."""
    expression = expression.strip()
    while match := WRAPPER.match(expression):
        given, end = arguments(expression, match.end())
        if len(given) != 1 or end != len(expression) - 1:  # its parenthesis closes earlier: "(a) + (b)"
            break
        expression = given[0]
    return expression


def number(term: str) -> int | None:
    """The value of a literal, or None for anything else."""
    return int(term.rstrip("uUlL"), 0) if re.fullmatch(NUMBER + r"[uUlL]*", term) else None


def raw_offset(expression: str, zero_too: bool) -> bool:
    """Whether an offset has a number where a field's name belongs."""
    expression = unwrapped(expression)
    operands = terms(expression)
    for term in operands:
        inner = unwrapped(term)
        if inner != term:
            if raw_offset(inner, zero_too and len(operands) == 1):
                return True
            continue
        value = number(term)
        if value is not None and (value != 0 or (zero_too and len(operands) == 1)):
            return True
        product = factors(term)
        if len(product) > 1 and any(number(unwrapped(factor)) not in ARRAY_STEPS | {None} for factor in product):
            return True
    return False


def field_readers(text: str) -> dict[str, set[int]]:
    """Helpers of one line that read a field: their names, and which parameters are offsets."""
    found: dict[str, set[int]] = {}
    define = re.compile(r"(?:\bauto (\w+) = \[[^\]]*\]\s*|\b(\w+))\(([^(){};]*)\)[^;{}\n]*\{([^\n]*)")
    for match in define.finditer(text):
        name, body = match[1] or match[2], match[4]
        if name in {"if", "for", "while", "switch", "catch"}:
            continue
        for index, parameter in enumerate(match[3].split(",")):
            named = re.search(r"\b(?:int|int32_t|uint32_t) (\w+)(?: = [\w:.]+)?\s*$", parameter)
            if not named:
                continue
            for access in ACCESS.finditer(body):
                if access[1] == "ADD32":
                    continue
                given, _ = arguments(body, access.end())
                place = OFFSET_PLACE.get(access[1], 0 if access[1].startswith("MEM") else 2)
                if len(given) > place and given[place] == named[1]:
                    found.setdefault(name, set()).add(index)
    return found


def findings(path: Path) -> list[tuple[int, str, str]]:
    raw = path.read_text(encoding="utf-8")
    text = without_comments(raw)
    lines = raw.split("\n")
    line_of = lambda at: text.count("\n", 0, at) + 1
    found: list[tuple[int, str, str]] = []
    for match in ADDRESS_NAME.finditer(text):
        found.append((line_of(match.start()), "function", match[0]))
    if path.name in NAMING_HEADERS:
        return found
    for match in ADDRESS.finditer(raw):
        line = line_of(match.start())
        if "not an address" not in lines[line - 1]:
            found.append((line, "address", match[0]))

    readers = field_readers(text)
    for match in ACCESS.finditer(text):
        given, end = arguments(text, match.end())
        kind = match[1]
        shown = " ".join(text[match.start():end + 1].split())
        if kind == "ADD32":
            if len(given) != 2:
                continue
            target = re.search(r"([\w.>()-]+) = $", text[max(0, match.start() - 60):match.start()])
            if target and target[1] == given[0]:  # a cursor steps on
                if re.fullmatch(r"-?" + NUMBER, given[1]) and abs(int(given[1], 0)) in ARRAY_STEPS:
                    continue
            if re.fullmatch(r"globals::\w+\(rdram\)", given[0]):  # a counter's value, not a pointer
                continue
            if raw_offset(given[1], False):
                found.append((line_of(match.start()), "offset", shown))
            continue
        place = OFFSET_PLACE.get(kind, 0 if kind.startswith("MEM") else 2)
        if kind in {"MEM_B", "MEM_BU"} and re.fullmatch(r"[a-z] [+-] 1", given[0]):  # a string's next character
            continue
        if len(given) > place and raw_offset(given[place], kind not in {"LD", "SD"}):  # these also store two array elements at once
            found.append((line_of(match.start()), "offset", shown))
    for name, places in readers.items():
        for match in re.finditer(r"(?<![\w.>:])" + name + r"\(", text):
            given, end = arguments(text, match.end())
            for place in places:
                if len(given) > place and raw_offset(given[place], True) and not re.search(r"\b(?:int|int32_t|uint32_t) \w+", given[place]):
                    found.append((line_of(match.start()), "offset", " ".join(text[match.start():end + 1].split())))
    return sorted(set(found))


def registry_findings(root: Path) -> list[str]:
    names = re.findall(r"^\s*X\(0x[0-9A-Fa-f]+, (\w+)\)", (root / "src/native_functions.h").read_text(encoding="utf-8"), re.M)
    return [name for name in names if re.search(r"_?[0-9A-Fa-f]*80[0-7][0-9A-Fa-f]{5}$", name)]


def unknown_findings(root: Path) -> list[str]:
    """Names of things nobody understands must be on the list, and only those."""
    used = set()
    for path in sorted((root / "src").glob("*.*")):
        if path.suffix in {".cpp", ".h"} and path.name not in GENERATED:
            used |= set(re.findall(r"\bunknown_[0-9A-F]+\w*", without_comments(path.read_text(encoding="utf-8"))))
    listed = set(re.findall(r"`(unknown_[0-9A-F]+\w*)`", (root / "docs/reference/unknowns.md").read_text(encoding="utf-8")))
    return [f"docs/reference/unknowns.md: unknown: {name} is not listed" for name in sorted(used - listed)] + \
        [f"docs/reference/unknowns.md: unknown: {name} is not in src/ any more" for name in sorted(listed - used)]


def main() -> int:
    chosen = [Path(name) for name in sys.argv[1:]]
    paths = chosen or sorted(path for path in (ROOT / "src").glob("*.*") if path.suffix in {".cpp", ".h"})
    count = 0
    for path in paths:
        if path.name in GENERATED:
            continue
        for line, kind, what in findings(path):
            print(f"{path.relative_to(ROOT) if path.is_absolute() else path}:{line}: {kind}: {what}")
            count += 1
    if not chosen:
        for name in registry_findings(ROOT):
            print(f"src/native_functions.h: function: {name}")
            count += 1
        for problem in unknown_findings(ROOT):
            print(problem)
            count += 1
    if count:
        print(f"{count} places spell an address or an offset that needs a name.")
        return 1
    print(f"Guest names passed for {len(paths)} sources.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
