# OmaSalon

A hair salon game for children, for Omarchy on the iPad first and on any Omarchy computer. Working name.

**State:** one head of hair that moves, with scissors, brush, colour, curler, straightener, grow-back and undo. Cut locks land on the floor and the character blinks and looks at the tool. The tools make sounds, and a tile turns them off. The round green button ends a visit: the visitor looks in the mirror and leaves (Undo brings them back during those 3 seconds), and the door bell brings the next of the six. They come back with the haircut and colour of their last visit, also after the game was closed; a tile with a sparkling head gives the one in the chair their first hairstyle again. Each normal start seats the next one too (`--visitor <name>` picks one without moving the turn on). Each visitor has a wish, shown as pictures in a bubble: a tool, a jar of colour, or both, with half a heart when it is nearly there and a whole one when it is done. It is only an idea: Done always works. A grown-up can give a MiniMax key, and the visitors then say their wishes in AI voices ([docs/VOICES.md](docs/VOICES.md)); without it the game needs no network. With the speech package and the grown-up's switch, the grown-up can also talk to them. Apart from these looks, that key, the switch and the spoken sentences, nothing else is saved.

- What it must do: [docs/SPEC.md](docs/SPEC.md)
- How core and window fit together: [docs/CORE_API.md](docs/CORE_API.md)
- Decisions, hardware facts and clean room log: [docs/DECISIONS.md](docs/DECISIONS.md)
- Rules for the iPad that it follows: [Omarchy Apple app spec](https://github.com/KovaForge/omarchy-apple-app-spec), with our state in [docs/CONFORMANCE.md](docs/CONFORMANCE.md)
- Figures: [docs/MEASURING.md](docs/MEASURING.md)
- Sounds and what plays when: [docs/SOUNDS.md](docs/SOUNDS.md)

## Build and try

Needs Blood 0.0.25, CMake, Ninja, and Qt 6.8 or newer with Qt Quick, Qt Quick 3D, Qt Shader Tools and Qt SVG, and the PipeWire library.

```sh
cmake -S . -B build -G Ninja && cmake --build build
build/omasalon --window --data data
```

## Test

```sh
(cd core && blood test .)                     # the rules of the game, without a screen
ctest --test-dir build --output-on-failure    # the C interface, and the window in both orientations
```

## Package

`tools/package x86_64` or `tools/package aarch64` builds from a pushed commit into `out/`.

Talking to the visitors comes in a second package, `omasalon-ear`, which the game does not need: `tools/package aarch64 COMMIT OUT ear`. It downloads the speech library and model, pinned by SHA-256 in `packaging/ear/PKGBUILD`. The model's licence is not confirmed: do not publish that package before it is (`packaging/ear/NOTICE.kroko-model`).

## Pictures

Every sound in `data/sounds` is made by `sounds/make.blood`. Every picture in `data/` and `packaging/` was drawn for this project, from the drawings in [docs/design](docs/design). The potion and the undo arrow are stand-ins.

## Licence

OmaSalon is free software under the GNU General Public License, version 3 only: see [LICENSE](LICENSE). That covers the code, the pictures, the models and the sounds.
