// The two lorries of models/lorry.h, silent: the box lorry rolls in and stops, the crane lifts a board off the flatbed.
#include "kit.h"
#include "models/lorry.h"
using namespace rk;
namespace {
std::shared_ptr<World> stage() { dress("driver", {.face = "wide", .hair = "short", .hat = "cap", .hatColor = "#2f7a48", .beard = "moustache", .top = "shirt", .topColor = "#4f86b8", .sleeves = "short", .pants = "long"}); dress("mate", {.face = "small freckles", .hair = "curls", .top = "tee", .topColor = "#c8402c", .pants = "long"});
  auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, 0.75}); breathe(*w, {.place = "field"}); w->add(box({80, 0.1, 80}, {0, -0.05, 0}, surf("#8a8f98", {.pattern = Pat::Dirt}))); return w; }
std::shared_ptr<World> boxShot() { auto w = stage(); auto T = lorry(*w, {.name = "SUMBER JAYA", .sub = "BERAS DAN GULA", .driver = "driver", .mate = "mate"}); T.crew[0]->key({.t = 1.4, .dur = 0.1, .face = "grin"}); driveLorry(*w, T, [](double t) { const double u = clamp(t / 1.6); return 6.0 * (1 - u) * (1 - u); }, 0);
  w->camera = [](double, Camera& q) { q.pos = {-6.6, 1.8, 3.6}; q.fov = 56; q.lookAt({-0.6, 1.6, 0}); }; return w; }
std::shared_ptr<World> craneShot() { auto w = stage(); auto T = lorry(*w, {.name = "SUMBER JAYA", .body = "#2a5a8a", .dark = "#183a5e", .crane = true, .driver = "driver"}); driveLorry(*w, T, [](double) { return 0.0; }, 0, 1);
  craneArm(*w, T.post, [](double t) { const double u = smoothstep(0.1, 1.2, t), v = smoothstep(1.0, 1.9, t); return Load{{-1.5, 1.75 + 1.3 * u, 3.0 * v * 0.8}, 0.6 * v, 0.02 * std::sin(t * 3)}; }, box({3.0, 1.2, 0.1}, {}, surf("#e8e2d2", {.local = true}), {.r = 0.02}), 3.0, 1.2);
  w->camera = [](double, Camera& q) { q.pos = {-5.6, 2.2, 6.4}; q.fov = 60; q.lookAt({-0.4, 2.4, 0}); }; return w; }
}  // namespace
RK_SCENE(lorry) { return joinShots({{"box", 2, boxShot}, {"crane", 2, craneShot}}); }
