// A lived-in place: a village house with real tiles, frames and things people use, trodden ground, leaves near the lens, and a lens that stays on the speaker.
#pragma once
#include "../rk/scene.h"
#include "fly.h"
namespace rk {
/** Village house, front toward +z, porch 1.7 deep in front of the wall. Every roof tile is a shape of its own. at = middle of the house on the ground, wide = along x. close = false: no small things on the porch (houses further back). */
struct HouseOpt { vec3 at; double turn = 0, wide = 7, deep = 4.6, high = 2.85; std::string wall = "#7fb8a4", foot = "#3f6f66", trim = "#f2e6c8", wood = "#7a4526", roof = "#c0542e", shutter = "#2f6f86"; int seed = 1; bool close = true; };
N villageHouse(HouseOpt o);
/** Surfaces with age, for walls and anything big. col = the paint or the brick. Upright boards: grain, knots, nails, paint gone near the ground. Bricks: every one its own red, broken corners, pale mortar, moss at the foot. */
Mat oldBoards(const std::string& col = "#a5342a", double board = 0.19);
Mat oldBricks(const std::string& col = "#a4513a");
/** Old barn, front (the big door) toward +z, bent roof with a shingle for every shingle, hay door above, beams, lantern, tools, hay. brick = true: walls of old brick up to the roof, boards in the gable. */
struct BarnOpt { vec3 at; double turn = 0, wide = 7, deep = 9, high = 3.3; std::string wall = "#a5342a", trim = "#e8dcc4", roof = "#6a5546"; bool brick = false; int seed = 1; bool close = true; };
N barn(BarnOpt o);
/** Ground people walk on every day: darker trodden patches, fine cracks, pebbles, twigs, dry leaves, grass in clumps, a few flowers. at = middle, y = height of the ground, half = reach along x and z. clear = {x, z, radius}: no grass there (where people stand). */
struct GroundOpt { vec3 at; vec2 half{5, 3}; double grass = 1, stones = 1; std::vector<vec3> clear; int seed = 3; };
N liveGround(GroundOpt o);
/** Spots of shade as if a tree stood behind the camera. clear = {x, z, radius} stays sunny (faces and what must be read). */
void leafShade(World& w, vec3 at, vec2 half, std::vector<vec3> clear = {}, double k = 1, int seed = 5);
/** Leaves on the edge of the picture close to the lens, for a camera that stands at eye and looks at look. side -1 = left, 1 = right, 0 = both. The camera glides past them when it moves. Use with lensOn. */
N nearLeaves(vec3 eye, vec3 look, double fov = 48, int side = 0, int seed = 1);
/** The lens stays sharp on who(t) while the camera moves; what is nearer or further goes soft. Call it AFTER w.camera is set. k 0.9 = clear, 0.5 = slight (wide shots), keep = metres before and behind that stay sharp. */
void lensOn(World& w, std::function<vec3(double)> who, double k = 0.9, double keep = 0.8);
/** One move toward a speaker: starts low and to the side with things passing close to the lens, leans into the bend, settles in front after `seconds` and then creeps. from = where it starts, stop = where it settles, face = what it looks at in the end. */
CameraMove arriveAt(vec3 from, vec3 stop, vec3 face, double seconds = 1.6, double fov = 48, double begin = 0);
}  // namespace rk
