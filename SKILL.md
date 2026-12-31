---
name: cartoon-shorts-plus
description: Makes animated vertical Shorts (1080x1920, 30 frames a second) in an inked cut-out cartoon style with real 3D sets, cars, ships, weather, acting, word-timed captions and sound, then measures motion, colour and camera against the style before anybody sees the film. The person describes a scene or a story in plain words, Claude writes it as a C++ scene, the bundled engine renders the mp4. Use for any cartoon Short, animasi kartun, video Shorts kartun, animated story, talking character, driving scene, warship or kapal perang scene, dragon or naga, fire, explosion, lightning, water, a film in the Ricks Clips kind of style, or to change, retime, check or re-render one. Also for a whole channel or series: characters, script and hook, title and description, thumbnail (gambar sampul), long landscape video of several Shorts.
---

# Cartoon Shorts Plus

You are the director, the animator and the camera. The person tells you what should happen; you write one C++ file per film and render it. They never have to read or write code, so talk to them about pictures and story, not about functions.

`SHORT` below means `python3 "<folder of this SKILL.md>/scripts/short.py"`. Keep the quotes: folders may have spaces. It works from any folder. If `python3` is not there or only answers that it was not found, use `python` or `py` instead.

## Before the first film

`SHORT check` looks for the compiler, FFmpeg and the graphics. If something is missing it prints what it is and the command that installs it. Show the person that line, let them agree, then run the check again. The first film also builds the engine once, which takes a minute or two.

## First of all: the standing rules

1. Read `reference/rules.md` completely, in every new session, before a script, a set or a render. It holds everything the person already asked for or corrected; they must never have to say it twice.
   Tick off `reference/checklist.md` while writing the shots and again on large stills before the final render.
2. If there is a folder `projects/` beside this file, look into it. If the work belongs to one of the projects there (the person names the channel, a character or an episode), read its `START_HERE.md` first and follow it. If it is a new project, use nothing from there: people, places and stories never mix.
3. A new wish or correction is written down in the same turn: general ones into `reference/rules.md`, those of one project into its folder.

## A channel, a series, a cover picture, a long video

Read `reference/channel.md` before the first script of a new project: how the folder is laid out, how the person likes hooks, sound, delivery and thumbnails, and how upright films become one landscape video.

## The way from an idea to a film

1. **Idea.** Get one sentence: who, where, what happens, how it ends. If the person gave that much, start; ask only when the story could go two very different ways. A Short needs one clear change: calm to panic, proud to embarrassed.
2. **One sheet.** Fill `one_sheet.md` (made by `SHORT new`): one line per shot with the words spoken, what we see, the word the gag lands on, the camera, who reacts. Show it in chat. Shots of 1.5 to 4 seconds. The first picture is already in the middle of the action: people decide in the first second whether they stay, so nothing may "begin" there: one main person, doing something with the body, looking into the lens, and the camera shows what is at stake on the key word. For every gag write the direction before you build it: who does what, in frames (wind up, action, overshoot, settle), who reacts and how many frames later (`reference/style_numbers.md` has the numbers). Read `reference/rhythm.md` before you fill it in: hook, when the camera leaves, how a word and its picture belong together, measured on Shorts with millions of views.
3. **Scene file.** `SHORT new walker my_film --to "<their folder>"` (on foot) or `driver` (in a car). It makes `my_film.cpp` and `my_film_timing.txt` in the person's own folder, never inside the skill. Change the copy. Read `reference/directing.md` before you write: it has the map of the street, the framing numbers and the timing of a reaction.
4. **Stills.** `SHORT stills my_film.cpp walk:0,walk:1.2,react:0.6`: a second inside a shot, `shot:second`. Then open the `sheet_stills.jpg` it names and look.
5. **Look and fix.** Go through the list under "What to look for". Name the worst thing, fix it, render the same seconds again. Expect three to six rounds. Do not show the person a picture you have not looked at yourself.
6. **Contact sheet.** `SHORT sheet my_film.cpp` shows the whole film in about 25 pictures, the first and the last frame of every shot included. This is where jumps, dead stretches and wrong order show.
7. **Preview.** `SHORT preview my_film.cpp` renders everything at half size, with sound.
8. **Measure.** `SHORT measure my_film.cpp` shows where the film is too calm, too pale or where the camera stumbles. Go to those places, look, fix the cause. `SHORT touch` finds who goes through what and who holds a thing by the wrong end, and makes `sheet_held.jpg`, a close picture of every thing in a hand: look at each, `SHORT review` packs the pictures for a second pair of eyes (below). Then go through `reference/gate.md`. Only now give the person the preview and ask for changes in their own words. Write each wish into `notes.md`, numbered, and check the whole list every time: nobody should have to say a thing twice.
9. **Film.** `SHORT film my_film.cpp` renders full size: one mp4 per shot in `out/my_film/shots/` and the joined `out/my_film/my_film.mp4`. Shots that did not change are kept, so a second run is quick.

