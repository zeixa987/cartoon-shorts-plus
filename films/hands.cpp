// Three shots, 6.6 s, silent. Hands that go to the face lie IN FRONT of it (touchL, touchR), and hands that wash are IN the bucket (gripL, gripR with .into = 1).
#include "kit.h"
using namespace rk;
namespace {
void cast() { dress("budi", {.face = "big", .hair = "short", .top = "hoodie", .topColor = "#e0a021", .sleeves = "long", .pants = "long"}); dress("ibu", {.face = "lashes blush", .hair = "bun", .top = "sweater", .topColor = "#c2477a", .sleeves = "long", .pants = "long"}); dress("pak", {.face = "big", .hair = "short", .hat = "peci", .beard = "moustache", .top = "batik", .sleeves = "long", .pants = "long"}); }
std::shared_ptr<World> yard() { cast(); auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, 0.75}); breathe(*w, {.place = "field"}); w->add(box({60, 0.1, 60}, {0, -0.05, 0}, surf("#a8865a", {.pattern = Pat::Dirt}))); w->add(box({60, 2.6, 0.2}, {0, 1.3, -2}, surf("#c9785a", {.pattern = Pat::Brick}))); w->farShadow = {{0, 0, 0}, 40, 120}; return w; }
std::shared_ptr<Actor> person(World& w, const std::string& n, double x) { auto a = w.keep(std::make_shared<Actor>(n, ActorOpt{.at = {x, 0, 0}})); w.add(a->node); return a; }
/** Laughing behind both hands, holding the nose, the palm on the forehead. */
std::shared_ptr<World> faceShot() {
  auto w = yard(); auto a = person(*w, "ibu", -0.68), b = person(*w, "budi", 0), c = person(*w, "pak", 0.68);
  a->key({.t = 0, .dur = 0, .face = "surprised", .pose = "relaxed"}).key({.t = 0.3, .dur = 0.25, .touchL = "mouth", .touchR = "mouth"}).key({.t = 1.0, .dur = 0.3, .yaw = 0.5, .tilt = 8}).key({.t = 1.9, .dur = 0.3, .touchL = "off", .touchR = "off"});
  b->key({.t = 0, .dur = 0, .face = "wince", .pose = "relaxed"}).key({.t = 0.4, .dur = 0.22, .touchR = "nose"}).key({.t = 1.0, .dur = 0.3, .yaw = -0.5, .lean = -5});
  c->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed"}).key({.t = 0.5, .dur = 0.2, .eyes = "closed", .touchL = "forehead"}).key({.t = 1.0, .dur = 0.4, .pitch = 0.3, .tilt = -6});
  for (auto& p : {a, b, c}) p->live(*w); w->camera = [](double, Camera& q) { q.pos = {0, 1.5, 4.3}; q.fov = 44; q.lookAt({0, 1.1, 0}); }; return w;
}
std::shared_ptr<World> moreShot() {
  auto w = yard(); auto a = person(*w, "ibu", -0.68), b = person(*w, "budi", 0), c = person(*w, "pak", 0.68);
  a->key({.t = 0, .dur = 0, .face = "panic", .pose = "relaxed"}).key({.t = 0.2, .dur = 0.2, .touchL = "eyes", .touchR = "eyes"});
  b->key({.t = 0, .dur = 0, .face = "surprised", .pose = "relaxed"}).key({.t = 0.3, .dur = 0.2, .touchL = "cheek", .touchR = "cheek"});
  c->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "relaxed"}).key({.t = 0.4, .dur = 0.25, .touchR = "chin"});
  for (auto& p : {a, b, c}) p->live(*w); w->camera = [](double, Camera& q) { q.pos = {0, 1.5, 4.3}; q.fov = 44; q.lookAt({0, 1.1, 0}); }; return w;
}
/** The camera looks down into the bucket, so that the water and the hands in it show. The hands go 10 cm under the surface: they turn blue there, the water draws a line across the arms. */
std::shared_ptr<World> washShot() {
  auto w = yard(); const vec3 B{0, 0.62, 0.5}, S = B + vec3{0, 0.24, 0}; w->add(box({0.7, 0.62, 0.5}, {B.x, 0.31, B.z}, surf("#8a5a30", {.pattern = Pat::Wood}), {.r = 0.02})); const Mat red = surf("#d8452e", {.rough = 0.4, .side = Side::Double});
  w->add(mesh(cylinderGeo(0.27, 0.21, 0.3, 36, true), red, B + vec3{0, 0.15, 0})); w->add(mesh(torusGeo(0.27, 0.014, 10, 40), surf("#a02c1c"), B + vec3{0, 0.3, 0}, euler(PI / 2, 0, 0)));
  auto hand = [=](int i, double t) { const double in = smoothstep(0.15, 0.42, t), rub = std::sin((t - 0.4) * 13) * in, side = i ? 1 : -1; return S + vec3{side * lerp(0.12, 0.085, in) + 0.025 * rub * side, lerp(0.3, -0.1, in) + 0.012 * rub * side, -0.07}; };
  tubWater(*w, S, {.r = 0.253, .deep = 0.22, .bottom = 0.21, .dips = {[=](double t) { return hand(0, t); }, [=](double t) { return hand(1, t); }}});
  auto a = person(*w, "budi", 0); a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .gaze = vec2{0, 0.9}, .pitch = 0.2, .lean = 0, .gripL = hand(0, 0), .gripR = hand(1, 0), .into = 1});
  for (double t = 0.05; t < 2.2; t += 0.05) a->key({.t = t - 0.05, .dur = 0.05, .ease = "linear", .settle = 0, .gripL = hand(0, t), .gripR = hand(1, t)}); a->live(*w);
  for (double t0 : {0.36, 0.9, 1.4}) { auto s = w->keep(std::make_shared<Splash>(SplashOpt{.at = S + vec3{0, 0, 0.03}, .start = t0, .size = 0.1, .seed = t0 * 10})); w->add(s->node); w->lateTick([=](double t, World& v) { s->show(t, v); }); }
  w->camera = [=](double, Camera& q) { q.pos = {0.25, 2.25, 2.35}; q.fov = 44; q.lookAt({0, 1.05, 0.22}); }; return w;
}
}
RK_SCENE(hands) { return joinShots({{"face", 2.4, faceShot}, {"more", 2.0, moreShot}, {"wash", 2.2, washShot}}); }
