"""Draws the six visitors: every part as its own SVG, their data files and one sheet of all six.

Standard library only, plus rsvg-convert for the PNG of the sheet. Run from the repository root:
    python3 docs/design/tools/make_visitors.py
The game draws with Qt SVG, so the parts use no clip paths, masks or filters.
"""
import json
import math
import shutil
import subprocess
from pathlib import Path

VOICES = {  # the voice fits the person: data/voices.json says what each one is
    'kofi': {'sex': 'male', 'age': 'child', 'id': 'English_Strong-WilledBoy'},
    'juno': {'sex': 'female', 'age': 'child', 'id': 'English_PlayfulGirl'},
    'nell': {'sex': 'female', 'age': 'child', 'id': 'English_LovelyGirl'},
    'sami': {'sex': 'male', 'age': 'adult', 'id': 'English_Jovialman'},
    'ada': {'sex': 'female', 'age': 'adult', 'id': 'English_Upbeat_Woman'},
    'ruth': {'sex': 'female', 'age': 'grandparent', 'id': 'English_Wiselady'},
}
ROOT = Path(__file__).resolve().parents[3]
EYE, LIP, WALL, INK = '#2b211c', '#7a3e2e', '#ccd5c2', '#3f4a3c'
MOODS = ('smile', 'calm', 'surprise', 'delight')
# One frame for every part, in drawing units. The head is 460 wide with its middle at 0, 0.
BOX = (-500, -450, 1000, 1450)
BOTTOM = BOX[1] + BOX[3]

def c(x, y, r, fill, extra=''): return f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{r}" fill="{fill}" {extra}/>'
def e(x, y, rx, ry, fill, extra=''): return f'<ellipse cx="{x:.0f}" cy="{y:.0f}" rx="{rx}" ry="{ry}" fill="{fill}" {extra}/>'
def p(d, fill='none', extra=''): return f'<path d="{d}" fill="{fill}" {extra}/>'
def line(d, colour, w): return p(d, 'none', f'stroke="{colour}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"')

HEADS = {
    'round':   'M0 -248 C160 -248 252 -140 252 5 C252 160 150 258 0 258 C-150 258 -252 160 -252 5 C-252 -140 -160 -248 0 -248Z',
    'pointed': 'M0 -255 C165 -255 232 -145 232 -20 C232 110 105 255 0 268 C-105 255 -232 110 -232 -20 C-232 -145 -165 -255 0 -255Z',
    'wide':    'M0 -250 C185 -250 238 -160 238 -10 C238 185 180 250 0 250 C-180 250 -238 185 -238 -10 C-238 -160 -185 -250 0 -250Z',
    'long':    'M0 -272 C130 -272 208 -165 208 0 C208 175 125 298 0 298 C-125 298 -208 175 -208 0 C-208 -165 -130 -272 0 -272Z',
    'square':  'M0 -255 C170 -255 232 -180 232 -60 L232 140 C232 232 170 272 90 272 L-90 272 C-170 272 -232 232 -232 140 L-232 -60 C-232 -180 -170 -255 0 -255Z',
    'small':   'M0 -245 C140 -245 214 -150 214 -30 C214 120 90 250 0 260 C-90 250 -214 120 -214 -30 C-214 -150 -140 -245 0 -245Z',
}

def scallops(cx, cy, radius, ball, angles, colour):
    return ''.join(c(cx + radius * math.cos(math.radians(a)), cy + radius * math.sin(math.radians(a)), ball, colour) for a in angles)

# Hair: what lies behind the head, and what lies on it. Big solid shapes only.
def cloud_back(h): return e(0, -80, 300, 280, h) + scallops(0, -80, 285, 82, range(140, 401, 26), h)
def cloud_front(h): return ''.join(c(x, y, 66, h) for x, y in ((-200,-150),(-125,-200),(-42,-222),(42,-222),(125,-200),(200,-150)))

def bob_back(h):
    return p('M0 -322 C225 -322 305 -180 308 10 L328 222 Q330 250 300 250 L-300 250 Q-330 250 -328 222 L-308 10 C-305 -180 -225 -322 0 -322Z', h)
def bob_front(h):
    return (p('M-262 -92 C-258 -245 -140 -312 0 -312 C140 -312 258 -245 262 -92 Q0 -150 -262 -92Z', h)
            + p('M-262 -110 C-250 20 -222 140 -205 248 L-312 248 L-300 -40Z', h)
            + p('M262 -110 C250 20 222 140 205 248 L312 248 L300 -40Z', h))

