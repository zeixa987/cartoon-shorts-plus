// The inside kit: see room.h.
#include "room.h"
#include "city.h"

namespace rk {
static double pick(double k, double seed) { const double x = std::sin(k * 127.1 + seed * 311.7) * 43758.5453; return x - std::floor(x); }
static N place(N n, vec3 at, double turn) { n->pos = at; n->rot = euler(0, turn, 0); return n; }
static vec3 spun(vec3 p, double turn) { return euler(0, turn, 0) * p; }

void roomLight(World& w, const std::vector<RoomLamp>& lamps, vec3 aim, double night) {
  Look& L = w.look; L.interior = true; const double day = 1 - clamp(night); w.rich = true; if (w.bounce <= 0) w.bounce = 0.35;
  L.sun.k *= day * 0.9; L.expo = lerp(L.expo, std::min(L.expo, 1.25), clamp(night)); L.sat = std::min(L.sat, 1.0);
  const auto fill = [&](Tone& t, const char* col, double k) { t.col = toHex(mix(hex(t.col), hex(col), clamp(night))); t.k = lerp(t.k, k, clamp(night)); };
  fill(L.amb, "#6aa0a8", 0.62); fill(L.side, "#5f98a6", 0.55); fill(L.bounce, "#a8794a", 0.5);
  for (auto& q : lamps) {
    if (w.lamps.size() >= 8) { fprintf(stderr, "roomLight(): only eight lamps can shine at a time\n"); break; }
    const int n = (int)w.lamps.size(); w.lamps.push_back({q.at, hex(q.col), 2.1 * q.k, q.reach}); if (!q.shadow) continue;
    if (w.keyLamp < 0) { w.keyLamp = n; w.keyAim = aim; } else if (w.keys.size() < 7) w.keys.push_back({n, aim}); else fprintf(stderr, "roomLight(): eight lamps can throw shadows, the others only shine\n");
  }
}

N roomShell(const RoomOpt& o) {
  N n = group(); const Mat paint = surf(o.wall, {.pattern = o.walls, .w = 0.9, .h = 0.4}), ground = surf(o.floor, {.pattern = o.ground, .w = 1.8, .h = 0.17}), trim = surf(o.trim), beam = surf("#5a3826", {.pattern = Pat::Planks, .w = 3, .h = 0.3}); const double X = o.w / 2, Z = o.d / 2;
  n->add(box({o.w, 0.2, o.d + 3}, {0, -0.1, 1.5}, ground), wall(-X, X, 0, o.h, -Z, o.windows, 0.2, paint)); n->add(box({o.w, 0.16, 0.05}, {0, 0.08, -Z + 0.03}, trim), box({o.w, 0.1, 0.07}, {0, o.h - 0.05, -Z + 0.04}, trim));
  for (auto& q : o.windows) { const double x0 = q[0], y0 = q[1], x1 = q[2], y1 = q[3], xm = (x0 + x1) / 2, ym = (y0 + y1) / 2; for (double x : {x0, xm, x1}) n->add(box({0.07, y1 - y0 + 0.07, 0.09}, {x, ym, -Z + 0.02}, trim)); for (double y : {y0, ym, y1}) n->add(box({x1 - x0 + 0.07, 0.07, 0.08}, {xm, y, -Z + 0.02}, trim)); n->add(box({x1 - x0 + 0.24, 0.06, 0.2}, {xm, y0 - 0.06, -Z + 0.08}, trim)); }
  if (o.sides) for (int s : {-1, 1}) { n->add(box({0.2, o.h, o.d}, {s * (X + 0.1), o.h / 2, 0}, paint), box({0.05, 0.16, o.d}, {s * (X - 0.03), 0.08, 0}, trim)); }
  if (o.ceiling) { n->add(box({o.w, 0.15, o.d}, {0, o.h + 0.075, 0}, surf("#a8977a", {.pattern = Pat::Planks, .w = 2.4, .h = 0.18}))); for (double z = -Z + 1; z < Z; z += 1.5) n->add(box({o.w, 0.2, 0.2}, {0, o.h - 0.1, z}, beam, {.r = 0.02})); }
  return n;
}

LampPiece tableLamp(vec3 at, const std::string& shade, double h) {
  N n = group(); const Mat brass = surf("#b8863a", {.rough = 0.45, .metal = 0.4}), glow = surf(shade, {.emit = 0.55, .side = Side::Double});
  n->add(mesh(latheGeo({{0, 0}, {0.1, 0}, {0.1, 0.02}, {0.03, 0.045}, {0.022, 0.1}, {0.05, 0.17}, {0.022, 0.24}, {0.016, h * 0.7}, {0, h * 0.7}}, 24), brass));
  N s = mesh(cylinderGeo(0.09, 0.18, h * 0.42, 28, true), glow, {0, h * 0.86, 0}); s->cast = false; n->add(s); return {place(n, at, 0), at + vec3{0, h * 0.95 + 0.22, 0.12}};
}
LampPiece hangingLamp(vec3 from, double drop, const std::string& shade) {
  N n = group(); n->add(bar({0, 0, 0}, {0, -drop, 0}, 0.018, surf("#241c1c"), true)); N s = mesh(latheGeo({{0.03, 0.02}, {0.06, 0}, {0.13, -0.07}, {0.27, -0.2}, {0.29, -0.23}}, 32), surf(shade, {.rough = 0.6, .side = Side::Double}), {0, -drop, 0}); s->cast = false;
  N b = mesh(sphereGeo(0.075, 18, 12), surf("#fff0c0", {.emit = 1.6}), {0, -drop - 0.17, 0}); b->cast = false; n->add(s, b); return {place(n, from, 0), from + vec3{0, -drop - 0.24, 0}};
}
LampPiece wallTorch(vec3 at, double turn) {
  N n = group(); const Mat iron = surf("#2c2a30", {.rough = 0.6}), wood = surf("#6a4028"); n->add(box({0.12, 0.2, 0.03}, {0, 0, 0.015}, iron, {.r = 0.01}), bar({0, -0.05, 0.02}, {0, -0.02, 0.2}, 0.03, iron, true), bar({0, -0.14, 0.17}, {0, 0.2, 0.24}, 0.045, wood, true));
  N f = mesh(latheGeo({{0, -0.02}, {0.055, 0.03}, {0.06, 0.09}, {0.03, 0.18}, {0, 0.27}}, 18), surf("#ffc04a", {.emit = 1.5}), {0, 0.2, 0.24}); f->cast = false; n->add(f); return {place(n, at, turn), at + spun({0, 0.36, 0.42}, turn)};
}

N table(vec3 at, vec3 s, const std::string& wood, double turn) {
  N n = group(); const Mat top = surf(wood, {.pattern = Pat::Planks, .w = 1.6, .h = 0.2, .local = true}), dark = surf("#3f2a22"); n->add(box({s.x, 0.07, s.z}, {0, s.y - 0.035, 0}, top, {.r = 0.02}), box({s.x - 0.2, 0.09, s.z - 0.16}, {0, s.y - 0.115, 0}, dark));
  for (int x : {-1, 1}) for (int z : {-1, 1}) n->add(box({0.07, s.y - 0.07, 0.07}, {x * (s.x / 2 - 0.08), (s.y - 0.07) / 2, z * (s.z / 2 - 0.08)}, dark, {.r = 0.01})); return place(n, at, turn);
}
N chair(vec3 at, double turn, const std::string& wood) {
  N n = group(); const Mat m = surf(wood); n->add(box({0.46, 0.05, 0.44}, {0, 0.435, 0}, m, {.r = 0.015})); for (int x : {-1, 1}) { n->add(box({0.045, 0.43, 0.045}, {x * 0.2, 0.215, 0.19}, m), box({0.045, 0.98, 0.045}, {x * 0.2, 0.49, -0.2}, m)); }
  for (double y : {0.62, 0.76, 0.9}) n->add(box({0.38, 0.075, 0.025}, {0, y, -0.2}, m, {.r = 0.01})); return place(n, at, turn);
}
N bookcase(vec3 at, vec3 s, double turn, double seed) {
  N n = group(); const Mat m = surf("#6a4128", {.pattern = Pat::Planks, .w = 2, .h = 0.3, .local = true}); const int rows = std::max(2, (int)std::round(s.y / 0.42)); const double gap = (s.y - 0.05) / rows; const char* cols[] = {"#b8342f", "#2f6f8a", "#e0b03a", "#3f7a4a", "#e8dcc0", "#6a3f6f", "#c8703a"};
  n->add(box({s.x, s.y, 0.03}, {0, s.y / 2, 0.015}, surf("#4a2c1e"))); for (int x : {-1, 1}) n->add(box({0.05, s.y, s.z}, {x * (s.x / 2 - 0.025), s.y / 2, s.z / 2}, m)); for (int r = 0; r <= rows; r++) n->add(box({s.x, 0.05, s.z}, {0, r * gap + 0.025, s.z / 2}, m));
  for (int r = 0; r < rows; r++) for (double x = -s.x / 2 + 0.08, k = 0; x < s.x / 2 - 0.12; k++) { const double q = pick(r * 37 + k, seed), t = 0.035 + 0.04 * pick(r * 53 + k, seed + 2), h = gap * (0.55 + 0.28 * pick(r * 71 + k, seed + 5)); if (q > 0.1) n->add(box({t - 0.004, h, s.z * 0.62}, {x + t / 2, r * gap + 0.05 + h / 2, s.z * 0.55}, surf(cols[(int)(q * 997) % 7]))); x += q > 0.1 ? t : 0.12; }
  return place(n, at, turn);
}
N column(vec3 at, double h, double r, const std::string& col) {
  N n = group(); const Mat m = surf(col), stone = surf("#c8b896"), gold = surf("#e0ac3e", {.rough = 0.5, .metal = 0.3}); n->add(mesh(cylinderGeo(r, r * 1.05, h - 0.4, 28), m, {0, h / 2, 0}), box({r * 3, 0.14, r * 3}, {0, 0.07, 0}, stone, {.r = 0.02}), mesh(cylinderGeo(r * 1.25, r * 1.4, 0.12, 28), stone, {0, 0.2, 0}));
  n->add(mesh(cylinderGeo(r * 1.4, r * 1.1, 0.16, 28), gold, {0, h - 0.22, 0}), box({r * 3, 0.14, r * 3}, {0, h - 0.07, 0}, stone, {.r = 0.02})); for (double y : {0.5, h - 0.55}) n->add(mesh(torusGeo(r * 1.04, 0.025, 8, 36), gold, {0, y, 0}, euler(PI / 2, 0, 0))); return place(n, at, 0);
}
N door(vec3 at, double turn, const std::string& col) {
  N n = group(); const Mat m = surf(col), dark = surf("#4a2c1e"), frame = surf("#e8dcc0"); n->add(box({0.92, 2.05, 0.05}, {0, 1.025, 0.025}, m)); for (double y : {0.55, 1.45}) for (int x : {-1, 1}) n->add(box({0.32, y < 1 ? 0.62 : 0.8, 0.02}, {x * 0.21, y, 0.055}, dark, {.r = 0.008}));
  for (int x : {-1, 1}) n->add(box({0.1, 2.15, 0.1}, {x * 0.51, 1.075, 0.04}, frame)); n->add(box({1.14, 0.1, 0.12}, {0, 2.12, 0.04}, frame), mesh(sphereGeo(0.035, 14, 10), surf("#e0ac3e", {.rough = 0.35, .metal = 0.6}), {0.36, 1.0, 0.09})); return place(n, at, turn);
}
N rug(vec3 at, double w, double d, const std::string& col, const std::string& edge) {
  N n = group(); n->add(box({w, 0.016, d}, {0, 0.008, 0}, surf(edge, {.pattern = Pat::Cloth, .w = 0.045, .soak = 0}), {.cast = false}), box({w - 0.24, 0.02, d - 0.24}, {0, 0.01, 0}, surf(col, {.pattern = Pat::Cloth, .w = 0.045, .soak = 0}), {.cast = false}), box({w - 0.5, 0.022, d - 0.5}, {0, 0.011, 0}, surf(edge, {.pattern = Pat::Cloth, .w = 0.045, .soak = 0}), {.cast = false}), box({w - 0.58, 0.024, d - 0.58}, {0, 0.012, 0}, surf(col, {.pattern = Pat::Cloth, .w = 0.045, .soak = 0}), {.cast = false})); return place(n, at, 0);
}
N picture(vec3 middle, double w, double h, Tex painting, double turn) {
  N n = group(); const Mat m = surf("#5a3420"); n->add(box({w + 0.1, h + 0.1, 0.04}, {0, 0, 0.02}, m, {.r = 0.01}), decal(painting, w, h, {0, 0, 0.043})); return place(n, middle, turn);
}

Crowd& Crowd::key(Key k, double spread) { for (size_t i = 0; i < all.size(); i++) { Key q = k; q.t += spread * std::fmod(i * 0.618034, 1.0); all[i]->key(q); } return *this; }
void Crowd::live(World& w) { for (auto& a : all) a->live(w); }
Crowd crowd(World& w, const std::vector<vec3>& places, const Outfit& uniform, CrowdOpt o) {
  struct Head { const char *face, *hair, *color, *beard, *glasses, *build; double height; };
  static const Head H[8] = {{"plain", "short", "#2a201c", "none", "none", "normal", 1}, {"wide", "none", "#2a201c", "moustache", "none", "stout", 0.97}, {"freckles", "curls", "#7a4a2a", "none", "none", "slim", 1.05}, {"small", "tufts", "#8a8480", "beard", "none", "normal", 1.02},
                            {"blush", "spiky", "#c88a3a", "none", "round", "slim", 0.95}, {"close", "quiff", "#3a2a22", "stubble", "none", "normal", 1.04}, {"big", "afro", "#1c1614", "goatee", "none", "stout", 1}, {"old", "tufts", "#c8c4bc", "moustache", "large", "normal", 0.96}};
  const int F = std::max(1, std::min(8, o.faces)); for (int i = 0; i < F; i++) { Outfit q = uniform; const Head& h = H[i]; q.face = h.face; q.hair = h.hair; q.hairColor = h.color; q.beard = h.beard; if (q.glasses == "none") q.glasses = h.glasses; q.build = h.build; q.height = uniform.height * h.height; dress(o.name + std::to_string(i + 1), q); }
  Crowd c; for (size_t i = 0; i < places.size(); i++) { const int f = (int)(i * 3 + (i / F)) % F; auto a = w.keep(std::make_shared<Actor>(o.name + std::to_string(f + 1), ActorOpt{.at = places[i], .base = o.base, .cast = true, .density = o.density})); w.add(a->node); a->key({.t = -1, .dur = 0, .face = o.face, .pose = o.pose}); a->blink({0.4 + 2.6 * pick((double)i, o.seed), 3.1 + 2.4 * pick(i + 50.0, o.seed)}); c.all.push_back(a); }
  return c;
}
}  // namespace rk
