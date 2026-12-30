// 2 s, silent. Carrying while walking, done with Actor::carry: toward the camera, across the picture, away from it. The load stays in front of the body in every step.
#include "kit.h"
using namespace rk;
namespace {
N bottles() { N n = group(); for (int i = 0; i < 4; i++) n->add(mesh(latheGeo({{0, -0.17}, {0.05, -0.17}, {0.055, 0.05}, {0.022, 0.13}, {0.022, 0.17}, {0, 0.17}}, 24), surf("#cfe6f4", {.rough = 0.2, .env = 0.3, .local = true}), {-0.13 + 0.087 * i, 0, 0.03 * (i % 2)})); return n; }
N crate() { return box({0.36, 0.26, 0.24}, {}, surf("#c08a4a", {.pattern = Pat::Planks, .local = true}), {.r = 0.01}); }
std::shared_ptr<World> carryShot() {
  dress("budi", {.face = "big", .hair = "short", .top = "hoodie", .topColor = "#e0a021", .sleeves = "long", .pants = "long"}); dress("pak", {.face = "big", .hair = "short", .beard = "moustache", .top = "batik", .sleeves = "long", .pants = "long"}); dress("adi", {.face = "wide", .hair = "curls", .top = "tee", .topColor = "#2f7a48", .sleeves = "long", .pants = "long"});
  auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, 0.75}); breathe(*w, {.place = "field"}); w->add(box({60, 0.1, 60}, {0, -0.05, 0}, surf("#a8865a", {.pattern = Pat::Dirt})));
  const char* who[] = {"budi", "pak", "adi"}; const vec3 A[] = {{-0.7, 0, -1.6}, {0.2, 0, -1.0}, {1.0, 0, 0.6}}, B[] = {{-0.6, 0, 0.6}, {0.2, 0, 0.9}, {0.6, 0, -1.2}};
  for (int i = 0; i < 3; i++) { auto a = w->keep(std::make_shared<Actor>(who[i], ActorOpt{.at = A[i]})); w->add(a->node); N g = i == 1 ? crate() : bottles(); w->add(g); a->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed"}).key({.t = 0.001, .dur = 1.8, .ease = "linear", .at = B[i], .walk = 1}); a->carry(g, {0, 1.0, 0.22}, {-0.19, -0.04, 0.05}, {0.19, -0.04, 0.05}); a->live(*w); }
  w->camera = [](double, Camera& q) { q.pos = {0.1, 1.4, 3.6}; q.fov = 56; q.lookAt({0.1, 1.0, -0.4}); }; return w; }
}  // namespace
RK_SCENE(carry) { return joinShots({{"carry", 2, carryShot}}); }
