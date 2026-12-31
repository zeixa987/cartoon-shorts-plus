# Effects and light with depth

How to get close to what Blender shows, without its render times. Read this before a film with fire, smoke, an explosion, lightning, water, cloth, or light that comes from something burning. Names and fields: `kit/vfx.h`.

## Light first

An effect looks pasted on when the light does not come from it. The usual mistake is a sun or a front light that is stronger than the fire: then everything is evenly bright.

1. What burns or glows is the strongest light in the picture. At night or in the dark call `lightFromFire(*w)` once, after look, sun and `breathe`: it turns the sun down to a third and lets metal and figures react to lamps. By day leave it out, the explosion adds its own flash.
2. The ground is bright next to the fire and gets darker away from it. If it is not, lower `w->look.sun.k` and `amb.k`, do not raise the lamp.
3. People have a bright side toward the fire and a dark side away from it.
4. Up to four lamps throw real shadows: `w->keyLamp` (its number in `w->lamps`) toward `w->keyAim`, further ones in `w->keys`. `fire` and `explode` set the first if nobody has, `roomLight` sets them for lamps in a room.
5. `w->bounce` 0.5 to 0.7: bright things colour what is next to them in the picture.
6. The colour of the light is orange (`#ff8c38`), not red: red light on purple ground turns pink. Ground stays brown or neutral.
7. Clouds over fire: `w->look.under = "#ff5a2a"` lights them from below.
8. What burns keeps clear yellow, orange and red by itself in every film with `fire`, `explode` or `smokeColumn`. `w->look.film = 1` gives the whole picture the strong colours of a Blender picture; then take `look.sat` down to about 1.04 and make far rock brown instead of purple.
9. Air above a fire shivers by itself, painted smoke next to a fire takes its light (`w->rich`). Nothing to do.
10. Things that are not painted cardboard: take `stuff("gold")`, `stuff("scales", "#1c8f7a")`, `stuff("rock", "", {.wet = true})` and leave the numbers alone. They were checked against Blender once, need no comparison per object, and a sunset or lava draws an edge on them by itself. Only for something not in the list set it by hand: `.rough = 0.3`, `.env = 0.1` to 0.15 (more turns colours muddy), `.relief` 0.02 on small patterns (more glitters when it moves). Then `w->look.back = {"#ff4a24", 2.4}`: a light from behind that draws a bright edge along the body, from `look.backDir`. Compare a close still with a photo.
11. Eight lamps at most. A long jet of `fire` takes four, a small fire one, `explode` one, `lightning` one.

## A crash (`kit/crash.h`)

`crash(*w, car, {.t, .at, .dir, .side, .depth, .post, .wheel, .wheelTo, .lens})` folds the end that is hit, hangs the bumper, throws glass, paint and a wheel, lets smoke climb out of the bonnet. Full example: `cookbook/car_crash.cpp`.

What makes a wreck believable, looked at frame by frame in the Ricks Clips Shorts about cars:

1. The car is one car: same colour before and after, dented paint only a little duller. It drives until the blow and is thrown back 0.2 to 0.6 m after it. Both cars get their own `crash`, the heavier one less `depth`.
2. Metal folds in two pictures, not slowly. Edges are sharp, flat faces between them. Nothing bends like cloth.
3. Something large comes loose: bumper on one end, a wheel, a panel. A few pieces pass close to the lens (`.lens`).
4. **What fell stays lying there** until the end of the shot and in every later shot of that place.
5. The camera goes in right after the blow, in one flight, and ends on what broke. The driver's face can be seen behind the glass: eyes first, then the mouth.
6. A bump in traffic: `.depth = 0.35, .side = "rear"`, no smoke. Into a tree or pole: `.depth = 1.3, .post = 0` (0 = middle of that end).
7. People are neither in the way nor hurt on screen: they duck, stare, or do not even look.

## Which effect, which way

