// Inside: a room, what stands in it, and lamps that really light it. Metres, floor at y = 0. Every piece stands at `at` (its foot), front along +z, turned by `turn`.
#pragma once
#include "../rk/scene.h"
#include "people.h"

namespace rk {
struct RoomLamp { vec3 at; double k = 1; std::string col = "#ffcf7a"; double reach = 9; bool shadow = true; };  // k 1 = a table lamp, 2 = a big one under the ceiling, 0.5 = a candle
/** The lamps become the light of the room: warm pools, people bright on the lamp's side, real shadows away from it (up to four lamps with shadow, eight in all). aim = where the people are.
 *  The fill leans to cyan and the lamps to yellow, because orange lamps on blue fill add up to purple. night 1 = only the lamps, 0 = daylight still there. Call after the look and breathe(). Lamps already in w->lamps stay. */
void roomLight(World& w, const std::vector<RoomLamp>& lamps, vec3 aim, double night = 0.8);

struct RoomOpt { double w = 9, d = 7, h = 3.6; std::string wall = "#c9b48c", floor = "#8a5a3c", trim = "#f2ead8"; Pat walls = Pat::Paint, ground = Pat::Planks; std::vector<std::array<double, 4>> windows; bool ceiling = true, sides = true; };  // windows: holes in the back wall {x0, y0, x1, y1}
/** Back wall at z = -d / 2, side walls, floor, ceiling with beams. Open toward +z, where the camera stands. */
N roomShell(const RoomOpt& o = {});
/** A lamp to see, and the place its light comes from: hand `light` to roomLight. */
struct LampPiece { N node; vec3 light; };
LampPiece tableLamp(vec3 at, const std::string& shade = "#ffd68a", double h = 0.5);
LampPiece hangingLamp(vec3 from, double drop = 1.1, const std::string& shade = "#d8432e");   // from = the hook at the ceiling
LampPiece wallTorch(vec3 at, double turn = 0);
N table(vec3 at, vec3 size = {1.9, 0.78, 0.85}, const std::string& wood = "#9a6a42", double turn = 0);   // size.y = height of the top
N chair(vec3 at, double turn = 0, const std::string& wood = "#7a4a30");                                  // seat at 0.46 m
N bookcase(vec3 at, vec3 size = {1.5, 2.2, 0.35}, double turn = 0, double seed = 1);
N column(vec3 at, double h = 3.6, double r = 0.22, const std::string& col = "#b8342f");
N door(vec3 at, double turn = 0, const std::string& col = "#7a4a30");
N rug(vec3 at, double w = 3, double d = 2, const std::string& col = "#a8322c", const std::string& edge = "#e8b84a");
N picture(vec3 middle, double w, double h, Tex painting, double turn = 0);                               // framed, hangs on a wall

/** Many people in the same clothes who are not clones: `faces` different heads (hair, beard, glasses, brows, build, height) under one uniform. */
struct CrowdOpt { std::string name = "guard"; int faces = 8; double base = 0; std::string face = "content", pose = "stand"; double seed = 1, density = 2; };
struct Crowd {
  std::vector<std::shared_ptr<Actor>> all;
  /** The same key for everybody, each a little later than the one before: nobody reacts in step. spread = seconds between the first and the last. */
  Crowd& key(Key k, double spread = 0.35);
  void live(World& w);                        // once, after the last key
};
Crowd crowd(World& w, const std::vector<vec3>& places, const Outfit& uniform, CrowdOpt o = {});
}  // namespace rk
