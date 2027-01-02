"""A GT race car, made from nothing but the numbers below.

`tools/mod_sdk.py make-test-car` writes it as a mod. It is an example of the node
names and materials that docs/modding.md describes, a test of the loader, and
something to look at while there are no other models. The shape is nobody's.

glTF axes: x to the left, y up, z to the front, metres, the ground at y = 0.
"""
from __future__ import annotations

import json
import math
import struct

try:
    from tools import png
except ImportError:  # run from tools/
    import png

# Where the wheels are. The game puts its own hubs under the middle of these.
HUB_Y, HUB_Z, HUB_X = 0.305, 1.29, 0.765
TIRE_RADIUS, ARCH_RADIUS = 0.305, 0.350
FRONT, REAR = 2.20, -2.15

MATERIALS = {
    # name: base color, metallic, roughness, more glTF
    "livery": ((0.012, 0.115, 0.34, 1), 0.55, 0.36, {"clearcoat": (1.0, 0.03)}),
    "stripe": ((0.86, 0.87, 0.88, 1), 0.0, 0.38, {"clearcoat": (1.0, 0.03)}),
    "accent": ((0.95, 0.24, 0.02, 1), 0.0, 0.35, {"clearcoat": (1.0, 0.04)}),
    "carbon": ((0.9, 0.9, 0.9, 1), 0.0, 0.42, {"clearcoat": (0.7, 0.08), "maps": ("carbon", "carbon_normal")}),
    "gloss_black": ((0.008, 0.008, 0.009, 1), 0.0, 0.18, {"clearcoat": (1.0, 0.03)}),
    "trim": ((0.018, 0.018, 0.02, 1), 0.0, 0.72, {}),
    "glass": ((0.015, 0.02, 0.022, 0.34), 0.0, 0.03, {"blend": True, "transmission": 0.85}),
    "lamp_glass": ((0.03, 0.035, 0.04, 1), 0.0, 0.05, {"clearcoat": (1.0, 0.02)}),
    "led_white": ((0.9, 0.95, 1, 1), 0.0, 0.3, {"emissive": ((0.85, 0.93, 1.0), 9.0)}),
    "led_red": ((0.5, 0.01, 0.01, 1), 0.0, 0.3, {"emissive": ((1.0, 0.02, 0.015), 5.0)}),
    "rubber": ((0.022, 0.022, 0.023, 1), 0.0, 0.86, {}),
    "tire_mark": ((0.75, 0.55, 0.05, 1), 0.0, 0.7, {}),
    "rim": ((0.10, 0.105, 0.115, 1), 0.92, 0.33, {"clearcoat": (0.5, 0.1)}),
    "metal": ((0.66, 0.66, 0.67, 1), 1.0, 0.28, {}),
    "disc": ((0.36, 0.35, 0.34, 1), 1.0, 0.44, {}),
    "fabric": ((0.035, 0.035, 0.04, 1), 0.0, 0.93, {}),
    "display": ((0.0, 0.0, 0.0, 1), 0.0, 0.2, {"emissive": ((1.0, 1.0, 1.0), 1.6), "emissive_map": "display"}),
}


# Small vector sums.
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def mul(a, by): return (a[0] * by, a[1] * by, a[2] * by)
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def unit(a, otherwise=(0.0, 1.0, 0.0)):
    length = math.sqrt(dot(a, a))
    return mul(a, 1 / length) if length > 1e-12 else otherwise


def clamp(value, low=0.0, high=1.0): return min(max(value, low), high)
def smooth(value, low=0.0, high=1.0):
    value = clamp((value - low) / (high - low))
    return value * value * (3 - 2 * value)
def bump(value, middle, width): return math.exp(-((value - middle) / width) ** 2)


def curve(points):
    """A smooth function through (x, y) points that does not overshoot between them."""
    xs, ys = zip(*points)
    slopes = [(ys[i + 1] - ys[i]) / (xs[i + 1] - xs[i]) for i in range(len(xs) - 1)]
    tangents = [slopes[0]] + [0.0 if a * b <= 0 else 2 * a * b / (a + b) for a, b in zip(slopes, slopes[1:])] + [slopes[-1]]

    def at(x):
        if x <= xs[0]: return ys[0]
        if x >= xs[-1]: return ys[-1]
        i = next(i for i in range(len(xs) - 1) if x <= xs[i + 1])
        width = xs[i + 1] - xs[i]
        t = (x - xs[i]) / width
        return (ys[i] * (1 + 2 * t) * (1 - t) ** 2 + tangents[i] * width * t * (1 - t) ** 2 +
                ys[i + 1] * t * t * (3 - 2 * t) + tangents[i + 1] * width * t * t * (t - 1))
    return at


def spline(points, t):
    """A point of the quadratic B-spline with these control points, t from 0 to 1."""
    spans = len(points) - 2
    span = min(int(t * spans), spans - 1)
    t = t * spans - span
    a, b, c = points[span:span + 3]
    if span > 0: a = tuple((p + q) / 2 for p, q in zip(a, b))
    if span < spans - 1: c = tuple((p + q) / 2 for p, q in zip(b, c))
    return tuple(p * (1 - t) ** 2 + 2 * q * t * (1 - t) + r * t * t for p, q, r in zip(a, b, c))


def rounded_box(x, y, half_x, half_y, radius):
    """Distance to a box with round corners around 0, negative inside."""
    dx, dy = abs(x) - half_x + radius, abs(y) - half_y + radius
    return math.hypot(max(dx, 0), max(dy, 0)) + min(max(dx, dy), 0) - radius


def polygon(points, radius=0.0):
    """A function for the distance to a polygon, negative inside, with corners rounded outwards."""
    def at(x, y):
        nearest, inside = 1e9, False
        for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
            ex, ey = bx - ax, by - ay
            t = clamp(((x - ax) * ex + (y - ay) * ey) / (ex * ex + ey * ey))
            nearest = min(nearest, math.hypot(x - ax - ex * t, y - ay - ey * t))
            if (ay > y) != (by > y) and x < ax + (y - ay) * ex / ey: inside = not inside
        return (-nearest if inside else nearest) - radius
    return at


