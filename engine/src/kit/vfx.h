// Fire, smoke, steam, vapour, water and sparks. Everything is a pure function of the time, like kit/blast.h: any frame can be drawn on its own.
//   auto smoke = w->keep(std::make_shared<Smoke>(SmokeOpt{...}));   w->add(smoke->node);
//   w->lateTick([=](double t, World& q) { smoke->show(t, q); });      // lateTick: the clouds turn to the lens
#pragma once
#include "../rk/scene.h"

namespace rk {
/** How much light gets to a place in the air: white by day, dark at night, orange next to a fire. Painted clouds are tinted with it in films that burn or have real lamps (w.rich). */
color airLight(const World& w, vec3 at);
/** Clouds that leave a place one after the other, drift, grow and dissolve. path = where the place is at a time (a thing that flies away leaves a trail). */
struct SmokeOpt {
  std::function<vec3(double)> path; double from = 0, to = 1e9;   // clouds are born while from <= t <= to. from may lie before 0: then there is smoke in the first picture
  double every = 0.05, life = 1.6;                               // seconds between two clouds, seconds one lives
  double size = 0.5, grow = 3;                                   // width at birth in metres, how many times wider at the end
  vec3 vel{0, 0, 0}; double drag = 1.5;                          // speed at birth (metres a second) and how fast the air stops it (per second)
  double spread = 0.4, rise = 0.5;                               // metres sideways, metres a second upward
  std::string col = "#ffffff"; double opacity = 0.9, seed = 1, squash = 0.9, ragged = 1;  // ragged: 0 = stays a tight ball, 1 = torn to wisps
};
/** Ready mixtures; change any field afterwards. "exhaust" thick white behind an engine; "contrail" a thin line from a wing tip; "steam" low and wide over a hot deck; "chimney" grey, climbs; "fire" dark smoke; "breath" a small puff. */
SmokeOpt smokeLike(const std::string& kind, std::function<vec3(double)> path);
struct Smoke {
  N node; SmokeOpt o;
  explicit Smoke(SmokeOpt o);
  void show(double t, const World& w);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** The flame of a jet or a rocket. Hang `node` on the engine: it starts at 0, 0, 0 and points along -x. */
struct FlameOpt { double length = 4, width = 0.45; int tongues = 3; std::string hot = "#fff3b8", mid = "#ffb62e", edge = "#ff6a1c", haze = "#cfc4ff"; double seed = 1; };
struct Flame {
  N node; FlameOpt o;
  explicit Flame(FlameOpt o = {});
  void show(double t, double power = 1);     // power 0 = out, 1 = full. It flickers by itself
 private:
  struct Tongue { N n; double len, w; int layer, k; }; std::vector<Tongue> all;
};

/** A ring of vapour that opens round something very fast. normal = the direction of flight. */
struct VapourOpt { vec3 at, normal{1, 0, 0}; double start = 0, radius = 5, puff = 1.2, life = 1; std::string col = "#ffffff"; double opacity = 0.75; std::function<vec3(double)> path; };  // path: where the middle is at a time, if the ring moves
struct Vapour {
  N node; VapourOpt o;
  explicit Vapour(VapourOpt o);
  void show(double t, const World& w);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** A closed ceiling (or floor) of cloud, and the round hole something punches into it. */
struct CloudDeckOpt {
  vec3 at{0, 40, 0}; vec2 half{26, 40}; double puff = 9;          // middle, half size along x and z, width of one cloud
  double open = 1e9, hole = 9;                                   // the second it bursts open, radius of the hole at the end
  vec2 centre{0, 0};                                             // of the hole, from the middle
  std::string col = "#aeb4cc", rim = "#ffffff"; double seed = 1;   // the ceiling and the bright edge of the hole
};
struct CloudDeck {
  N node; CloudDeckOpt o;
  explicit CloudDeck(CloudDeckOpt o);
  void show(double t, const World& w);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** Rays of light round a place, turning slowly: glory, a win, the sun behind a hole in the clouds. */
struct Rays {
  N node;
  explicit Rays(int count = 16, const std::string& col = "#ffffff");
  void show(double k, vec3 at, double size, const World& w, double turn = 0);
 private:
  Mat mat;
};

/** Comic lines that shoot in from the edges of the picture toward a face: one shout, one shock, half a second at most. Call show in lateTick. k = 0 none .. 1 full. */
struct FocusLines {
  N node;
  explicit FocusLines(int count = 34, const std::string& col = "#ffffff");
  void show(double k, double t, const World& w, vec2 middle = {0, 0.1});   // middle of the lines in the picture: -1..1 across and up
 private:
  Mat mat;
};

/** White lines of air that rush past: speed in the open. at = middle of the box they fill, vel = metres a second. */
struct WindLinesOpt { vec3 at, half{8, 6, 8}, vel{-60, 0, 0}; int count = 40; double length = 2.6, thick = 0.022, opacity = 0.55, seed = 1; };
struct WindLines {
  N node; WindLinesOpt o;
  explicit WindLines(WindLinesOpt o);
  void show(double t, double k = 1);         // k = 0 none .. 1 all
 private:
  Mat mat;
};

/** Something falls into the water: a crown, drops and foam. size = height of the crown in metres. */
struct SplashOpt { vec3 at; double start = 0, size = 1.5; std::string col = "#ffffff", water = "#bfe6f2"; double seed = 1; };
struct Splash {
  N node; SplashOpt o;
  explicit Splash(SplashOpt o);
  void show(double t, const World& w);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};

/** Glowing sparks that spray, fall and bounce once. to > start: they keep coming, as from a grinder. */
struct SparksOpt { vec3 at, dir{0, 1, 0}; double start = 0, to = -1; int count = 46; double speed = 6, cone = 0.8, life = 0.7, thick = 0.02, ground = 0; std::string col = "#ffb53a"; double seed = 1;
  vec3 half{}, wind{}; double drag = 0, swirl = 0; };          // half: they are born anywhere in this box. drag > 0: light things that the air stops and carries along (wind, metres a second, y = rising). swirl: metres they are whirled about
struct Sparks {
  N node; SparksOpt o;
  explicit Sparks(SparksOpt o);
  void show(double t);
};

// ------------------------------------------------------------------ fire, smoke and explosions with depth (rk::Volume), together with the light they throw. Call once while the scene is built, after the lamps of your own.
/** Burns, lights what is around it, flickers, and throws real shadows toward `aim` (the person or thing it matters to). power 1 = as bright as a fire of that size. A dragon, a flame thrower, a torch (.pool = 0, short), a camp fire (from a little below to, .r0 = .r1). */
void fire(World& w, Volume v, vec3 aim, double power = 1);
/** Thick smoke that climbs from a place: chimney, wreck, volcano. r0, r1 = radius at the bottom and at the top. glow = colour from below. */
void smokeColumn(World& w, vec3 from, vec3 to, double r0, double r1, const std::string& col = "#403b40", const std::string& glow = "", double speed = 0.2, double start = -100);
/** Embers over a fire: hundreds of glowing flakes that are born in the box at +- half, rise, are carried by the wind, whirl, cool from yellow to red and go out. They are in the air from the first picture on. size = metres of the largest. */
void embers(World& w, vec3 at, vec3 half, int count = 200, vec3 wind = {0.5, 1.5, 0.2}, double size = 0.05, double life = 3, double seed = 1, const std::string& col = "#ffb53a");
/** Something blows up at `at` in the second t: a ball of fire of the radius size that turns to smoke, with a flash of light. It throws glowing bits by itself (bits = 0: none) and leaves its sounds for "auto". Add blast.h (dust, papers, camera kick) yourself. */
void explode(World& w, vec3 at, double t, double size, vec3 aim, const std::string& col = "#3a3338", int bits = 110);
/** Night light that comes from what burns or glows: turns the sun and the sky down (sun 0.2 to 0.4 of what they were), makes metal and figures react to lamps, lets bright things colour their neighbours. */
void lightFromFire(World& w, double sun = 0.3, double shade = 0.65, double bounce = 0.7);
/** Lightning from `from` to `to` in the second t: a jagged bolt with branches, two flickers in 0.35 s, and a flash that lights the whole place. thick = metres (far away 0.8, near 0.05). Uses one lamp. Add the sound a little later. */
void lightning(World& w, vec3 from, vec3 to, double t, double thick = 0.6, double seed = 1, const std::string& col = "#dfe8ff");
/** Path of a file that lies next to the scene: shapeFile(__FILE__, "pour.shape"). */
std::string shapeFile(const std::string& scene, const std::string& name);
/** A moving shape worked out by Blender (poured water, cloth, sea): the file that `short.py simulate` writes. Hang `node` into the world, call show(t) in tick; after the last picture it stays there, or starts again with loop. */
struct BakedShape {
  N node; double length = 0;                                    // seconds
  BakedShape(const std::string& file, Mat m, bool loop = false);
  void show(double t);
 private:
  struct Impl; std::shared_ptr<Impl> I;
};
/** Clear water in a bucket, basin, pot or pond: what is below the surface takes on the colour of the water, and a ring lies round every arm that dips in.
 *   tubWater(w, B + vec3{0, 0.24, 0}, {.r = 0.23, .deep = 0.2, .dips = {left, right}});   // at: middle of the surface. dips: where each hand is at a time (the same function its grip keys are made from)
 * bottom: radius at the floor of a bucket that gets narrower (0 = 0.8 r). The hands need Key::into = 1 and grip points 5 to 8 cm BELOW the surface. */
struct TubWaterOpt { double r = 0.23, deep = 0.2, bottom = 0; std::string col = "#1b6fa3", floor = "#58b4d8"; double opacity = 0.5; std::vector<std::function<vec3(double)>> dips; };
N tubWater(World& w, vec3 at, TubWaterOpt o = {});
}  // namespace rk
