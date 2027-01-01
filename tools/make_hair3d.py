#!/usr/bin/env python3
"""Lays each visitor's hair around the head, in the space of docs/CORE_API.md.

It starts from the flat locks of hair.json (drawing units, y down), lifts them onto an ellipsoid for the head,
and adds what a flat drawing cannot show: the sides and the back. Writes data/visitors/<name>/hair3d.json.
"""
import json
import math
import pathlib

DATA = pathlib.Path(__file__).resolve().parent.parent / "data" / "visitors"
BUDGET = 760  # strands, of the core's 900


def make(name):
    who = json.loads((DATA / f"{name}.json").read_text())
    flat = json.loads((DATA / name / "hair.json").read_text())
    unit = 0.5 * who.get("scale", 1)
    cx, cy, w, h = flat["head"]
    rx, ry = w * unit, h * unit
    rz = rx * 0.97

    def lift(p, front):
        x, y = (p[0] - cx) * unit, -(p[1] - cy) * unit
        q = (x / rx) ** 2 + (y / ry) ** 2
        z = rz * math.sqrt(max(1 - q, 0))
        if front:
            z = max(z * 1.07 + 4, 22)
        else:
            z = -(z * 1.07 + 4)
            if y < -0.6 * ry:
                z = -max(-z, 0.5 * rz)
        return [round(x, 1), round(y, 1), round(z, 1)]

    def lock(strands, width, ends, curl, points):
        return {"strands": strands, "round": ends, "width": round(width, 1), "curl": curl,
                "p": [[round(v, 1) for v in p] for p in points]}

    def surface(theta, phi, far=1.0):  # theta from the top, phi from the front
        return [rx * far * math.sin(theta) * math.sin(phi), ry * far * math.cos(theta),
                rz * far * math.sin(theta) * math.cos(phi)]

    locks = []
    if any(l["round"] == 2 for l in flat["locks"]):  # curls all over: tufts that grow from the skull
        golden = math.pi * (3 - math.sqrt(5))
        spots = []
        for i in range(230):
            y = 1 - 1.75 * (i + 0.5) / 230
            theta, phi = math.acos(y), (i * golden) % (2 * math.pi)
            if math.cos(phi) * math.sin(theta) > 0.35 and y < 0.62:
                continue  # the face
            if y < -0.25 and math.cos(phi) > -0.3:
                continue  # the ears and the neck
            spots.append((theta, phi))
        for theta, phi in spots:
            points = []
            for far, drop, spread in ((1.0, 0, 7), (1.13, 3, 10), (1.23, 8, 13)):
                mid = surface(theta, phi, far)
                for side in (-1, 0, 1):
                    points.append([mid[0] + side * spread * math.cos(phi), mid[1] - drop,
                                   mid[2] - side * spread * math.sin(phi)])
            locks.append(lock(max(2, BUDGET // len(spots)), 22 * who.get("scale", 1), 2, 0.25, points))
    else:
        total = sum(l["strands"] for l in flat["locks"])
        k = min(4.0, BUDGET * 0.66 / total)
        low = 0
        for l in flat["locks"]:
            front = l["front"] == 1
            points = [lift(p, front) for p in l["p"]]
            low = min(low, min(p[1] for p in points))
            n = max(1, round(l["strands"] * k))
            width = min(max(l["width"] * unit * 1.5 / k, 7), 40)
            locks.append(lock(n, width, l["round"], l["curl"], points))
        # The sides and the back: hair from the parting down, as long as the longest of the drawn hair.
        end = max(min(low, -0.35 * ry), -2.4 * ry)
        left = BUDGET - sum(l["strands"] for l in locks)
        short = low > -0.5 * ry
        for first, last, share in ((math.radians(62), math.radians(150), 0.27),
                                   (math.radians(145), math.radians(215), 0.46),
                                   (math.radians(210), math.radians(298), 0.27)):
            angles = (first, (first + last) / 2, last)
            points = [surface(math.radians(22), a) for a in angles]
            points += [surface(math.radians(78), a, 1.1) for a in angles]
            for a in angles:
                if short:
                    points.append(surface(math.radians(112 if math.cos(a) < -0.5 else 98), a, 1.06))
                else:
                    points.append([1.16 * rx * math.sin(a), end, 1.02 * rz * math.cos(a) - 8])
            locks.append(lock(max(1, int(left * share)), 11 * who.get("scale", 1), 0, 0.0, points))

    # Where accessories sit, on the front of the head or behind it.
    clips = {}
    for part, c in flat.get("clips", {}).items():
        clips[part] = lift(c[:2], len(c) < 3 or c[2] != "back") + c[3:]
    s = who.get("scale", 1)
    bodies = {
        "head": {"at": [0, 0, 0], "radii": [round(rx), round(ry), round(rz)]},
        "neck": {"at": [0, round(-ry - 8 * s), round(-10 * s)], "radii": [round(46 * s), round(60 * s), round(46 * s)]},
        "shoulders": {"at": [0, round(-ry - 128 * s), round(-20 * s)], "radii": [round(175 * s), round(85 * s), round(95 * s)]},
    }
    out = {"bodies": bodies, "floor": -430, "locks": locks, "clips": clips}
    text = json.dumps(out, separators=(",", ":")).replace('{"strands"', '\n {"strands"')
    (DATA / name / "hair3d.json").write_text(text + "\n")
    print(name, len(locks), "locks", sum(l["strands"] for l in locks), "strands")


for name in ("nell", "juno", "kofi", "ada", "sami", "ruth"):
    make(name)