class Surface:
    """Triangles whose corners are (position 3, normal 3, texture 2, parameters 2)."""

    def __init__(self, corners=None, triangles=None):
        self.corners = corners if corners is not None else []
        self.triangles = triangles if triangles is not None else []

    def extend(self, other):
        base = len(self.corners)
        self.corners += other.corners
        self.triangles += [(a + base, b + base, c + base) for a, b, c in other.triangles]
        return self

    def mirrored(self):
        return Surface([(-c[0], *c[1:3], -c[3], *c[4:7], 1 - c[7], *c[8:]) for c in self.corners], [(a, c, b) for a, b, c in self.triangles])

    def both(self): return Surface(list(self.corners), list(self.triangles)).extend(self.mirrored())

    def moved(self, by, turn=None):
        """With a function for the turn of directions, done first."""
        turn = turn or (lambda v: v)
        return Surface([(*add(turn(c[:3]), by), *turn(c[3:6]), *c[6:]) for c in self.corners], list(self.triangles))

    def refined(self, times=1):
        """Each triangle as four, for lines that are finer than the surface."""
        result = self
        for _ in range(times):
            corners, triangles, middles = list(result.corners), [], {}

            def middle(a, b):
                key = (min(a, b), max(a, b))
                if key not in middles:
                    made = [(x + y) / 2 for x, y in zip(corners[a], corners[b])]
                    made[3:6] = unit(made[3:6])
                    middles[key] = len(corners)
                    corners.append(tuple(made))
                return middles[key]
            for a, b, c in result.triangles:
                ab, bc, ca = middle(a, b), middle(b, c), middle(c, a)
                triangles += [(a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca)]
            result = Surface(corners, triangles)
        return result

    def band(self, field, half):
        """What is less than `half` from where the field is 0, and the rest."""
        below, above = self.split(lambda c: field(c) - half)
        inner, middle = below.split(lambda c: field(c) + half)
        return middle, inner.extend(above)

    def split(self, field, keep_border=None):
        """Cuts where field(corner) is 0. Returns what is below and what is above.
        The pieces of the border, pairs of corners, go into keep_border."""
        values = [field(c) for c in self.corners]
        # A corner almost on the line counts as on it: no slivers.
        values = [0.0 if abs(v) < 1e-6 else v for v in values]
        sides = (Surface(), Surface())
        numbers = ({}, {})
        cuts = {}

        def corner(side, key):
            number = numbers[side].get(key)
            if number is None:
                number = numbers[side][key] = len(sides[side].corners)
                sides[side].corners.append(self.corners[key] if isinstance(key, int) else cuts[key])
            return number

        def cut(a, b):
            key = (min(a, b), max(a, b))
            if key not in cuts:
                low, high = key
                t = values[low] / (values[low] - values[high])
                p, q = self.corners[low], self.corners[high]
                made = [x + (y - x) * t for x, y in zip(p, q)]
                made[3:6] = unit(made[3:6])
                cuts[key] = tuple(made)
            return key

        for triangle in self.triangles:
            signs = [values[i] for i in triangle]
            if max(signs) <= 0 or min(signs) >= 0:
                side = 1 if max(signs) > 0 else 0
                sides[side].triangles.append(tuple(corner(side, i) for i in triangle))
                continue
            for side in (0, 1):
                shape = []
                for i, j in zip(triangle, triangle[1:] + triangle[:1]):
                    inside = values[i] >= 0 if side else values[i] <= 0
                    if inside: shape.append(i)
                    if values[i] * values[j] < 0: shape.append(cut(i, j))
                for i in range(1, len(shape) - 1):
                    sides[side].triangles.append((corner(side, shape[0]), corner(side, shape[i]), corner(side, shape[i + 1])))
                if side and keep_border is not None:
                    edge = [k for k in shape if not isinstance(k, int) or values[k] == 0]
                    if len(edge) == 2: keep_border.append(tuple(self.corners[k] if isinstance(k, int) else cuts[k] for k in edge))
        return sides


def grid(shape, across, along, turn_round=False, wraps=False):
    """shape(i, j) gives (position, texture, parameters) for 0..across, 0..along.
    Normals are smooth, and point where x grows, then y."""
    corners, rows = [], along + 1
    for i in range(across + 1):
        for j in range(rows):
            position, texture, *rest = shape(i, j)
            corners.append((position, texture, rest[0] if rest else (0.0, 0.0)))
    triangles, normals = [], [(0.0, 0.0, 0.0)] * len(corners)
    for i in range(across):
        for j in range(along):
            a, b, c, d = i * rows + j, (i + 1) * rows + j, (i + 1) * rows + j + 1, i * rows + j + 1
            for triangle in ((a, b, c), (a, c, d)):
                if turn_round: triangle = (triangle[0], triangle[2], triangle[1])
                p, q, r = (corners[k][0] for k in triangle)
                normal = cross(sub(q, p), sub(r, p))
                if dot(normal, normal) < 1e-22: continue
                triangles.append(triangle)
                for k in triangle: normals[k] = add(normals[k], normal)
    if wraps:  # the last row along is the first again
        for i in range(across + 1):
            total = add(normals[i * rows], normals[i * rows + along])
            normals[i * rows] = normals[i * rows + along] = total
    return Surface([(*p, *unit(n), *t, *more) for (p, t, more), n in zip(corners, normals)], triangles)


def revolve(profile, steps=96, sharp=()):
    """Turns (radius, x) points around the x axis. Goes round so that a profile
    from the inner side to the outer one has its outside out. At a place in
    `sharp` the surface has an edge."""
    made, start = Surface(), 0
    for end in [*sharp, len(profile) - 1]:
        part = profile[start:end + 1]
        start = end

        def shape(i, j):
            angle = 2 * math.pi * j / steps
            radius, x = part[i]
            return (x, radius * math.cos(angle), radius * math.sin(angle)), (j / steps * 8, (radius + x) * 4)
        made.extend(grid(shape, len(part) - 1, steps, True, True))
    return made


def tube(points, radius, steps=10, closed=False):
    """A round bar along points."""
    count, frames, side = len(points), [], None
    for i in range(count):
        before, after = points[(i - 1) % count if closed else max(i - 1, 0)], points[(i + 1) % count if closed else min(i + 1, count - 1)]
        along = unit(sub(after, before))
        if side is None: side = cross(along, (0.0, 1.0, 0.0) if abs(along[1]) < 0.9 else (1.0, 0.0, 0.0))
        side = unit(sub(side, mul(along, dot(side, along))))  # from the last one, so that it does not twist
        frames.append((side, cross(side, along)))

    def shape(i, j):
        at, (side, up) = points[i % count], frames[i % count]
        angle = 2 * math.pi * j / steps
        return add(at, add(mul(side, radius * math.cos(angle)), mul(up, radius * math.sin(angle)))), (i, j / steps)
    return grid(shape, count if closed else count - 1, steps, wraps=True)


