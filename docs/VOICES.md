# Visitors with a voice

Optional. Without a key or a network the game is the same as without this page: bubbles and our own sounds.

## How it works
- A grown-up taps the small cog, and then three numbers that are written as words.
- **Scan the key** turns the camera on, reads a QR code that holds the MiniMax API key, and turns the camera off. It also stops after a minute, when the window is left, or on Close. No picture is kept.
- The key lies in `~/.local/share/omasalon/voice/key`, readable by this user only. It is never shown or logged. **Remove the key** deletes the file. Kept sentences stay.
- The visitor speaks at these moments: hello with the wish; something new (a colour that was not wished for, a big cut, first curls, undo); a question that the child answers by playing; a compliment; "nearly"; "done"; the look in the mirror; goodbye.
- A new sentence is asked for each time, as long as the day's limit allows. The kept one is the fallback: limit reached, no network, an answer that is not said, or none after 3.5 seconds.
- Fetched ahead: the next visitor's hello; "nearly", "done" and the compliment at the first stroke; the mirror and the goodbye once the wish is near. These can be paid for and not heard; they are kept.
- Nothing is fetched while the sound is off, or in self-play. Nothing waits for an answer from the child. A grown-up may talk to the visitor (below).

## Talking to the visitor
For a grown-up: the child does the hair, and somebody aged 16 or over does the talking. The game cannot tell who speaks, so the panel says it beside the switch.

Off at first. It needs the key, the package `omasalon-ear`, and **Talking with visitors: on** behind the cog (kept in `voice/talk.json`; removing the key switches it off).

- One large button. Held for over 0.4 s it listens until it is let go; tapped it stops after 0.8 s of quiet, or after 4 s if nobody speaks. A second tap stops at once. Every press ends after 10 s.
- While it listens, the button grows, a ring moves with the loudness, the visitor falls silent and leans in, the other sounds drop to a fifth, and **the tools rest**: a touch does not work on the hair, and Undo does nothing. So the speech helper never listens while hair is being drawn. The text is there about a tenth of a second after the press ends (measured on the iPad with a sound file).
- Then the visitor nods and the bubble shows three dots. After 1.5 s they say "Hmm, let me think!". After 9 s the request is dropped and they say "Ooh, I like it here!".
- A new press, Done, a new visitor, the cog and mute drop an answer that is on its way.
- The button is grey with a sleeping face when fewer than 10 of the day's sentences are left. It is not there without the key, the package or the switch, and while the sound is off.

### The speech helper
`omasalon-ear` is a program of its own (`ear/`). It gives itself a network namespace without any network before it does anything else, turns off crash dumps, keeps the sound in one buffer that is overwritten after each use, and writes no file. The microphone is opened at a press and closed before the text is written. The game starts it with a fixed path and no shell; `OMASALON_EAR` names a stand-in for tests.

It is started when talking is on and a visitor sits, and ended when talking is switched off or the window has been left for a minute. Loading it is the one hard moment for a small computer: so it starts with the game, before the first stroke, and loads in short pieces: 0.1 s of work, then 0.2 s of rest (`SIGSTOP`). A piece begins only at 68 °C or less on the hottest sensor, and never during a stroke or in the second after it. At full speed, loading heated the iPad by 34 °C within seconds, and its system slows down at 80 °C; while hair is being cut it is at 67 to 70 °C, so a much lower limit would never let it load. About 4 s of work take 12 s or more, and the button is faded until then. On a device that stays above 68 °C even while nobody plays, it stays faded.

### The check before sending
A list of bad words would miss names. So it works the other way round: **only words on a list of common words are sent** (`app/heard.cpp`, `data/words.txt`).

