// Three crowds from models/npc.h side by side: one page for each film number, twelve people on a page.
#include "kit.h"
#include "models/npc.h"
using namespace rk;
namespace {
std::shared_ptr<World> page(int film) {
  auto w = std::make_shared<World>("golden"); w->sun({0.4, 0.75, 0.75}); breathe(*w, {.place = "room"}); w->rich = false;
  N bg = mesh(planeGeo(9, 9), surf("#1f7a6c", {.unlit = true}), {0, 2, -6}); bg->cast = false; w->add(bg);
  for (int i = 0; i < 12; i++) { const int r = i / 4; const vec3 p{(i % 4 - 1.5) * 0.85, 1.85 * r, -1.5 * r}; if (i % 4 == 0) w->add(box({3.8, 0.06, 1.0}, {0, p.y - 0.03, p.z}, surf("#7a5232", {.pattern = Pat::Planks}))); auto a = w->keep(std::make_shared<Actor>(npc(film, i), ActorOpt{.at = p})); w->add(a->node); a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"}); a->live(*w); }
  w->camera = [](double, Camera& c) { c.pos = {0, 2.7, 11}; c.fov = 36; c.lookAt({0, 2.6, 0}); }; return w; }
}
RK_SCENE(npc) { std::vector<Shot> s; for (int f : {5, 6, 7, 8}) s.push_back({"film" + std::to_string(f), 2, [f] { return page(f); }}); return joinShots(s); }
