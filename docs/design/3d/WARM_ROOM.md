# OmaSalon 3D: warm room look (0.2.0)

Goal: the room gets real surfaces and soft light, and keeps its colours. Faces, hair, bodies and tools keep their shapes and colours. Direction: `docs/design/3d/DIRECTION.md`. Surfaces and their sources: `assets/real/SOURCES.md`.

Sizes below are for the landscape screen, 1280 x 800 pixels. The upright screen, 800 x 1280, uses the same surfaces and the same values; scale the sizes by the longer side.

## As built (these replace the table below where they differ)

- The room keeps its 0.1.1 layout and shapes: window with the drawn hills, curtain, lamp, plant, towels, bottles, chair, the painted lower wall with its rail, and all twelve jars. No photo behind the window.
- Wood stays warm brown, and the chair keeps its red cushions.
- The floor keeps visible planks, one board of the floor picture to each.
- Clothes keep their own colours and patterns.
- Grain is on the wall, floor and skirting so far. `tools/make_grain.py` turns the surfaces of `assets/real` into the grey pictures in `data/models/salon` (JPEG, so no extra Qt plugin is needed).

## Light, worked out before the game runs

- **Key:** daylight from the window at the upper left, warm white. It falls to the right and down.
- **Wall pool:** centred 30 % across and 46 % down, radius 30 % by 20 % of the screen. It lifts the wall toward white by 26 % at its centre.
- **Floor pool:** centred 26 % across and 88 % down, radius 32 % by 11 %. It lifts the floor by 34 % at its centre.
- **Fill:** the room's own surfaces. The key is never more than about twice the fill (DIRECTION).
- **Baked:** the pools and shadows are painted into the surface pictures. The game adds no light and no moving shadow for the `light` setting.

## Contact shadows (soft, baked)

Light comes from the upper left, so each shadow falls down and to the right. The offset and blur are in pixels at 1280 x 800.

| Under | Offset (right, down) | Blur | Strength |
| --- | --- | --- | --- |
| Plant pot and chair legs, on the floor | 8, 10 | 16 | 0.46 |
| Chair seat, on the floor | 6, 14 | 21 | 0.46 |
| Visitor's body, on the chair | 10, 12 | 20 | 0.22 |
| Shelf, on the wall | 12, 16 | 23 | 0.30 |
| Each jar, on the shelf top (at its base) | 0 | 6 | 0.35 |

## Surface per object

| Object | Surface | Colour | Grain | Size on screen |
| --- | --- | --- | --- | --- |
| Wall | plaster relief, bump map | Cream `#f8e6cb` at the top, Oat `#eccaa2` at the skirting | 0.07 | top 66 % of the screen |
| Floor | laminate_floor_02, in perspective | Sand `#c49770` | 0.30 | bottom 34 % of the screen |
| Skirting | oak | Oak `#b8986f` | 0.10 | 14 px tall |
| Window frame and sill | oak | Oak `#b8986f` | 0.12 | window about 190 x 290 px, frame 12 px |
| Shelf | oak | Oak `#b8986f` | 0.14 | about 385 x 18 px, 30 % of the width |
| Shelf brackets | flat | dark wood `#8f7353` | none | about 10 x 38 px |
| Jars (five) | flat glass colour with a dark lid `#4a2f22` | Teal `#2f8f86`, Coral `#e5705f`, Plum `#7d4f8c`, Sky `#4f9fd6`, Honey `#dc9a30` | none | about 46 x 68 px each |
| Chair back | oak | Oak `#b8986f` | 0.14 | about 435 x 240 px |
| Chair seat | oak | Oak `#b8986f` | 0.14 | about 485 x 50 px |
| Chair legs | oak | dark wood `#8f7353` | 0.12 | about 25 px wide |
| Visitor's clothes | linen | the visitor's own colour from the data file | 0.10 | body about 360 x 210 px |
| Towels | terry_cloth | the visitor's own colour from the data file | 0.08 | as in the game |
| Plant pot | flat clay | Copper `#b8643a` | none | about 100 x 120 px |
| Plant leaves | flat | Moss `#6e8f4a` and Sage `#a9b59c` | none | about 290 x 240 px |
| Skin, hair, face, tools | unchanged | from the data files | none | unchanged |

**Jars:** the twelve jar colours keep their names and hex values from the look-A palette. The five above are the ones in the look pictures. The twelve must stay easy to tell apart on the jar rows at game size.

**Grain:** only on large surfaces (wall, floor, chair, shelf and clothes). None on jars, leaves, pots, tools, faces or hair.

## Textures in the game

- **Sizes:** floor 1024, oak 1024, linen 768, terry 768 and plaster 512 pixels wide. All are 1024 or less.
- **Graphics memory:** about 14 MB for the room's textures at 3 bytes per pixel, with mipmaps. About 19 MB if stored at 4 bytes. The budget is about 30 MB. Compressed formats on the device will be smaller.
- **Format:** the files are WebP. Check that the device's Qt build reads WebP (the image plugin for WebP). If it does not, say so before converting, as PNG is much larger.
- **Triangles:** the room's surfaces are flat quads. Add no triangles for the room.

## Checks for the builder

1. **Colours:** on the PC screen, the wall top and bottom, the floor and the shelf must be within about 6 % of Cream, Oat, Sand and Oak on each channel.
2. **Jars:** the five named above, and the full twelve on the jar rows, must be easy to tell apart at game size.
3. **Unchanged:** faces, hair, skin and tools show no change in the before and after pictures at game size.
4. **Grain:** none on jars, leaves, pots, tools, faces or hair.
5. **Light setting:** the same colours as the full setting.
6. **Budget:** textures at most 1024 pixels wide, graphics memory about 30 MB, no extra triangles for the room.