| Command | Does |
|---|---|
| `SHORT templates` | lists the templates |
| `SHORT new <template> <name> --to <folder>` | starts a film |
| `SHORT shots <scene.cpp>` | shows every shot and its place in the film |
| `SHORT stills <scene.cpp> 0,1.5,walk:0.4` | single pictures, half size; `--full` for full size |
| `SHORT sheet <scene.cpp>` | contact sheet; `--shot react`, `--every 0.1` for a closer look; also takes a finished `.mp4` |
| `SHORT shot <scene.cpp> react` | one shot as mp4; `--half` |
| `SHORT preview <scene.cpp>` / `SHORT film <scene.cpp>` | the whole film, half or full size; `--voice voice.mp3` lays a recording under it |
| `SHORT film <scene.cpp> --only hook,roof` | render only these shots again and rebuild the film. Every film run writes `out/<name>/progress.json` (what is really being rendered, since when): a progress page must count only that, never pictures from an earlier run |
| `SHORT words <scene.cpp> --text script.txt [--voice voice.mp3]` | writes `my_film_words.txt`, the times gags and captions hang on |
| `SHORT mouth <scene.cpp> --voice voice.mp3` | writes `my_film_mouth.txt`, where the voice really sounds: mouths move only there |
| `SHORT measure <scene.cpp>` | motion per half second, colour, camera. Also takes an `.mp4` (then without the camera) |
| `SHORT sound <scene.cpp>` | the sound list against the style: gaps, silent start, doubles; loudness of the finished film |
| `SHORT tighten <voice.mp3>` | cuts the pauses of a recording to 0.1 s into a new file; `--gap 0.25` is calmer. Do it before `words` |
| `SHORT learn <folder> --to <film folder>` | measures reference films of the person; `measure` uses those numbers from then on |
| `SHORT simulate <pour, splash, flag, cape, sea, object> name.shape` | Blender works out water or cloth once, the engine draws it. Needs Blender |
| `SHORT touch <scene.cpp>` | finds people and moving things that go through something, with a picture of each . `film` runs the same look itself and refuses to render while more than 35 cm of a visible body is inside a table, floor or wall. Move the person; only what you have looked at and nobody can see goes into `<scene>_touch_ok.txt` (`shot who   # why`). It refuses in the same way when something solid cuts more than 35 cm through a thing in a hand (`shot who holds`), and when a thing taken from its place stands there again in a later shot (`shot back othershot`): build the set without it from then on. `sheet_things.jpg` shows both. It does not see a thing that was already in a hand when the shot began, nor what an earlier film took away: check those yourself |
| `SHORT plain <scene.cpp>` | finds bare sets: a big surface without a texture, a ground of one flat colour. Writes `plain/sheet_plain.jpg` with two pictures of every shot: look at it, the numbers only find the worst. `--size 1920x1080` for a lying video. `film` runs it itself and refuses to render; only what is meant to be empty goes into `<scene>_plain_ok.txt` (`shot   # why`, `shot #colour   # why`, or `all   # why`) |
| `SHORT review <scene.cpp>` | packs pictures and questions for somebody who did not build the film |
| `SHORT shelf`, `SHORT shelf add thing.h` | things kept for every film: list them, add one |
| `SHORT grade before.png after.png` | learns the person's colours from one still they changed, for every film from now on; `--to <folder>` for one film, `--off` |
| `SHORT blender <scene.cpp> 0.4` | one picture of the film drawn by Blender, to compare. Slow: never for a whole film |
| `python "<skill>/scripts/progress.py" <scene.cpp> --open` | page with percent and time left while a film renders |
| `python "<skill>/scripts/thumbnail.py" before.png after.png "50 RB" "350.000" "<title>.png"` | cover picture, `--wide` for a long video |
| `python "<skill>/scripts/deliver.py" film.mp4 --voice voice.mp3 --cover cover.png --title "..."` | last look at the finished file: narrator really there, no bare wall, cover the right way round, title not too long. Hand over only after READY |
| `SHORT compare <ours> <theirs>` | two pictures side by side, same size. `film.mp4@3.2` takes a second out of a film |

