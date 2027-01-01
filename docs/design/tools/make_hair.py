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


def kofi():
    # Bumps on the same ring as in the drawing, and on the same places along the forehead.
    back = [(280 * math.cos(math.radians(a)), -80 + 275 * math.sin(math.radians(a))) for a in range(140, 401, 26)]
    front = [(-200, -150), (-125, -200), (-42, -222), (42, -222), (125, -200), (200, -150)]
    # The middle of the cloud, behind the head and inside the ring of tufts.
    locks = [lock(0, 20, 100, [[(-40, -312), (0, -322), (40, -312)], [(-230, -215), (0, -180), (230, -215)],
                               [(-240, 60), (0, 20), (240, 60)]], True)]
    locks += [coil(0, 9, at, 90, (at[0] * 0.5, -80 + (at[1] + 80) * 0.5)) for at in back]
    locks += [coil(1, 7, at, 70, (at[0] * 0.8, at[1] - 70)) for at in front]
    return {'head': [0, 5, 250, 252], 'width': 18, 'locks': locks}


def juno():
    def side(s):
        rows = [[(s * 252, -150), (s * 240, -162), (s * 222, -174)], [(s * 282, 30), (s * 260, 35), (s * 240, 40)],
                [(s * 288, 249), (s * 261, 249), (s * 233, 249)]]
        return lock(1, 9, 50, rows if s < 0 else [row[::-1] for row in rows])

    def rim(s):
        """One strand along each side of the outline, from the crown to the hem: it makes the edge one curve."""
        three = [(s * -14, -302), (s * 262, -175), (s * 307, 249)]
        return lock(0, 1, 40 if s < 0 else 41, [[point] * 3 for point in three])  # unlike widths: no shared colour edge

    locks = [
        lock(0, 30, 60, [[(-40, -268), (0, -280), (40, -268)], [(-232, -140), (0, -30), (232, -140)],
                         [(-296, 249), (0, 249), (296, 249)]]),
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
