#!/usr/bin/env python3
"""Lays each visitor's hair around the head, in the space of docs/CORE_API.md.

Each style is designed in space after the drawing: where the strands start, what they pass and where they end.
Writes data/visitors/<name>/hair3d.json. The round bodies come from data/visitors/<name>.json.
"""
import json
import math
import pathlib

DATA = pathlib.Path(__file__).resolve().parent.parent / "data" / "visitors"
BUDGET = 400  # strands for each head


def add(a, b, k=1.0):
    return [a[i] + b[i] * k for i in range(3)]


def unit(a):
    n = math.sqrt(sum(v * v for v in a)) or 1.0
    return [v / n for v in a]


def cross(a, b):
    return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]


class Head:
    def __init__(self, name):
        self.who = json.loads((DATA / f"{name}.json").read_text())
        self.s = self.who.get("scale", 1)
        self.r = self.who["bodies"]["head"]["radii"]
        self.locks = []

    def at(self, theta, phi, far=1.0):
        """On the head: theta in degrees from the top, phi from the front, positive to the viewer's right."""
        t, p = math.radians(theta), math.radians(phi)
        return [self.r[0] * far * math.sin(t) * math.sin(p), self.r[1] * far * math.cos(t),
                self.r[2] * far * math.sin(t) * math.cos(p)]

    def lock(self, strands, width, starts, passes, ends, round_=1, curl=0.0):
        rows = [p for row in (starts, passes, ends) for p in row]
        self.locks.append({"strands": strands, "round": round_, "width": round(width * self.s, 1), "curl": curl,
                           "p": [[round(v, 1) for v in p] for p in rows]})

    def gather(self, strands, width, line, through, to, spread=7):
        """Hair combed from a hairline (three points) through a middle to one place, where it is tied."""
        passes = [add(through, add(p, line[1], -1), 0.45) for p in line]
        ends = [add(to, [(i - 1) * spread, (1 - i) * spread * 0.5, 0]) for i in range(3)]
        self.lock(strands, width, line, passes, ends)

    def sphere(self, theta, phi):
        """The place (theta, phi) as a direction, before the head's own width, height and depth."""
        t, p = math.radians(theta), math.radians(phi)
        return [math.sin(t) * math.sin(p), math.cos(t), math.sin(t) * math.cos(p)]

    def comb(self, count, strands, width, loop, to, far=1.05, spread=7):
        """Hair combed from a closed-in part of the scalp to one place, along the curve of the head. `loop` is the
        hairline and parting around that part (theta, phi). All locks run towards the same place, so none crosses
        another; each lies a little above or below its neighbours, so that they do not cut into each other."""
        places = [self.sphere(t, p) for t, p in loop]
        steps = [math.dist(a, b) for a, b in zip(places, places[1:])]
        goal = unit([to[i] / self.r[i] for i in range(3)])

        def along(share):
            left = share * sum(steps)
            for a, b, step in zip(places, places[1:], steps):
                if left <= step:
                    return unit(add(a, add(b, a, -1), left / step))
                left -= step
            return places[-1]

        for n in range(count):
            line = [along(max(0.0, min(1.0, (n + k) / count))) for k in (-0.08, 0.5, 1.08)]
            high = far + 0.01 * (n % 2)
            shape = lambda v, f: [v[i] * self.r[i] * f for i in range(3)]
            self.lock(strands, width, [shape(a, high - 0.01) for a in line],
                      [shape(unit(add(a, goal, 1.0)), high + 0.008) for a in line],
                      [add(to, [(i - 1) * spread, (1 - i) * spread * 0.5, 0]) for i in range(3)])

    def ball(self, middle, radius, axis, parts, strands, width, curl=0.0):
        """A round puff or bun: strands from pole to pole, all around."""
        u = unit(axis)
        a = unit(cross(u, [0, 0, 1]))
        b = cross(u, a)
        for i in range(parts):
            turns = [2 * math.pi * (i + k) / parts for k in (0, 0.5, 1)]
            side = [add(add(middle, a, radius * math.cos(t)), b, radius * math.sin(t)) for t in turns]
            start = [add(add(middle, u, -radius * 0.9), add(p, middle, -1), 0.12) for p in side]
            end = [add(add(middle, u, radius * 0.95), add(p, middle, -1), 0.12) for p in side]
            self.lock(strands, width, start, side, end, 1, curl)

    def band(self, strands, width, edge, inset=12, far=1.078):
        """Hair combed along a hairline: the strands run beside it, so the edge is the side of a strand and not a
        row of ends. `edge` is three places on the hairline (theta, phi); the rest of the band lies inside them."""
        rows = [[self.at(theta - inset * k, phi, far) for k in (1, 0.5, 0)] for theta, phi in edge]
        self.lock(strands, width, *rows)

    def crown(self, strands, width, wide=30):
        """Over the top from front to back, so that no scalp shows where the other locks meet."""
        row = lambda theta, phi, far: [add(self.at(theta, phi, far), [k * wide, 0, 0]) for k in (-1, 0, 1)]
        self.lock(strands, width, row(34, 0, 1.03), row(0, 0, 1.05), row(48, 180, 1.04))


    def cap(self, strands, front, width=21, sectors=5, side=82, back=108, brow=(28, 34, 50)):
        """The hair that lies under what is combed and tied, so that no scalp shows between the locks."""
        for k in range(sectors):
            row = [60 + 240 / sectors * (k + i / 2) for i in range(3)]
            ends = [self.at(back if 115 < p < 245 else side, p, 1.008) for p in row]
            self.lock(strands, width, [self.at(6, p) for p in row], [self.at(60, p, 1.012) for p in row], ends)
        for s in (-1, 1):
            row = [s * 2, s * 34, s * 68]
            self.lock(front, width, [self.at(8, p, 1.008) for p in row], [self.at(30, p, 1.012) for p in row],
                      [self.at(theta, p, 1.008) for theta, p in zip(brow, row)])


