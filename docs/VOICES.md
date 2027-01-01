# Visitors with a voice

Optional. Without a key or a network the game is the same as without this page: bubbles and our own sounds.

## How it works
- A grown-up holds the small cog for three seconds and taps three numbers that are written as words.
- **Scan the key** turns the camera on, reads a QR code that holds the MiniMax API key, and turns the camera off. It also stops after a minute, when the window is left, or on Close. No picture is kept.
- The key lies in `~/.local/share/omasalon/voice/key`, readable by this user only. It is never shown or logged. **Remove the key** deletes the file. Kept sentences stay.
- When a visitor sits down, the words of the next one are fetched. While the child plays, the words for "nearly" and "done" are fetched. A sentence that has not arrived when its bubble comes up is not said.
- Nothing is fetched while the sound is off, or in self-play.

## What is sent
Only to `https://api.minimax.io`, and no redirect is followed. `OMASALON_VOICE_SERVICE` may name a stand-in on `http://127.0.0.1` for tests; with any other address there are no voices at all, so that a mistyped test address costs nothing.

1. `POST /v1/chat/completions`, model `MiniMax-M3.1-Flash`, thinking `adaptive`: our fixed instructions and one line of facts:
   `{"visitor":{"name","sex","age"},"moment":"greet|nearly|done","wishes":[...],"hair":{"brushed","shorter","curlier","colour"}}`.
   These are the visitor's, from the game's data. The device's language and cookies are not sent. `hair` is how far each part of the wish has come, in per cent.
2. `POST /v1/t2a_v2`, model `speech-2.8-turbo`: the sentence and the visitor's voice, asked as 24 kHz PCM.

`tests/voice_test.cpp` holds the exact content of both.

## What may be said
A wish that was offered, at most 15 words, letters and ordinary punctuation only, no unkind or negative word, no web address, and no colour but the wished one. The visitor is the customer, never the hairdresser: nothing about "your hair", no question what somebody would like, and a greeting names every part of the wish. Sentences kept from before follow the same rules. Otherwise the game's own sentence is spoken.

## Cost
- A daily number of sentences, 30 at first, set in the grown-ups' corner (0 to 200). A sentence counts when it is asked for, also if it fails. It does not count when the service could not be reached at all, so that an hour without Wi-Fi does not use up the day.
- Spoken sentences are kept in `~/.local/share/omasalon/voice/sentences`. With three greetings kept for a visitor, or one "nearly" or "done" for a wish, nothing new is asked.

## Voices
Each visitor's data file names the sex, age and voice; `data/voices.json` says what each voice is. A voice that does not fit the person is refused.
