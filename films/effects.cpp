// Effects with depth, one short shot each: explosion by day, by night, smoke, camp fire, lightning. See reference/effects.md.
#include "kit.h"
using namespace rk;
namespace {
std::shared_ptr<World> base(const char* look) { auto w = std::make_shared<World>(look); breathe(*w, {.place = "city", .time = std::string(look) == "street" ? "night" : "day"}); w->add(cityStreet()); return w; }
std::shared_ptr<Actor> man(World& w, vec3 at) { auto a = w.keep(std::make_shared<Actor>("ivy", ActorOpt{.at = at, .base = 0})); w.add(a->node); a->key({.t = 0, .dur = 0, .face = "terror", .pose = "armsUp"}); a->live(w); w.nearShadow = {{at.x, 0.5, at.z}, 14}; return a; }
std::shared_ptr<World> blastShot() { auto w = base("cityDay"); man(*w, {-1.3, 0, 1.5}); explode(*w, {1.5, 0.6, -4}, 0.2, 2.6, {-1.3, 0.8, 1.5}); w->camera = cameraPath({{.t = 0, .p = {0, 1.6, 6.5}, .look = vec3{0, 2.2, -3}, .fov = 70}}); return w; }
std::shared_ptr<World> nightShot() { auto w = base("street"); man(*w, {-1.3, 0, 1.5}); lightFromFire(*w, 0.3, 0.7); explode(*w, {1.5, 0.6, -4}, 0.2, 2.6, {-1.3, 0.8, 1.5}); w->camera = cameraPath({{.t = 0, .p = {0, 1.6, 6.5}, .look = vec3{0, 2.2, -3}, .fov = 70}}); return w; }
std::shared_ptr<World> smokeShot() { auto w = base("cityDay"); man(*w, {-1.3, 0, 1.5}); smokeColumn(*w, {1.2, 0, -5}, {4, 13, -7}, 0.6, 2.4, "#3a383c", "#ff6a20"); w->camera = cameraPath({{.t = 0, .p = {0, 1.6, 6.5}, .look = vec3{0, 2.9, -3}, .fov = 74}}); return w; }
std::shared_ptr<World> campShot() { auto w = base("street"); man(*w, {-1.2, 0, 0.6}); lightFromFire(*w, 0.3, 0.7); fire(*w, {.from = {0.7, 0.0, 0.2}, .via = {0.7, 0.6, 0.2}, .to = {0.75, 1.35, 0.2}, .r0 = 0.34, .r1 = 0.08, .speed = 0.14}, {-1.2, 0.8, 0.6}); w->camera = cameraPath({{.t = 0, .p = {0, 1.4, 4.6}, .look = vec3{-0.1, 1.1, 0}, .fov = 66}}); return w; }
std::shared_ptr<World> boltShot() { auto w = base("street"); lightning(*w, {14, 70, -70}, {4, 0, -48}, 0.2, 0.7, 3); w->camera = cameraPath({{.t = 0, .p = {0, 1.6, 6.5}, .look = vec3{0, 5, -10}, .fov = 74}}); return w; }
}
RK_SCENE(effects) { return joinShots({{"day", 3, blastShot}, {"night", 3, nightShot}, {"smoke", 2, smokeShot}, {"camp", 2, campShot}, {"bolt", 1, boltShot}}); }
