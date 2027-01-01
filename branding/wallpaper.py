#!/usr/bin/env python3
"""Draws Canopy's wallpaper, a rainforest seen from within, as an SVG on standard output. With --dark, it is at night.

Every leaf follows the logo: two blades along a curved midrib, the one that faces the light brighter than the other.
Leaves grow from the plants in PLANTS, most of which stand outside the picture, and are never placed on their own, as
that is what makes them look like they belong.
"""
import math
import random
import sys

WIDTH, HEIGHT = 3840, 2160
# The light comes from above and a little from the right.
LIGHT = (0.35, -0.94)


def mix(a, b, t):
    """Blends two colours like '#0c9d4c'."""
    pairs = ((int(a[i:i + 2], 16), int(b[i:i + 2], 16)) for i in (1, 3, 5))
    return "#" + "".join(f"{round(x + (y - x) * t):02x}" for x, y in pairs)


def smooth(points, closed=False):
    """A path through points, with Catmull-Rom splines as Bézier curves."""
    n = len(points)
    at = (lambda i: points[i % n]) if closed else (lambda i: points[min(max(i, 0), n - 1)])
    path = [f"M{points[0][0]:.1f} {points[0][1]:.1f}C"]
    for i in range(n if closed else n - 1):
        a, b, c, d = at(i - 1), at(i), at(i + 1), at(i + 2)
        path.append(f"{b[0] + (c[0] - a[0]) / 6:.1f} {b[1] + (c[1] - a[1]) / 6:.1f} "
                    f"{c[0] - (d[0] - b[0]) / 6:.1f} {c[1] - (d[1] - b[1]) / 6:.1f} {c[0]:.1f} {c[1]:.1f}")
    return path[0] + " ".join(path[1:]) + ("Z" if closed else "")


class Spine:
    """The midrib: starts at (x, y) towards angle (degrees, 0 is right and 90 up) and turns by bend along its length."""

    def __init__(self, x, y, angle, length, bend, steps=48):
        self.length, self.points, self.angles = length, [(x, y)], []
        for i in range(steps):
            a = math.radians(angle + bend * ((i + .5) / steps) ** 1.3)
            self.angles.append(a)
            x += math.cos(a) * length / steps
            y -= math.sin(a) * length / steps
            self.points.append((x, y))
        self.steps = steps

    def at(self, u, v=0):
        """The point at u along the midrib, and v to its left, both as parts of its length."""
        i = min(max(u, 0), .9999) * self.steps
        k = int(i)
        a = self.angles[k]
        (x0, y0), (x1, y1) = self.points[k], self.points[k + 1]
        x, y = x0 + (x1 - x0) * (i - k), y0 + (y1 - y0) * (i - k)
        over = (u if u < 0 else max(u - 1, 0)) * self.length
        v *= self.length
        return x + math.cos(a) * over - math.sin(a) * v, y - math.sin(a) * over - math.cos(a) * v

    def angle(self, u):
        return math.degrees(self.angles[min(int(max(u, 0) * self.steps), self.steps - 1)])


def taper(spine, u0, u1, w0, w1, n=10):
    """A line along the midrib that gets thinner."""
    us = [u0 + (u1 - u0) * i / n for i in range(n + 1)]
    ws = [w0 + (w1 - w0) * i / n for i in range(n + 1)]
    return smooth([spine.at(u, w) for u, w in zip(us, ws)] + [spine.at(u, -w) for u, w in zip(us[::-1], ws[::-1])], True)


def vein(spine, side, u0, u1, v1, width):
    """A side vein from the midrib at u0 to (u1, v1), curving towards the tip."""
    line = [spine.at(u0 + (u1 - u0) * t ** 1.35, side * v1 * t) for t in (0, .25, .5, .75, 1)]
    (ax, ay), (bx, by) = line[0], line[-1]
    d = math.hypot(bx - ax, by - ay) or 1
    nx, ny = -(by - ay) / d * width / 2, (bx - ax) / d * width / 2
    half = [1, .8, .58, .34, .1]
    return smooth([(x + nx * h, y + ny * h) for (x, y), h in zip(line, half)]
                  + [(x - nx * h, y - ny * h) for (x, y), h in zip(line[::-1], half[::-1])], True)


