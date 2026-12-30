// A hall with forty guards who are not clones
// crowd() puts eight different heads under one uniform and lets nobody react in step.
#include "kit.h"
#include "shelf/lantern.h"
using namespace rk;
RK_SCENE(hall) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  N set = group(); set->add(roomShell({.w = 10, .d = 16, .h = 4.6, .wall = "#7a4a3a", .floor = "#8a7a68", .ground = Pat::Paving, .sides = false}), rug({0, 0, -1}, 1.9, 12)); std::vector<RoomLamp> lamps;
  for (int s : {-1, 1}) for (double z : {-5.5, -2.5, 0.5}) set->add(column({s * 2.75, 0, z}, 4.6));
  for (double z : {-5.0, -2.0, 1.0}) { N l = lantern("#e8a03a"); l->pos = {0, 4.3, z}; set->add(l); lamps.push_back({{0, 3.45, z}, 1.5, "#ffcf7a", 9}); }   // the light hangs under the lantern
  w->add(bake(set)); roomLight(*w, lamps, {0, 0, -2.5});
  std::vector<vec3> spots; for (int s : {-1, 1}) for (int row = 0; row < 10; row++) for (int k = 0; k < 2; k++) spots.push_back({s * (1.35 + k * 0.75), 0, -6.6 + row * 0.95 + k * 0.4});
  Crowd c = crowd(*w, spots, {.hat = "captain", .hatColor = "#22407a", .hatColor2 = "#e0ac3e", .top = "jacket", .topColor = "#2f5a9a", .topColor2 = "#e0ac3e", .sleeves = "long", .pants = "long", .pantsColor = "#22304a"});
  c.key({.t = 1.0, .dur = 0.1, .face = "shock", .pop = 1}, 0.5); c.live(*w);
  w->camera = cameraPath({{.t = 0, .p = {0.35, 1.9, 4.6}, .look = vec3{0, 1.45, -4}, .fov = 68, .creep = 0.25}}); return f;
}
