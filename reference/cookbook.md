# Cookbook

Small scenes that work as they stand. Each one is also a file in `cookbook/`. Take the part you need into your own scene. Pictures: `reference/cookbook.jpg`, in the same order, two recipes to a row; `lit_room` and `hall` are in `reference/rooms.jpg`.

## camera_moves: Camera moves

The camera rests or creeps, then flies to the next framing in about a second. `t` is the moment it arrives, `move` how long it flies, `ease` "soft" starts and stops gently.
`via` bends the way (round a person), `roll` leans a little, `creep` is metres a second toward the picture after the arrival (minus = away).

```cpp
RK_SCENE(camera_moves) {
  Film f; f.to = 5; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city", .time = "morning"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);
  ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip"}).key({.t = 1.9, .dur = 0.08, .face = "spot"}).key({.t = 3.6, .dur = 0.1, .face = "laugh", .pose = "relaxed", .tilt = 5}); ivy->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {8, 0, 4.35, 0, "#8a1a26", "van"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = cameraPath({
      {.t = 0, .p = {3.5, 4.6, -3.5}, .look = vec3{-1, 1.6, 8}, .fov = 72},                                                       // high and wide: where are we
      {.t = 1.4, .p = {-0.2, 1.45, 4.2}, .look = vec3{-1, 1.3, 7.4}, .fov = 70, .move = 1.2, .creep = 0.15, .ease = "soft"},          // down to her
      {.t = 3.0, .p = {-2.9, 1.5, 5.6}, .look = vec3{-1, 1.35, 7.4}, .roll = 0.02, .fov = 70, .move = 0.9, .creep = 0.05, .ease = "soft", .via = vec3{-1.9, 1.45, 4.6}},  // round her
      {.t = 4.2, .p = {-1.35, 1.5, 5.75}, .look = vec3{-1, 1.42, 7.4}, .fov = 68, .move = 0.8, .creep = 0.1, .ease = "soft"}});     // close
  return f;
}
```

## flash: A flash, and everybody reacts

A flash is one full frame and four that die away. It lights the star, a short lamp and a little of the whole picture. Pigeons take off, the face follows two frames later.
`track` is a smooth value through (second, value) pairs: handy for anything that moves.

```cpp
namespace {
constexpr double FLASH = 0.8;
double flashAt(double t, double f) { static const double left[] = {1, 0.62, 0.34, 0.15, 0.05}; int n = (int)std::floor((t - f) * 30 + 1e-6); return t < f || n > 4 ? 0 : left[n]; }
double track(const std::vector<std::pair<double, double>>& k, double t) { if (t <= k.front().first) return k.front().second; for (size_t i = 1; i < k.size(); i++) if (t < k[i].first) return lerp(k[i - 1].second, k[i].second, smoothstep(k[i - 1].first, k[i].first, t)); return k.back().second; }
}  // namespace

RK_SCENE(flash) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto box = std::make_shared<SpeedCamera>(speedCamera(2.3, 0.35)); box->node->pos = {-1.5, WALK_Y, -7.0}; w->add(box->node);
  auto birds = pigeons({{0.4, WALK_Y, -7.3}, {-0.4, WALK_Y, -7.9}, {1.4, WALK_Y, -8.0}}); w->add(birds.node); auto star = std::make_shared<Star>(8, true); w->add(star->node);
  auto max = w->keep(std::make_shared<Actor>("max", ActorOpt{.at = {1.1, WALK_Y, -7.0}, .base = PI / 2 + 0.3})); w->add(max->node);
  max->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets", .yaw = 0.2}).key({.t = FLASH + 0.07, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = FLASH + 0.1, .dur = 0.14, .ease = "back", .pose = "armsUp", .lean = 6});
  max->key({.t = 1.7, .dur = 0.12, .face = "angry", .yaw = -0.5}).key({.t = 1.75, .dur = 0.16, .pose = "hipsHands", .lean = 0}); max->blink({0.4, 1.68}); max->live(*w);
  w->tick([=](double t, World& q) { double k = flashAt(t, FLASH); birds.put(t, FLASH); box->flash(k); q.flash = 0.3 * k; q.lamps.clear(); if (k > 0) q.lamps.push_back({box->node->pos + box->node->rot * (box->lens + vec3{0.8, 0, 0}), {0.9, 0.95, 1}, 7 * k, 8}); });
  w->lateTick([=](double t, World& q) { star->show(flashAt(t, FLASH), box->node->pos + box->node->rot * box->lens, 1.4, q, 0.12); });   // late = after the camera is placed
  w->nearShadow = {{0, 0.5, -7}, 12};
  w->camera = [](double t, Camera& c) { double k = track({{1.0, 0}, {1.7, 1}}, t); c.pos = mix(vec3{2.9, 1.5, -3.6}, vec3{2.35, 1.5, -4.9}, k); c.lookAt(mix(vec3{0.0, 1.5, -7}, vec3{0.95, 1.38, -7}, k)); c.fov = 70; };
  return f;
}
```

## foggy_morning: A whole little story in fog, four shots

Ivy waits, hears steps, a dark shape comes out of the fog, she panics. It is only Gus, and he waves.
The dark shape: heavier fog (`strength` 2.4), dark face colours for this shot, the sun behind him. Everybody who is not in a shot is parked 40 m away.

