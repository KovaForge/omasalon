# Functional specification

Source: a functional summary that the owner supplied on 1 January 2027. It was written from public store pages only; the game it describes was not installed, opened or inspected. This file is the only description of that game that the people who design and build may use.

## What it is
A calm makeover game for young children. Choose a character, wash, cut, style and colour their hair, add make-up and accessories, and take a photo. The heart of it is hair that reacts to touch. There is no timer, no score and no way to lose.

## Play
1. Choose a character.
2. Use any tool in any order. Nothing is forced, and nothing is final.
3. Take a photo, then go back and choose someone else. An unfinished look is kept.

## Stations and tools

| Station | Tools | What they do |
|---|---|---|
| Wash | Water, shampoo, towel | Make the hair wet, foamy and clean, then less wet |
| Cut | Scissors, brush, dryer, grow-back potion | Shorten where the scissors go, tidy, dry, lengthen again |
| Style | Two sizes of curler, straightener | Change the curl along the part that is touched |
| Colour | At least eight colours and a remover | Colour the part that is touched, so several colours can sit side by side |
| Finish | Hats, bows, glasses, necklaces, lipstick, blush, eye colour | Put on, move and take off |

## Hair behaviour
- A cut is local and follows the scissors. Cut pieces fall and fade.
- Colour goes on by area and blends softly at the edges. It stays when the curl or the length changes.
- Curl runs from straight through wavy to tight, for each strand and along its length.
- Wet hair hangs flatter, looks darker and moves less. It dries slowly by itself and quickly with the dryer.
- Grow-back makes every cut reversible. Undo covers every tool.
- Characters have different skin tones and hair types, from straight to tight curls, and every tool works on all of them.

## Hair model
- A few hundred guide strands for each head, drawn as textured ribbons.
- Each strand stores length, and curl, wetness and colour along its length.
- A tool is a brush: it changes strand values inside a radius.
- Light spring movement on the guide strands only, at a fixed time step, so that the same input always gives the same result and tests can check it.
- Characters, tools, accessories and challenges are data files. A new one needs no code.
- A saved look is the strand values and the chosen items.

## For children
- Icons, sounds and spoken prompts. A child who cannot read can play everything.
- Large targets: at least 64 points, and nothing important at the screen's edges, where the system has its own gestures.
- Several fingers and a resting palm must not break the tool in use.
- No advertising, tracking, account or network use. The program works fully offline.
- No links out, no purchases, no countdowns and no limited offers.
- Photos stay on the device. Saving one to the Pictures folder is behind a check for a grown-up.

## First class on Omarchy
- A normal package, `omasalon`, for aarch64 and x86_64, with an icon on the iPad's home screen and in the launcher of other Omarchy computers.
- Full screen, landscape first, and correct after turning the device. Finger, Apple Pencil and mouse all work.
- It stops drawing and simulating when it is hidden or the iPad sleeps, and comes back to the same look.
- Sound goes through the system's volume, and mute works.
- It uses little power when nothing moves.

## Our own design
Cast, art style, colours, icons, screen layout, music, voice and text are made by us.
- Landscape, with the character to one side and the stations as places in the room, not as a strip of category buttons.
- No currency. If rewards come later, they are our own idea.

## Build order
1. **Hair prototype:** one head with cut, colour, curl, grow-back and undo, on the iPad. Children try it before anything else is built.
2. **First playable:** three characters, all five stations, accessories and photo.
3. **Full version:** eight or more characters, make-up, sound and voice, and a grown-ups' area.
4. **Later:** a look album, gentle challenges and seasonal items.

## Clean room rules
- Those who design and build read this file only. They do not open the original game, its store pages, screenshots, videos, reviews or website.
- Anyone who has played or studied the original says so, and does not design or build here.
- Log each source in DECISIONS.md: what, when and who.
- Every picture, sound and font has a recorded origin and licence.
- No patent search was done. A lawyer checks the plan and the name before any public release.
