// A crash you believe
// `crash` folds the end that is hit, hangs the bumper, throws the wheel, glass and paint, some of it past the lens, and leaves it all lying there. You move the car: fast until the blow, then a short shove back.
// The camera is one flight without a cut (`cameraFlight`): almost still while the car comes, then down to what is left. `kicked` adds the blow.
#include "kit.h"
using namespace rk;

RK_SCENE(car_crash) {
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city", .time = "morning"}); brightDay(*w); w->add(cityStreet());
  const double T = 1.2; const vec3 lens{0.5, 1.6, 5.2};
  auto red = w->keep(car({.type = "sedan", .col = "#c8202c"})); w->add(red->node); auto van = w->keep(car({.type = "van", .col = "#e8e4d8"})); w->add(van->node);
  w->tick([=](double t, World&) { const double q = std::max(0.0, t - T), back = 1 - std::exp(-7 * q); red->put(t < T ? -2.45 - 15 * (T - t) : -2.45 - 0.35 * back, 0, 1.6, 0.10 * back); red->brakelights(t > T - 0.25); van->put(2.5 + 0.55 * back, 0, 1.6, PI + 0.07 * back); });
  crash(*w, red, {.t = T, .at = {0, 0.65, 1.6}, .dir = {0.1, 0, 1}, .depth = 0.8, .wheel = 0, .wheelTo = {-0.6, 0, 3.3}, .lens = lens});
  crash(*w, van, {.t = T, .at = {0, 0.65, 1.6}, .dir = {0.1, 0, 1}, .depth = 0.35, .bits = 40, .smoke = 0, .dust = 0, .seed = 2});
  w->nearShadow = {{0, 0.5, 2.5}, 13};
  w->camera = kicked(cameraFlight({{.t = 0, .p = {0.5, 1.75, 5.5}, .look = vec3{-1.2, 0.9, 1.6}, .fov = 74}, {.t = T, .p = {0.5, 1.65, 5.3}, .look = vec3{-0.3, 0.8, 1.6}, .fov = 74}, {.t = 2.1, .p = {1.5, 1.15, 4.7}, .look = vec3{-1.2, 0.75, 1.5}, .roll = 0.03, .fov = 60}, {.t = 4, .p = {1.1, 1.05, 4.4}, .look = vec3{-1.5, 0.8, 1.5}, .fov = 58}}), {.at = T, .power = 0.10});
  return f;
}
