"""Read and write the plain PNG files that the other tools make, without a package."""
import math
import struct
import zlib

SIGNATURE = b"\x89PNG\r\n\x1a\n"
CHANNELS = {0: 1, 2: 3, 4: 2, 6: 4}


def encode(width, height, pixels, channels=4):
    """The bytes of a file with 8-bit rows of 3 (RGB) or 4 (RGBA) channels, top row first."""
    stride = width * channels
    if channels not in (3, 4) or len(pixels) != stride * height:
        raise ValueError("pixels do not match the size of the picture")

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + bytes(pixels[y * stride:(y + 1) * stride]) for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 2 if channels == 3 else 6, 0, 0, 0)
    return SIGNATURE + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


def write(path, width, height, channels, pixels):
    """Write the same to a file."""
    path.write_bytes(encode(width, height, pixels, channels))


def read(path):
    """Width, height, channels and the 8-bit pixels of a picture without a palette or interlacing."""
    data = path.read_bytes()
    if not data.startswith(SIGNATURE):
        raise ValueError(f"{path} is not a PNG")
    at, compressed, header = len(SIGNATURE), b"", None
    while at + 8 <= len(data):
        size, kind = struct.unpack_from(">I4s", data, at)
        body = data[at + 8:at + 8 + size]
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            compressed += body
        at += size + 12
    if header is None or header[3] not in CHANNELS or header[2] not in (8, 16) or header[6]:
        raise ValueError(f"{path} has a PNG format that is not supported")
    width, height, depth, color = header[:4]
    channels = CHANNELS[color]
    step = channels * depth // 8
    stride = width * step
    raw = zlib.decompress(compressed)
    pixels, above = bytearray(), bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        method, row = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        if method == 1:
            for i in range(step, stride):
                row[i] = (row[i] + row[i - step]) & 255
        elif method == 2:
            row = bytearray((a + b) & 255 for a, b in zip(row, above))
        elif method == 3:
            for i in range(stride):
                row[i] = (row[i] + ((row[i - step] if i >= step else 0) + above[i]) // 2) & 255
        elif method == 4:
            for i in range(stride):
                left, up, corner = row[i - step] if i >= step else 0, above[i], above[i - step] if i >= step else 0
                near = left + up - corner
                a, b, c = abs(near - left), abs(near - up), abs(near - corner)
                row[i] = (row[i] + (left if a <= b and a <= c else up if b <= c else corner)) & 255
        pixels += row
        above = row
    return width, height, channels, bytes(pixels[::2] if depth == 16 else pixels)


def changed_share(first, second, region=(0, 0, 1, 1), threshold=24):
    """The share of a region's pixels that differ by more than `threshold` in some color channel."""
    width, height, channels, before = read(first)
    size = read(second)
    if size[:3] != (width, height, channels):
        raise ValueError(f"{first} and {second} have different sizes")
    after, colors = size[3], min(channels, 3) if channels != 2 else 1
    left, top, right, bottom = region
    columns = range(int(width * left), max(int(width * right), int(width * left) + 1))
    rows = range(int(height * top), max(int(height * bottom), int(height * top) + 1))
    changed = 0
    for y in rows:
        for x in columns:
            at = (y * width + x) * channels
            changed += any(abs(before[at + c] - after[at + c]) > threshold for c in range(colors))
    return changed / (len(rows) * len(columns))


def grey(path, columns=160):
    """Rows of brightness from 0 to 1, each the mean of a square of the picture, `columns` wide."""
    width, height, channels, pixels = read(path)
    side = max(1, width // columns)
    color = channels >= 3
    rows = []
    for top in range(0, height - side + 1, side):
        row = [0.0] * (width // side)
        for y in range(top, top + side):
            line = pixels[y * width * channels:(y + 1) * width * channels]
            if color:
                values = [(0.2126 * r + 0.7152 * g + 0.0722 * b) for r, g, b in zip(line[0::channels], line[1::channels], line[2::channels])]
            else:
                values = line[0::channels]
            for x in range(len(row)):
                row[x] += sum(values[x * side:(x + 1) * side])
        rows.append([value / (side * side * 255) for value in row])
    return rows


def luminance(rows):
    """The mean brightness, 0 to 1."""
    return sum(map(sum, rows)) / sum(map(len, rows))


def entropy(rows):
    """Bits of the brightness's distribution over 256 steps. A picture of one color has none."""
    counts = [0] * 256
    for row in rows:
        for value in row:
            counts[min(255, int(value * 256))] += 1
    total = sum(counts)
    return -sum(count / total * math.log2(count / total) for count in counts if count)


def similarity(first, second, side=8):
    """The mean structural similarity (SSIM) of squares of two pictures of `grey`: 1 for the same picture, about 0 for unrelated ones."""
    if [len(row) for row in first] != [len(row) for row in second]:
        raise ValueError("pictures of different sizes have no similarity")
    values = []
    for top in range(0, len(first) - side + 1, side // 2):
        for left in range(0, len(first[0]) - side + 1, side // 2):
            a = [value for row in first[top:top + side] for value in row[left:left + side]]
            b = [value for row in second[top:top + side] for value in row[left:left + side]]
            n = len(a)
            mean_a, mean_b = sum(a) / n, sum(b) / n
            var_a, var_b = sum(x * x for x in a) / n - mean_a ** 2, sum(x * x for x in b) / n - mean_b ** 2
            both = sum(x * y for x, y in zip(a, b)) / n - mean_a * mean_b
            values.append((2 * mean_a * mean_b + 1e-4) * (2 * both + 9e-4) / ((mean_a ** 2 + mean_b ** 2 + 1e-4) * (var_a + var_b + 9e-4)))
    return sum(values) / len(values)
