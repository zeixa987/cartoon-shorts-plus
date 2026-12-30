// Two shots, 5 s, silent. A hand cart whose wheels turn by themselves as far as it travels, and two people on stools: one sits from the start, the other walks up, stops in front of his stool and sits down.
#include "kit.h"
using namespace rk;
namespace {
const double Z = 0, FLOOR = 0;
void cast() { dress("budi", {.face = "big", .hair = "short", .hat = "peci", .top = "batik", .pants = "long"}); dress("ibu", {.face = "lashes blush", .hair = "bun", .top = "sweater", .topColor = "#c2477a", .pants = "long"}); }
std::shared_ptr<World> street() { cast(); auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, 0.75}); breathe(*w, {.place = "field"}); w->add(box({60, 0.1, 60}, {0, -0.05, 0}, surf("#a8865a", {.pattern = Pat::Dirt}))); w->add(box({60, 2.2, 0.2}, {0, 1.1, -4}, surf("#c9785a", {.pattern = Pat::Brick}))); w->farShadow = {{0, 0, 0}, 40, 120}; return w; }
/** One wheel: a node of its own, middle at the origin, axle along local z. The spokes show that it turns. */
N wheel(double r) {
  const Mat iron = surf("#3a302c"), wood = surf("#e0a83a"); N n = group(); n->add(mesh(torusGeo(r - 0.03, 0.03, 12, 40), iron), mesh(cylinderGeo(0.05, 0.05, 0.08, 16), wood, {}, euler(PI / 2, 0, 0)));
  for (int i = 0; i < 8; i++) { const double a = i * PI / 4; n->add(bar({0, 0, 0}, {(r - 0.03) * std::cos(a), (r - 0.03) * std::sin(a), 0}, 0.022, wood, true)); } return rolling(bake(n), r, 8);
}
N stool(vec3 at, const std::string& col) {
  N n = group(); const Mat m = surf(col, {.rough = 0.5}); n->add(mesh(cylinderGeo(0.16, 0.15, 0.04, 28), m, {0, 0.43, 0})); for (int i = 0; i < 4; i++) { const double a = PI / 4 + i * PI / 2; n->add(bar({0.1 * std::cos(a), 0.42, 0.1 * std::sin(a)}, {0.17 * std::cos(a), 0, 0.17 * std::sin(a)}, 0.03, m, true)); } n->pos = at; return n;
}
std::shared_ptr<World> cartShot() {
  auto w = street(); N cart = group(); cart->dynamic = true; const Mat green = surf("#2f7a48"), wood = surf("#c98a3a", {.pattern = Pat::Wood}); cart->add(box({1.3, 0.4, 0.66}, {0, 0.68, 0}, green, {.r = 0.02}), box({1.42, 0.05, 0.76}, {0, 0.9, 0}, wood));
  for (int s : {-1, 1}) { N q = wheel(0.33); q->pos = {-0.25, 0.33, s * 0.42}; cart->add(q); cart->add(bar({0.6, 0.8, s * 0.3}, {1.15, 0.92, s * 0.3}, 0.04, wood, true)); }
  auto x = [](double t) { return 1.0 - 0.7 * t; }; w->add(cart); w->tick([=](double t, World&) { cart->pos = {x(t), FLOOR, Z}; });   // nothing to call for the wheels
  auto a = w->keep(std::make_shared<Actor>("budi", ActorOpt{.at = {x(0) + 1.55, FLOOR, Z}})); w->add(a->node); auto grip = [=](double t, double z) { return vec3{x(t) + 1.12, FLOOR + 0.92, Z + z}; };
  a->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed", .lean = -7, .gripL = grip(0, -0.3), .gripR = grip(0, 0.3)}).key({.t = 0, .dur = 2.5, .ease = "linear", .gripL = grip(2.5, -0.3), .gripR = grip(2.5, 0.3), .at = vec3{x(2.5) + 1.55, FLOOR, Z}, .walk = 1}); a->live(*w);
  w->camera = [=](double t, Camera& c) { c.pos = {x(t) + 0.5, 1.4, Z + 5.4}; c.fov = 46; c.lookAt({x(t) + 0.5, 1.0, Z}); }; return w;
}
std::shared_ptr<World> seatShot() {
  auto w = street(); const vec3 A{-0.6, FLOOR + 0.45, Z}, B{0.55, FLOOR + 0.45, Z}; w->add(stool({A.x, FLOOR, Z}, "#c8322a")); w->add(stool({B.x, FLOOR, Z}, "#2a66b0"));
  auto a = w->keep(std::make_shared<Actor>("ibu", ActorOpt{.at = A, .floorY = FLOOR})), b = w->keep(std::make_shared<Actor>("budi", ActorOpt{.at = {1.9, FLOOR, Z + 0.4}, .floorY = FLOOR})); w->add(a->node); w->add(b->node);
  a->sitOn(0, A); a->key({.t = 0, .dur = 0, .face = "happy", .gaze = vec2{0.6, 0}});
  b->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed"}).key({.t = 0.01, .dur = 0.95, .ease = "linear", .at = vec3{B.x, FLOOR, Z + 0.4}, .walk = 1}); b->sitOn(1.25, B, 0.4, "sitLeft"); b->key({.t = 1.65, .dur = 0.12, .face = "content"}); a->live(*w); b->live(*w);
  w->camera = [](double, Camera& c) { c.pos = {0, 1.4, Z + 4.9}; c.fov = 46; c.lookAt({0, 1.0, Z}); }; return w;
}
}
RK_SCENE(wheels_and_seats) { return joinShots({{"cart", 2.5, cartShot}, {"seats", 2.5, seatShot}}); }
