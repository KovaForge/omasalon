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


def coil(front, strands, width, middle, radius, root):
    """Short curls from `root` into one round tuft of the outline."""
    dx, dy = middle[0] - root[0], middle[1] - root[1]
    far = math.hypot(dx, dy)
    ux, uy = dx / far, dy / far
    off = radius - width / 2
    def row(x, y, across, out):
        return [(x - uy * -across, y + ux * -across), (x + ux * out, y + uy * out), (x - uy * across, y + ux * across)]
    return lock(front, strands, width,
                [row(root[0], root[1], off * 0.6, 0), row((root[0] + middle[0]) / 2, (root[1] + middle[1]) / 2, off * 0.9, off * 0.5),
                 row(middle[0], middle[1], off, off)], True, 0.7)


def kofi():
    back = [(-218, 103), (-277, -11), (-279, -139), (-225, -255), (-125, -336), (0, -365),
            (125, -336), (225, -255), (279, -139), (277, -11), (218, 103)]
    front = [(-200, -150), (-125, -200), (-42, -222), (42, -222), (125, -200), (200, -150)]
    locks = [coil(0, 9, 72, at, 82, (at[0] * 0.55, -80 + (at[1] + 80) * 0.55)) for at in back]
    locks += [coil(1, 7, 58, at, 66, (at[0] * 0.8, at[1] - 75)) for at in front]
    return {'head': [0, 5, 250, 252], 'width': 18, 'locks': locks}


def juno():
    def side(s):
        rows = [[(s * 265, -150), (s * 250, -165), (s * 235, -180)], [(s * 286, 30), (s * 262, 35), (s * 240, 40)],
                [(s * 284, 248), (s * 259, 248), (s * 233, 248)]]
        return lock(1, 7, 56, rows if s < 0 else [row[::-1] for row in rows])
    locks = [
        lock(0, 28, 62, [[(-36, -286), (0, -316), (36, -286)], [(-274, -150), (0, -30), (274, -150)],
                         [(-297, 248), (0, 248), (297, 248)]]),
        side(-1), side(1),
        lock(1, 22, 60, [[(-228, -232), (0, -312), (228, -232)], [(-250, -170), (0, -215), (250, -170)],
                         [(-234, -98), (0, -121), (234, -98)]]),
    ]
    return {'head': [0, 0, 238, 250], 'width': 18, 'clips': {'star': [188, -175]}, 'locks': locks}


for name, hair in (('kofi', kofi()), ('juno', juno())):
    rows = ',\n'.join('    ' + json.dumps(l) for l in hair.pop('locks'))
    head = json.dumps(hair)[1:-1]
    (ROOT / 'data/visitors' / name / 'hair.json').write_text(f'{{{head},\n  "locks": [\n{rows}\n  ]}}\n')
