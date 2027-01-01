# The sculpting program and its mesh files

`sculpt/` makes everything in `data/models/` from numbers: melted round shapes turned into a skin, and small parts drawn
along curves. It is written in Blood and run by hand; the files it writes are committed, so a build of the game does not
need it.

```
cd sculpt && blood run --release sculpt.main -- ../data/models
```

Space and units are those of [docs/CORE_API.md](../docs/CORE_API.md): y up, z towards the viewer, the origin in the middle
of the skull. Nothing is to be scaled or moved by the window.

The room's light, soft shadows and colours are painted into the corners of its models (`src/paint.blood`, after
[WARM_ROOM.md](../docs/design/3d/WARM_ROOM.md)), so that the game adds no light or shadow for them while it runs. The
wall and floor are fine grids for that. `lit_wall` and `lit_floor` in `src/salon.blood` take out what the room's lamps
add, so that the screen shows the painted colour; measure them again when the lamps or the grain pictures change.

A limb is a tube with rings only as close as its bend needs. The beard is made fine, loses what lies inside the head, and
is then thinned to 4,000 triangles (`src/thin.blood`), which keeps its edge where a coarser grid would fray it.

## Mesh file (`*.mesh`)

Little-endian, no padding.

| At | What |
|---|---|
| 0 | `OSM1` |
| 4 | u32 `vertices` |
| 8 | u32 `indices`, a multiple of 3 |
| 12 | u32 `targets` |
| 16 | 3 f32, the least x, y, z of all positions, targets included |
| 28 | 3 f32, the greatest |
| 40 | `vertices` x 40 bytes: position 3 f32, normal 3 f32, colour 4 f32 |
| then | `indices` x u32, three a triangle, counter-clockwise seen from outside |
| then | per target: 16 bytes of name (ASCII, filled with 0), then `vertices` x 24 bytes: position 3 f32, normal 3 f32 |

- One interleaved block and one index block: both go into `QQuick3DGeometry` as they are (stride 40, U32 indices).
- A target holds the **whole** positions and normals, not differences, as Qt Quick 3D's morph targets want them.
- Colours are **linear** RGB, as Qt Quick 3D reads vertex colours.

## `model.json`

```
{"parts": [
  {"name": "head", "mesh": "head.mesh", "group": "turn", "colour": "#ffffff",
   "roughness": 0.75, "metalness": 0, "opacity": 1, "pivot": [0, 0, 0]}
]}
```

- `mesh` is a file beside `model.json`. `colour` multiplies the vertex colour. The files hold no places for pictures: for the grain
  on the room's big surfaces the window works them out from the positions (`Shape.tile` in `app/shape.h`).
- `group`: `turn` turns with the visitor (all of a visitor, and the chair), `room` stands still, `tool` and `jar` are
  placed by the window.
- `pivot` is the point a part turns about. Its positions are still in the common space: a window that turns a part
  rotates about `pivot`.

### A visitor: `data/models/<visitor>/`

`head` (targets `smile`, `surprise`, `delight`, `blink`), `eye-left` and `eye-right` (each with `pivot`), `brows` and
`mouth` (targets `smile`, `surprise`, `delight`), `body`, and one part for each accessory under the name in the visitor's
file. Left and right are those of the picture. `body` is the clothes, which have grain; `hands` is the bare skin below the neck.

### The salon: `data/models/salon/`

| Part | Group | Where its origin is |
|---|---|---|
| `room-*` | `room` | In the common space, behind and below the chair |
| `chair-*` | `turn` | In the common space |
| `tool-cut`, `tool-brush`, `tool-curl`, `tool-straighten`, `tool-grow` | `tool` | At the part that touches the hair; the handle points down and to the right |
| `jar`, `jar-paint`, `jar-lid` | `jar` | The middle of the jar's foot, about 60 wide and 70 high. `jar-paint` is white: the window gives it the colour |

## Bodies

Each visitor's file, `data/visitors/<visitor>.json`, has `"bodies"` and `"floor"` as in `docs/CORE_API.md`. They are the
ones the sculpted head and body were made around.
