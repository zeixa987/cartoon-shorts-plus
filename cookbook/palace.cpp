// A palace hall: patterned walls, carved gold, folded curtains, a veined floor that mirrors, real lamps
// Everything comes from kit/ornate.h; polishedFloor() makes the floor shine and deepLook(), called last, gives the set relief, dark corners and full colours.
#include "kit.h"
using namespace rk;

RK_SCENE(palace) {
  Film f; f.to = 4.5; auto w = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"}); N set = group(); const double Z = -3.0;
  set->add(roomShell({.w = 7, .d = 6, .h = 4.0, .wall = "#1f4a38", .floor = "#c8bfae", .sides = false, .windows = {{0.5, 1.0, 2.1, 3.0}}}), wallpaper({-1.6, 0, Z + 0.012}, 4.1, 4), wallpaper({2.85, 0, Z + 0.012}, 1.4, 4), marbleFloor({0, 0.003, 1}, 7, 8), wainscot({-1.6, 0, Z + 0.01}, 4.1), wainscot({2.85, 0, Z + 0.01}, 1.4), wainscot({1.3, 0, Z + 0.01}, 1.8, 0.92), cornice({0, 4.0, Z}, 7), curtains({1.3, 0.05, Z}, 2.3, 3.2), richRug({0, 0.003, 0.5}, 3.3, 2.1), flutedColumn({-0.5, 0, Z + 0.3}, 3.55));
  set->add(gildedFrame({-1.75, 2.15, Z + 0.02}, 0.95, 1.15, tex(400, 480, [](Canvas& c) { Gradient g = c.createLinearGradient(0, 0, 0, 480); g.addColorStop(0, "#e8a860").addColorStop(0.5, "#a8506a").addColorStop(1, "#2a2a52"); c.fillStyle(Paint(g)); c.fillRect(0, 0, 400, 480); c.fillStyle("#ffe6a8"); c.beginPath(); c.arc(270, 170, 40, 0, 7); c.fill(); c.fillStyle("#3a2a4e"); poly(c, {{0, 330}, {120, 190}, {220, 320}, {300, 240}, {400, 340}, {400, 480}, {0, 480}}); c.fill(); })));
  auto k = candelabra({0.35, 0, -1.9}); set->add(k.node); w->add(bake(set));
  auto a = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.75, 0.026, 0.4}, .base = 0.5})), b = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {0.95, 0.026, 0.2}, .base = -0.5})); w->add(a->node); w->add(b->node); a->key({.t = 0, .dur = 0, .face = "stern", .pose = "hipsHands"}); b->key({.t = 0, .dur = 0, .face = "shock", .pose = "armsUp"}); b->key({.t = 1.2, .dur = 0.12, .face = "nervous", .pose = "slump", .pop = 0.6}); a->blink({0.8, 2.6}); b->blink({1.9, 3.3}); a->live(*w); b->live(*w);
  roomLight(*w, {{k.light + vec3{0, 0, 0.35}, 0.62, "#ffc46a"}, {{-1.2, 3.1, 1.9}, 0.95, "#ffcf8a", 10}}, {0, 0.6, 0}); polishedFloor(*w); deepLook(*w); w->camera = [](double t, Camera& c) { c.pos = mix(vec3{-0.5, 1.75, 4.6}, vec3{0.35, 1.4, 2.9}, smoothstep(0, 4.0, t)); c.lookAt({0.05, 1.25, -0.4}); c.fov = 68; }; f.world = w; return f; }
