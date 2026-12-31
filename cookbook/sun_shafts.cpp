// Sun that falls in shafts
// `sunShafts` after `brightDay`: light you can see, with dust that glitters in it. Under a tree, in a barn, through a window. Put the person where a shaft lands.
#include "kit.h"
using namespace rk;

RK_SCENE(sun_shafts) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.6, 0.62, 0.3}); breathe(*w, {.place = "field"}); brightDay(*w);
  w->add(box({60, 0.4, 60}, {0, -0.2, -20}, surf("#5f8636", {.pattern = Pat::Grass}))); const Mat bark = surf("#7a5636", {.pattern = Pat::Wood});
  w->add(mesh(cylinderGeo(0.42, 0.62, 5.2, 20), bark, {-1.7, 2.6, -1.2})); rng r(3); std::vector<Put> l; for (int i = 0; i < 260; i++) { const double a = r() * 6.28, q = std::sqrt(r()); l.push_back({{-1.7 + 3.9 * q * std::cos(a), 5.4 + 1.5 * r() - 0.8 * q, -1.2 + 2.6 * q * std::sin(a)}, 0.5 + 0.5 * r(), a, 0, hex(i % 3 ? "#4f9a34" : "#8ac840")}); } w->add(many(icoGeo(0.55, 1), surf("#ffffff"), l));
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {0.4, 0, 0.6}})); w->add(ivy->node); ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip"}).key({.t = 1.6, .dur = 0.25, .gaze = vec2{-0.5, -0.8}}); ivy->live(*w);
  sunShafts(*w, {.at = {0, 0, 0.2}, .half = {3.0, 1.2}, .high = 5}); w->nearShadow = {{0, 1, 0}, 12};
  w->camera = cameraFlight({{.t = 0, .p = {1.8, 1.0, 6.2}, .look = vec3{-0.3, 1.9, 0}, .fov = 60}, {.t = 2, .p = {0.9, 1.2, 5.0}, .look = vec3{0, 1.6, 0}, .fov = 58}, {.t = 4, .p = {0.1, 1.4, 3.9}, .look = vec3{0.3, 1.35, 0.4}, .fov = 55}});
  return f;
}
