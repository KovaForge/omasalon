# OmaSalon look A, round 3

Design drawings for the first screen. Still mockups: nothing here is built yet. The final hair is judged in the running prototype, not in these drawings.

Sizes are in logical px (1 logical px = 2 device px, the iPad at scale 2). Full screen, no top bar.

## Files

| File | What it shows |
|---|---|
| `look-a-landscape.svg` / `.png` | The main screen on its side: 1080 x 810 logical (2160 x 1620 device) |
| `look-a-upright.svg` / `.png` | The same room held upright: 810 x 1080 logical (1620 x 2160 device) |
| `hair-states.svg` / `.png` | Six hair states in Look A's style, with four skin tones: 1080 x 800 logical (2160 x 1600 device) |

The SVG files are the sources. Each PNG is rendered from its SVG at 2x with `rsvg-convert`.

## Hair states

| Cell | State | Skin tone (hex) |
|---|---|---|
| 1 | Straight, long | light, #f1cfb0 |
| 2 | Loose curls | medium, #d9a070 |
| 3 | Two colours, blended from root to tip (Plum to Copper) | tan, #a66b42 |
| 4 | Wet and flat | deep, #6b422a |
| 5 | Tight curls | deep, #6b422a |
| 6 | Half cut, pieces falling | light, #f1cfb0 |

The character in the main drawings has face colour #c9885a.

## Character

- Landscape: the character sits left of the middle. Head and hair are about 540 logical px tall, about two-thirds of the screen height.
- Upright: head and hair are about 520 logical px tall, about half the screen height.
- Hair is built from a few wide locks that start on the scalp and taper to points. A scalp cap follows the skull. There is no dark shape behind the head.
- Face: raised brows, large eyes with catchlights, round glasses, cheeks, freckles and an open smile.
- Cape: the shoulders follow the body. Its hem sits behind the counter in both views.

## Colours

The twelve blending colours, by name (hex):

| Name | Hex | Landscape position | Upright position |
|---|---|---|---|
| Ink | #2b2d42 | row 1, column 1 | left column, top |
| Chestnut | #6e3b24 | row 1, column 2 | left column |
| Cocoa | #8c5a3c | row 1, column 3 | left column |
| Copper | #b8643a | row 1, column 4 | left column |
| Honey | #dc9a30 | row 2, column 1 | left column |
| Butter | #efcf6a | row 2, column 2 | left column, bottom |
| Moss | #6e8f4a | row 2, column 3 | right column, top |
| Teal | #2f8f86 | row 2, column 4 | right column |
| Sky | #4f9fd6 | row 3, column 1 | right column |
| Plum | #7d4f8c | row 3, column 2 | right column |
| Rose | #e27d93 | row 3, column 3 | right column |
| Coral | #e5705f | row 3, column 4 | right column, bottom |

Neutrals: wall from Cream #f8e6cb (top) to Oat #eccaa2 (bottom), floor Sand #c49770, wood Oak #b8986f, dark wood #8f7353, sage cape #8fb3a3, muted plant #a9b59c.

## What you can touch

Touchable items are saturated and have a lid, a shadow or a tap. Each has a tap area of at least 64 x 64 logical px.

| Item | Size (logical px) | Notes |
|---|---|---|
| Jars (12 colours) | 64 x 64 | Landscape: 4 x 3 grid on the wall. Upright: two columns of 6 |
| Tools (6) | about 60 x 60 landscape, about 75 x 75 upright | Scissors, brush, dryer, curlers, flat iron, towels. Standing on the counter (landscape) or the shelf (upright) |
| Basin with tap | 140 wide landscape, 120 wide upright | Sky blue basin on a muted cabinet |
| Hat, bow, clip | Hat 60 x 46, bow 40 x 30, clip 44 x 20 visually; tap area 64 x 64 each | On the rail on the right wall, landscape and upright |

Decoration, not touchable: the window and its light, the plant, the wall and floor, the counter and shelf, the chair back.

## Layout

- Edge margin: controls stay at least 24 logical px from the left, right and bottom edges.
- Landscape: jars top right, accessories on a rail below them, tools on the counter at the bottom right.
- Upright: basin top left, window top right, jars in two columns, accessories on a rail top right, the counter under the cape, and the tool shelf at the bottom.

## Origin

All drawings here are made from `docs/SPEC.md` and the shared app spec. Nothing else was used. The clean-room log is in `docs/DECISIONS.md`.
