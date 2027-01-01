# OmaSalon visitors, look A

Six visitors for the first playable version, drawn in look A style with strand hair. Still pictures: nothing here is built yet. The final hair is judged in the running game, because the game draws its own strands.

## Files

| File | What it is |
|---|---|
| `visitors-nohair.svg` / `.png` | The six with the hair hidden and no labels. Faces, necks and capes only |
| `visitors-lineup.svg` / `.png` | The six with names and hair labels, in a 3 x 2 sheet |
| `visitors-cape.svg` / `.png` | One visitor, Juno, in the salon cape |
| `visitors-arrival.svg` / `.png` | Juno seated in the salon chair, in the look A room, with the door. Redrawn only to show the cape |
| `../../data/visitors/*.json` | One data file per visitor: head, eyes, brows, nose, mouth, cheeks, ears, neck, shoulders, clothes, hair style and colour, arriving hairstyle. The voice is empty until the sounds are made |
| `tools/make_visitors.py` | Draws all four pictures from the data files. Standard library only |

Rebuild: `python3 docs/design/tools/make_visitors.py`. Render: `rsvg-convert -w 2160 <file>.svg -o <file>.png`.

## The six

| Order | Name | Age | Skin | Head | Nose | Mouth | Ears | Neck width |
|---|---|---|---|---|---|---|---|---|
| 1 | Nell | 8 | light `#f1cfb0` | round, small | button | open smile | visible | 24 |
| 2 | Juno | 10 | medium `#d9a070` | round, cheeks | straight | grin | under the bob | 26 |
| 3 | Kofi | 7 | deep `#6b422a` | round, wide, cheeks | broad | wide open | under the coils | 32 |
| 4 | Ada | 38 | medium deep `#b97a4e` | oval, long | long | small smile | visible | 34 |
| 5 | Sami | 34 | light medium `#e2b28a` | square jaw | hook | neutral line | visible | 40 |
| 6 | Ruth | 76 | tan `#a66b42` | narrow, soft chin | pointed | pursed | visible | 30 |

- **Heads:** four shapes, round, oval, square and narrow. The children's round heads differ in width and have cheeks.
- **Noses:** six shapes, set in the data.
- **Mouths:** six shapes, no two the same.
- **Ears:** hidden under Juno's bob and Kofi's coils, as the hair covers them.
- **Eyes, brows and blush:** set per visitor. Ruth's brows are grey. Ada, Sami and Ruth have age lines.
- **Cape:** one salon cape for all six. Only each visitor's own collar colour shows in the neckline.

## What is still wrong

- **Children's heads** are still close at a glance: Nell, Juno and Kofi are all round. Kofi is wider, and Juno's head is taller. A stronger difference needs a new head shape.
- **Faces** still share one eye-white and one blush style.
- **The cape** is a flat shape with a flat hem. It reads as a cape, but has no fold or clasp.
- **Hearing aid and wheelchair** are not drawn. They come with the next six.
- **Names** are suggestions.

## Hair: strand faults for the builder

These are not fixed by the data. They are in the strand drawing, and the builder can fix them in the game:

1. `coil_svg`: the curl circles use a fixed spacing and flat radius. Ada's curls read as beads on a rope. Curls need a spiral shape and springy spacing.
2. `ribbon` for long locks: the strands taper straight. Nell's strands flare past the hair at the sides. They need a lift and a curl value.
3. `STYLE` for thin hair: Ruth's hair is a smooth grey cap. It needs fine strands at the edges.

## Origin

| File | Made by | Made from | Licence |
|---|---|---|---|
| `visitors-*.svg` | Designer, from `tools/make_visitors.py` | The data files above, the round-3 hair and face code in the same tool, and the look A room in `data/looks/workshop` | Project licence (not yet chosen) |
| `data/visitors/*.json` | Designer | The visitor rules in `docs/SPEC.md` | Project licence (not yet chosen) |
| `*.png` | Rendered from the SVG files with rsvg-convert | The SVG files | As the SVG files |
| Labels | DejaVu Sans, set by the viewer's font. Not embedded | System font | DejaVu licence (free) |

## Clean room

Made from `docs/SPEC.md` and the shared app spec only. Nothing from the original game, its store pages, its screenshots or its videos was opened.
