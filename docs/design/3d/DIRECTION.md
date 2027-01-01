# OmaSalon 3D: look direction (0.1.0)

One page for everyone who builds or draws the 3D version. Sources: `docs/SPEC.md` (look, visitors, hair) and `docs/design/VISITORS.md` (the six visitors and their data). The flat drawings in `docs/design/` show the cast and the room layout. Nothing here is built yet.

## The look in one line

Calm, handmade and friendly: soft daylight in a room of matte surfaces, warm wood and linen, with rounded people who look like real people. Not a glossy toy salon, not a doll, not photo-real.

## Light

- **Key:** soft daylight from the window, upper left, warm white. Edges soft, shadows short.
- **Fill:** the room itself, low and even. The key is never more than about twice the fill, so no face goes flat or harsh.
- **Contact shadows** under the chair, the feet, the jars and the tools. Always soft.
- **`light` setting:** no edge smoothing, no moving shadows (a soft round shadow under the visitor instead), 30 pictures a second. Same colours and same light; only the cost changes.
- **`full` setting:** moving soft shadows from the window, edge smoothing on. Same colours.
- The hair highlight moves with the light and the head.

## Materials

| Surface | Look |
|---|---|
| Skin | matte, warm, no shine, no hard line where light turns to shade |
| Hair | darker at the root, a lighter band along each strand, soft ends |
| Linen and cotton clothes | matte, soft folds, no sheen |
| Warm oak (chair, shelf, counter) | matte lacquer; grain only on large surfaces |
| Jars | clear tint with one soft highlight; no reflections of the room |
| Metal tools (scissors, curler, straightener) | satin, never chrome |
| Basin and tiles | matte glaze |
| Plants | muted sage, no fine detail |

Photo textures from Poly Haven (CC0) may be used if they are listed with their source. Otherwise flat colour and light only.

## Colour

- **Room** (look-A drawings): wall Cream `#f8e6cb` at the top to Oat `#eccaa2` at the bottom; floor Sand `#c49770`; Oak `#b8986f`; dark wood `#8f7353`; sage `#a9b59c`.
- **Jars:** the twelve blending colours with their names and hex values from the look-A drawings, Ink `#2b2d42` to Coral `#e5705f`.
- **Tools:** metal and wood, with at most one accent from the jar palette each. No faces or pictures on them.
- **Skin and hair** come from each visitor's data file (table below). Do not pick other values.

## Proportions

- **Head:** 460 drawing units wide and about 530 high, centred on the origin (`VISITORS.md`).
- **Children** are drawn at 0.83 of the size: Nell, Juno and Kofi. Sami sits lower (`sits: 30`) so his hair stays on screen.
- **Collision bodies** use the numbers in each visitor's JSON, as the core reads them: head radii 96 to 116 across, 104 to 142 high, 93 to 113 deep; neck 38 to 46; shoulders 145 to 175 wide. Take these values; do not invent others.
- **Face:** rounded and friendly. **Eyes** are solid dark ovals (`#2b211c`, 48 wide and 60 high in drawing units) with one small white highlight, as on the visitor sheet, slightly domed. No white around them and no iris: a round white eyeball stares. They sit at the middle of the head. Small nose, simple mouth, flat relaxed brows. Cheeks soft, not stickers. Nell's freckles are a few small dots, never a pattern.
- **Landscape camera:** head and hair about two-thirds of the screen height, the character left of middle, tools in the free width beside the head.
- **Upright camera:** head and hair about half the screen height, tools below.
- **Turning:** the head turns to both sides (SPEC, "Reach all of it"). Hair must look finished from the back and the side, not only from the front.

## The six heads

| Visitor | Age | Skin | Hair | Look | Accessory | Smiles |
|---|---|---|---|---|---|---|
| Nell | 8 | `#f6d3b8` | `#c9642f`, two round puffs and a fringe | cheerful, freckles, teal dress (`#4f8f8b`) with cream dots (`#f6e7c8`) and a scalloped collar | two pink ties (`#e5776f`) | 0.65 |
| Juno | 10 | `#e0ab7e` | `#241c22`, bob with a fringe | curious, a little shy, navy top (`#33527a`) with a cream sailor collar (`#f3ead8`) | gold star (`#f2c14e`) at the fringe | 0.45 |
| Kofi | 7 | `#8a5638` | `#251912`, tight curls | bouncy, orange top with plum stripes (`#e8903f`, `#7c3f52`) | blue hearing aid, under the hair | 0.8 |
| Ada | 38 | `#a9704c` | `#4a2a20`, one long side braid | bright, purple wrap top (`#7e4a7b`) with a gold edge (`#f0c36a`) | gold hoops (`#e6c27a`), braid tie | 0.6 |
| Sami | 34 | `#d79c74` | `#3a2b24`, short spikes and a full beard of the same colour | relaxed, green check shirt (`#5d7d4a`, checks `#2f4430`), cream collar (`#f3ead8`) | none | 0.5 |
| Ruth | 76 | `#c68e68` | `#b9b6b0`, low bun | calm, funny, blue cardigan (`#4d6b88`, edge `#2f475f`), pearls (`#fffaf0`) | round glasses with red frames, bun swirl | 0.7 |

"Smiles" is the share of resting time with a smile, as in the data files.

## Expression

- **Calm** is the resting face, with a slight smile, never a flat line.
- **Blink:** a quick lid movement now and then, never on a regular beat, never a wink.
- **Looks at the tool** that is in use, with the head, not only the eyes.
- **Surprise:** brows up, eyes a little taller, mouth small and open. Short.
- **Delight:** eyes closed, a big smile. Used for Done.
- Never sad, hurt or disappointed (SPEC).

## Hair

- Strands are ribbons that face the viewer. Each has the visitor's colour, darker at the root and lighter along a band.
- Neighbouring strands differ a little in tone, so a mass of hair never looks like one flat shape.
- Wet hair is darker and flatter; the sheen stays on the band only.
- Coloured hair keeps its colour on the strand and blends softly where two colours meet.
- Curls and coils must read as curls in the outline, from the side as well as the front.

## Avoid

- Chrome, glossy plastic, lens flare, sparkles.
- Hard black outlines: hair must not look like a sticker.
- Pink everywhere. The palette is warm and calm.
- Two faces that look alike, or skin tones that look the same.
- Pores and other photo-real detail.

## How pictures will be judged (two rounds of comments)

1. Each head is recognisable from its silhouette with the face hidden.
2. Each face reads as friendly at the size of a tile.
3. The key light comes from the upper left at every turn of the head.
4. Hair is right from the back and the side, not only from the front.
5. The six skin tones are clearly different from each other.
6. The `light` setting keeps the same colours as `full`.
