#!/usr/bin/env python3
"""OmaSalon visitors, Look A style: the line-up sheet and the arrival picture.

Reads data/visitors/*.json and writes SVG sources in logical px
(1 unit = 1 logical px, iPad scale 2). Standard library only.

Usage: python3 docs/design/tools/make_visitors.py
Render: rsvg-convert -w 2160 <file>.svg -o <file>.png
"""
import glob
import json
import math
import os
import random

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
DATA = os.path.join(REPO, "data", "visitors")
OUT = os.path.join(REPO, "docs", "design")

CREAM, OAT, SAND, OAK, DOAK = "#f8e6cb", "#eccaa2", "#c49770", "#b8986f", "#8f7353"
INK, BUTTER, SAGE, GLASSES, PINK = "#2b2d42", "#efcf6a", "#8fb3a3", "#3d4a66", "#e27d93"
CHAIR, CARD, TEXT, CHEST = "#c8745a", "#fbf4e8", "#3a3128", "#6e3b24"
BOT = 330  # cape bottom, same as the round-3 figure


def hx(c):
    c = c.lstrip("#")
    return [int(c[i:i + 2], 16) for i in (0, 2, 4)]


def mix(a, b, t):
    A, B = hx(a), hx(b)
    return "#%02x%02x%02x" % tuple(int(round(A[i] + (B[i] - A[i]) * t)) for i in range(3))


def pd(points):
    return "M" + " L".join(f"{x:.1f},{y:.1f}" for x, y in points)


def catmull(pts, n=10):
    P = [pts[0]] + pts + [pts[-1]]
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(
                0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t
                       + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2
                       + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3)
                for j in (0, 1)))
    out.append(pts[-1])
    return out


def resample(poly, step):
    out = [poly[0]]
    carry = 0.0
    for a, b in zip(poly, poly[1:]):
        seg = math.dist(a, b)
        if seg == 0:
            continue
        d = step - carry
        while d <= seg:
            t = d / seg
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
            d += step
        carry = seg - (d - step)
    return out


def ribbon(pts, w0, w1, amp=0.0, freq=0.0, ph=0.0):
    n = len(pts)
    L, R = [], []
    for i, (x, y) in enumerate(pts):
        t = i / (n - 1)
        a, b = pts[max(i - 1, 0)], pts[min(i + 1, n - 1)]
        tx, ty = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(tx, ty) or 1.0
        nx, ny = -ty / ln, tx / ln
        off = amp * t * math.sin(2 * math.pi * freq * t + ph)
        cx, cy = x + nx * off, y + ny * off
        w = (w0 + (w1 - w0) * t) / 2
        L.append((cx + nx * w, cy + ny * w))
        R.append((cx - nx * w, cy - ny * w))
    return L, R


def coil_svg(lk):
    pts = resample(lk["pts"], max(4.0, lk["w0"] * 0.42))
    n = max(1, len(pts) - 1)
    out = []
    for i, (x, y) in enumerate(pts):
        t = i / n
        r = (lk["w0"] + (lk["w1"] - lk["w0"]) * t) * 0.5
        c = lk["col"]
        out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{c}" stroke="{mix(c, "#000000", 0.35)}" stroke-width="1.4"/>')
        out.append(f'<circle cx="{x - r * 0.3:.1f}" cy="{y - r * 0.3:.1f}" r="{r * 0.36:.1f}" fill="{lk["hi"]}" opacity="0.6"/>')
    return "\n".join(out)


def lock_svg(lk):
    if lk["coil"]:
        return coil_svg(lk)
    pts = lk["pts"]
    L, R = ribbon(pts, lk["w0"], lk["w1"], *lk["wob"])
    s = [f'<path d="{pd(L + R[::-1])} Z" fill="{lk["col"]}"/>']
    n = len(L)
    hip = [((L[i][0] + pts[i][0]) / 2, (L[i][1] + pts[i][1]) / 2) for i in range(int(n * 0.08), int(n * 0.7))]
    if len(hip) > 1:
        s.append(f'<path d="{pd(hip)}" fill="none" stroke="{lk["hi"]}" stroke-width="{max(1.2, lk["w0"] * 0.12):.1f}" stroke-linecap="round" opacity="0.55"/>')
    return "\n".join(s)


