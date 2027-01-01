#!/usr/bin/env python3
"""OmaSalon visitors, look A style: the line-up sheet, the hair-hidden row and the arrival picture.

Reads data/visitors/*.json and writes SVG sources in logical px
(1 unit = 1 logical px, iPad scale 2). Standard library only.
The arrival uses the look A room from data/looks/workshop/room-landscape.svg.

Usage: python3 docs/design/tools/make_visitors.py
Render: rsvg-convert -w 2160 <file>.svg -o <file>.png
"""
import glob
import json
import math
import os
import random
import re

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
DATA = os.path.join(REPO, "data", "visitors")
LOOK_A_ROOM = os.path.join(REPO, "data", "looks", "workshop", "room-landscape.svg")
OUT = os.path.join(REPO, "docs", "design")

CREAM, OAT = "#f8e6cb", "#eccaa2"
SAND, OAK, DOAK, BUTTER = "#c49770", "#b8986f", "#8f7353", "#efcf6a"
INK, GLASSES, PINK, SAGE = "#2b2d42", "#3d4a66", "#e27d93", "#8fb3a3"
CHAIR, CARD, TEXT = "#c8745a", "#fbf4e8", "#3a3128"
BOT = 330  # cape bottom in figure units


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
        seg = ((b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2) ** 0.5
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
        ln = (tx * tx + ty * ty) ** 0.5 or 1.0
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


# mass: the solid hair behind the face. It hides the gaps between strands and the head.
STYLE = {
    "straight": dict(nb=20, nf=6, nfr=0, w0=46, w1=0, amp=0, freq=0, spread=128, tipy=(250, 322), coil=False, mass="long"),
    "bob": dict(nb=0, nf=0, nfr=0, w0=46, w1=0, amp=0, freq=0, spread=100, tipy=(110, 130), coil=False, mass="bob"),
    "crop": dict(nb=0, nf=0, nfr=0, w0=34, w1=0, amp=0, freq=0, spread=100, tipy=(70, 100), coil=False, mass="dome"),
    "curly": dict(nb=16, nf=6, nfr=5, w0=30, w1=30, amp=10, freq=2.3, spread=170, tipy=(230, 322), coil=True, mass="long"),
    "tight": dict(nb=0, nf=0, nfr=0, w0=34, w1=16, amp=0, freq=0, spread=160, tipy=(230, 300), coil=True, mass="coils"),
    "thin": dict(nb=0, nf=0, nfr=0, w0=22, w1=8, amp=0, freq=0, spread=100, tipy=(110, 150), coil=False, mass="dome"),
}


def gen_hair(style, rng, colour, cap, hi):
    cfg = STYLE[style]
    wob = (cfg["amp"], cfg["freq"], 0.0)

    def mk(pts, w0, w1, col):
        return dict(pts=pts, w0=w0, w1=w1, col=col, hi=hi, wob=wob, coil=cfg["coil"])

    back, front, fr = [], [], []
    for _ in range(cfg["nb"]):
        a = rng.uniform(-math.pi + 0.1, -0.1)
        r = (0.86 * 100 * math.cos(a), -6 + 0.86 * 112 * math.sin(a))
        sg = 1 if math.cos(a) >= 0 else -1
        if abs(math.cos(a)) < 0.15:
            sg = rng.choice([-1, 1])
        sp = rng.uniform(0.7, 1.0)
        tx, ty = sg * cfg["spread"] * sp, rng.uniform(*cfg["tipy"])
        m1 = (r[0] + sg * rng.uniform(8, 16), r[1] + rng.uniform(10, 26))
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


def mass_svg(kind, colour, hi, rx, ry, rng):
    if kind == "dome":
        return f'<ellipse cx="0" cy="-10" rx="{rx + 6}" ry="{ry + 6}" fill="{colour}"/>'
    if kind in ("long", "bob"):
        bottom = 130 if kind == "long" else 104
        s = rx + 12
        d = (f"M {-s},{bottom} L {-s},-10 Q {-s},{-(ry + 20)} 0,{-(ry + 22)} "
             f"Q {s},{-(ry + 20)} {s},-10 L {s},{bottom} Q 0,{bottom + 14} {-s},{bottom} Z")
        return f'<path d="{d}" fill="{colour}"/>'
    if kind == "coils":
        out = []
        ex, ey = rx + 24, ry + 20
        stroke = mix(colour, "#000000", 0.35)
        for gy in range(-int(ey), 70, 17):
            for gx in range(-int(ex), int(ex) + 1, 17):
                jx, jy = gx + rng.uniform(-4, 4), gy + rng.uniform(-4, 4)
                if (jx / ex) ** 2 + ((jy + 10) / ey) ** 2 <= 1.0:
                    out.append(f'<circle cx="{jx:.1f}" cy="{jy:.1f}" r="12" fill="{colour}" stroke="{stroke}" stroke-width="1.4"/>')
                    out.append(f'<circle cx="{jx - 4:.1f}" cy="{jy - 4:.1f}" r="4" fill="{hi}" opacity="0.6"/>')
        return "\n".join(out)
    return ""


FRINGE_BASE = ("M -104,-20 C -108,-124 -60,-134 0,-134 C 60,-134 108,-124 104,-20 "
               "Q 80,-60 60,-56 Q 40,-74 20,-62 Q 0,-78 -20,-62 Q -40,-74 -60,-56 Q -80,-60 -104,-20 Z")


SALON = ("M -210,330 L -210,240 Q -210,160 -150,150 Q -150,136 -110,130 L -58,124 "
         "Q 0,162 58,124 L 110,130 Q 150,136 150,150 Q 210,160 210,240 L 210,330 Z")
TRIM = "#6f9a8a"


def salon_cape(collar, width):
    """One salon cape for every visitor. Only the visitor's own collar shows in the neckline."""
    rx = 40 + 20 * width
    return (f'<ellipse cx="0" cy="130" rx="{rx:.1f}" ry="36" fill="{collar}"/>'
            f'<path d="{SALON}" fill="{SAGE}"/>'
            f'<path d="M -110,130 L -58,124 Q 0,162 58,124 L 110,130" fill="none" stroke="{TRIM}" stroke-width="5" stroke-linejoin="round"/>')


def head_path(kind, rx, ry):
    if kind == "square":
        return (f"M {-rx},{-ry * 0.1:.1f} C {-rx},{-ry * 1.05:.1f} {rx},{-ry * 1.05:.1f} {rx},{-ry * 0.1:.1f} "
                f"L {rx},{ry * 0.45:.1f} Q {rx * 0.95:.1f},{ry * 0.95:.1f} {rx * 0.55:.1f},{ry} "
                f"L {-rx * 0.55:.1f},{ry} Q {-rx * 0.95:.1f},{ry * 0.95:.1f} {-rx},{ry * 0.45:.1f} Z")
    if kind == "narrow":
        return (f"M {-rx},{-ry * 0.05:.1f} C {-rx},{-ry * 1.0:.1f} {rx},{-ry * 1.0:.1f} {rx},{-ry * 0.05:.1f} "
                f"C {rx},{ry * 0.6:.1f} {rx * 0.5:.1f},{ry} 0,{ry} C {-rx * 0.5:.1f},{ry} {-rx},{ry * 0.6:.1f} {-rx},{-ry * 0.05:.1f} Z")
    return None  # round and oval use the ellipse


def nose_svg(kind, sh):
    if kind == "button":
        return f'<circle cx="0" cy="26" r="5" fill="{sh}" opacity="0.5"/>'
    if kind == "broad":
        return f'<path d="M -10,22 Q 0,34 10,22" fill="none" stroke="{sh}" stroke-width="4" stroke-linecap="round"/>'
    if kind == "long":
        return f'<path d="M 2,8 Q -6,24 -2,34 Q 0,37 4,34" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>'
    if kind == "hook":
        return f'<path d="M 2,10 Q 10,20 2,32 Q -2,34 -8,30" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>'
    if kind == "pointed":
        return f'<path d="M -4,14 L 0,34 L 5,16" fill="none" stroke="{sh}" stroke-width="3" stroke-linejoin="round"/>'
    return f'<path d="M 0,14 q -6,10 2,14" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>'


def mouth_svg(kind, mw):
    if kind == "grin":
        return f'<path d="M {-mw},56 Q 0,76 {mw},56" fill="none" stroke="#8a3b33" stroke-width="5" stroke-linecap="round"/>'
    if kind == "wide":
        return ('<path d="M {a},52 Q 0,104 {b},52 Z" fill="#7a3b2e"/>'
                '<path d="M {c},56 Q 0,62 {d},56 L {e},63 Q 0,68 {f},63 Z" fill="#ffffff"/>'
                '<ellipse cx="0" cy="72" rx="16" ry="7" fill="#c9606a"/>').format(
            a=-mw, b=mw, c=-mw * 0.75, d=mw * 0.75, e=mw * 0.7, f=-mw * 0.7)
    if kind == "neutral":
        return f'<path d="M {-mw / 2},62 L {mw / 2},62" fill="none" stroke="#8a3b33" stroke-width="4" stroke-linecap="round"/>'
    if kind == "pursed":
        return '<ellipse cx="0" cy="62" rx="6" ry="5" fill="#8a3b33"/>'
    if kind == "small":
        return f'<path d="M {-mw / 2},60 Q 0,66 {mw / 2},60" fill="none" stroke="#8a3b33" stroke-width="4" stroke-linecap="round"/>'
    # open smile, the default
    return (f'<path d="M {-mw},52 Q 0,96 {mw},52 Z" fill="#7a3b2e"/>'
            f'<path d="M {-mw * 0.75:.1f},56 Q 0,62 {mw * 0.75:.1f},56 L {mw * 0.7:.1f},63 Q 0,68 {-mw * 0.7:.1f},63 Z" fill="#ffffff"/>'
            '<ellipse cx="0" cy="68" rx="14" ry="6" fill="#c9606a"/>')


def face(skin, f):
    sh = mix(skin, "#4a2414", 0.18)
    rx, ry = f["rx"], f["ry"]
    sp = f.get("eye_spacing", 42)
    es = f.get("eye_size", 1.0)
    iris = f.get("iris", INK)
    bc = f.get("brow_colour", "#3a2116")
    bw = f.get("brow_weight", 6)
    ba = f.get("brow_arch", 0)
    bt = f.get("brow_tilt", 0)
    mw = f.get("mouth_width", 34)
    blush = f.get("blush", 0.5)
    g = []
    if not f.get("ears_covered"):
        g.append(f'<ellipse cx="{-(rx + 1)}" cy="8" rx="15" ry="23" fill="{skin}"/>')
        g.append(f'<ellipse cx="{rx + 1}" cy="8" rx="15" ry="23" fill="{skin}"/>')
    hp = head_path(f.get("head", "round"), rx, ry)
    if hp:
        g.append(f'<path d="{hp}" fill="{skin}"/>')
    else:
        g.append(f'<ellipse cx="0" cy="0" rx="{rx}" ry="{ry}" fill="{skin}"/>')
    if f.get("cheeks"):
        for sign in (-1, 1):
            g.append(f'<circle cx="{sign * (rx - 16)}" cy="28" r="20" fill="{skin}"/>')
    g.append(f'<ellipse cx="{-0.56 * rx:.1f}" cy="38" rx="20" ry="13" fill="{PINK}" opacity="{blush}"/>')
    g.append(f'<ellipse cx="{0.56 * rx:.1f}" cy="38" rx="20" ry="13" fill="{PINK}" opacity="{blush}"/>')
    if f.get("freckles"):
        for x, y in [(-64, 30), (-52, 44), (-44, 30), (-60, 52), (44, 30), (52, 44), (64, 30), (58, 54), (-8, 30), (8, 30), (0, 24)]:
            g.append(f'<circle cx="{x}" cy="{y}" r="2.2" fill="{sh}" opacity="0.6"/>')
    # brows: outer end at -sp-24 / sp+24, inner end at -sp+24 / sp-24; tilt and arch are per visitor
    g.append(f'<path d="M {-sp - 24},{-46 + bt} Q {-sp},{-58 - ba} {-sp + 24},{-46 - bt} '
             f'M {sp + 24},{-46 + bt} Q {sp},{-58 - ba} {sp - 24},{-46 - bt}" '
             f'fill="none" stroke="{bc}" stroke-width="{bw}" stroke-linecap="round"/>')
    g.append(nose_svg(f.get("nose", "straight"), sh))
    g.append(mouth_svg(f.get("mouth", "open"), mw))
    for sign in (-1, 1):
        cx = sign * sp
        g.append(f'<ellipse cx="{cx}" cy="-6" rx="{15 * es:.1f}" ry="{17 * es:.1f}" fill="#ffffff"/>')
        g.append(f'<circle cx="{cx + sign * 2}" cy="-4" r="{8 * es:.1f}" fill="{iris}"/>')
        g.append(f'<circle cx="{cx + 5 * es:.1f}" cy="{-9 * es:.1f}" r="{3 * es:.1f}" fill="#ffffff"/>')
    if f.get("glasses"):
        g.append(f'<circle cx="{-sp}" cy="-8" r="30" fill="#ffffff" fill-opacity="0.18" stroke="{GLASSES}" stroke-width="7"/>')
        g.append(f'<circle cx="{sp}" cy="-8" r="30" fill="#ffffff" fill-opacity="0.18" stroke="{GLASSES}" stroke-width="7"/>')
        g.append(f'<path d="M {-sp + 30},-10 Q 0,-20 {sp - 30},-10 M {-sp - 30},-12 L {-rx - 4},-16 M {sp + 30},-12 L {rx + 4},-16" '
                 f'fill="none" stroke="{GLASSES}" stroke-width="6" stroke-linecap="round"/>')
    if f.get("lines"):
        g.append(f'<path d="M {sp + 26},-26 L {sp + 40},-30 M {sp + 28},-12 L {sp + 42},-12 '
                 f'M {-sp - 26},-26 L {-sp - 40},-30 M {-sp - 28},-12 L {-sp - 42},-12" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>')
        g.append(f'<path d="M {-sp * 0.95:.1f},34 Q {-sp * 1.1:.1f},46 {-sp * 0.9:.1f},58 '
                 f'M {sp * 0.95:.1f},34 Q {sp * 1.1:.1f},46 {sp * 0.9:.1f},58" fill="none" stroke="{sh}" stroke-width="3" stroke-linecap="round"/>')
    return "\n".join(g)


def figure(v, cx, hy, s, hair=True):
    f, h, b = v["face"], v["hair"], v["body"]
    rx, ry = f["rx"], f["ry"]
    parts = []
    if hair:
        rng = random.Random(v["seed"])
        back, front, fr = gen_hair(h["style"], rng, h["colour"], h["cap"], h["highlight"])
        kind = STYLE[h["style"]]["mass"]
        parts.append(mass_svg(kind, h["colour"], h["highlight"], rx, ry, random.Random(v["seed"] + 1)))
        parts += [lock_svg(l) for l in back]
    nw = v["neck"]["width"]
    parts.append(f'<path d="M {-nw},70 L {nw},70 L {nw + 2},220 L {-nw - 2},220 Z" fill="{mix(v["skin"], "#4a2414", 0.18)}"/>')
    parts.append(salon_cape(v["clothes"]["colour"], b["width"]))
    parts.append(face(v["skin"], f))
    if hair:
        parts.append(f'<g transform="scale({rx / 96:.3f} {ry / 112:.3f})"><path d="{FRINGE_BASE}" fill="{h["cap"]}"/></g>')
        parts += [lock_svg(l) for l in fr]
        parts += [lock_svg(l) for l in front]
    return f'<g transform="translate({cx:.1f} {hy:.1f}) scale({s})">\n' + "\n".join(parts) + "\n</g>"



def doc(body, w=1080, h=810):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{2 * w}" height="{2 * h}" viewBox="0 0 {w} {h}">\n'
            '<defs>\n'
            f'<linearGradient id="wall" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{CREAM}"/><stop offset="1" stop-color="{OAT}"/></linearGradient>\n'
            '</defs>\n' + body + '\n</svg>\n')


