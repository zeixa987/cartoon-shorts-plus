// The warship under a giant wave at night. The sea, the drops, the lightning and the camera were worked out by Blender (storm_data/, see storm_blender/README.md), the engine draws them. The sea stands still: use it for stills or a short slow shot.
#include "kit.h"
#include <fstream>
#include "models/warship.h"
using namespace rk;
namespace {
const std::string DIR = [] { std::string p = __FILE__; return p.substr(0, p.find_last_of("/\\") + 1) + "storm_data/"; }();
std::vector<float> floats(const std::string& n) { std::ifstream f(DIR + n, std::ios::binary); if (!f) throw std::runtime_error("no " + DIR + n); f.seekg(0, std::ios::end); std::vector<float> v((size_t)f.tellg() / 4); f.seekg(0); f.read((char*)v.data(), v.size() * 4); return v; }
std::vector<vec3> points(const std::string& n) { auto f = floats(n); std::vector<vec3> v; for (size_t k = 0; k + 2 < f.size(); k += 3) v.push_back({f[k], f[k + 1], f[k + 2]}); return v; }
std::shared_ptr<World> storm(const std::string& shot) {
  dress("skipper", {.face = "old", .hair = "short", .hat = "captain", .beard = "beard", .top = "coat", .topColor = "#f4b822", .pants = "long"});
  auto w = std::make_shared<World>("country"); Look L = look("night"); L.sat = 1.12; L.lift = 0; w->look = L; w->sun({-0.45, 0.62, 0.62}); breathe(*w, {.place = "sea", .time = "night", .strength = 0.5});
  auto s = w->keep(warship("207")); w->add(s->node); s->show(0.4); for (auto& p : s->puffs) p->node->visible = false;
  s->turrets[0].node->rot = euler(0, 0.95, 0); s->turrets[0].guns->rot = euler(0, 0, 0.22); s->turrets[1].node->rot = euler(0, 0.75, 0); s->turrets[1].guns->rot = euler(0, 0, 0.34);
  Mat iron = surf("#20262f", {.pattern = Pat::None, .ink = 0}), glow = surf("#ffd08a", {.pattern = Pat::None, .ink = 0, .emit = 3, .emitCol = "#ffb866"}), lit = surf("#ffcf80", {.pattern = Pat::None, .ink = 0, .emit = 1.6, .emitCol = "#ffb45e"});
  auto lantern = [&](vec3 p, double foot, double k, double reach) {
    if (foot > 0) { s->node->add(bar({p.x - 0.32, p.y - foot, p.z}, {p.x - 0.32, p.y + 0.42, p.z}, 0.07, iron, true)); s->node->add(bar({p.x - 0.35, p.y + 0.4, p.z}, {p.x + 0.04, p.y + 0.4, p.z}, 0.05, iron, true)); }
    N g = mesh(cylinderGeo(0.11, 0.13, 0.26, 16), glow, p); g->cast = false; s->node->add(g); s->node->add(mesh(coneGeo(0.21, 0.16, 16), iron, p + vec3{0, 0.22, 0})); s->node->add(mesh(cylinderGeo(0.16, 0.16, 0.05, 16), iron, p + vec3{0, -0.16, 0})); w->lamps.push_back({p, hex("#ffb45e"), k, reach}); };
  lantern({26.6, 8.55, 1.9}, 1.95, 2.6, 14); lantern({24.2, 8.1, -2.9}, 2.0, 3.0, 14); lantern({15.6, 7.6, 4.3}, 2.4, 3.2, 14); lantern({6.9, 9.6, 3.4}, 0, 3.0, 13); lantern({6.9, 9.6, -3.0}, 0, 3.0, 13);
  for (int z = -1; z <= 1; z++) s->node->add(box({0.06, 0.62, 0.52}, {4.82, 8.8, z * 0.95}, lit)); for (double z = -1.12; z <= 1.2; z += 0.75) s->node->add(box({0.05, 0.7, 0.55}, {4.03, 13.45, z}, lit));
  auto a = w->keep(std::make_shared<Actor>("skipper", ActorOpt{.at = {27.9, 6.74, 0.12}, .base = PI / 2 - 0.2})); s->node->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "terror", .pose = "armsUp"}); a->live(*w); w->nearShadow = {{24, 8, 0}, 24, 120};

  // the ship leans as in Blender
  s->node->pos = {0, 1.6 , 0}; s->node->rot = quat::axis({0, 0, 1}, rad(7)) * quat::axis({1, 0, 0}, rad(5)); for (auto& l : w->lamps) l.at = s->node->rot * l.at + s->node->pos;
  L = look("night"); L.sat = 1.1; L.lift = 0; L.sky = {"#172540", "#3c5478", "#d99a78"}; L.stars = 0; L.moon = 0; L.clouds = 1; L.sun = {"#bfe2ff", 1.7}; L.amb = {"#7fa3d0", 0.75}; L.side = {"#8fb0d8", 0.35}; L.bounce = {"#4fb0b8", 0.4}; w->look = L; w->sun({0.75, 0.75, 0.75});
  Air a_ = airFor({.place = "sea", .time = "night", .weather = "rain"}, L); a_.col = "#5b7f96"; a_.haze = 0.6; a_.len = 330; a_.veil = 0.12; a_.mist = 0; a_.sun = 1; a_.fill = 1; a_.wind = {0.6, 0, 2.6}; breathe(*w, a_);
  // sea and giant wave: exactly the shape from Blender, its colours painted into one picture
  auto f = floats("sea_sheet.bin"); const int R = (int)f[0], Q = (int)f[1]; auto g = std::make_shared<Geometry>(); g->v.resize((size_t)R * Q);
  auto P = [&](int r, int c) { const float* p = &f[2 + 3 * ((size_t)std::clamp(r, 0, R - 1) * Q + std::clamp(c, 0, Q - 1))]; return vec3{p[0], p[1], p[2]}; };
  for (int r = 0; r < R; r++) for (int c = 0; c < Q; c++) { auto& v = g->v[(size_t)r * Q + c]; vec3 p = P(r, c), n = normalize(cross(P(r, c + 1) - P(r, c - 1), P(r + 1, c) - P(r - 1, c))); for (int k = 0; k < 3; k++) { v.p[k] = (float)(&p.x)[k]; v.n[k] = (float)(&n.x)[k]; } v.uv[0] = (float)c / (Q - 1); v.uv[1] = 1 - (float)r / (R - 1); }
  for (int r = 0; r + 1 < R; r++) for (int c = 0; c + 1 < Q; c++) { uint32_t a = r * Q + c, b = a + 1, d = a + Q, e = d + 1; for (uint32_t i : {a, b, e, a, e, d}) g->i.push_back(i); }
  auto size = floats("cat.bin"); const int TW = (int)size[0], TH = (int)size[1]; std::ifstream in(DIR + "cat.rgb", std::ios::binary); std::vector<char> rgb((size_t)TW * TH * 3); in.read(rgb.data(), rgb.size());
  Tex paint = tex(TW, TH, [&](Canvas& c) { for (size_t k = 0; k < (size_t)TW * TH; k++) { for (int j = 0; j < 3; j++) c.px[4 * k + j] = (uint8_t)rgb[3 * k + j]; c.px[4 * k + 3] = 255; } });
  N water = mesh(g, surf("#ffffff", {.pattern = Pat::None, .rough = 0.3, .ink = 0, .emit = 0.22, .side = Side::Double, .map = paint, .env = 0.12})); water->dynamic = true; w->add(water);
  auto d = floats("drop_list.bin"); N drops = mesh(sphereGeo(1, 7, 5), surf("#e8fbff", {.pattern = Pat::None, .ink = 0, .emit = 0.3})); drops->cast = false; drops->dynamic = true; auto cam = floats("lens_at_" + shot + ".bin"); const vec3 eye{cam[0], cam[1], cam[2]};
  for (size_t k = 0; k + 3 < d.size(); k += 4) { vec3 p{d[k], d[k + 1], d[k + 2]}; double far = length(p - eye), r = std::min<double>(d[k + 3], far * 0.0016); if (far > 5) drops->inst.push_back(mat4::compose(p, quat{}, {r, r, r})); } drops->instDirty = true; w->add(drops);
  auto mist = points("mist_cards.bin"); const int M = (int)mist.size(); auto o = smokeLike("steam", [=](double t) { return mist[(size_t)(((int)std::floor(t * 90) * 37) % M + M) % M]; }); o.from = -3; o.every = 1 / 90.0; o.life = 1.7; o.size = 1.1; o.grow = 3; o.spread = 0.8; o.vel = {0, 0.3, 0}; o.rise = 0.4; o.opacity = 0.32; o.col = "#d4eef0"; auto fog = w->keep(std::make_shared<Smoke>(o)); w->add(fog->node); w->lateTick([=](double t, World& q) { fog->show(t, q); });
  auto z = points("bolt_line_" + shot + ".bin"); auto bg = std::make_shared<Geometry>(); for (size_t k = 0; k < z.size(); k++) { Vertex v{}; for (int j = 0; j < 3; j++) { v.p[j] = (float)(&z[k].x)[j]; } v.n[1] = 1; bg->v.push_back(v); } for (uint32_t k = 0; k + 3 < z.size(); k += 2) if (length(z[k + 2] - z[k]) < 60) for (uint32_t i : {k, k + 1, k + 3, k, k + 3, k + 2}) bg->i.push_back(i);
  N bolt = mesh(bg, surf("#f2f8ff", {.pattern = Pat::None, .ink = 0, .emit = 4, .side = Side::Double, .unlit = true, .fog = false})); bolt->cast = false; w->add(bolt);
  w->nearShadow = shot == "ondeck" ? ShadowBox{{22, 9, 0}, 26, 120} : ShadowBox{{0, 10, -6}, 95, 200}; w->farShadow = {{0, 10, 0}, 260, 420};
  w->camera = [=](double, Camera& c) { const vec3 F{cam[3], cam[4], cam[5]}, U{cam[6], cam[7], cam[8]}; c.pos = eye; c.fov = cam[9]; c.lookAt(eye + F * 10); const vec3 u = c.rot * vec3{0, 1, 0}; const double turn = std::atan2(dot(cross(u, U), F), dot(u, U)); c.rot = quat::axis(F, turn) * c.rot; }; return w;
}
}
RK_SCENE(storm) { return joinShots({{"outside", 1, [] { return storm("outside"); }}, {"ondeck", 1, [] { return storm("ondeck"); }}}); }