1. **Worrying words** (hurt, scared, secret, blood, burnt, "cut my finger" and so on): nothing is sent. The visitor says "Oh! Please tell your grown-up."
2. **Private sentences** (my name is, I live, call me, street, phone number, email, "I am five", "my daughter is four", "my four year old", "number twelve", three numbers in a row, any digit): nothing is sent. The visitor says "Hee hee! I love talking about my hair!"
3. **Otherwise word by word:** a word is left out if it is not on the list, has a capital letter in mid-sentence (don't, do, not, no, can and the colours may begin a second sentence), or is a first name that is also a common word ("Rose") after "I'm" or "is", on its own, or at the start as in "Rose, look at this" (will, may and hope only as in "Will is my brother").
4. **A "no" left out** (no, not, never, or a word like "doesn't"), **nothing left, or more left out than kept:** nothing is sent, as "Don't cut it" must not arrive as "cut it". "Pardon? Say it again, please!"

The list is SCOWL sizes 10 and 20, British, Australian and American, as the speech model writes American spellings (notice in `data/words.LICENSE`), and about 180 words of children and of the salon, about 12,900 in all, written by `tools/make_words.py`. The six visitors' names are allowed. It cannot catch private things said in ordinary words, or every name that is also a common word.

### What MiniMax says about children
Its [privacy policy](https://platform.minimax.io/protocol/privacy-policy) of 2 December 2026 says that the service is not intended for children under 16, that nobody under 16 may give it personal information, and that data is stored in the United States. Its [terms](https://platform.minimax.io/protocol/terms-of-service) of 20 December 2026 let it use what is sent to improve its services. The panel tells the grown-up so beside the switch. **Before the game is released with talking, this has to be settled:** MiniMax's written agreement, another service, or a release without talking.

### Talking changes the wish
Words in the checked text become wishes (a colour, short or cut, curl, straight, brush), only those that this hair can have. "No", "not", "don't", "without", "nobody" and the like give none, and a sentence that loses such a word is not sent at all. The spoken words come first: "Yes, make it blue" means blue. Only after a "yes", "yeah" or "okay" that names nothing is the visitor's last sentence read. If the accepted answer names another wish than the present one, the bubble changes to it.

## When a sentence is heard
- Never two at once. Ten seconds lie between remarks. The hello, "done", the mirror and the goodbye belong to the visit and wait only for the sentence before them.
- None starts during a stroke. A sentence that is already playing goes on.
- A remark is dropped when a stroke with another tool begins, on undo, or after 12 seconds (mirror and goodbye after 6).

## What is sent
Only to `https://api.minimax.io`, and no redirect is followed. `OMASALON_VOICE_SERVICE` may name a stand-in on `http://127.0.0.1` for tests; with any other address there are no voices at all, so that a mistyped test address costs nothing.

1. `POST /v1/chat/completions`, model `MiniMax-M3.1-Flash`, thinking `adaptive` with `reasoning_effort` `low`: our fixed instructions and one line of facts about the game:
   - `visitor`: name, sex, age group and `character`, from the visitor's data file;
   - `moment`, and for a remark on something new, `news`;
   - `wishes`, and `hair`: how far each part of the wish has come, in per cent;
   - `evenness`: "even", or where not: "longer on the left", "longer on the right", "one lock longer", "colour missing on the left", "colour missing on the right", "colour missing in a patch". While it is not even, a sentence that praises the hair is not said, and "nearly", "done", the compliment, the mirror and the goodbye are kept apart from those for even hair;
   - `happened`: up to five of the last things done in this visit, each with the tool, the side (the visitor's left, right, middle or top), a rough amount and the colour used, or `undo`. It is empty in the request for who comes next;
   - `said`: this visitor's last four sentences, so that none is repeated;
   - `jars`: for a question, the names of the salon's twelve colours.

   The fixed instructions say that the player is a child, and `happened` is what was done in the game. Nothing else about the child is sent. The device's language and cookies are not sent.
2. `POST /v1/t2a_v2`, model `speech-2.8-turbo`: the sentence and the visitor's voice, asked as 24 kHz PCM.

`tests/voice_test.cpp` holds the exact content of both.

An answer to the grown-up is the same request with `moment` `answer` and three things more, and no other request ever has them:
- `heard`: the checked text, at most 25 words, small letters, no punctuation;
- `talk`: at most the last two exchanges with this visitor, each the checked text and the visitor's sentence;
- `wishes`: the present wish first, then those found in the talk.

Never sent: sound, the unchecked text, that something was left out, or anything about the device. **An answer is never kept on the device**, because it can repeat what was said. The fixed sentences are spoken once for a visitor and then kept.

## What may be said
A wish that was offered, at most 15 words, letters and ordinary punctuation only, no unkind or negative word, no web address, and no colour but one that is wished for or was put on the hair (a question may name any colour of the salon). The visitor is the customer, never the hairdresser: nothing about "your hair", no "Do you want", "Would you like" or "Shall we", a greeting names every part of the wish, and a question ends with "?". Sentences kept from before follow the same rules. An answer may also name a colour that was talked about, and never asks about the child. The mirror sentence is not told like a story about somebody. Where none may be said, our own sentence is spoken for the hello, "nearly", "done", the compliment, the mirror and the goodbye; other remarks are left out.

## Cost
- An answer counts as one sentence of the day, and stops with the last 10 like other remarks; so does each fixed sentence the first time. With 30 a day talking ends after about two visits; 100 suits a day with talking.
- A daily number of sentences, 30 at first, set in the grown-ups' corner (0 to 200). A sentence counts when it is asked for, also if it fails. It does not count when the service could not be reached at all, so that an hour without Wi-Fi does not use up the day.
- With fewer than 10 left, only hello, "done" and goodbye are asked for. The others use kept sentences.
- A visit asks for up to about nine sentences, so 30 are enough for about three visits with new words throughout.
- At most four sentences are kept in `~/.local/share/omasalon/voice/sentences` for each visitor and moment; the oldest goes first.

## Speed
- The model always thinks, by default as deeply as it can, so the request asks for `low`.
- Streamed speech is not used: MiniMax's public pages give no figure for when its first sound comes, and recommend it for long texts. Our sentences are at most 15 words.

## Voices
Each visitor's data file names the sex, age and voice; `data/voices.json` says what each voice is. A voice that does not fit the person is refused.
