# OmaSalon visitors: line-up, hair-hidden row and arrival, look A

Six visitors for the first playable version, drawn in look A style with strand hair. Still pictures: nothing here is built yet. The final hair is judged in the running prototype.

## Files

| File | What it is |
|---|---|
| `visitors-lineup.svg` / `.png` | The six visitors with names and hair labels, in a 3 x 2 sheet |
| `visitors-nohair.svg` / `.png` | The same six with the hair hidden and no labels. Shows the faces, shoulders and necks only |
| `visitors-arrival.svg` / `.png` | The arrival: Juno seated in the salon chair, in the look A room, with the door |
| `../../data/visitors/*.json` | One data file per visitor: face, neck, shoulders, clothes, hair style and colour, arriving hairstyle. The voice is empty until the sounds are made |
| `tools/make_visitors.py` | Draws all three pictures from the data files. Standard library only |

Rebuild: `python3 docs/design/tools/make_visitors.py`. Render: `rsvg-convert -w 2160 <file>.svg -o <file>.png`.

## The six

| Order | Name | Age | Skin | Face (rx x ry) | Eyes | Brows | Mouth | Neck width | Shoulders |
|---|---|---|---|---|---|---|---|---|---|
| 1 | Nell | 8 | light `#f1cfb0` | 86 x 100 | large, green iris | light brown, raised | open smile | 24 | narrow, raised |
| 2 | Juno | 10 | medium `#d9a070` | 88 x 108 | medium, dark brown iris | thick, slanted | closed smile | 26 | narrow, raised |
| 3 | Kofi | 7 | deep `#6b422a` | 96 x 106 | large, near-black iris | dark, arched | open smile | 32 | medium |
| 4 | Ada | 38 | medium deep `#b97a4e` | 94 x 114 | smaller, brown iris | thin, level | small smile | 34 | medium |
| 5 | Sami | 34 | light medium `#e2b28a` | 100 x 116 | small, dark iris | heavy, dark, angled | neutral | 40 | broad |
| 6 | Ruth | 76 | tan `#a66b42` | 92 x 112 | small, grey-blue iris | thin, grey | small smile | 30 | broad |

- **Ages:** children (7, 8, 10), adults (34, 38) and a grandparent (76). Ruth has glasses and age lines. Ada and Sami have age lines.
- **Faces:** each visitor has their own eye size and colour, brow shape and weight, nose length, mouth and blush. They are all set in the data files.
- **Silhouette:** shoulders run from narrow to broad, the necks are shorter on the children, and each hair outline is different.
- **Hair:** the six arriving styles are long and straight, a bob with a fringe, tight coils, loose curls, a short crop and thin grey hair. They are data (`hair.style`). The hair core can load them without code.

## What changed in this round

- Faces are per visitor, in the data files, instead of one shared face.
- Necks are shorter, and the children's shoulders are raised.
- Hair starts on a solid scalp shape behind the face, so there are no gaps between strands and the head.
- Kofi: a rounded mass of short coils that stands out from the head.
- Juno: a bob with one even line at the jaw and a full fringe.
- Ada: curls along the whole length, in the curl style.
- Ruth: short and soft, close to the head.
- Sami: a clean edge by the ears.
- The arrival is now a seated visitor, in the look A room from `data/looks/workshop`.

## What is still wrong

For the owner to judge, and for the next drawing pass:

- **Ada's curls** read as beads on a rope, not as springy curls. Cause: strand drawing (see below).
- **Ruth's hair** is a smooth grey cap. It needs fine, thin strands at the edges. Cause: strand drawing.
- **Nell's hair** has long strands at the sides that flare past the mass. Cause: strand drawing.
- **Faces** still share one nose curve and one smile curve. Shape, eyes and brows now differ, but the face drawing is still the round-3 one.
- **Hearing aid and wheelchair** are not drawn. They come with the next six.
- **Names** are suggestions.

### Which faults come from the strand drawing

These are not fixed by the data. The builder can fix them in the game:

1. `coil_svg`: the curl circles use a fixed spacing of 0.42 times the width, and a flat radius. Curls need a spiral shape and a springy spacing to read as curls, not beads.
2. `ribbon` for long locks: the strands taper straight. They need a lift and a curl value, so the end does not flare.
3. `STYLE` for thin hair: the thin style uses the same ribbon as the full hair. It needs a finer width and more strands close to the head.

Data faults, fixed in the files: the fringe and the bob line, the crop edge, the neck lengths, and the face features.

## Hair labels test

The labelled sheet and the hair-hidden row are both in this folder. I did not run a blind naming test with a person. By eye, the six hair shapes are distinct: long, bob, coils, curls, crop and thin grey. The project lead or the builder should run the test with the labels covered.

## Origin

| File | Made by | Made from | Licence |
|---|---|---|---|
| `visitors-*.svg` | Designer, from `tools/make_visitors.py` | The data files above, the round-3 hair and face code in the same tool, and the look A room in `data/looks/workshop` | Project licence (not yet chosen) |
| `data/visitors/*.json` | Designer | The visitor rules in `docs/SPEC.md` | Project licence (not yet chosen) |
| `*.png` | Rendered from the SVG files with rsvg-convert | The SVG files | As the SVG files |
| Labels | DejaVu Sans, set by the viewer's font. Not embedded | System font | DejaVu licence (free) |

## Clean room

Made from `docs/SPEC.md` and the shared app spec only. Nothing from the original game, its store pages, its screenshots or its videos was opened.
