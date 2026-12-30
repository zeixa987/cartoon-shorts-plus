// The materials of kit/stuff.h on balls, in three lights: day, night, next to a fire.
#include "kit.h"
using namespace rk;
namespace {
void shelf(World& w) {
  const char* names[] = {"gold", "steel", "copper", "carPaint", "plastic", "rubber", "scales", "leather", "cloth", "wood", "polishedWood", "marble", "rock", "porcelain", "slime"};
  for (int i = 0; i < 15; i++) w.add(mesh(sphereGeo(0.42, 64, 40), stuff(names[i]), {(i % 3 - 1) * 0.98, 0.42 + (4 - i / 3) * 0.92, 0}));
  w.add(box({3.4, 0.1, 1.6}, {0, -0.05, 0}, stuff("concrete"))); w.nearShadow = {{0, 2.2, 0}, 9};
  w.camera = cameraPath({{.t = 0, .p = {0, 2.35, 6.6}, .look = vec3{0, 2.2, 0}, .fov = 48}});
}
std::shared_ptr<World> dayShot() { auto w = std::make_shared<World>("cityDay"); w->sun({0.6, 0.75, 0.6}); breathe(*w, {.place = "field"}); shelf(*w); return w; }
std::shared_ptr<World> nightShot() { auto w = std::make_shared<World>("street"); breathe(*w, {.place = "field", .time = "night"}); shelf(*w); w->lamps.push_back({{-3, 4.6, 3.4}, hex("#ffd9a0"), 9, 16}); return w; }
std::shared_ptr<World> fireShot() { auto w = std::make_shared<World>("firelight"); breathe(*w, {.place = "field", .time = "night"}); shelf(*w); lightFromFire(*w, 0.3, 0.7); fire(*w, {.from = {2.7, 0, 1.6}, .via = {2.7, 0.7, 1.6}, .to = {2.75, 1.7, 1.6}, .r0 = 0.34, .r1 = 0.08, .speed = 0.14}, {0, 1.5, 0}); return w; }
}
RK_SCENE(stuff) { return joinShots({{"day", 1, dayShot}, {"night", 1, nightShot}, {"fire", 1, fireShot}}); }
