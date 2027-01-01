# Lessons for the next game

What the other games can use from this one. Each lesson says what to do, how we know, and which file to reuse. Add at most three when a version is done, move a lesson to the [shared rules](https://github.com/kovaforge-games/.github/blob/main/profile/README.md) or the device's spec once it has helped a second game, and remove what turned out wrong.

## Tell a talking character who it is, and refuse a sentence from the wrong side

- **How we know:** With the real service most greetings were first the hairdresser's, not the visitor's. The player noticed at once.
- **Reuse:** The instructions and the check in `app/talk.cpp`.

## Remove what is hidden before you lower the quality of what is seen

- **How we know:** Taking away the part of a beard inside the head and thinning the rest brought it from 15,512 to 4,000 triangles, with no difference at game size. A coarser shape frayed the edge instead (pull request 9).
- **Reuse:** `sculpt/src/thin.blood`.

## Look for work that is done twice before you leave anything out

- **How we know:** Adding up each strand's colours once and skipping hair the scissors cannot reach took the hair from 0.62 to 0.67 ms down to 0.31 to 0.35 for four of the six visitors on a PC, with the same picture byte for byte (pull request 8).
- **Reuse:** Compare the vertices before and after, as in `tests/`.

## Give a surface its grain without changing its colour

- **How we know:** A photo texture on the painted room turned it beige and grey. A grey picture around one level, with the colour under it brightened by that level, adds grain and leaves every sampled colour as it was.
- **Reuse:** `tools/make_grain.py` and `under_grain` in `sculpt/src/paint.blood`.