class Picture:
    def __init__(self):
        self.defs, self.body = [], []

    def gradient(self, start, end, a, b):
        name = f"g{len(self.defs)}"
        self.defs.append(f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" x1="{start[0]:.0f}" '
                         f'y1="{start[1]:.0f}" x2="{end[0]:.0f}" y2="{end[1]:.0f}"><stop stop-color="{a}"/>'
                         f'<stop offset="1" stop-color="{b}"/></linearGradient>')
        return f"url(#{name})"

    def add(self, leaf, outline):
        """Adds a leaf and its shadow, which is a shape of its own, as filters would change the colours of the leaf."""
        self.body.append(f'<path d="{outline}" transform="translate(-8 22)" filter="url(#shadow)" opacity=".42"/>{leaf}')

    def leaf(self, spine, blades, tone, veins="", rib=.006, petiole=0):
        """Draws one leaf from the outlines of its blades, left and right of the midrib."""
        shade, base, lit = tone
        a = math.radians(spine.angle(.45))
        # How much the left side of the leaf faces the light
        facing = -math.sin(a) * LIGHT[0] - math.cos(a) * LIGHT[1]
        out = []
        if petiole:
            out.append(f'<path d="{taper(spine, -petiole, .1, rib * 1.5, rib)}" fill="{mix(base, lit, .45)}"/>')
        for side, outline in zip((1, -1), blades):
            bright = .5 + .5 * side * facing
            near = mix(shade, base, bright)
            far = mix(mix(shade, base, .6), lit, bright)
            fill = self.gradient(spine.at(0), spine.at(1), near, far)
            out.append(f'<path d="{outline}" fill="{fill}"/>')
        if veins:
            out.append(f'<path d="{veins}" fill="{lit}" opacity=".3"/>')
        out.append(f'<path d="{taper(spine, 0, .96, rib, rib * .15)}" fill="{mix(lit, "#ffffff", .16)}" opacity=".75"/>')
        self.add("".join(out), "".join(blades))


def blades(spine, width, profile, fold, n=18, start=0.0):
    """Outlines of both blades for a half-width of width * profile(u), one of them narrowed by fold."""
    us = [start + (1 - start) * i / n for i in range(n + 1)]
    result = []
    for side, k in ((1, 1 - max(fold, 0)), (-1, 1 + min(fold, 0))):
        edge = [spine.at(u, side * k * width * profile(u)) for u in us]
        result.append(smooth(edge + [spine.at(u) for u in us[-2::-3]], True))
    return result


# ---- Species. Each draws one leaf on a spine. ----

def ovate(picture, spine, tone, rng, width=.3, tip=.14):
    """A broad leaf with the long tip that lets rain run off, like the logo's."""
    def profile(u):
        body = math.sin(math.pi * min(u / (1 - tip * .55), 1) ** .78) ** .82 if u < 1 - tip * .55 else 0
        drip = .16 * (1 - u) / tip if u > 1 - tip else .16 * max(0, (u - .5) / (.5 - tip))
        return max(body, min(drip, .16))
    fold = rng.uniform(-.3, .3)
    veins = []
    for side, k in ((1, 1 - max(fold, 0)), (-1, 1 + min(fold, 0))):
        for i in range(6):
            u = .09 + .125 * i
            end = u + .15
            veins.append(vein(spine, side, u, end, k * width * profile(end) * .93, spine.length * .009))
    picture.leaf(spine, blades(spine, width, profile, fold), tone, "".join(veins), petiole=.35)


