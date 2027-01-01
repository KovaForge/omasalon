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

`data/visitors/<name>/hair.json` is what the game fills with strands: a few locks for each hairstyle, made by `docs/design/tools/make_hair.py` from the same shapes. So far for Kofi (one lock for each round tuft) and Juno (a dome, a fringe and two sides). `--visitor kofi` or `--visitor juno` picks who sits down.

## Accessories

| Who | Part | Where | When the hair is cut |
|---|---|---|---|
| Nell | two ties | over the hair | Each tie holds its puff. Cut to the tie, it drops to the floor |
| Juno | star clip | over the hair | Drops to the floor when the hair under it is gone |
| Kofi | hearing aid | on the ear, under longer hair | Stays |
| Ada | gold hoops | on the ears, over the hair | Stay |
| Ada | braid tie | on the braid | Drops when the braid is cut above it or opens into loose hair |
| Ruth | glasses | on the face, arms under the hair | Stay |

A tie or clip that dropped comes back with grow-back or undo, so nothing is lost for good. The game has the rule for Juno's star; the others are still to build.
