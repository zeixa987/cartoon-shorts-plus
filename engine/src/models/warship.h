// Model kapal perang: haluan ke +x, garis air y = 0, panjang 72 m. Pakai: #include "models/warship.h".
#pragma once
#include "kit.h"
namespace rk {
constexpr double SHIP_L = 72, KEEL = -2.5;
inline double shipDeckY(double s) { return 4.6 + 3.6 * std::pow(clamp((s - 0.5) / 0.5), 2) + 0.4 * std::pow(clamp((0.2 - s) / 0.2), 2); }
/** A point of the hull skin. s = 0 stern .. 1 bow, y = height, side = +1 / -1, out = metres outside the skin */
inline vec3 hullAt(double s, double y, double side, double out = 0) {
  const double top = shipDeckY(s), h = clamp((y - KEEL) / (top - KEEL), 0, 1.2);
  const double aft = lerp(0.7, 1, smoothstep(0, 0.3, s)), q = clamp((s - 0.42) / 0.58);
  const double deck = 6 * aft * (1 - std::pow(q, 2.5)), water = 5.5 * aft * (1 - std::pow(q, 1.45));
  const double w = lerp(water, deck, std::pow(h, 1.6)) * lerp(0.62, 1, smoothstep(0, 0.35, h)) + 0.1;
  const double x = -SHIP_L / 2 + SHIP_L * s - 8 * (1 - h) * std::pow(smoothstep(0.72, 1, s), 1.4) + 2.2 * (1 - h) * smoothstep(0.12, 0, s);
  return {x, y, side * (w + out)};
}
inline double noise(double k) { double v = std::sin(k * 127.1 + 3.7) * 43758.5453; return v - std::floor(v); }
/** Pen line round every solid part below a baked node: the same skin, a little larger, black, seen from inside. */
inline void penLine(N baked, double w) {
  static const Mat pen = surf("#161c27", {.pattern = Pat::None, .ink = 0, .side = Side::Back, .local = true, .unlit = true}); std::vector<N> lines;
  for (auto& n : baked->kids) if (n->geo && n->inst.empty() && n->order == 0 && n->mat->s.side == Side::Front) { auto g = std::make_shared<Geometry>(*n->geo); g->gpu = 0; for (auto& v : g->v) for (int k = 0; k < 3; k++) v.p[k] += (float)w * v.n[k]; N l = mesh(g, pen); l->cast = l->receive = false; l->dynamic = true; lines.push_back(l); }
  baked->add(lines);
}
/** Soft balls that are born, drift and shrink for ever: foam, smoke. at(k, life 0..1, seed) gives place and size. */
struct Puffs {
  N node; int n; double period; std::function<std::pair<vec3, double>(int, double, double)> at; double flat = 1;
  Puffs(int count, double per, Mat m, std::function<std::pair<vec3, double>(int, double, double)> f, double fl = 1) : n(count), period(per), at(std::move(f)), flat(fl) { node = mesh(sphereGeo(1, 12, 8), m); node->dynamic = true; node->cast = false; node->inst.resize(n); show(0); }
  void show(double t) {
    for (int k = 0; k < n; k++) { double a = t / period + k * 0.61803398875; a -= std::floor(a); double seed = noise(k * 1.31 + 0.7); auto [p, s] = at(k, a, seed); s = std::max(0.001, s); node->inst[k] = mat4::compose(p, euler(0, k * 1.7, 0), {s, s * flat, s}); }
    node->instDirty = true;
  }
};
struct Turret { N node, guns; std::vector<N> barrels; };
/** Flash and smoke at one muzzle. Hangs on the turret's guns, so it follows every turn. d = seconds since the shot (below 0: nothing yet). */
struct MuzzleBlast {
  N flame = group(), smoke; vec3 at; int id;
  MuzzleBlast(vec3 muzzle, int number) : at(muzzle), id(number) {
    const Mat hot = surf("#ffd257", {.pattern = Pat::None, .ink = 0, .emit = 2.2, .local = true}), core = surf("#fff6d8", {.pattern = Pat::None, .ink = 0, .emit = 3, .local = true}), grey = surf("#d9d6d0", {.pattern = Pat::None, .ink = 0});
    for (int j = 0; j < 7; j++) { double a = j * 2.4; Geo c = coneGeo(0.42, 3.0, 10); c->translate(0, 1.5, 0); c->rotateZ(-PI / 2); flame->add(mesh(c, hot, {}, euler(0, 0.5 * std::sin(a), j ? 0.5 * std::cos(a) : 0))); }
    flame->add(mesh(sphereGeo(0.85, 14, 10), core, {0.8, 0, 0})); flame->pos = at; flame->dynamic = true;
    smoke = mesh(sphereGeo(1, 12, 8), grey); smoke->dynamic = true; smoke->cast = false; smoke->inst.resize(16); show(-1);
  }
  void show(double d) {
    const double e = d < 0 ? 0 : smoothstep(0, 0.04, d) * (1 - smoothstep(0.1, 0.24, d)); flame->visible = e > 0.01; flame->scl = {0.3 + 1.1 * e, 0.3 + e, 0.3 + e};
    smoke->visible = d > 0 && d < 2.6; if (!smoke->visible) return;
    const double go = 1 - std::exp(-d * 3.2);
    for (int i = 0; i < 16; i++) {
      const double r = std::fmod(i * 0.618 + 0.1 * id, 1), a = i * 2.4, z = (0.35 + 1.5 * go) * (0.6 + 0.6 * std::fmod(i * 0.37, 1)) * (1 - smoothstep(0.9, 2.6, d + 0.5 * r)) + 0.001;
      smoke->inst[i] = mat4::compose(at + vec3{0.3 + (1.5 + 8.5 * r) * go, 1.3 * go * std::sin(a) * (0.5 + r) + 0.9 * d, 1.6 * go * std::cos(a) * (0.5 + r)}, {}, {z, z, z});
    }
    smoke->instDirty = true;
  }
};
constexpr int SALVOS = 2;  // blasts per barrel, used in turn: the smoke of one shot stays while the next one flashes
struct Warship {
  N node = group(), radar = group(), flag; std::vector<Turret> turrets; std::vector<Geo> flagPhase; std::vector<std::shared_ptr<Puffs>> puffs;
  std::vector<double> shots;                       // seconds at which the main guns fire, earliest first: recoil, flash and smoke come by themselves
  std::vector<std::vector<std::shared_ptr<MuzzleBlast>>> blasts;  // [turret][barrel * SALVOS + salvo]
  std::function<void(double, Warship&)> aim;       // turns the turrets
  void show(double t);
};
inline Turret makeTurret(double k, int guns, Mat body, Mat dark, Mat steel) {
  Turret T; T.node = group(); T.node->dynamic = true; T.guns = group(); const double W = guns == 3 ? 5.6 : 3.6;
  N house = group();
  Geo g = extrudeGeo(Shape({{-3.5, 0.1}, {2.7, 0.1}, {3.1, 0.9}, {1.5, 2.5}, {-3.0, 2.5}, {-3.7, 1.7}}), {.depth = W, .bevel = 0.14}); g->translate(0, 0, -W / 2); house->add(mesh(g, body));
  house->add(mesh(cylinderGeo(2.5, 2.5, 0.4, 28), dark, {-0.3, 0, 0}));
  for (int s : {-1, 1}) { house->add(mesh(roundBoxGeo(0.7, 0.5, 0.7, 0.12), dark, {-1.6, 2.1, s * (W / 2 + 0.2)})); house->add(mesh(cylinderGeo(0.42, 0.42, 0.16, 16), dark, {-0.8, 2.55, s * W * 0.27})); }
  for (int i = 0; i < 4; i++) house->add(box({0.05, 0.06, 0.6}, {-3.62 - 0.0 * i, 0.5 + 0.4 * i, 0}, dark));
  bake(house); penLine(house, 0.07); T.node->add(house); T.guns->pos = {2.1, 1.35, 0}; T.node->add(T.guns);
  auto along = [](Geo q) { q->rotateZ(-PI / 2); return q; };
  for (int i = 0; i < guns; i++) {
    N b = group(); const double z = (i - (guns - 1) / 2.) * 1.6;
    b->add(mesh(along(cylinderGeo(0.44, 0.62, 1.5, 18)), dark, {0.75, 0, 0})); b->add(mesh(along(cylinderGeo(0.25, 0.4, 7.2, 18)), steel, {4.6, 0, 0}));
    b->add(mesh(along(cylinderGeo(0.34, 0.34, 0.5, 18)), steel, {8.0, 0, 0})); b->add(mesh(along(cylinderGeo(0.2, 0.2, 0.04, 16)), dark, {8.27, 0, 0}));
    bake(b); penLine(b, 0.06); b->pos = {0, 0, z}; T.guns->add(b); T.barrels.push_back(b);
  }
  T.node->scl = {k, k, k}; return T;
}
inline std::shared_ptr<Warship> warship(const std::string& number = "207") {
  auto S = std::make_shared<Warship>(); N fix = group();
  auto P = [](const char* c, Pat p = Pat::None, double w = 1, double h = 1) { return surf(c, {.pattern = p, .w = w, .h = h, .ink = 0.35, .local = true}); };
  const Mat grey = P("#8b9bab"), light = P("#a9b7c3"), dark = P("#3c4754"), black = P("#20262f"), red = P("#a5372f"), teak = P("#bd9160", Pat::Planks, 3, 0.35), steel = P("#66737f"), orange = P("#e8702a"), white = P("#eef0ee"), deckGrey = P("#5d6b78");
  const Mat glass = surf("#1b3550", {.pattern = Pat::None, .rough = 0.2, .local = true, .env = 0.35});
  // ---- hull: three bands of paint, each side one smooth skin
  auto band = [&](Mat m, std::function<double(double)> a, std::function<double(double)> b, int nv) { for (int s : {1, -1}) fix->add(mesh(gridGeo(90, nv, [=](double u, double v) { return hullAt(u, lerp(a(u), b(u), v), s); }, s < 0), m)); };
  auto flat = [](double y) { return [=](double) { return y; }; };
  band(red, flat(KEEL), flat(0.25), 5); band(black, flat(0.25), flat(0.95), 2); band(grey, flat(0.95), shipDeckY, 10);
  fix->add(mesh(gridGeo(10, 6, [](double u, double v) { double y = lerp(KEEL, shipDeckY(0), v); vec3 p = hullAt(0, y, 1); p.z *= 2 * u - 1; return p; }), grey));
  fix->add(mesh(gridGeo(90, 6, [](double u, double v) { vec3 p = hullAt(u, shipDeckY(u), 1); p.y -= 0.03; p.z *= 1 - 2 * v; return p; }), teak));
  for (int s : {1, -1}) {
    std::vector<vec3> rim, knuckle; for (int k = 0; k <= 40; k++) { double u = k / 40.; rim.push_back(hullAt(u, shipDeckY(u), s)); knuckle.push_back(hullAt(u, shipDeckY(u) - 1.0, s, 0.02)); }
    fix->add(mesh(tubeGeo(rim, 0.13, 8), dark)); fix->add(mesh(tubeGeo(knuckle, 0.06, 6), dark));
    // railing
    for (double y : {0.55, 1.05}) { std::vector<vec3> r; for (int k = 0; k <= 60; k++) { double u = 0.005 + 0.985 * k / 60.; r.push_back(hullAt(u, shipDeckY(u), s, -0.15) + vec3{0, y, 0}); } fix->add(mesh(tubeGeo(r, 0.035, 5), light)); }
    for (int k = 0; k <= 44; k++) { double u = 0.005 + 0.985 * k / 44.; vec3 p = hullAt(u, shipDeckY(u), s, -0.15); fix->add(bar(p, p + vec3{0, 1.05, 0}, 0.06, light)); }
    // portholes
    for (int row = 0; row < 2; row++) for (int k = 0; k < 24; k++) { double u = 0.09 + k * 0.032 + row * 0.016; if (u > 0.79) continue; vec3 p = hullAt(u, 3.0 - row * 1.1, s, 0); Geo o = cylinderGeo(0.25, 0.25, 0.1, 14), in = cylinderGeo(0.17, 0.17, 0.14, 14); o->rotateX(PI / 2); in->rotateX(PI / 2); fix->add(mesh(o, steel, p)); fix->add(mesh(in, black, p)); }
    // anchor with its pocket
    { vec3 p = hullAt(0.905, 5.0, s, 0.12); const double yaw = s * 0.38; N a = group(); Geo pocket = cylinderGeo(0.62, 0.62, 0.16, 20); pocket->rotateX(PI / 2); a->add(mesh(pocket, dark)); a->add(bar({0, 0.1, s * 0.16}, {0, -1.5, s * 0.16}, 0.2, black)); a->add(bar({0, -1.5, s * 0.16}, {-0.65, -0.95, s * 0.16}, 0.2, black)); a->add(bar({0, -1.5, s * 0.16}, {0.65, -0.95, s * 0.16}, 0.2, black)); a->pos = p; a->rot = euler(0, yaw, 0); fix->add(a); }
    // the number lies on the skin like paint
    Tex num = tex(512, 256, [&](Canvas& c) { c.font("Anton-Regular", 220); c.textAlign("center"); c.textBaseline("middle"); c.fillStyle("#1c232d"); c.fillText(number, 264, 138); c.fillStyle("#f6f5ef"); c.fillText(number, 254, 128); });
    fix->add([&] { N n = mesh(gridGeo(16, 6, [=](double u, double v) { double a = 0.765 + 0.095 * (s > 0 ? u : 1 - u); return hullAt(a, lerp(1.75, 5.0, v), s, 0.04); }), surf("#ffffff", {.pattern = Pat::None, .map = num, .local = true, .blend = Blend::Alpha, .depthWrite = false, .offset = -2})); n->cast = false; n->order = 1; return n; }());
  }
  // ---- superstructure: floors with cut corners, x0..x1, half width, y0..y1
  auto tier = [&](double x0, double x1, double hw, double y0, double y1, double cut, Mat m, double back = 0.4) { Geo g = extrudeGeo(Shape({{x0 + back, -hw}, {x1 - cut, -hw}, {x1, -hw + cut}, {x1, hw - cut}, {x1 - cut, hw}, {x0 + back, hw}, {x0, hw - back}, {x0, -hw + back}}), {.depth = y1 - y0, .bevel = 0.08, .seg = 2}); g->rotateX(-PI / 2); g->translate(0, y0, 0); fix->add(mesh(g, m)); };
  tier(-15.5, 6.5, 4.2, 4.5, 7.3, 1.6, light); tier(-15.9, 6.9, 4.5, 7.3, 7.5, 1.7, deckGrey);
  tier(-12.5, 4.8, 2.7, 7.5, 9.9, 1.2, light); tier(-12.8, 5.2, 3.0, 9.9, 10.1, 1.3, deckGrey);
  tier(-1.6, 4.2, 2.5, 10.1, 12.2, 1.0, light); tier(-1.0, 4.6, 4.3, 12.2, 12.45, 1.0, dark);        // bridge wings
  tier(-1.4, 4.1, 2.6, 12.4, 13.0, 1.0, light); tier(-1.3, 4.0, 2.5, 13.0, 13.9, 1.0, glass); tier(-1.8, 4.6, 2.9, 13.9, 14.25, 1.1, light);
  for (double z = -1.5; z <= 1.6; z += 0.75) fix->add(box({0.1, 0.95, 0.12}, {4.0, 13.45, z}, light));
  for (int s : {-1, 1}) { for (double x : {-1.2, 0.2, 1.6, 2.9}) fix->add(box({0.14, 0.95, 0.1}, {x, 13.45, s * 2.5}, light)); fix->add(box({4.6, 0.9, 0.1}, {1.5, 12.9, s * 4.2}, light)); for (double x : {-0.8, 3.8}) fix->add(box({0.1, 0.9, 1.6}, {x, 12.9, s * 3.4}, light)); }
  tier(-0.4, 2.8, 1.5, 14.25, 16.2, 0.6, grey); { Geo g = cylinderGeo(0.95, 1.1, 0.9, 20); fix->add(mesh(g, light, {1.2, 16.6, 0})); Geo b = cylinderGeo(0.28, 0.28, 5.4, 14); b->rotateX(PI / 2); fix->add(mesh(b, steel, {1.4, 16.75, 0})); }   // rangefinder
  for (int s : {-1, 1}) {                                                                               // windows, doors, boats, rafts, lifebuoys
    for (double x = -11; x <= 3; x += 2.0) fix->add(box({0.62, 0.62, 0.08}, {x, 8.8, s * 2.72}, glass));
    for (double x : {-13.6, -8.6, -4.6, 0.2, 3.4}) fix->add(box({0.85, 1.75, 0.1}, {x, 5.6, s * 4.22}, steel));
    for (double x : {-11.2, -6.6, -2.4, 1.8}) { Geo o = torusGeo(0.36, 0.11, 8, 20); fix->add(mesh(o, orange, {x, 6.0, s * 4.28})); }
    { std::vector<std::vector<vec3>> R; for (int k = 0; k <= 12; k++) { double u = k / 12. * 2 - 1, w = 0.8 * std::sqrt(std::max(0.004, 1 - u * u * u * u)); std::vector<vec3> r; for (int j = 0; j <= 10; j++) { double a = PI + PI * j / 10; r.push_back({u * 2.4, 0.95 * std::sin(a) * (0.6 + 0.4 * w / 0.8), w * std::cos(a)}); } R.push_back(r); }
      N b = group(); Surf ds{.pattern = Pat::None, .side = Side::Double, .local = true}; b->add(mesh(loftGeo(R, false), surf("#e8702a", ds))); Geo c = sphereGeo(1, 18, 10, 0, 2 * PI, 0, PI / 2); c->scale(2.35, 0.55, 0.78); b->add(mesh(c, white)); b->pos = {-10.4, 8.75, s * 4.05}; fix->add(b);
      for (double x : {-12.2, -8.6}) { fix->add(bar({x, 7.4, s * 3.2}, {x, 10.0, s * 3.2}, 0.16, white)); fix->add(bar({x, 10.0, s * 3.2}, {x, 10.1, s * 4.1}, 0.16, white)); fix->add(bar({x, 10.1, s * 4.05}, {x, 9.0, s * 4.05}, 0.06, dark)); } }
    fix->add(mesh(cylinderGeo(0.5, 0.42, 0.6, 18), dark, {3.9, 13.9 - 0.55, s * 3.75}));                      // searchlight
  }
  // ---- funnels: raked, with a dark cap and a red band
  for (auto [fx, y1, r] : {std::array<double, 3>{-5.2, 16.6, 1.65}, std::array<double, 3>{-10.0, 15.6, 1.5}}) {
    auto ring = [&, fx = fx, r = r](double y, double k) { std::vector<vec3> o; for (int j = 0; j < 28; j++) { double a = 2 * PI * j / 28; o.push_back({fx - (y - 10) * 0.16 + std::cos(a) * r * 1.2 * k, y, -std::sin(a) * r * 0.82 * k}); } return o; };
    auto skin = [&](double a, double b, double ka, double kb, Mat m) { fix->add(mesh(loftGeo({ring(a, ka), ring(b, kb)}, true, 40, false), m)); };
    skin(10, y1 - 2.6, 1.08, 1, grey); skin(y1 - 2.6, y1 - 1.6, 1.02, 1.02, red); skin(y1 - 1.6, y1, 1.0, 1.06, black);
    auto top = ring(y1 - 0.1, 1.05); Geo lid = cylinderGeo(1, 1, 0.06, 28); lid->scale(r * 1.2 * 1.04, 1, r * 0.82 * 1.04); fix->add(mesh(lid, black, {fx - (y1 - 10) * 0.16, y1 - 0.05, 0}));
    for (int s : {-1, 1}) fix->add(bar({fx + r * 0.9, 10, s * r * 0.75}, {fx + r * 0.9 - (y1 - 10) * 0.16, y1 + 0.4, s * r * 0.75}, 0.16, steel, true));
  }
  // ---- mast
  const vec3 top{-2.0, 23.5, 0}; for (vec3 f : {vec3{-0.6, 14.2, 0}, vec3{-2.9, 10.1, 1.3}, vec3{-2.9, 10.1, -1.3}}) fix->add(bar(f, top, 0.3, light, true));
  fix->add(bar(top, {-2, 28, 0}, 0.16, dark, true)); fix->add(bar({-2, 22, -3.4}, {-2, 22, 3.4}, 0.16, light, true)); fix->add(bar({-2, 25.4, -1.7}, {-2, 25.4, 1.7}, 0.1, dark, true)); fix->add(mesh(cylinderGeo(1.0, 0.75, 0.9, 18), light, {-1.8, 19.6, 0}));
  for (int s : {-1, 1}) { fix->add(bar({-2, 22, s * 3.2}, {-9, 10.1, s * 2.6}, 0.05, black)); fix->add(bar({-2, 27.6, 0}, {hullAt(0.98, 8, 1).x, 9.2, 0}, 0.05, black)); fix->add(bar({-2, 27.6, 0}, {-33, 8.5, 0}, 0.05, black)); }
  { S->radar->dynamic = true; S->radar->pos = {-2.0, 24.1, 0}; N r = group(); r->add(mesh(gridGeo(14, 4, [](double u, double v) { double a = (u - 0.5) * 1.5; return vec3{0.9 * std::cos(a) - 0.5, v * 1.1, -2.0 * std::sin(a)}; }), surf("#d7dde0", {.pattern = Pat::Grate, .w = 0.22, .h = 0.22, .side = Side::Double, .local = true}))); r->add(box({0.5, 0.25, 0.5}, {0, 0, 0}, dark)); S->radar->add(r); S->node->add(S->radar); }
  // ---- deck gear
  for (int s : {-1, 1}) { for (double x : {27.5, 23.0, -29.0, -32.5}) for (double d : {-0.35, 0.35}) { double y = shipDeckY((x + 36) / 72); double z = std::abs(hullAt((x + 36) / 72, y, 1).z) - 0.8; fix->add(mesh(cylinderGeo(0.2, 0.17, 0.6, 12), dark, {x + d, y + 0.3, s * z})); }
    fix->add(mesh(cylinderGeo(0.45, 0.5, 0.7, 16), dark, {26.0, shipDeckY(62 / 72.) + 0.3, s * 0.9})); fix->add(bar({26.0, shipDeckY(62 / 72.) + 0.12, s * 0.9}, {30.2, shipDeckY(66.2 / 72) + 0.1, s * 0.75}, 0.16, black));
    for (double x : {-14.2, 8.0}) { double y = 4.7; fix->add(mesh(cylinderGeo(0.24, 0.24, 1.5, 12), light, {x + (x < 0 ? -2.4 : 0.), y + 0.7, s * 3.6})); fix->add(mesh(sphereGeo(0.42, 14, 10), light, {x + (x < 0 ? -2.3 : 0.1), y + 1.6, s * 3.6})); } }
  fix->add(box({2.2, 0.7, 1.8}, {-28.5, 5.0, 0}, grey, {.r = 0.1})); fix->add(bar({-35.0, 5, 0}, {-36.0, 9.6, 0}, 0.14, white, true)); fix->add(bar({35.0, 8.1, 0}, {35.4, 10.6, 0}, 0.1, white, true));
  // ---- guns: A and B forward, X aft, four small ones on the first floor
  auto put = [&](double k, int n, vec3 p, double ry, bool main) { Turret t = makeTurret(k, n, grey, dark, steel); t.node->pos = p; t.node->rot = euler(0, ry, 0); S->node->add(t.node); if (main) S->turrets.push_back(t); };
  auto barbette = [&](double x, double y0, double y1) { fix->add(mesh(cylinderGeo(2.75, 2.75, y1 - y0, 30), light, {x, (y0 + y1) / 2, 0})); };
  barbette(19.6, 4.8, 6.1); barbette(11.2, 4.4, 8.6); barbette(-21.5, 4.2, 5.7);
  put(1, 3, {19.6, 6.2, 0}, 0, true); put(1, 3, {11.2, 8.7, 0}, 0, true); put(1, 3, {-21.5, 5.8, 0}, PI, true);
  for (int s : {-1, 1}) for (double x : {-5.4, 0.6}) put(0.4, 2, {x, 7.65, s * 3.55}, -s * 1.1, false);
  for (size_t k = 0, id = 0; k < S->turrets.size(); k++) { auto& t = S->turrets[k]; S->blasts.emplace_back();
    for (auto& b : t.barrels) { for (int v = 0; v < SALVOS; v++) { auto m = std::make_shared<MuzzleBlast>(vec3{8.3, 0, b->pos.z}, (int)id); t.guns->add(m->flame, m->smoke); S->blasts[k].push_back(m); } id++; } }
  bake(fix); penLine(fix, 0.07); S->node->add(fix);
  // ---- flag: twelve positions of one wave
  Tex cloth = tex(192, 128, [](Canvas& c) { c.fillStyle("#d8232a"); c.fillRect(0, 0, 192, 64); c.fillStyle("#fbfaf6"); c.fillRect(0, 64, 192, 64); });
  for (int k = 0; k < 12; k++) S->flagPhase.push_back(gridGeo(16, 3, [=](double u, double v) { return vec3{-3.3 * u, 2.1 * v - 0.25 * u, 0.36 * u * std::sin(7 * u - 2 * PI * k / 12) }; }));
  S->flag = mesh(S->flagPhase[0], surf("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = cloth, .local = true}), {-35.95, 7.35, 0}); S->flag->dynamic = true; S->node->add(S->flag);
  // ---- smoke from the funnels
  Mat smoke = surf("#6d7480", {.pattern = Pat::None, .ink = 0}); auto add = [&](std::shared_ptr<Puffs> p) { S->puffs.push_back(p); S->node->add(p->node); };
  for (auto f : {vec3{-6.2, 16.8, 0}, vec3{-10.9, 15.8, 0}}) add(std::make_shared<Puffs>(46, 4.0, smoke, [=](int k, double a, double r) { double q = noise(k + 50.3), z = noise(k + 91.7); return std::pair{f + vec3{-27 * std::pow(a, 1.25) + 2.4 * (q - 0.5) * a, 0.2 + 7.5 * std::sqrt(a) + 4.6 * (r - 0.5) * a, (z - 0.5) * 5 * a}, (0.65 + 2.0 * a) * smoothstep(1, 0.55, a) * (0.55 + 0.75 * q)}; }));
  return S;
}
inline void Warship::show(double t) {
  radar->rot = euler(0, t * 2.2, 0); flag->geo = flagPhase[(int)std::floor(t * 15) % 12]; if (aim) aim(t, *this); for (auto& p : puffs) p->show(t);
  for (size_t k = 0; k < turrets.size(); k++) for (size_t b = 0; b < turrets[k].barrels.size(); b++) { double back = 0; for (double s : shots) { double d = t - s - 0.05 * b; if (d > 0) back = std::max(back, smoothstep(0, 0.05, d) * (1 - smoothstep(0.12, 0.9, d))); } turrets[k].barrels[b]->pos.x = -1.3 * back;
    for (int v = 0; v < SALVOS; v++) { double d = -1; for (size_t n = v; n < shots.size(); n += SALVOS) if (t - shots[n] - 0.05 * b >= 0) d = t - shots[n] - 0.05 * b; blasts[k][b * SALVOS + v]->show(d); } }
}
/** Sea that streams past: the ship stands at the origin and seems to sail along +x at `speed`. */
constexpr double TILE = 60;
inline double swell(double x, double z) { const double k = 2 * PI / TILE; return 0.34 * std::sin(k * (2 * x + z)) + 0.26 * std::sin(k * (3 * z - x) + 1) + 0.16 * std::sin(k * (5 * x - 4 * z) + 2) + 0.09 * std::sin(k * (9 * x + 7 * z)); }
inline void sea(World& w, double speed, const std::string& col = "#ffffff") {
  Tex paint = tex(1024, 1024, [](Canvas& c) {
    c.fillStyle("#1c78a8"); c.fillRect(0, 0, 1024, 1024); rng r(7);
    for (int k = 0; k < 150; k++) { double x = r() * 1024, y = r() * 1024, L = 26 + 60 * r(), h = 5 + 8 * r(); const char* q = k % 5 == 0 ? "#d9f1f5" : k % 2 ? "#3fa0c6" : "#125f8e"; double lw = k % 5 == 0 ? 3.2 : 5.5;
      for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) line(c, {{x + i * 1024 - L, y + j * 1024 + h}, {x + i * 1024 - L * 0.4, y + j * 1024 - h * 0.5}, {x + i * 1024, y + j * 1024 + h * 0.4}, {x + i * 1024 + L * 0.5, y + j * 1024 - h * 0.6}, {x + i * 1024 + L, y + j * 1024 + h * 0.5}}, q, lw); } }, true);
  Geo g = gridGeo(40, 40, [](double u, double v) { double x = u * TILE, z = -v * TILE; return vec3{x, swell(x, z), z}; });
  std::vector<Put> l; for (int i = -9; i < 9; i++) for (int j = -8; j < 10; j++) l.push_back({{i * TILE, 0, j * TILE}});
  N n = many(g, surf(col, {.pattern = Pat::None, .rough = 0.5, .ink = 0, .map = paint, .env = 0.06}), l, false); n->dynamic = true; w.add(n);
  w.tick([=](double t, World&) { n->pos.x = -std::fmod(speed * t, TILE); });
}
}  // namespace rk
