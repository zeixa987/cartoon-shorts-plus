# Numbers of the style

Measured by WinkLore on reference Shorts at 30 frames a second (MIT, see `CREDITS.md`), sorted for this engine. They describe one style: a guide, not a law. `SHORT learn <folder>` replaces the first table with numbers from films the person likes.

## What `SHORT measure` compares

| What | Wants | Where to turn in this engine |
|---|---|---|
| motion, first 3 s, per half second | 12.0 (the middle of 29 films) | bigger action, a second person who reacts, things that fly |
| motion afterwards | 4.2 (their calmest tenth) | something new every half second |
| darkest 5 % (L) | 3 to 18 | `look.lift` toward 0, lighter air (`.strength = 0.5`), something dark in front |
| middle (L) | 52 or more | `look.expo`, sun |
| brightest 5 % (L) | 88 or more | white faces, foam, clouds, lamps |
| colour, 90th percentile of chroma | 52 or more | `look.sat` 1.1 to 1.2, stronger paint |
| glowing spots, L over 90 | 2 to 5 % | shine on metal and glass (`env`), a lamp, a `Star` |

Smooth places without texture (open sea, sky, a bare wall) score low for the same amount of life. A wide picture at the end may stay under the line.

## Light

- Warm rooms: b about +16, skin about +22. Outdoors by the sea the whole picture is blue, that is right.
- Shadows lean to violet, never to grey or blue-black. Walls in lamp light do not: a purple room is orange plus blue by accident.
- A lamp has a bright core, a halo and a warm pool on the floor: `w->lamps`.
- Haze only by distance. Dark things in front, the figure in the light, a paler, cooler background.
- 6 to 10 small details in a picture, walls with joints and edges, nothing like plastic.

## Acting, in frames (30 = one second)

| What | Frames |
|---|---|
| fast action | wind up 4 to 6, the action itself 1 to 2, hold 4 to 7, settle 6 to 10 |
| gesture | eyes 1 before it, about 6 for the arm, 8 to 10 to settle |
| others react | 6 to 9 later, one after the other |
| face | changes in one frame, under a blink, and holds |
| hook | the main person changes face every 6 to 10 frames and looks into the lens |
| something new | about every 17 |
| gag on its word | 2 early or late at most |
| walk | one cycle in half a second |

## Camera

- In 8 seconds at the start 0 or 1 hard cut in the reference; this skill's own films cut more often. Both work when every cut brings a new thought.
- One move is one bell of 22 to 74 frames: speeds up, one top, slows down. From wide to close; the big move is the reveal and lands on the noun.
- Never dead for more than 13 frames: `.creep = 0.1`.
- Low camera for a threat, high to explain a place, eye height for a reaction.