def puffs_back(h):
    out = ''
    for side in (-1, 1):
        x, y = side * 238, -268
        out += c(x, y, 128, h) + scallops(x, y, 112, 46, range(0, 360, 36), h)
    return out + e(0, -75, 245, 220, h)
def puffs_front(h):
    return (p('M-236 -5 C-255 -220 -140 -292 0 -292 C140 -292 255 -220 236 -5 C205 -120 110 -192 0 -212 C-110 -192 -205 -120 -236 -5Z', h))

def braid_back(h): return e(0, -65, 240, 245, h) + e(-70, -225, 165, 110, h, 'transform="rotate(-18 -70 -225)"')
SPINE = [(236, 40), (292, 150), (318, 290), (330, 420), (338, 540)]
def on_spine(t):
    i = min(int(t), len(SPINE) - 2)
    f = t - i
    return tuple(SPINE[i][k] * (1 - f) + SPINE[i + 1][k] * f for k in (0, 1))

def leaf(n):
    x, y = on_spine(n * 4 / 12)
    side = -1 if n % 2 else 1
    wide = 66 - n * 2.4
    return (f'M{x + side * 4:.0f} {y - 40:.0f} C{x + side * wide * .9:.0f} {y - 42:.0f} {x + side * wide * 1.08:.0f} {y + 18:.0f} {x + side * wide * .55:.0f} {y + 38:.0f} '
            f'C{x + side * wide * .15:.0f} {y + 58:.0f} {x - side * wide * .22:.0f} {y + 56:.0f} {x - side * wide * .3:.0f} {y + 44:.0f} '
            f'C{x - side * wide * .08:.0f} {y + 12:.0f} {x:.0f} {y - 12:.0f} {x + side * 4:.0f} {y - 40:.0f}Z')

def seam(n):
    x, y = on_spine(n * 4 / 12)
    side = -1 if n % 2 else 1
    wide = 66 - n * 2.4
    return f'M{x + side * wide * .9:.0f} {y - 8:.0f} C{x + side * wide:.0f} {y + 22:.0f} {x + side * wide * .4:.0f} {y + 50:.0f} {x - side * wide * .25:.0f} {y + 44:.0f}'

def seams(first):
    return lambda h: ''.join(line(seam(n), shade(h, 0.55), 9) for n in (first, first + 1))

def braid_front(h):
    out = p('M-215 20 C-250 -210 -130 -300 10 -298 C160 -295 240 -190 218 10 C190 -90 120 -160 60 -205 C0 -145 -110 -118 -180 -108 Q-205 -50 -215 20Z', h)
    # A plait: a solid tapering rope, then leaves from left and right that cross in the middle, each over the last.
    out += line('M' + ' L'.join(f'{x} {y}' for x, y in SPINE), h, 62)
    for n in range(12):
        out += p(leaf(n), h, f'stroke="{shade(h, 0.55)}" stroke-width="7" stroke-linejoin="round"')
    return out + p('M318 578 C300 650 352 668 344 694 C394 662 398 614 366 578Z', h)

def spikes_back(h): return e(0, -95, 244, 205, h)
def spikes_front(h):
    d = ('M-238 -40 L-262 -190 L-196 -206 L-205 -328 L-112 -280 L-84 -392 L-4 -300 L62 -398 L104 -288 L196 -344 L192 -232 '
         'L268 -210 L238 -40 C215 -130 170 -160 130 -168 C40 -140 -60 -190 -130 -165 C-190 -150 -222 -110 -238 -40Z')
    return p(d, h, f'stroke="{h}" stroke-width="28" stroke-linejoin="round"')
def beard(h):
    return p('M-238 10 C-270 300 -160 356 0 356 C160 356 270 300 238 10 L196 40 C180 85 120 70 0 66 C-120 70 -180 85 -196 40Z '
             'M0 88 C70 88 112 108 112 140 C112 182 60 208 0 208 C-60 208 -112 182 -112 140 C-112 108 -70 88 0 88Z', h, 'fill-rule="evenodd"')

def bun_swirl(h): return line('M196 166 C262 134 322 196 296 252 C272 298 204 290 208 246 C212 216 246 212 254 234', '#dedbd5', 15)
def bun_back(h):
    return (e(0, -55, 240, 240, h) + e(0, 60, 228, 165, h) + c(212, 196, 128, h)
            + bun_swirl(h))