```cpp
namespace {
constexpr double Z = -7.4;   // the pavement by the square
struct Stage { std::shared_ptr<World> w; std::shared_ptr<Actor> ivy, gus; };

Stage stage(vec3 ivyAt, double ivyBase, vec3 gusAt, double fog = 1) {
  Stage s; s.w = std::make_shared<World>("dawn"); World& w = *s.w;
  w.sun({0.5, 0.35, -0.6}); breathe(w, {.place = "city", .time = "morning", .weather = "foggy", .strength = fog});
  w.add(cityStreet()); w.add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {-2, 0, 4.35, 0, "#8a1a26", "estate"}}));
  s.ivy = w.keep(std::make_shared<Actor>("ivy", ActorOpt{.at = ivyAt, .base = ivyBase})); w.add(s.ivy->node);
  s.gus = w.keep(std::make_shared<Actor>("gus", ActorOpt{.at = gusAt, .base = PI / 2})); w.add(s.gus->node);
  w.nearShadow = {{ivyAt.x, 0.5, Z}, 12}; return s;
}
void run(Stage& s, std::vector<Stop> cam) { s.ivy->live(*s.w); s.gus->live(*s.w); s.w->camera = cameraPath(std::move(cam)); }

std::shared_ptr<World> waitShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "tired", .pose = "holdPhone", .gaze = vec2{0, 0.6}, .pitch = 0.3});
  s.ivy->key({.t = 1.2, .dur = 0.08, .face = "suspicious", .gaze = vec2{-0.9, 0}}).key({.t = 1.28, .dur = 0.18, .ease = "back", .yaw = -0.7, .pitch = 0, .tilt = -3});
  s.ivy->blink({0.5, 1.17}); run(s, {{.t = 0, .p = {2.6, 1.4, Z - 0.7}, .look = vec3{0, 1.25, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> shapeShot() {
  Stage s = stage({40, WALK_Y, Z}, PI / 2, {-20, WALK_Y, Z}, 2.4); FaceLight& F = s.w->look.face; F.key = "#3a3a46"; F.shade = "#22222c"; F.body = 1; F.bodyCol = "#14141c"; F.cast = "#000000"; F.amt = 1; s.w->sun({-0.8, 0.5, 0.2});   // only a dark shape
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "relaxed"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{-14.6, WALK_Y, Z}, .walk = 1});
  s.w->nearShadow = {{-15, 0.5, Z}, 14}; run(s, {{.t = 0, .p = {-10.6, 1.0, Z - 0.3}, .look = vec3{-15, 1.35, Z - 0.05}, .fov = 66, .creep = 0.1}}); return s.w;
}
std::shared_ptr<World> panicShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "spot", .pose = "relaxed", .gaze = vec2{-0.7, 0}, .yaw = -0.5});
  s.ivy->key({.t = 0.45, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = 0.5, .dur = 0.16, .ease = "back", .pose = "armsUp", .lean = 5}).key({.t = 1.1, .dur = 0.08, .face = "nervousPeak", .sweat = 1, .shake = 1.4});
  s.ivy->blink({0.42}); run(s, {{.t = 0, .p = {1.75, 1.45, Z - 0.7}, .look = vec3{0, 1.3, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> reliefShot() {
  Stage s = stage({-1.0, WALK_Y, Z + 0.55}, 0.4, {-3.6, WALK_Y, Z - 0.35});
  s.gus->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed"}).key({.t = 0.001, .dur = 0.9, .ease = "linear", .at = vec3{-2.4, WALK_Y, Z - 0.35}, .walk = 1}).key({.t = 0.95, .dur = 0.16, .pose = "wave", .talk = "happy", .pop = 0.4});
  s.ivy->key({.t = 0, .dur = 0, .face = "nervousPeak", .pose = "armsUp", .yaw = 0.3, .shake = 1}).key({.t = 1.35, .dur = 0.12, .face = "relieved", .sweat = 0, .shake = 0}).key({.t = 1.42, .dur = 0.25, .pose = "slump"});
  s.ivy->blink({1.32}); run(s, {{.t = 0, .p = {1.15, 1.4, Z - 0.75}, .look = vec3{-1.6, 1.2, Z + 0.12}, .fov = 70, .creep = 0.08}}); return s.w;
}
}  // namespace

RK_SCENE(foggy_morning) { return joinShots({{"wait", 2.0, waitShot}, {"shape", 2.2, shapeShot}, {"panic", 1.8, panicShot}, {"relief", 2.6, reliefShot}}); }
```

## own_place: A place of your own, outdoors

Big ground, a path, a few trees, a fence that runs to the horizon and stones: enough for a landscape. Sizes are metres. `bake` joins everything that never moves.
Close things carry the detail, far things stay simple. Something that repeats into the distance shows the depth.

```cpp
RK_SCENE(own_place) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.7, 0.4, 0.5});
  breathe(*w, {.place = "field"});
  Mat grass = surf("#6f8a35", {.pattern = Pat::Grass}), earth = surf("#a9794a", {.pattern = Pat::Dirt}), wood = surf("#6b4d36", {.pattern = Pat::Planks}), rock = surf("#8b8f94", {.pattern = Pat::Rock});
  N set = group(); rng r(4);
  set->add(box({700, 0.4, 700}, {0, -0.2, 0}, grass)); set->add(box({2.4, 0.4, 300}, {-0.4, -0.185, -140}, earth));   // the path lies 1.5 cm higher
  for (int i = 0; i < 26; i++) { double z = 1 - i * 2.6; set->add(box({0.14, 1.15, 0.14}, {2.1, 0.57, z}, wood)); if (i) for (double y : {0.45, 0.9}) set->add(box({0.06, 0.12, 2.6}, {2.1, y, z + 1.3}, wood)); }
  for (int i = 0; i < 30; i++) { double s = 0.12 + 0.3 * r(); auto m = mesh(sphereGeo(1, 9, 6), rock, {(r() < 0.5 ? -1 : 1) * (2.6 + 9 * r()), s * 0.2, 1 - 40 * r()}); m->scl = {s * 1.4, s * 0.8, s}; m->rot = euler(0, r() * 6, 0); set->add(m); }
  w->add(bake(set));
  for (int i = 0; i < 9; i++) w->add(tree({(i % 2 ? 1 : -1) * (4.5 + 5 * r()), 0, -6.0 - 8 * i}, {.h = 5 + 2 * r(), .seed = i + 2., .detail = i < 2 ? 0.8 : 0.4}));
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.4, 0, -2.4}})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"}).key({.t = 0.001, .dur = 2, .ease = "linear", .at = vec3{-0.4, 0, -0.2}, .walk = 1});
  gus->key({.t = 2.05, .dur = 0.16, .face = "happy", .pose = "hipsHands", .pop = 0.5}); gus->live(*w);
  w->nearShadow = {{0, 0, -1}, 14}; w->farShadow = {{0, 0, -40}, 130, 420};
  w->camera = cameraPath({{.t = 0, .p = {0.5, 1.35, 3.6}, .look = vec3{-0.3, 1.45, -3}, .fov = 68, .creep = -0.1}});   // a slow pull keeps his feet and head in the picture
  return f;
}
```