def banana(picture, spine, tone, rng, width=.15):
    """Long and wide, with fine parallel veins and a few splits."""
    def profile(u):
        return (1 - (1 - min(u / .22, 1)) ** 2) ** .6 * (1 - max((u - .55) / .45, 0) ** 2.3) ** .75
    fold = rng.uniform(-.35, .35)
    both, veins = [], []
    for side, k in ((1, 1 - max(fold, 0)), (-1, 1 + min(fold, 0))):
        splits = sorted(rng.sample([.3, .42, .54, .66, .77], rng.choice((1, 2, 2))))
        points = [(i / 24, 1) for i in range(25)]
        for s in splits:
            depth = rng.uniform(.35, .7)
            before = [p for p in points if p[0] < s - .05]
            after = [p for p in points if p[0] > s + .02]
            points = before + [(s - .045, 1), (s - .02, 1), (s - .011, .96), (s - .012, .9), (s - .034 * depth - .012, 1 - depth),
                       (s - .002, .9), (s + .004, .96), (s + .012, .99)] + after
        # Split edges follow the veins, which lean towards the tip.
        edge = [spine.at(u, side * k * width * profile(u) * r) for u, r in points]
        both.append(smooth(edge + [spine.at(.94 - i / 8) for i in range(8)], True))
        for i in range(17):
            u = .05 + .052 * i
            end = min(u + .05, .985)
            veins.append(vein(spine, side, u, end, k * width * profile(end) * .96, spine.length * .0042))
    picture.leaf(spine, both, tone, "".join(veins), rib=.0075, petiole=.3)


def heart(u):
    """Half-width of a heart-shaped leaf, whose lobes reach back behind its stem."""
    return math.sin(math.pi * min(max((u + .2) / 1.2, 0), 1) ** .66) ** .8 * (1 - .12 * max(u, 0))


# The outline of its lobes, from the stem outwards
LOBE = [(-.05, .1), (-.13, .27), (-.17, .47), (-.14, .67), (-.065, .81)]


def elephant_ear(picture, spine, tone, rng, width=.36):
    """Heart-shaped with bold veins."""
    fold = rng.uniform(-.28, .28)
    both, veins = [], []
    for side, k in ((1, 1 - max(fold, 0)), (-1, 1 + min(fold, 0))):
        w = k * width
        edge = [(.03, 0)] + [(u, w * v) for u, v in LOBE]
        edge += [(u, w * heart(u)) for u in (.03, .15, .28, .42, .56, .7, .82, .91, .965)] + [(1.03, 0)]
        both.append(smooth([spine.at(u, side * v) for u, v in edge] + [spine.at(u) for u in (.8, .5, .2)], True))
        veins.append(vein(spine, side, .05, -.11, w * .6, spine.length * .016))
        for i, u in enumerate((.06, .2, .34, .48, .62, .74)):
            end = u + .05 + .035 * i ** .8
            veins.append(vein(spine, side, u, end, w * heart(end) * .93, spine.length * .012))
    picture.leaf(spine, both, tone, "".join(veins), rib=.0085, petiole=.6)


def monstera(picture, spine, tone, rng, width=.43):
    """Heart-shaped with deep gaps between its veins."""
    fold = rng.uniform(-.22, .22)
    both, veins = [], []
    for side, k in ((1, 1 - max(fold, 0)), (-1, 1 + min(fold, 0))):
        w = k * width
        cuts = [.06, .22, .38, .54, .69, .82]
        path = [(.03, 0)] + [(u, w * v) for u, v in LOBE[:-1]]
        for i, c in enumerate(cuts):
            depth = (.5, .62, .66, .62, .52, .38)[i] * rng.uniform(.9, 1.06)
            gap = .017
            lean = .085 * depth / .6
            rim = w * heart(c)
            inner = rim * (1 - depth)
            path += [(c - gap * 1.5, w * heart(c - gap) * .99), (c - gap * .9, rim * .93),
                     (c - gap - lean * .55, rim * (1 - depth * .55)), (c - lean - gap * .7, inner * 1.04),
                     (c - lean + gap * .1, inner * .93), (c - lean + gap * 1.1, inner * 1.08),
                     (c + gap * .9 - lean * .5, rim * (1 - depth * .5)), (c + gap * .9, rim * .9),
                     (c + gap * 1.7, w * heart(c + gap * 1.7) * .985)]
            after = (cuts + [.97])[i + 1]
            middle = (c + after) / 2
            path.append((middle + .012, w * heart(middle) * 1.015))
        path.append((1.04, 0))
        both.append(smooth([spine.at(u, side * v) for u, v in path] + [spine.at(u) for u in (.8, .5, .2)], True))
        for i, c in enumerate([-.05] + cuts):
            u = max(c - .02, .03) if i else .05
            after = (cuts + [.97])[i]
            end = (c + after) / 2 + .01
            veins.append(vein(spine, side, max(u - .05, .03), end, w * heart(end) * .9, spine.length * .009))
    picture.leaf(spine, both, tone, "".join(veins), rib=.0085, petiole=.7)


