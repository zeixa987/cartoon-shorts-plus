# Standing rules

Everything the person asked for or corrected while 34 Shorts and 6 long videos were made with this skill. They hold in every project and every session **without being asked again**. Read the whole page before a script, a set or a render, and once more before handing over. The last column says who watches: **machine** = the command refuses or reports it, **eye** = only you can see it, so look on purpose.

A newer word of the person beats this page. Write it down here at once (last chapter).

## Script

| Rule | Watched by |
|---|---|
| First picture: the strange, harmful-looking deed is already running, a face close before second 1. Somebody doubts it at once. What can be lost is clear in the first two sentences | eye |
| The form of doubt changes: mock, dare, forbid, bet, walk away. Never the same form, verb or joke in three films running | eye: read the last openings aloud |
| The reason is held back until the result is seen; a rival does it the usual way beside it, first seems to win, then pays more and more | eye |
| The object of the first sentence returns at the end with a new meaning; who mocked comes to ask how | eye |
| The main character drives every episode: own idea, failed first try, own decision. Helpers give a clue, never the solution | eye |
| Every trick is true, with the reason and a real place where it is used, looked up before writing. Not one another channel already made famous | eye, sources |
| The "why" is acted out by figures with faces in the real set (one tree = one pot of rice, the fruits fight for it), never a dry diagram | eye |
| Full everyday sentences, no strings of fragments. Time, money and lengths of stay add up over the whole series | eye: keep a ledger |
| The person approves the script and chooses the voice; they make the recording. After that: no draft, no questions, straight to the final film | - |

## Voice and sound

| Rule | Watched by |
|---|---|
| Always render with `--voice`. The narrator is proven in the file that is handed over; loudness proves nothing | machine: `film` refuses, `deliver.py` |
| Word times fit the recording | machine: `words` and `film` list odd places; listen there |
| Mouths stop with the voice, in pauses too. Nobody who is only described moves his mouth | machine: `mouth`; eye |
| No music. No long hissing or scraping; beds (breath, fire, wind, engine) have a length; gaps and the end are silent | eye and ear |

## People

| Rule | Watched by |
|---|---|
| Plain white skin for everybody; told apart by hair, hats, clothes. Face, hair and glasses never change after the first film | eye |
| Buyers and passers-by are new in every film: `npc(film, n)`. Named people come from the project's own cast folder, never from another project | eye |
| Nobody goes through a table, cart, wall or floor, seated people neither. Hiding = pose `hide`, `hideRight`, `squat` | machine: `touch`, `film` refuses; open every picture |
| Animals and moving props do not go through ground, dikes, fences, boxes or each other; feet on the ground | **eye: the lock does not see them** |
| Seated people really sit (`sitOn`), stop in front of the seat first. Lying people are no upright card: tilt, real blanket | eye |
| Walkers face forward until they stop, also while pushing or carrying: stills 0.1 s apart around every step change. Who carries ahead walks backwards | eye |
| Seen from above: 30 to 60 degrees, people in the middle, nothing in hands above 65 | eye |
| Clothes, hats and helmets are put on and taken off in view: `wear()` | eye |

## Hands and tools

| Rule | Watched by |
|---|---|
| Things are held by the handle with the hand visible on it: `handled()` | machine: WRONG GRIP; look at all of `sheet_held.jpg` |
| A hand on mouth, nose, eyes lies in FRONT of the face | machine: HAND BEHIND HIS OWN HEAD |
| Hands that wash, stir or search are INSIDE the container, the wet part changes colour | eye |
| Hammers hit with the face, blades cut with the edge, shovels and spoons go into the material, come up loaded, empty out | eye |
| Eaters scoop from their own plate, drink from their own glass, tiny people in the background too | eye |
| From behind: arms not crossed over the back, shoulder joints hidden | eye |

## Sets and things