## rainy_night: Night, rain and lamplight

The look "street" is a city at night. `w->lamps` are small lights with a visible pool: at most eight, warm against the blue. Rain comes from the air.
Other weather in the same place: "foggy", "snow", "windy", "hazy". Other hours: look "dawn", "golden", "dusk" with the same street.

```cpp
RK_SCENE(rainy_night) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("street");
  w->look.face.cast = "#f3dcc4";                                                                                  // he walks in the shade of the awnings: this keeps his face bright and warm
  breathe(*w, {.place = "city", .time = "night", .weather = "rain", .strength = 1.4}); w->add(cityStreet());
  for (double x : {-9., -2.8, 0.2, 9.}) w->lamps.push_back({{x, 2.7, 6.7}, hex("#ffc070"), 3.4, 9});            // over the pavement, in front of the shops
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-3.2, WALK_Y, 8.3}, .base = PI / 2})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "pockets"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{0.1, WALK_Y, 8.3}, .walk = 1});
  leo->key({.t = 1.5, .dur = 0.1, .face = "stern", .gaze = vec2{0, -0.9}}).key({.t = 1.6, .dur = 0.2, .pitch = -0.3}); leo->blink({0.8, 1.48}); leo->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {7, 0, 4.35, 0, "#8a1a26", "estate"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = [](double t, Camera& c) { double x = -3.2 + 1.1 * t; c.pos = {x + 2.1, 1.35, 6.4}; c.lookAt({x + 0.1, 1.3, 8.3}); c.fov = 72; };   // walks along with him
  return f;
}
```

## wet_street: A street after rain

The ground mirrors whoever stands on it: feet sharp, heads smeared, lamps as long warm streaks. `wetGround()` does the ground, `realLamps()` gives every lamp a pool and a shadow.
Still raining: `{.rain = 1}` and `.weather = "rain"`. A polished hall: `polishedFloor(*w)`.

```cpp
RK_SCENE(wet_street) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("street"); w->look.face.cast = "#f3dcc4";
  breathe(*w, {.place = "city", .time = "night"}); w->add(cityStreet());
  for (double x : {-9., -4.9, 0.2, 9.}) w->lamps.push_back({{x, 2.7, 6.7}, hex("#ffc070"), 3.4, 9});            // over the pavement, in front of the shops
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-1.6, WALK_Y, 6.6}, .base = PI / 2})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "stern", .pose = "pockets"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{1.2, WALK_Y, 6.6}, .walk = 1}); leo->blink({0.8, 1.9}); leo->live(*w);
  w->add(parked({{-5.5, 0, 4.35, 0, "#1f4fa8", "sedan"}, {7, 0, 4.35, 0, "#8a1a26", "estate"}})); w->nearShadow = {{0, 0.5, 6}, 14};
  wetGround(*w); realLamps(*w);                                                                                    // after the lamps are in
  w->camera = [](double t, Camera& c) { const double k = smoothstep(0, 2.8, t); c.pos = mix(vec3{0.4, 1.7, -1.2}, vec3{0.9, 1.25, 1.4}, k); c.lookAt({0, 0.95, 7}); c.fov = 62; };   // one push: speeds up, peaks once, slows down
  return f;
}
```

## dressing: Somebody changes clothes

The top comes from behind his back, goes over his head and he pops out of the collar; the helmet is set on with both hands. One call each: `wear()`.

```cpp
RK_SCENE(dressing) {
  Film f; f.to = 4;
  auto w = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"}); const double Z = -2.2; N set = group();
  set->add(roomShell({.w = 6, .d = 4.4, .h = 3.8, .wall = "#2a4a5c", .sides = false}), wallpaper({0, 0, Z + 0.012}, 6, 3.8, 0, "#24495a", "#2f6072"), wainscot({0, 0, Z + 0.01}, 6), cornice({0, 3.8, Z}, 6), curtains({0, 0.05, Z}, 2.0, 2.9), richRug({0, 0.003, 0.5}, 3.0, 1.9)); w->add(bake(set));
  // the look before and the look after: the same person, only the clothes differ
  Outfit a{.face = "big", .hair = "short", .beard = "moustache", .top = "shirt", .topColor = "#e0a030"}; dress("man", a); a.top = "dress"; a.topColor = "#4a86c0"; dress("man_dress", a);
  Outfit b{.hair = "quiff", .top = "tee"}; dress("lad", b); b.hat = "helmet"; dress("lad_helmet", b);
  auto m = w->keep(std::make_shared<Actor>("man", ActorOpt{.at = {-0.48, 0.026, 0.5}})), l = w->keep(std::make_shared<Actor>("lad", ActorOpt{.at = {0.48, 0.026, 0.5}})); w->add(m->node); w->add(l->node);
  m->key({.t = 0, .dur = 0, .face = "stern", .pose = "relaxed"}); l->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"});
  const double on = m->wear(0.25, "man_dress"), safe = l->wear(1.7, "lad_helmet");          // wear() returns the moment he is ready
  m->key({.t = on, .dur = 0.2, .face = "content", .pose = "hipsHands"}); l->key({.t = safe, .dur = 0.2, .pose = "hipsHands"}); m->blink({on - 0.15, 3.4}); l->blink({safe - 0.2}); m->live(*w); l->live(*w);
  roomLight(*w, {{{-1.0, 3.0, 2.0}, 1.2, "#ffd08a", 10}, {{1.4, 2.4, 1.6}, 0.7, "#ffc46a"}}, {0, 1, 0.5}); polishedFloor(*w); deepLook(*w);
  w->camera = [](double t, Camera& c) { c.pos = mix(vec3{0, 1.5, 3.9}, vec3{0, 1.45, 3.4}, smoothstep(0, 4, t)); c.lookAt({0, 1.22, 0.5}); c.fov = 62; };
  f.world = w; return f;
}
```