def feather(picture, spine, tone, rng, pairs, reach, width, droop, base=.1):
    """A frond with leaflets along both sides."""
    shade, middle, lit = tone
    out = [f'<path d="{taper(spine, -.3, 1, .0065, .001)}" fill="{mix(middle, lit, .5)}"/>']
    groups = {}
    for i in range(pairs):
        u = base + (1 - base) * (i + .5) / pairs
        size = reach * math.sin(math.pi * (.16 + .8 * (i / pairs)) ** .9) ** .75
        spread = 74 - 52 * (i / pairs) ** 1.5
        for side in (1, -1):
            angle = spine.angle(u) + side * (spread + rng.uniform(-2.5, 2.5))
            x, y = spine.at(u + side * .004)
            leaflet = Spine(x, y, angle, spine.length * size, -side * droop, 12)
            a = math.radians(angle - side * droop * .4)
            bright = .5 + .5 * max(-1, min(1, math.cos(a) * LIGHT[0] * 1.2 - math.sin(a) * LIGHT[1]))
            bright = round((.25 + .6 * bright) * 5) / 5 - .1 * (side < 0)
            profile = [(0, .62), (.12, .9), (.35, 1), (.65, .74), (.88, .28), (1, 0)]
            outline = [leaflet.at(t, width * w) for t, w in profile] + [leaflet.at(t, -width * w) for t, w in profile[-2::-1]]
            groups.setdefault(round(bright, 2), []).append(smooth(outline, True))
    for bright, paths in sorted(groups.items()):
        fill = picture.gradient(spine.at(0), spine.at(1), mix(shade, middle, .35 + .65 * bright), mix(middle, lit, bright))
        out.append(f'<path d="{"".join(paths)}" fill="{fill}"/>')
    picture.add("".join(out), "".join(path for paths in groups.values() for path in paths))


def palm(picture, spine, tone, rng):
    feather(picture, spine, tone, rng, pairs=26, reach=.37, width=.036, droop=24)


def fern(picture, spine, tone, rng):
    feather(picture, spine, tone, rng, pairs=30, reach=.19, width=.062, droop=18, base=.03)


# ---- The picture ----

# Shade, colour and light of leaves, from the furthest to the nearest
TONES = {
    "deep": ("#053f26", "#075733", "#0b6a40"),
    "far": ("#065532", "#086e41", "#0f864e"),
    "middle": ("#066237", "#0a8046", "#179a55"),
    "near": ("#087a41", "#109c4e", "#33bb60"),
    "front": ("#0a8f48", "#1db256", "#58d36c"),
    "lime": ("#1f9440", "#45b94e", "#84d765"),
    "blue": ("#056048", "#0c8258", "#22a36b"),
}

