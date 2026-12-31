// A village yard with small things everywhere, figures with volume, a soft background, and a camera that arrives past the leaves.
#include "kit.h"
#include "kit/yard.h"
using namespace rk;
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