def block(size, radius=0.01, steps=3):
    """A box with round edges around 0."""
    half = [s / 2 for s in size]
    radius = min(radius, *half)
    ticks = [math.tan(math.pi / 4 * (k / steps - 1)) for k in range(steps)]  # from an edge to where it is flat
    made = Surface()
    for axis in range(3):
        for sign in (-1, 1):
            u, v = (axis + 1) % 3, (axis + 2) % 3

            def places(part): return [(-1, t) for t in ticks] + [(-1, 0.0), (1, 0.0)] + [(1, -t) for t in reversed(ticks)]
            us = vs = places(0)
            base = len(made.corners)
            for side_u, off_u in us:
                for side_v, off_v in vs:
                    center, direction = [0.0] * 3, [0.0] * 3
                    center[axis], center[u], center[v] = sign * (half[axis] - radius), side_u * (half[u] - radius), side_v * (half[v] - radius)
                    direction[axis], direction[u], direction[v] = sign, off_u, off_v
                    normal = unit(direction)
                    made.corners.append((*add(center, mul(normal, radius)), *normal, off_u + side_u, off_v + side_v, 0.0, 0.0))
            row = len(vs)
            for i in range(len(us) - 1):
                for j in range(row - 1):
                    a, b, c, d = base + i * row + j, base + (i + 1) * row + j, base + (i + 1) * row + j + 1, base + i * row + j + 1
                    made.triangles += [(a, b, c), (a, c, d)] if sign > 0 else [(a, c, b), (a, d, c)]
    return made


def bent(surface, change):
    """Moves every corner with a function, and turns the normals to match."""
    step = 1e-3
    corners = []
    for c in surface.corners:
        at, normal = c[:3], c[3:6]
        side = unit(cross(normal, (0.0, 1.0, 0.0) if abs(normal[1]) < 0.9 else (1.0, 0.0, 0.0)))
        up = cross(normal, side)
        new = change(at)
        corners.append((*new, *unit(cross(sub(change(add(at, mul(side, step))), new), sub(change(add(at, mul(up, step))), new)), normal), *c[6:]))
    return Surface(corners, list(surface.triangles))


# The body. A section runs from the middle of the floor round the side to the
# middle of the top; the sections follow the outline from the tail to the nose.
deck = curve([(-2.20, 0.865), (-2.0, 0.880), (-1.75, 0.868), (-1.25, 0.845), (-0.6, 0.800), (0.3, 0.775), (0.8, 0.750), (1.29, 0.690), (1.7, 0.595), (2.0, 0.505), (2.25, 0.430)])
floor = curve([(-2.20, 0.300), (-1.95, 0.220), (-1.65, 0.135), (-1.3, 0.115), (1.5, 0.110), (2.25, 0.130)])
half_width = curve([(-2.2, 0.945), (-1.6, 0.972), (-1.25, 0.985), (-0.7, 0.935), (0.0, 0.905), (0.7, 0.925), (1.25, 0.960), (1.7, 0.945), (2.2, 0.900)])
fender = lambda z: 0.060 * bump(z, HUB_Z + 0.02, 0.42) + 0.062 * bump(z, -HUB_Z + 0.02, 0.50)
ROWS, COLUMNS = 232, 84


def outline():
    """(half width, z) at even steps around the car, seen from above."""
    points = []
    for i in range(4001):
        angle = math.pi * (i / 4000 - 0.5)
        sharp = 3.4 if angle > 0 else 6.0
        end = FRONT if angle > 0 else REAR
        z = end * abs(math.sin(angle)) ** (2 / sharp)
        points.append((half_width(z) * max(math.cos(angle), 0) ** (2 / sharp), z))
    lengths = [0.0]
    for p, q in zip(points, points[1:]): lengths.append(lengths[-1] + math.hypot(q[0] - p[0], q[1] - p[1]))
    result, at = [], 0
    for i in range(ROWS + 1):
        wanted = lengths[-1] * i / ROWS
        while at < len(lengths) - 2 and lengths[at + 1] < wanted: at += 1
        t = (wanted - lengths[at]) / (lengths[at + 1] - lengths[at])
        result.append(tuple(a + (b - a) * t for a, b in zip(points[at], points[at + 1])))
    return result


def cabin_width(z): return 0.735 * clamp(1 - abs((z + 0.25) / (1.42 if z < -0.25 else 1.20)) ** 3.2) ** (1 / 2.6)
roof = curve([(-1.95, 0.78), (-1.70, 0.890), (-1.2, 1.015), (-0.75, 1.105), (-0.3, 1.150), (0.0, 1.145), (0.2, 1.105), (0.55, 0.935), (0.95, 0.735), (1.0, 0.70)])


def body_half():
    rows = outline()

    def shape(i, j):
        width, z = rows[i]
        low, high = floor(z), deck(z)
        tall = high - low
        end = clamp(width / 0.6)  # the faces at both ends are plainer
        scoop = 0.050 * bump(z, -0.42, 0.42) * end + 0.02 * bump(z, 0.35, 0.5) * end
        rise = fender(z) * smooth(width, 0.5, 0.9)
        points = [(0, low), (0.70 * width, low), (0.93 * width, low), (0.965 * width, low + 0.10 * tall), (0.955 * width - scoop, low + 0.34 * tall),
                  (0.985 * width - scoop * 0.5, low + 0.62 * tall), (1.0 * width, low + 0.83 * tall), (0.975 * width, high + rise * 0.8),
                  (0.86 * width, high + rise), (0.66 * width, high + rise * 0.35), (0.35 * width, high + 0.008), (0, high + 0.016)]
        x, y = spline(points, j / COLUMNS)
        # The nose leans back and the tail forward; both are tucked in below.
        nose, tail = smooth(z, 1.35, FRONT), smooth(-z, 1.6, -REAR)
        lean = -nose * (0.95 * max(y - 0.33, 0) ** 1.35 * 1.25 + 0.5 * max(0.24 - y, 0)) + tail * (0.42 * max(0.50 - y, 0) - 0.06 * bump(y, 0.865, 0.03))
        # Wider round the wheels.
        for hub in (HUB_Z, -HUB_Z):
            away = math.hypot(z - hub, y - HUB_Y)
            if x > 0.6: x += 0.030 * math.exp(-max(away - ARCH_RADIUS, 0) ** 2 / 0.006) * smooth(x, 0.6, 0.85) * smooth(y, 0.12, 0.25)
        place = (x, y, z + lean)
        x, y, z = place
        return (x, y, z), (i / ROWS, 0.5 * j / COLUMNS), (place[2], j / COLUMNS)
    surface = grid(shape, ROWS, COLUMNS, True)
    # Where the two halves meet, the surface goes straight on.
    surface.corners = [(*c[:3], *(unit((0.0, *c[4:6])) if abs(c[0]) < 1e-6 else c[3:6]), *c[6:]) for c in surface.corners]
    return surface


