# OmaSalon visitors: line-up and arrival, look A

Six visitors for the first playable version, drawn in look A style with strand hair. Still pictures: nothing here is built yet. The final hair is judged in the running prototype.

## Files

| File | What it is |
|---|---|
| `visitors-lineup.svg` / `.png` | The six visitors, in a 3 x 2 sheet. 2160 x 1620 device px |
| `visitors-arrival.svg` / `.png` | The arrival: the door on the left, Juno on the way to the chair |
| `../../data/visitors/*.json` | One data file per visitor: face, body, clothes, hair, arriving style. The voice is empty until the sounds are made |
| `tools/make_visitors.py` | Draws both pictures from the data files. Standard library only |

Rebuild: `python3 docs/design/tools/make_visitors.py`. Render: `rsvg-convert -w 2160 <file>.svg -o <file>.png`.

## The six

| Order | Name | Age | Skin | Face (rx x ry) | Body width | Clothes | Arriving hair | Extras |
|---|---|---|---|---|---|---|---|---|
| 1 | Nell | 8 | light `#f1cfb0` | 86 x 100 | 0.8 | moss jumper | Long and straight | Freckles |
| 2 | Juno | 10 | medium `#d9a070` | 88 x 108 | 0.9 | teal dungarees | Bob with a fringe | Freckles |
| 3 | Kofi | 7 | deep `#6b422a` | 96 x 106 | 0.95 | honey jumper | Tight coils | |
| 4 | Ada | 38 | medium deep `#b97a4e` | 94 x 114 | 1.0 | coral dress | Loose curls | Age lines |
| 5 | Sami | 34 | light medium `#e2b28a` | 100 x 116 | 1.25 | sky shirt | Short crop | Age lines |
| 6 | Ruth | 76 | tan `#a66b42` | 92 x 112 | 1.05 | plum cardigan | Thin grey hair | Glasses, age lines |

- **Ages:** children (7, 8, 10), adults (34, 38) and a grandparent (76).
- **Silhouette:** the shoulders vary from narrow to broad, the head shape varies, and each hair outline is different. The colours alone do not make them different.
- **Hair:** the six arriving styles are long and straight, a bob with a fringe, tight coils, loose curls, a short crop and thin grey hair. They are data (`hair.style`), so the hair core can load them without code.

## What is not right yet

For the owner to judge, and for the next drawing pass:

- **Juno and Nell** both have long side pieces at a glance. Juno's bob needs a clearer, shorter outline.
- **Ruth's** thin hair reads as loose wires at the sides. The strand hair in the build should be finer.
- **Sami's** crop has a few loose ends by the ears.
- **Faces** vary only by shape, freckles, glasses and age lines. No hearing aid and no wheelchair yet. Both are in the spec.
- **The arrival** shows one visitor and simple shapes for the door and chair.
- **Names** are suggestions.

## Origin

| File | Made by | Made from | Licence |
|---|---|---|---|
| `visitors-lineup.svg`, `visitors-arrival.svg` | Designer, from `tools/make_visitors.py` | The data files above, and the round-3 hair and face code in the same tool | Project licence (not yet chosen) |
| `data/visitors/*.json` | Designer | The visitor rules in `docs/SPEC.md` | Project licence (not yet chosen) |
| `*.png` | Rendered from the SVG files with rsvg-convert | The SVG files | As the SVG files |
| Labels | DejaVu Sans, set by the viewer's font. Not embedded | System font | DejaVu licence (free) |

## Clean room

Made from `docs/SPEC.md` and the shared app spec only. Nothing from the original game, its store pages, its screenshots or its videos was opened.
