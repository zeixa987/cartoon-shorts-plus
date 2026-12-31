# Ready models

## Warship, `#include "models/warship.h"`

72 m long, bow toward +x, waterline y = 0. The ship stays at the origin and the sea streams past.

```cpp
sea(*w, 11, "#7fa6b8");                        // speed in metres a second, tint (darker = deeper sea)
auto s = w->keep(warship("207")); w->add(s->node);
s->shots = {2.0, 3.0};                         // salvos in the time you hand to show(): recoil, flash and smoke come by themselves
s->aim = [](double t, Warship& S) { S.turrets[0].node->rot = euler(0, -1.15, 0); S.turrets[0].guns->rot = euler(0, 0, 0.22); };   // optional
w->tick([=](double t, World&) { s->show(t); });    // once per frame: radar, flag, smoke, guns
```

- Turrets 0 and 1 stand forward, 2 aft (rests at `PI`). `-1.15` turns the forward guns to the +z side, `PI + 1.15` the aft one.
- `SALVOS` = 2: smoke of two salvos per barrel at a time.
- Bow foam and wake: `seaSet` in `films/warship.cpp`. Copy it into your scene.
- Smoke drifts about 10 m out of the muzzles: keep the camera out of that line, best ahead of the bow.
- People: the bridge wing floor is y = 12.45, z = 3.2, x = -0.5 to 2. The searchlight stands at x = 3.9. Add the actor's node to `s->node`, then he rides along.
- `hullAt(s, y, side)` is a point of the hull (s = 0 stern to 1 bow), `Puffs` are foam or smoke for anything, `penLine(baked, 0.07)` draws the ink line around a model of your own, `MuzzleBlast` fits any gun.
- The flag is red and white. Another one: the `cloth` texture.

## Jet, `#include "models/jet.h"`

Fighter, 10.4 m long, 7.4 m wide, nose toward +x, wheels on y = 0.

```cpp
auto j = w->keep(jet({.second = "#d8382f", .number = "07"})); w->add(j->node);      // .wheels = false in the air
auto pilot = w->keep(std::make_shared<Actor>("pilot", ActorOpt{.at = j->seat, .base = PI / 2, .h = 1.05, .seated = true})); j->body->add(pilot->node);
w->tick([=](double t, World&) { j->body->rot = euler(roll, 0, climb); j->show(t, 1); });   // 1 = full flame, 0 = engines off
```

- `j->tips` (wing tips) and `j->engines` are the places for `contrail` and `exhaust` smoke; `j->on(p)` turns such a point into the space of `j->node`.
- `films/jet_launch.cpp`: start from a deck, flight, hole in the clouds.

## Dragon, `#include "models/dragon.h"`

About 17 m high, wings 22 m wide, green with an orange belly. Crouches behind the origin (z -10 to -2) and looks down toward +z with its mouth open. One fixed pose: move the fire, the camera and the people, not the dragon.

```cpp
auto D = dragon(); w->add(D->node);
fire(*w, {.from = D->mouth, .via = D->mouth + D->breath * 4.6, .to = {2.7, 0.15, 1.6}, .r0 = 0.12, .r1 = 0.98, .pool = 2.35, .high = 1.7}, {-2.2, 0.6, 5.6});
```

- Volcanoes, lava, cracked ground, helmet, shield and sword: `films/dragon.cpp`.
- `skin(ribs, ...)` in the same header builds any animal or tube from a row of thicknesses, `horn` a claw or tooth.

## `models/npc.h`

Random customers and passers-by: `npc(film, n, kind)` and `npcs(film, count, from)`. Same numbers = same person, another film number = another crowd. Plain white skin, no yellow clothes. Picture `npc.jpg`, example `films/npc.cpp`.

## Lorries, `#include "models/lorry.h"`

A box lorry and a flatbed with a crane, about 6 m long, nose +x, the driver on the right (+z). Example: `films/lorry.cpp`.

```cpp
auto T = lorry(*w, {.name = "SUMBER JAYA", .sub = "BERAS DAN GULA", .plate = "B 9041 KL", .body = "#a8322a", .dark = "#6e1c1a", .trim = "#ffd23c", .driver = "sopir", .mate = "kernet"});
driveLorry(*w, T, [](double t) { return 9 - 3 * t; }, 0);        // middle of the lorry along x, lane z; last argument 1 = nose toward +x
T.crew[0]->key({.t = 1.4, .dur = 0.1, .face = "grin"});          // the driver
```

- `.driver`, `.mate`: names made with `dress()`. A lorry that moves always has a driver.
- `.crane = true`: flatbed. `craneArm(*w, foot, load, cargo, width, height, letGo)` holds `cargo` on slings along the path `load(t)` = `{place, turn, sway}` and lets go at `letGo`. `foot` is a place in the world: `T.post` plus the place of the lorry (nose +x).