front_mouth = lambda x, y: rounded_box(x, y - 0.245, 0.43, 0.062 - 0.03 * abs(x), 0.025)
front_duct = polygon([(0.56, 0.185), (0.80, 0.20), (0.80, 0.345), (0.62, 0.315)], 0.015)
rear_mouth = lambda x, y: rounded_box(x, y - 0.545, 0.66, 0.055, 0.03)
side_duct = polygon([(-0.86, 0.56), (-0.80, 0.40), (-0.42, 0.44), (-0.34, 0.56), (-0.70, 0.64)], 0.02)
hood_duct = polygon([(0.10, 1.34), (0.42, 1.26), (0.44, 1.50), (0.12, 1.60)], 0.02)
door = polygon([(0.66, 0.24), (0.70, 0.52), (0.58, 0.95), (-0.30, 0.95), (-0.34, 0.60), (-0.22, 0.24)], 0.03)
hood = polygon([(-0.72, 0.86), (0.72, 0.86), (0.60, 1.70), (0.30, 1.86), (-0.30, 1.86), (-0.60, 1.70)], 0.02)
headlight = polygon([(0.52, 1.93), (0.60, 1.72), (0.735, 1.60), (0.785, 1.64), (0.775, 1.82), (0.67, 1.95)], 0.015)


def beside_glass(x, y, z):
    """How far a place is outside the cabin, sideways."""
    z -= 0.09 * (1 - (x / 0.75) ** 2) * smooth(z, 0.2, 0.8)
    base = deck(z) - 0.06
    tall = max(roof(z) - base, 0.001)
    up = clamp((y - base) / tall, 0, 2)
    cosine = math.copysign(math.sqrt(abs(1 - up ** 2.5)), 1 - up)
    return x - cabin_width(z) * math.copysign(abs(cosine) ** (2 / 2.7), cosine) * (1 - 0.20 * up * smooth(tall, 0.05, 0.35))


def shell(parts):
    """The body with its openings and lines, left half; sorted into parts[node][material]."""
    def put(surface, material, node="body"):
        parts.setdefault(node, {}).setdefault(material, Surface()).extend(surface)
    half = body_half()
    # Wheel arches, with a rim that goes inwards.
    for hub in (HUB_Z, -HUB_Z):
        border = []
        arch = lambda c: math.hypot(c[2] - hub, c[1] - HUB_Y) - ARCH_RADIUS if c[0] > 0.42 and c[1] < 0.72 else 1.0
        _, half = half.split(arch, border)
        rim = Surface()
        for p, q in border:
            base = len(rim.corners)
            for c in (p, q):
                inwards = unit((0.0, HUB_Y - c[1], hub - c[2]))
                rim.corners += [(*c[:3], *inwards, *c[6:]), (c[0] - 0.045, *add(c[:3], mul(inwards, 0.004))[1:], *inwards, *c[6:])]
            facing = cross(sub(rim.corners[base + 1][:3], p[:3]), sub(q[:3], p[:3]))
            rim.triangles += [(base, base + 1, base + 2), (base + 2, base + 1, base + 3)] if dot(facing, rim.corners[base][3:6]) > 0 else [(base, base + 2, base + 1), (base + 2, base + 3, base + 1)]
        put(rim, "gloss_black")
        steps = 48

        def liner(i, j):
            angle = math.pi * (j / steps * 1.24 - 0.12)
            x = (0.38, 0.38, 0.91)[i]
            radius = (0.0, ARCH_RADIUS + 0.006, ARCH_RADIUS + 0.006)[i]
            return (x, HUB_Y + radius * math.sin(angle), hub + radius * math.cos(angle)), (i, j / steps)
        put(grid(liner, 2, steps, True), "trim")
    # Dark below the glass, and open where the seats are.
    dark, half = half.split(lambda c: beside_glass(*c[:3]) + 0.004 if c[1] > 0.6 else 1.0)
    _, dark = dark.split(lambda c: max(c[0] - cabin_width(c[2]) + 0.05, abs(c[2] + 0.12) - 0.72))
    put(dark, "trim")
    # The floor, sills and splitter line are carbon.
    under, half = half.split(lambda c: c[1] - 0.165 - 0.02 * smooth(abs(c[2]), 1.5, 2.1))
    put(under, "carbon")
    # Openings: what they cut out lies deeper, with walls to it.
    for field, by in ((lambda c: front_mouth(c[0], c[1]) if c[2] > 1.5 else 1.0, (0, 0, -0.10)), (lambda c: front_duct(c[0], c[1]) if c[2] > 1.5 else 1.0, (-0.02, 0, -0.11)),
                      (lambda c: rear_mouth(c[0], c[1]) if c[2] < -1.85 else 1.0, (0, 0, 0.07)), (lambda c: side_duct(c[2], c[1]) if c[0] > 0.6 and -1.2 < c[2] < 0 else 1.0, (-0.11, 0, -0.03)),
                      (lambda c: hood_duct(c[0], c[2]) if c[1] > 0.45 and c[2] > 1 else 1.0, (0, -0.055, 0))):
        border = []
        dark, half = half.split(field, border)
        if by[1]:  # slats over the hood's outlets: strips of the hood, each tilted
            place = lambda c: c[2] * 18 % 1
            slats = dark.refined().split(lambda c: abs(place(c) - 0.5) - 0.34)[0]
            slats.corners = [(c[0], c[1] - 0.022 * place(c), *c[2:]) for c in slats.corners]
            put(slats, "gloss_black")
        put(dark.moved(by), "trim")
        put(walls(border, lambda at: add(at, by)), "trim")
    for k in range(3):  # bars across the mouth
        put(block((0.43 - 0.012 * k, 0.006, 0.030), 0.003).moved((0.215, 0.218 + 0.027 * k, 2.10)), "gloss_black")
    # Lamps.
    lamp, half = half.split(lambda c: max(headlight(c[0], c[2]), 0.40 - c[1]) if c[1] > 0.3 and c[2] > 1.2 else 1.0)
    lamp = lamp.refined(2)
    bar, lamp = lamp.band(lambda c: max(headlight(c[0], c[2]), 0.40 - c[1]) + 0.026, 0.0055)
    put(bar, "led_white", "headlight_l")
    for middle in ((0.725, 1.675), (0.675, 1.765), (0.622, 1.862)):
        light, lamp = lamp.split(lambda c: math.hypot(c[0] - middle[0], c[2] - middle[1]) - 0.020)
        put(light, "led_white", "headlight_l")
    put(lamp, "lamp_glass", "headlight_l")
    behind = lambda field: lambda c: field(c[0], c[1]) if c[2] < -1.75 else 1.0
    lamp, half = half.split(behind(lambda x, y: rounded_box(x, y - 0.735, 0.90, 0.043, 0.03)))
    lamp = lamp.refined()
    for field in (lambda x, y: rounded_box(x, y - 0.752, 0.875, 0.007, 0.006), lambda x, y: rounded_box(x - 0.70, y - 0.722, 0.165, 0.007, 0.006)):
        light, lamp = lamp.split(behind(field))
        put(light, "led_red", "taillight_l")
    put(lamp, "lamp_glass", "taillight_l")
    lower, half = half.split(behind(lambda x, y: y - 0.40 + 0.06 * smooth(x, 0.5, 0.9)))
    put(lower, "carbon")
    # Gaps round the door and the hood: a cut on each side of the line.
    for field in (lambda c: door(c[2], c[1]) if c[0] > 0.6 and -0.6 < c[2] < 1 else 1.0, lambda c: hood(c[0], c[2]) if c[1] > 0.45 and 0.7 < c[2] < 2 else 1.0):
        gap, half = half.band(field, 0.003)
        put(gap, "trim")
    paint(half, put)

    # The cabin: pillars, glass and roof. Its parameters are z and the angle from the side to the top.
    steps, turns = 120, 44

    def dome(i, j):
        z = -1.93 + 2.88 * (0.5 - 0.5 * math.cos(math.pi * i / steps))
        angle = math.pi / 2 * j / turns
        base = deck(z) - 0.06
        tall = max(roof(z) - base, 0.0)
        y = math.sin(angle) ** (2 / 2.5)
        x = cabin_width(z) * max(math.cos(angle), 0) ** (2 / 2.7) * (1 - 0.20 * y * smooth(tall, 0.05, 0.35))
        # The screen's foot is bowed.
        return (x, base + tall * y, z + 0.09 * (1 - (x / 0.75) ** 2) * smooth(z, 0.2, 0.8)), (0.1 + 0.3 * i / steps, 0.3 + 0.2 * j / turns), (z, math.degrees(angle))
    half = grid(dome, steps, turns, True)
    half.corners = [(*c[:3], *(unit((0.0, *c[4:6])) if abs(c[0]) < 1e-6 else c[3:6]), *c[6:]) for c in half.corners]
    # Centimetres along the car and degrees weigh about the same.
    screen = polygon([(13, 130), (13, 48), (92, 30), (92, 130)], 1.5)
    side = polygon([(60, 8), (16, 39), (-50, 41), (-90, 26), (-100, 8)], 1.5)
    back = polygon([(-72, 130), (-72, 54), (-150, 44), (-150, 130)], 1.5)
    for window in (screen, side, back):
        glass, half = half.split(lambda c: window(c[8] * 100, c[9]))
        put(glass, "glass")
    post, half = half.split(lambda c: c[9] - 48)
    put(post, "gloss_black")
    paint(half, put)


