# OmaSalon 3D: warm room look (0.2.0)

Goal: the room gets surfaces and soft light, and keeps its colours, its layout and its drawn style. Direction: `docs/design/3d/DIRECTION.md`. Surfaces and their sources: `assets/real/SOURCES.md`.

This page says what was built. Positions and sizes are in the units of the models (`docs/CORE_API.md`).

## What stays

- The 0.1.1 layout: window with the drawn hills and sky, curtain rail, lamp, plant, towels, bottles, red chair, the sage lower wall with its brown rail, and all twelve jars. No photo behind the window.
- Warm brown wood.
- The colours and patterns of the clothes, and the colours of faces, hair, skin and tools.

## Light, painted before the game runs

`sculpt/src/paint.blood` paints light and shadow into the corners of the wall, floor and skirting. The game adds no light and no moving shadow for the `light` setting.

- Daylight from the window at the upper left: a soft pool on the wall (lift 0.26) and one on the floor (0.26).
- Soft shadows of the window, the plant and the chair, and in the corner of wall and floor.
- The floor has planks in perspective, each with its own tone.

## Soft shadows on the wall

Behind the four shelves, each jar, the towels and each bottle lies one flat rectangle with a blurred dark box, down and to the right (`app/Scene.qml`). The jar boards move with the shape of the screen, so these are not painted into the wall. They stand still and are drawn only when the window changes.

| Under | Offset (right, down) | Blur | Strength |
| --- | --- | --- | --- |
| Shelf | 9, 16 | 15 | 0.32 |
| Jar, towels, bottle | about 9, 10 | 12 | 0.22 |

The plant pot and the chair have their soft shadows on the floor, as before.

## Grain

`tools/make_grain.py` turns the surfaces of `assets/real` into grey pictures around 0.9 of white, in `data/models/salon`. A colour under a grain picture is painted that much brighter (`under_grain`), so that the screen shows it as before.

| Surface | Picture | Size |
| --- | --- | --- |
| Wall | `grain-plaster.jpg`, from the relief of the plaster | 512 x 512 |
| Floor | `grain-floor.jpg`, one board to each plank | 1024 x 1024 |
| Skirting, shelves, window frame and sill | `grain-oak.jpg` | 512 x 512 |
| Clothes | `grain-linen.jpg`, very light | 512 x 512 |

No grain on skin, hair, faces, jars, towels, bottles, leaves, pots or tools. So the hands and the open neck are a part of their own (`hands`), and so are the view behind the window (`room-view`) and what stands on the towel shelf (`room-things`).

## Hair and sleeves

- A strand of hair runs to a point at its root as well as at its tip, so that the roots make no stair along the face (`app/hair.vert`).
- A striped sleeve is one tube, painted band by band, so that no gap opens between two bands.

## Budget

- Pictures are 1024 pixels wide or less. Graphics memory for the four grain pictures with mipmaps: about 10 MB at 4 bytes a pixel (calculated, not measured). The budget is about 30 MB.
- The pictures in the game are JPEG, so the package needs no extra Qt plugin.
- Room and chair have 40,576 triangles, up from 22,464 in 0.1.1. The added ones are in parts that stand still.