def nell(h):
    for s in (-1, 1):
        tie = [s * 86, 103, -6]
        # Around one half: down the hairline from the parting to the neck, and back over the top along the parting.
        loop = [(28, 2), (38, 38), (52, 54), (72, 60), (88, 72), (96, 104), (104, 130), (110, 156), (112, 178),
                (80, 178), (40, 178), (0, 0), (28, 2)]
        h.comb(8, 10, 24, [(t, s * p) for t, p in loop], tie)
        h.band(16, 18, [(34, 5 * s), (50, 48 * s), (80, 68 * s)], 10)
        for p in (20, 44):  # a few strands across the front, from the hairline back
            h.lock(3, 8, [h.at(35 + p / 5, s * (p + k), 1.085) for k in (-4, 0, 4)],
                   [h.at(25 + p / 4, s * (p + 16 + k), 1.11) for k in (-4, 0, 4)],
                   [h.at(30 + p / 3, s * (p + 40 + k), 1.085) for k in (-4, 0, 4)])
        h.ball([s * 118, 136, -8], 43, [s * 0.72, 0.7, 0], 6, 9, 24, 0.35)
    h.cap(14, 8, brow=(26, 30, 44))


def juno(h):
    end = -0.97 * h.r[1]
    for k in range(7):
        row = [56 + 248 / 7 * (k + i / 2) for i in range(3)]
        starts = [h.at(9, p) for p in row]
        passes = [h.at(72, p, 1.24) for p in row]
        ends = [[1.27 * h.r[0] * math.sin(math.radians(p)), end, 1.08 * h.r[2] * math.cos(math.radians(p)) - 4]
                for p in row]
        h.lock(42, 20, starts, passes, ends, 0)
    for k in range(3):  # the fringe
        row = [-68 + 136 / 3 * (k + i / 2) for i in range(3)]
        h.lock(30, 18, [h.at(16, p * 1.5, 1.04) for p in row], [h.at(40, p, 1.12) for p in row],
               [h.at(59, p, 1.08) for p in row], 0)
    h.crown(16, 19)