def paint(surface, put):
    """Two stripes over the car, and the rest in its color."""
    low, surface = surface.split(lambda c: 0.38 - c[1])[::-1]
    put(low, "livery")
    for end, name in ((0.035, "livery"), (0.175, "stripe"), (0.190, "livery"), (0.200, "accent")):
        part, surface = surface.split(lambda c: c[0] - end)
        put(part, name)
    put(surface, "livery")


def wing():
    """An aerofoil across the car and its plates, whole."""
    count, spans = 48, 24

    def section(t, chord, thick):
        angle = 2 * math.pi * t
        along = 0.5 + 0.5 * math.cos(angle)
        camber = -0.16 * chord * along * (1 - along)
        half = thick * 2.6 * (0.2969 * math.sqrt(along) - 0.126 * along - 0.3516 * along ** 2 + 0.2843 * along ** 3 - 0.1015 * along ** 4)
        return along, camber + (half if angle < math.pi else -half)

    def element(chord, thick, place, tilt):
        def shape(i, j):
            x = -0.80 + 1.60 * i / spans
            along, up = section(j / count, chord, thick)
            back, c, s = along * chord, math.cos(tilt), math.sin(tilt)
            dip = -0.022 * (1 - (x / 0.8) ** 2)
            return (x, place[0] + back * s + up * c + dip, place[1] - back * c + up * s), (x * 6, j / count * 3)
        return grid(shape, spans, count, True, True)
    blade = element(0.27, 0.26, (1.085, -1.83), math.radians(7)).extend(element(0.10, 0.10, (1.135, -2.075), math.radians(26)))
    plates = Surface()
    for side in (-1, 1):
        plates.extend(block((0.012, 0.20, 0.40), 0.005).moved((side * 0.805, 1.085, -1.99)))
    posts = Surface()
    for side in (-1, 1):  # from above, so that the air below the wing is free
        points = [(side * 0.36, 0.84, -1.72), (side * 0.36, 1.00, -1.77), (side * 0.36, 1.12, -1.83), (side * 0.36, 1.150, -1.90), (side * 0.36, 1.125, -1.97)]
        line = [spline(points, i / 20) for i in range(21)]
        made = tube(line, 1.0, 12)
        for i, at in enumerate(line):  # flat: thin across and deep along
            for j in range(13):
                c = made.corners[i * 13 + j]
                made.corners[i * 13 + j] = (at[0] + (c[0] - at[0]) * 0.007, at[1] + (c[1] - at[1]) * 0.032, at[2] + (c[2] - at[2]) * 0.032, *unit((c[3] * 4, c[4], c[5])), *c[6:])
        posts.extend(made)
    return blade, plates, posts


def outline_plate(y, thick, grow, start):
    """A flat plate that follows the nose: the splitter."""
    rows = [(w, z) for w, z in outline() if z > start]
    points = [(w + grow * 0.5 if w > 0 else 0.0, z + grow * smooth(z, start, FRONT)) for w, z in rows]
    points = [(-x, z) for x, z in points[:-1]] + [(x, z) for x, z in reversed(points)]
    last = len(points) - 1

    def flat(height):
        def shape(i, j):
            x, z = points[i][0], points[i][1] + (start - points[i][1]) * j
            return (x, height, z), (x * 4, z * 4)
        return shape
    def edge(i, j): return (points[i][0], y + thick * (j - 0.5), points[i][1]), (i, j)
    return grid(flat(y + thick / 2), last, 1).extend(grid(flat(y - thick / 2), last, 1, True)).extend(grid(edge, last, 1))


