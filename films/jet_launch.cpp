// A fighter is shot off a deck, tears through a ring of vapour and punches a hole into the clouds; the deck crew loses its hats. Shows kit/vfx.h: flame, smoke, steam, vapour, cloud deck, rays, lines of air.
#include "kit.h"
#include "models/jet.h"
#include "models/warship.h"
using namespace rk;
namespace {
const double D = 9, GO = 1.25;                                        // height of the deck above the sea, the second the catapult fires
void crew() {
  dress("joko", {.face = "big", .hair = "short", .top = "jacket", .topColor = "#2f9e58", .sleeves = "long", .pants = "long"});
  dress("siti", {.face = "lashes", .hair = "ponytail", .top = "jacket", .topColor = "#e8b62c", .sleeves = "long", .pants = "long", .pantsColor = "#3a3f55"});
  dress("pilot", {.hat = "helmet", .hatColor = "#f4f4f0", .hatColor2 = "#d8382f", .top = "jacket", .topColor = "#6d7a4c", .sleeves = "long"});
}
void deck(World& w) {
  Tex t = tex(1024, 1024, [](Canvas& c) {
    c.fillStyle("#4d5666"); c.fillRect(0, 0, 1024, 1024); rng r(3); for (int k = 0; k < 260; k++) { c.fillStyle(rgba(k % 2 ? "#434b59" : "#5a6474", 0.35)); c.fillRect(r() * 1024, r() * 1024, 20 + 90 * r(), 3 + 8 * r()); }
    c.fillStyle("#39404d"); for (int k = 0; k < 8; k++) c.fillRect(0, k * 128, 1024, 3); });
  t->repeat = true; const Mat top = surf("#ffffff", {.pattern = Pat::None, .ink = 0, .map = t}), rail = surf("#4c5463", {.pattern = Pat::None}), white = surf("#f4f2ea", {.pattern = Pat::None, .ink = 0}), red = surf("#d8382f", {.pattern = Pat::None, .ink = 0});
  N g = group(); std::vector<Put> tiles; for (int i = -5; i < 6; i++) for (int j = -2; j < 2; j++) tiles.push_back({{i * 12.0, D, j * 12.0 + 2}}); auto one = planeGeo(12, 12); one->rotateX(-PI / 2); g->add(many(one, top, tiles, false)); g->add(slab({-66, D - 3, -28}, {66, D - 0.05, 20}, rail));
  for (int k = -14; k < 15; k++) g->add(slab({k * 4.0, D + 0.01, -11.2}, {k * 4.0 + 2, D + 0.02, -10.9}, k % 2 ? red : white), slab({k * 4.0, D + 0.01, -2.9}, {k * 4.0 + 2, D + 0.02, -2.7}, white)); g->add(slab({-60, D + 0.01, -7.25}, {60, D + 0.03, -6.75}, rail)); w.add(bake(g));
}
double run(double t) { const double u = std::max(0.0, t - GO); return 0.5 * 34 * u * u; }
std::shared_ptr<World> launchShot() {
  crew(); auto w = std::make_shared<World>("cityDay"); w->sun({0.5, 0.75, 0.6}); breathe(*w, {.place = "sea", .strength = 0.5, .ground = 0}); w->look.sat = 1.15; sea(*w, 6); deck(*w);
  auto j = w->keep(jet({.flame = 5.2})); w->add(j->node); const double X = 0.4, Z = -7; auto tail = [=](double t) { return vec3{X + run(t) - 5.2, D + 1.7, Z}; };
  auto pilot = w->keep(std::make_shared<Actor>("pilot", ActorOpt{.at = j->seat, .base = PI / 2, .h = 1.05, .seated = true})); j->body->add(pilot->node); pilot->key({.t = 0, .dur = 0, .face = "nervous", .pose = "drive"}).key({.t = GO, .dur = 0.08, .face = "terror", .pop = 1}); pilot->live(*w);
  auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {X - 4, D, Z}, .start = GO, .speed = 30, .size = 26, .height = 1.1, .strength = 0.55}));
  auto hats = w->keep(std::make_shared<Debris>(DebrisOpt{.at = {0, D, -3}, .half = {5, 3}, .papers = 5, .leaves = 0, .cups = 2, .ground = [](double, double) { return D; }}, *wave)); w->add(hats->node);
  const vec3 A{-0.95, D, 1.2}, C{0.85, D, 0.9}; const std::pair<const char*, vec3> who[] = {{"joko", A}, {"siti", C}};
  for (auto& [name, at] : who) { const bool a = name[0] == 'j'; auto p = w->keep(std::make_shared<Actor>(name, ActorOpt{.at = at, .base = 0})); w->add(p->node); const double hit = wave->reaches(at);
    p->key({.t = 0, .dur = 0, .face = a ? "nervous" : "content", .pose = a ? "relaxed" : "hipsHands", .gaze = vec2{a ? 0.6 : -0.5, 0}, .yaw = a ? 0.5 : -0.4}).key({.t = 0.75, .dur = 0.25, .ease = "back", .yaw = a ? -0.5 : -0.7}).key({.t = 0.8, .dur = 0.08, .face = "surprised"});
    p->key({.t = hit, .dur = 0.06, .face = a ? "terror" : "shock", .pop = 1}).key({.t = hit, .dur = 0.14, .ease = "back", .pose = a ? "armsUp" : "brace", .lean = a ? 9 : 6, .wind = 1}).key({.t = hit + 0.35, .dur = 0.5, .yaw = 0.8, .pitch = -0.2}).key({.t = hit + 1.1, .dur = 0.4, .lean = 0}); p->live(*w);
    hats->hat(at + vec3{0, 1.47, 0}, a ? "cap" : "beanie", a ? "#2f9e58" : "#e8b62c", 0.29); }
  auto fire = w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("exhaust", tail); o.from = GO - 0.35; o.to = 3; o.every = 0.022; o.vel = {-9, 0, 0}; o.size = 1.1; o.life = 1.7; o.rise = 0.7; o.col = "#f3f4f8"; return o; }()));
  auto steam = w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("steam", [=](double t) { return vec3{X - 4 + 9 * std::fmod(std::fabs(t) * 7.3, 1.0), D + 0.1, Z + 0.6}; }); o.from = -2; o.every = 0.05; o.size = 0.7; return o; }()));
  for (auto& s : {fire, steam}) w->add(s->node); w->add(wave->node);
  const vec3 P{0.2, D + 1.25, 6.4}; Kick kick{.at = GO + 0.05, .power = 0.10, .push = {0.6, 0.3, 0.6}};
  w->tick([=](double t, World&) { const double power = 0.25 + 0.75 * smoothstep(0.7, 1.05, t), shake = t < GO ? 0.012 * smoothstep(0.7, 1, t) : 0; j->node->pos = {X + run(t), D + shake * std::sin(t * 90), Z}; j->body->rot = euler(0, 0, 0.02 * smoothstep(GO, GO + 0.2, t)); j->show(t, power); });
  w->lateTick([=](double t, World& q) { wave->show(t, q); hats->show(t, q); fire->show(t, q); steam->show(t, q); });
  auto path = cameraPath({{.t = 0, .p = P, .look = P + vec3{-0.02, 0.12, -6}, .fov = 66, .creep = 0.12}}); w->camera = [=](double t, Camera& c) { path(t, c); c.pos += kick(t); }; w->nearShadow = {{0, D, -2}, 20}; return w;
}
std::shared_ptr<World> flyShot() {
  crew(); auto w = std::make_shared<World>("cityDay"); w->sun({0.3, 0.8, 0.55}); breathe(*w, {.place = "sea", .strength = 0.6}); w->look.sat = 1.2; sea(*w, 55, "#7fa9dc"); w->add(plane(1700, 1700, surf("#7d9edb", {.pattern = Pat::None, .ink = 0, .unlit = true, .fog = false}), {0, -1.2, 0}, {-PI / 2, 0, 0}));   // the sea goes on to the horizon
  const vec3 P{0, 62, 0}; auto j = w->keep(jet({.flame = 5.6, .wheels = false})); w->add(j->node);
  auto pilot = w->keep(std::make_shared<Actor>("pilot", ActorOpt{.at = j->seat, .base = PI / 2, .h = 1.05, .seated = true})); j->body->add(pilot->node); pilot->key({.t = 0, .dur = 0, .face = "terror", .pose = "drive"}).key({.t = 1.5, .dur = 0.1, .face = "grin", .pop = 1}); pilot->live(*w);
  auto roll = [](double t) { return 0.28 * std::sin(t * 1.5) - 0.12; }; auto place = [=](double t) { return P + vec3{1.2 * std::sin(t * 0.9), 0.35 * std::sin(t * 2.1), 0}; };
  auto at = [=](double t, vec3 p) { return place(t) + euler(roll(t), 0, 0.05) * p; }; const double V = 34; std::vector<std::shared_ptr<Smoke>> all;
  for (vec3 e : j->tips) all.push_back(w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("contrail", [=](double t) { return at(t, e); }); o.from = -1.4; o.every = 0.011; o.life = 1.1; o.vel = {-V, 0, 0}; o.drag = 0; return o; }())));
  all.push_back(w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("exhaust", [=](double t) { return at(t, {-9.2, 0, 0}); }); o.from = -1.5; o.every = 0.02; o.vel = {-V, 0, 0}; o.drag = 0; o.size = 1.3; o.life = 1.1; return o; }())));
  auto ring = w->keep(std::make_shared<Vapour>(VapourOpt{.start = -0.12, .radius = 7.5, .puff = 2.0, .life = 1.25, .path = [=](double t) { return P + vec3{-1 - 5 * t, 0, 0}; }})); auto ring2 = w->keep(std::make_shared<Vapour>(VapourOpt{.start = 1.5, .radius = 8, .puff = 2.0, .life = 1.2, .path = [=](double t) { return P + vec3{-1 - 5 * (t - 1.5), 0, 0}; }}));
  auto air = w->keep(std::make_shared<WindLines>(WindLinesOpt{.at = P, .half = {18, 9, 10}, .vel = {-90, 0, 0}, .count = 46, .length = 5})); for (auto& s : all) w->add(s->node); w->add(ring->node); w->add(ring2->node); w->add(air->node);
  w->tick([=](double t, World&) { j->body->pos = place(t); j->body->rot = euler(roll(t), 0, 0.05); j->show(t, 1); air->show(t); }); w->lateTick([=](double t, World& q) { for (auto& s : all) s->show(t, q); ring->show(t, q); ring2->show(t, q); });
  w->camera = cameraPath({{.t = 0, .p = P + vec3{9.0, 6.4, 8.2}, .look = P + vec3{-1.6, 0.3, 0}, .fov = 68}, {.t = 2.6, .p = P + vec3{8.6, 4.0, 8.4}, .look = P + vec3{0.9, 0.5, 0}, .fov = 60, .move = 2.6, .ease = "soft"}}); w->nearShadow = {P, 16}; return w;
}
const double BURST = 0.95;
std::shared_ptr<World> punchShot() {
  auto w = std::make_shared<World>("cityDay"); w->sun({0.2, 0.9, -0.25}); w->look.sat = 1.15; auto j = w->keep(jet({.flame = 7, .wheels = false})); w->add(j->node);
  auto place = [](double t) { return vec3{0.6 * std::sin(t * 2), 16 + 57 * t, -16 - 22 * t}; }; const vec3 top = place(BURST); const quat up = quat::between({1, 0, 0}, normalize(vec3{0, 57, -22}));
  auto deck = w->keep(std::make_shared<CloudDeck>(CloudDeckOpt{.at = {top.x, top.y, top.z}, .half = {84, 84}, .puff = 27, .open = BURST, .hole = 17})); w->add(deck->node); auto rays = w->keep(std::make_shared<Rays>(18, "#fff6dc")); w->add(rays->node);
  auto trail = w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("exhaust", [=](double t) { return place(t) - normalize(vec3{0, 57, -22}) * 7; }); o.from = -0.6; o.every = 0.016; o.life = 2.6; o.size = 2.0; o.grow = 2.4; o.rise = 0; o.spread = 0.5; return o; }())); w->add(trail->node);
  w->tick([=](double t, World& q) { j->node->visible = t < BURST + 0.5; j->body->pos = place(t); j->body->rot = up * quat::axis({1, 0, 0}, 1.4 * t); j->show(t, 1); q.flash = 0.85 * smoothstep(1.95, 2.2, t); });
  w->lateTick([=](double t, World& q) { deck->show(t, q); trail->show(t, q); rays->show(0.9 * smoothstep(BURST, BURST + 0.35, t), top + vec3{0, 30, -11}, 120, q, 0.25 * t); });
  Kick kick{.at = BURST, .power = 0.25, .push = {0, 1, 0}}; auto path = cameraPath({{.t = 0, .p = {0, 1.6, 0}, .look = top + vec3{0, -10, 0}, .fov = 62, .creep = 0.4}}); w->camera = [=](double t, Camera& c) { path(t, c); c.pos += kick(t); }; return w;
}
std::shared_ptr<World> crewShot() {
  crew(); auto w = std::make_shared<World>("cityDay"); w->sun({0.5, 0.75, 0.6}); breathe(*w, {.place = "sea", .strength = 0.5}); w->look.sat = 1.15; sea(*w, 6); deck(*w); int i = 0;
  for (const char* name : {"joko", "siti"}) { auto p = w->keep(std::make_shared<Actor>(name, ActorOpt{.at = {i ? 0.42 : -0.42, D, i ? 0.05 : 0}, .base = 0})); w->add(p->node); const double t = i * 0.22; p->key({.t = 0, .dur = 0, .face = "surprised", .pose = "relaxed", .gaze = vec2{0, -1}, .yaw = i ? 0.2 : -0.1, .pitch = -0.45, .wind = 0.6}).key({.t = 0.55 + t, .dur = 0.3, .ease = "back", .gaze = vec2{i ? -0.8 : 0.8, 0}, .yaw = i ? -0.7 : 0.7, .pitch = 0}).key({.t = 1.0 + t, .dur = 0.08, .face = i ? "laugh" : "grin", .pop = 1}).key({.t = 1.0 + t, .dur = 0.2, .ease = "back", .pose = i ? "armsUp" : "hipsHands"}); p->live(*w); i++; }
  auto haze = w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("steam", [=](double t) { return vec3{-5 + 10 * std::fmod(std::fabs(t) * 7.3, 1.0), D + 0.2, -3.5}; }); o.from = -2.5; o.size = 0.9; o.every = 0.04; return o; }())); w->add(haze->node); w->lateTick([=](double t, World& q) { haze->show(t, q); });
  w->camera = cameraPath({{.t = 0, .p = {0, D + 1.2, 2.6}, .look = vec3{0, D + 1.12, 0}, .fov = 58, .creep = 0.05}}); w->nearShadow = {{0, D, 0}, 8}; return w;
}
}
RK_SCENE(jet_launch) { return joinShots({{"launch", 2.5, launchShot}, {"fly", 2.8, flyShot}, {"punch", 2.2, punchShot}, {"crew", 2.1, crewShot}}); }
