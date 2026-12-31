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
