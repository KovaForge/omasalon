# Measuring

`omasalon --stats` prints a line every five seconds while somebody plays. `omasalon --full --demo 10 --rest 10` plays by itself for 10 seconds, lets the hair settle for 8, rests for 10, and quits.

| Figure | Meaning |
|---|---|
| pictures | Drawn since the last line, blinks too. At rest only the blinks remain |
| steps | Of the simulation, 60 for each second of movement |
| step a/b | Time for one step, middle value and 95th percentile |
| mesh a/b | Time to build one layer of ribbons. Three layers make a picture |
| between pictures a/b | 16.7 ms is 60 a second |
| cpu | Of one core, for the whole program |
| memory | The program's resident memory |

Not measured here: the time from finger to picture, the graphics chip's own time, and battery use.
