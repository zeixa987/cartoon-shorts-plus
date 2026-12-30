// Ground that shines and lamps that are real: a street after rain, a polished floor, a warm pool and a shadow under every lamp.
#pragma once
#include "../rk/scene.h"
namespace rk {
/** at: heights of the ground, at most two. puddles: share of standing water. rain: rings of drops, 1 = it is raining hard (rain in the air comes from breathe()). */
struct WetOpt { std::vector<double> at{0, 0.15}; double k = 1, puddles = 0.45, rough = 0.22, rain = 0; };
/** The street after rain or in it. Mirrors everybody and everything that stands on it. wetGround(*w); wetGround(*w, {.rain = 1}); wetGround(*w, {.at = {0}}); */
void wetGround(World& w, const WetOpt& o = {});
/** A clean stone or wooden floor indoors: mirrors softly, keeps its colour, has no puddles. Rugs: surf(..., {.soak = 0}). */
void polishedFloor(World& w, double y = 0, double k = 0.55, double rough = 0.3);
/** Every lamp in w.lamps lights glossy things and throws a real shadow (downward and round it, as from a street lamp or a ceiling lamp), and shade leans to violet. Call it when all the lamps are in. Lamps that already look somewhere keep that. */
void realLamps(World& w, double violet = 0.6);
/** Volume and depth, like a film picture: the people stay as they are drawn; bricks, planks and slabs stand out, painted things catch the light, corners go dark, colours are full, lights warm and shade cool.
 *  Call it last, after look, breathe, roomLight and realLamps. k = 0.6 is mild, 1 the full look. */
void deepLook(World& w, double k = 1);
}  // namespace rk