# Species, tone, position of the plant, length of its leaves, the angles between which they spread, how many there are,
# and how far they bend. Later plants are in front of earlier ones.
PLANTS = [
    # What closes the gaps, far behind. Whole leaves, as fronds on top of fronds are restless.
    (banana, "deep", 1300, -250, 1200, (200, 340), 6, 30),
    (banana, "deep", 2800, -250, 1200, (200, 340), 6, 30),
    (banana, "deep", -250, 700, 1200, (-60, 50), 6, 30),
    (banana, "deep", 4090, 900, 1200, (130, 240), 6, 30),
    (elephant_ear, "deep", 1300, 2300, 1000, (30, 150), 6, 30),
    (elephant_ear, "deep", 2600, 2300, 1000, (30, 150), 6, 30),
    (elephant_ear, "deep", 1950, 1900, 900, (35, 145), 5, 30),
    (banana, "deep", 2000, -500, 1400, (245, 295), 4, 15),
    # Between the trunks
    (palm, "far", -150, 950, 1350, (-25, 60), 4, 50),
    (palm, "far", 3990, 800, 1350, (125, 210), 4, 50),
    (ovate, "far", 1900, 2100, 620, (15, 165), 7, 30),
    (elephant_ear, "far", 1200, 1750, 560, (20, 160), 6, 30),
    (elephant_ear, "far", 2750, 1800, 560, (20, 160), 6, 30),
    (banana, "far", 2100, -250, 950, (215, 325), 5, 25),
    # The middle of the forest
    (fern, "middle", 1500, 2350, 950, (25, 155), 8, 55),
    (monstera, "middle", 3050, 2250, 680, (40, 165), 6, 25),
    (banana, "middle", 600, 2350, 1250, (35, 115), 5, 40),
    (ovate, "blue", 3950, 1500, 640, (110, 220), 6, 30),
    (ovate, "blue", -100, 1400, 640, (-35, 75), 6, 30),
    (palm, "middle", 3500, -250, 1150, (185, 265), 5, 35),
    (ovate, "middle", 300, -150, 620, (250, 350), 6, 20),
    # Nearest, around the edges
    (fern, "near", 2450, 2450, 950, (30, 150), 9, 60),
    (elephant_ear, "near", 3850, 2200, 760, (95, 180), 5, 25),
    (monstera, "near", -100, 2200, 820, (5, 85), 5, 25),
    (banana, "near", 3980, -50, 1150, (195, 255), 4, 30),
    (elephant_ear, "near", -80, -60, 700, (275, 355), 4, 20),
    (fern, "lime", 1000, 2500, 800, (40, 140), 7, 50),
    (ovate, "front", 3500, 2480, 640, (50, 150), 6, 25),
    (ovate, "front", 250, 2480, 620, (30, 140), 5, 25),
]


def main():
    picture = Picture()
    rng = random.Random(7)
    for species, tone, x, y, length, (first, last), count, bend in PLANTS:
        order = list(range(count))
        # The outer leaves of a plant are below the inner ones.
        order.sort(key=lambda i: -abs(i - (count - 1) / 2))
        for i in order:
            part = i / (count - 1) if count > 1 else .5
            angle = first + (last - first) * part + rng.uniform(-4, 4)
            size = length * rng.uniform(.88, 1.08)
            # Leaves that lean to one side hang down on that side.
            turn = bend * (-1 if math.cos(math.radians(angle)) > 0 else 1) * rng.uniform(.7, 1.2)
            stem = .3 * size
            a = math.radians(angle)
            spine = Spine(x + math.cos(a) * stem, y - math.sin(a) * stem, angle, size, turn)
            shades = TONES[tone]
            shift = rng.uniform(-.1, .1)
            shades = [mix(c, "#b8e986" if shift > 0 else "#006a5a", abs(shift)) for c in shades]
            species(picture, spine, shades, rng)
    night = '<rect width="100%" height="100%" fill="#04140c" opacity=".86"/>' if "--dark" in sys.argv else ""
    print(f'''<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}" viewBox="0 0 {WIDTH} {HEIGHT}">
<defs>
<filter id="shadow" x="-10%" y="-10%" width="120%" height="120%"><feGaussianBlur stdDeviation="18"/></filter>
<radialGradient id="sun" gradientUnits="userSpaceOnUse" cx="{WIDTH * .7:.0f}" cy="{-HEIGHT * .1:.0f}" r="{WIDTH * .75:.0f}"><stop stop-color="#a6f27c" stop-opacity=".2"/><stop offset="1" stop-color="#a6f27c" stop-opacity="0"/></radialGradient>
{"".join(picture.defs)}
</defs>
<rect width="100%" height="100%" fill="#05442a"/>
<g fill="#01180e">{"".join(picture.body)}</g>
<rect width="100%" height="100%" fill="url(#sun)"/>{night}
</svg>''')


if __name__ == "__main__":
    main()
