# Functional specification

Source: a functional summary that the owner supplied on 1 January 2027. It was written from public store pages. On the same day the owner also supplied six screenshots of it on a phone, which the project lead turned into the functional notes in this file. The pictures themselves are not shared with the people who design and build. This file is the only description of that game that they may use.

## What it is
A calm makeover game for young children. Visitors come to the salon one at a time. Wash, cut, style and colour their hair, add make-up and accessories, and take a photo. The heart of it is hair that reacts to touch. There is no timer, no score and no way to lose.

## Play
1. The door bell rings, and a visitor comes in and sits down.
2. Use any tool in any order. Nothing is forced, and nothing is final.
3. Take a photo. When the child decides that the visit is over, one tap on **Done** ends it: the visitor looks in the mirror, is delighted, and leaves with the new hair.
4. The door bell rings and the next visitor comes in by themselves. The app is never closed for this. An unfinished look is kept.

## Visitors
- **One at a time.** Only one visitor is in the chair, and nobody is seen waiting. There is no queue, no clock and no impatience. A visit lasts as long as the child likes.
- **Really different people.** They differ in age, from children to grandparents, and in skin tone, face shape, body shape, clothes and way of moving. Some have glasses, freckles, a hearing aid or a wheelchair. They are not one face with other colours.
- **Each arrives with their own hairstyle**, which is the starting point for play. Between them: long and straight, a bob with a fringe, a short crop, shoulder-length waves, loose curls, tight coils, a big round afro, thin grey hair, and hair that is wild and tangled. Ponytails, buns, plaits and locs follow with the hair ties.
- **The next one is a surprise.** The order is mixed, and a visitor never follows someone with the same hair type. Everybody comes before anybody comes back.
- **Choosing is possible too.** A wall of portraits shows everybody from the first minute. Tapping one invites that person next.
- **They come back as they left.** A returning visitor still has the look that the child made. A fresh start brings back their first hairstyle.
- Each visitor is a data file: face, body, clothes, hair type, starting hairstyle and voice. A new one needs no code.

## Wishes
A visitor can say what they would like, for example "Could you brush my hair and make it yellow?", and react while the child works: "A little shorter, please", "Ooh, more yellow!"
- **A wish is an idea, not an order** (see "No way to lose"). Anything the child does instead is fine, the visitor likes it too, and Done always works.
- **The game knows what was done, not the AI.** The core measures, for each visitor: how much was cut, the share of hair in each colour, how curly it is, and how much was brushed. It decides "not yet", "nearly" and "just right" with these numbers.
- **Kind, but honest.** "Just right" needs the wish to be met and the hair to be even enough: left against right, no lock left long, no patch missed by the colour, each measured against the visitor's first hairstyle. Otherwise it is "nearly", with a picture of the place and a true, cheerful sentence ("Ooh, this side is still longer!"). Nobody praises a haircut that is uneven. Done still works, there is no score and no way to lose, and a visitor who leaves like that is amused and says so ("Ha, one side is wild! I like it!").
- A wish is made only from tools and colours that the game has.
- **Shown as pictures too**, in a bubble (a brush and a yellow jar), so that a child who cannot read, or a game without sound or network, can follow it.
- **The voice fits the person.** A male visitor always has a male voice, and a female visitor always has a female voice, with the right age: child, adult or grandparent. This is true for recorded sounds (giggle, hum, sigh) and for AI voices. Each visitor's data file says it: `"voice": {"sex": "male", "age": "child"}`. The game refuses a voice that does not match, and a test checks all visitors. Kofi and Sami are male. Juno, Nell, Ada and Ruth are female.
- Visitors speak rarely: at the start, after a pause in the work, and when the wish is fulfilled. Never over each other, and not at all when muted.

