# Checklist for every film

Go through it twice: while writing the shots, and again on large stills before the final render. Everything must pass. The reasons are in `reference/rules.md`; the numbers and the measuring are in `reference/gate.md`.

## Script: opening
- [ ] The first picture shows the strange deed ALREADY running, no title or greeting, and a face is close to the camera before second 1
- [ ] The first or second sentence makes clear what the hero can lose (money, shop, name, friend). How the trick works comes later
- [ ] The deed looks harmful or wasteful (chopping, burying, throwing away). Gentle deeds make weak openings
- [ ] Somebody doubts the hero at once. The form varies: mocked, dared, forbidden, bet against, walked away from. Never the same form three films running
- [ ] Read the openings of the last ten films and the new one aloud. Same verb, joke or mocker three times: write it again

## Script: middle and end
- [ ] A rival does it the usual way: first seems to win, then something is odd, then pays more and more, funnier every time
- [ ] The reason is held back until the result is seen. The viewer must have time to ask "how can that be?"
- [ ] The hero has the idea, fails once and decides himself. Helpers give a clue, never the solution
- [ ] The object of the first sentence returns at the end with a new meaning; only then a short bridge to the next film
- [ ] Last line: the mocker comes to ask how, carrying something from the story
- [ ] The trick is true, looked up, with a real place where it is used, and not one another channel is already known for
- [ ] Time, money and lengths of stay add up over the series
- [ ] Work goes into the opening and the ending first, then into polishing pictures

## Showing the story
- [ ] At least two pictures show both sides at once, the hero's and the rival's: at the start and when the result differs
- [ ] The reason is SHOWN from close by, not only said: a thing cut open, the inside visible, the process moving. At least four different pictures
- [ ] The "why" is acted as a comparison by figures with faces (one tree = one pot of rice, the fruits fight for it), never a dry diagram
- [ ] The rival's face is close to the camera when proud, puzzled and beaten

## Before the shots are written
- [ ] The set looks as the last film left it: goods, signs, shelves, damage
- [ ] Named people come from the project's cast, buyers and passers-by are new (`npc`)
- [ ] There is a list of every hand and tool movement in the script: who, touches what, at which second

## Numbers and sizes match the voice
- [ ] Every number in the script is listed with the trees, plots, goods or people it needs on screen. The sum stands at the top of the set file
- [ ] A field that feeds a family for a year reaches far behind the figures; a harvest of hundreds of kilos is rows of trees to the back and the sides, never three or four
- [ ] 1000 plants = about 1000 plants, 15 ducks = 15 ducks, 10 sacks = 10 sacks. When a close shot shows a part, a far shot shows the rest
- [ ] Ground people walk on is bare; plants grow inside their plot and do not lean over the path
- [ ] The set was looked at in 1920x1080 from the farthest camera while the Short was made, not only for the long video

## Hands
- [ ] Covering the mouth or nose, rubbing eyes, slapping the forehead, wiping sweat: the hand lies IN FRONT of the face and covers the right part
- [ ] Washing, stirring, reaching into a sack, drawer or tin: the hand is INSIDE and the content is visible
- [ ] What is under water changes colour, with a water line on the arm and ripples round it
- [ ] Things are held by the handle, the hand touches it AND is seen in front of it
- [ ] Props from older films are not trusted: check their grip again and mark it with `handled()`
- [ ] Back to the camera (climbing, painting): arms do not cross over the back, shoulder joints are hidden, palms are on the ladder
- [ ] A held thing moves with the hand and does not cover the face

## Tools
- [ ] Hammer, axe and knife hit with the right side
- [ ] Shovel, spoon and ladle go into the material, come up loaded and are empty after pouring
- [ ] The point of contact is visible

## Bodies and moving things
- [ ] Walkers face forward until they stop, also while pushing or carrying: stills 0.1 s apart around every change of step
- [ ] Somebody carrying a thing before the body uses `a->carry(...)`. Whoever carries ahead walks backwards
- [ ] Seated people really sit: knees bent, feet on the floor, they stopped in front of the seat first
- [ ] Wheels turn whenever a vehicle or cart moves
- [ ] No body goes through a table, cart, wall or floor, seated people neither: body behind the edge of the table, hands on top. Every picture in `sheet_touch.jpg` was opened
- [ ] Hiding uses `hide`, `hideRight` or `squat`, never a standing figure sunk into the floor
- [ ] Animals and moving props do not enter ground, dikes, tables, fences or each other. **The render lock does not watch this**
- [ ] People indoors walk through the aisle. High things are taken while standing on a stool
- [ ] Eating and drinking are right, for tiny people in the background too: spoon into the own food, then to the mouth, the own glass
- [ ] Clothes, hats and helmets are put on or taken off in view (`wear()`)

## Sets and things
- [ ] EVERYTHING is detailed, also what is seen for one second: several parts, handles, hinges, bolts, labels, patterned surfaces. No plain one-colour box
- [ ] Vehicles: a detailed model, see-through windows, driver and passengers seated, hands on the wheel
- [ ] Work (loading, building, lifting) shows how it is done, with tools and people, and may take longer
- [ ] Buildings make sense: stairs to upper floors, see-through windows, people inside
- [ ] All shots of one place are listed: what was built stays until it is seen being removed, what is broken stays broken, what was taken away is gone from its old place
- [ ] Every world ends with `deepLook(*w)`; no large plain wall, floor or cloth

## Picture
- [ ] No face, important person or sign is cut by the edge or covered by the title, the caption or a badge
- [ ] The camera never stands in a wall: still at second 0 of every shot
- [ ] From above: 30 to 60 degrees shows solid figures. Above 65 nobody holds anything and people stand in the middle

## Voice and sound
- [ ] After `words` and `mouth` the odd places they print were listened to. A sentence cut by a pause usually means the word times slipped by one phrase
- [ ] Mouths stop with the voice, in pauses too
- [ ] No music unless the person asks. Long effects (breath, fire, wind, engine) have a length; pauses and the end are silent
- [ ] Money or days on screen equal what the voice says

## Commands before the final render
- [ ] `SHORT touch`: no HAND BEHIND HIS OWN HEAD, no WRONG GRIP, every picture of `touch/sheet_held.jpg` looked at
- [ ] Every contact was seen large: before, at and after it, 0.1 s apart
- [ ] `SHORT plain`: no surface without a texture, no bare ground, `sheet_plain.jpg` looked at; `<film>_plain_ok.txt` holds only what is meant to be empty
- [ ] `<film>_touch_ok.txt` holds only what was looked at and really cannot be seen
- [ ] `SHORT film ... --voice recording.mp3`
- [ ] What no machine watches was checked by eye: things in a hand since the start of a shot, things from earlier films, odd movement

## Before handing over
- [ ] `scripts/deliver.py` on the copy the person opens says READY: narrator there, no bare wall, cover the right way round, title short enough
- [ ] File named after its title; title and description ready to copy

## After it is online
- [ ] The next morning write down from the statistics: share of viewers who stayed instead of swiping, and average percentage watched
- [ ] After about ten films sort by the first number and find the channel's own threshold
- [ ] First number low: better opening next time. First number good but average below 90 %: better ending
