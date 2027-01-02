# The core and the window (3D, API 10)

The game is two programs in one. They can be built and tested apart, as long as this page stays true.

| Part | Folder | Language | Knows |
|---|---|---|---|
| Core | `core/` | Blood | Hair, tools, undo. No window, no files, no clock, no camera |
| Window | `app/` | C++ and QML | Touch, the 3D scene, head turning, sound, files, time |
| Models | `sculpt/`, `data/models/` | Blood, mesh files | Heads, bodies, room, chair, jars, tools |
| Content | `data/` | JSON | Looks and characters. A new one needs no code |

`core/api.blood` is the C interface, and only names. The work is in `core/salon.blood`, its tests in `core/rules.blood`. `app/core.cpp` is the only file of the window that calls it. The build writes `salon.h`; nobody edits it.

## Space

One space for the core, the models, the data files and Qt Quick 3D, so that nothing is converted between them.

| | |
|---|---|
| Origin | The middle of the skull of the visitor in the chair (the middle of the face as seen from the front) |
| x | To the right of the picture |
| y | **Up.** (Until 0.0.9 it pointed down) |
| z | Towards the viewer. The visitor faces +z |
| Unit | 1 = one stage point, as before. A grown-up's head is about 119 wide, 125 high and 115 deep from its middle |
| Size of a child | Already in the numbers. Mesh files, bodies and hair are written at their final size; the window scales nothing |

**Turning the head** is a drag that starts more than a finger's width (56 window points) from the head and from all hair that is seen; nearer than that, the touch is for the tool. It turns the whole visitor (head, body, hair, chair seat, cut hair) about the y axis. The core knows nothing of it: the window turns each ray back into this space before it passes it on. Gravity points to -y, which a turn does not change.

## Rules

1. **The window owns the memory.** It gives the core one block, `salon_State`. Its size is `sizeof(salon_State)`, a few MB. The core allocates nothing and keeps no pointer. The window may read the block, and never writes to it.
2. **0 means that the core crashed.** Every call returns one of the results below. After each call, on the same thread, the window also asks `salon_last_trap_code()`. `Core::run` does both.
3. **After a crash the block may be half changed.** The window then goes back to its copy from the last finished stroke. Only that copy is saved.
4. **One thread changes the game:** the window's own. `salon_mesh` and `salon_mesh_pieces` only read.
5. **One step is 1/60 second.** The core has no clock and no random numbers, and uses no sine from a maths library. The same calls give the same hair, bit for bit, on x86_64 and aarch64.
6. Colours are `0xRRGGBB`.

| Result | Name | Meaning |
|---|---|---|
| 0 | | The core crashed |
| 1 | `OK` | Done |
| 2 | `BAD_ARGUMENT` | A value makes no sense, also NaN. Nothing changed |
| 3 | `BAD_STATE` | Not the moment: no character yet, or no stroke. Nothing changed |
| 4 | `NOTHING` | Allowed, but there was nothing to do |

## The finger

The window sends the ray under the finger, in the space above.

```
Reach { eye: Vec3, from: Vec3, to: Vec3, radius: f32 }
```

- `eye` is the camera's place.
- `from` and `to` are where the finger was and is, on the plane through the origin that faces the camera.
- `radius` is the reach of the tool on that plane. 0 is no tool.

A point of hair is **under the finger** when, seen from `eye`, it lies within `radius` of the line from `from` to `to`, at any depth. A tool leaves alone what the head, neck or shoulders cover from `eye`: to reach the other side, turn the head. A strand counts as covered only when its whole ribbon is out of sight, not just its line, and a coil, which is drawn in one colour, takes the colour whole. The grow-back potion alone also reaches covered hair.

## Calls

