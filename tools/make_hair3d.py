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

    def crown(self, strands, width, wide=30):
        """Over the top from front to back, so that no scalp shows where the other locks meet."""
        row = lambda theta, phi, far: [add(self.at(theta, phi, far), [k * wide, 0, 0]) for k in (-1, 0, 1)]
        self.lock(strands, width, row(34, 0, 1.03), row(0, 0, 1.05), row(48, 180, 1.04))


    def cap(self, strands, front, width=21, sectors=5):
        """The hair that lies under what is combed and tied, so that no scalp shows between the locks."""
        for k in range(sectors):
            row = [60 + 240 / sectors * (k + i / 2) for i in range(3)]
            ends = [self.at(116 if 115 < p < 245 else 92, p, 1.03) for p in row]
            self.lock(strands, width, [self.at(6, p) for p in row], [self.at(60, p, 1.05) for p in row], ends)
        for s in (-1, 1):
            row = [s * 2, s * 34, s * 68]
            self.lock(front, width, [self.at(8, p, 1.02) for p in row], [self.at(30, p, 1.05) for p in row],
                      [self.at(theta, p, 1.02) for theta, p in zip((38, 46, 66), row)])


def nell(h):
    for s in (-1, 1):
        tie = [s * 86, 103, -6]
        # The hairline on this side, from the parting to the nape: theta, phi.
        edge = [(36, 4), (47, 40), (65, 58), (86, 68), (104, 76), (106, 108), (114, 132), (122, 156), (126, 180)]
        means = [(38, 45), (62, 88), (80, 120), (82, 150)]
        for k, mean in enumerate(means):
            line = [h.at(t, s * p, 1.03) for t, p in edge[2 * k:2 * k + 3]]
            h.gather(19, 19, line, h.at(mean[0], s * mean[1], 1.07), tie)
        back = [h.at(t, 180 - s * 4, 1.03) for t in (12, 45, 78)]
        h.gather(8, 19, back, h.at(48, s * 138, 1.08), tie)
        h.ball([s * 118, 136, -8], 43, [s * 0.72, 0.7, 0], 6, 9, 24, 0.35)
    h.cap(18, 14)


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
        h.lock(BUDGET // len(spots) + (n < BUDGET % len(spots)), 25, starts, passes, ends, 2, 0.6)


def ada(h):
    nape = [104, -30, -40]  # where the braid begins
    # The swept front of the drawing: from the parting at the right, high over the forehead, down to the left ear.
    h.lock(42, 21, [h.at(t, p, 1.04) for t, p in ((12, 62), (27, 47), (42, 32))],
           [h.at(16, -45, 1.04), h.at(30, -30, 1.09), h.at(43, -14, 1.07)],
           [h.at(100, -104, 1.05), h.at(86, -80, 1.08), h.at(68, -60, 1.07)])
    line = lambda pts: [h.at(t, p, 1.03) for t, p in pts]
    # The left side, around the back.
    h.gather(24, 21, line([(62, -62), (88, -72), (106, -96)]), h.at(102, -145, 1.08), h.at(100, 160, 1.1), 10)
    h.gather(24, 21, line([(20, -80), (45, -95), (72, -110)]), h.at(75, -155, 1.08), nape, 9)
    h.gather(20, 21, line([(112, -108), (124, -145), (128, 180)]), h.at(112, 165, 1.08), nape, 9)
    # The back from the crown, and the right side.
    h.gather(28, 21, [h.at(8, p, 1.03) for p in (-90, 180, 90)], h.at(68, 172, 1.08), nape, 9)
    h.gather(20, 21, line([(42, 32), (55, 55), (74, 64)]), h.at(72, 92, 1.1), nape, 8)
    h.gather(14, 21, line([(12, 70), (25, 100), (40, 130)]), h.at(70, 125, 1.1), nape, 8)
    h.gather(14, 21, line([(94, 74), (108, 106), (122, 140)]), h.at(108, 122, 1.1), nape, 8)
    h.cap(18, 14)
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
        tip = add(base, [math.sin(a), math.cos(a), 0.12], 52 + 6 * (n % 2))
        middle = add(base, add(tip, base, -1), 0.5)
        h.lock(14, 14, [add(base, along, k * 20) for k in (-1, 0, 1)], [add(middle, along, k * 9) for k in (-1, 0, 1)],
               [add(tip, along, k) for k in (-1, 0, 1)])
    for s in (-1, 1):  # sideburns down into the beard
        row = lambda theta, far: [h.at(theta, s * p, far) for p in (64, 72, 80)]
        h.lock(9, 13, row(66, 1.03), row(84, 1.06), row(102, 1.04))
    h.crown(8, 19)


def ruth(h):
    bun = [108, -86, -56]
    for s in (-1, 1):
        # The hairline: from the parting, past the temple to the ear and behind it to the nape.
        edge = [(34, 16), (47, 44), (64, 58), (84, 66), (102, 72), (106, 106), (114, 130), (122, 156), (126, 180)]
        for k in range(4):
            line = [h.at(t, s * p, 1.035) for t, p in edge[2 * k:2 * k + 3]]
            if s > 0:
                through = h.at(*[(52, 62), (80, 92), (96, 122), (108, 150)][k], 1.08)
                h.gather(18, 20, line, through, bun, 9)
            else:
                through = h.at([58, 82, 100, 112][k], -[76, 100, 128, 155][k], 1.08)
                h.gather(18, 20, line, through, h.at([92, 100, 108, 114][k], 165, 1.09), 10)
    # From the back of the head to the bun.
    h.gather(24, 20, [h.at(t, p, 1.04) for t, p in ((8, -90), (10, 180), (8, 90))], h.at(70, 165, 1.1), bun, 9)
    h.gather(22, 20, [h.at(t, -158, 1.04) for t in (60, 92, 118)], h.at(100, 178, 1.1), bun, 9)
    h.cap(18, 14)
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