## palace: A palace hall

Patterned walls, carved gold, folded curtains, a veined floor that mirrors, real lamps. Everything comes from `kit/ornate.h`; `polishedFloor()` makes the floor shine and `deepLook()`, called last, gives the set relief, dark corners and full colours.

```cpp
RK_SCENE(palace) {
  Film f; f.to = 4.5; auto w = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"}); N set = group(); const double Z = -3.0;
  set->add(roomShell({.w = 7, .d = 6, .h = 4.0, .wall = "#1f4a38", .floor = "#c8bfae", .sides = false, .windows = {{0.5, 1.0, 2.1, 3.0}}}), wallpaper({-1.6, 0, Z + 0.012}, 4.1, 4), wallpaper({2.85, 0, Z + 0.012}, 1.4, 4), marbleFloor({0, 0.003, 1}, 7, 8), wainscot({-1.6, 0, Z + 0.01}, 4.1), wainscot({2.85, 0, Z + 0.01}, 1.4), wainscot({1.3, 0, Z + 0.01}, 1.8, 0.92), cornice({0, 4.0, Z}, 7), curtains({1.3, 0.05, Z}, 2.3, 3.2), richRug({0, 0.003, 0.5}, 3.3, 2.1), flutedColumn({-0.5, 0, Z + 0.3}, 3.55));
  set->add(gildedFrame({-1.75, 2.15, Z + 0.02}, 0.95, 1.15, tex(400, 480, [](Canvas& c) { Gradient g = c.createLinearGradient(0, 0, 0, 480); g.addColorStop(0, "#e8a860").addColorStop(0.5, "#a8506a").addColorStop(1, "#2a2a52"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 400, 480); c.fillStyle("#ffe6a8"); c.beginPath(); c.arc(270, 170, 40, 0, 7); c.fill(); c.fillStyle("#3a2a4e"); poly(c, {{0, 330}, {120, 190}, {220, 320}, {300, 240}, {400, 340}, {400, 480}, {0, 480}}); c.fill(); })));
  auto k = candelabra({0.35, 0, -1.9}); set->add(k.node); w->add(bake(set));
  auto a = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.75, 0.026, 0.4}, .base = 0.5})), b = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {0.95, 0.026, 0.2}, .base = -0.5})); w->add(a->node); w->add(b->node); a->key({.t = 0, .dur = 0, .face = "stern", .pose = "hipsHands"}); b->key({.t = 0, .dur = 0, .face = "shock", .pose = "armsUp"}); b->key({.t = 1.2, .dur = 0.12, .face = "nervous", .pose = "slump", .pop = 0.6}); a->blink({0.8, 2.6}); b->blink({1.9, 3.3}); a->live(*w); b->live(*w);
  roomLight(*w, {{k.light + vec3{0, 0, 0.35}, 0.62, "#ffc46a"}, {{-1.2, 3.1, 1.9}, 0.95, "#ffcf8a", 10}}, {0, 0.6, 0}); polishedFloor(*w); deepLook(*w); w->camera = [](double t, Camera& c) { c.pos = mix(vec3{-0.5, 1.75, 4.6}, vec3{0.35, 1.4, 2.9}, smoothstep(0, 4.0, t)); c.lookAt({0.05, 1.25, -0.4}); c.fov = 68; }; f.world = w; return f; }
```

## room: A room, and somebody at a table

The simple way, with a lamp that only colours the table; for a lamp that lights the person and throws shadows take `lit_room`. Four walls are not needed: build only what the camera sees. The look "roomNight" is blue, one warm lamp on the table makes the picture. Air "room" adds specks in the light.
`gripR` pins a hand to a point in the room, here the mug.

```cpp
RK_SCENE(room) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  Mat paint = surf("#7d8fb0"), floor = surf("#8a5a3c", {.pattern = Pat::Planks, .w = 1.8, .h = 0.16}), wood = surf("#9a6a42", {.pattern = Pat::Planks, .w = 1.6, .h = 0.2}), dark = surf("#3a2a28"), white = surf("#f2ead8"), red = surf("#d8432e");
  N set = group();
  set->add(box({9, 0.2, 9}, {0, -0.1, 0}, floor)); set->add(box({9, 0.14, 0.05}, {0, 0.07, -2.17}, white));                     // floor and skirting board
  set->add(wall(-4.5, 4.5, 0, 4.4, -2.2, {{0.75, 1.0, 2.1, 2.5}}, 0.2, paint));                                                  // back wall with a hole for the window
  for (double x : {0.75, 1.425, 2.1}) set->add(box({0.07, 1.57, 0.08}, {x, 1.75, -2.18}, white)); for (double y : {1.0, 1.75, 2.5}) set->add(box({1.42, 0.07, 0.08}, {1.425, y, -2.18}, white));
  Tex poster = tex(256, 360, [](Canvas& c) { c.fillStyle("#f0c33c"); c.fillRect(0, 0, 256, 360); c.fillStyle("#b8342f"); c.beginPath(); c.arc(128, 135, 78, 0, 2 * PI); c.fill(); c.font("Anton-Regular", 74); c.textAlign("center"); c.fillStyle("#23202c"); c.fillText("SOUP", 128, 310); });
  set->add(box({0.72, 1.0, 0.03}, {-1.35, 1.95, -2.18}, dark)); set->add(decal(poster, 0.64, 0.92, {-1.35, 1.95, -2.16}));
  set->add(box({1.9, 0.07, 0.85}, {0, 0.76, 0.35}, wood, {.r = 0.02})); for (double x : {-0.85, 0.85}) for (double z : {0.02, 0.68}) set->add(box({0.07, 0.74, 0.07}, {x, 0.37, z}, dark));
  set->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 20), red, {0.27, 0.855, 0.42}));                                                  // the mug
  set->add(mesh(cylinderGeo(0.09, 0.10, 0.03, 20), dark, {-0.62, 0.81, 0.3})); set->add(bar({-0.62, 0.8, 0.3}, {-0.62, 1.12, 0.3}, 0.025, dark, true)); set->add(mesh(coneGeo(0.17, 0.2, 24, true), surf("#ffd68a", {.emit = 0.7, .side = Side::Double}), {-0.62, 1.2, 0.3}));
  w->add(bake(set)); w->lamps = {{{-0.6, 1.3, 0.55}, hex("#ffb45e"), 0.75, 5}};
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {0, 0, -0.25}})); w->add(leo->node);                          // he stands behind the table
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed", .gripR = vec3{0.27, 0.86, 0.45}});
  leo->key({.t = 1.0, .dur = 0.08, .face = "spot", .gaze = vec2{0.95, -0.3}}).key({.t = 1.08, .dur = 0.16, .ease = "back", .yaw = 0.6, .tilt = -4}).key({.t = 1.9, .dur = 0.1, .face = "nervous", .shake = 1});
  leo->blink({0.5, 0.97, 1.88}); leo->live(*w); w->nearShadow = {{0, 0.5, 0}, 10};
  w->camera = cameraPath({{.t = 0, .p = {0.25, 1.5, 2.75}, .look = vec3{0, 1.28, 0}, .fov = 64, .creep = 0.14}});
  return f;
}
```

