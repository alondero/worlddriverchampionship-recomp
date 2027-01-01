"""Turn a texture dump of the player into pictures that are already a texture pack.

The player writes a dump to <data folder>/texture-dump with WDC_DUMP_TEXTURES=1.
Each picture gets the name that the player looks for. A texture with a palette
is named after its texels alone, so that the game can go on repainting the
palette: the player gives the replacement the palette's shade.
"""
import argparse
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))  # also when imported as tools.*
import png

TMEM_BYTES, PALETTES = 4096, 2048
RGBA, YUV, CI, IA, INTENSITY = range(5)


def rgba16(value):
    channels = [(value >> shift & 31) * 255 // 31 for shift in (11, 6, 1)]
    return (*channels, 255 * (value & 1))


def ia16(value):
    return (value >> 8,) * 3 + (value & 255,)


def decode(tmem, tile, width, height, tlut):
    """RGBA bytes of a dumped texture. The layout is that of RT64's TextureDecoder.hlsli."""
    fmt, size = tile["fmt"], tile["siz"]
    wide = fmt == RGBA and size == 3
    mask = PALETTES - 1 if wide or tlut != "None" else TMEM_BYTES - 1
    pixels = bytearray()
    for y in range(height):
        for x in range(width):
            row = (tile["tmem"] + y * tile["line"]) * 8
            at = row + (x << (2 if wide else size) >> 1)
            # Odd rows hold the halves of each 64-bit word in the other order.
            byte = lambda offset, high=0: tmem[((at + offset) ^ (4 if y & 1 else 0)) & mask | high]
            half = byte(0) >> (0 if x & 1 else 4) & 15
            if tlut != "None":
                entry = PALETTES + 8 * ((tile["palette"] & 15) * 16 + half if size == 0 else byte(0))
                value = tmem[entry] << 8 | tmem[entry + 1]
                pixel = rgba16(value) if tlut == "RGBA16" else ia16(value)
            elif size == 0:
                value = (tile["palette"] & 15) * 16 + half if fmt == CI else half * 17
                pixel = ((half >> 1) * 255 // 7,) * 3 + (255 * (half & 1),) if fmt == IA else (value,) * 4
            elif size == 1:
                pixel = ((byte(0) >> 4) * 17,) * 3 + ((byte(0) & 15) * 17,) if fmt == IA else (byte(0),) * 4
            elif size == 2:
                value = byte(0) << 8 | byte(1)
                pixel = rgba16(value) if fmt == RGBA else ia16(value) if fmt == IA else (byte(0), byte(1)) * 2
            elif wide:
                pixel = (byte(0), byte(1), byte(0, PALETTES), byte(1, PALETTES))
            else:
                offset = 0 if x & 1 else 2
                pixel = (byte(offset), byte(offset + 1)) * 2
            pixels += bytes(pixel)
    return bytes(pixels)


def convert(dump, output):
    """Write the pictures of a dump, and return how many, with the files left out."""
    output.mkdir(parents=True, exist_ok=True)
    written, skipped = 0, []
    for description in sorted(dump.glob("*.tile.json")):
        name = description.name.removesuffix(".tile.json")
        try:
            facts = json.loads(description.read_text(encoding="utf-8"))
            tmem = (dump / f"{name}.tmem").read_bytes()
            width, height = facts["width"], facts["height"]
            if len(tmem) != TMEM_BYTES or not (0 < width <= 1024 and 0 < height <= 1024) or facts["tile"]["fmt"] == YUV:
                raise ValueError
            pixels = decode(tmem, facts["tile"], width, height, facts["tlut"])
        except (OSError, ValueError, KeyError, TypeError):
            skipped.append(name)
            continue
        # A dump may come from someone else: only a hash may name a file.
        by_index = facts.get("indexHash")
        known = isinstance(by_index, str) and re.fullmatch(r"[0-9a-fA-F]{16}", by_index)
        target = output / f"{by_index if known else name.split('.')[0]}.png"
        if not target.exists():  # an artist may have begun on it
            png.write(target, width, height, 4, pixels)
            written += 1
    return written, skipped


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dump", type=Path, help="the player's texture-dump folder")
    parser.add_argument("output", type=Path, help="a folder for the pictures, such as <data folder>/texture-packs/my-pack")
    args = parser.parse_args()
    if not args.dump.is_dir():
        parser.error(f"{args.dump} is not a folder")
    written, skipped = convert(args.dump, args.output)
    print(f"Wrote {written} pictures to {args.output}")
    if skipped:
        print(f"Left out {len(skipped)} that cannot be read: {', '.join(skipped[:5])}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
