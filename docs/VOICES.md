# Visitors with a voice

Optional. Without a key or a network the game is the same as without this page: bubbles and our own sounds.

## How it works
- A grown-up holds the small cog for three seconds and taps three numbers that are written as words.
- **Scan the key** turns the camera on, reads a QR code that holds the MiniMax API key, and turns the camera off. It also stops after a minute, when the window is left, or on Close. No picture is kept.
- The key lies in `~/.local/share/omasalon/voice/key`, readable by this user only. It is never shown or logged. **Remove the key** deletes the file. Kept sentences stay.
- The visitor speaks at these moments: hello with the wish; something new (a colour that was not wished for, a big cut, first curls, undo); a question that the child answers by playing; a compliment; "nearly"; "done"; the look in the mirror; goodbye.
- A new sentence is asked for each time, as long as the day's limit allows. The kept one is the fallback: limit reached, no network, an answer that is not said, or none after 3.5 seconds.
- Fetched ahead: the next visitor's hello; "nearly", "done" and the compliment at the first stroke; the mirror and the goodbye once the wish is near. These can be paid for and not heard; they are kept.
- Nothing is fetched while the sound is off, or in self-play. Nothing waits for an answer from the child, and there is no microphone.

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
   - `happened`: up to five of the last things done in this visit, each with the tool, the side (the visitor's left, right, middle or top), a rough amount and the colour used, or `undo`. It is empty in the request for who comes next;
   - `said`: this visitor's last four sentences, so that none is repeated;
   - `jars`: for a question, the names of the salon's twelve colours.

   The fixed instructions say that the player is a child, and `happened` is what was done in the game. Nothing else about the child is sent. The device's language and cookies are not sent.
2. `POST /v1/t2a_v2`, model `speech-2.8-turbo`: the sentence and the visitor's voice, asked as 24 kHz PCM.

`tests/voice_test.cpp` holds the exact content of both.

## What may be said
A wish that was offered, at most 15 words, letters and ordinary punctuation only, no unkind or negative word, no web address, and no colour but one that is wished for or was put on the hair (a question may name any colour of the salon). The visitor is the customer, never the hairdresser: nothing about "your hair", no "Do you want", "Would you like" or "Shall we", a greeting names every part of the wish, and a question ends with "?". Sentences kept from before follow the same rules. Where none may be said, our own sentence is spoken for the hello, "nearly", "done", the compliment, the mirror and the goodbye; other remarks are left out.

## Cost
- A daily number of sentences, 30 at first, set in the grown-ups' corner (0 to 200). A sentence counts when it is asked for, also if it fails. It does not count when the service could not be reached at all, so that an hour without Wi-Fi does not use up the day.
- With fewer than 10 left, only hello, "done" and goodbye are asked for. The others use kept sentences.
- A visit asks for up to about nine sentences, so 30 are enough for about three visits with new words throughout.
- At most four sentences are kept in `~/.local/share/omasalon/voice/sentences` for each visitor and moment; the oldest goes first.

## Speed
- The model always thinks, by default as deeply as it can, so the request asks for `low`.
- Streamed speech is not used: MiniMax's public pages give no figure for when its first sound comes, and recommend it for long texts. Our sentences are at most 15 words.

## Voices
Each visitor's data file names the sex, age and voice; `data/voices.json` says what each voice is. A voice that does not fit the person is refused.