| You want | Do | Close to Blender? |
|---|---|---|
| dragon breath, flame thrower, burning ground | `fire`, `.pool` = radius of the burning place | yes |
| camp fire, torch, burning barrel | `fire` from bottom to top, `.r0 = 0.34, .r1 = 0.08, .speed = 0.14` | yes |
| explosion | `explode` (throws glowing bits by itself), plus `kit/blast.h` and a camera kick | yes |
| thick smoke, wreck, chimney, volcano | `smokeColumn`, `glow` for fire below | yes |
| thin smoke, steam, breath, dust, trail | `Smoke(smokeLike(...))`: cheaper | yes |
| fog over the whole place | `breathe` with `"foggy"` | yes |
| a bank of fog that crawls | `smokeColumn` lying down, pale colour, `speed` 0.05 | nearly |
| sun through clouds | `Rays`, `CloudDeck` | nearly |
| lightning | `lightning`, thunder 0.3 to 2 s later | yes |
| rain, snow | `breathe` with that weather | yes |
| sparks | `Sparks`: thrown, bounce once, cool from yellow to red | yes |
| embers over a fire | `embers(*w, at, half, 200)`: born in a box, rise, whirl, go with the wind | yes |
| magic fire, ghost light, aura | `fire` with `.tint = "#4a7cff"`, `embers` of the same colour (last argument); sound `magic` | yes |
| neon, laser | shape with `.emit = 3`, a lamp of the same colour, `w->bounce` | yes |
| sea | `simulate sea` and `BakedShape`, copies next to each other | the shape yes, light inside the water no |
| water poured or splashing | `simulate pour` or `splash` | the movement yes, looks like paint, not like glass |
| flag, cape | `simulate flag` or `cape` | yes |
| anything else that Blender can move | `simulate object --blend file.blend --object name` | the movement yes |
| car crash, wreck, bump | `crash` in `kit/crash.h` | yes |
| shafts of sun through leaves or a window, glittering dust | `sunShafts` in `kit/light.h` | yes |
| headlights in the dark | `headlightBeams` in `kit/light.h` | yes |
| day that turns to night in one shot | `dayCycle(*w, seconds, 15, 20)` in `kit/day.h`: a mirror, a window, somebody who waits | yes |
| wet road, puddles, polished floor | `wetGround(*w)`, `polishedFloor(*w)` in `kit/shine.h` | yes, mirrors people, houses and lamps. Not the fire and smoke of `Volume`: give those a lamp |
| glossy metal | `w->rich = true`, `.metal`, low `.rough`, `.env` | shows the sky and the lamps, not the neighbours |
| clear glass, a mirror, a glass of water | `.opacity = 0.25`, `.env = 0.8`, or paint the reflection | no. Say so, or avoid the close-up |

## Recipes

```cpp
lightFromFire(*w);                                                                     // night: the fire is the light
fire(*w, {.from = mouth, .via = mouth + dir * 4.6, .to = hit, .r0 = 0.12, .r1 = 0.98, .pool = 2.35, .high = 1.7}, person);   // last: who the light and the shadows are for
fire(*w, {.from = {0.7, 0, 0}, .via = {0.7, 0.6, 0}, .to = {0.75, 1.35, 0}, .r0 = 0.34, .r1 = 0.08, .speed = 0.14}, person);  // camp fire
smokeColumn(*w, {1, 0, -5}, {4, 13, -7}, 0.6, 2.4, "#3a383c", "#ff6a20");
explode(*w, {1.5, 0.6, -4}, 0.2, 2.6, person);                                         // place, second, radius in metres
lightning(*w, {14, 70, -70}, {4, 0, -48}, 0.2, 0.7);                                   // from, to, second, thickness
```

- A head that turns: `Volume v{...}; v.move = [=](double t, vec3& from, vec3& via, vec3& to) { ... };` then `fire(*w, v, person)`. The jet and its lamps follow. See `films/dragon.cpp`.
- Sound: write the line `auto` into `<film>_sound.txt`. Explosions (`blast`, `debris`), fires (`fire`, `breath`), lightning (`zap`, `thunder` later, by distance) are then heard on their exact picture, also after a change of timing. `auto -4` = all of them 4 dB softer.
- `.start` = the second a jet begins (default: burning since long), `.stop` = when it is shut.
- An explosion of radius 2.6 reaches about 4 m to the side. Keep people outside, or let it cover them on purpose. Its order: flash 0 to 0.1 s, ball of fire until 0.6, red in the smoke until 1.2, smoke gone after `2.2 + 0.25 x radius` seconds. Cut or show the face at 0.3 to 0.5.
- At most six volumes at a time. Each costs time: the dragon film needs about a second per full-size picture.
- One big effect per shot.

## Movement worked out by Blender

Needs Blender (free; `SHORT check` says whether it is there). Ask before you install it. Once per shape, a few seconds up to a minute; afterwards the film renders at the usual speed.

```
SHORT simulate pour  pour.shape --seconds 2 --detail 64 --size 2
SHORT simulate flag  flag.shape --seconds 3 --size 1.6
SHORT simulate sea   sea.shape  --seconds 3 --detail 96 --size 40
```

