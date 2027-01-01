# OmaSalon looks: two directions for step 1

Recommendation: **look A, Workshop warmth** (`data/looks/workshop`). Cheaper option: **look B, Paper and pebble** (`data/looks/paper`). The owner chooses. The app loads whichever look folder is named, so switching needs no code change.

## Recommendation: look A

- It fits the spec's look: "a calm, handmade look: matte surfaces, soft light and natural materials". Soft light and warm natural wood are in A. B is flat and has no shading, which the spec does not ask for.
- It is complete as data: the landscape and upright layouts, and the hair-state sheet (`docs/design/hair-states.svg`).
- B is cheaper to draw and to render: flat shapes, no gradients, no filters. Its speed on the iPad is not measured.

## Cheaper option: look B

- Flat sage walls, sand floor, stone counter, teal accents.
- Landscape only. The upright layout is not drawn yet. It is roughly the same work as A's upright.

## How the data is split

Both looks share the same shape. The character is not part of a look.

| Part | Where | Shared? |
|---|---|---|
| Character (hair, face, body, clothes) | `data/characters/first` | Yes: one character for both looks |
| Room, counter, palette, layout | `data/looks/<name>/look.json`, `room-*.svg`, `front-*.svg` | Per look |
| Tool and potion icons | `data/looks/<name>/*.svg` | Per look |
| Station positions and sizes | `look.json` `stations` | Same positions in both looks |
| Twelve colours | `look.json` `stations` | Same twelve in both looks |

All stations are at least 64 pt, and the tools and undo button are 120 pt. Every station is at least 24 pt from each edge. Both checks were run on look B's `look.json`.

## Look B: what differs from the earlier still

- The earlier still drew its own character. It is replaced by `data/characters/first`, as in look A.
- The window moved from the top right to the top left. The twelve colours need the top-right grid that look A uses, so the window has to move. This is a placement choice for the owner to confirm.
- The earlier note listed thirteen hair colours. The spec says at least twelve, so both looks use the twelve from look A.
- The floor starts at 650 pt, as in look A. The earlier still had it at 600 pt.

## Files

| File | What it is |
|---|---|
| `data/looks/paper/look.json` | Palette, layout and stations for look B |
| `data/looks/paper/room-landscape.svg` | Wall, window, plant, floor (device px, 2160 x 1620) |
| `data/looks/paper/front-landscape.svg` | Counter in front of the character |
| `data/looks/paper/scissors.svg`, `curler.svg`, `straightener.svg`, `grow.svg`, `undo.svg` | Station icons, 64 x 64 |
| `docs/design/look-b-room-preview.png` | Room and stations of look B, without the character |

## Not tested

- Nothing is built into the app, so the look is not seen on the iPad.
- The preview has no character. The full picture of look B needs the engine, or the round-3 generator with look B's palette.
- Touch response, speed and the iPad's screen were not checked.
- The upright layout for look B is not drawn.

## Origin

Made from the earlier look B still, the station list in `docs/SPEC.md` and the shared app spec. Nothing else was used. Log rows are in `docs/DECISIONS.md`.
