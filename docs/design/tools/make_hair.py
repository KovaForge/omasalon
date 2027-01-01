"""Writes data/visitors/<name>/hair.json: the locks that the game fills with strands.

The points follow the shapes in make_visitors.py, in the same drawing units. Run from the repository root:
    python3 docs/design/tools/make_hair.py
"""
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]


def lock(front, strands, width, rows, round_ends=False, curl=0.0):
    """`rows` is the roots, the middle and the ends, each three points from left to right."""
    return {'front': front, 'strands': strands, 'width': width, 'round': int(round_ends), 'curl': curl,
            'p': [[round(x), round(y)] for row in rows for x, y in row]}


def coil(front, strands, middle, radius, root):
    """One round tuft of the outline: wide strands with round ends that fan out from `root` and fill a circle."""
    width = radius * 1.08
    reach = radius - width / 2
    ux, uy = middle[0] - root[0], middle[1] - root[1]
    far = math.hypot(ux, uy)
    towards = math.atan2(uy, ux)
    rows = [[], [], []]
    for turn in (-1, 0, 1):  # the left, middle and right strand of the lock
        at = towards + turn * math.radians(125)
        end = (middle[0] + reach * math.cos(at), middle[1] + reach * math.sin(at))
        # The roots are close behind the tuft: a long straight side would make the round bump angular.
        back = (middle[0] - ux / far * radius * 0.45, middle[1] - uy / far * radius * 0.45)
        start = (back[0] - uy / far * turn * radius * 0.2, back[1] + ux / far * turn * radius * 0.2)
        rows[0].append(start)
        rows[1].append((middle[0] + reach * 0.55 * math.cos(at), middle[1] + reach * 0.55 * math.sin(at)))
        rows[2].append(end)
    return lock(front, strands, round(width), rows, True)


def curly(strands, middle, radius, head, front=0):
    """A tuft of curly hair. Like a coil, but its strands grow from the head, so that a cut anywhere on the way out
    takes what is beyond it and leaves the rest on the head. What is left shrinks (`round` 2)."""
    cx, cy, rx, ry = head
    u, v = (middle[0] - cx) / rx, (middle[1] - cy) / ry
    at = 1.0 / math.hypot(u, v)  # on the edge of the head, straight below the tuft
    root = (cx + u * rx * at, cy + v * ry * at)
    if front:  # a tuft on the forehead grows from above it
        u, v = (middle[0] * 0.75 - cx) / rx, (middle[1] - 70 - cy) / ry
        at = min(1.0, 1.0 / math.hypot(u, v))
        root = (cx + u * rx * at, cy + v * ry * at)
    tuft = coil(front, strands, middle, radius, root)
    far = math.hypot(middle[0] - root[0], middle[1] - root[1]) or 1.0
    side = (-(middle[1] - root[1]) / far, (middle[0] - root[0]) / far)
    for k, turn in enumerate((-1, 0, 1)):
        tuft['p'][k] = [round(root[0] + side[0] * turn * radius * 0.25), round(root[1] + side[1] * turn * radius * 0.25)]
        tuft['p'][3 + k] = [round(middle[0] + side[0] * turn * radius * 0.2), round(middle[1] + side[1] * turn * radius * 0.2)]
    tuft['round'] = 2
    return tuft


def crop(head, width, out, strands, angles):
    """Very short hair just outside the head, behind it. A cut hardly changes it, so the stubs that the scissors
    leave above the head stay joined to it, and no wall shows between them. It takes colour like all hair."""
    cx, cy, rx, ry = head
    def at(a, more):
        return (cx + (rx + more) * math.cos(math.radians(a)), cy + (ry + more) * math.sin(math.radians(a)))
    first, last = angles
    middle = (first + last) / 2
    locks = []
    for a, b in ((first, middle), (middle, last)):
        rows = [[at(x, out + more) for x in (a, (a + b) / 2, b)] for more in (0, 10, 20)]
        locks.append(lock(0, strands, width, rows, True))
    return locks


def between(a, b, f=0.5):
    return [(p[0] + (q[0] - p[0]) * f, p[1] + (q[1] - p[1]) * f) for p, q in zip(a, b)]


def cap(outer, hairline, strands, width):
    """Combed hair on the head: strands from the top down to a temple, side by side between the outline and the
    hairline, so that both edges are smooth. Each edge is three points; they meet at the temple."""
    if outer[0] == hairline[0]:
        outer, hairline = outer[::-1], hairline[::-1]
    rows = [[between([outer[k]], [hairline[k]], f)[0] for f in (0.1, 0.5, 0.9)] for k in range(3)]
    return lock(1, strands, width, rows)