```cpp
auto s = w->keep(std::make_shared<BakedShape>(shapeFile(__FILE__, "pour.shape"), surf("#3fa9e8", {.pattern = Pat::None, .rough = 0.12, .ink = 0, .env = 0.6})));
s->node->pos = {0, 0, 0}; w->add(s->node); w->tick([=](double t, World&) { s->show(t); });
```

- `pour` and `splash` happen in an invisible box `--size` metres wide. Water that reaches its walls stands up like a glass pane: larger `--size`, or cut before. `--detail` 48 to try, 64 to 96 for the film; twice the detail takes about eight times as long.
- `flag`: the pole is at x = 0, 1.5 times as wide as high, needs `.side = Side::Double`. `cape` hangs from its upper edge.
- `sea` fits onto itself: put copies `--size` metres apart and give all of them `s->node->geo` in the tick (`n->geo = s->node->geo`).
- The files are large (2 to 100 MB). They lie next to the scene and can be made again at any time.
- Working example of all three: `films/water.cpp`. A giant wave in a storm: `films/storm.cpp`.

## A picture drawn by Blender itself

`SHORT blender my_film.cpp 0.4 [--full]` takes the film as it is and lets Blender draw that one picture: shapes, colours, lamps, fire, smoke. Use it to compare light, or for a thumbnail. Options of the script go behind `--`: `-- --expo 0.3 --spp 64 --save my.blend`.

Not for whole films: on a computer without a strong graphics card one full-size picture takes from half a minute to about a minute plus the preparation, so 60 seconds are more than a day of rendering. The engine needs 0.2 to 1 second a picture. Say this when somebody asks for "all in Blender".

What differs there: patterns the engine paints by formula become plain, clouds in the sky are missing, shades are harder. Fire in Blender turns pink when it is too dense or with the colour transform `Khronos` or `AgX`; the script uses `Standard`.

## Check

1. Cover the fire with your hand: does the rest of the picture still tell where it is?
2. Is there anything bright that no light reaches?
3. Does the fire go from a yellow core over orange to red edges, not one yellow patch? Lower `.bright` to 0.8.
4. Look at three pictures 0.1 s apart: it must move, not flicker.

## Figures with volume

`roundPeople(w, k)` (kit/light.h), called last: one side of head, hair, clothes and hands sinks into dusk, a warm edge of light runs along it, the hair shades the forehead. Shape and white skin stay. Off by default (0), so older films do not change. Use it for all people of a film or for none. The edge is warm in the sun and moon blue under a blue light by itself; give `rim` to force a colour, for example near a fire. Checked on hats, long hair, side, back and at night. Example: `cookbook/lived_in_yard.cpp`.

## A lens: near and far go soft

`w->look.lens = 0.9; w->look.lensAt = 3.75; w->look.lensKeep = 0.75;` (blur in % of the picture height, metres from the camera that are sharp, metres round it that stay sharp). Off (0) by default. Set lensAt to the distance camera to speaker, and again when the camera moves. Works best with three layers: a leaf or post close to the lens, the people, houses behind. Tried in motion too: smooth; costs about a third more render time (4 s of film: 39 s without, 53 s with, on built-in graphics). Example with worked ground, dappled shade and tiles: `cookbook/lived_in_yard.cpp`.

## A lived-in yard and a camera that arrives (kit/yard.h, include it by hand)

- `villageHouse({.at, .turn, .wide, .wall, .foot, .roof, .shutter, .seed, .close})`: every tile a shape of its own, framed windows with shutters, curtains and flower boxes, stains, plaster off the bricks, porch with kettle, sandals, firewood, bird cage. `.close = false` further back.
- `liveGround({.at, .half, .clear})`: trodden patches, cracks, pebbles, twigs, dry leaves, grass in clumps. `clear` = {x, z, radius} where people stand.
- `leafShade(w, at, half, clear)`: spots of shade; keep the speaker in `clear`. `nearLeaves(eye, look, fov)`: give it the place where the camera STARTS, otherwise leaves hang free in the air.
- `w->camera = arriveAt(from, stop, face, seconds)` then `lensOn(*w, who)`: low from the side, past the leaves, slight lean, slow stop in front of the speaker. Roll is in radians everywhere. Use it for the first shot of a place and at turns of the story, not in every shot.
- Porches lie in shade: raise `look.amb.k` by 1.25, `side.k` by 1.6, `bounce.k` by 1.5.
- Order: things, leafShade, nearLeaves, sunShafts, deepLook, roundPeople, camera, lensOn. Working example: `cookbook/lived_in_yard.cpp`.
- The ideas (a frame and small contents for every object, focus that follows the speaker, late soft stop) were learned by reading NoCodeHack's animation-engine; the code is our own.
