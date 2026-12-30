"""Derive a calling signature for every ROM function from its machine code.

The draft oracle needs to know which argument registers a function reads, how
many stack words it takes, and which result registers a caller uses. Nothing
here is written down by hand: backwards register liveness over the ROM's own
branches gives the live arguments, and liveness after each call gives the used
results. Output is one X-macro row per function for tests/oracle/oracle.cpp.
"""
from __future__ import annotations

import argparse
import struct
import tomllib
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ROM = "World Driver Championship (USA).z64"
SP, RA = 29, 31
FPR = 32          # register numbers 32..63 name f0..f31
HILO, FLAG = 64, 65
F12, F14 = FPR + 12, FPR + 14
ARGUMENTS = (4, 5, 6, 7, F12, F14)
CALLER_SAVED = {*range(1, 16), 24, 25, RA, *range(FPR, FPR + 20), HILO, FLAG}
# Functions that home their variadic arguments; only the named ones count.
VARIADIC = {0x8006F63C: {4}, 0x80074274: {4, 5}}


def signed16(word: int) -> int:
    return (word & 0x7FFF) - (word & 0x8000)


def double(register: int) -> set[int]:
    return {FPR + (register & ~1), FPR + (register | 1)}


def registers(word: int) -> tuple[set[int], set[int]]:
    """The registers an instruction reads and writes."""
    op, rs, rt = word >> 26, word >> 21 & 31, word >> 16 & 31
    rd, sa, function = word >> 11 & 31, word >> 6 & 31, word & 63
    reads: set[int] = set()
    writes: set[int] = set()
    if op == 0:  # SPECIAL
        if function in (0, 2, 3, 56, 58, 59, 60, 62, 63):  # shifts by a constant
            reads, writes = {rt}, {rd}
        elif function == 8:  # jr
            reads = {rs}
        elif function == 9:  # jalr
            reads, writes = {rs}, {rd}
        elif function in (16, 18):  # mfhi, mflo
            reads, writes = {HILO}, {rd}
        elif function in (17, 19):  # mthi, mtlo
            reads, writes = {rs}, {HILO}
        elif 24 <= function <= 31:  # multiply and divide
            reads, writes = {rs, rt}, {HILO}
        elif function not in (12, 13, 15):  # syscall, break, sync
            reads, writes = {rs, rt}, {rd}
    elif op == 1:  # REGIMM
        reads, writes = {rs}, {RA} if rt & 16 else set()
    elif op == 3:  # jal
        writes = {RA}
    elif op in (4, 5, 20, 21):  # beq, bne
        reads = {rs, rt}
    elif op in (6, 7, 22, 23):  # blez, bgtz
        reads = {rs}
    elif op == 15:  # lui
        writes = {rt}
    elif 8 <= op <= 14 or op in (24, 25):  # immediate arithmetic
        reads, writes = {rs}, {rt}
    elif 32 <= op <= 39 or op in (26, 27, 55):  # integer loads
        reads, writes = {rs}, {rt}
        if op in (34, 38):  # lwl, lwr keep part of the destination
            reads.add(rt)
    elif 40 <= op <= 46 or op == 63:  # integer stores
        reads = {rs, rt}
    elif op == 49:  # lwc1
        reads, writes = {rs}, {FPR + rt}
    elif op == 53:  # ldc1
        reads, writes = {rs}, double(rt)
    elif op == 57:  # swc1
        reads = {rs, FPR + rt}
    elif op == 61:  # sdc1
        reads = {rs} | double(rt)
    elif op == 16:  # COP0
        if rs in (0, 1):
            writes = {rt}
        elif rs in (4, 5):
            reads = {rt}
    elif op == 17:  # COP1
        if rs in (0, 1):  # mfc1, dmfc1
            reads, writes = {FPR + rd} if rs == 0 else double(rd), {rt}
        elif rs == 2:  # cfc1
            writes = {rt}
        elif rs in (4, 5):  # mtc1, dmtc1
            reads, writes = {rt}, {FPR + rd} if rs == 4 else double(rd)
        elif rs == 6:  # ctc1
            reads = {rt}
        elif rs == 8:  # bc1
            reads = {FLAG}
        else:
            source = double if rs in (17, 21) else lambda register: {FPR + register}
            if function >= 48:  # compare
                reads, writes = source(rd) | source(rt), {FLAG}
            elif function <= 3:
                reads, writes = source(rd) | source(rt), source(sa)
            elif function in (33, 37):  # to double or long
                reads, writes = source(rd), double(sa)
            elif function in (32, 36, 12, 13, 14, 15):  # to single or word
                reads, writes = source(rd), {FPR + sa}
            else:
                reads, writes = source(rd), source(sa)
    return reads - {0}, writes - {0}


