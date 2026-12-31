// One camera, no cut: a smooth flight through many places, a camera that hangs behind something fast, and the blow that shakes either of them.
#pragma once
#include "../rk/scene.h"
#include "blast.h"
namespace rk {
using CameraMove = std::function<void(double, Camera&)>;
/** Flies through ALL stops without halting at any: speed never jumps. .t = the second it is there, .p, .look, .fov, .roll; .move, .ease, .via are not used. soft = seconds over which corners are rounded. After the last stop it creeps on (.creep metres a second, 0.08 if not given).
 *  Times come from the words: put a stop on the word that names what must be seen. The idea of a spline through timed stops comes from NoCodeHack's animation-engine. */
CameraMove cameraFlight(std::vector<Stop> stops, double soft = 0.13);
/** Hangs on something that moves: path(t) = its place. offset and look are metres from it in world axes. lag = seconds it lags behind, so that a start, a bend and a stop are felt. */
CameraMove chaseCam(std::function<vec3(double)> path, vec3 offset, vec3 look = {0, 0.8, 0}, double fov = 60, double lag = 0.22);
/** The same camera with a blow in it: w->camera = kicked(cameraFlight({...}), {.at = 1.2, .power = 0.12}); */
CameraMove kicked(CameraMove m, Kick k);
}  // namespace rk