## Visitors with a voice (optional, MiniMax)
The same wishes, in the visitor's own words and voice. Without it, the bubbles and our own sounds do the job.
- **The child is never asked for anything.** The microphone is for a grown-up who talks to the visitor while the child does the hair. It is off until switched on in the grown-ups' area, and listens only while the button is used. Speech becomes text on the device; no sound is stored or sent. Only checked text is sent. No camera picture, no typing, no name or age. Apart from that text, the app sends only the game's own facts: which visitor and their character, the wish, the measured hair, what was done to it, and what the visitor said last. A test checks the exact content of every request.
- **The AI writes the words, and nothing else.** It picks a wish from the list that the game offers, and writes one short sentence. The game checks the answer: known wish, known colour, at most 15 words, simple and kind. An answer that fails, is late or never comes is replaced by one of our own, without a message to the child.
- **No waiting.** What can be known ahead is fetched while the child plays. New words are asked for as long as the daily limit allows; a few kept sentences are the fallback.
- **They know what is going on** and have a character of their own: hello, a remark on something new, a question that is answered by playing, a compliment, nearly, done, the mirror and goodbye. Never two at once, a pause between remarks, and none starts during a stroke.
- **The key.** In the grown-ups' area, the app scans a QR code that holds the API key. The camera is on only for that scan, and no picture is kept. The key is stored on the device, readable by the user of the device only. It is never shown again, never written to a log, and never in this repository or in a package. One button removes it.
- **A limit on cost:** a daily number of sentences, set in the grown-ups' area. After that the built-in version goes on.
- The grown-ups' area says plainly that the voice is made by AI, and which facts are sent to whom.

## Stations and tools

| Station | Tools | What they do |
|---|---|---|
| Wash | Water, shampoo, towel | Make the hair wet, foamy and clean, then less wet |
| Cut | Scissors, brush, dryer, grow-back potion | Shorten where the scissors go, tidy, dry, lengthen again |
| Style | Two sizes of curler, straightener | Change the curl along the part that is touched |
| Colour | At least twelve colours, from natural to bright, and a remover | Colour the part that is touched, so several colours can sit side by side and blend into each other |
| Finish | Hats, bows, clips, glasses, necklaces, lipstick, blush, eye colour | Put on, move and take off. Several at once |
| Later | Hair ties, plaits, glitter, patterns | Tie, plait and decorate the hair that is there, at the length and colour it has |

## Where ours is better

These are the reasons to play this game and not another one. A feature that weakens one of them needs a good reason.

| | Ours |
|---|---|
| 1. Hair is the star | The head and hair get at least two thirds of the screen. Tools take little room and step aside while one is in use |
| 2. Every strand counts | Hair is cut, coloured and curled exactly where the tool touches. It is not a picture that is swapped for another |
| 3. Reach all of it | The head turns to both sides, so that the sides and the back can be styled too. Later than step 1 |
| 4. The character is alive | Blinks, looks at the tool, closes the eyes under water, giggles at the brush, and is cheerful with every result and honest about it. Never sad, hurt or disappointed, and never telling off |
| 5. Things behave as they should | Foam grows and rinses off, water drips, cut hair lands on the floor and can be swept up, the dryer blows hair in its direction |
| 6. Everybody is welcome | Every character is there from the first minute, in full colour. Nothing is locked, greyed out or priced |
| 7. Nothing interrupts | No advertising, no other games, no shop, no number to collect, no reward to fetch |
| 8. Mistakes are fun | Undo, grow-back and a fresh start for one character are always one tap away |
| 9. Show it off | A mirror compares before and after. The photo has a choice of backgrounds and keeps the character's smile |
| 10. Ideas, not orders | A character can show a picture of a wish, such as curly and blue. Doing something else is just as good, and the character likes it too. Later than step 1 |

## Hair behaviour
- A cut is local and follows the scissors. Cut pieces fall and fade.
- Colour goes on by area and blends softly at the edges. It stays when the curl or the length changes.
- Curl runs from straight through wavy to tight, for each strand and along its length.
- Wet hair hangs flatter, looks darker and moves less. It dries slowly by itself and quickly with the dryer.
- Grow-back makes every cut reversible. Undo covers every tool.
- Characters have different skin tones and hair types, from straight to tight curls, and every tool works on all of them.

## Sounds
Every tool has a sound of its own, so that a child knows the tool with closed eyes. All of them are made by us.

