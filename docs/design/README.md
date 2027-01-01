# OmaSalon look A, round 2

Design drawings for the first screen. Still mockups: nothing here is built yet.

Sizes are in logical px (1 logical px = 2 device px, the iPad at scale 2). Full screen, no top bar.

## Files

| File | What it shows |
|---|---|
| `look-a-landscape.svg` / `.png` | The main screen on its side: 1080 x 810 logical (2160 x 1620 device) |
| `look-a-upright.svg` / `.png` | The same room held upright: 810 x 1080 logical (1620 x 2160 device) |
| `hair-states.svg` / `.png` | One head in three states: long and wavy, half cut with pieces falling, curled with two colours that blend. 1080 x 700 logical |

The SVG files are the sources. Each PNG is rendered from its SVG with `rsvg-convert`.

## Character

- Landscape: the character sits left of the middle. Head and hair are about 540 logical px tall, about two-thirds of the screen height.
- Upright: head and hair are about 530 logical px tall, about half the screen height.
- Hair is built from separate locks with visible strands, a clear direction and highlights. Each lock can be cut at its end.
- Face: raised brows, large eyes with catchlights, round glasses, cheeks, freckles and an open smile.
- Cape: the shoulders follow the body. Hem at the counter in landscape, at the tool shelf in upright.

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

Neutrals: wall from Cream #f8e6cb (top) to Oat #eccaa2 (bottom), floor Sand #c49770, wood Oak #b8986f, dark wood #8f7353, sage Muted #a9b59c, skin #b9764f.

## What you can touch

Touchable items are saturated, have a lid, a shadow or a tap, and have a tap area of at least 64 logical px.

| Item | Size (logical px) | Notes |
|---|---|---|
| Jars (12 colours) | 64 x 64 | Landscape: 4 x 3 grid on the wall. Upright: two columns of 6 |
| Tool tiles (6) | 120 x 120 landscape, 116 x 116 upright | Scissors, brush, dryer, curler, straightener, towel |
| Basin with tap | 140 wide landscape, 120 wide upright | Sky blue basin on a muted cabinet |
| Hat, bow, clip | Hat 60 x 46, bow 40 x 30, clip 45 x 20 visually; tap area 64 x 64 each | On the rail (landscape) or the right wall (upright) |

Decoration, not touchable: the window (pale glass, muted frame), the plant (muted sage, no shadow), the wall and floor, the counter and the tool shelf, the stool legs.

## Layout

- Edge margin: controls stay at least 24 logical px from the left, right and bottom edges. Upright jars sit at 24 logical px from the left and right edges. Landscape basin and plant are 30 logical px from the left edge.
- Landscape: tool tiles in a 3 x 2 grid on the right, the rail above them.
- Upright: tools on their own shelf along the bottom, below the cape, with a 12 logical px gap between the cape hem and the tiles.