def blob(front, root, middle, radius, width, strands, spread=90):
    """A round bunch whose strands all start at `root`, so that whatever a cut leaves is still joined there."""
    towards = math.atan2(middle[1] - root[1], middle[0] - root[0])
    reach = max(radius - width / 2, 0)
    ends = [(middle[0] + reach * math.cos(towards + t * math.radians(spread)),
             middle[1] + reach * math.sin(towards + t * math.radians(spread))) for t in (-1, 0, 1)]
    roots = [(root[0] - 8 * t * math.sin(towards), root[1] + 8 * t * math.cos(towards)) for t in (-1, 0, 1)]
    return lock(front, strands, width, [roots, between(roots, ends), ends], True)


def kofi():
    # Bumps on the same ring as in the drawing, and on the same places along the forehead.
    head = (0, 5, 250, 252)
    def ring(a, part=1.0):
        return (280 * part * math.cos(math.radians(a)), -80 + 275 * part * math.sin(math.radians(a)))
    front = [(-200, -150), (-125, -200), (-42, -222), (42, -222), (125, -200), (200, -150)]
    # Smaller tufts inside the ring of the outline fill the cloud, behind the head.
    tufts = [curly(3, (s * 228, 108), 42, head) for s in (-1, 1)]  # under all others, where the wall would show
    tufts += [curly(8, ring(a, 0.72), 92, head) for a in range(140, 401, 26)]
    tufts += [curly(9, ring(a), 90, head) for a in range(140, 401, 26)]
    tufts += [curly(7, at, 70, head, 1) for at in front]
    tufts.append(curly(5, (0, -236), 48, head, 1))  # between the two middle ones, where the head would show
    for n, tuft in enumerate(tufts):
        tuft['width'] += n % 2  # unlike neighbours: each tuft takes its own colour
    return {'head': list(head), 'width': 18, 'locks': tufts}


def juno():
    def side(s):
        rows = [[(s * 196, -172), (s * 178, -188), (s * 158, -204)], [(s * 282, 30), (s * 260, 35), (s * 240, 40)],
                [(s * 288, 249), (s * 261, 249), (s * 233, 249)]]
        return lock(1, 9, 50, rows if s < 0 else [row[::-1] for row in rows])

    def rim(s):
        """One strand along each side of the outline, from the crown to the hem: it makes the edge one curve."""
        three = [(s * -14, -290), (s * 262, -175), (s * 307, 249)]
        return lock(0, 1, 40 if s < 0 else 41, [[point] * 3 for point in three])  # unlike widths: no shared colour edge

    locks = [
        lock(0, 30, 60, [[(-40, -268), (0, -280), (40, -268)], [(-256, -128), (0, -30), (256, -128)],
                         [(-296, 249), (0, 249), (296, 249)]]),
        *crop((0, 0, 238, 250), 52, 4, 11, (200, 340)),
        rim(-1), rim(1),
        side(-1), side(1),
        lock(1, 24, 56, [[(-205, -235), (0, -294), (205, -235)], [(-232, -175), (0, -210), (232, -175)],
                         [(-236, -96), (0, -121), (236, -96)]]),
    ]
    return {'head': [0, 0, 238, 250], 'width': 18, 'clips': {'star': [188, -175]}, 'locks': locks}


def nell():
    head = (0, 6, 232, 261)
    locks = crop(head, 36, 2, 11, (200, 340))
    clips = {}
    for side, name in ((-1, 'tie-left'), (1, 'tie-right')):
        root, middle = (side * 170, -222), (side * 238, -268)
        puff = [blob(0, root, middle, 128, 150, 6, 60)]
        puff += [blob(0, root, (middle[0] + 112 * math.cos(math.radians(a)), middle[1] + 112 * math.sin(math.radians(a))), 46, 68, 3)
                 for a in range(0, 360, 36)]
        locks += puff  # one width: the whole puff takes one colour, without rays
        clips[name] = [side * 212, -250, 'back']
    for s in (-1, 1):
        locks.append(cap([(s * 228, -14), (s * 190, -218), (-s * 16, -278)], [(s * 228, -14), (s * 150, -158), (-s * 10, -216)], 11, 22))
    return {'head': list(head), 'width': 18, 'clips': clips, 'locks': locks}


