# Decisions, hardware facts and clean room log

## Status
- The repository is public. Its licence is GPL 3 only, for the code, pictures, models and sounds (chosen by the owner on 2 January 2027).
- First target: the iPad 7 (A10, 3 GB memory, 1620x2160 screen) with Omarchy A. Versions are plain, such as `0.1.0-1`: the suffix `+kovaforge.N` is only for our builds of other people's software.
- The app follows the [Omarchy Apple app spec](https://github.com/KovaForge/omarchy-apple-app-spec). App id: `io.github.kovaforge.omasalon`.

## Framework: Blood for the game, Qt Quick for the window

The owner left the choice to the team on 1 January 2027. This is the decision. It changes only if the proof below fails.

| Part | Choice | Why |
|---|---|---|
| Hair simulation, tools, undo, saves, game content | Blood, as a static library with a C interface | Predictable memory use, and it can be tested without a screen. Our new tools are built in Blood |
| Sound effects | Blood's `audio` package, rendered ahead of time to files | It makes sounds in Blood without outside recordings |
| Window, touch, drawing and sound output | Qt Quick, as in the iPad's other apps | Blood's own `ui` package is not ready for this device, see below |

Why not Blood's `ui` package now, read in the source at `6d06fcc00` on 1 January 2027:
- Its Wayland window asks for a pointer and a keyboard, and does not ask for touch (`pkg/ui/linux/wayland_linux.c`).
- Its README says that triangle edges are not antialiased on Linux, which would show on hair.
- It needs `wgpu-native` v29. Whether that runs on this iPad was not checked.

Touch in Blood's Linux window would be a useful improvement in Blood itself. It does not hold up this game.

**To prove first:** a Blood library built with an explicit CPU setting runs on the iPad and is fast enough for the hair. If it does not, the core is C++ behind the same interface, and work goes on without another decision.

## Voices (0.0.7), 1 January 2027

- The key comes in as a QR code, read with zxing-cpp through plain V4L2, as the camera app of Omarchy A does it. Not tried with a camera yet.
- The text is asked through MiniMax's OpenAI-style address, which documents `thinking`. The request and answer forms are from MiniMax's public API pages. No live call was made from the code.
- 0.0.9: the visitors talk through the whole visit, with new words each time. The mirror and the goodbye do not wait the ten seconds, or they would never be heard. The writing model is asked to think at `low`. Tried with the stand-in only.
- 0.0.8: played with the real service for the first time. The QR code was read by the iPad's camera and the voices spoke, but most greetings were the hairdresser's ("What would you like for your hair today?"). The instructions now say who speaks, and a sentence from the wrong side is refused.

## The game in 3D (0.1.0), 1 January 2027

- The salon is drawn with Qt Quick 3D. Bubbles, buttons and the grown-ups' corner stay Qt Quick. The flat game stays as the 0.0.7 package; there is no switch between the two.
- **Licence:** Qt offers Qt Quick 3D under GPL 3 or a commercial licence only, not under the LGPL. This repository is under GPL 3 only, which fits. Publishing a package is still a separate decision.
- The hair stays in the Blood core, now with depth: `docs/CORE_API.md` (API 8). It gives the same hair on x86_64 and aarch64.
- Heads, bodies, tools and the room are made by a program, `sculpt/`, and their meshes are committed.
- A small touch computer gets a light setting, chosen at the start: no edge smoothing, the whole window at thirty pictures a second (a request for a picture that comes early is held back, and no thread sleeps), half the corners along each strand, no moving shadows. `OMASALON_LIGHT=0` or `1` chooses by hand.
- The room does not move, so it is a view of its own, drawn only when it changes.

## Hardware facts, checked on 1 January 2027
- The chip is ARMv8.0 without LSE atomics or dot product. Blood's default for Linux arm64 is ARMv8.2 with both, so default builds will not run here. `BLOOD_CPU` changes that.
- labwc turns off mouse emulation for touch, so a window that does not listen for touch gets no finger input at all.
- The desktop is labwc on Wayland with Qt 6.12. OpenGL runs through Zink on the chip's Vulkan driver.
- 3 GB of memory is shared with the whole desktop.

## Kind, but honest (2 January 2027)
The owner saw a visitor with hair nearly gone on one side be thanked and praised. From version 0.2.2 the core measures evenness from the lengths it already has (no camera, and no picture is sent anywhere), and a wish is not "just right" while the hair is uneven. The Done button is a hand mirror instead of a tick, which read as "correct".

## Returning looks (0.3.0), 2 January 2027
- Each visitor comes back as they left, also after the game was closed. One small file for each, in the app's state folder; only the look after the last finished stroke is written, on a thread of its own.
- A file holds lengths, colour, curl and tidiness. It is tied to the hair's strands and first colour: after a change of those, the visitor arrives as on the first day. Cut hair on the floor is not kept.
- The new tile (a head with sparkles) is a fresh start for the visitor in the chair. Undo takes it back, so there is no question first. Self-play keeps nothing.
- A wish that is already true of the hair is not made.

## Clean room log

| Date | Source | Read by | Role |
|---|---|---|---|
| 1 Jan 2027 | A functional summary of an existing children's salon game, made from public store pages only | Project lead | Wrote docs/SPEC.md from it. Did not open the game, its store pages, screenshots or website. Does not write code or make art here |
| 1 Jan 2027 | Six screenshots of that game on a phone, supplied by the owner | Project lead | Wrote functional notes and our own improvements into docs/SPEC.md. The pictures are not in this repository and were not passed to anyone who designs or builds |
| 1 Jan 2027 | The team's written art brief and an earlier face drawing made for this project | Builder | Six visitors in data/visitors and their sheet docs/design/visitors.svg, from tools/make_visitors.py. Did not open the game, its store pages, screenshots or website |
| 2 Jan 2027 | docs/SPEC.md, docs/CORE_API.md and our own code | Builder | Returning looks and the fresh start tile (0.3.0), with its icon. Did not open the game, its store pages, screenshots or website |
