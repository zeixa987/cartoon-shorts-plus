# Rhythm: when things happen

Measured frame by frame on 24 December 2026 on three Shorts with 9 to 37 million views. The pictures were looked at, the sound was only measured (level, pauses), nobody listened. Three films are a pattern to start from, not a law. Learn the timing; do not copy their stories, characters or drawings.

| | Railroad gaps (Ricks Clips) | Ancient jar (Ricks Clips) | Kepala ikan (Asal Mula) |
|---|---|---|---|
| length | 65 s | 65 s | 179 s |
| hard cuts | about 3 | 1 | 46, a new shot every 2.8 s (middle), 1.2 to 12 s |
| fast camera flights | 27, one every 2.4 s | 10, one every 6.5 s | few; it cuts instead |
| length of a flight | 5 to 34 frames, middle 15 | 5 to 17 frames, middle 11 | |
| longest calm stretch | 1.2 s | 2.2 s | 2.4 s |
| words a second | 3.3 English | 3.6 English | 2.2 Indonesian |
| longest pause in the sound | 0.15 s | 0.15 s | 0.49 s, about one pause every 2 s |
| captions | 1 to 3 words, all the time | the same | none burned in |

Two ways that both work. **A, one world:** all places stand in one set, the camera flies from one to the next. Best for 60 s. **B, cuts:** a new picture with every half sentence. Easier to build, better for a long explanation. Choose one per film.

## The hook

1. **First picture: the strange deed is already going on.** Sawing gaps into a railway with a train behind him. A ball held in a dragon's mouth. Hanging up a fish head in a mango tree. No title, no greeting, no empty street.
2. **First sentence: who does something that makes no sense.** "He sawed gaps into a railroad every 39 feet." 5 to 9 words, finished by second 2 to 3. The question "why?" does the rest.
3. **Danger or stake in the same picture**, behind him, before anybody mentions it.
4. **The camera pushes in from the first frame** (the figure grows by a third to a half in 1.6 s) and the face changes once before second 1.
5. **Second 2.4 to 3: the first jump** to another view or person. By second 6 there have been 4 to 6 different pictures.
6. **Somebody laughs, scolds or doubts by second 3 to 6.** The mockery is paid back at the end.

## A word and its picture

Seen in the jar film (word starts, picture arrives):

| Word | Second | Picture |
|---|---|---|
| "ball" | 0.80 | close-up of the ball, flight of 6 frames begins on 0.73 |
| "told the emperor" | 2.40 | flight begins 1.97, the emperor is there at 2.5 |
| "run" | 4.72 | white lines from the edges, a drop of sweat, the camera rises with him |
| "The whole court" | 5.20 | flight begins 5.23, lands at 5.6 |
| "burst out laughing" | 6.12 | all faces change on this frame, not before |

- The camera leaves **on or up to 0.4 s before** the first word of the new thought and has landed when the noun is over.
- The face changes **on the verb**. The effect (lines, steam, purple face) sits on the strongest word and is gone after half a second.
- A thing is shown when it is named. Nothing is named that is not seen within half a second.
- Something abstract gets a colour: the rail that swells glows yellow, then violet.
- After a flight the camera still creeps. In both fast films something moves in every half second.

## Rules other makers of this style found

From two tutorials by WinkLore (YouTube wE_JCZjTvrY and nIvLLNttFuY): their numbers, not measured here.

- First frame: the sword is already on the neck. Nothing to wait for. Faces to the lens, the camera always coming closer.
- Everybody still and the camera still in the first five seconds kills a Short. In 29 openings the picture changes by about 12 per half second (`SHORT measure`).
- When it is too calm, add acting, never shaking or sudden zooms. The camera speeds up, reaches one top, slows down.
- A gesture: slow before, fast during, a tremble after. Every turn of a body has a reason in the scene, such as looking at the sword.
- A flight takes at least 16 frames and turns at most 2 degrees a frame. The two Ricks Clips films above are often faster (middle 15 and 11 frames). Start with 16; go shorter only when the picture stays readable.
- Something new to see at least every 2.5 s, and one gag per sentence that works without sound. Test: one picture per second side by side; where two neighbours look alike, rebuild.
- About three sounds a second, each on its frame.

## The way through the story

| Part of the film | What happens |
|---|---|
| 0 to 5 % | the strange deed |
| 5 to 20 % | why it matters, who has the power |
| 20 to 45 % | mockery, the others do the "normal" thing and seem to win |
| 45 to 70 % | the turn: a season, a night, a detail goes wrong |
| 70 to 90 % | how it works, shown inside the thing or as a cross section, the simplest picture of the film |
| last 5 s | the catastrophe or the pay-back in one large picture. It ends on the last word, no goodbye |

The long Indonesian film explains at 62 % ("Asal mulanya gini"), and its last line is a joke of the one who mocked at the start.

## Sound

- The voice hardly breathes: `SHORT tighten voice.mp3` cuts every pause to 0.1 s and leaves the recording alone. Calm, Indonesian story: `--gap 0.25`.
- In both fast films the level stays between -13 and -32 dB for 80 % of the time: a bed under everything, no hole anywhere. The Indonesian film drops to complete silence between sentences, it works there without a bed.
- Every camera flight gets a `whoosh`, every change of face a small sound, the strongest word a `hit`. This is our rule; which sounds they use could not be told apart from the voice by measuring.
- Louder does not mean better: their loudest half second is only about 5 dB over the middle.

## How to build it here

`films/hook.cpp` is this pattern in 7.6 s: one set, five flights of 16 frames, every beat hung on a word.

- Flight: `{.t = voice.at("word") + 0.3, ..., .move = 0.55, .creep = 0.3, .ease = "soft"}`. `.t` is the arrival. No blur is needed.
- Put the places of one film 4 to 8 m apart; something with colour should stand on the way (a door, a bush), so the flight is seen.
- `FocusLines` for the one shouted word. `voice.captions(9)` keeps captions short enough not to run into the next picture.
- Pace: `SHORT words --speed 3.4` for English, `--speed 2.3` for Indonesian. A 60 s film has about 205 English or 135 Indonesian words.
