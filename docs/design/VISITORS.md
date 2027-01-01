# The six visitors

![The six visitors](visitors.png)

`docs/design/tools/make_visitors.py` draws everything here and in `data/visitors`. Change the script and run it again; do not edit the drawings by hand.

## One visitor in the data

`data/visitors/<name>.json` has the name, age, skin, hair colour, hairstyle and `smiles`: the share of resting time with a smile instead of the calm face. `scale` makes children smaller. `art` is the rectangle of every part in stage points, and `eyes` the two eye centres, both before `scale`.

`layers` lists the parts from back to front. Each is a file of the same name in `data/visitors/<name>/`, except:

- `brows`, `eyes` and `mouth` have one file for each expression: `-smile`, `-calm`, `-surprise` and `-delight`.
- `blink.svg` takes the place of the eyes while blinking. Delight has closed eyes already, so it does not blink.

The head is 460 drawing units wide and about 530 high, with its middle at 0, 0. All parts share one frame, so none needs placing.

## Hair

`hair-back.svg` and `hair-front.svg` are the shape of the hair, apart from the head. The game copies this shape with its own strands. The beard is a part of its own.

`data/visitors/<name>/hair.json` is what the game fills with strands: a few locks for each hairstyle, made by `docs/design/tools/make_hair.py` from the same shapes. All six have theirs. `--visitor <name>` picks who sits down.

| Who | Hair |
|---|---|
| Nell | two round puffs, a fringe and two combed caps |
| Juno | a dome, a fringe and two sides |
| Kofi | curly tufts that grow from the head |
| Ada | a dome at the back, one long braid and two combed caps |
| Sami | a short dome, two sides and six spikes. The beard is a drawing and is not cut |
| Ruth | a dome, a round bun and two combed caps |

A large visitor can sit lower with `sits`, in points of the room picture, so that tall hair stays on the screen.

## Accessories

| Who | Part | Where | When the hair is cut |
|---|---|---|---|
| Nell | two ties | over the hair | Each drops to the floor when the hair behind it is gone |
| Juno | star clip | over the hair | Drops to the floor when the hair under it is gone |
| Kofi | hearing aid | on the ear, under longer hair | Stays |
| Ada | gold hoops | on the ears, over the hair | Stay |
| Ada | six braid seams | on the braid | Each goes with its piece of braid |
| Ada | braid tie | on the braid | Drops when the braid no longer reaches it: cut above it, or curled shorter |
| Ruth | bun swirl | on the bun | Goes with the bun |
| Ruth | glasses | on the face, arms under the hair | Stay |

Whatever dropped or went comes back with grow-back or undo, so nothing is lost for good.

In the data, `hair.clips` names each such part: `[x, y]` in drawing units is the place that needs hair. A third entry `"back"` asks the hair behind the head. A fourth entry `"vanish"` marks something drawn on the hair: it needs hair on both sides of the place too, and it disappears instead of dropping.
