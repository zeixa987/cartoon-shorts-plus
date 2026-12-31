// Light that can be seen in the air: shafts of sun, dust that glitters in them, beams of headlights, and a sunny day that really shines.
#pragma once
#include "../rk/scene.h"
#include "car.h"
namespace rk {
/** A bright day with an edge of light round everybody: stronger sun, warm light from behind, more glow. Call it after look, sun and breathe. k = 1 full. */
void brightDay(World& w, double k = 1);
/** A night one can see in: deep blue instead of black, houses and trees stay readable, lamps and headlights glow against it. Call it last, after realLamps and deepLook. */
void brightNight(World& w, double k = 1);
/** Shafts of sun that come down through leaves, a window, a hole in the roof. at = middle of the place they land on, half = how far they are spread along x and z, high = metres from the ground to where they begin.
 *  They lean like the sun does, but never flatter than 40 degrees. dust = number of glittering motes. k = strength: 0.6 outdoors in the sun, 1 in a dark room. */
struct ShaftOpt { vec3 at; vec2 half{3.5, 1.6}; double high = 5; int count = 9; double k = 0.8, width = 0.6; int dust = 80; std::string col = "#ffe9a8"; double seed = 1; };
void sunShafts(World& w, ShaftOpt o);
/** Headlights whose beams are seen in the air and that light the road in front of the car: dusk, night, rain, fog. Follows the car. Uses one of the eight lamps. k = 1 normal, 1.6 main beam. from, to = the seconds they burn. */
void headlightBeams(World& w, std::shared_ptr<Car> c, double k = 1, double from = -1, double to = 1e9);
/** Figures with volume, like clay instead of paper: one side of head, hair, body and hands sinks into dusk, a warm edge of light runs along it, the hair throws shade on the forehead. Skin stays white where the light lands. k = 0 off (paper, as in all older films), 1 full. Call it last, after everything that sets the faces. rim "" = by itself: warm in the sun, moon blue when the light is blue. */
void roundPeople(World& w, double k = 1, const std::string& rim = "", const std::string& dusk = "#7f6fb0");
}  // namespace rk
