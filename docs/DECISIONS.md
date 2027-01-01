# Decisions, hardware facts and clean room log

## Status
- The repository is public. It has no licence yet, so the code and art may be read but not reused.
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

## Hardware facts, checked on 1 January 2027
- The chip is ARMv8.0 without LSE atomics or dot product. Blood's default for Linux arm64 is ARMv8.2 with both, so default builds will not run here. `BLOOD_CPU` changes that.
- labwc turns off mouse emulation for touch, so a window that does not listen for touch gets no finger input at all.
- The desktop is labwc on Wayland with Qt 6.12. OpenGL runs through Zink on the chip's Vulkan driver.
- 3 GB of memory is shared with the whole desktop.

## Clean room log

| Date | Source | Read by | Role |
|---|---|---|---|
| 1 Jan 2027 | A functional summary of an existing children's salon game, made from public store pages only | Project lead | Wrote docs/SPEC.md from it. Did not open the game, its store pages, screenshots or website. Does not write code or make art here |
| 1 Jan 2027 | Six screenshots of that game on a phone, supplied by the owner | Project lead | Wrote functional notes and our own improvements into docs/SPEC.md. The pictures are not in this repository and were not passed to anyone who designs or builds |
| 1 Jan 2027 | docs/SPEC.md and the shared app spec only | Designer | Look A, round 3, and the hair-state sheet in docs/design, drawn as SVG (the SVG files are the sources). Did not open the game, its store pages, the screenshots or the Transfers folder |
| 1 Jan 2027 | docs/SPEC.md and the shared app spec only | Designer | Six visitors as data in data/visitors, the line-up sheet and the arrival picture in docs/design, from tools/make_visitors.py. Did not open the game, its store pages, the screenshots or the Transfers folder |
