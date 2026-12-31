# Directing

## Where things are

Metres. `x` runs along the street, `y` is up, `z` runs across it. The camera looks where you point it.

**Left and right.** Looking toward +z (at the shops), +x is on the LEFT of the picture. Looking toward -z (at the square), +x is on the right. Looking toward -x (down the street), +z is on the left.

### The street, `cityStreet()`

Road surface y = 0, pavement `WALK_Y` = 0.15. One-way: all traffic runs toward +x.

| z | What |
|---|---|
| 9.7 | the sunny shop fronts (from x = -39 to 61), seen by a camera that looks toward +z |
| 5.5 to 9.7 | pavement in front of the shops. Good place for people: z = 7.2 to 8.4 |
| 4.35 | parked cars, `parked({{x, 0, 4.35, 0, "#1f4fa8", "sedan"}})` |
| 0.25 | far lane |
| -3.35 | near lane, for the hero's car |
| -5.5 to -9.7 | pavement by the square. Good place for people: z = -6.6 to -8 |
| -11 and beyond | square with lawn, trees and a railing, from x = -11 to 44 |

Cross streets at x = -44 and x = 66.

Shops from x = -12 on: books (-12 to -5), bakery (-5 to 2), socks (2 to 9), flowers (9 to 16), tools (16 to 24), records (24 to 32), tailor (32 to 39), noodles (39 to 46).

