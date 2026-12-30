// The captain turns once round his own axis on the foredeck, then looks behind him and comes back startled. Shows Key::turn.
#include "kit.h"
#include "models/warship.h"
using namespace rk;
RK_SCENE(captain_turn) {
  Film f; f.to = 8.2; auto w = f.world = std::make_shared<World>("country"); w->sun({0.55, 0.62, 0.62}); breathe(*w, {.place = "sea", .strength = 0.35}); w->look.lift = 0; w->look.sat = 1.12;
  sea(*w, 11, "#7fa6b8"); auto s = w->keep(warship("207")); w->add(s->node); for (int k : {0, 1}) s->turrets[k].node->rot = euler(0, 1.2, 0);      // guns to the other side, out of the picture
  w->tick([=](double t, World&) { s->show(t + 20); });
  const vec3 P{23.4, shipDeckY(59.4 / 72), 1.2}; auto a = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = P, .base = PI / 2})); s->node->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .turn = 0});
  a->key({.t = 0.5, .dur = 4.0, .ease = "soft", .turn = 2 * PI});                                              // once round, slowly
  a->key({.t = 5.0, .dur = 0.12, .face = "suspicious", .gaze = vec2{0.9, 0}}).key({.t = 5.08, .dur = 0.3, .yaw = 0.8}).key({.t = 5.2, .dur = 0.55, .turn = 3 * PI}).key({.t = 5.45, .dur = 0.3, .gaze = vec2{0, 0}, .yaw = 0});   // eyes, head, then the body
  a->key({.t = 6.5, .dur = 0.4, .ease = "back", .turn = 4 * PI}).key({.t = 6.62, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = 7.4, .dur = 0.1, .face = "grin"}).key({.t = 7.4, .dur = 0.2, .ease = "back", .pose = "hipsHands"});
  a->blink({0.3, 4.75}); a->live(*w); w->nearShadow = {P, 14, 90};
  w->camera = cameraPath({{.t = 0, .p = P + vec3{3.3, 1.3, 1.0}, .look = P + vec3{0, 0.98, 0}, .fov = 50}, {.t = 0.5, .p = P + vec3{2.85, 1.25, 0.95}, .look = P + vec3{0, 0.98, 0}, .fov = 50, .move = 6, .ease = "soft"}});
  return f;
}