def sheet(visitors, hair=True, labels=True):
    body = ['<rect width="1080" height="810" fill="url(#wall)"/>']
    for i, v in enumerate(visitors):
        x0 = 20 + (i % 3) * 352
        y0 = 20 + (i // 3) * 392
        body.append(f'<rect x="{x0}" y="{y0}" width="336" height="376" rx="18" fill="{CARD}"/>')
        body.append(figure(v, x0 + 168, y0 + 140, 0.56, hair=hair))
        if labels:
            body.append(f'<text x="{x0 + 168}" y="{y0 + 346}" text-anchor="middle" font-family="DejaVu Sans, sans-serif" font-size="22" font-weight="bold" fill="{TEXT}">{v["name"]}, {v["age"]}</text>')
            body.append(f'<text x="{x0 + 168}" y="{y0 + 366}" text-anchor="middle" font-family="DejaVu Sans, sans-serif" font-size="15" fill="{TEXT}">{v["hair"]["arriving"]}, {v["clothes"]["name"]}</text>')
    return doc("\n".join(body))


def single(v):
    name = f'<text x="540" y="790" text-anchor="middle" font-family="DejaVu Sans, sans-serif" font-size="24" font-weight="bold" fill="{TEXT}">{v["name"]}, {v["age"]}, in the salon cape</text>'
    return ('<rect width="1080" height="810" fill="url(#wall)"/>'
            + figure(v, 540, 380, 1.1) + "\n" + name)


def room_inner(path):
    s = open(path, encoding="utf-8").read()
    return re.sub(r"^.*?<svg[^>]*>", "", s, flags=re.S).rsplit("</svg>", 1)[0]


def arrival(v):
    body = [
        f'<svg x="0" y="0" width="1080" height="810" viewBox="0 0 2160 1620">{room_inner(LOOK_A_ROOM)}</svg>',
        # door, closed, on the far wall
        f'<rect x="420" y="170" width="150" height="480" fill="{DOAK}"/>',
        f'<rect x="434" y="186" width="122" height="464" fill="{OAK}"/>',
        f'<circle cx="538" cy="420" r="9" fill="{BUTTER}"/>',
        # salon chair: back first, then the visitor, then the seat in front of her
        f'<rect x="724" y="330" width="112" height="270" rx="16" fill="{CHAIR}"/>',
        figure(v, 780, 314, 0.9),
        f'<rect x="700" y="600" width="170" height="34" rx="14" fill="{CHAIR}"/>',
        f'<rect x="772" y="634" width="22" height="18" fill="{DOAK}"/>',
        f'<rect x="742" y="650" width="82" height="8" rx="4" fill="{DOAK}"/>',
    ]
    return doc("\n".join(body))


def main():
    visitors = []
    for path in glob.glob(os.path.join(DATA, "*.json")):
        with open(path, encoding="utf-8") as fh:
            visitors.append(json.load(fh))
    visitors.sort(key=lambda v: v["order"])
    os.makedirs(OUT, exist_ok=True)
    outputs = {
        "visitors-lineup.svg": sheet(visitors),
        "visitors-nohair.svg": sheet(visitors, hair=False, labels=False),
        "visitors-arrival.svg": arrival(next(v for v in visitors if v["id"] == "juno")),
        "visitors-cape.svg": doc(single(next(v for v in visitors if v["id"] == "juno"))),
    }
    for name, text in outputs.items():
        with open(os.path.join(OUT, name), "w", encoding="utf-8") as fh:
            fh.write(text)
        print(os.path.join(OUT, name))


if __name__ == "__main__":
    main()