## lit_room: A room lit by its own lamps

Use this for every inside scene. The pieces (`roomShell`, `table`, `chair`, `bookcase`, `door`, `rug`, `picture`, `column`, `tableLamp`, `hangingLamp`, `wallTorch`) are in `kit/room.h`. `roomLight` makes the lamps the light of the room: warm pools, a bright and a dark side on the person that change as he walks past, shadows on wall and floor. `.cast = true` on the actor is what gives him a shadow from a lamp. Picture: `reference/rooms.jpg`.

```cpp
RK_SCENE(lit_room) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  N set = group(); set->add(roomShell({.windows = {{0.9, 1.1, 2.3, 2.6}}})); set->add(table({0, 0, 0.35}), bookcase({-2.6, 0, -3.35}), rug({0, 0, 0.6}), chair({1.8, 0, -0.6}, -0.6), door({-1.0, 0, -3.38}));
  auto lamp = tableLamp({-0.62, 0.78, 0.3}); auto top = hangingLamp({1.3, 3.6, -1.2}, 1.0); set->add(lamp.node, top.node); set->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 20), surf("#d8432e"), {0.27, 0.84, 0.42}));
  w->add(bake(set)); roomLight(*w, {{lamp.light, 0.55}, {top.light, 0.9}}, {0, 1, -0.6});
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-1.6, 0, -0.45}, .cast = true})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed"}).key({.t = 0.1, .dur = 2.6, .at = vec3{1.4, 0, -0.45}, .walk = 1}); leo->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.25, 1.5, 3.3}, .look = vec3{0, 1.3, 0}, .fov = 68, .creep = 0.14}}); return f;
}
```

## hall: Forty guards who are not clones

`crowd` puts eight different heads (hair, beard, glasses, build, height) under one uniform. `key` hands the same change to all of them, each a little later. The lantern comes from the shelf. Picture: `reference/rooms.jpg`.

```cpp
RK_SCENE(hall) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  N set = group(); set->add(roomShell({.w = 10, .d = 16, .h = 4.6, .wall = "#7a4a3a", .floor = "#8a7a68", .ground = Pat::Paving, .sides = false}), rug({0, 0, -1}, 1.9, 12)); std::vector<RoomLamp> lamps;
  for (int s : {-1, 1}) for (double z : {-5.5, -2.5, 0.5}) set->add(column({s * 2.75, 0, z}, 4.6));
  for (double z : {-5.0, -2.0, 1.0}) { N l = lantern("#e8a03a"); l->pos = {0, 4.3, z}; set->add(l); lamps.push_back({{0, 3.45, z}, 1.5, "#ffcf7a", 9}); }   // the light hangs under the lantern
  w->add(bake(set)); roomLight(*w, lamps, {0, 0, -2.5});
  std::vector<vec3> spots; for (int s : {-1, 1}) for (int row = 0; row < 10; row++) for (int k = 0; k < 2; k++) spots.push_back({s * (1.35 + k * 0.75), 0, -6.6 + row * 0.95 + k * 0.4});
  Crowd c = crowd(*w, spots, {.hat = "captain", .hatColor = "#22407a", .hatColor2 = "#e0ac3e", .top = "jacket", .topColor = "#2f5a9a", .topColor2 = "#e0ac3e", .sleeves = "long", .pants = "long", .pantsColor = "#22304a"});
  c.key({.t = 1.0, .dur = 0.1, .face = "shock", .pop = 1}, 0.5); c.live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.35, 1.9, 4.6}, .look = vec3{0, 1.45, -4}, .fov = 68, .creep = 0.25}}); return f;
}
```

## shockwave: A shockwave that everybody feels

`Shockwave` races over the ground, `Debris` whirls away when the front gets there, `Kick` shoves the camera. `reaches(place)` tells when the front is at somebody: that is when the reaction starts.
The same parts (and dust for wheels, streaks for a fast car) are in `kit/blast.h`.