class Function:
    """Control flow of one symbol. `flow` maps a branch's address to its kind."""

    def __init__(self, rom: "Rom", name: str, address: int, size: int):
        self.name, self.low, self.high, self.size = name, address, address + size, size
        self.frame = 0
        self.calls: dict[int, int] = {}
        self.flow: dict[int, tuple] = {}
        for pc in range(self.low, self.high, 4):
            word = rom.word(pc)
            op, rs, rt = word >> 26, word >> 21 & 31, word >> 16 & 31
            target = (pc & 0xF0000000) | (word & 0x3FFFFFF) << 2
            if not self.frame and word >> 16 == 0x27BD and word & 0x8000:
                self.frame = -signed16(word)
            if op == 3:
                self.calls[pc] = target
                self.flow[pc] = ("call",)
            elif op == 2:
                self.flow[pc] = ("jump", (target,), False)
            elif op == 0 and word & 63 == 8:
                targets = () if rs == RA else self.jump_table(rom, pc)
                self.flow[pc] = ("jump", targets, False) if targets else ("return",)
            elif op == 0 and word & 63 == 9:
                self.flow[pc] = ("indirect",)
            elif (op in (4, 5, 6, 7, 20, 21, 22, 23) or op == 1 and rt & 12 == 0
                    or op == 17 and rs == 8):
                target = pc + 4 + signed16(word) * 4
                always = op == 4 and word >> 16 & 0x3FF == 0
                likely = op >= 20 or op == 1 and rt & 2 or op == 17 and rt & 2
                self.flow[pc] = ("jump", (target,), False) if always else (
                    "branch", target, bool(likely))
        self.unread_homes = self.find_unread_homes(rom)

    def jump_table(self, rom: "Rom", pc: int) -> tuple[int, ...]:
        """Targets of a `jr` through a table: lui, addu, lw, bounded by sltiu."""
        register, base, low, high, bound = rom.word(pc) >> 21 & 31, None, None, None, None
        for at in range(pc - 4, max(self.low, pc - 0x5C) - 4, -4):
            word = rom.word(at)
            op, rt = word >> 26, word >> 16 & 31
            if low is None and op == 35 and rt == register:
                low, base = signed16(word), word >> 21 & 31
            elif low is not None and high is None and op == 15 and rt in (1, base):
                high = (word & 0xFFFF) << 16
            if bound is None and op == 11:
                bound = word & 0xFFFF
        if high is None:
            return ()
        targets: list[int] = []
        while bound is None or len(targets) < bound:
            target = rom.word((high + low & 0xFFFFFFFF) + 4 * len(targets))
            if not self.low <= target < self.high or target & 3:
                break
            targets.append(target)
        return tuple(targets)

    def find_unread_homes(self, rom: "Rom") -> dict[int, int]:
        """Argument home stores whose slot is never read: not a real use."""
        read = set()
        stores = {}
        for pc in range(self.low, self.high, 4):
            word = rom.word(pc)
            op, rs, rt, slot = word >> 26, word >> 21 & 31, word >> 16 & 31, (signed16(word) - self.frame) / 4
            if rs != SP:
                continue
            if (op in range(32, 40) or op in (9, 49, 53, 55)) and rt != SP:
                read |= {slot // 1, slot // 1 + (op in (53, 55))}
            elif op == 43 and 4 <= rt <= 7 and slot == rt - 4:
                stores[pc] = rt
        return {pc: rt for pc, rt in stores.items() if rt - 4 not in read}

    def reachable(self) -> set[int]:
        """Code the entry point leads to; a symbol can also hold later siblings."""
        seen: set[int] = set()
        pending = [self.low]
        while pending:
            pc = pending.pop()
            if pc in seen or not self.low <= pc < self.high:
                continue
            seen.add(pc)
            kind, *rest = self.flow.get(pc, ("next",))
            if kind == "next" or pc in self.calls:
                pending.append(pc + 4)
                continue
            seen.add(pc + 4)
            if kind == "jump":
                pending += rest[0]
            elif kind == "branch":
                pending += [rest[0], pc + 8]
        return seen

    def stack_arguments(self, rom: "Rom") -> int:
        """Words read beyond the four register arguments."""
        words = 0
        for pc in sorted(self.reachable()):
            word = rom.word(pc)
            if word >> 26 in (32, 33, 35, 36, 37, 49, 53, 55) and word >> 21 & 31 == SP:
                offset = signed16(word) - self.frame
                if offset >= 16:
                    words = max(words, offset // 4 - 3)
        return words


class Rom:
    def __init__(self, image: bytes, symbols: dict):
        section = symbols["section"][0]
        self.image, self.offset = image, section["vram"] - section["rom"]
        self.functions = {
            entry["vram"]: Function(self, entry["name"], entry["vram"], entry["size"])
            for entry in section["functions"]}
        self.live: dict[int, set[int]] = {address: set() for address in self.functions}
        self.results: dict[int, set[int]] = {address: set() for address in self.functions}
        while self.pass_over():
            pass

    def word(self, address: int) -> int:
        return struct.unpack_from(">I", self.image, address - self.offset)[0]

    def pass_over(self) -> bool:
        """One round of interprocedural liveness; true while anything changes."""
        before = sum(map(len, self.live.values())) + sum(map(len, self.results.values()))
        for address, function in self.functions.items():
            entry = self.entry_liveness(address, function)
            self.live[address] = VARIADIC.get(address, entry & set(ARGUMENTS))
        return before != sum(map(len, self.live.values())) + sum(map(len, self.results.values()))

    def entry_liveness(self, address: int, function: Function) -> set[int]:
        live: dict[int, set[int]] = {}

        def at(pc: int) -> set[int]:
            if function.low <= pc < function.high:
                return live.get(pc, set())
            return self.live.get(pc, set())

        changed = True
        while changed:
            changed = False
            for pc in range(function.high - 4, function.low - 4, -4):
                flow = function.flow.get(pc)
                if flow is None:
                    out = at(pc + 4)
                else:
                    reads, writes = registers(self.word(pc + 4)) if pc + 4 < function.high else (set(), set())
                    slot = lambda after: reads | (after - writes)  # noqa: E731
                    if flow[0] == "return":
                        out = slot(self.results[address])
                    elif flow[0] == "jump":
                        out = slot(set().union(*map(at, flow[1])))
                    elif flow[0] == "branch":
                        out = slot(at(flow[1])) | at(pc + 8) if flow[2] else slot(at(flow[1]) | at(pc + 8))
                    else:
                        after = at(pc + 8)
                        callee = function.calls.get(pc)
                        if callee in self.results:
                            self.results[callee] |= after & {2, 3, FPR, FPR + 1}
                        out = slot(self.live.get(callee, set()) | after - CALLER_SAVED)
                reads, writes = registers(self.word(pc))
                if pc in function.unread_homes:
                    reads = reads - {function.unread_homes[pc]}
                now = reads | (out - writes)
                if now != live.get(pc):
                    live[pc] = now
                    changed = True
        return live.get(function.low, set())


def load(root: Path = ROOT) -> Rom:
    symbols = tomllib.loads((root / "worlddriverchampionship.syms.toml").read_text(encoding="utf-8"))
    return Rom((root / ROM).read_bytes(), symbols)


@cache
def runtime_names() -> frozenset[str]:
    """SDK functions that N64Recomp hands to the runtime under another symbol."""
    symbols = tomllib.loads((ROOT / "rom-symbols.toml").read_text(encoding="utf-8"))["symbols"]
    return frozenset(name for name in symbols.values() if not name.startswith("wdc_"))


def entry_symbol(name: str) -> str:
    """The C++ symbol of a guest function, as the player and drafts spell it."""
    return name + "_recomp" if name in runtime_names() else name


def table(rom: Rom, native: dict[str, int]) -> str:
    """Rows of the X-macro; `native` is 1 for a draft and 2 for recovered source."""
    rows = []
    for address, function in rom.functions.items():
        live = sum(1 << bit for bit, register in enumerate(ARGUMENTS) if register in rom.live[address])
        stack = 0 if address in VARIADIC else function.stack_arguments(rom)
        results = sum(1 << bit for bit, register in enumerate((2, 3, FPR)) if register in rom.results[address])
        symbol = entry_symbol(function.name)
        rows.append(f"X({address:#010x}, {symbol}, {function.size:#x}, {live:#x}, {stack}, {results}, "
                    f"{native.get(symbol, 0)})\n")
    return "".join(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", nargs="+", type=Path, help="C++ files whose guest entries are tested")
    parser.add_argument("--output", type=Path, required=True)
    options = parser.parse_args()
    from drafts import DRAFTS, definitions
    native = {symbol: 1 if source.resolve().parent == DRAFTS else 2
              for source in options.sources for symbol in definitions(source)}
    options.output.write_text(table(load(), native), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
