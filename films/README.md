# Finished films

Complete scenes to read and to render. Copy one into your own folder first, together with its timing file if it has one.

- `demo.cpp`: One unbroken camera move, 3 s: a driver, a speed camera, a flash, one raised eyebrow.
- `launch.cpp`: Six shots, 14 s: a show-off, his truck and a launch that blows the street away.
- `warship.cpp`: Three shots, 7 s: a salvo, a captain, the whole ship. Lengths and gags hang on words (`warship_words.txt`), sounds in `warship_sound.txt`. Copy all three files.
- `captain_turn.cpp`: One shot, 8 s, silent: the captain turns 360 degrees on deck, looks behind him, comes back startled. Shows `.turn`. Everybody made with `dress()` can do the same.
- `dress_up.cpp`: One shot per look and a group, 20 s, silent: the empty body turns without stopping while face, hair, hat, top and trousers come on one by one, then it becomes five different people. Shows `dress()`.
- `jet_launch.cpp`: Four shots, 9.6 s, with sound: a fighter leaves a deck, tears through a ring of vapour and punches a hole into the clouds, the crew loses its hats. Shows `kit/vfx.h`, `models/jet.h` and a full sound list (`jet_launch_sound.txt`).
- `wheels_and_seats.cpp`: Two shots, 5 s, silent: a cart whose wheels turn by themselves, two people who really sit. Shows `rolling()` and `sitOn()`.
- `hook.cpp`: One shot, 7.6 s, with sound, captions in Indonesian: the first seconds of a fast story, everything hung on words (`hook_words.txt`, `hook_sound.txt`). Shows `reference/rhythm.md`. Copy all three files.
- `dragon.cpp`: One shot, 2 s, silent: a dragon breathes fire on a knight between volcanoes. Shows `fire`, `smokeColumn`, light that comes from fire and lava, `models/dragon.h`.
- `effects.cpp`: One short shot each for explosion by day and by night, smoke, camp fire, lightning. Shows `reference/effects.md`.
- `water.cpp`: poured water, a flag, the sea. First make the three `.shape` files named at its top with `simulate`.
- `storm.cpp`: Two stills from a storm: the warship under a giant wave whose shape comes from Blender (folder `storm_data`, made by `storm_blender/giant_wave.py`). The sea does not move. Copy the folder too. `storm_blender/` holds hand-made Blender scenes.
- `hands.cpp`: Three shots, 6.6 s, silent: hands in front of the face, hands washing under water. Shows `touchL`, `touchR`, `.into` and `tubWater()`.