def kofi(h):
    UNDER = 48
    golden = math.pi * (3 - math.sqrt(5))
    spots = []
    for i in range(240):
        y = 1 - 1.5 * (i + 0.5) / 240
        theta, phi = math.acos(y), (i * golden) % (2 * math.pi)
        front = math.cos(phi) * math.sin(theta)
        if (front > 0.38 and y < 0.66) or (y < -0.12 and math.cos(phi) > -0.35):
            continue  # the face, the ears and the neck
        spots.append((math.degrees(theta), math.degrees(phi)))
    for n, (theta, phi) in enumerate(spots):
        turn = n * 2.4
        across = [math.cos(math.radians(phi)), 0, -math.sin(math.radians(phi))]
        out = h.at(theta, phi)
        along = unit(cross(across, unit(out)))
        side = add([v * math.cos(turn) for v in across], along, math.sin(turn))
        other = cross(unit(out), side)
        starts = [add(out, other, k * 9) for k in (-1, 0, 1)]
        passes = [add(add(h.at(theta, phi, 1.27), side, 13), other, k * 13) for k in (-1, 0, 1)]
        ends = [add(add(h.at(theta, phi, 1.22), side, 27), other, k * 7) for k in (-1, 0, 1)]
        tufts = BUDGET - UNDER
        many = tufts // len(spots) + (n < tufts % len(spots))
        if math.cos(math.radians(phi)) < -0.2:
            many = tufts // len(spots)  # behind, where the curls lie thick, the third strand goes to the sides
        h.lock(many, 25, starts, passes, ends, 2, 0.6)
    spare = BUDGET - UNDER - sum(l["strands"] for l in h.locks)
    for n, s in enumerate((-1, 1)):  # close to the head above the ears, so that no skin shows between the curls
        row = [s * p for p in (72, 96, 122)]
        h.lock(spare // 2 + (n < spare % 2), 39, [h.at(40, p, 1.02) for p in row],
               [h.at(66, p, 1.09) for p in row], [h.at(t, p, 1.03) for t, p in zip((88, 93, 104), row)], 2, 0.25)
    for k in range(4):
        row = [105 + 150 / 4 * (k + i / 2) for i in range(3)]
        h.lock(UNDER // 4, 34, [h.at(50, p) for p in row], [h.at(84, p, 1.12) for p in row],
               [h.at(116, p, 1.04) for p in row], 2, 0.6)


def ada(h):
    nape = [104, -30, -40]  # where the braid begins
    # The swept front of the drawing: from the parting at the right, round over the forehead, down to the left ear.
    h.lock(40, 22, [h.at(t, p, 1.05) for t, p in ((14, 60), (24, 44), (36, 30))],
           [h.at(28, -52, 1.1), h.at(35, -34, 1.12), h.at(42, -16, 1.1)],
           [h.at(92, -104, 1.05), h.at(78, -84, 1.08), h.at(62, -66, 1.07)])
    h.band(28, 20, [(40, 34), (46, -30), (100, -76)], 13, 1.11)
    h.band(20, 20, [(40, 26), (62, 62), (100, 80)])
    for s in (-1, 1):
        h.band(16, 20, [(92, 70 * s), (116, 124 * s), (124, 184 * s)])
    line = lambda pts: [h.at(t, p, 1.045) for t, p in pts]
    # The left side, around the back.
    h.gather(18, 22, line([(52, -62), (76, -72), (94, -96)]), h.at(100, -145, 1.08), h.at(98, 160, 1.1), 10)
    h.gather(20, 22, line([(22, -80), (44, -95), (66, -110)]), h.at(72, -155, 1.08), nape, 9)
    h.gather(22, 22, line([(100, -108), (112, -145), (114, 180)]), h.at(106, 165, 1.08), nape, 9)
    # The back from the crown, and the right side.
    h.gather(24, 22, [h.at(12, p, 1.03) for p in (-90, 180, 90)], h.at(68, 172, 1.08), nape, 9)
    h.gather(14, 22, line([(32, 40), (45, 60), (64, 68)]), h.at(70, 92, 1.1), nape, 8)
    h.gather(14, 22, line([(16, 70), (28, 100), (42, 130)]), h.at(68, 125, 1.1), nape, 8)
    h.gather(12, 22, line([(84, 74), (98, 106), (110, 140)]), h.at(100, 122, 1.1), nape, 8)
    h.cap(11, 6, brow=(24, 28, 40))
    # Under the temple on the braid's side, where the swept and the gathered locks part.
    row = (70, 93, 116)
    h.lock(11, 30, [h.at(18, p, 1.012) for p in row], [h.at(56, p, 1.018) for p in row],
           [h.at(t, p, 1.015) for t, p in zip((84, 90, 96), row)])
    # The braid: every lock runs from the nape down the braid and ends in a slant, from the left and from the
    # right in turn. What is cut high up takes all that is below it along.
    spine = [(-30, 106, -30), (-41, 130, 16), (-80, 147, 22), (-124, 156, 24), (-166, 161, 24), (-206, 165, 24),
             (-246, 168, 24), (-276, 172, 22), (-322, 177, 20)]

    def on(y):
        for (y0, x0, z0), (y1, x1, z1) in zip(spine, spine[1:]):
            if y >= y1:
                t = (y0 - y) / (y0 - y1)
                return [x0 + (x1 - x0) * t, y, z0 + (z1 - z0) * t]
        return [spine[-1][1], y, spine[-1][2]]

    for level in range(7):
        y = -74 - 31 * level
        for s in (-1, 1):
            low = y - (0 if s < 0 else 15)
            mid = on((low - 30) / 2)
            h.lock(5, 15, [add(nape, [s * 8, k * 5, 0]) for k in (-1, 0, 1)],
                   [add(mid, [s * 13, k * 4, -2]) for k in (-1, 0, 1)],
                   [add(on(low), [-s * 15, k * 5, 9]) for k in (-1, 0, 1)])
    h.lock(8, 12, [add(nape, [k * 5, 0, 0]) for k in (-1, 0, 1)], [add(on(-176), [k * 5, 0, 0]) for k in (-1, 0, 1)],
           [add(on(-326), [k * 16, 0, 0]) for k in (-1, 0, 1)])