# Hair styles. Loose curls, tight coils and long straight hair follow round 3.
# Bob, crop and thin are new for the visitors.
STYLE = {
    "straight": dict(nb=20, nf=6, nfr=6, w0=46, w1=0, amp=0, freq=0, spread=128, tipy=(250, 322), coil=False),
    "bob": dict(nb=14, nf=4, nfr=4, w0=44, w1=0, amp=0, freq=0, spread=104, tipy=(118, 150), coil=False),
    "crop": dict(nb=10, nf=0, nfr=0, w0=34, w1=0, amp=0, freq=0, spread=100, tipy=(70, 100), coil=False),
    "curly": dict(nb=16, nf=6, nfr=5, w0=54, w1=0, amp=15, freq=2.3, spread=170, tipy=(230, 322), coil=False),
    "tight": dict(nb=18, nf=6, nfr=6, w0=34, w1=16, amp=0, freq=0, spread=160, tipy=(230, 300), coil=True),
    "thin": dict(nb=12, nf=2, nfr=3, w0=30, w1=12, amp=4, freq=1.5, spread=84, tipy=(110, 150), coil=False),
}


def gen_hair(style, rng, colour, cap, hi):
    cfg = STYLE[style]
    wob = (cfg["amp"], cfg["freq"], 0.0)

    def mk(pts, w0, w1, col):
        return dict(pts=pts, w0=w0, w1=w1, col=col, hi=hi, wob=wob, coil=cfg["coil"])

    back, front, fr = [], [], []
    for _ in range(cfg["nb"]):
        a = rng.uniform(-math.pi + 0.1, -0.1)
        r = (100 * 0.92 * math.cos(a), -8 + 112 * 0.92 * math.sin(a))
        sg = 1 if math.cos(a) >= 0 else -1
        if abs(math.cos(a)) < 0.15:
            sg = rng.choice([-1, 1])
        sp = rng.uniform(0.7, 1.0)
        tx, ty = sg * cfg["spread"] * sp, rng.uniform(*cfg["tipy"])
        m1 = (r[0] + sg * rng.uniform(20, 40), r[1] - rng.uniform(0, 14))
        m2 = (tx * 0.82, (r[1] + ty) * 0.5 + rng.uniform(-8, 8))
        pts = catmull([r, m1, m2, (tx, ty)])
        back.append(mk(pts, cfg["w0"] * rng.uniform(0.85, 1.1), cfg["w1"], mix(colour, cap, rng.uniform(0, 0.25))))
    for _ in range(min(cfg["nf"], 4)):
        sg = rng.choice([-1, 1])
        a = rng.uniform(-0.1, 0.5) if sg > 0 else math.pi + rng.uniform(-0.5, 0.1)
        r = (100 * math.cos(a), -8 + 112 * math.sin(a))
        tx, ty = sg * cfg["spread"] * rng.uniform(0.95, 1.1), rng.uniform(*cfg["tipy"])
        pts = catmull([r, (r[0] + sg * 26, r[1] + 60), (tx * 0.92, 190), (tx, ty)])
        front.append(mk(pts, cfg["w0"] * 0.55, cfg["w1"], mix(colour, hi, rng.uniform(0, 0.2))))
    for _ in range(cfg["nfr"]):
        a = rng.uniform(-2.7, -0.55)
        r = (100 * math.cos(a), -8 + 116 * math.sin(a))
        tx, ty = r[0] * 0.9 + rng.uniform(-5, 5), rng.uniform(-54, -40)
        pts = catmull([r, (r[0] * 0.98, (r[1] + ty) / 2 - 4), (tx, ty)])
        fr.append(mk(pts, cfg["w0"] * 0.5, 0.0, mix(colour, hi, rng.uniform(0, 0.25))))
    return back, front, fr


FRINGE_BASE = ("M -104,-20 C -108,-124 -60,-134 0,-134 C 60,-134 108,-124 104,-20 "
               "Q 80,-60 60,-56 Q 40,-74 20,-62 Q 0,-78 -20,-62 Q -40,-74 -60,-56 Q -80,-60 -104,-20 Z")