| Tool or moment | Sound |
|---|---|
| Scissors | A crisp snip for each cut, fuller in thick hair and lighter in thin hair |
| Brush | A soft swish that follows the speed of the stroke |
| Dryer | Starts up, hums and winds down. The air sounds different when it meets hair |
| Water | A gentle shower, with drips after it stops |
| Shampoo | Squishy foam and small bubbles popping |
| Towel | A muffled rub |
| Curlers | A clip, a slow roll and a springy release. The large one sounds lower |
| Straightener | A soft click and a long smooth glide |
| Colour and remover | A wet dab for colour, a light fizz for the remover |
| Grow-back potion | A cork, then a rising shimmer for as long as the hair grows |
| Hats, bows, clips, glasses, necklaces | Felt, ribbon, snap, tap and beads |
| Lipstick, blush, eye colour | A small pop, a powder puff and a twinkle |
| Sweeping up, undo, camera | Bristles on wood, a short backwards swoosh, a shutter |
| Visitors | The door bell, footsteps, and a giggle, hum or happy sigh in a voice of their own |

- The sound follows the finger: it starts with the touch, changes with the movement and stops when the finger lifts. Aim for less than 50 ms from touch to sound, measured on the iPad.
- Short sounds have at least four variations each, never the same one twice in a row. Long sounds loop without a seam or a click.
- Soft and friendly at every volume. Nothing is shrill, sudden or frightening, and the dryer is never louder than the rest.
- Made in code, and rendered ahead of time to files. No recordings or sound libraries from others. The source of every sound is in the repository.
- The game is complete without sound: everything that is heard can also be seen.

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
- No advertising, tracking or account. The program works fully offline. The only network use is the optional one under "Visitors with a voice", which a grown-up switches on. It is off at first.
- No links out, no purchases, no countdowns and no limited offers.
- Photos stay on the device. Saving one to the Pictures folder is behind a check for a grown-up.

## First class on Omarchy
- A normal package, `omasalon`, for aarch64 and x86_64, with an icon on the iPad's home screen and in the launcher of other Omarchy computers.
- **Designed for the iPad, not an enlarged phone game.** The screen is 4:3, 1080 x 810 logical pixels on its side and 810 x 1080 upright. On its side the character stands in the middle or to one side with room for big hair, and the tools use the free width beside them, within reach of the hands that hold the iPad. Upright, the tools go below.
- Full screen, landscape first, and correct after turning the device. Finger, Apple Pencil and mouse all work.
- It stops drawing and simulating when it is hidden or the iPad sleeps, and comes back to the same look.
- Sound goes through the system's volume, and mute works.
- It uses little power when nothing moves.

## Our own design
Cast, art style, colours, icons, screen layout, music, voice and text are made by us.
- Landscape, with the character to one side and the stations as places in the room, not as a strip of category buttons.
- No currency. If rewards come later, they are our own idea.
- A calm, handmade look: matte surfaces, soft light and natural materials. Not a glossy, pink toy salon with shiny round buttons.
- Our characters have their own proportions and faces, and look like people from many places and of every age, as described under Visitors.
- Tools are simple objects of our own drawing, without pictures or faces on them.

## Build order
1. **Hair prototype:** one head with cut, colour, curl, grow-back and undo, on the iPad. The character blinks and looks at the tool, cut hair falls, and each of these tools has its own sound. Children try it before anything else is built.
2. **First playable:** six visitors who come in one at a time, each with a different hairstyle, all five stations with their sounds, accessories and photo.
   - **0.0.5:** Done, the visitor leaves, the door bell, the next one comes in. The brush.
   - **0.0.6:** wishes with picture bubbles, fully offline.
   - **0.0.7:** visitors with a voice.
3. **Full version:** twelve or more visitors, make-up, music and spoken prompts, and a grown-ups' area.
4. **Later:** a look album, gentle challenges and seasonal items.

## Clean room rules
- Those who design and build read this file only. They do not open the original game, its store pages, screenshots, videos, reviews or website.
- Anyone who has played or studied the original says so, and does not design or build here.
- Log each source in DECISIONS.md: what, when and who.
- Every picture, sound and font has a recorded origin and licence.
- No patent search was done. A lawyer checks the plan and the name before any public release.
