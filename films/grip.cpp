// One shot, 2 s, silent. The left one holds the fan by its handle. The right one holds it by the leaf, wrong on purpose: `short.py touch films/grip.cpp` must say WRONG GRIP for that one only.
#include "kit.h"
using namespace rk;
namespace {
/** Hand fan with its origin in the middle of the handle. handled() tells `touch` where a hand belongs. */
N fan() { N n = group(); n->add(bar({0, -0.09, 0}, {0, 0.12, 0}, 0.03, surf("#a8743a", {.local = true})), box({0.32, 0.26, 0.012}, {0, 0.23, 0}, surf("#e8c884", {.local = true}), {.r = 0.004})); n->name = "fan"; return handled(n, {0, -0.06, 0}, {0, 0.06, 0}); }
std::shared_ptr<World> gripShot() {
  dress("budi", {.face = "big", .hair = "short", .top = "hoodie", .topColor = "#e0a021", .sleeves = "long", .pants = "long"}); dress("pak", {.face = "big", .hair = "short", .beard = "moustache", .top = "batik", .sleeves = "long", .pants = "long"});
  auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, 0.75}); breathe(*w, {.place = "field"}); w->add(box({60, 0.1, 60}, {0, -0.05, 0}, surf("#a8865a", {.pattern = Pat::Dirt})));
  for (int i = 0; i < 2; i++) { const double x = i ? 0.6 : -0.6; auto a = w->keep(std::make_shared<Actor>(i ? "pak" : "budi", ActorOpt{.at = {x, 0, 0}})); w->add(a->node); N f = fan(); f->dynamic = true; w->add(f);
    auto hand = [=](double t) { return vec3{x + 0.42 + 0.03 * std::sin(t * 18), 1.12, 0.4}; }; a->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed", .gripR = hand(0), .into = 1}); for (double t = 0; t < 2; t += 0.05) a->key({.t = t, .dur = 0.05, .ease = "linear", .settle = 0, .gripR = hand(t + 0.05)});
    w->tick([=](double t, World&) { f->pos = hand(t) + vec3{0, i ? -0.22 : 0, -0.03}; f->rot = euler(0, 0, -0.2 + 0.25 * std::sin(t * 18)); }); a->live(*w); }
  w->camera = [](double, Camera& q) { q.pos = {0.1, 1.5, 4.0}; q.fov = 44; q.lookAt({0.1, 1.1, 0}); }; return w; }
}  // namespace
RK_SCENE(grip) { return joinShots({{"grip", 2, gripShot}}); }
