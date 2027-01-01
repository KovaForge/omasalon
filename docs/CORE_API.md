# The core and the window

The game is two programs in one. They can be built and tested apart, as long as this page stays true.

| Part | Folder | Language | Knows |
|---|---|---|---|
| Core | `core/` | Blood | Hair, tools, undo. No window, no files, no clock |
| Window | `app/` | C++ and QML | Touch, drawing, sound, files, time |
| Content | `data/` | JSON and SVG | Looks and characters. A new one needs no code |

`core/api.blood` is the C interface, and only names. The work is in `core/salon.blood`, its tests in `core/rules.blood`. `app/core.cpp` is the only file of the window that calls it. The build writes `salon.h`; nobody edits it.

## Rules

1. **The window owns the memory.** It gives the core one block, `salon_State`, about 2.2 MB. The core allocates nothing and keeps no pointer. The window may read the block, and never writes to it.
2. **0 means that the core crashed.** Every call returns one of the results below. After each call, on the same thread, the window also asks `salon_last_trap_code()`. `Core::run` does both.
3. **After a crash the block may be half changed.** The window then goes back to its copy from the last finished stroke. When saving comes, it must save only that copy.
4. **One thread changes the game:** the window's own. `salon_mesh` and `salon_mesh_pieces` only read. The drawing thread calls them while Qt holds the window's thread still.
5. **One step is 1/60 second.** The core has no clock and no random numbers, and uses no sine from a maths library. The same calls give the same hair, bit for bit, on x86_64 and aarch64.
6. **Distances are stage points** with (0, 0) in the middle of the face, x to the right and y down. Colours are `0xRRGGBB`.

| Result | Name | Meaning |
|---|---|---|
| 0 | | The core crashed |
| 1 | `OK` | Done |
| 2 | `BAD_ARGUMENT` | A value makes no sense, also NaN. Nothing changed |
| 3 | `BAD_STATE` | Not the moment: no character yet, or no stroke. Nothing changed |
| 4 | `NOTHING` | Allowed, but there was nothing to do |

## Calls

| Call | What it does |
|---|---|
| `salon_limits(out)` | Sizes. The window compares them once at the start and refuses a core that does not fit |
| `salon_setup(s, character)` | A new character and the hairstyle it arrives with, both from its data file: size of the head, lengths, curl, colour, and the shape (`parting`, `sideOut`, `backOut`, `sideBend`, `backBend`, `fringeBend`). Clears undo |
| `salon_setup_locks(s, character, locks, n)` | Starts a character whose hair is drawn as locks. A lock is nine points (roots, middle, ends), a number of strands, their width, round or straight ends or curly, and a curl. The layer behind the head is laid first. Drawn strands are one flat colour, blended towards the next strand's so that a dyed lock has no steps. A lock with round ends (a coil) takes one colour for the whole of it, so a dyed one shows no rays. A curly lock (`round` 2) is a coil whose cut strands get smaller with the length that is left, and the scissors take it where they touch what is seen of it. A straight strand that was cut to less than 40 stage points is not drawn |
| `salon_step(s, x, y, radius, dx, dy)` | One step. The tool pushes the hair by (dx, dy). Radius 0 is no tool. When `s.moving` is 0 afterwards, neither a step nor a picture is needed |
| `salon_begin(s)` | The finger went down. Everything until the end is one undo step |
| `salon_apply(s, tool, x0, y0, x1, y1, radius, amount, value)` | The tool moved from one point to another |
| `salon_end(s)` | The finger went up. `NOTHING` if no hair changed, and then there is no undo step |
| `salon_cancel(s)` | The system took the touch away. The stroke never happened |
| `salon_undo(s)` | Takes back one stroke, up to 24 |
| `salon_judge(s, wants, n, out)` | How near the hair is to a wish of one or two parts. Reads only. `state` is 0 not yet, 1 nearly, 2 just right, and `done` says how far each part has come (1 is there). `possible` is 0 for a wish that makes no sense for the hair as it arrived |
| `salon_mesh(s, layer, scale, vertices, count)` | Ribbons of layer 0 (behind the head) or 1 (in front). `count` = strands of that layer x 31 x 4 |
| `salon_mesh_pieces(s, scale, vertices, count)` | Cut hair that falls. `count` = 192 x 8 x 4, falling and lying |
| `salon_floor(s, y)` | Where cut hair lands. The window says so, and again when the screen turns |
| `salon_crash_for_test(s)` | Crashes on purpose, for the window's own test |

| Tool | Number | `amount` | `value` | State |
|---|---|---|---|---|
| Cut | 1 | ignored | ignored | Shortens every strand it crosses. The rest falls as a lock, drawn hair as up to three short tufts |
| Colour | 2 | 0 to 1, how strongly | the colour | Soft edge; repeated calls arrive at exactly that colour |
| Curl | 3 | above 0 curls, below 0 straightens | ignored | Soft edge, between 0 and 1 |
| Grow back | 4 | 0 to 1, how fast | ignored | Up to the length the character arrived with |
| Brush | 5 | 0 to 1, how fast | ignored | Soft edge. Raises how tidy the hair is: its waves fall into step and it shines |

The window calls the cut on every move of the finger, and the other tools once for each step of 1/60 second, so that holding still goes on working.

Grown hair has the colour and curl it had before it was cut. A cut lock stays on the floor until its stroke is undone or 192 newer ones push it out (72 for drawn hair, so that no pile builds up).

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

## What the hair is

Up to 400 strands of 16 points. The strands behind the head come first. For each strand the core keeps its length, in segments from the root (0.8 to 15). For each point it keeps curl and wetness (both 0 to 1), how tidy it is brushed (0 to 1000) and colour. That is `Look`, and it is exactly what undo brings back. Where the hair swings right now is not part of it.

`first` is the look that the character arrived with. Grow-back and a fresh start can use it.

## To add a tool

1. Write its rule in `core/salon.blood`, next to `cut`, and call it in `apply`. Return `NOTHING` if no hair changed.
2. Write its tests in `core/rules.blood`: it is local, the other values survive, undo brings them back.
3. If the hair of an untouched head changes too, the checksum in `tests/core_test.cpp` changes. Check that x86_64 and aarch64 still agree, then write the new one down.

`Chair::used`, `stopped` and `undone` are the signals that the sounds follow, in `app/sounds.cpp`.

A change to a call or to `State` raises `API` in `core/salon.blood`, and the number in `app/core.cpp` with it.
