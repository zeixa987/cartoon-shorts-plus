# Cartoon Shorts Plus

The engine of `cartoon-shorts` together with the working method of `ricksclips-style-shorts`. See `CREDITS.md`.

Upgraded and maintained by the YouTube channel **AKAL BIMA**.

A skill for Claude Code that makes animated vertical Shorts. You describe the scene, Claude directs it, and the C++ engine in this folder renders the video.

## Set it up

1. Click the green **Code** button on this page, then **Download ZIP**. Unzip it, rename the folder `cartoon-shorts-plus-main` to `cartoon-shorts-plus`, and put it into `~/.claude/skills/`. On Windows that is `C:\Users\<your name>\.claude\skills\`. This is always the newest version.
2. Start Claude Code in the folder where your films should go.
3. Say: "Check whether everything for cartoon shorts is installed."

It needs Python 3.9 or newer, a C++20 compiler, FFmpeg with x264, and graphics with OpenGL 4.1. The check tells you what is missing and how to get it. Blender is optional: it works out poured water, cloth and sea, or draws a single picture to compare.

## Make a film

Say what should happen, for example:

- "Make a short: Ivy waits at a bus stop in the rain, hears something, turns round and gets the shock of her life."
- "Leo drives through the city, very pleased with himself, until he sees something on the road."
- "Make the pause before her reaction longer." "Let it snow." "Closer on his face at the end."

Claude shows you pictures first, then a small preview, then the finished film: 1080 x 1920, 30 frames a second. You can hand over a voice recording and it goes under the film.

## House rules

`reference/rules.md` holds the standing rules and `reference/checklist.md` the list Claude ticks off for every film. Both are plain text: change what does not fit your own channel.

You may pass this skill on. Keep `CREDITS.md` with it: the licences ask for that.

## What is inside

| Folder | |
|---|---|
| `SKILL.md`, `reference/` | how Claude works with it; pictures of all faces, poses and people |
| `templates/`, `cookbook/`, `films/` | small and finished scenes |
| `shelf/` | things made for one film and kept for all, and your own colours if you taught them. Copy this folder over when you replace the skill by a newer one |
| `scripts/short.py` | the one command behind everything |
| `engine/` | the engine: light, people, street, cars, air, and the fonts with their licence |

## New in 1.1

- **Figures with volume:** one call, `roundPeople`, gives every person a shaded side and a warm edge of light, blue at night. The drawn look stays.
- **A lens:** things close by and far away go soft, the speaker stays sharp.
- **Lived-in places:** village houses with single tiles and things on the porch, trodden ground, leaves and their shade.
- **Camera flights:** one move through several stops, a camera that chases, one that arrives, one that gets a blow.
- **More light:** sunny days that shine, nights one can see in, shafts of sun, headlights in the dark.
- **Real wrecks:** cars that fold, lose a wheel and leave everything lying there.
- `measure` now finds single pictures that jump.

All of it is off until a film asks for it, so older films look as before. Examples: `cookbook/lived_in_yard.cpp`, `car_crash.cpp`, `night_beams.cpp`, `sun_shafts.cpp`.

## Good to know

- You need Claude Code, which is paid and has a usage limit. The films are rendered on your own computer.
- No separate graphics card is needed. On a Ryzen 5 4600G with its built-in graphics and 16 GB of memory, two films of about two minutes rendered in 14 to 16 minutes. Writing and building the scenes takes much longer.
- The voice is not included. Record it yourself or use a voice service, then hand Claude the file.
- Please tell your own stories. Not affiliated with Ricks Clips.

## Licence

MIT, see `LICENSE` and `CREDITS.md`. Built on `cartoon-shorts` by donneyx708, with much of the method from WinkLore.