def cape(width, colour):
    bw = 178
    d = (f"M -118,200 Q -124,174 -72,166 L -40,160 Q 0,200 40,160 L 72,166 Q 124,174 118,200 "
         f"Q 158,226 {bw},{BOT - 40} Q {bw},{BOT} {bw - 30},{BOT} L {-(bw - 30)},{BOT} "
         f"Q {-bw},{BOT} {-bw},{BOT - 40} Q -158,226 -118,200 Z")
    return (f'<g transform="scale({width} 1)"><path d="{d}" fill="{colour}"/>'
            f'<path d="M 0,200 L 0,{BOT}" stroke="{mix(colour, "#000000", 0.2)}" stroke-width="2" opacity="0.35"/></g>')


def face(skin, f):
    sh = mix(skin, "#4a2414", 0.18)
    rx, ry = f["rx"], f["ry"]
    g = []
    g.append(f'<ellipse cx="{-(rx + 1)}" cy="8" rx="15" ry="23" fill="{skin}"/>')
    g.append(f'<ellipse cx="{rx + 1}" cy="8" rx="15" ry="23" fill="{skin}"/>')
    g.append(f'<ellipse cx="0" cy="0" rx="{rx}" ry="{ry}" fill="{skin}"/>')
    g.append(f'<ellipse cx="{-0.56 * rx:.1f}" cy="38" rx="20" ry="13" fill="{PINK}" opacity="0.5"/>')
    g.append(f'<ellipse cx="{0.56 * rx:.1f}" cy="38" rx="20" ry="13" fill="{PINK}" opacity="0.5"/>')
    if f.get("freckles"):
        for x, y in [(-64, 30), (-52, 44), (-44, 30), (-60, 52), (44, 30), (52, 44), (64, 30), (58, 54), (-8, 30), (8, 30), (0, 24)]:
            g.append(f'<circle cx="{x}" cy="{y}" r="2.2" fill="{sh}" opacity="0.6"/>')
    g.append(f'<path d="M -68,-46 Q -50,-58 -30,-48 M 30,-48 Q 50,-58 68,-46" fill="none" stroke="#3a2116" stroke-width="6" stroke-linecap="round"/>')
    g.append(f'<path d="M 0,14 q -6,10 2,14" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>')
    g.append('<path d="M -34,52 Q 0,96 34,52 Z" fill="#7a3b2e"/>')
    g.append('<path d="M -26,56 Q 0,62 26,56 L 24,63 Q 0,68 -24,63 Z" fill="#ffffff"/>')
    g.append('<ellipse cx="0" cy="68" rx="14" ry="6" fill="#c9606a"/>')
    for cx in (-42, 42):
        g.append(f'<ellipse cx="{cx}" cy="-6" rx="15" ry="17" fill="#ffffff"/>')
        g.append(f'<circle cx="{cx + (2 if cx > 0 else -2)}" cy="-4" r="8" fill="{INK}"/>')
        g.append(f'<circle cx="{cx + 5}" cy="-9" r="3" fill="#ffffff"/>')
    if f.get("glasses"):
        g.append(f'<circle cx="-42" cy="-8" r="30" fill="#ffffff" fill-opacity="0.18" stroke="{GLASSES}" stroke-width="7"/>')
        g.append(f'<circle cx="42" cy="-8" r="30" fill="#ffffff" fill-opacity="0.18" stroke="{GLASSES}" stroke-width="7"/>')
        g.append(f'<path d="M -12,-10 Q 0,-20 12,-10 M -72,-12 L -96,-16 M 72,-12 L 96,-16" fill="none" stroke="{GLASSES}" stroke-width="6" stroke-linecap="round"/>')
    if f.get("lines"):
        g.append(f'<path d="M 70,-26 L 84,-30 M 72,-12 L 86,-12 M -70,-26 L -84,-30 M -72,-12 L -86,-12" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>')
        g.append(f'<path d="M -44,34 Q -50,46 -40,58 M 44,34 Q 50,46 40,58" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>')
    return "\n".join(g)


