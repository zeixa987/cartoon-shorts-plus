// The warship and its captain for the storm in Blender. Only the ship, the people and the lamps come from here: sea, wave, rain and sky are made in storm.py.
#include "kit.h"
#include "models/warship.h"
using namespace rk;
namespace {
std::shared_ptr<World> storm() {
  dress("skipper", {.face = "old", .hair = "short", .hat = "captain", .beard = "beard", .top = "coat", .topColor = "#f4b822", .pants = "long"});
  auto w = std::make_shared<World>("country"); Look L = look("night"); L.sat = 1.12; L.lift = 0; w->look = L; w->sun({-0.45, 0.62, 0.62}); breathe(*w, {.place = "sea", .time = "night", .strength = 0.5});
  auto s = w->keep(warship("207")); w->add(s->node); s->show(0.4); for (auto& p : s->puffs) p->node->visible = false;
  s->turrets[0].node->rot = euler(0, 0.95, 0); s->turrets[0].guns->rot = euler(0, 0, 0.22); s->turrets[1].node->rot = euler(0, 0.75, 0); s->turrets[1].guns->rot = euler(0, 0, 0.34);
  Mat iron = surf("#20262f", {.pattern = Pat::None, .ink = 0}), glow = surf("#ffd08a", {.pattern = Pat::None, .ink = 0, .emit = 3, .emitCol = "#ffb866"}), lit = surf("#ffcf80", {.pattern = Pat::None, .ink = 0, .emit = 1.6, .emitCol = "#ffb45e"});
  auto lantern = [&](vec3 p, double foot, double k, double reach) {
    if (foot > 0) { s->node->add(bar({p.x - 0.32, p.y - foot, p.z}, {p.x - 0.32, p.y + 0.42, p.z}, 0.07, iron, true)); s->node->add(bar({p.x - 0.35, p.y + 0.4, p.z}, {p.x + 0.04, p.y + 0.4, p.z}, 0.05, iron, true)); }
    N g = mesh(cylinderGeo(0.11, 0.13, 0.26, 16), glow, p); g->cast = false; s->node->add(g); s->node->add(mesh(coneGeo(0.21, 0.16, 16), iron, p + vec3{0, 0.22, 0})); s->node->add(mesh(cylinderGeo(0.16, 0.16, 0.05, 16), iron, p + vec3{0, -0.16, 0})); w->lamps.push_back({p, hex("#ffb45e"), k, reach}); };
  lantern({26.6, 8.55, 1.9}, 1.95, 2.6, 14); lantern({24.2, 8.1, -2.9}, 2.0, 3.0, 14); lantern({15.6, 7.6, 4.3}, 2.4, 3.2, 14); lantern({6.9, 9.6, 3.4}, 0, 3.0, 13); lantern({6.9, 9.6, -3.0}, 0, 3.0, 13);
  for (int z = -1; z <= 1; z++) s->node->add(box({0.06, 0.62, 0.52}, {4.82, 8.8, z * 0.95}, lit)); for (double z = -1.12; z <= 1.2; z += 0.75) s->node->add(box({0.05, 0.7, 0.55}, {4.03, 13.45, z}, lit));
  auto a = w->keep(std::make_shared<Actor>("skipper", ActorOpt{.at = {27.9, 6.74, 0.12}, .base = PI / 2 - 0.2})); s->node->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "terror", .pose = "armsUp"}); a->live(*w); w->nearShadow = {{24, 8, 0}, 24, 120};
  w->camera = cameraPath({{.t = 0, .p = {31.6, 8.35, 0.7}, .look = vec3{18, 10.6, -0.6}, .fov = 74}}); return w;
}
}
RK_SCENE(storm) { return joinShots({{"storm", 2, storm}}); }
