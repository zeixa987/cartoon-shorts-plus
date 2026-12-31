// A car that is really wrecked: the metal folds, the bumper hangs, a wheel comes off, glass and paint fly past the lens and stay lying on the road.
//   crash(*w, c, {.t = 1.2, .at = {0, 0.6, 0}, .dir = {1, 0, 0.6}, .post = 0, .wheel = 0, .wheelTo = {1.5, 0, 3}, .lens = lensPlace});
#pragma once
#include "../rk/scene.h"
#include "car.h"
namespace rk {
struct CrashOpt {
  double t = 1;                              // the second of the blow. The car itself is moved by you: it must stand still, or be thrown back, from here on
  vec3 at{0, 0.6, 0};                        // where metal meets the thing, in the world: from here the bits fly
  vec3 dir{0, 0, 1};                         // level direction most bits take: back from what was hit, or toward the lens
  std::string side = "front";               // which end is hit: front, rear, left (driver), right
  double depth = 1.1;                        // metres pushed in. 0.35 a bump in traffic, 0.8 bad, 1.3 round a tree
  double post = 99;                          // hit by something narrow (tree, pole): how far it is from the middle of that end, metres. 99 = flat (wall, other car)
  bool bumper = true;                        // hangs by one end and swings
  int wheel = -1; vec3 wheelTo{1.5, 0, 2.5}; // the wheel that comes off (0, 1 front, 2, 3 rear; right side first) and where it falls over. -1 = none
  int bits = 130; double power = 1;          // glass, paint, plastic, and how hard they fly
  std::optional<vec3> lens; int close = 7;   // place of the camera at the blow, and how many large pieces tumble past it
  double smoke = 1, dust = 1;                // 0 = none. Smoke climbs out of the bonnet until the end of the shot
  double ground = 0, seed = 1;
};
/** Call once, after the car is in the world. Everything is a function of the time: any frame can be drawn on its own. Leaves its sounds (hit, clang, debris) for "auto". */
void crash(World& w, std::shared_ptr<Car> c, CrashOpt o);
}  // namespace rk