**What stands on the pavements** (keep people, cars and the camera's line of sight clear of it):

- Shop side: trees at z 6.85, x = -23, -13, -3, 7.5, 18, 28.5, 39. Lamps at z 6.1, x = -8, 23, 45. Parking meters at z 5.9, every 6.2 m: x = -11.4, -5.2, 1, 7.2, 13.4, 19.6, 25.8. Benches at z 6.5, x = 12.5, 44.5. Letter box x = 3.5, bin x = -5.6, hydrant x = 26.
- Square side: trees at z -6.85, x = -20, -8.5, 25.5, 36.5. Lamps at z -6.1, x = -26, 5.6, 32.5. Hydrant x = 3.6, bin x = 7.4 and 30, letter box x = 10.8, newspaper box x = 15.2, speed sign x = 19.5, meters x = -14.5, 13, 38.5 (all at z about -6.4). Speed camera spot, kept free: (0, 0.15, -6.15).

Free stretches: shop side x = -2.2 to 0.5 (bakery) and 9 to 12; square side x = -7 to 2.5.

### Other places

Build them in the scene from `box`, `bar`, `wall`, `mesh(...)`, `tree(...)`, and `bake()` what never moves. Three things make a place: a ground with a pattern, one row that runs to the horizon (posts, trees, houses), two or three close things. `cookbook/own_place.cpp` and `cookbook/room.cpp` show both kinds. Buildings also exist one by one: `front`, `building`, `tower` in `kit/city.h`.

## Framing

People are about 1.85 m tall with hair; the middle of the head is at 1.5 m above the ground they stand on (1.4 for gus and ivy). A head is 0.6 m wide.

Width of the picture at distance `d`: `1.125 * tan(fov / 2) * d`. With `.fov = 70` that is `0.79 * d`:

| Shot | Distance | Head in the picture |
|---|---|---|
| the place, somebody small in it | 7 m and more | under 11 % |
| whole figure with room around it, two people | 3.5 m | 22 % |
| whole figure, for walking, talk and gestures | 2.6 m | 29 % |
| cut below the knees, for a reaction | 1.9 m | 40 % |
| face, for one short beat | 1.4 m | 54 % |

- Camera height 1.3 to 1.5 m. Look at a point a little below the face (y = 1.2 to 1.35 for a standing person): then the head sits just above the middle and the captions have room.
- Stand the camera a little to the side (0.4 to 0.8 m), never exactly in front: depth shows and the wall behind runs away.
- Down the street is the deepest background: camera and person on the pavement, look along x.
- Two people: both turned toward each other and a little to us, 1.5 m apart, camera 3.3 m away. For their close shots stay on the same side of the line between them.

## People

`max` teal jacket, copper hair, glasses. `ivy` coral coat, dark bob. `gus` bald, moustache, mustard cardigan. `leo` curls, striped shirt.

### Anybody else: dress the empty body

Whoever the story needs beyond these four is the same bare body with other parts on. Name only what differs; the rest stays bare.

```cpp
dress("budi", {.face = "blush", .hair = "short", .hat = "peci", .top = "batik", .sleeves = "short", .pants = "long"});
auto a = w->keep(std::make_shared<Actor>("budi", ActorOpt{.at = P, .base = PI}));
```

- Call `dress` before the actor, in every shot function that uses the person, or once at the top of `RK_SCENE`. Fields stand in the order of `struct Outfit` in `people.h`: face, skin, hair, hairColor, hat, hatColor, hatColor2, beard, beardColor, glasses, glassesColor, top, topColor, topColor2, sleeves, pants, pantsColor, build, height.
- Every colour is `"#rrggbb"` and may be left out. The second colour is the collar, stripes, pattern or tie, on a hat the peak, band or badge.
- All faces, poses, walking, talking and driving work as with the four. All of them can turn all the way round (`.turn`), whatever they wear.
- The same person keeps the same look in the whole film: write the outfit once, in a function at the top of the file.
- **Clothes are really put on.** Never swap a costume in a cut, a flash or a cloud of dust when the change is part of the story: `actor.wear(t, "name_after")`, recipe `dressing`. Make both looks with `dress()`, same face, hair and build, only the clothes differ. It works out by itself what goes off and on (top, trousers, hat or helmet), 1.6 s for a top, 1.1 s for a hat, 0.8 s for trousers, and returns the time he is ready: set the next pose there. Stand still meanwhile, leave a third of a head of air above him, and let the voice name the piece while it goes over the head. Sunglasses: `putOnShades`.
- **Many people in one uniform**: `crowd(*w, places, uniform)` in `kit/room.h`, recipe `hall`. Eight heads are enough for forty people. Do not draw one guard and copy him: same clothes, other faces.
- **A movement looks wrong? Check the poses first.** Render a still of the pose at its start and at its end (`SHORT stills`). If one of them is wrong, left and right swapped, arms crossed, a hand in the body, no change of speed or curve will repair the movement.
- Two people side by side should differ in outline, not only in colour: another hat, hair or build.
- A hat flattens the hair under it and hides a quiff, spikes or a bun.
- `wardrobe.jpg` shows every part, `films/dress_up.cpp` uses them. Something that is not there: say so, or add one entry to `tops()`, `hairs()` or `hats()` in `engine/src/kit/people_look.cpp`, the one engine file meant to grow.

`ActorOpt.base` is where the body faces: 0 = +z, PI / 2 = +x, PI = -z, -PI / 2 = -x. Figures turn most of the way to the camera by themselves.

A key holds only what changes from second `t` on, over `dur` seconds:

| Field | Meaning |
|---|---|
| `.face`, `.pose` | from the library. `.eyes`, `.brows`, `.mouth` change one part |
| `.gaze = vec2{x, y}` | pupils: x -1 = left of the picture, 1 = right; y -1 = up, 1 = down |
| `.yaw`, `.pitch`, `.tilt`, `.lean` | head: yaw -1.5 left to 1.5 right, pitch negative = up, tilt and lean in degrees |
| `.turn` | the whole figure round its own axis, in radians: 0 front, `PI / 2` side (facing picture right), `PI` back to us, `2 * PI` once round. Standing people only: `gus` and everybody made with `dress()`. They keep the last value, also after a walk. Examples: `films/captain_turn.cpp`, `films/dress_up.cpp` |
| `.browL`, `.browR` | lift one eyebrow; -26 holds a raised one down for a moment |
| `.at = vec3{...}, .walk = 1` | walk there in `dur` seconds. `.walk = -1` walks there backwards: whoever goes ahead with a fridge, sofa or stretcher faces the load, the one behind faces the way. 1.2 m a second is a stroll, 2 a hurry. Use `.ease = "linear"`. Several walk keys right after each other in one straight line (somebody who pushes a cart or follows it) count as one walk: he keeps facing the way he goes. So does a load carried step by step, with rests under 0.4 s. A longer gap, or a bend, ends the walk: he turns to the viewer |
| `.talk = "calm"` | mouth moves until `"off"`, and with a recording only while it sounds (`SHORT mouth`): shut in pauses and after the last word. Also `happy`, `angry`, `shout`, `worried` |
| `.pop = 1` | the head jumps up and settles. For every fright |
| `.sweat`, `.shake`, `.squeeze`, `.wind` | drop at the temple, tremble, hands press the wheel, hair in the wind |
| `.gripL`, `.gripR = vec3{...}` | the hand holds a point in the world: a mug, a door handle, a railing. L = the hand on the **left of the picture**, so a camera on the other side of the street swaps them. The engine looks through the camera and swaps the hands by itself where the arms would cross; `ActorOpt{.crossArms = true}` keeps them as written. `SHORT touch` reports arms that still cross |
| `.handL`, `.handR = vec2{...}` | hand target in figure units from the neck (100 units = 0.28 m). Always painted BEHIND the head: never for a hand on the face |
| `.touchL`, `.touchR = "mouth"` | the hand goes to a place on the face and lies in front of it, whatever the head does: `mouth`, `nose`, `eyes`, `forehead`, `cheek`, `chin`, `ear`, `top`. `"off"` or the next pose, hand or grip key takes it away |
| `.into = 1` | the hands at `gripL`, `gripR` lie at the depth of that point: inside a bucket, bowl or sack |

**Somebody seen from behind who holds something (climbing a ladder, painting a wall).** `.turn = PI` plus `gripL` / `gripR`. He reaches forward, away from us, so the engine draws shoulder and arm behind the torso, and it keeps the left hand on the left: the arms never cross over his back. What is left to you:
- Ladder: feet on a rung, body in the middle between the rails (move it a few cm sideways when the camera stands beside the ladder), one hand on each rail at x = +-0.23, moving in turns.
- Free hands on the rails 1.0 to 1.25 m above the feet. Right next to the shoulder (about 1.4 m) the arm crumples; when the other hand carries a bucket, the holding hand goes up beside the head.
- Look at it close up, 0.1 s apart: forearm and hand must show beside the body, and the palm must lie on the rail.

Blinks come by themselves. As soon as you place some with `a->blink({0.5, 1.6})`, only yours happen.

People in the background take one line: `walker(*w, "gus", {-12, WALK_Y, 7.2}, {-2, WALK_Y, 7.2}, 1.0);`

### A reaction, frame by frame

30 frames a second, so 0.033 s is one frame.

| When | What | Key |
|---|---|---|
| 0.00 | the eyes find it | `.dur = 0.08, .face = "spot", .gaze = ...` |
| +0.07 | the head follows, a little too far | `.dur = 0.16, .ease = "back", .yaw = ..., .tilt = -3` |
| +0.5 | shut lids for two frames | in `blink({...})`, 0.03 before the next key |
| +0.53 | the face changes | `.dur = 0.06, .face = "shock", .pop = 1` |
| +0.6 | arms and body | `.dur = 0.16, .ease = "back", .pose = "armsUp", .lean = -5` |
| +1.6 | what is left of it | `.face = "nervous", .sweat = 1, .shake = 1` |

Give the audience half a second of nothing before the big face, and hold the last face for a second: that is where they laugh.

## Cars and drivers

`auto c = car({.col = "#d9482f"}); w->add(c->node);` The nose points to +x, the driver sits on the -z side. The driver goes into the car, not into the world: `ActorOpt{.at = c->hip, .seated = true, .armsFront = 0.12}`, `c->node->add(a->node)`, pose `drive`, then `seatDriver(*a, *c)` after the keys and before `live`. His hands follow the wheel by themselves.

Every frame, in `w->tick`: `c->put(x, 0, LANE, 0); c->spinBlur(Car::spinAt(speed)); c->steer(...)`, a bump of 4 mm so the car lives, and `nearShadow.at` goes along with it. A brake: `brakelights(1)` and a dive, `c->node->rot = quat::axis({0, 0, 1}, -0.1 * k)`.

Cameras that work: at the kerb, 5 m ahead of the car, turning with it (template `driver`, shot `pass`); through the open window at `{x + 0.40, 1.40, LANE - 1.20}` looking at `{x + 0.02, 1.06, LANE - 0.33}` (shot `window`). For the window shot set `look.hazeLen = 38` and `look.hazeFrom = look.hazeThin = 0`, so that the background turns pale and the face stays clear. Speeds: 6 slow, 9 normal, 14 too fast.

Traffic: `parked({...})` for the kerb, `trafficCar("van", "#d3d6de")` for one that you move in a tick.

## Things that happen

`Star` (`kit/fx.h`) is a flash or a glint of the sun; `pigeons` (`kit/city.h`) fly off when something scares them; blasts, dust, papers and hats that whirl away and a kicked camera are in `kit/blast.h`. Each has a recipe in the cookbook. Fire, smoke, steam and water are in `kit/vfx.h`, and `films/jet_launch.cpp` shows most of them:

| You want | Use |
|---|---|
| fire, thick smoke, explosion, lightning, light that comes from fire, poured water, cloth, sea | `reference/effects.md` first |
| jet or rocket flame | `Flame`, hung on the engine |
| trail behind a plane, steam on a deck, chimney, burning thing, breath in the cold | `Smoke(smokeLike("exhaust", path))`, also `contrail steam chimney fire breath` |
| ring of vapour round something very fast | `Vapour` |
| a closed ceiling of cloud and the hole punched into it | `CloudDeck` with `.open` = the second it bursts |
| glory behind that hole or behind a winner | `Rays` |
| speed in the open air | `WindLines` |
| one shouted word, one shock | `FocusLines`, half a second at most |
| something falls into water | `Splash` |
| grinder, crash, short circuit | `Sparks` |

When the plane stands still and the world streams past, give the smoke `.vel = {-speed, 0, 0}, .drag = 0`. Let smoke start before the shot (`.from = -2`), or the first picture is empty. One big effect at a time; the reaction of a face belongs right after it.

Cause first, then the reaction: 2 to 4 frames later for the eyes, more for people further away.

## Camera

`cameraPath({...})` takes stops. `.t` = moment of arrival, `.move` = seconds of flight, `.creep` = metres a second toward the picture afterwards, `.ease = "soft"` for flights, `.via` bends the way. Good values: a flight 0.8 to 1.2 s, in fast stories about 0.55 s on a word (`reference/rhythm.md`), creep 0.1 to 0.2, a push that makes everything one and a half times as large, roll up to 0.03.

For a camera tied to something that moves, write a function: `w->camera = [=](double t, Camera& c) { c.pos = ...; c.lookAt(...); c.fov = 70; };`

Between shots: change the size of the picture clearly (whole figure, then face) or the direction by more than 30 degrees. Two shots that are nearly the same look like a mistake.

**One push, one peak.** From wide to close in one move that speeds up, is fastest once and slows down: `cameraPath`, or `mix(from, to, smoothstep(0, seconds, t))`. Never two moves in one shot, never a jitter to make it livelier. Let the move end on the key word, with what is at stake in the picture.

**One camera, no cut.** For the hardest shot of a film (a crash, a fall, a chase) use `cameraFlight({stops})` from `kit/fly.h`: it goes through every stop without halting. Write the brief first: where it starts, what it follows, and what must be seen on which word, with its second; every such word is one stop. Three to five stops, at least 0.35 s apart. Beside something that drives: `chaseCam(path, offset)`, offset toward its nose so that it does not run out of the picture. The blow: `kicked(camera, {.at = hit, .power = 0.1})`. Afterwards `SHORT measure` must say "smooth" (a shake at the blow is fine); "jumps at" means a stop in the wrong place. Look at three pictures of the flight for poles, meters and branches that stand in the way.

A shake, only for a real blow: add `0.02 * std::sin(47 * t) * std::exp(-6 * (t - hit))` to the position after the hit.

## Light and air

| Mood | Look | Sun | Air |
|---|---|---|---|
| sunny city | `cityDay` | `{0.45, 0.85, -0.75}` | `{.place = "city"}` |
| warm low sun in the street | `taxiDay` | `{0.6, 0.55, -0.65}` | `{.place = "city", .time = "golden"}` |
| foggy morning street | `cityDay` or `dawn` | `{0.5, 0.35, -0.6}` | `{.place = "city", .time = "morning", .weather = "foggy"}` |
| rainy night | `street` | leave it | `{.place = "city", .time = "night", .weather = "rain"}` plus `w->lamps` |
| snow | `cityDay` | leave it | `{.place = "city", .weather = "snow"}` |
| country | `country` | `{0.5, 0.75, 0.55}` | `{.place = "field"}` |
| evening on the land | `golden` | `{0.7, 0.4, 0.5}` | `{.place = "field"}` |
| office, room at night | `office`, `roomNight` | leave it | `{.place = "room"}`, then `roomLight` |

- **More light.** A plain sunny shot looks flat next to the Ricks Clips ones. `brightDay(*w)` after sun and `breathe` (stronger sun, warm edge from behind, glow), `sunShafts(*w, {.at, .half, .high})` under trees, in barns, through windows. Night is deep blue and readable, never black: `brightNight(*w)` last of all, lamps and headlights glow against it (`cookbook/night_beams.cpp`, `cookbook/sun_shafts.cpp`). Not in a sad or foggy scene, and not in a shot that must match an older one.
- `w->sun(...)` is the direction toward the sun. On the street keep its z negative: then the shop fronts are lit.
- Call `breathe` after the look and the sun are set. `.strength = 1.4` is heavier, `0.6` lighter.
- `w->lamps`: at most eight, `{place, hex("#ffb45e"), strength 0.7 to 3.5, reach in metres}`. Keep one a good metre away from white things, they burn out first.
- A dark, unknown figure: thick fog (`.strength = 2.4`), the sun behind it, and dark face colours for that shot, `FaceLight& F = w->look.face; F.key = "#3a3a46"; F.shade = "#22222c"; F.body = 1; F.bodyCol = "#14141c"; F.cast = "#000000"; F.amt = 1;` as in `cookbook/foggy_morning.cpp`.
- **Lamps are lights.** Inside, at night, in a cell or a throne room call `roomLight(*w, {{lamp.light, 0.55}, ...}, aim)` after `breathe` (`kit/room.h`). Up to eight lamps throw shadows, `aim` is where the people are. Without it a lamp is only a glowing prop and every face is evenly lit, which is what makes a picture look like a render.
- **No purple by accident.** Orange lamps and a blue fill are both weak in green and add up to purple. Lamps lean to yellow (`#ffcf7a`), the fill to cyan (`#6aa0a8`). `roomLight` does that; `SHORT measure` tells you when much of the picture is purple.
- Lamp too strong: a white table or ceiling burns out first. Take `k` down before you move anything.
- **Shining ground.** The street after rain or in it: `wetGround(*w)`, while it rains `wetGround(*w, {.rain = 1})` (`kit/shine.h`). People, houses, cars and lamps are mirrored in it, sharp at the feet and smeared higher up. Use it for every rainy scene and every night in the street: it is what gives the picture depth. Heights are the road (0) and the pavement (0.15); in a place of your own say which, `.at = {0}`. Stone or wooden floors in halls and palaces: `polishedFloor(*w)`. Rugs, mats and sacks on it: `surf(..., {.soak = 0})`; grass stays dry by itself.
  To see it, bring the lens down (1.0 to 1.4 m) and leave the lower third of the picture to the ground; captions still have to be readable over it. Not in a dry story: sun and dust need a dull road. A shot with it takes about 1.7 times as long to render.
- **The set has volume.** Every world ends with `deepLook(*w)` (`kit/shine.h`), after look, `breathe`, `roomLight`, `wetGround` and `realLamps`: bricks, planks and slabs stand out, painted things have blotches and dents that catch the lamp, edges are worn bright, corners go dark, colours are full, lights warm and shade cool. It leaves the figures alone: they stay drawn as they are. 0.6 is milder. Only a film that must match an older one goes without.
  It helps a surface that has something on it; it cannot rescue an empty one. No large plain wall, floor or cloth in the picture: give each a pattern, seams, panels or folds, and something carved or metal near a lamp. For palaces, halls and old houses take `kit/ornate.h`: `wallpaper`, `marbleFloor`, `wainscot`, `cornice`, `curtains`, `richRug`, `gildedFrame`, `flutedColumn`, `candelabra` (`cookbook/palace.cpp`). For poorer places draw the same care into bamboo, planks, tin and tiles.
- **Every lamp is real.** After the last lamp is in, call `realLamps(*w)`: each of the (at most eight) lamps throws a warm pool and a real shadow, and shade leans to violet instead of grey. Hang the light clear of trees and posts: a lamp inside a trunk makes it burn white.
- `golden` has a very strong sun: fine for land, too much for white awnings.

## Props and signs

**Tools hit with their working face.** A hammer that lands on its side looks as if it were lying down. Three rules: the striking face points at what is hit at the moment of contact; swing across the picture, not toward the camera, so that handle and head both show; between blows it rests on something or hangs from the hand with the head down, never still in the air. Look at a still of the raise, the contact and the rest. The same goes for an axe, a knife, a broom, a pan. Example: `palu` and `hookShot` in the film `nama`.

**Wheels turn whenever the thing moves.** A cart, motorbike, bicycle, pram or car that slides along on standing wheels looks broken. The engine does it: make every wheel its own node with its middle at the origin and its axle along local z, then `N r = rolling(bake(r), radius, spokes); r->pos = {...}; cart->add(r);`. From then on it turns as far as the cart really travels, forward, backward and round bends; nothing to call per frame (`Car`, `Truck` and `trafficCar` have it already, so no `roll()`; `parked()` cars never move). Never put the wheel's parts straight into the body. A plain disc shows no turning: give it spokes, bolts or a valve. A wheel that spins on the spot (stand, mud) is turned by hand instead. Check two frames 0.1 s apart: the spokes must stand differently.

**A vehicle in the picture is a detailed one, and somebody drives it.** A box with a painted grey window and nobody inside was rejected: the person wants every thing in the film detailed. Glass to look through, driver on a seat with both hands on the wheel, dashboard, mirrors, wipers, grille, lamps, plate, handles, chassis under it. Ready: `models/lorry.h` (box lorry, flatbed with crane), `Car`, `Truck`. The camera stands so that the driver can be seen, and no pole stands in front of him.

**Work is shown being done.** Unloading, putting up a sign, building, repairing: show the machine or tool, who does what, and the way of the thing from its first place to its last without a jump. It may last 5 to 7 seconds; when the voice is too short, put silence into a copy of the recording and shift the times in the words file (the caption goes away by itself in a pause over 2 s). The last picture and the next shot must agree to the centimetre.

**Whoever sits, sits.** `a->sitOn(t, seat, dur, pose)`: seat = the middle of the TOP of the seat, dur 0 = sits from the start. Poses: `sit` (the usual one: thighs level, knees bent over the edge to the picture's right), `sitLeft`, `sitFront` (toward us, needs a wide seat: chair, bench), `sitChair` (leaning back). The engine puts the figure in front of the seat and stretches the shins until the feet are on the floor; inside a bus give `ActorOpt.floorY` the height of its floor. Two people talking sit toward each other: left one `sit`, right one `sitLeft`. Never use a standing pose at the height of a seat. Somebody who comes on foot stops IN FRONT of the seat (nearer to the lens by half its depth + 0.25 m, the walk there on the same line), then `sitOn` with dur 0.4; otherwise he stands inside the stool. In the still you must see: trousers on the seat, bent knees, feet on the floor, legs of the stool under him. Example: `films/wheels_and_seats.cpp`.

**Digging and scooping tools go into the material.** A shovel, spoon or ladle whose tip stops above the sand looks broken. The working end sinks in up to its shoulder, comes up loaded, and is empty after it tips over. The place where it goes in must be in the picture with nothing in front of it. Look at stills 0.1 s apart: above, in, out, tip.

**In a series, sets keep what the last film changed.** Before the first shot, list what is different after the previous film (what the cart sells, signs on cart and wall, goods on the shelves, repairs, damage) and build one set function that has all of it; use only that one, day and night. Reusing an older set brings back the old signs.

**A hand on the face is in front of the face.** Covering the mouth, holding the nose, rubbing the eyes, palm on the forehead, wiping sweat, scratching the head, a finger on the chin: always `touchL` / `touchR`, never `handL`, `handR` or a grip near the head, those are painted behind it and it looks as if he holds his neck. Both hands on the mouth: `.touchL = "mouth", .touchR = "mouth"`. `SHORT touch` reports every hand that is hidden behind its own head. Example: `films/hands.cpp`.

**Hands that wash, stir, knead or search are IN the container.** Grip points between the back wall and the front wall, at the height of the water or the goods, with `.into = 1`; the camera high enough (about 1.9 m for a bucket at hip height) to see the water. In the still: the arms come over the back rim, the hands lie in the water, the front rim hides whatever is lower. **In water a hand changes colour**: `tubWater(w, middle_of_surface, {.r, .deep, .bottom, .dips})` instead of a plain blue disc, and the grip points 8 to 10 cm BELOW the surface. Then the part under water turns blue, the water line crosses the wrist and rings run outward; a hand that stays black everywhere only floats on top. The same for a sack, a pot, a drawer, a bag, a cash tin. Example: `washShot` in `films/hands.cpp`.

**The contact is the shot.** For every verb with a hand or a tool (washes, covers, scoops, wipes, knocks, opens, pours, eats) ask: what touches what, and is that place in the picture with nothing in front of it? Take a large still at that moment. If the two do not visibly meet, the shot is not finished.

**Things are held where a person really holds them.** Not by the wrong end: a spoon by the end of its handle with the bowl away from the hand, never by the bowl. The same for everything that is carried or used: knife, hammer, axe, broom, pan and umbrella by the handle; a cup by its ear or round its side, not by the rim; a bag by its strap; a phone round its lower half with the screen toward whoever reads it; a plate, box or sign by its edges, with two hands when it is big or heavy; notes by one end of the fan.
- **Mark the handle: `return handled(prop, from, to);`** in the function that builds the prop. `SHORT touch` then says WRONG GRIP whenever it moves and no hand is on that part. A prop taken over from an older film is not trusted: open its function, check where its origin is, add the mark. (`sticker()` has its origin in the MIDDLE of the picture, so a fan, sign or spoon drawn with it is held by the middle until the child is moved.) Example: `films/grip.cpp`.
- **`SHORT touch` also makes `touch/sheet_held.jpg`: a close picture of every thing in a hand, in every shot.** Look at all of them before the final render. Two questions each: is it held where a person holds it, and can the hand be SEEN there? A hand hidden behind the thing looks like a thing floating in the air: `.into = 1` and the grip point some 5 to 10 cm nearer to the camera than the thing.
- A fan, flag or racket stands beside the head, never over the face: hand about 0.43 m to the side at 1.13 m, leaf upward and outward.
- Build the prop with its origin at the grip, so that `gripL` or `gripR` and the prop share one point and one move. Then the hand cannot end up at the wrong end or beside it.
- **Whoever walks with something in front of him: `a->carry(thing, at, handL, handR, from, to)`**, for example `a->carry(bottles, {0, 1.0, 0.22}, {-0.19, -0.04, 0.05}, {0.19, -0.04, 0.05});`. Never move the thing beside him with your own keys: with every step the engine brings the drawing nearer to the lens, up to the front foot, and the thing sinks into his chest and is gone for a moment (it happened in a finished film). `carry` moves thing and hands along. Example: `films/carry.cpp`. Look at stills 0.1 s apart.
- The hand touches the thing: no gap, and the thing does not go through the palm, the body or the face. It moves and turns together with the hand, and it does not cover the face.
- The working end points at the work: the bowl of the spoon at the pot or the mouth, the spout at the glass.
- Only when the story asks for it may somebody hold a thing wrongly. Then make it clear that it is meant: somebody notices it or laughs.
- Check every shot with something in a hand on a large still, at the moment it is taken, used and put down.

**Look on the shelf first** (`SHORT shelf`): what an earlier film needed is there, ready to use. **Put new things there afterwards.** Build every prop as its own small function in its own header, `market_cart.h` with `inline rk::N market_cart(...)`, every argument with a default, a first line that says what it is and how big. When it is good, `SHORT shelf add market_cart.h` checks it, takes its picture from four sides and keeps it for all films. So the world gets built once.

**A thing the story is about starts with a photo.** Before you build it, look at a real one (a picture the person gives, or one you look at on the web; do not download without asking). Write its size and the three features that make it recognisable into `one_sheet.md`, build those first, then `SHORT compare` a still of it with the photo. If it does not match, it does not go in. Never from memory: a sword, an instrument, a uniform, a temple from memory is a mixture of five.

Build from simple bodies with a small rounding: `box({.4, .3, .3}, {x, y, z}, surf("#c83a2e"), {.r = 0.02})`. Patterns are in metres: `surf("#9a6a42", {.pattern = Pat::Planks, .w = 1.6, .h = 0.2})`; add `.local = true` for things that move. Letters: `decal(tex(256, 128, [](Canvas& c) { ... }), width, height, place)`, fonts `ArchivoBlack-Regular`, `Anton-Regular`, `ArchivoNarrow-Bold`, `BarlowCondensed-ExtraBold`, `Arimo-Bold`. Invent names for shops and brands.

Something that moves is its own node and is not baked: keep the `N`, set `node->pos` and `node->rot` in a `tick`. Something thrown: `pos = p0 + v * t + vec3{0, -4.9 * t * t, 0}` until it lands.
