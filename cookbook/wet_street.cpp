// A street after rain
// The ground mirrors whoever stands on it: feet sharp, heads smeared, lamps as long warm streaks. wetGround() does the ground, realLamps() gives every lamp a pool and a shadow.
// Still raining: {.rain = 1} and .weather = "rain". A polished hall: polishedFloor(*w).
#include "kit.h"
using namespace rk;

RK_SCENE(wet_street) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("street"); w->look.face.cast = "#f3dcc4";
  breathe(*w, {.place = "city", .time = "night"}); w->add(cityStreet());
  for (double x : {-9., -4.9, 0.2, 9.}) w->lamps.push_back({{x, 2.7, 6.7}, hex("#ffc070"), 3.4, 9});            // over the pavement, in front of the shops
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-1.6, WALK_Y, 6.6}, .base = PI / 2})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "stern", .pose = "pockets"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{1.2, WALK_Y, 6.6}, .walk = 1}); leo->blink({0.8, 1.9}); leo->live(*w);
  w->add(parked({{-5.5, 0, 4.35, 0, "#1f4fa8", "sedan"}, {7, 0, 4.35, 0, "#8a1a26", "estate"}})); w->nearShadow = {{0, 0.5, 6}, 14};
  wetGround(*w); realLamps(*w);                                                                                    // after the lamps are in
  w->camera = [](double t, Camera& c) { const double k = smoothstep(0, 2.8, t); c.pos = mix(vec3{0.4, 1.7, -1.2}, vec3{0.9, 1.25, 1.4}, k); c.lookAt({0, 0.95, 7}); c.fov = 62; };   // one push: speeds up, peaks once, slows down
  return f;
}