def fittings(parts):
    def put(surface, material, node="body"): parts.setdefault(node, {}).setdefault(material, Surface()).extend(surface)
    put(outline_plate(0.088, 0.014, 0.055, 1.45), "carbon")
    for side in (-1, 1):
        put(block((0.10, 0.016, 1.66), 0.006).moved((side * 0.915, 0.100, 0.0)), "carbon")
    blade, plates, posts = wing()
    put(blade, "carbon")
    put(plates, "livery")
    put(posts, "gloss_black")
    for k in range(-3, 4):  # the diffuser
        put(bent(block((0.010, 0.15, 0.50), 0.004), lambda p: (p[0], p[1] + 0.16 * (0.23 - p[2]) * 0.5, p[2])).moved((k * 0.19, 0.190, -1.77)), "carbon")
    for x in (-0.13, 0.13):  # exhausts
        pipe = revolve([(0.0, 0.10), (0.046, 0.10), (0.048, 0.0), (0.054, 0.0), (0.055, 0.012), (0.055, 0.16)], 40, (1, 2, 3))
        put(pipe.moved((x, 0.545, -2.145), lambda v: (v[1], v[2], v[0])), "metal")
    # Mirrors on thin arms.
    shade = bent(block((0.20, 0.105, 0.11), 0.045, 6), lambda p: (p[0], p[1] * (1 - 0.25 * (p[0] + 0.1) / 0.2), p[2] + 0.18 * p[0] ** 2))
    arm = tube([spline([(0.62, 0.80, 0.52), (0.75, 0.83, 0.50), (0.86, 0.925, 0.46)], i / 10) for i in range(11)], 0.011, 10)
    glass = block((0.135, 0.062, 0.006), 0.003).moved((0.90, 0.943, 0.3985))
    for surface, material in ((shade.moved((0.90, 0.945, 0.455)), "livery"), (arm, "gloss_black"), (glass, "metal")): put(surface.both(), material)
    # Door handles, a tow hook and an aerial.
    put(block((0.012, 0.022, 0.13), 0.006).moved((0.892, 0.655, -0.18)).both(), "gloss_black")
    put(tube([(0.30 + 0.030 * math.cos(a * math.pi / 12), 0.175, 2.215 + 0.030 * math.sin(a * math.pi / 12)) for a in range(24)], 0.006, 8, True), "accent")
    put(tube([(0.0, 1.13, -0.42), (0.0, 1.19, -0.455)], 0.006, 8), "gloss_black")


def cockpit(parts):
    def put(surface, material, node="cockpit_interior"): parts.setdefault(node, {}).setdefault(material, Surface()).extend(surface)
    steps = 72

    def tub(i, j):  # walls that go round, then the floor
        angle = 2 * math.pi * j / steps
        c, s = math.cos(angle), math.sin(angle)
        x, z = 0.70 * math.copysign(abs(c) ** 0.45, c), -0.12 + 0.80 * math.copysign(abs(s) ** 0.45, s)
        size, y = ((1.0, 0.78), (0.96, 0.60), (0.93, 0.30), (0.88, 0.20), (0.0, 0.19))[i]
        return (x * size, y, -0.12 + (z + 0.12) * size), (x, z)
    put(grid(tub, 4, steps, True, True), "fabric")
    dash = bent(block((1.28, 0.16, 0.34), 0.05, 6), lambda p: (p[0], p[1] - 0.10 * p[0] ** 2, p[2] - 0.12 * p[0] ** 2))
    put(dash.moved((0.0, 0.745, 0.56)), "fabric")
    put(block((1.16, 0.014, 0.10), 0.005).moved((0.0, 0.752, 0.40)), "carbon")
    # The driver sits on the left. His display faces him.
    def screen(i, j): return (0.34 + 0.115 * (1 - 2 * i), 0.756 + 0.092 * j, 0.4120), (i, 1 - j)
    put(grid(screen, 1, 1), "display")
    put(block((0.25, 0.115, 0.02), 0.008).moved((0.34, 0.802, 0.423)), "trim")
    for x in (0.34, -0.34):  # two seats
        back = bent(block((0.50, 0.74, 0.10), 0.045, 5), lambda p: (p[0] * (1 - 0.35 * smooth(p[1], 0.10, 0.37)), p[1], p[2] - 0.32 * (p[1] + 0.37) + 1.1 * p[0] ** 2))
        put(back.moved((x, 0.63, -0.36)), "trim")
        base = bent(block((0.50, 0.10, 0.50), 0.045, 5), lambda p: (p[0], p[1] + 1.2 * p[0] ** 2, p[2]))
        put(base.moved((x, 0.30, -0.16)), "trim")
        for side in (-0.085, 0.085):
            put(bent(block((0.05, 0.60, 0.008), 0.003), lambda p: (p[0], p[1], p[2] - 0.32 * (p[1] + 0.3))).moved((x + side, 0.60, -0.298)), "accent")
    for bar in (  # a cage
            [(0.60, 0.25, -0.62), (0.585, 0.82, -0.62), (0.47, 1.045, -0.60), (-0.47, 1.045, -0.60), (-0.585, 0.82, -0.62), (-0.60, 0.25, -0.62)],
            [(0.585, 0.25, 0.50), (0.60, 0.79, 0.50), (0.50, 1.03, 0.10), (0.47, 1.045, -0.25), (0.47, 1.045, -0.60)],
            [(-0.585, 0.25, 0.50), (-0.60, 0.79, 0.50), (-0.50, 1.03, 0.10), (-0.47, 1.045, -0.25), (-0.47, 1.045, -0.60)],
            [(0.47, 1.03, -0.60), (0.0, 0.64, -0.66), (-0.57, 0.25, -0.70)], [(-0.47, 1.03, -0.60), (0.0, 0.64, -0.68), (0.57, 0.25, -0.70)]):
        put(tube([spline(bar, i / 32) for i in range(33)], 0.018, 10), "rim")
    # The steering wheel, around its own middle: it turns around its z axis.
    ring = [(0.155 * math.copysign(abs(math.cos(a)) ** 0.8, math.cos(a)), 0.125 * math.copysign(abs(math.sin(a)) ** 0.7, math.sin(a)), 0.0) for a in (2 * math.pi * i / 64 for i in range(64))]
    put(tube(ring, 0.0145, 12, True), "fabric", "steering_wheel")
    put(block((0.25, 0.105, 0.025), 0.01).moved((0.0, 0.0, 0.0)), "carbon", "steering_wheel")
    put(block((0.085, 0.045, 0.004), 0.002).moved((0.0, 0.018, -0.0145)), "lamp_glass", "steering_wheel")
    for x, y, color in ((-0.09, 0.03, "accent"), (0.09, 0.03, "led_white"), (-0.09, -0.005, "stripe"), (0.09, -0.005, "stripe"), (-0.045, -0.032, "accent"), (0.045, -0.032, "livery")):
        put(block((0.014, 0.014, 0.008), 0.004).moved((x, y, -0.014)), color, "steering_wheel")
    put(tube([(0.0, 0.0, 0.01), (0.0, 0.0, 0.15)], 0.02, 16), "trim", "steering_wheel")