| Call | What it does |
|---|---|
| `salon_limits(out)` | Sizes. The window compares them once at the start and refuses a core that does not fit |
| `salon_setup(s, character, locks, n)` | A new character and the hair it arrives with. Clears undo |
| `salon_step(s, reach)` | One step. The tool pushes the hair along `to - from`. When `s.moving` is 0 afterwards, neither a step nor a picture is needed |
| `salon_begin(s)` | The finger went down. Everything until the end is one undo step |
| `salon_apply(s, tool, reach, amount, value)` | The tool moved |
| `salon_end(s)` | The finger went up. `NOTHING` if no hair changed, and then there is no undo step |
| `salon_cancel(s)` | The system took the touch away. The stroke never happened |
| `salon_undo(s)` | Takes back one stroke, up to 24 |
| `salon_restore(s, look)` | Right after setup: the look of an earlier visit. Clears undo. A value that no tool can make refuses the whole look |
| `salon_fresh(s)` | A fresh start: the hair as it first arrived, as one undo step. `NOTHING` if it is that already |
| `salon_judge(s, wants, n, out)` | How near the hair is to a wish. Reads only |
| `salon_mesh(s, vertices, count)` | All strands. `count` = strands x `ROWS` x 2 |
| `salon_mesh_pieces(s, vertices, count)` | Cut hair. `count` = `PIECES` x `PIECE_ROWS` x 2 |
| `salon_floor(s, y)` | The height of the floor (a negative number) |
| `salon_crash_for_test(s)` | Crashes on purpose, for the window's own test |

| Tool | Number | `amount` | `value` | State |
|---|---|---|---|---|
| Cut | 1 | ignored | ignored | Shortens every strand it crosses. The rest falls as a lock, drawn hair as up to three short tufts |
| Colour | 2 | 0 to 1, how strongly | the colour | Soft edge; repeated calls arrive at exactly that colour |
| Curl | 3 | above 0 curls, below 0 straightens | ignored | Soft edge, between 0 and 1 |
| Grow back | 4 | 0 to 1, how fast | ignored | Up to the length the character arrived with |
| Brush | 5 | 0 to 1, how fast | ignored | Soft edge. Raises how tidy the hair is: its waves fall into step and it shines |

The window calls the cut on every move of the finger, and the other tools once for each step of 1/60 second, so that holding still goes on working.

Grown hair has the colour and curl it had before it was cut. A cut lock stays on the floor until its stroke is undone or 96 newer ones push it out, so that no pile builds up.

## Wishes

The core measures the hair that is seen, each strand by the room it takes, and compares it with the hair as it arrived. The window only picks a wish and shows it.

| Want | `what` | Just right when | Never asked when |
|---|---|---|---|
| Brush | 1 | Tidiness is 0.45 of full, over all the hair | |
| Shorter | 2 | 15% of the first length is cut off | |
| Curlier | 3 | Curl is up by 0.25 | The hair is curly already, or most strands are drawn as curls |
| Straighter | 4 | Half of the first curl is out | The first curl is under 0.3 |
| Colour | 5 | 40% more of the hair is within 60 (red, green and blue added up) of the colour | Over 10% is that colour already |

Half of the way is "nearly". A wish of two parts is as far as its slower part. None of the six visitors arrives with curl as the core counts it, so "straighter" is not asked yet.

### Even or not
The same call says in `place` where the hair is uneven, and then a wish is at most "nearly". Only the strands that are seen from the front count (the middle of the strand no further back than z = -40), and each is compared with itself as it arrived, so a style that starts uneven is not blamed.

| `place` | Meaning | When |
|---|---|---|
| 0 | even | |
| 1, 2 | left longer on the player's left or right | That side keeps over 0.2 more of its length than the other, is over 18 units longer, and does not end more than 25 units higher (the last is not asked of curls) |
| 3 | one lock left long | The strands in one square of 55 units keep over 0.45 more than the hair as a whole and are over 25 units longer |
| 4, 5 | colour missed on the left or right | One side has over 30 % more of its length without the colour |
| 6 | a patch missed | One square has over 60 % more without it, in hair that mostly has it |

Left and right are as the player sees the visitor from the front; with the head turned they are not turned with it. Colour is looked at from half of the wish on. The limits come from cutting all six visitors in the core: a stroke that is tilted, or two halves 20 units apart in height, stays even.

## The character