def ada():
    head = (0, 13, 208, 285)
    locks = crop(head, 40, 0, 11, (200, 340))
    locks.append(lock(0, 22, 72, [[(-70, -262), (0, -270), (70, -262)], [(-204, -70), (0, -60), (204, -70)],
                                  [(-184, 90), (0, 110), (184, 90)]], True))
    locks.append(blob(0, (-40, -190), (-70, -228), 128, 150, 7, 95))
    # The plait: strands side by side along its spine, closer together towards the end, then the tuft below the tie.
    for s, width in ((-1, 44), (0, 45), (1, 44)):
        locks.append(lock(1, 2, width, [[(152 + s * 16, -172), (166 + s * 16, -172), (180 + s * 16, -172)],
                                        [(306 + s * 30, 262), (318 + s * 30, 262), (330 + s * 30, 262)],
                                        [(332 + s * 16, 668), (340 + s * 16, 672), (348 + s * 16, 668)]]))
    locks.append(cap([(-205, 5), (-185, -215), (42, -284)], [(-205, 5), (-140, -112), (66, -205)], 11, 22))
    locks.append(cap([(20, -284), (192, -206), (208, 0)], [(46, -205), (160, -128), (208, 0)], 11, 22))
    clips = {f'braid-seam-{n}': [round(x), round(y), 'front', 'vanish']
             for n, (x, y) in enumerate([(264, 95), (296, 172), (313, 262), (322, 345), (329, 425), (335, 505)])}
    clips['braid-tie'] = [344, 566]
    return {'head': list(head), 'width': 18, 'clips': clips, 'locks': locks}


def sami():
    head = (0, 8, 232, 263)
    locks = crop(head, 40, 2, 12, (195, 345))
    locks.append(lock(0, 22, 72, [[(-70, -262), (0, -264), (70, -262)], [(-210, -110), (0, -100), (210, -110)],
                                  [(-204, 60), (0, 80), (204, 60)]], True))
    for s in (-1, 1):
        locks.append(cap([(s * 245, -55), (s * 205, -225), (0, -282)], [(s * 232, -52), (s * 140, -162), (-s * 12, -174)], 11, 22))
    # Each spike: strands that start side by side on the head and meet at its point.
    spikes = (((-232, -118), (-188, -224), (-252, -192)), ((-214, -212), (-118, -256), (-203, -322)),
              ((-132, -246), (-14, -262), (-84, -382)), ((-8, -262), (106, -250), (62, -388)),
              ((112, -252), (194, -216), (192, -338)), ((192, -212), (232, -112), (260, -206)))
    for n, (left, right, tip) in enumerate(spikes):
        roots = [left, between([left], [right])[0], right]
        tips = [tip] * 3
        locks.append(lock(1, 7, 28 + n % 2, [roots, between(roots, tips), tips], True))
    return {'head': list(head), 'width': 18, 'locks': locks}


def ruth():
    head = (0, 7, 214, 253)
    locks = crop(head, 40, 2, 11, (200, 340))
    locks.append(lock(0, 24, 74, [[(-70, -256), (0, -260), (70, -256)], [(-203, -50), (0, -30), (203, -50)],
                                  [(-176, 150), (0, 188), (176, 150)]], True))
    bun = [blob(0, (140, 130), (212, 196), 128, 180, 5, 50)]
    bun += [blob(0, (140, 130), (212 + 84 * math.cos(math.radians(a)), 196 + 84 * math.sin(math.radians(a))), 44, 70, 3)
            for a in range(-60, 200, 36)]
    locks += bun
    locks.append(cap([(-212, 10), (-194, -208), (26, -272)], [(-212, 10), (-128, -130), (18, -192)], 11, 22))
    locks.append(cap([(-18, -272), (196, -206), (212, 10)], [(2, -192), (108, -150), (212, 10)], 11, 22))
    return {'head': list(head), 'width': 18, 'clips': {'bun-swirl': [246, 196, 'back', 'vanish']}, 'locks': locks}


for name, hair in (('kofi', kofi()), ('juno', juno()), ('nell', nell()), ('ada', ada()), ('sami', sami()), ('ruth', ruth())):
    rows = ',\n'.join('    ' + json.dumps(l) for l in hair.pop('locks'))
    head = json.dumps(hair)[1:-1]
    (ROOT / 'data/visitors' / name / 'hair.json').write_text(f'{{{head},\n  "locks": [\n{rows}\n  ]}}\n')