```cpp
RK_SCENE(shockwave) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  const vec3 home{-1.0, WALK_Y, 7.6}, lens{-0.5, 1.45, 3.9};
  auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {9, 0, 1.0}, .start = 0.7})); w->add(wave->node);
  auto bits = w->keep(std::make_shared<Debris>(DebrisOpt{.at = {0, 0, 5}, .half = {8, 4}, .lens = lens}, *wave)); w->add(bits->node);
  const double hit = wave->reaches(home); const Kick kick{.at = wave->reaches(lens), .power = 0.1};
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = home, .base = PI})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets"}).key({.t = hit - 0.12, .dur = 0.08, .face = "spot", .gaze = vec2{-0.9, 0}});   // -0.9: +x is on the left here
  gus->key({.t = hit, .dur = 0.06, .face = "wince", .pop = 1}).key({.t = hit, .dur = 0.12, .ease = "back", .pose = "armsUp", .tilt = 9, .lean = 16, .wind = 1});
  gus->key({.t = hit + 0.8, .dur = 0.2, .pose = "slump", .tilt = 0, .lean = 0, .wind = 0}).key({.t = hit + 0.85, .dur = 0.08, .face = "notice"}); gus->live(*w);
  w->lateTick([=](double t, World& q) { wave->show(t, q); bits->show(t, q); }); w->nearShadow = {{-1, 0.5, 6.5}, 14};
  w->camera = [=](double t, Camera& c) { c.pos = lens + kick(t); c.lookAt({-0.95, 1.25, 7.6}, kick.roll(t)); c.fov = 70; };
  return f;
}
```

## talk: Somebody tells us something

`talk` moves the mouth, about eight shapes a second. Small head moves every half second keep the figure alive, the camera pushes in slowly and evenly (`creep`).
The caption changes with the voice: one or two words, seconds of the film.

```cpp
RK_SCENE(talk) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);   // base = PI: she faces the road, and us
  ivy->key({.t = 0, .dur = 0, .face = "talk", .pose = "relaxed", .talk = "calm"});
  ivy->key({.t = 0.4, .dur = 0.16, .yaw = 0.2, .tilt = 4}).key({.t = 0.9, .dur = 0.14, .pose = "point", .yaw = 0.35, .tilt = -2});
  ivy->key({.t = 1.6, .dur = 0.16, .pose = "handOnHip", .yaw = -0.1, .tilt = 3});
  ivy->key({.t = 2.2, .dur = 0.08, .face = "smug", .talk = "off"});                                 // done talking: a look that says it all
  ivy->blink({0.7, 2.18}); ivy->live(*w);
  w->nearShadow = {{-1, 0.5, 7}, 12};
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  f.captions = {{"I", 0, 0.2}, {"found", 0.2, 0.45}, {"the best", 0.45, 0.9}, {"bakery", 0.9, 1.35}, {"in town.", 1.35, 2.2}};
  return f;
}
```

## two_people: Two people, three shots

Each shot is its own world with its own clock. A shared function builds the place and both people, so nothing jumps at a cut.
Lengths and speeds stand in two_people_timing.txt. Whoever listens keeps acting: a blink, a glance, an eyebrow.

```cpp
namespace {
struct Stage { std::shared_ptr<World> w; std::shared_ptr<Actor> max, gus; };
/** The pavement in front of a bakery with both of them. Looking toward +z, +x is on the left of the picture. Keys are added per shot. */
Stage stage() {
  Stage s; s.w = std::make_shared<World>("taxiDay"); World& w = *s.w; w.sun({0.6, 0.55, -0.65});
  breathe(w, {.place = "city", .time = "golden"}); w.add(cityStreet());
  s.max = w.keep(std::make_shared<Actor>("max", ActorOpt{.at = {-1.75, WALK_Y, 7.3}, .base = PI - 0.9}));   // turned toward each other and a little toward us
  s.gus = w.keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.25, WALK_Y, 7.3}, .base = PI + 0.9}));
  w.add(s.max->node); w.add(s.gus->node); w.nearShadow = {{-1, 0.5, 7}, 12}; return s;
}
void run(Stage& s, std::vector<Stop> camera) { s.max->live(*s.w); s.gus->live(*s.w); s.w->camera = cameraPath(std::move(camera)); }

std::shared_ptr<World> bothShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "happy", .pose = "wave", .yaw = -0.6, .talk = "happy"}).key({.t = 1.0, .dur = 0.16, .pose = "relaxed"});
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "pockets", .yaw = 0.6}).key({.t = 1.2, .dur = 0.14, .face = "suspicious", .tilt = 5});
  run(s, {{.t = 0, .p = {-0.8, 1.4, 4.0}, .look = vec3{-1, 1.2, 7.3}, .fov = 68, .creep = 0.15}}); return s.w;
}
std::shared_ptr<World> maxCloseShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "grin", .pose = "relaxed", .yaw = -0.45}).key({.t = 0.5, .dur = 0.16, .pose = "shrug", .tilt = -5});
  s.gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "pockets", .yaw = 0.6}); s.max->blink({0.35});
  run(s, {{.t = 0, .p = {-1.0, 1.5, 5.5}, .look = vec3{-1.62, 1.42, 7.3}, .fov = 66, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> gusCloseShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "grin", .pose = "shrug", .yaw = -0.45});
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "pockets", .yaw = 0.5}).key({.t = 0.7, .dur = 0.1, .ease = "back", .face = "surprised", .pop = 0.6}); s.gus->blink({0.66});
  run(s, {{.t = 0, .p = {-0.9, 1.45, 5.5}, .look = vec3{-0.32, 1.3, 7.3}, .fov = 66, .creep = 0.12}}); return s.w;
}
}  // namespace

RK_SCENE(two_people) { return joinShots({{"both", 1.8, bothShot}, {"max", 1.3, maxCloseShot}, {"gus", 1.5, gusCloseShot}}); }
```

## car_crash: A crash you believe

`crash` folds the end that is hit, hangs the bumper, throws the wheel, glass and paint, some of it past the lens, and leaves it all lying there. You move the car: fast until the blow, then a short shove back.
The camera is one flight without a cut (`cameraFlight`): almost still while the car comes, then down to what is left. `kicked` adds the blow.