```
Body { x, y, z, rx, ry, rz: f32 }        // a round body: middle and three half widths
Character { head, neck, shoulders: Body, floor_y: f32, colour: u32, seed: u32 }
Lock { strands, round: u32, width, curl: f32, p: [Vec3; 9] }
```

`p` is three rows of three points, as before but in space: where the strands start (on the scalp), where they pass and where they end, each row from one side to the other. `round` is 0 for a straight cut, 1 for round ends, 2 for curly hair. There is no `front` any more: depth comes from z.

Hair does not pass into the three bodies. They come from the visitor's data file, `data/visitors/<name>.json`, and the sculpted head and body must match them (within about 5 units on the scalp):

```
"bodies": {
  "head":      {"at": [0, 0, 0],      "radii": [119, 125, 115]},
  "neck":      {"at": [0, -135, -10], "radii": [46, 60, 46]},
  "shoulders": {"at": [0, -255, -20], "radii": [175, 85, 95]}
},
"floor": -430
```

The numbers are an example for a grown-up; `sculpt/` decides them for each visitor.

The hair is in `data/visitors/<name>/hair3d.json` (locks and clip places, written by the core's owner): `{"width": 9, "locks": [...], "clips": {"star": [x, y, z]}}`.

## What the hair is

Up to 900 strands of 16 points in space. For each strand the core keeps its length, in segments from the root (0.8 to 15). For each point it keeps curl, how tidy it is brushed (0 to 1000) and colour. That is `Look`, and it is exactly what undo brings back.

## The hair buffer

Two vertices for each row of a strand, one for each edge of the ribbon, strands one after another. `ROWS` is 24. The core knows no camera: the window's shader turns each ribbon towards the viewer. The window makes the triangle indices once.

| Floats | Name | Meaning |
|---|---|---|
| 0 to 2 | position | The middle of the ribbon, the same for both vertices |
| 3 to 5 | direction | Along the strand, length 1. For turning the ribbon and for the shine |
| 6 | side | Half the width, negative for one edge and positive for the other. 0 hides the row |
| 7 | along | 0 at the root, 1 at the tip |
| 8 to 11 | colour | Red, green, blue (sRGB, 0 to 1), with the strand's own tone and the gloss of brushed hair. The fourth is 1 |

12 floats, 48 bytes a vertex. Cut hair uses the same layout; a piece that is not there has side 0.

## Models

The window reads what `data/models/` holds and names no visitor in its code. The mesh file format is described in `sculpt/README.md`; positions are in the space above.

| Path | What |
|---|---|
| `data/models/<visitor>/model.json` | The list of parts: name, mesh file, material (colour, roughness, metalness, optional texture), and `pivot` for a part that turns |
| `data/models/<visitor>/*` | That visitor's meshes |
| `data/models/salon/model.json` | The same list for room, chair, jars and tools. Room parts stand still, chair parts turn with the visitor |

Names the window looks for:

- `head`: the skin, with morph targets named `smile`, `surprise`, `delight` and `blink`. No target is calm.
- `eye-left`, `eye-right`: separate, each with a `pivot` at its middle, so that it can look at the tool.
- `brows`, `mouth` if they are meshes of their own: the same target names as the head.
- `body`, and one part for each accessory under the name the visitor's file uses (`star`, `glasses`).

Budget for one picture: about 100,000 triangles in all. Hair takes up to 45,000; the visitor may take 25,000, chair and tools 10,000, the room 15,000.

## To add a tool

1. Write its rule in `core/salon.blood`, next to `cut`, and call it in `apply`. Return `NOTHING` if no hair changed.
2. Write its tests in `core/rules.blood`: it is local, the other values survive, undo brings them back.
3. If the hair of an untouched head changes too, the checksum in `tests/core_test.cpp` changes. Check that x86_64 and aarch64 still agree, then write the new one down.

`Chair::used`, `stopped` and `undone` are the signals that the sounds follow, in `app/sounds.cpp`.

A change to a call or to `State` raises `API` in `core/salon.blood`, and the number in `app/core.cpp` with it.
