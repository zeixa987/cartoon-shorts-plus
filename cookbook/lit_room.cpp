// A room lit by its own lamps
// roomLight makes the lamps the light of the room: warm pools, a bright and a dark side on the person, real shadows on wall and floor.
#include "kit.h"
using namespace rk;
RK_SCENE(lit_room) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  N set = group(); set->add(roomShell({.windows = {{0.9, 1.1, 2.3, 2.6}}})); set->add(table({0, 0, 0.35}), bookcase({-2.6, 0, -3.35}), rug({0, 0, 0.6}), chair({1.8, 0, -0.6}, -0.6), door({-1.0, 0, -3.38}));
  auto lamp = tableLamp({-0.62, 0.78, 0.3}); auto top = hangingLamp({1.3, 3.6, -1.2}, 1.0); set->add(lamp.node, top.node); set->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 20), surf("#d8432e"), {0.27, 0.84, 0.42}));
  w->add(bake(set)); roomLight(*w, {{lamp.light, 0.55}, {top.light, 0.9}}, {0, 1, -0.6});
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-1.6, 0, -0.45}, .cast = true})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed"}).key({.t = 0.1, .dur = 2.6, .at = vec3{1.4, 0, -0.45}, .walk = 1}); leo->live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.25, 1.5, 3.3}, .look = vec3{0, 1.3, 0}, .fov = 68, .creep = 0.14}}); return f;
}