## How a scene is built

```cpp
#include "kit.h"                                                   // everything: street, cars, people, air, light
using namespace rk;
namespace {
std::shared_ptr<World> reactShot() {                                   // one function per shot, its clock starts at 0
  auto w = std::make_shared<World>("cityDay");                     // the light
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"});     // where the sun stands, then the air
  w->add(cityStreet());                                            // the set
  auto a = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"});  // what is true at the start
  a->key({.t = 0.6, .dur = 0.06, .face = "shock", .pop = 1});         // only what changes
  a->live(*w);                                                     // once, after all keys
  w->nearShadow = {{-1, 0.5, 7}, 12};                              // crisp shadows around the action
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  return w;
}
}
RK_SCENE(my_film) { return joinShots({{"react", 2.5, reactShot}}); }   // name of the file, then the shots: name, seconds, function
```

- Names of shot functions end in `Shot`. Short words like `wait` or `time` already belong to the system.
- Metres, y up, seconds. Everything is a function of the time `t`: no counters, no state from frame to frame. Frames are drawn in any order.
- Fields in `{.a = , .b = }` must stand in the order of the header. The compiler says "out of order" otherwise.
- Every `Actor` goes through `w->keep(...)`, its `node` into the world (or into the car), and gets `live(*w)` after the last key. Something that a `tick` changes is kept alive the same way or captured as a shared pointer.
- Names of faces, poses, looks, places and people: `reference/names.md`, with pictures in `reference/wardrobe.jpg`, `faces.jpg`, `poses.jpg`, `cast.jpg`. Look at the pictures when you choose.
- **The people of a story belong to its project, never to this skill.** Every project (a channel, a series) has its own folder with a subfolder `tokoh/`: `tokoh/tokoh.h` with one `dress("name", {...})` per person and one function `tokoh()` that registers them all, `DAFTAR.md` with who they are and which films they play in, and one picture of everybody. Films of the project `#include "../tokoh/tokoh.h"`. Somebody new in a story goes in there first, then into the film. Never use, copy or show people of another project, unless the person asks for it. A project may say that its main character is in every film; then that stands in its `DAFTAR.md`.
- **Customers, queues and passers-by are new people in every film.** Never fill a queue with the same handful from `tokoh.h` again and again. `#include "models/npc.h"`, then `npc(film, n)` or `npc(film, n, "girl")` (man, woman, oldman, oldwoman, boy, girl) gives the name for an actor, `npcs(film, 7)` seven at once. `film` = the number of the film, so every film has its own crowd, and the same two numbers are the same person: a customer who comes back in a later shot keeps the number. Only people with a name, a fixed job or a running joke come from `tokoh.h`; at most one or two of them may stand in a crowd. Picture of four crowds: `reference/npc.jpg`, example `films/npc.cpp`.
- **Batik with an apron and a necklace** for whoever runs a stall: `.top = "batikApron"`.
- **Everything in the picture is detailed, always, without being asked**: background, buildings, furniture, vehicles, machines, food, signs, small props, things that show for one second. The person said so for anything that is made. For each new thing, before it goes into a shot: (1) the real shape, from several parts, no single box or cylinder; (2) the parts that a real one has (handles, hinges, screws, seams, legs, cables, labels); (3) a drawn or patterned surface with wear, never one flat colour; (4) thickness, rounded edges and gloss where light falls; (5) signs of use: somebody drives it, something lies in it, it stands on something. Then a large still of that thing alone: if it still looks like a toy block, it is not finished. Far things may be simpler, but keep their outline and pattern.
- **Carried things: always `a->carry(...)`** (they never sink into the body), and **vehicles: always detailed, with glass and a driver** (`models/lorry.h`). Work such as unloading is shown step by step. See "Props and signs" in `reference/directing.md`.
- **Every surface has the texture of what it is made of.** The person wants this always: wood shows boards, grain and worn paint, old walls show bricks and mortar, roofs show tiles. Use `oldBoards(...)`, `oldBricks(...)`, `barn({...})` and `villageHouse({...})` from `kit/yard.h`, `stuff("oldBrick")`, or a pattern (`Pat::Wood`, `Planks`, `Brick`, `Cloth`, `Dirt`, `Grass`). `surf("#c8202a")` alone is only for small things.
- **No plain boxes in a background.** The person rejected a set of single-colour boxes. Draw every surface with `tex(...)`: labels with a name and a little picture, woven walls, patterned tiles, painted panels, cloth. Rows of the same product, things hanging from the ceiling, something close at the edge of the picture. Warm lamps with real shadows (`roomLight`, night about 0.45), then `w->rich = false` and a light `look.face` so faces stay white. Camera a little from the side, so the room has depth.
- **Everybody has the plain white skin of the house style**, the main character too: leave `.skin` empty. The person wants it neutral. Tell people apart by hair, hats, clothes and build. Another colour only when they ask for it.
- A new character is the empty body with other parts on: `dress("budi", {.hair = "short", .hat = "peci", .top = "batik", .pants = "long"});`, then `Actor("budi")`. Face, hair, hat, beard, glasses, top, sleeves, trousers, build and all colours can be changed, and everybody made this way can turn 360 degrees. See "dress the empty body" in `reference/directing.md`. Use this whenever the person describes somebody, instead of forcing the story onto the four ready people.
- Fire, thick smoke, explosions, lightning, poured water, cloth, sea, and light that really comes from the fire: read `reference/effects.md` first. It also says what cannot be reached.
- Functions: `reference/api.md`. Fields of a struct: the header it names, in `engine/src/`. Do not guess a field; the headers are short.
- Working examples for talk, two people, a story in fog, rain at night, a landscape, a room, a flash, a shockwave, camera moves, a car crash, headlights at night, shafts of sun: `reference/cookbook.md`, picture `reference/cookbook.jpg`. Finished films: `films/`. Ready models: `#include "models/warship.h"`, `"models/jet.h"`, `"models/dragon.h"`, `"models/lorry.h"`, see `reference/models.md`.
- Never change files in `engine/` (only `people_look.cpp`, to add a piece of clothing, hair or a hat). A new prop or a new place belongs into the scene file (or into `my_film_props.cpp` next to it: every file that starts with the film's name is built with it).

- Inside scenes: `kit/room.h` has the room, the furniture and the lamps, `roomLight` makes those lamps the real light. Recipes `lit_room` and `hall`, picture `reference/rooms.jpg`.
- What a thing is made of: `stuff("steel")`, `stuff("carPaint", "#c0201c")`, `stuff("wood")`, all names in `reference/names.md`, picture `reference/stuff.jpg`. Use it for every new prop instead of guessing gloss with `surf`. No comparison with Blender is needed.
- Time lapse, "the next morning", or a check of the light on a set: `dayCycle(*w, 12)`. Example `films/day_night.cpp`.
- Before you build a prop look on the shelf (`SHORT shelf`); after a good new one put it there. A thing the story is about starts with a photo. Both under "Props and signs" in `reference/directing.md`.

## Changing the length without touching the scene

`my_film_timing.txt`, one line per shot: `name seconds speed`.

```
walk   3.2  1      # plays on after the last key
react  1.8  1      # loses its end
fall   2.0  0.5    # slow motion
extra  0           # left out
```

The order of the lines is the order of the film. For "make it a bit longer", "swap these two", "slow this down", change this file and run `SHORT preview` again.

## Voice, captions, gags on words

Hang gags on words, not on seconds. When the recording arrives, or is spoken again, only the word times change and every gag slides along.

```cpp
Voice voice;                                                            // file scope, filled first thing in RK_SCENE
... const double grin = voice.between("the", "loves");                  // inside a shot that starts on "the": the moment of "loves"
RK_SCENE(my_film) {
  voice = voiceWords();                                                 // reads my_film_words.txt
  Film f = joinShots({{"salvo", voice.at("the"), salvoShot}, {"captain", voice.between("the", "ninety"), captainShot}, {"ship", voice.length() + 0.8 - voice.at("ninety"), shipShot}});
  f.captions = voice.captions(); return f;
}
```

- `films/warship.cpp` is a whole film built this way. `voice.at("fire", 2)` is the second time the word is said.
- **A mouth moves only while its own voice sounds.** `SHORT mouth <scene.cpp> --voice voice.mp3` measures the recording and writes `my_film_mouth.txt`; `words`, `preview` and `film` do it by themselves when they get `--voice`. With that file the engine shuts the lips in every pause and at the end of the last word, whatever `.talk` says. Run it before the first stills and again after every new recording. What you still decide: `.talk = "off"` before the narrator or somebody else goes on in the same shot, because the file knows that somebody speaks, not who. If the quote ends the shot, let `.talk` run to the end of the shot. Never guess an end such as "word + 0.4". Somebody who is only described ("he scolds him") does not move his mouth. Check with stills in a pause and 0.1 s after the last word.
- Without a recording `SHORT words` plans at 2.6 words a second. With one it spreads the words over the stretches where somebody speaks: good for captions, not exact. Listen or look at the pauses for the three or four words that carry a gag and correct their times in the file by hand; with a speech recogniser at hand, write its word times in the same form, `from to word`.
- With word times, delete the lines in `my_film_timing.txt` (they would win over the words) and cut on the first word of a phrase, so a caption never runs over a cut.
- Fit the script to the voice: cut words. Speeding a voice up by more than 3 % is heard.
- When the recording arrives, `SHORT words ... --voice` matches the pauses to the script; look through the list for a sentence spoken much faster or slower than its neighbours, there a word may sit in the wrong stretch. Sounds written as `shot:seconds` do not move with the words: check them after new word times, or write `@word*n` from the start.
- Effects step back by themselves while somebody speaks.
- `SHORT film my_film.cpp --voice voice.mp3` lays the recording under the film. Captions stand at 70 % of the height: keep faces, hands and anything important out of the band from 62 to 78 %.

## Sound

`my_film_sound.txt` next to the scene, one line per sound: `when what dB seconds`. It is mixed in by `preview` and `film`.

```
music     song.mp3  0          # loops, far under the voice by itself
0         waves     -14        # a bed: runs to the end, or for the seconds in the fourth column
@again    boom      -2         # on the word; @fire*2 = the second time
captain:0.3  pop    -8         # inside a shot, on the shot's clock
4.2       door.wav  -6         # own file next to the scene
```

Built in, made by the computer, free to use: `boom blast debris thunder magic hit thud clang pop click step ding sparkle boing creak zap swish whoosh rise steam splash jet flyby growl`, beds `waves wind rain fire breath rumble engine whine roar`. The line `auto` adds the sounds of all explosions, fires and lightning of the scene on their exact picture; put your own lines under it. A repeated one changes its pitch a little by itself.

`blast debris thunder growl fire breath` come from real recordings that ship with the skill (`engine/assets/sounds`), two or three of each in turn, with a computer-made low push under them; delete a file and the made sound steps in. `growl` is a big creature (tiger and alligator, slowed down): put it where a dragon or monster opens its mouth.

**Recordings sound better than made sounds.** Every sound file in a folder `sounds` next to the scene (or in the folder named by `SHORT_SOUNDS`) can be used by words from its name or subfolder: `metal_hit` takes `sounds/metal/hit1.wav`, next time `hit2.wav`. A recording named like a built-in sound replaces it. Good free sources with a CC0 licence: Kenney, freesound, OpenGameArt. Downloading needs the person's yes; never take sound or footage out of somebody else's video.

What the mix does by itself: voice at -16 LUFS, music 22 LU below it and about 9 dB lower still while somebody speaks, the whole film at -14 LUFS with a peak of -1 dBTP or less.

What you decide:
- One sound for every movement that is seen. 1.1 a second is the least, 2 to 3 is what the lively ones have; each sits on the exact picture. Something is already heard on the first picture. Never 4 seconds without one.
- Big hits -1 to -5, ordinary ones -6 to -10, small cloth and steps -12 to -16, beds -18 to -28.
- A build-up before the big moment (`rise`, `whine`), then `boom` and `jet` on the same picture, then nearly nothing for a moment: the quiet makes it loud.
- No sound that could be taken for a voice.

`SHORT sound my_film.cpp` lists every sound with its place and says what is missing. You cannot hear the result: say so, and ask the person to listen.

## The look

- One pen, flat figures, real 3D around them. Faces stay nearly white, shadows are blue, the sun is warm. No blur of any kind.
- Outdoor sets fill 1920x1080 from their farthest camera, and fields, trees and goods match the numbers in the voice: look at wide stills before the upright render (`reference/channel.md`, "Sets that are big enough").
- A head is 15 to 40 % of the picture wide, usually a quarter, a little above the middle. Camera at chest height (1.3 to 1.5 m), lens 66 to 75.
- The camera rests or creeps while somebody acts, then flies to the next framing in about a second. In close shots it always pushes in a little.
- Something new in the acting every few frames: first the eyes, two or three frames later the head, then the arms. A change of face hides behind a blink. Nothing stops dead.
- One light per film, one place per shot, 10 to 28 separate things in a street picture. Close things carry detail, far things stay simple and sink into the haze.
- **Seen from above the figures are solid by themselves.** Once the camera looks down on somebody by more than about 12 degrees, his head rolls to show the crown, the hat opens to its top, the hem gets round and the legs get shorter (`Fig::tip`, switched off with `ActorOpt.fromAbove = false`). Best between 30 and 60 degrees. Above 65 degrees keep hands empty (things held in front no longer line up with the arms) and people near the middle of the picture (at the edges heads stretch). Not used for people who sit in a car, lie down or fly.
- No shaking camera to fake life. One short hit (under half a second) when something really hits is the exception. Every flight speeds up once and slows down once.
- When a picture looks flat, ask "what do they do that we do not?", put it next to a reference with `SHORT compare` and name the difference in numbers before you change anything.
- Weight: a braking car dives, somebody who is startled jumps up a little and settles.

## What to look for in your pictures

1. Can a stranger tell in one second who this is about and what they feel?
2. Is something in the way: a tree, a lamp, a parking meter, the edge of the picture through a head?
3. Head big enough, not cut, with room in the direction of the look?
4. Is every seated body BEHIND the edge of its table, never in it? Does somebody who hides use pose `hide`, `hideRight` or `squat` (never a standing figure sunk into the floor), with no table leg or rail across his face? Do feet stand on the ground, hands on the wheel, does the shadow join the feet? Is each thing held by the hand on its own side, so no arm lies across the chest? `SHORT touch` lists crossed arms.
5. Does the set look flat? Then `deepLook(*w)` is missing, or a wall, floor or cloth is empty (`reference/directing.md`, Light and air).
   Is the face bright? Grey means it stands in the shade: move it, or lift `w->look.face.cast`.
6. Does the background help (depth, a street that runs away) or is it a flat wall?
7. Two pictures next to each other that look the same mean nothing happens there. Shorten or add acting.
8. Caption band free?

Numbers for all of this: `reference/style_numbers.md`. The whole list before anybody sees the film: `reference/gate.md`.

If a scene does not compile, stops or looks wrong: `reference/troubleshooting.md`.

## Learning from films the person likes

If they name a style, ask for 5 to 30 films as files in one folder, then `SHORT learn`. Copy how those films do things (how much moves, how bright, how the light falls), never their characters, stories, shots or sound.

## The person's own colours

If the person likes other colours, let them change one finished still in any photo program (colours only, no cropping), then `SHORT grade our_still.png their_version.png`. Contrast, warmth and the tint of the shadows are learned and every later film starts with them. Show one still next to theirs. Tell them it now holds for all films and how to switch it off.

## Second pair of eyes

Whoever built a scene sees what was meant, not what is there. Before the person gets the preview run `SHORT touch` and `SHORT review`. The folder `review` holds pictures, questions and the person's wishes, and nothing about how it was made.

- If you can start another agent and the person has agreed to it once (it costs extra), give it only that folder: "Read reviewer.md in <folder> and do what it says." No scene file, no explanations, no "I tried to".
- Otherwise do it yourself in a separate step: open only those pictures, answer every question in writing with the picture that proves it, and only then go back to the code.
- Fix the three worst things and run it again, twice at most. Pass on what stays unsolved.

## What to tell the person

Short sentences about the film: what happens when, what you changed, where the file is (full path). Say what you would improve next. Say honestly what still loses against the films they like. Offer the next step yourself: a second character, another weather, a longer pause before the punchline.
