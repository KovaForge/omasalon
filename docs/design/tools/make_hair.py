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


for name, hair in (('kofi', kofi()), ('juno', juno())):
    rows = ',\n'.join('    ' + json.dumps(l) for l in hair.pop('locks'))
    head = json.dumps(hair)[1:-1]
    (ROOT / 'data/visitors' / name / 'hair.json').write_text(f'{{{head},\n  "locks": [\n{rows}\n  ]}}\n')