def bun_front(h):
    return p('M-216 20 C-250 -210 -130 -282 0 -282 C130 -282 250 -210 216 20 C200 -80 150 -130 105 -150 C60 -120 30 -175 10 -195 C-30 -130 -130 -140 -216 20Z', h)

def star(x, y, r, colour):
    pts = [(x + (r if i % 2 == 0 else r * .48) * math.sin(i * math.pi / 5), y - (r if i % 2 == 0 else r * .48) * math.cos(i * math.pi / 5)) for i in range(10)]
    return p('M' + ' L'.join(f'{a:.0f} {b:.0f}' for a, b in pts) + 'Z', colour, f'stroke="{colour}" stroke-width="16" stroke-linejoin="round"')

def star(x, y, r, colour):
    pts = [(x + (r if i % 2 == 0 else r * .48) * math.sin(i * math.pi / 5), y - (r if i % 2 == 0 else r * .48) * math.cos(i * math.pi / 5)) for i in range(10)]
    return p('M' + ' L'.join(f'{a:.0f} {b:.0f}' for a, b in pts) + 'Z', colour, f'stroke="{colour}" stroke-width="16" stroke-linejoin="round"')

def shade(colour, factor):
    return '#' + ''.join(f'{round(int(colour[i:i + 2], 16) * factor):02x}' for i in (1, 3, 5))

def star_part(h): return star(188, -178, 56, '#f2c14e')
def tie(x, a): return f'<rect x="{x}" y="-238" width="96" height="36" rx="18" fill="#e4736a" transform="rotate({a} {x + 48} -220)"/>'
def tie_left(h): return tie(-214, -40)
def tie_right(h): return tie(118, 40)
def braid_tie(h): return e(347, 568, 42, 25, '#e6c27a')
def hoops(h): return EARRINGS
def glasses(h): return GLASSES
def hearing_aid(h): return AID

# Clothes. Patterns are cut to the outline by calculation, because Qt SVG has no clip paths.
def outline(w):
    """The shoulder curve from the neck to the top of the side, as points with falling x."""
    a, b, c_, d = (-70, 330), (-w * .75, 340), (-w, 400), (-w - 20, 490)
    return [tuple((1 - t) ** 3 * a[k] + 3 * (1 - t) ** 2 * t * b[k] + 3 * (1 - t) * t * t * c_[k] + t ** 3 * d[k] for k in (0, 1))
            for t in (i / 60 for i in range(61))]

def half(w, y):
    if y >= 490:
        return w + 20 + (y - 490) * 65 / 910
    return max((-x for x, py in outline(w) if py <= y), default=70)

def top_at(w, x):
    x = abs(x)
    for px, py in outline(w):
        if -px >= x:
            return py + 2
    return 490 + (x - w - 20) * 910 / 65

def band(w, y0, y1, colour, extra=''):
    ys = [y0 + (y1 - y0) * i / 6 for i in range(7)]
    points = [(-half(w, y), y) for y in ys] + [(half(w, y), y) for y in reversed(ys)]
    return p('M' + ' L'.join(f'{x:.0f} {y:.0f}' for x, y in points) + 'Z', colour, extra)

