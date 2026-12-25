"""List the drawn sections of every course in the ROM for the visibility tests.

The output stays in the build directory. It is big-endian u32: the number of
courses, then for each its section count and, in ring order, each section's
0x24 bytes as packed (pointers are still file offsets) and its model's point count.
"""
import struct
import sys
import zlib
from pathlib import Path

TRACKS, RECORDS, RECORD_BYTES, RECORD_ROM = 13, 0x80090950, 0x44, 0x14
SECTION_GROUP, SECTION_BYTES, FILE_BYTES = 0x34, 0x24, 0x0C


def word(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def unpack(rom, start):
    """A packed file: its size, the unpacked size, then even-aligned zlib blocks."""
    at, end, out = start + 8, start + word(rom, start), bytearray()
    while at < end:
        length = word(rom, at)
        out += zlib.decompress(rom[at + 4:at + 4 + length])
        at += (4 + length + 1) & ~1
    if len(out) != word(rom, start + 4):
        raise SystemExit(f"Packed file at {start:#x} has an unexpected size")
    return bytes(out)


def courses(rom):
    for track in range(TRACKS):
        start = word(rom, RECORDS - 0x80000400 + 0x1000 + track * RECORD_BYTES + RECORD_ROM)
        shared = unpack(rom, start)
        files_start = start + ((word(rom, start) + 1) & ~1)
        lists, course_count, files = struct.unpack_from(">III", shared, SECTION_GROUP + 8)
        for course in range(course_count):
            count, numbers = struct.unpack_from(">II", shared, word(shared, lists + course * 4))
            sections = []
            for number in struct.unpack_from(f">{count}H", shared, numbers):
                file, _, at = struct.unpack_from(">III", shared, files + number * FILE_BYTES)
                data = unpack(rom, files_start + file)
                sections.append(data[at:at + SECTION_BYTES] + data[word(data, at + 8) + 4:][:4])
            yield sections


def main():
    found = list(courses(Path(sys.argv[1]).read_bytes()))
    output = struct.pack(">I", len(found))
    for sections in found:
        output += struct.pack(">I", len(sections)) + b"".join(sections)
    Path(sys.argv[2]).write_bytes(output)


if __name__ == "__main__":
    main()
