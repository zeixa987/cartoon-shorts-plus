// Sun, moon, sky and air that go round the clock: for a look at the light of a set, a time lapse, or "the next morning".
#pragma once
#include "../rk/scene.h"
namespace rk {
/** Light from hour `from` to hour `to` (24 h clock, 30 = 6 the next morning) while the shot runs `seconds`. Sun rises on the right, sets on the left, then the moon. night: called with 0 (day) .. 1 (night) for lamps and lava. Call it after look and breathe. */
void dayCycle(World& w, double seconds, double from = 6, double to = 30, std::function<void(World&, double night)> night = {});
}