```cpp
RK_SCENE(car_crash) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city", .time = "morning"}); brightDay(*w); w->add(cityStreet());
  const double T = 1.2; const vec3 lens{0.5, 1.6, 5.2};
  auto red = w->keep(car({.type = "sedan", .col = "#c8202c"})); w->add(red->node); auto van = w->keep(car({.type = "van", .col = "#e8e4d8"})); w->add(van->node);
  w->tick([=](double t, World&) { const double q = std::max(0.0, t - T), back = 1 - std::exp(-7 * q); red->put(t < T ? -2.45 - 15 * (T - t) : -2.45 - 0.35 * back, 0, 1.6, 0.10 * back); red->brakelights(t > T - 0.25); van->put(2.5 + 0.55 * back, 0, 1.6, PI + 0.07 * back); });
  crash(*w, red, {.t = T, .at = {0, 0.65, 1.6}, .dir = {0.1, 0, 1}, .depth = 0.8, .wheel = 0, .wheelTo = {-0.6, 0, 3.3}, .lens = lens});
  crash(*w, van, {.t = T, .at = {0, 0.65, 1.6}, .dir = {0.1, 0, 1}, .depth = 0.35, .bits = 40, .smoke = 0, .dust = 0, .seed = 2});
  w->nearShadow = {{0, 0.5, 2.5}, 13};
  w->camera = kicked(cameraFlight({{.t = 0, .p = {0.5, 1.75, 5.5}, .look = vec3{-1.2, 0.9, 1.6}, .fov = 74}, {.t = T, .p = {0.5, 1.65, 5.3}, .look = vec3{-0.3, 0.8, 1.6}, .fov = 74}, {.t = 2.1, .p = {1.5, 1.15, 4.7}, .look = vec3{-1.2, 0.75, 1.5}, .roll = 0.03, .fov = 60}, {.t = 4, .p = {1.1, 1.05, 4.4}, .look = vec3{-1.5, 0.8, 1.5}, .fov = 58}}), {.at = T, .power = 0.10});
  return f;
}
```

## night_beams: Headlights in the dark, camera on the car

`brightNight` keeps the night blue and readable. `headlightBeams` makes the light of a car visible in the air and puts it on the road. `chaseCam` hangs behind something that moves and lags a little, so a start and a bend are felt.

```cpp
RK_SCENE(night_beams) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("street"); breathe(*w, {.place = "city", .time = "night"}); w->add(cityStreet());
  for (double x : {-8.0, 6.0, 20.0}) w->lamps.push_back({{x, 4.6, 6.0}, hex("#ffcf7a"), 1.6, 12}); wetGround(*w); realLamps(*w);
  auto c = w->keep(car({.type = "sedan", .col = "#2f8f4e"})); w->add(c->node); auto at = [](double t) { return vec3{-9 + 1.1 * t * t, 0, 1.6}; };
  w->tick([=](double t, World&) { const vec3 p = at(t); c->put(p.x, 0, p.z, 0); w->nearShadow = {p, 14}; }); headlightBeams(*w, c, 1.2, 0.5);
  deepLook(*w); brightNight(*w); w->camera = chaseCam(at, {8.4, 1.15, 3.6}, {1.9, 0.75, 0}, 60);
  return f;
}
```

## sun_shafts: Sun that falls in shafts

`sunShafts` after `brightDay`: light you can see, with dust that glitters in it. Under a tree, in a barn, through a window. Put the person where a shaft lands.

```cpp
RK_SCENE(sun_shafts) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.6, 0.62, 0.3}); breathe(*w, {.place = "field"}); brightDay(*w);
  w->add(box({60, 0.4, 60}, {0, -0.2, -20}, surf("#5f8636", {.pattern = Pat::Grass}))); const Mat bark = surf("#7a5636", {.pattern = Pat::Wood});
  w->add(mesh(cylinderGeo(0.42, 0.62, 5.2, 20), bark, {-1.7, 2.6, -1.2})); rng r(3); std::vector<Put> l; for (int i = 0; i < 260; i++) { const double a = r() * 6.28, q = std::sqrt(r()); l.push_back({{-1.7 + 3.9 * q * std::cos(a), 5.4 + 1.5 * r() - 0.8 * q, -1.2 + 2.6 * q * std::sin(a)}, 0.5 + 0.5 * r(), a, 0, hex(i % 3 ? "#4f9a34" : "#8ac840")}); } w->add(many(icoGeo(0.55, 1), surf("#ffffff"), l));
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {0.4, 0, 0.6}})); w->add(ivy->node); ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip"}).key({.t = 1.6, .dur = 0.25, .gaze = vec2{-0.5, -0.8}}); ivy->live(*w);
  sunShafts(*w, {.at = {0, 0, 0.2}, .half = {3.0, 1.2}, .high = 5}); w->nearShadow = {{0, 1, 0}, 12};
  w->camera = cameraFlight({{.t = 0, .p = {1.8, 1.0, 6.2}, .look = vec3{-0.3, 1.9, 0}, .fov = 60}, {.t = 2, .p = {0.9, 1.2, 5.0}, .look = vec3{0, 1.6, 0}, .fov = 58}, {.t = 4, .p = {0.1, 1.4, 3.9}, .look = vec3{0.3, 1.35, 0.4}, .fov = 55}});
  return f;
}
```

## lived_in_yard: A village yard, a soft background, a camera that arrives

Houses with real tiles, trodden ground, shade of leaves, people with volume (`roundPeople`), and a lens that stays on the speaker (`lensOn`). Needs `#include "kit/yard.h"` after `kit.h`. Order matters: things, `leafShade`, `nearLeaves`, `sunShafts`, `deepLook`, `roundPeople`, camera, `lensOn`.

