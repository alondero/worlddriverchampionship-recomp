import json
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

from tools import png, texture_pack


def tile(fmt, siz, line=1, tmem=0, palette=0):
    return dict(fmt=fmt, siz=siz, line=line, tmem=tmem, palette=palette)


class TexturePackToolTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def test_decodes_formats_and_swapped_rows(self):
        tmem = bytearray(4096)
        struct.pack_into(">4H", tmem, 0, 0xF801, 0x07C1, 0x003F, 0xFFFE)
        struct.pack_into(">4H", tmem, 8, 0x003F, 0xFFFE, 0xF801, 0x07C1)  # an odd row
        red, green, blue, clear = (255, 0, 0, 255), (0, 255, 0, 255), (0, 0, 255, 255), (255, 255, 255, 0)
        row = bytes(sum((red, green, blue, clear), ()))
        self.assertEqual(texture_pack.decode(tmem, tile(0, 2), 4, 2, "None"), row * 2)
        tmem[16:18] = b"\x1F\xA0"
        self.assertEqual(texture_pack.decode(tmem, tile(4, 0, tmem=2), 2, 1, "None"), bytes([17] * 4 + [255] * 4))
        self.assertEqual(texture_pack.decode(tmem, tile(3, 1, tmem=2), 2, 1, "None"),
                         bytes([17, 17, 17, 255, 170, 170, 170, 0]))
        tmem[24:26], tmem[2048 + 24:2048 + 26] = b"\x01\x02", b"\x03\x04"
        self.assertEqual(texture_pack.decode(tmem, tile(0, 3, tmem=3), 1, 1, "None"), bytes([1, 2, 3, 4]))

    def test_looks_colors_up_in_the_palette(self):
        tmem = bytearray(4096)
        tmem[0] = 0x21
        struct.pack_into(">H", tmem, 2048 + 8 * 0x52, 0xF801)
        struct.pack_into(">H", tmem, 2048 + 8 * 0x51, 0x8040)
        struct.pack_into(">H", tmem, 2048 + 8 * 0x21, 0x003F)
        self.assertEqual(texture_pack.decode(tmem, tile(2, 0, palette=5), 2, 1, "RGBA16")[:4], bytes([255, 0, 0, 255]))
        self.assertEqual(texture_pack.decode(tmem, tile(2, 0, palette=5), 2, 1, "IA16")[4:], bytes([128, 128, 128, 64]))
        self.assertEqual(texture_pack.decode(tmem, tile(2, 1), 1, 1, "RGBA16"), bytes([0, 0, 255, 255]))

    def test_names_pictures_and_keeps_finished_ones(self):
        dump, pack = self.root / "dump", self.root / "pack"
        dump.mkdir()
        plain, indexed, broken, hostile = "1" * 16, "2" * 16, "3" * 16, "5" * 16
        for name, extra in ((plain, {}), (hostile, {"indexHash": "../out"}), (indexed, {"indexHash": "4" * 16, "tlut": "RGBA16"}), (broken, {"width": 0})):
            facts = dict(tile=tile(0, 2), width=4, height=2, tlut="None") | extra
            (dump / f"{name}.v5.tile.json").write_text(json.dumps(facts))
            (dump / f"{name}.v5.tmem").write_bytes(bytes(4096))
        self.assertEqual(texture_pack.convert(dump, pack), (3, [f"{broken}.v5"]))
        self.assertEqual(sorted(path.stem for path in pack.iterdir()), [plain, "4" * 16, hostile])
        self.assertFalse((self.root / "out.png").exists())  # only a hash names a file
        (pack / f"{plain}.png").write_bytes(b"an artist's")
        self.assertEqual(texture_pack.convert(dump, pack)[0], 0)
        self.assertEqual((pack / f"{plain}.png").read_bytes(), b"an artist's")


class PngTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def test_reads_what_it_writes(self):
        pixels = bytes(i * 7 & 255 for i in range(5 * 3 * 4))
        png.write(self.root / "a.png", 5, 3, 4, pixels)
        self.assertEqual(png.read(self.root / "a.png"), (5, 3, 4, pixels))

    def test_reads_every_row_filter(self):
        # Each filtered row of this picture decodes to the same bytes.
        want = bytes([10, 20, 30, 40, 60, 90])
        rows = [b"\0" + want, b"\1" + bytes([10, 20, 30, 30, 40, 60]), b"\2" + bytes(6),
                b"\3" + bytes([5, 10, 15, 15, 20, 30]), b"\4" + bytes(6)]
        write = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
        (self.root / "f.png").write_bytes(png.SIGNATURE + write(b"IHDR", struct.pack(">IIBBBBB", 2, 5, 8, 2, 0, 0, 0))
                                          + write(b"IDAT", zlib.compress(b"".join(rows))) + write(b"IEND", b""))
        self.assertEqual(png.read(self.root / "f.png")[3], want * 5)

    def test_measures_the_changed_share_of_a_region(self):
        before, after = bytearray(10 * 10 * 3), bytearray(10 * 10 * 3)
        for y in range(5):
            for x in range(10):
                after[(y * 10 + x) * 3 + 1] = 100
        after[99 * 3] = 20  # below the threshold
        png.write(self.root / "a.png", 10, 10, 3, before)
        png.write(self.root / "b.png", 10, 10, 3, after)
        share = lambda *region: png.changed_share(self.root / "a.png", self.root / "b.png", region)
        self.assertEqual((share(0, 0, 1, 1), share(0, 0, 1, 0.5), share(0, 0.5, 1, 1)), (0.5, 1, 0))


if __name__ == "__main__":
    unittest.main()
