# The gate

Go through it for the whole film before the person sees it. Each row needs something you saw or measured, not "looks fine": numbers cannot see a hand that goes through a wall, and a glance does not notice three calm seconds. A row that fails gets fixed; if you decide to leave it, tell the person. Adapted from WinkLore's 27 rows to what this engine can do.

| # | What | How you know |
|---|---|---|
| **Story** | | |
| 1 | Without sound a stranger knows within one second who and what | first still |
| 2 | The first frame is in the middle of the action | still at 0 |
| 3 | Every gag lands on its word, the picture shows what the voice says | still at `voice.at(word)` |
| 4 | Every turn, gesture and flight has a reason in the scene | one line each in the one sheet |
| 5 | The end is a point, or leads back to the first picture | first and last still side by side |
| 5a | Hook: strange deed in the first picture, first sentence over by second 3, 4 to 6 different pictures by second 6 | sheet of the first 6 s, `reference/rhythm.md` |
| **People** | | |
| 6 | Feet on the ground, hands on what they hold, nothing goes through anything | `SHORT touch`, then a full size still of each contact: it finds bodies in walls and tables, not a hand beside the cup |
| 6b | Everything in a hand is held by its handle, and the hand is seen there | `SHORT touch`: no WRONG GRIP, then every picture of `touch/sheet_held.jpg` |
| 6a | Hand on the face lies in front of it; hands that wash, stir or search are inside the container; tools go into the material | `SHORT touch` says HAND BEHIND HIS OWN HEAD, then a large still of every contact |
| 6b | Sets, signs and goods as the previous film left them | list from the last film beside the contact sheet |
| 7 | Heads not cut, not covered, room in the direction of the look | contact sheet |
| 8 | Wind up, action, settle in every big gesture | `SHORT sheet --shot x --every 0.07` |
| 9 | Others react a little later; two neighbours never look the same | same sheet |
| 10 | Nobody is a statue for more than half a second, nobody trembles without a reason | `SHORT measure` |
| **Camera** | | |
| 11 | One bell per move, no shaking, never dead | `SHORT measure` |
| 12 | Neighbouring shots differ clearly in size or direction | contact sheet |
| **Picture** | | |
| 13 | Dark, middle and bright parts as in the style, strong colour | `SHORT measure` |
| 14 | Face bright, shadow side away from the light, lamps that are seen really light and throw shadows | full size still |
| 14a | No purple by accident, hands and skin keep one colour in the whole film | `SHORT measure`, contact sheet |
| 15 | Something in front, the action, a paler background | stills |
| 16 | 6 to 10 details, no empty wall behind a face for long | stills |
| 17 | The thing the story is about is recognisable when small, and right | `SHORT compare` with a photo, before the film is built around it |
| 18 | Captions readable, nothing important in the band from 62 to 78 % | contact sheet |
| **Sound** | | |
| 19 | Every sound belongs to something visible; voice on top | `SHORT sound`, then `my_film_sound.txt` line by line. The person listens |
| 19a | Whoever turns is shaded on the other side afterwards; nobody's head sinks into a seat back or a collar | still pictures before, in and after the turn, and of everybody who sits |
| **At the end** | | |
| 20 | Every line of `notes.md` still holds | the list |
| 20a | Somebody who did not build it has judged the pictures | `SHORT review`, see SKILL.md |
| 20b | Every row of `reference/rules.md` marked "eye" was looked at | name the picture |
| 20c | The finished file itself is right | `scripts/deliver.py` says READY |
| 21 | Put next to a reference picture: what do they do better? | `SHORT compare`, said openly |

If a calm place shows up, the tempting fix is to shake the camera or zoom. The number goes up and the film gets worse. Give the person in the picture something to do.

**Every mistake becomes a check.** When the person or the reviewer finds something, fix it, then write it into `notes.md` as a rule with the way to check it. A check is never "a number is high enough" alone: name what produces the number (acting, light), or it gets cheated.