def body(v):
    w, top, skin = v['shoulder'], 340, v['skin']
    shape = (f'M-70 {top-10} C{-w*.75:.0f} {top} {-w} {top+60} {-w-20} {top+150} L{-half(w, BOTTOM):.0f} {BOTTOM} L{half(w, BOTTOM):.0f} {BOTTOM} L{w+20} {top+150} '
             f'C{w} {top+60} {w*.75:.0f} {top} 70 {top-10} Q0 {top+35} -70 {top-10}Z')
    main, second = v['cloth']
    out = p(shape, main)
    kind, pattern = v['wear'], ''
    if kind == 'stripes':
        pattern = ''.join(band(w, y, y + 44, second) for y in range(430, BOTTOM - 44, 100))
        neck = line(f'M-74 {top-6} Q0 {top+48} 74 {top-6}', second, 30)
    elif kind == 'sailor':
        neck = (p(f'M-92 {top-8} L-210 {top+40} L0 {top+205} L210 {top+40} L92 {top-8} L0 {top+92}Z', second)
                + line(f'M-182 {top+44} L0 {top+172} L182 {top+44}', main, 12) + c(0, top+215, 30, '#e4736a'))
    elif kind == 'dots':
        pattern = ''.join(c(px, y, 24, second) for y in range(420, BOTTOM, 100) for x in range(-480, 481, 120)
                          for px in [x + (60 if (y // 100) % 2 else 0)] if abs(px) + 24 < half(w, y - 24) and y - 24 > top_at(w, px))
        neck = ''.join(c(x, top + 22 - abs(x) * .28, 40, second) for x in (-84, -42, 0, 42, 84))
    elif kind == 'wrap':
        neck = p(f'M-72 {top-10} L0 {top+175} L72 {top-10} Q0 {top+30} -72 {top-10}Z', skin)
        pattern = ''.join(line('M' + ' L'.join(f'{x:.0f} {y + (28 if k % 2 else 0)}' for k, x in enumerate(-half(w, y) + 12 + i * (2 * half(w, y) - 24) / 10 for i in range(11))), second, 20)
                          for y in range(590, BOTTOM - 40, 90))
        neck += line(f'M-80 {top-6} L0 {top+185} L80 {top-6}', second, 30) + line(f'M0 {top+185} L-120 {top+290}', second, 30)
    elif kind == 'check':
        for x in range(-450, 451, 110):
            l, r = x, x + 26
            if max(abs(l), abs(r)) < half(w, BOTTOM) - 4:
                pattern += p(f'M{l} {top_at(w, l):.0f} L{r} {top_at(w, r):.0f} L{r} {BOTTOM} L{l} {BOTTOM}Z', second, 'opacity="0.55"')
        pattern += ''.join(band(w, y, y + 26, second, 'opacity="0.55"') for y in range(460, BOTTOM - 26, 110))
        neck = (p(f'M-74 {top-12} L0 {top+70} L-70 {top+110} L-130 {top+12}Z', '#f3ead8') + p(f'M74 {top-12} L0 {top+70} L70 {top+110} L130 {top+12}Z', '#f3ead8')
                + ''.join(c(0, y, 13, '#f3ead8') for y in (top+140, top+215, top+290)))
    else:  # cardigan and pearls
        neck = (p(f'M-96 {top-6} L0 {top+230} L96 {top-6} Q0 {top+40} -96 {top-6}Z', '#f3ead8') + line(f'M-100 {top-4} L0 {top+235} L100 {top-4} M0 {top+235} L0 {BOTTOM}', second, 30)
                + ''.join(c(34, y, 17, '#f3ead8') for y in (top+270, top+345, top+420))
                + ''.join(c(70 * math.sin(a / 5), top - 4 + 66 * math.cos(a / 5), 13, '#fffaf0') for a in range(-7, 8, 2)))
    return out + pattern + neck

def face_base(v):
    cheeks = ''.join(e(s * 135, 100, 44, 27, '#e5776f', 'opacity="0.42"') for s in (-1, 1))
    return cheeks + line(v['nose'], v.get('nose_ink', '#9c6a4a'), 8) + (freckles(None) if v.get('freckles') else '')

def brows(v, mood):
    lift = {'surprise': -34, 'delight': -8}.get(mood, 0)
    return ''.join(line(f'M{s * v["eye_x"] - 30} {-66 + lift} Q{s * v["eye_x"]} {-82 + lift - v["brow_lift"]} {s * v["eye_x"] + 30} {-66 + lift}', v['brow'], 10)
                   for s in (-1, 1))

def eyes(v, mood):
    xs = (-v['eye_x'], v['eye_x'])
    if mood == 'delight':
        return ''.join(line(f'M{x - 30} 22 Q{x} -24 {x + 30} 22', EYE, 17) for x in xs)
    return ''.join(e(x, 10, 24, 30, EYE) + c(x + 8, -2, 7.5, '#ffffff') for x in xs)

def blink(v):
    return ''.join(line(f'M{x - 28} 10 Q{x} 34 {x + 28} 10', EYE, 11) for x in (-v['eye_x'], v['eye_x']))

def mouth(v, mood):
    lip, w = v.get('lip', LIP), v['smile']
    if mood == 'surprise':
        return e(0, 142, 22, 26, lip)
    wide, deep, y = {'smile': (w, 182, 125), 'calm': (w * .68, 152, 134), 'delight': (w * 1.32, 213, 118)}[mood]
    return line(f'M{-wide:.0f} {y} Q0 {deep} {wide:.0f} {y}', lip, 17 if mood == 'delight' else 14)

def head(v):
    out = f'<rect x="-62" y="180" width="124" height="190" rx="40" fill="{shade(v["skin"], 0.85)}"/>'
    if v['ears']:
        out += ''.join(e(s * v['ear_x'], 35, 36, 50, v['skin']) for s in (-1, 1))
    return out + p(HEADS[v['head']], v['skin'])

def freckles(h):
    return ''.join(c(s * x, y, r, '#a96a48') for s in (-1, 1) for x, y, r in ((112, 66, 8), (144, 82, 7), (94, 92, 7), (168, 62, 6)))

AID = (line('M262 -8 C312 -14 318 62 276 78', '#2f9fd0', 30) + line('M276 76 Q252 80 244 52', '#f3ead8', 10)
       + '<circle cx="244" cy="48" r="17" fill="#2f9fd0"/>')
GLASSES = (f'<g fill="none" stroke="#b5523f" stroke-width="15"><circle cx="-85" cy="12" r="66"/><circle cx="85" cy="12" r="66"/>'
           '<path d="M-19 6 Q0 -10 19 6 M-151 8 L-212 -4 M151 8 L212 -4"/></g>')
EARRINGS = ''.join(f'<circle cx="{x}" cy="128" r="42" fill="none" stroke="#f0b93a" stroke-width="18"/>' for x in (-212, 212))

VISITORS = [
    dict(name='Nell', age=8, child=True, head='pointed', skin='#f6d3b8', hair='#c9642f', brow='#b9744a', back=puffs_back, front=puffs_front,
         hairstyle='puffs', smiles=0.65, ears=True, ear_x=228, eye_x=88, brow_lift=4, smile=56, nose='M-8 60 Q0 70 10 60', shoulder=195, wear='dots', cloth=('#4f8f8b', '#f6e7c8'), freckles=True, accessories=[('tie-left', tie_left, 'over'), ('tie-right', tie_right, 'over')]),
    dict(name='Juno', age=10, child=True, head='wide', skin='#e0ab7e', hair='#241c22', brow='#5a4650', back=bob_back, front=bob_front,
         hairstyle='bob', smiles=0.45, ears=False, ear_x=0, eye_x=92, brow_lift=0, smile=50, nose='M-6 54 Q8 66 -4 70', shoulder=215, wear='sailor', cloth=('#33527a', '#f3ead8'),
         accessories=[('star', star_part, 'over')]),
    dict(name='Kofi', age=7, child=True, head='round', skin='#8a5638', hair='#251912', brow='#3c271c', back=cloud_back, front=cloud_front,
         hairstyle='curls', smiles=0.8, ears=True, ear_x=246, eye_x=86, brow_lift=8, smile=66, lip='#3f1710', nose_ink='#4c2a18', nose='M-14 62 Q0 74 14 62', shoulder=200, wear='stripes', cloth=('#e8903f', '#7c3f52'), accessories=[('hearing-aid', hearing_aid, 'under')]),
    dict(name='Ada', age=38, child=False, head='long', skin='#a9704c', hair='#4a2a20', brow='#6a4133', back=braid_back, front=braid_front,
         hairstyle='side-braid', smiles=0.6, ears=True, ear_x=204, eye_x=82, brow_lift=2, smile=58, lip='#4f1f18', nose_ink='#6b3f28', nose='M2 38 Q-12 66 6 70', shoulder=300, wear='wrap', cloth=('#7e4a7b', '#f0c36a'),
         accessories=[(f'braid-seam-{n}', seams(2 * n), 'over') for n in range(6)] + [('braid-tie', braid_tie, 'over'), ('hoops', hoops, 'over')]),
    dict(name='Sami', age=34, child=False, head='square', skin='#d79c74', hair='#3a2b24', brow='#5c463a', back=spikes_back, front=spikes_front,
         hairstyle='spikes', sits=30, smiles=0.5, ears=True, ear_x=234, eye_x=90, brow_lift=-6, smile=60, nose='M-10 36 Q-16 62 10 64', shoulder=400, wear='check', cloth=('#5d7d4a', '#2f4430'), beard=True, accessories=[]),
    dict(name='Ruth', age=76, child=False, head='small', skin='#c68e68', hair='#b9b6b0', brow='#a8a39b', back=bun_back, front=bun_front,
         hairstyle='low-bun', smiles=0.7, ears=True, ear_x=210, eye_x=85, brow_lift=4, smile=52, nose='M0 40 Q-14 60 2 66', shoulder=285, wear='cardigan', cloth=('#4d6b88', '#2f475f'),
         accessories=[('glasses', glasses, 'under'), ('bun-swirl', bun_swirl, 'over')]),
]

# What happens to an accessory when the hair it holds on to is cut. The others are not held by hair.
HELD_BY_HAIR = {
    'tie-left': 'The tie holds its puff. When the puff is cut down to the tie, the tie drops to the floor. It comes back with grow-back or undo.',
    'tie-right': 'The tie holds its puff. When the puff is cut down to the tie, the tie drops to the floor. It comes back with grow-back or undo.',
    'star': 'The star is clipped to the hair at its spot. When the hair there is cut away, it drops to the floor. It comes back with grow-back or undo.',
    'braid-tie': 'The tie holds the braid end. It drops when the braid is cut above it or opens into loose hair, and comes back with grow-back or undo.',
}

def drawn(v):
    """The layers of one visitor from back to front: name -> drawing. Faces are per mood."""
    h = v['hair']
    layers = {'hair-back': v['back'](h), 'body': body(v), 'head': head(v), 'face': face_base(v)}
    layers.update({'brows': brows, 'eyes': eyes, 'mouth': mouth})
    if v.get('beard'):
        layers['beard'] = beard(h)
    layers.update({n: draw(h) for n, draw, where in v['accessories'] if where == 'under'})
    layers['hair-front'] = v['front'](h)
    layers.update({n: draw(h) for n, draw, where in v['accessories'] if where == 'over'})
    return layers

def composed(v, mood='smile', skin=None):
    v = dict(v, skin=skin or v['skin'])
    return ''.join(d(v, mood) if callable(d) else d for d in drawn(v).values())

def part(path, content):
    x, y, w, h = BOX
    path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="{x} {y} {w} {h}">\n{content}\n</svg>\n')

def write_visitor(v):
    key = v['name'].lower()
    folder = ROOT / 'data/visitors' / key
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    layers = drawn(v)
    for name, content in layers.items():
        if callable(content):
            for mood in MOODS:
                part(folder / f'{name}-{mood}.svg', content(v, mood))
        else:
            part(folder / f'{name}.svg', content)
    part(folder / 'blink.svg', blink(v))
    scale = 0.83 if v['child'] else 1
    about = {
        'name': v['name'], 'age': v['age'], 'voice': VOICES[key], 'skin': v['skin'], 'hairColour': v['hair'], 'hairstyle': v['hairstyle'],
        'smiles': v['smiles'], 'scale': scale, **({'sits': v['sits']} if 'sits' in v else {}),
        'art': [BOX[0] // 2, BOX[1] // 2, BOX[2] // 2, BOX[3] // 2],
        'eyes': [[-v['eye_x'] / 2, 5], [v['eye_x'] / 2, 5]],
        'layers': list(layers),
        'accessories': [{'part': n, 'hair': where, **({'whenCut': HELD_BY_HAIR[n]} if n in HELD_BY_HAIR else {})}
                        for n, _, where in v['accessories']],
    }
    (ROOT / 'data/visitors' / f'{key}.json').write_text(json.dumps(about, indent=2) + '\n')

def sheet():
    out = [f'<rect width="2160" height="1620" fill="{WALL}"/>']
    for i, v in enumerate(VISITORS):
        x, y, s = (i % 3) * 720, (i // 3) * 810, .70 * (.83 if v['child'] else 1)
        # A nested drawing cuts the body off at the edge of its cell.
        out.append(f'<svg x="{x}" y="{y}" width="720" height="740" viewBox="{-360 / s:.0f} {-318 / s:.0f} {720 / s:.0f} {740 / s:.0f}">{composed(v)}</svg>')
        out.append(f'<text x="{x + 360}" y="{y + 790}" font-family="sans-serif" font-size="46" text-anchor="middle" fill="{INK}">{v["name"]}, {v["age"]}</text>')
    path = ROOT / 'docs/design/visitors.svg'
    path.write_text('<svg xmlns="http://www.w3.org/2000/svg" width="2160" height="1620" viewBox="0 0 2160 1620">' + ''.join(out) + '</svg>\n')
    subprocess.run(['rsvg-convert', str(path), '-o', str(path.with_suffix('.png'))], check=True)

if __name__ == '__main__':
    for visitor in VISITORS:
        write_visitor(visitor)
    sheet()
