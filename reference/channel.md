# Films for a channel

What the person asked for or corrected while a whole series was made with this skill. Their word in the new project always wins; people, places and story of an earlier project are never carried over.

## A new project

1. Its own folder, with `tokoh/` (the people, see SKILL.md) and one folder per film: `film_01/`, `film_02/`. Ask who the main character is and what the channel is about, unless the person said so.
2. The people first: `dress(...)` for each, one picture of everybody, shown to the person. After that nobody's face, hair or glasses change.
3. For a series, write the whole arc in short lines before film 1: who wants what, what each film changes, how it ends. Then one script at a time.

## Script

- **Hook:** a strange deed in the first picture, somebody mocks it at once, the mockery grows, proof, a simple explanation, and a last line that turns the insult round. Vary the deed, the mocker and the outcome.
- Full, clear, everyday sentences, no strings of fragments. A trick or claim must be true: look it up before it goes in, and leave it out when it does not hold.
- Something that counts (money, days) stays in the picture, and it always equals what the voice says and what lies in the hands.
- Show the script and wait for a yes. Voice: the person's choice; they make the recording or allow the service, never enter keys or pay for them.

## Making

- After the voice is chosen the person does not want a draft or more questions: check every shot yourself, then render the final film. While it renders, show the progress page.
- Narration and effects only, no music, unless the person asks for it. No hissing or scraping sounds. Beds (breath, fire, wind) always get a length.
- Customers and passers-by are new in every film (`npc`), sets keep what the last film changed.
- `python "<skill>/scripts/progress.py" my_film.cpp --open` shows percent, time left and finished shots at http://localhost:8765. Run `SHORT shots my_film.cpp` before it. Stop it when the film is delivered.
- A render uses the graphics card of the person's computer: tell them games may stutter meanwhile.

## Sets that are big enough (the person saw tiny fields and bare trees in the wide film: never again)

- Set size follows the story. A rice field that feeds a family for a year is about 800 m2, so it runs some 20 x 35 m; 250 kg of fruit is a row of trees, not one; "a thousand plants" is rows until the picture ends. Count the goods too: 600 eggs in the voice are 600 eggs on screen (hide the inner ones of a pile, keep the layers).
- Every new outdoor set is looked at in 1920x1080 from its farthest camera BEFORE the upright film is rendered: `SHORT stills film.cpp a:1,b:2 --size 1920x1080`. The sides must stay full (field, trees, houses, hills) and no edge of the ground may show. The upright picture hides this, and a mistake found later costs both renders.
- The sheet squeezes wide stills: open one real still (`out/<film>/stills/<shot>.png`) as well.
- Ground people stand or walk on (dikes, paths between beds, yards) is bare: crops grow inside their plot only, and the outer row stands far enough in that no leaf leans over the path.
- Work out the number before building the set: write down what the voice says and how many things that needs on screen. A thousand chili plants = about a thousand plants in rows (many() instances are cheap); a thousand fruits = dozens of trees, never three; fifteen ducks = fifteen ducks. If a close shot shows only a part, one far shot must show the rest.
- Time must add up over a series as well: keep a list of how long everybody planned to stay and how long it became, and let somebody say it out loud before the end.

## Handing over

With every finished film, unasked: the file, the title and the description, each in its own code block so it can be copied, hashtags included. Also saved as a text file next to the film.

## Cover pictures

`scripts/thumbnail.py`: "before" in grey with a red number, a slanted white line, "after" crowded and in full colour with a yellow number hidden by pixels.

- Draw both halves as scenes of their own: `SHORT stills cover.cpp before:0.5,after:0.5 --size 1080x1150` (upright) or `--size 1400x1080` (`--wide`). Faces and the thing the story is about stay clear of the line and the numbers. Upright: heads in the "before" still between 460 and 780 pixels from the top, in the "after" still below 440. Wide: heads below 260 in both.
- True numbers from the film. The hidden number must be unreadable at phone size too: many digits, big pixels.
- **Never give away a loss.** If the story ends badly the lower half still is the colourful one, the main character still looks happy and the hidden number stays yellow.
- PNG, named with the title of the video. YouTube may not offer an own picture for Shorts; TikTok does.

## Long video of a chapter

- When a chapter is complete, its films become one full screen landscape video. No boards or blurred borders around upright films: the person found that ugly.
- Copy the film folder to `film_XX_wide`, set the cameras of the copy for the wide picture (heads get smaller, so go closer or narrow the lens), test one still of every shot with `--size 960x540`, look for missing walls and things that stood outside the upright picture, then `SHORT film my_film.cpp --voice voice.mp3 --size 1920x1080`.
- Join with one ffmpeg `concat` filter, every part brought to the same frame rate, size and sound length first; joining files directly lets picture and sound drift. Chapter times come from the true frame counts.
- Always the last revised version of every film. Films already online are not uploaded again.