def wheel():
    """The left one: out is where x grows. Around 0."""
    r, w = TIRE_RADIUS, 0.140
    rim = 0.228
    bulge = [(rim, -0.118), (rim + 0.006, -0.130), (rim + 0.030, -0.1385), (r - 0.030, -0.1375), (r - 0.012, -0.130), (r - 0.003, -0.117), (r, -0.098)]
    # Three grooves round the tread.
    tread = []
    for middle in (-0.055, 0.0, 0.055):
        tread += [(r, middle - 0.0065), (r - 0.006, middle - 0.005), (r - 0.006, middle + 0.005), (r, middle + 0.0065)]
    parts = {"rubber": revolve(bulge + tread + [(a, -x) for a, x in reversed(bulge)], 112)}
    parts["tire_mark"] = revolve([(r - 0.034, 0.1389), (r - 0.041, 0.1394)], 112)
    barrel = [(rim - 0.004, -0.125), (rim + 0.006, -0.119), (rim - 0.010, -0.100), (rim - 0.030, -0.06), (rim - 0.030, 0.050), (rim - 0.012, 0.095), (rim + 0.005, 0.112), (rim + 0.006, 0.124), (rim - 0.002, 0.127), (rim - 0.010, 0.120), (rim - 0.016, 0.095)]
    parts["metal"] = revolve([(a, x) for a, x in barrel[7:]], 112)
    parts["rim"] = revolve(barrel[:8], 112).extend(revolve([(a - 0.004, x) for a, x in reversed(barrel[2:6])], 112))
    # Ten spokes that fork, hollowed towards the hub.
    def spoke(start, out, turn):
        def shape(i, j):
            t = i / 14
            radius = 0.040 + (rim - 0.016 - 0.040) * t
            angle = start + turn * smooth(t, 0.30, 1.0)
            wide, deep = 0.0105 - 0.0025 * t, 0.018 - 0.006 * t
            face = 0.078 + 0.030 * smooth(t, 0.05, 0.95) - 0.018 * math.sin(math.pi * t)
            a = 2 * math.pi * (j + 0.5) / 12
            c, s = math.cos(a), math.sin(a)
            across, up = wide * math.copysign(abs(c) ** 0.6, c), deep * math.copysign(abs(s) ** 0.6, s)
            y, z = radius * math.cos(angle) - across * math.sin(angle), radius * math.sin(angle) + across * math.cos(angle)
            return (face - deep + up, y, z), (t, j / 12)
        return grid(shape, 14, 12, True, True)
    for k in range(10):
        start = 2 * math.pi * k / 10
        for side in (-1, 1): parts["rim"].extend(spoke(start, 1, side * math.pi / 10 * 0.52))
    parts["rim"].extend(revolve([(0.062, 0.020), (0.064, 0.062), (0.056, 0.080), (0.036, 0.086)], 48))
    parts["accent"] = revolve([(0.036, 0.084), (0.034, 0.108), (0.029, 0.113), (0.019, 0.113), (0.017, 0.098), (0.0, 0.098)], 6, (1, 2, 3, 4)).extend(
        revolve([(0.0335, 0.084), (0.0335, 0.100)], 48))
    # The brake disc turns with the wheel.
    parts["disc"] = revolve([(0.095, -0.016), (0.184, -0.016), (0.186, -0.012), (0.186, 0.012), (0.184, 0.016), (0.095, 0.016), (0.095, -0.016)], 96, (1, 2, 3, 4, 5))
    parts["trim"] = revolve([(0.100, -0.010), (0.098, 0.022), (0.060, 0.030), (0.0, 0.030)], 48, (1, 2))
    return parts


def caliper():
    """Round the back of the disc, for the left front; it does not turn."""
    def bend(p):
        angle, radius = math.pi + p[2] / 0.165, 0.155 + p[1]
        return p[0], -radius * math.sin(angle) * 1.0, radius * math.cos(angle)
    shape = bent(block((0.088, 0.072, 0.24), 0.016, 4), bend)
    return {"accent": shape, "metal": Surface().extend(revolve([(0.011, 0.044), (0.010, 0.050), (0.0, 0.050)], 20, (1,)).moved((0, 0.05, -0.148))).extend(
        revolve([(0.011, 0.044), (0.010, 0.050), (0.0, 0.050)], 20, (1,)).moved((0, -0.05, -0.148)))}


def walls(border, change):
    """Strips from a border that `split` gave to where `change` puts its corners."""
    made = Surface()
    for p, q in border:
        corners = [p[:3], q[:3], change(p[:3]), change(q[:3])]
        normal = unit(cross(sub(corners[1], corners[0]), sub(corners[2], corners[0])))
        base = len(made.corners)
        # Both sides: which one is out depends on how the border runs.
        for sign in (1, -1): made.corners += [(*at, *mul(normal, sign), *p[6:]) for at in corners]
        made.triangles += [(base, base + 1, base + 2), (base + 2, base + 1, base + 3), (base + 4, base + 6, base + 5), (base + 6, base + 7, base + 5)]
    return made


# Pictures, made as rows of RGBA.
def carbon_pictures(size=128, cells=8):
    """Two by two twill: color, and normals."""
    color, normal = bytearray(), bytearray()
    cell = size // cells
    for y in range(size):
        for x in range(size):
            column, row = x // cell, y // cell
            over = (column + row) % 4 < 2
            place = ((x % cell) + 0.5) / cell if over else ((y % cell) + 0.5) / cell  # across the thread
            shade = 0.030 + 0.050 * math.sin(math.pi * place) + (0.018 if over else 0.0)
            value = int(255 * shade ** (1 / 2.2))
            color += bytes((value, value, min(value + 2, 255), 255))
            lean = 0.45 * math.cos(math.pi * place)
            nx, ny = (-lean, 0.0) if over else (0.0, lean)
            length = math.sqrt(nx * nx + ny * ny + 1)
            normal += bytes(int(127.5 + 127.5 * v / length) for v in (nx, ny, 1.0)) + b"\xff"
    return color, normal, size, size


