// Headlights in the dark, camera on the car
// `brightNight` keeps the night blue and readable. `headlightBeams` makes the light of a car visible in the air and puts it on the road. `chaseCam` hangs behind something that moves and lags a little, so a start and a bend are felt.
#include "kit.h"
using namespace rk;

RK_SCENE(night_beams) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("street"); breathe(*w, {.place = "city", .time = "night"}); w->add(cityStreet());
  for (double x : {-8.0, 6.0, 20.0}) w->lamps.push_back({{x, 4.6, 6.0}, hex("#ffcf7a"), 1.6, 12}); wetGround(*w); realLamps(*w);
  auto c = w->keep(car({.type = "sedan", .col = "#2f8f4e"})); w->add(c->node); auto at = [](double t) { return vec3{-9 + 1.1 * t * t, 0, 1.6}; };
  w->tick([=](double t, World&) { const vec3 p = at(t); c->put(p.x, 0, p.z, 0); w->nearShadow = {p, 14}; }); headlightBeams(*w, c, 1.2, 0.5);
  deepLook(*w); brightNight(*w); w->camera = chaseCam(at, {8.4, 1.15, 3.6}, {1.9, 0.75, 0}, 60);
  return f;
}
