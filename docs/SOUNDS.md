# Sounds

Every sound is made in code by `sounds/make.blood`, with filters from Blood's `audio` package, and rendered to `data/sounds` (16 bit mono WAV, 48 kHz). No recordings, sound libraries or sound services are used. The game plays the files and does not need Blood for it.

```sh
cd sounds && blood run --release -- ../data/sounds ../out/sounds-preview.wav
```

## What plays when

The order is that of the preview file.

| Files | Sound | Plays when | In the game |
|---|---|---|---|
| `snip-1..4` | Two blades meet | The scissors cut, fuller for more hair, at most nine a second. A light one for a touch that cuts nothing | yes |
| `brush-1..4` | Soft swish with bristles | The brush moves: more often and louder the faster it goes | yes |
| `dryer-start`, `dryer-loop`, `dryer-stop` | Hum that spins up, holds, winds down | The dryer runs | no dryer yet |
| `water-loop`, `drips-1..4` | Shower, then drops | Water runs, then stops | no water yet |
| `curler-clip-1..4` | Clip, then a slow roll | The curler touches | yes |
| `curler-spring-1..4` | Springy release | The curler lifts | yes |
| `straightener-click-1..4`, `straightener-glide` | Soft click, long glide that grows with speed | The straightener touches and moves | yes |
| `dab-1..4` | Wet dab | Colour goes on, again while it goes on changing | yes |
| `potion-cork-1..4`, `potion-shimmer` | Cork, then rising notes | The potion touches; notes for as long as hair grows | yes |
| `undo-1..4` | Short backwards swoosh | Undo takes back a stroke | yes |
| `bell-1..4` | Two-note door bell | A visitor arrives | yes |
| `step-1..4` | Soft knock on a wooden floor | A visitor walks in or out | yes |

Each short sound has four variations, and the same one never plays twice in a row. The speaker tile turns all sound off.

## Level and seams

`tests/sound_test.cpp` measures the files on every build: the strongest 100 ms is at -20 dB for short sounds and -24 dB for the ones that go on, within 1.5 dB; no peak is above -2.8 dB; the step at a loop's join is no larger than the steps inside it; and a loop is played round without a gap. How they sound is for people to judge.

## Not done

- The dryer's air does not yet sound different when it meets hair, and the large curler has no lower voice: neither tool is there yet.
- Shampoo, towel, remover, hats and the rest of the finishing things, sweeping, camera and the visitors' own voices come after the first round has been heard.
- Voices: filters and sine waves are unlikely to make a giggle or a happy sigh that a child believes. That needs its own try.
- The time from touch to sound is not measured. The program asks the sound server for 5 ms pieces.
- The speaker tile is not remembered at the next start.