def figure(v, cx, hy, s):
    f, h = v["face"], v["hair"]
    rng = random.Random(v["seed"])
    back, front, fr = gen_hair(h["style"], rng, h["colour"], h["cap"], h["highlight"])
    parts = [lock_svg(l) for l in back]
    parts.append(cape(v["body"]["width"], v["clothes"]["colour"]))
    parts.append(f'<path d="M -34,92 L 34,92 L 36,200 Q 0,214 -36,200 Z" fill="{mix(v["skin"], "#4a2414", 0.18)}"/>')
    parts.append(face(v["skin"], f))
    parts.append(f'<g transform="scale({f["rx"] / 96:.3f} {f["ry"] / 112:.3f})"><path d="{FRINGE_BASE}" fill="{h["cap"]}"/></g>')
    parts += [lock_svg(l) for l in fr]
    parts += [lock_svg(l) for l in front]
    return f'<g transform="translate({cx:.1f} {hy:.1f}) scale({s})">\n' + "\n".join(parts) + "\n</g>"


def doc(body):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="2160" height="1620" viewBox="0 0 1080 810">\n'
            '<defs>\n'
            f'<linearGradient id="wall" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{CREAM}"/><stop offset="1" stop-color="{OAT}"/></linearGradient>\n'
            '</defs>\n' + body + '\n</svg>\n')


def lineup(visitors):
    body = ['<rect width="1080" height="810" fill="url(#wall)"/>']
    for i, v in enumerate(visitors):
        x0 = 20 + (i % 3) * 352
        y0 = 20 + (i // 3) * 392
        body.append(f'<rect x="{x0}" y="{y0}" width="336" height="376" rx="18" fill="{CARD}"/>')
        body.append(figure(v, x0 + 168, y0 + 140, 0.56))
        body.append(f'<text x="{x0 + 168}" y="{y0 + 346}" text-anchor="middle" font-family="DejaVu Sans, sans-serif" font-size="22" font-weight="bold" fill="{TEXT}">{v["name"]}, {v["age"]}</text>')
        body.append(f'<text x="{x0 + 168}" y="{y0 + 366}" text-anchor="middle" font-family="DejaVu Sans, sans-serif" font-size="15" fill="{TEXT}">{v["hair"]["arriving"]}, {v["clothes"]["name"]}</text>')
    return doc("\n".join(body))


def arrival(v):
    body = [
        '<rect width="1080" height="810" fill="url(#wall)"/>',
        f'<rect x="0" y="650" width="1080" height="160" fill="{SAND}"/>',
        '<rect x="0" y="646" width="1080" height="6" fill="#b08060" opacity="0.5"/>',
        # door, closed, on the left wall
        f'<rect x="36" y="120" width="200" height="530" fill="{DOAK}"/>',
        f'<rect x="52" y="136" width="168" height="514" fill="{OAK}"/>',
        f'<rect x="72" y="170" width="128" height="200" rx="6" fill="{mix(OAK, "#ffffff", 0.2)}" opacity="0.6"/>',
        f'<rect x="72" y="400" width="128" height="200" rx="6" fill="{mix(OAK, "#ffffff", 0.2)}" opacity="0.6"/>',
        f'<circle cx="198" cy="410" r="9" fill="{BUTTER}"/>',
        # door bell beside the door
        f'<circle cx="268" cy="330" r="16" fill="{BUTTER}" stroke="{DOAK}" stroke-width="4"/>',
        # salon chair on the right
        f'<rect x="700" y="640" width="60" height="10" fill="{DOAK}"/>',
        f'<rect x="722" y="560" width="16" height="84" fill="{DOAK}"/>',
        f'<rect x="640" y="430" width="30" height="190" rx="12" fill="{CHAIR}"/>',
        f'<rect x="640" y="500" width="200" height="40" rx="14" fill="{CHAIR}"/>',
        figure(v, 430, 353, 0.9),
    ]
    return doc("\n".join(body))


def main():
    visitors = []
    for path in glob.glob(os.path.join(DATA, "*.json")):
        with open(path, encoding="utf-8") as fh:
            visitors.append(json.load(fh))
    visitors.sort(key=lambda v: v["order"])
    os.makedirs(OUT, exist_ok=True)
    sheet = os.path.join(OUT, "visitors-lineup.svg")
    scene = os.path.join(OUT, "visitors-arrival.svg")
    with open(sheet, "w", encoding="utf-8") as fh:
        fh.write(lineup(visitors))
    arriving = next(v for v in visitors if v["id"] == "juno")
    with open(scene, "w", encoding="utf-8") as fh:
        fh.write(arrival(arriving))
    print(sheet)
    print(scene)


if __name__ == "__main__":
    main()