def sami(h):
    for k in range(8):  # short all around, from the top to the ears and the neck
        row = [58 + 244 / 8 * (k + i / 2) for i in range(3)]
        ends = [h.at(112 if 120 < p < 240 else 90, p, 1.05) for p in row]
        h.lock(27, 19, [h.at(7, p, 1.03) for p in row], [h.at(55, p, 1.09) for p in row], ends)
    for k in range(3):  # the front, brushed up from the hairline
        row = [-66 + 132 / 3 * (k + i / 2) for i in range(3)]
        h.lock(20, 19, [h.at(50, p, 1.02) for p in row], [h.at(34, p, 1.12) for p in row],
               [h.at(12, p * 1.6, 1.08) for p in row])
    for n, lean in enumerate((-66, -44, -22, 0, 22, 44, 66)):  # the spikes
        a = math.radians(lean)
        base = h.at(abs(lean) * 0.75 + 12, math.copysign(63, lean) if lean else 0, 1.04)
        along = [math.cos(a), -math.sin(a), 0]
        tip = add(base, [math.sin(a), math.cos(a), 0.12], 62 + 8 * (n % 2))
        middle = add(base, add(tip, base, -1), 0.5)
        h.lock(14, 12, [add(base, along, k * 21) for k in (-1, 0, 1)], [add(middle, along, k * 8) for k in (-1, 0, 1)],
               [add(tip, along, k * 0.5) for k in (-1, 0, 1)], 0)
    for s in (-1, 1):  # sideburns down into the beard
        row = lambda theta, far: [h.at(theta, s * p, far) for p in (64, 72, 80)]
        h.lock(9, 13, row(66, 1.03), row(84, 1.06), row(102, 1.04))
    h.crown(8, 19)


def ruth(h):
    bun = [108, -86, -56]
    # Two halves, parted at the front: the left is combed back to the middle of the neck, and the right half, which
    # lies over the ends of the left, into the bun.
    side = [(28, 6), (40, 42), (54, 56), (72, 60), (88, 68), (96, 104), (104, 128), (110, 154), (112, 180)]
    h.comb(6, 14, 28, [(t, -p) for t, p in side] + [(80, -180), (40, -180), (0, 0), (28, -2)], h.at(104, 186, 1.03), 1.045)
    h.comb(7, 14, 28, side[:-1] + [(112, 190), (80, 188), (40, 188), (0, 0), (28, 2)], bun, 1.06, 9)
    for s in (-1, 1):
        h.band(18, 17, [(33, 2 * s), (56, 50 * s), (86, 72 * s)], 14, 1.06)
    for p in (-50, -24, 22, 48):  # a few strands across the front, from the hairline back
        h.lock(4, 8, [h.at(34 + abs(p) / 5, p + k, 1.085) for k in (-4, 0, 4)],
               [h.at(24 + abs(p) / 4, p + 20 + k, 1.11) for k in (-4, 0, 4)],
               [h.at(34 + abs(p) / 4, p + 46 + k, 1.085) for k in (-4, 0, 4)])
    h.cap(12, 10, brow=(24, 30, 42))
    h.ball(bun, 40, [0.5, -0.2, 1], 7, 11, 18)


def make(name, style):
    h = Head(name)
    style(h)
    total = sum(l["strands"] for l in h.locks)
    assert total <= BUDGET, f"{name}: {total} strands"
    # Where accessories sit: they fall when the hair there is cut.
    old = json.loads((DATA / name / "hair3d.json").read_text())
    out = {"bodies": h.who["bodies"], "floor": h.who["floor"], "locks": h.locks, "clips": old["clips"]}
    text = json.dumps(out, separators=(",", ":")).replace('{"strands"', '\n {"strands"')
    (DATA / name / "hair3d.json").write_text(text + "\n")
    print(name, len(h.locks), "locks", total, "strands")


for name, style in (("nell", nell), ("juno", juno), ("kofi", kofi), ("ada", ada), ("sami", sami), ("ruth", ruth)):
    make(name, style)
