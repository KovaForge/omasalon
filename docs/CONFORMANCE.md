# OmaSalon: conformance

Nothing is built yet, so nothing is filled in. This checklist follows version 0.1 of the [Omarchy Apple app spec](https://github.com/KovaForge/omarchy-apple-app-spec).

- **App and version:**
- **Devices it was used on:**
- **Omarchy A version:**
- **Not tested:**

Write `yes`, `no`, `not yet` or `n/a`, and then the proof: a test, a commit, a figure or what somebody saw. A `no` on a **Must** needs a reason and a plan. SPEC.md has the full text of each rule.

## Framework

| No. | Rule | Met | Proof |
|---|---|---|---|
| FW1 | **Must** use Qt 6 and Qt Quick for the window, touch, text and drawing, unless the app documents why not | | |
| FW2 | **Must** keep the logic in a core without any user interface: document, game rules, simulation, files, undo | | |
| FW3 | New cores **should** be written in [Blood](https://github.com/ShareX/blood) as a static library with a C interface | | |
| FW4 | **Must not** use a web page, Electron, GTK or a Python window as the user interface | | |
| FW5 | A small tool **may** be plain QML run by `qml6`, without a compiled part | | |
| FW6 | A toolkit of your own **must** listen for `wl_touch` | | |

## Building

| No. | Rule | Met | Proof |
|---|---|---|---|
| BU1 | **Must** build for `-march=armv8-a` | | |
| BU2 | With Blood, **must** set `BLOOD_CPU` | | |
| BU3 | **Must** align loadable segments to 16 KB or more, and never assume 4 KB pages | | |
| BU4 | **Must** build for `aarch64`, and **should** build for `x86_64` too, so that the app also runs on other Omarchy computers | | |
| BU5 | **Must** build on a computer or in CI, not on the iPad | | |
| BU6 | **Must** build a package from a pushed commit, never from a folder with unsaved changes | | |

## Touch and gestures

| No. | Rule | Met | Proof |
|---|---|---|---|
| TO1 | **Must** handle real touch events | | |
| TO2 | **Must** make targets at least 44 x 44 logical pixels, with space between them | | |
| TO3 | **Must not** depend on hover, right click, a scroll wheel or a keyboard | | |
| TO4 | **Must** keep controls and gestures away from the screen's edges | | |
| TO5 | **Must** act on what was shown when the finger went down, even if the content changed since | | |
| TO6 | **Must** survive extra fingers, a resting palm, and a touch that the system cancels in the middle | | |
| TO7 | **Should** wait for the first touch before anything starts moving on its own | | |
| TO8 | **Should** also support mouse and keyboard, with the usual shortcuts | | |

## Pen

| No. | Rule | Met | Proof |
|---|---|---|---|
| PE1 | **Must** work with a finger alone | | |
| PE2 | **Must** treat pressure as something that may be missing | | |
| PE3 | A drawing app **should** offer pen only mode, where fingers move the view and never draw | | |

## Window, rotation and look

| No. | Rule | Met | Proof |
|---|---|---|---|
| WI1 | **Must** lay out from the window's current size, and again whenever it changes | | |
| WI2 | **Must** work upright and on its side without losing state | | |
| WI3 | **Must** draw at the screen's real resolution (scale 2) and use vector icons | | |
| WI4 | Tools **should** read the theme's colours from `~/.local/state/omarchy/current/theme/colors.toml`, by name, again when the app comes back to the front, with built-in colours if the file is missing | | |
| WI5 | Tools **should** use `JetBrainsMono Nerd Font` and square corners like the desktop | | |
| WI6 | **Must** show a picture at once when it starts, and say so if something takes longer than about a second | | |
| WI7 | Text **must** be at least 13 px with strong contrast, and colour is never the only sign of something | | |
| WI8 | **Should** make every text translatable | | |

## Text fields, keyboard and clipboard

| No. | Rule | Met | Proof |
|---|---|---|---|
| TE1 | **Must** use the toolkit's own text fields, and never open or close the on-screen keyboard itself | | |
| TE2 | **Must** give every text field a touch way to paste: hold for a menu, or a Paste button | | |
| TE3 | **Must** keep the field in use visible when the keyboard is up, in both orientations | | |
| TE4 | **Must** make sure that copied text outlives the app | | |
| TE5 | **Must** mark passwords and codes as sensitive when copying (`wl-copy --sensitive`), and hand them over on standard input, never as an argument | | |
| TE6 | **Must** copy what the person needs, not the raw data behind it | | |
| TE7 | **Should** do the job instead of handing over text, where the system allows it | | |

## Speed, memory and battery

| No. | Rule | Met | Proof |
|---|---|---|---|
| PF1 | **Must** never block the window's thread | | |
| PF2 | **Must** keep at most one piece of background work of a kind in flight and drop late results | | |
| PF3 | **Must** check that a late result still belongs to what is on the screen before using it | | |
| PF4 | **Must** draw only when something changes, and stop timers and animations when nothing does | | |
| PF5 | **Must** stop drawing, simulating and using devices while the window is hidden, and prove it with a counter in the log | | |
| PF6 | **Must** avoid copying full pictures | | |
| PF7 | **Must** limit memory on purpose, including undo and caches, and say in the README how much the app uses | | |
| PF8 | **Must** measure on the device, before and after a change, idle and in use | | |

## Graphics

| No. | Rule | Met | Proof |
|---|---|---|---|
| GR1 | **Must** draw through Qt's own graphics layer and not call OpenGL or Vulkan directly | | |
| GR2 | **Must** start and stay usable when the graphics chip is not available and Qt draws on the processor | | |
| GR3 | **Must not** set `QT_QUICK_BACKEND` or other graphics settings in the launcher entry of a packaged app | | |
| GR4 | **Must not** rely on a depth or stencil buffer | | |
| GR5 | **Should** keep effects simple: few full-screen layers, little blur, small textures | | |
| GR6 | **Should** run a simulation at a fixed time step, apart from the drawing | | |

## Sleep, lock and saving

| No. | Rule | Met | Proof |
|---|---|---|---|
| SL1 | **Must** save continuously, in small steps | | |
| SL2 | **Must** write to a new file, flush it, then rename it over the old one | | |
| SL3 | **Must** come back from sleep to the same state, and check again what may have changed: theme, network, sound, size, time | | |
| SL4 | An app that holds a device, such as the camera, **must** let it go before sleep with a logind delay lock, and take it back afterwards | | |
| SL5 | **Must** use the Wayland idle inhibitor only while something really plays or runs, and end it at once afterwards | | |
| SL6 | **Must** quit cleanly on `SIGTERM`, with everything saved | | |
| SL7 | **Must** never restart, shut down, or reload the desktop | | |

## Privacy and safety

| No. | Rule | Met | Proof |
|---|---|---|---|
| PR1 | **Must** work without a network and without an account, unless the network is the purpose | | |
| PR2 | **Must not** contain tracking, analytics or advertising | | |
| PR3 | **Must** treat everything from outside as untrusted: codes, files, links, names of networks | | |
| PR4 | **Must** show where a link leads before it opens, never shorten the host name, and open only `http` and `https` | | |
| PR5 | **Must not** start a shell with text from outside | | |
| PR6 | **Must not** write passwords, scanned codes, clipboard text, network names or document contents to logs, notifications or crash reports | | |
| PR7 | **Must** run as the normal user | | |
| PR8 | Screenshots in issues and documentation **must** use invented data | | |

## Apps for children

| No. | Rule | Met | Proof |
|---|---|---|---|
| CH1 | **Must** be playable without reading: icons, sounds and spoken prompts | | |
| CH2 | **Must** make targets at least 64 px, and ignore a resting palm | | |
| CH3 | **Must** make every choice reversible | | |
| CH4 | **Must** put links out, settings, sharing, deleting and saving to shared folders behind a check for a grown-up | | |
| CH5 | **Must not** have purchases, countdowns, limited offers or rewards for coming back every day | | |
| CH6 | **Must** keep photos and recordings on the device | | |
| CH7 | **Must** show people with different skin tones and hair, and have every tool work for all of them, where people appear | | |
| CH8 | **Should** be tried by children, with a parent present, before more is built on it | | |

## Names, packages and releases

| No. | Rule | Met | Proof |
|---|---|---|---|
| PA1 | **Must** ship as a pacman package with its dependencies declared, including command line tools that it starts | | |
| PA2 | App id: `io.github.kovaforge.<name>` for our apps | | |
| PA3 | **Must** run once | | |
| PA4 | **Must** include its own scalable icon that is clear at small sizes on light and dark backgrounds | | |
| PA5 | Our own apps use plain versions, such as `0.1.0-1` | | |
| PA6 | **Must** raise the version for every build that reaches a device, and never use a number twice | | |
| PA7 | **Must** install with `pacman -U`, keep the previous package for undo, and write down the undo steps | | |
| PA8 | **Must** include the licence, and the origin and licence of every picture, sound and font | | |
| PA9 | **Must** leave other packages, system settings and the desktop alone | | |

## Testing

| No. | Rule | Met | Proof |
|---|---|---|---|
| QA1 | **Must** test the core without a screen, in CI, on every change | | |
| QA2 | **Must** start the real window once in CI without a display (`QT_QPA_PLATFORM=offscreen`) and fail on any QML error | | |
| QA3 | **Should** have a demo mode that needs no camera, network or personal data and can save a picture of the window | | |
| QA4 | **Must** be used on a real iPad by a person before it is called done, through the whole task and not only the new part | | |
| QA5 | **Must** be checked upright and on its side, after sleep and wake, after a second tap on its icon, with the keyboard up, and with Qt drawing on the processor | | |
| QA6 | **Must** say in the release notes what was not tested | | |

## Repository

| No. | Rule | Met | Proof |
|---|---|---|---|
| RE1 | **Must** have `README.md`, `docs/SPEC.md` (what it does), `docs/DECISIONS.md` (choices, with evidence) and `docs/CONFORMANCE.md` (the filled in checklist) | | |
| RE2 | **Must** say in the README what works, what does not, and on which device it was seen | | |
| RE3 | **Must** keep secrets, device IDs, addresses, network names and personal data out of code, history, pictures and issues | | |
| RE4 | Changes to somebody else's app **must** be tracked one by one as a proposal and offered back where they help others | | |

## Apps inspired by an existing product

| No. | Rule | Met | Proof |
|---|---|---|---|
| CR1 | **Must** separate the roles | | |
| CR2 | **Must not** take the original apart, or copy its art, icons, layout, text, sounds, presets or name | | |
| CR3 | **Must** log each source: what, when, and in which role it was read | | |
| CR4 | **Should** get legal advice on the name, patents and the plan before a public release | | |
