// Somebody changes clothes for all to see: a dress goes over the head, a helmet is set on with both hands
#include "kit.h"
using namespace rk;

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
