// The first seven seconds of a story, timed like the Shorts in reference/rhythm.md: one world without a cut, the camera whips to whatever is named, faces change on the verb. Every beat hangs on a word of hook_words.txt.
#include "kit.h"
using namespace rk;
namespace {
Voice voice;
std::shared_ptr<World> hookShot() {
  dress("budi", {.face = "big", .hair = "short", .hat = "peci", .top = "batik", .pants = "long"}); dress("ibu", {.face = "lashes blush", .hair = "bun", .top = "dress", .topColor = "#c2477a", .sleeves = "short"});
  auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet()); w->look.sat = 1.15;
  const vec3 B{-1.0, WALK_Y, 7.2}, I{4.6, WALK_Y, 6.9}, P{-1.8, WALK_Y, 6.75}; const double boom = voice.end("Lari") + 0.12, lit = voice.at("petasan"), shop = voice.at("depan"), safe = voice.at("Katanya"), fuse = voice.at("sumbunya"), runs = voice.at("Lari");
  // the firecracker: far too big, with a burning fuse
  N c = group(); const Mat red = surf("#d8262c", {.pattern = Pat::None, .local = true}), gold = surf("#f2c33a", {.pattern = Pat::None, .local = true}); c->add(mesh(cylinderGeo(0.17, 0.17, 0.62, 24), red, {0, 0.31, 0}), mesh(cylinderGeo(0.178, 0.178, 0.07, 24), gold, {0, 0.52, 0}), mesh(cylinderGeo(0.178, 0.178, 0.07, 24), gold, {0, 0.10, 0})); c->pos = P; c->dynamic = true; w->add(c);
  auto fuseAt = [=](double u) { return vec3{0.10 * std::sin(u * 2.6), 0.62 + 0.30 * u, 0.05 * u}; }; std::vector<N> bits; for (int k = 0; k < 10; k++) { auto b = bar(fuseAt(k / 10.0), fuseAt((k + 1) / 10.0), 0.022, surf("#e9dcc0", {.pattern = Pat::None, .local = true}), true); b->dynamic = true; c->add(b); bits.push_back(b); }
  auto left = [=](double t) { return clamp(1 - 0.9 * t / boom); }; auto glow = w->keep(std::make_shared<Star>(8, true, "#ffd98a")); w->add(glow->node);
  std::vector<std::shared_ptr<Sparks>> fizz; for (int k = 0; k < 14; k++) { const double a = boom * k / 14, b = boom * (k + 1) / 14; auto s = w->keep(std::make_shared<Sparks>(SparksOpt{.at = P + fuseAt(left((a + b) / 2)), .dir = {0.2, 1, -0.3}, .start = a - 0.3, .to = b, .count = 16, .speed = 2.0, .cone = 0.9, .life = 0.35, .thick = 0.006, .ground = WALK_Y, .seed = 3.0 + k})); w->add(s->node); fizz.push_back(s); }
  auto budi = w->keep(std::make_shared<Actor>("budi", ActorOpt{.at = B, .base = PI})); auto ibu = w->keep(std::make_shared<Actor>("ibu", ActorOpt{.at = I, .base = PI})); w->add(budi->node); w->add(ibu->node);
  budi->key({.t = 0, .dur = 0, .face = "grin", .pose = "armsUp", .gaze = vec2{0.5, -0.8}, .yaw = 0.5, .lean = -12}).key({.t = 0.03, .dur = 0.2, .ease = "back", .pose = "point", .lean = 16}).key({.t = 0.4, .dur = 0.08, .face = "smug", .pop = 0.6}).key({.t = 0.5, .dur = 0.2, .ease = "back", .yaw = 0.1, .lean = 3});
  budi->key({.t = safe, .dur = 0, .pose = "hipsHands", .gaze = vec2{0, 0}}).key({.t = voice.at("aman"), .dur = 0.07, .face = "wink", .pop = 1}).key({.t = runs - 0.35, .dur = 0.1, .face = "notice", .gaze = vec2{0.5, -0.8}}).key({.t = runs, .dur = 0.06, .face = "terror", .pop = 1}).key({.t = runs, .dur = 0.13, .ease = "back", .pose = "armsUp", .lean = -9}).key({.t = boom + 0.08, .dur = 0, .face = "dazed", .pose = "wobbly", .lean = 0}).key({.t = boom + 0.75, .dur = 0.3, .tilt = 9}); budi->live(*w);
  ibu->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "handOnHip", .yaw = -0.5}).key({.t = shop + 0.35, .dur = 0.07, .face = "angry", .pop = 1}).key({.t = shop + 0.35, .dur = 0.18, .ease = "back", .pose = "point", .lean = 5}); ibu->live(*w);
  auto lines = w->keep(std::make_shared<FocusLines>()); w->add(lines->node);
  w->tick([=](double t, World& q) { for (auto& s : fizz) { s->show(t); if (t > boom) s->node->visible = false; } c->visible = t < boom + 0.05; for (size_t k = 0; k < bits.size(); k++) bits[k]->visible = (k + 0.5) / 10 < left(t); c->rot = euler(0, 0, 0.05 * std::sin(t * 50) * smoothstep(fuse, boom, t)); q.flash = smoothstep(boom, boom + 0.07, t) * (1 - smoothstep(boom + 0.1, boom + 0.4, t)); });
  auto puff = w->keep(std::make_shared<Smoke>([&] { auto o = smokeLike("fire", [=](double) { return P + vec3{0, 0.3, 0}; }); o.from = boom; o.to = boom + 0.25; o.every = 0.008; o.life = 1.7; o.size = 0.5; o.spread = 0.9; o.rise = 0.8; o.vel = {0, 1.2, 0}; o.opacity = 0.75; o.col = "#77737f"; return o; }())); w->add(puff->node);
  w->lateTick([=](double t, World& q) { puff->show(t, q); glow->show(t > boom ? 0 : 0.7 + 0.3 * std::sin(t * 70), P + fuseAt(left(t)), 0.28, q, t * 9); lines->show(t > boom + 0.1 ? 0 : smoothstep(runs, runs + 0.06, t), t, q, {0, 0.25}); });
  const Kick kick{.at = boom, .power = 0.2, .fade = 13}; w->nearShadow = {{0.5, 0.5, 7.2}, 14};
  auto path = cameraPath({{.t = 0, .p = {-1.45, 1.45, 4.5}, .look = vec3{-1.3, 1.18, 7.2}, .fov = 68, .creep = 0.6}, {.t = lit + 0.2, .p = {-2.05, 0.95, 5.35}, .look = P + vec3{0, 0.55, 0}, .fov = 60, .move = 0.55, .creep = 0.3, .ease = "soft"}, {.t = shop + 0.35, .p = {4.4, 1.5, 4.3}, .look = I + vec3{0, 1.15, 0}, .fov = 66, .move = 0.55, .creep = 0.3, .ease = "soft"},
      {.t = safe + 0.35, .p = {-1.2, 1.45, 5.1}, .look = B + vec3{-0.05, 1.2, 0}, .fov = 66, .move = 0.55, .creep = 0.3, .ease = "soft"}, {.t = fuse + 0.25, .p = {-1.95, 1.0, 5.75}, .look = P + vec3{0, 0.62, 0}, .fov = 52, .move = 0.55, .creep = 0.14, .ease = "soft"}, {.t = runs + 0.15, .p = {-1.38, 1.25, 4.9}, .look = B + vec3{-0.22, 1.15, 0}, .fov = 66, .move = 0.55, .creep = 0.5, .ease = "soft"}});
  w->camera = [=](double t, Camera& cam) { path(t, cam); cam.pos += kick(t); }; return w;
}
}
RK_SCENE(hook) { voice = voiceWords(); Film f = joinShots({{"hook", voice.length() + 1.5, hookShot}}); f.captions = voice.captions(9); return f; }
