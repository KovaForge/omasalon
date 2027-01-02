# Measuring

`omasalon --stats` prints a line every five seconds while it runs. `omasalon --full --demo 10 --rest 10` plays by itself for 10 seconds, lets the hair settle for 8, rests for 10, and quits.

| Figure | Meaning |
|---|---|
| pictures | Drawn since the last line, blinks too. At rest only the blinks remain |
| steps | Of the simulation, 60 for each second of movement |
| step a/b | Time for one step, middle value and 95th percentile |
| mesh a/b | Time to build one layer of ribbons. Three layers make a picture |
| between pictures a/b | 16.7 ms is 60 a second |
| cpu | Of one core, for the whole program |
| memory | The program's resident memory |

## From finger to picture

With `--stats`, a second line follows when a finger changed the picture since the last one:

```
touch: 57 reactions, 21.0/37.0 ms, worst 42.0 ms
```

The figures are the middle value, the 95th percentile and the longest of those times. A period without touches prints nothing, and what is left is written when the game ends. Without `--stats` nothing is timed.

- **From** the moment the window receives the touch event, before Qt Quick passes it on. Qt Quick holds a moving finger back until the next picture, and that wait is part of the time.
- **To** the moment the first picture that contains the change has been handed to the screen (`frameSwapped`). An event that arrives after that picture was prepared is counted with the next one.
- **A reaction** is one finger event that changed the picture: down, move or up on the visitor, or the lift that works a tool tile, Done, undo, start again or the sound tile. Several moves that show in one picture count one each, each from its own arrival.
- **Not counted:** events that change nothing (a second finger, a resting palm, the tool already in hand), the pen or mouse, the talk button and the grown-ups' panel.
- **On top of these times** come the touch hardware and system before the window, and the compositor and display after the picture is handed over.

Not measured here: the graphics chip's own time, and battery use.