| Rule | Watched by |
|---|---|
| EVERY surface shows its material, never one flat colour: a barn is worn wooden boards or old bricks (`oldBoards`, `oldBricks`, `barn` in kit/yard.h, example `cookbook/old_barn.cpp`), a roof has tiles or shingles, a floor planks or slabs, cloth a weave, ground stones and grass. A plain red barn on a bare lawn was rejected | `SHORT plain`; `film` refuses bare sets |
| EVERYTHING is detailed without being asked: sets, vehicles, props, food, signs, things seen for a second. Several parts, handles, bolts, labels, patterns. A plain one-colour box is never done | eye: a large still of every new thing |
| Vehicles have a visible driver, clear windows, hands on the wheel, wheels that turn (`rolling`) | eye |
| Buildings make sense: stairs to every upper floor, windows one can see through, people inside | eye |
| Every number in the voice is counted out on screen: a year of rice = wide fields, 1000 plants = about 1000 plants, 250 kg = rows of trees. Write the sum at the top of the set file | eye |
| Look at every outdoor set at 1920x1080 from the farthest camera BEFORE the Short is rendered | eye |
| Ground people walk on is bare; crops stay inside their plot | eye |
| Sets keep what earlier shots AND earlier films changed. What was built stays until it is seen being removed; what was taken away is gone | machine partly (`back`); eye: list all shots of one place |
| `deepLook(*w)` ends every world; no large empty wall, floor or cloth. Shape and faces of the figures stay as drawn | eye |
| New films: `roundPeople(*w)` after `deepLook` in every world, for all people: shade on one side, a line of light on the edge. Finished films stay as they are | eye |
| Detailed sets (kit/yard.h, example `cookbook/lived_in_yard.cpp`): three layers, lived-in ground, framed houses, soft background with `lensOn`, `arriveAt` when a place is first shown | eye |
| Rain and night: `wetGround`, `realLamps`, low camera. Never in dry sunshine | eye |
| Money or days on screen equal the voice and what lies in the hands; wages and costs already taken off | eye |
| Nothing important cut by the edge, under the caption or the badge. The camera never stands in a wall | machine: `deliver.py`; still at second 0 of every shot |

## While it renders

- Open the progress page yourself in the SAME message that starts a render over a minute, and again after a restart of the computer; check that the person really sees it. The percentage counts only what is being rendered now.
- No interim picture sheets, no music offers, no cover before the chapter is done unless asked. Full power: a lighter render did not help games.
- Never start a second build of the same scene meanwhile. Keep some 15 GB free.

## Handing over

1. `python "<skill>/scripts/deliver.py" "<copy the person opens>.mp4" --voice recording.mp3 --cover cover.png --title "..."` must end with READY.
2. The file is named after its title, without signs Windows forbids. Title and description each in their own code block in the chat, and saved as text.
3. Titles: strange deed, comma, reaction. The opening differs from the recent ones. Long videos start with `[SEASON 1 BAB 1]`, at most 100 signs.
4. Covers: grey half ALWAYS above (or left) with a red number, colourful half below (or right) with a hidden yellow number and a happy hero, **also when the story ends badly**. The hidden text cannot be guessed, short words neither. Heads clear of the numbers. A chapter's cover is called `bab<N>.jpg`.
5. A finished chapter becomes one real landscape video (every shot rendered again, no boards at the sides), always from the last revised films.

## Uploading together

- The person picks the video file (tools stop at 10 MB), you fill in the rest. Passwords, codes, payments and terms are theirs.
- YouTube: title, description, cover, tags, not made for kids, date and time; schedule directly when nothing is wrong, then report with links.
- TikTok: only when asked, drafts only, never Post. Caption = title + the fixed tags + one tag for the theme. The AI label stays off for cartoons. Saving a draft again moves it to the top of the list, and backspace deletes a whole tag at once. The page works best at 1300 px wide.
- Tell the person beforehand when a way costs a lot of their usage, and give a true figure only if you measured it.

## When the person reports a fault

1. Test exactly that fault on the file they opened before you say anything is fine.
2. Fix it and look for the same fault in the other films of the chapter.
3. Turn it into a check: a machine check if that is possible, else a line on this page. Say "a machine watches this now" only when it does; a written rule is only a written rule.
4. A rule that is only about one project goes into that project's folder, not here.