def display_picture(width=256, height=128):
    """Bars for the engine's speed and a few numbers out of blocks."""
    digits = {"5": "111100111001111", "1": "010110010010111", "8": "111101111101111", "0": "111101101101111", "7": "111001010010010", "4": "101101111001001", "-": "000000111000000"}
    pixels = [[(4, 6, 10)] * width for _ in range(height)]

    def fill(x0, y0, x1, y1, color):
        for y in range(max(y0, 0), min(y1, height)):
            for x in range(max(x0, 0), min(x1, width)): pixels[y][x] = color

    def write(text, x, y, scale, color):
        for letter in text:
            for i, on in enumerate(digits[letter]):
                if on == "1": fill(x + i % 3 * scale, y + i // 3 * scale, x + (i % 3 + 1) * scale - 1, y + (i // 3 + 1) * scale - 1, color)
            x += 4 * scale
    for i in range(24):
        color = (30, 200, 90) if i < 13 else (240, 190, 30) if i < 19 else (240, 40, 30)
        fill(8 + i * 10, 8, 16 + i * 10, 28, color if i < 17 else tuple(c // 6 for c in color))
    write("4", 108, 42, 13, (240, 245, 250))
    write("187", 10, 48, 7, (120, 200, 255))
    write("-0", 190, 48, 7, (90, 230, 130))
    for i, part in enumerate((0.8, 0.55, 0.9)):
        fill(10, 96 + i * 9, 90, 101 + i * 9, (30, 36, 44))
        fill(10, 96 + i * 9, 10 + int(80 * part), 101 + i * 9, (120, 140, 160))
    fill(0, 0, width, 2, (40, 60, 80))
    return bytes(v for row in pixels for pixel in row for v in (*pixel, 255)), width, height


def parts_of_car():
    """{node: (translation, parent, {material: Surface})}"""
    left = {}
    shell(left)
    nodes = {}
    for name, materials in left.items():
        for material, surface in materials.items():
            if name == "body":
                nodes.setdefault(name, {})[material] = surface.both()
            else:  # lamps have a node on each side
                nodes.setdefault(name, {})[material] = surface
                nodes.setdefault(name[:-1] + "r", {})[material] = surface.mirrored()
    fittings(nodes)
    cockpit(nodes)
    result = {"body": ((0, 0, 0), None, nodes.pop("body"))}
    seat = (0.34, 0.70, 0.235)
    for name, materials in nodes.items():
        result[name] = (seat if name == "steering_wheel" else (0, 0, 0), "cockpit_interior" if name == "steering_wheel" else "body", materials)
    turning, still = wheel(), caliper()
    right = {name: part.mirrored() for name, part in turning.items()}
    for name, side, z in (("fl", 1, HUB_Z), ("fr", -1, HUB_Z), ("rl", 1, -HUB_Z), ("rr", -1, -HUB_Z)):
        place = (side * HUB_X, HUB_Y, z)
        result["wheel_" + name] = (place, None, turning if side > 0 else right)
        result["caliper_" + name] = (place, None, still if side > 0 else {m: s.mirrored() for m, s in still.items()})
    return result


def write_glb(nodes, materials, pictures, generator):
    """The bytes of a .glb: pictures is {name: PNG bytes}. Surfaces that are the same object are stored once."""
    data, views, accessors, meshes, known = bytearray(), [], [], [], {}

    def view(content, target=None):
        while len(data) % 4: data.append(0)
        views.append({"buffer": 0, "byteOffset": len(data), "byteLength": len(content)} | ({"target": target} if target else {}))
        data.extend(content)
        return len(views) - 1

    def accessor(content, component, shape, count, target, more=None):
        accessors.append({"bufferView": view(content, target), "componentType": component, "type": shape, "count": count} | (more or {}))
        return len(accessors) - 1
    used = [name for name in materials if any(name in parts for _, _, parts in nodes.values())]
    image_names = list(pictures)
    out_nodes, number = [], {}
    for name, (place, parent, parts) in nodes.items():
        key = tuple(id(s) for s in parts.values())
        if key not in known:
            primitives = []
            for material, surface in parts.items():
                if not surface.triangles: continue
                corners = surface.corners
                places = [c[:3] for c in corners]
                flat = [v for triangle in surface.triangles for v in triangle]
                primitives.append({"material": used.index(material), "indices": accessor(struct.pack(f"<{len(flat)}I", *flat), 5125, "SCALAR", len(flat), 34963), "attributes": {
                    "POSITION": accessor(b"".join(struct.pack("<3f", *p) for p in places), 5126, "VEC3", len(places), 34962,
                                         {"min": [struct.unpack("<f", struct.pack("<f", min(p[a] for p in places)))[0] for a in range(3)],
                                          "max": [struct.unpack("<f", struct.pack("<f", max(p[a] for p in places)))[0] for a in range(3)]}),
                    "NORMAL": accessor(b"".join(struct.pack("<3f", *c[3:6]) for c in corners), 5126, "VEC3", len(corners), 34962),
                    "TEXCOORD_0": accessor(b"".join(struct.pack("<2f", *c[6:8]) for c in corners), 5126, "VEC2", len(corners), 34962)}})
            known[key] = len(meshes)
            meshes.append({"name": name, "primitives": primitives})
        number[name] = len(out_nodes)
        out_nodes.append({"name": name, "mesh": known[key]} | ({"translation": list(place)} if any(place) else {}))
        if parent: out_nodes[number[parent]].setdefault("children", []).append(number[name])
    out_materials = []
    for name in used:
        color, metallic, roughness, more = materials[name]
        made = {"name": name, "pbrMetallicRoughness": {"baseColorFactor": list(color), "metallicFactor": metallic, "roughnessFactor": roughness}}
        extensions = {}
        if "clearcoat" in more: extensions["KHR_materials_clearcoat"] = {"clearcoatFactor": more["clearcoat"][0], "clearcoatRoughnessFactor": more["clearcoat"][1]}
        if "transmission" in more: extensions["KHR_materials_transmission"] = {"transmissionFactor": more["transmission"]}
        if "emissive" in more:
            made["emissiveFactor"] = list(more["emissive"][0])
            extensions["KHR_materials_emissive_strength"] = {"emissiveStrength": more["emissive"][1]}
        if "maps" in more:
            made["pbrMetallicRoughness"]["baseColorTexture"] = {"index": image_names.index(more["maps"][0])}
            made["normalTexture"] = {"index": image_names.index(more["maps"][1])}
        if "emissive_map" in more: made["emissiveTexture"] = {"index": image_names.index(more["emissive_map"])}
        if more.get("blend"): made["alphaMode"] = "BLEND"
        if extensions: made["extensions"] = extensions
        out_materials.append(made)
    root = {"asset": {"version": "2.0", "generator": generator}, "scene": 0,
            "scenes": [{"nodes": [number[name] for name, (_, parent, _) in nodes.items() if not parent]}],
            "nodes": out_nodes, "meshes": meshes, "materials": out_materials,
            "textures": [{"source": i, "sampler": 0} for i in range(len(image_names))], "samplers": [{"wrapS": 10497, "wrapT": 10497}],
            "images": [{"name": name, "mimeType": "image/png", "bufferView": view(pictures[name])} for name in image_names],
            "extensionsUsed": sorted({name for m in out_materials for name in m.get("extensions", {})})}
    root |= {"accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(data)}]}
    for key in [key for key, value in root.items() if value == []]: del root[key]
    text = json.dumps(root, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    data.extend(b"\0" * (-len(data) % 4))
    return b"".join((struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(data)), struct.pack("<I4s", len(text), b"JSON"), text, struct.pack("<I4s", len(data), b"BIN\0"), data))


def car():
    """The whole car as the bytes of a .glb file."""
    color, normal, width, height = carbon_pictures()
    shown, shown_width, shown_height = display_picture()
    pictures = {"carbon": png.encode(width, height, bytes(color)), "carbon_normal": png.encode(width, height, bytes(normal)),
                "display": png.encode(shown_width, shown_height, shown)}
    return write_glb(parts_of_car(), MATERIALS, pictures, "tools/mod_sdk.py")