```cpp
RK_SCENE(lived_in_yard) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.45, 0.85, 0.6}); breathe(*w, {.place = "field", .time = "morning"}); w->look.sun.k *= 0.8;
  w->look.amb.k *= 1.2; w->look.side.k *= 1.4; w->look.bloom *= 0.5;                             // porches lie in shade
  w->add(box({30, 0.05, 26}, {0, -0.03, -3}, surf("#b08a5a", {.pattern = Pat::Dirt}))); w->add(villageHouse({.at = {-3.6, 0, -6.4}, .seed = 2})); w->add(villageHouse({.at = {4.7, 0, -7.0}, .wide = 6.4, .wall = "#e0b060", .foot = "#8a4a2c", .roof = "#a8482c", .shutter = "#3a7a4a", .seed = 5}));
  w->add(liveGround({.at = {0, 0, 0.6}, .half = {6.5, 3.6}, .clear = {{-0.1, 0.7, 0.8}, {0.4, 2.4, 0.8}}}));
  auto a = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-0.1, 0, 0.6}})); w->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "grin", .pose = "relaxed"}).key({.t = 1.0, .dur = 0.3, .ease = "back", .pose = "wave"}); a->live(*w);
  const vec3 from{-2.3, 0.75, 6.4}, stop{0.1, 1.35, 4.35}, face{0, 1.2, 0.6};
  leafShade(*w, {0, 0, 0.4}, {5, 3.4}, {{-0.1, 0.8, 0.9}}); w->add(nearLeaves(from, mix(face, stop, 0.12), 66, 0, 2)); sunShafts(*w, {.at = {-1.2, 0, -1.6}, .half = {2.6, 0.8}, .high = 5, .count = 7, .k = 0.4, .dust = 60});
  w->nearShadow = {{0, 0.5, 0.5}, 9}; deepLook(*w, 0.75); roundPeople(*w);
  w->camera = arriveAt(from, stop, face, 1.7); lensOn(*w, [=](double) { return face; });
  return f;
}
```

## old_barn: Walls with age

A barn of worn boards and one of old bricks. `barn({.brick = true})` for the second; `oldBoards(colour)` and `oldBricks(colour)` go on any wall, door or fence. No big surface in a film is one flat colour: `SHORT plain` looks for them.

```cpp
// Surfaces with age: a barn of worn boards and one of old bricks (kit/yard.h: barn, oldBoards, oldBricks). No wall, roof or door is one flat colour.
#include "kit.h"
#include "kit/yard.h"
using namespace rk; using W = std::shared_ptr<World>;
namespace { W farm(bool brick) {
  auto w = std::make_shared<World>("golden"); w->sun({0.5, 0.8, 0.75}); breathe(*w, {.place = "field", .time = "morning"}); w->look.sun.k *= 0.85; w->look.amb.k *= 1.15; w->look.bloom *= 0.5;
  w->add(box({60, 0.05, 40}, {0, -0.03, -6}, surf("#6f8a3a", {.pattern = Pat::Grass}))); w->add(barn({.at = {-1.0, 0, -7.6}, .turn = 0.5, .brick = brick, .seed = brick ? 4 : 1}));
  { std::vector<Put> l; rng r(4); for (int i = 0; i < 2600; i++) { const double x = 60 * (r() - 0.5), z = -24 + 20 * r(); l.push_back({{x, 0, z}, 0.25 + 0.35 * r(), r() * 6.28, 0, hex(i % 3 ? "#6f8f34" : "#a8a044")}); } static const Geo b = gridGeo(2, 4, [](double u, double v) { return vec3{(u - 0.5) * 0.3 * (1 - v * v), v, 0.4 * v * v}; }, true); w->add(many(b, surf("#ffffff", {.pattern = Pat::Siding, .w = 0.05, .h = 0.05, .side = Side::Double, .local = true}), l)); }
  for (auto& q : {tree({-8.5, 0, -8}, {.h = 6.2, .seed = 3}), tree({8.2, 0, -9.5}, {.h = 7, .seed = 8}), tree({11.5, 0, -15}, {.h = 6.5, .seed = 5}), tree({-13, 0, -16}, {.h = 7.5, .seed = 9})}) w->add(q);
  { rng r(9); const Mat f = oldBoards("#cbbfa6", 0.13); for (int e : {-1, 1}) for (int i = 0; i < 6; i++) { const double x = e * (5.2 + 1.7 * i), z = -4.4; w->add(box({0.13, 1.25, 0.13}, {x, 0.6, z}, f, {.rot = {0, 0, 0.05 * (r() - 0.5)}, .r = 0.02})); for (double y : {0.45, 0.95}) w->add(box({1.75, 0.12, 0.04}, {x + 0.85, y, z + 0.08}, surf("#b8a88c", {.pattern = Pat::Wood, .w = 0.4, .grime = 0.5}), {.rot = {0, 0, 0.05 * (r() - 0.5)}, .r = 0.01})); } }
  w->add(box({15, 0.05, 9}, {0, -0.022, 0.2}, surf("#9a7246", {.pattern = Pat::Dirt})));
  w->add(liveGround({.at = {0, 0, 0.4}, .half = {8, 4.2}, .grass = 1.4, .clear = {{0.6, 1.2, 0.9}}})); leafShade(*w, {0, 0, 0.4}, {6, 3.2}, {{0.6, 1.2, 1.0}}, 0.6);
  auto a = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {0.9, 0, 1.2}})); w->add(a->node); a->key({.t = 0, .dur = 0, .face = "grin", .pose = "relaxed"}); a->live(*w);
  w->nearShadow = {{0, 0.5, 0}, 10}; deepLook(*w, 0.8); roundPeople(*w); w->camera = arriveAt({-1.6, 0.9, 5.6}, {0.2, 1.6, 6.2}, {-0.1, 1.9, -1.5}, 1.8, 58); lensOn(*w, [](double) { return vec3{0.5, 1.2, -1.0}; }, 0.4, 5); return w; }
W boards() { return farm(false); }
W bricks() { return farm(true); } }
RK_SCENE(old_barn) { return joinShots({{"boards", 3, boards}, {"bricks", 3, bricks}}); }
```
