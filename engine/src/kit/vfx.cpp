#include "vfx.h"
#include <stdexcept>
#include <cstdio>
#include <fstream>

namespace rk {
color airLight(const World& w, vec3 at) {
  if (!w.rich) return {1, 1, 1}; const Look& L = w.look; const color s = hex(L.sun.col) * (L.sun.k * 0.42), a = hex(L.amb.col) * (L.amb.k * 0.55), b = hex(L.side.col) * (L.side.k * 0.30); color r{s.r + a.r + b.r + 0.02, s.g + a.g + b.g + 0.02, s.b + a.b + b.b + 0.02};
  for (size_t k = 0; k < w.lamps.size() && k < 8; k++) { auto& q = w.lamps[k]; const double d = length(q.at - at), e = clamp(1 - std::pow(d / q.dist, 4)), p = 0.17 * q.k * L.lamp * std::pow(std::max(d, 0.6), -1.8) * e * e; const color c = mix(q.col, color{1, 0.9, 0.8}, 0.30); r = {r.r + c.r * p, r.g + c.g * p, r.b + c.b * p}; }
  const double m = std::max(r.r, std::max(r.g, r.b)), k = m < 0.6 ? 1 : (0.6 + 0.4 * (1 - std::exp(-(m - 0.6) / 0.4))) / m; return r * k; }
Tex billow(int shape, double age);  // blast.cpp: one picture of a painted cloud, age 0 a tight ball .. 1 torn wisps
namespace {
constexpr int AMONG = 4;            // drawn among the figures, sorted by distance
vec3 ball(rng& r) { for (;;) { vec3 p{r() * 2 - 1, r() * 2 - 1, r() * 2 - 1}; if (dot(p, p) <= 1) return p; } }
void sideways(vec3 n, vec3& a, vec3& b) { a = normalize(cross(n, std::fabs(n.y) < 0.9 ? vec3{0, 1, 0} : vec3{1, 0, 0})); b = cross(n, a); }
/** One painted cloud that always faces the lens. */
struct Cloud {
  N node; Mat mat;
  Cloud() { mat = uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = billow(0, 0), .opacity = 0, .blend = Blend::Card, .depthWrite = false, .unlit = true, .fog = false}); static const Geo g = planeGeo(1, 1); node = mesh(g, mat); node->cast = node->receive = false; node->dynamic = true; node->order = AMONG; }
  void show(const World& w, vec3 at, double size, double opacity, double age, int shape, double turn, double squash, color col) {
    const double d = length(at - w.cam.pos); opacity *= smoothstep(0.35, 1.6, d - size * 0.3); node->visible = opacity > 0.004 && size > 0.01; if (!node->visible) return;
    const double left = dot(w.cam.rot * vec3{1, 0, 0}, w.sunDir) > 0 ? -1 : 1;   // the painted light comes from the left
    { const color q = airLight(w, at); mat->col = {col.r * q.r, col.g * q.g, col.b * q.b}; } mat->s.map = billow(shape, age); mat->s.opacity = opacity; node->pos = at; node->rot = w.cam.rot * quat::axis({0, 0, 1}, turn); node->scl = {size * left, size * squash, 1};
  }
};
/** The clouds are painted in warm dust colours: this takes the warmth out before the wanted colour goes on. */
color airy(const std::string& c) { const color q = hex(c); return {q.r * 1.16, q.g * 1.25, q.b * 1.42}; }
Mat glow(const std::string& col, double k, Tex map, Blend b = Blend::Alpha) { auto m = uniqueMat(col, {.pattern = Pat::None, .side = Side::Double, .map = map, .opacity = 1, .blend = b, .depthWrite = false, .unlit = true, .fog = false}); m->col = m->col * k; return m; }
}  // namespace

// ================================================================== smoke
struct Smoke::Impl { std::vector<Cloud> pool; };
Smoke::Smoke(SmokeOpt q) : node(group()), o(std::move(q)), I(std::make_shared<Impl>()) {
  if (!o.path) throw std::runtime_error("Smoke: .path is missing. It says where the smoke comes out: [=](double t) { return vec3{x(t), 1, 0}; }");
  node->dynamic = true; const int n = (int)std::min(400.0, std::ceil(std::min(o.life, o.to - o.from) / o.every) + 2); for (int k = 0; k < n; k++) { I->pool.emplace_back(); node->add(I->pool.back().node); }
}
void Smoke::show(double t, const World& w) {
  const int n = (int)I->pool.size(); for (auto& c : I->pool) c.node->visible = false; const color col = airy(o.col);
  const long last = (long)std::floor((std::min(t, o.to) - o.from) / o.every), first = std::max(0L, (long)std::ceil((t - o.life - o.from) / o.every));
  for (long k = std::max(first, last - n + 1); k <= last; k++) {
    const double born = o.from + k * o.every, u = t - born, age = u / o.life; if (u < 0 || age >= 1) continue; rng r(o.seed * 7919 + k * 131 + 17); r();
    const vec3 out = ball(r); const double wide = 1 - std::exp(-2.2 * age), go = o.drag > 0.01 ? (1 - std::exp(-o.drag * u)) / o.drag : u, z = o.size * lerp(1, o.grow, std::pow(age, 0.7)) * lerp(0.8, 1.2, r());
    const vec3 p = o.path(born) + o.vel * go + out * (o.spread * (0.25 + wide)) + vec3{0, o.rise * u, 0} + w.wind * (0.5 * u);
    I->pool[k % n].show(w, p, z, o.opacity * smoothstep(0, 0.06, age) * (1 - smoothstep(0.5, 1, age)), 0.06 + 0.9 * age * o.ragged, (int)(k % 4), (r() - 0.5) * 5 + (r() - 0.5) * 1.4 * age, o.squash, col);
  }
}
SmokeOpt smokeLike(const std::string& kind, std::function<vec3(double)> path) {
  SmokeOpt o{.path = std::move(path)};
  if (kind == "exhaust") { o.every = 0.03; o.life = 1.5; o.size = 0.9; o.grow = 3.4; o.spread = 0.35; o.rise = 0.25; }
  else if (kind == "contrail") { o.every = 0.02; o.life = 1.4; o.size = 0.28; o.grow = 2.6; o.spread = 0.07; o.rise = 0; o.opacity = 0.8; o.ragged = 0.7; }
  else if (kind == "steam") { o.every = 0.045; o.life = 2.2; o.size = 0.5; o.grow = 3.2; o.spread = 0.5; o.rise = 0.55; o.opacity = 0.6; o.squash = 0.7; }
  else if (kind == "chimney") { o.every = 0.09; o.life = 3.2; o.size = 0.6; o.grow = 3.6; o.spread = 0.25; o.rise = 1.3; o.col = "#a9abb5"; o.opacity = 0.85; }
  else if (kind == "fire") { o.every = 0.06; o.life = 2.6; o.size = 0.7; o.grow = 3.4; o.spread = 0.35; o.rise = 1.7; o.col = "#4c4852"; }
  else if (kind == "breath") { o.every = 0.06; o.life = 0.9; o.size = 0.08; o.grow = 4; o.spread = 0.03; o.rise = 0.15; o.opacity = 0.5; }
  else throw std::runtime_error("smokeLike: no kind called '" + kind + "'. Have: exhaust, contrail, steam, chimney, fire, breath");
  return o;
}

// ================================================================== flame
Flame::Flame(FlameOpt q) : node(group()), o(q) {
  node->dynamic = true;
  // along the flame: v = 0 at the engine .. 1 at the tip. Each layer fades at its own place
  auto paint = [](double full, double end, double top) { return tex(8, 256, [=](Canvas& c) { c.clear(); for (int j = 0; j < 256; j++) { const double v = 1 - (j + 0.5) / 256; c.fillStyle(rgba("#ffffff", clamp(top * (1 - smoothstep(full, end, v))))); c.fillRect(0, j, 8, 1); } }); };
  Mat mats[] = {glow(o.haze, 1.1, paint(0.02, 0.8, 0.16)), glow(o.edge, 1.7, paint(0.55, 0.98, 0.85)), glow(o.mid, 2.1, paint(0.5, 0.96, 0.95)), glow(o.hot, 2.6, paint(0.4, 0.95, 1))};
  { const double soft[] = {2.2, 1.5, 1.1, 0.8}; for (int k = 0; k < 4; k++) mats[k]->s.melt = soft[k]; }
  const double wide[] = {1.7, 1.18, 0.86, 0.50}, far[] = {0.8, 1.0, 0.86, 0.62};
  std::vector<vec2> prof; for (int k = 0; k <= 26; k++) { const double v = k / 26.0; prof.push_back({(0.72 + 0.42 * std::sin(PI * std::min(1.0, v * 2.6))) * std::pow(1 - v, 0.85), v}); }
  auto g = latheGeo(prof, 16); g->rotateZ(PI / 2);
  for (int layer = 0; layer < 4; layer++) for (int k = 0; k < (layer ? o.tongues : 1); k++) { N n = mesh(g, mats[layer]); n->cast = n->receive = false; n->dynamic = true; n->order = 5 + layer; node->add(n); all.push_back({n, far[layer], wide[layer], layer, k}); }
}
void Flame::show(double t, double power) {
  node->visible = power > 0.02; if (!node->visible) return;
  for (auto& q : all) {
    const double a = 2 * PI * (q.k + 0.25) / o.tongues, s = o.seed * 3.1 + q.k * 2.3, flick = 1 + 0.13 * std::sin(t * 47 + s) + 0.09 * std::sin(t * 83 + s * 1.7) + 0.05 * std::sin(t * 29 + q.layer), one = o.tongues > 1 && q.layer ? 0.58 : 1, off = o.tongues > 1 && q.layer ? 0.5 * o.width : 0;
    const double L = o.length * q.len * flick * lerp(0.35, 1, power) * (q.k % 2 ? 0.86 : 1), W = o.width * q.w * one * (0.55 + 0.45 * power) * (1 + 0.05 * std::sin(t * 61 + s));
    q.n->pos = {0, off * std::sin(a), off * std::cos(a)}; q.n->scl = {L, W, W}; q.n->rot = euler(0, 0.035 * std::sin(t * 23 + s), 0.035 * std::cos(t * 27 + s));
  }
}

// ================================================================== vapour ring
struct Vapour::Impl { std::vector<Cloud> puffs; N ring; Mat mat; };
Vapour::Vapour(VapourOpt q) : node(group()), o(std::move(q)), I(std::make_shared<Impl>()) {
  node->dynamic = true; node->visible = false; for (int k = 0; k < 46; k++) { I->puffs.emplace_back(); node->add(I->puffs.back().node); }
  Tex t = tex(8, 256, [](Canvas& c) { c.clear(); for (int j = 0; j < 256; j++) { const double v = 1 - (j + 0.5) / 256; c.fillStyle(rgba("#ffffff", clamp(0.30 * std::pow(v, 3) + 0.65 * smoothstep(0.78, 0.86, v) * (1 - smoothstep(0.90, 1, v))))); c.fillRect(0, j, 8, 1); } });
  I->mat = glow(o.col, 1.5, t); I->ring = mesh(gridGeo(72, 1, [](double u, double v) { const double a = u * 2 * PI, r = lerp(0.62, 1.03, v); return vec3{std::cos(a) * r, std::sin(a) * r, 0}; }), I->mat); I->ring->cast = I->ring->receive = false; I->ring->dynamic = true; I->ring->order = AMONG; node->add(I->ring);
}
void Vapour::show(double t, const World& w) {
  const double u = t - o.start, age = u / o.life; node->visible = u > 0 && age < 1; if (!node->visible) return;
  const vec3 n = normalize(o.normal), mid = o.path ? o.path(t) : o.at; vec3 a, b; sideways(n, a, b); const double R = o.radius * (1 - std::exp(-3.4 * age)), fade = 1 - smoothstep(0.45, 1, age); const color col = airy(o.col); rng r(11);
  I->ring->pos = mid; I->ring->rot = quat::between({0, 0, 1}, n); I->ring->scl = {R, R, R}; I->mat->s.opacity = clamp(o.opacity * 1.1 * fade * smoothstep(0, 0.05, age));
  for (size_t k = 0; k < I->puffs.size(); k++) { const double th = 2 * PI * (k + r()) / I->puffs.size(), rr = R * lerp(0.93, 1.07, r()), z = o.puff * lerp(0.6, 1.25, r()) * (0.4 + 1.1 * age); I->puffs[k].show(w, mid + a * (std::cos(th) * rr) + b * (std::sin(th) * rr) + n * ((r() - 0.5) * 0.4 * o.puff), z, o.opacity * fade * smoothstep(0, 0.08, age) * lerp(0.5, 1, r()), 0.25 + 0.7 * age, (int)(k % 4), r() * 6, 0.9, col); }
}

// ================================================================== cloud deck
struct CloudDeck::Impl { struct One { vec2 p; double size, turn, tone, y; int shape; }; std::vector<One> all; std::vector<Cloud> clouds, rim; };
CloudDeck::CloudDeck(CloudDeckOpt q) : node(group()), o(q), I(std::make_shared<Impl>()) {
  node->dynamic = true; rng r(o.seed * 31 + 5); const double step = o.puff * 0.36; int row = 0;
  for (double z = -o.half.y; z <= o.half.y; z += step, row++) for (double x = -o.half.x + (row % 2) * step / 2; x <= o.half.x; x += step) { I->all.push_back({{x + (r() - 0.5) * step * 0.7, z + (r() - 0.5) * step * 0.7}, o.puff * lerp(0.95, 1.5, r()), r() * 6, lerp(0.8, 1.08, r()), (r() - 0.5) * o.puff * 0.25, (int)(r() * 4) % 4}); if (I->all.size() > 900) throw std::runtime_error("CloudDeck: too many clouds. Make .puff larger or .half smaller"); }
  for (size_t k = 0; k < I->all.size(); k++) { I->clouds.emplace_back(); node->add(I->clouds.back().node); } for (int k = 0; k < 64; k++) { I->rim.emplace_back(); node->add(I->rim.back().node); }
}
void CloudDeck::show(double t, const World& w) {
  const double u = t - o.open, H = u <= 0 ? 0 : o.hole * (1 - std::exp(-4.2 * u)) + 0.25 * o.hole * (1 - std::exp(-0.5 * u)); const color base = airy(o.col), lit = airy(o.rim);
  for (size_t k = 0; k < I->all.size(); k++) {   // nothing stays inside the hole: every cloud slides outward, those close to it the most
    const auto& q = I->all[k]; vec2 d = q.p - o.centre; const double r0 = std::max(1e-3, std::hypot(d.x, d.y)), r1 = std::sqrt(r0 * r0 + H * H * 1.5), edge = H > 0 ? std::exp(-(r1 - H * 1.1) / (0.45 * o.puff)) : 0; const vec2 p = o.centre + d * (r1 / r0);
    I->clouds[k].show(w, o.at + vec3{p.x + w.wind.x * t * 0.6, q.y, p.y}, q.size, 1, 0.10 + 0.12 * q.tone, q.shape, q.turn + 0.03 * t, 0.9, mix(base * q.tone, lit, clamp(edge) * 0.75));
  }
  rng r(77); for (size_t k = 0; k < I->rim.size(); k++) { const double th = 2 * PI * (k + r()) / I->rim.size(), far = r(), R = H * lerp(1.02, 1.3, far), z = o.puff * lerp(0.28, 0.6, r()) * smoothstep(0, 0.25, u); const double y = (r() - 0.6) * o.puff * 0.3; I->rim[k].show(w, o.at + vec3{o.centre.x + std::cos(th) * R + w.wind.x * t * 0.6, y, o.centre.y + std::sin(th) * R}, z, u > 0 ? 1 : 0, 0.1 + 0.25 * r(), (int)(k % 4), r() * 6 + 0.2 * u, 0.9, mix(lit, base, 0.25 * far)); }
}

// ================================================================== rays
Rays::Rays(int count, const std::string& col) : node(group()) {
  Tex t = tex(512, 512, [=](Canvas& c) { c.clear(); for (int j = 0; j < 512; j++) for (int i = 0; i < 512; i++) { const double x = (i + 0.5) / 256 - 1, y = (j + 0.5) / 256 - 1, r = std::hypot(x, y), a = std::atan2(y, x); const double k = std::floor((a / (2 * PI) + 0.5) * count), wide = 0.55 + 0.35 * std::sin(k * 2.4), beam = smoothstep(1 - wide, 1 - wide + 0.35, std::fabs(std::sin((a / (2 * PI) + 0.5) * count * PI))), v = clamp((0.75 * beam * smoothstep(0.04, 0.2, r) + 0.8 * std::exp(-r * r * 60)) * std::pow(1 - smoothstep(0.1, 1, r), 1.3)); uint8_t* p = &c.px[(j * 512 + i) * 4]; for (int q = 0; q < 4; q++) p[q] = (uint8_t)(255 * v); } });
  mat = glow(col, 1.6, t); auto m = mesh(planeGeo(1, 1), mat); m->cast = m->receive = false; m->order = 3; node->add(m); node->dynamic = true; node->visible = false;
}
void Rays::show(double k, vec3 at, double size, const World& w, double turn) { k = clamp(k); node->visible = k > 0.01; mat->s.opacity = k; node->pos = at; node->rot = w.cam.rot * quat::axis({0, 0, 1}, turn); node->scl = vec3{1, 1, 1} * size; }

// ================================================================== comic lines
FocusLines::FocusLines(int count, const std::string& col) : node(group()) {
  Tex t = tex(1024, 1024, [=](Canvas& c) { c.clear(); c.translate(512, 512); rng r(9); c.fillStyle("#ffffff"); for (int k = 0; k < count; k++) { const double a = 2 * PI * (k + r() * 0.8) / count, in = lerp(150, 300, r()), wide = lerp(0.006, 0.022, r()); c.beginPath(); c.moveTo(std::cos(a) * in, std::sin(a) * in); c.lineTo(std::cos(a - wide) * 512, std::sin(a - wide) * 512); c.lineTo(std::cos(a + wide) * 512, std::sin(a + wide) * 512); c.fill(); } });
  mat = glow(col, 1.6, t); auto m = mesh(planeGeo(1, 1), mat); m->cast = m->receive = false; m->order = 12; node->add(m); node->dynamic = true; node->visible = false;
}
void FocusLines::show(double k, double t, const World& w, vec2 middle) {
  k = clamp(k); node->visible = k > 0.01; if (!node->visible) return; const double D = 0.3, high = 2 * D * std::tan(rad(w.cam.fov) / 2), wide = high * 9 / 16, step = std::floor(t * 15 + 1e-6);   // a new drawing every second frame
  mat->s.opacity = 0.85 * k; node->pos = w.cam.pos + w.cam.rot * vec3{middle.x * wide / 2, middle.y * high / 2, -D}; node->rot = w.cam.rot * quat::axis({0, 0, 1}, step * 2.4); node->scl = vec3{1, 1, 1} * (high * lerp(1.9, 1.45, k) * std::max(1.0, frameAspect * 0.8));
}

// ================================================================== lines of air
WindLines::WindLines(WindLinesOpt q) : node(group()), o(q) {
  Tex t = tex(256, 8, [](Canvas& c) { c.clear(); for (int i = 0; i < 256; i++) { const double u = (i + 0.5) / 256; c.fillStyle(rgba("#ffffff", clamp(smoothstep(0, 0.35, u) * (1 - smoothstep(0.75, 1, u))))); c.fillRect(i, 0, 1, 8); } });
  mat = glow("#ffffff", 1.3, t); N n = mesh(planeGeo(1, 1), mat); n->inst.resize(o.count * 2); n->cast = n->receive = false; n->dynamic = true; n->order = 3; node->add(n); node->dynamic = true; show(0);
}
void WindLines::show(double t, double k) {
  node->visible = k > 0.01; if (!node->visible) return; mat->s.opacity = o.opacity * clamp(k); N n = node->kids[0]; const double v = length(o.vel); const vec3 d = normalize(o.vel); const quat q = quat::between({1, 0, 0}, d); const double span = 2 * (std::fabs(d.x) * o.half.x + std::fabs(d.y) * o.half.y + std::fabs(d.z) * o.half.z);
  vec3 a, b; sideways(d, a, b); const double A = std::fabs(a.x) * o.half.x + std::fabs(a.y) * o.half.y + std::fabs(a.z) * o.half.z, B = std::fabs(b.x) * o.half.x + std::fabs(b.y) * o.half.y + std::fabs(b.z) * o.half.z; rng r(o.seed * 13 + 3);
  for (int i = 0; i < o.count; i++) { const double start = r(), speed = lerp(0.75, 1.25, r()), u = start + v * speed * t / span, s = (u - std::floor(u) - 0.5) * span, L = o.length * lerp(0.5, 1.5, r()), w = o.thick * lerp(0.6, 1.5, r()); const vec3 p = o.at + d * s + a * ((r() * 2 - 1) * A) + b * ((r() * 2 - 1) * B); for (int c = 0; c < 2; c++) n->inst[i * 2 + c] = mat4::compose(p, q * quat::axis({1, 0, 0}, c * PI / 2), {L, w, w}); }   // two crossed strips, so a line never disappears edge on
  n->instDirty = true;
}

// ================================================================== splash
struct Splash::Impl { N drops, foam; std::vector<Cloud> mist; Mat foamMat; };
Splash::Splash(SplashOpt q) : node(group()), o(q), I(std::make_shared<Impl>()) {
  node->dynamic = true; node->visible = false; I->drops = mesh(sphereGeo(1, 10, 8), surf(o.water, {.pattern = Pat::None, .rough = 0.12, .ink = 0, .local = true, .env = 0.5})); I->drops->inst.resize(260); I->drops->cast = false; I->drops->dynamic = true; node->add(I->drops);
  Tex t = tex(256, 256, [](Canvas& c) { c.clear(); c.strokeStyle(rgba("#ffffff", 0.95)); for (int k = 0; k < 3; k++) { c.lineWidth(k ? 5 : 11); c.beginPath(); c.arc(128, 128, 118 - k * 26, 0, 2 * PI); c.stroke(); } });
  I->foamMat = glow(o.col, 1, t); I->foam = mesh(planeGeo(2, 2), I->foamMat, {}, euler(-PI / 2, 0, 0)); I->foam->cast = I->foam->receive = false; I->foam->dynamic = true; I->foam->order = 2; node->add(I->foam); for (int k = 0; k < 26; k++) { I->mist.emplace_back(); node->add(I->mist.back().node); }
}
void Splash::show(double t, const World& w) {
  const double u = t - o.start, S = o.size, T = std::sqrt(S) * 1.7; node->visible = u > 0 && u < T; if (!node->visible) return; rng r(o.seed * 17 + 3); const double g = 9.8;
  for (auto& m : I->drops->inst) { const double th = r() * 2 * PI, up = std::sqrt(2 * g * S) * lerp(0.35, 1.05, r()), out = std::sqrt(S) * lerp(0.4, 1.7, r()), z = 0.020 * S * (0.25 + 1.3 * std::pow(r(), 3)), y = up * u - g / 2 * u * u; const vec3 v{std::cos(th) * out, up - g * u, std::sin(th) * out}; const double e = y > -0.05 ? z : 1e-4; m = mat4::compose(o.at + vec3{v.x * u + std::cos(th) * 0.15 * S, std::max(y, -0.05), v.z * u + std::sin(th) * 0.15 * S}, quat::between({0, 1, 0}, normalize(v)), {e, e * (1 + 0.55 * length(v)), e}); }
  I->drops->instDirty = true; const double age = u / T, R = S * (0.3 + 1.9 * std::sqrt(age)); I->foam->pos = o.at + vec3{0, 0.03, 0}; I->foam->scl = {R, R, R}; I->foamMat->s.opacity = 1 - smoothstep(0.35, 1, age); const color col = airy(o.col);
  for (size_t k = 0; k < I->mist.size(); k++) { const double th = 2 * PI * (k + r()) / I->mist.size(), up = std::sqrt(2 * g * S) * lerp(0.2, 0.8, r()), y = std::max(0.02, up * u - g / 2 * u * u * 0.8), q = S * (0.18 + 0.55 * std::sqrt(age)) * lerp(0.6, 1.2, r()); I->mist[k].show(w, o.at + vec3{std::cos(th) * q, y, std::sin(th) * q}, S * lerp(0.35, 0.7, r()) * (0.6 + 0.9 * age), 0.62 * smoothstep(0, 0.05, age) * (1 - smoothstep(0.12, 0.62, age)), 0.48 + 0.5 * age, (int)(k % 4), r() * 6, 1, col); }
}

// ================================================================== sparks
Sparks::Sparks(SparksOpt q) : node(group()), o(q) {
  node->dynamic = true; node->visible = false; N n = mesh(o.drag > 0 ? sphereGeo(0.62, 7, 5) : boxGeo(1, 1, 1), surf("#ffffff", {.pattern = Pat::None, .ink = -1, .local = true, .unlit = true, .fog = false})); n->inst.resize(o.count); n->instCol.resize(o.count); n->cast = n->receive = false; n->dynamic = true; node->add(n);
}
void Sparks::show(double t) {
  const bool on = o.to > o.start; const double end = on ? o.to : o.start; node->visible = t > o.start && t < end + o.life * 1.3; if (!node->visible) return; vec3 a, b; const vec3 d = normalize(o.dir); sideways(d, a, b);
  for (int k = 0; k < o.count; k++) {
    double born = o.start; long turn = 0; if (on) { const double shift = o.life * k / o.count; turn = (long)std::floor((t - o.start - shift) / o.life); born = o.start + shift + turn * o.life; }
    rng r(o.seed * 101 + k * 37 + turn * 7331 + 9); r(); const double u = t - born, life = o.life * lerp(0.5, 1.25, r()), th = r() * 2 * PI, c = o.cone * std::sqrt(r()); mat4& m = node->kids[0]->inst[k]; const vec3 box{(r() * 2 - 1) * o.half.x, (r() * 2 - 1) * o.half.y, (r() * 2 - 1) * o.half.z}; const double big = o.drag > 0 ? 0.55 + 1.25 * std::pow(r(), 3) : 1, blink = 0.75 + 0.25 * std::sin(u * (9 + 14 * r()) + k); const double left = 1 - u / life; if (u < 0 || turn < 0 || left <= 0 || born > end) { m = mat4::compose({0, -1e3, 0}, {}, {1e-4, 1e-4, 1e-4}); continue; }
    vec3 v = normalize(d + a * (std::cos(th) * c) + b * (std::sin(th) * c)) * (o.speed * lerp(0.4, 1.1, r())); vec3 p = o.at + box;
    if (o.drag > 0) { const double e = std::exp(-o.drag * u), g = (1 - e) / o.drag, f = r() * 6, q = r() * 6, h = o.swirl * smoothstep(0, 0.6, u); const vec3 air = o.wind * lerp(0.55, 1.45, r());   // flakes: thrown out, stopped by the air, carried along, whirled about
      p += v * g + air * (u - g) + vec3{std::sin(u * 2.1 + f) + 0.5 * std::sin(u * 4.7 + q), 0.5 * std::sin(u * 2.9 + q), std::cos(u * 1.8 + q) + 0.5 * std::sin(u * 5.3 + f)} * h; v = v * e + air * (1 - e) + vec3{2.1 * std::cos(u * 2.1 + f), 1.45 * std::cos(u * 2.9 + q), -1.8 * std::sin(u * 1.8 + q)} * h; }
    else { p += v * u + vec3{0, -4.9 * u * u, 0}; v.y -= 9.8 * u; }
    { const color hot = hex(o.col); const double c1 = smoothstep(0.0, o.drag > 0 ? 0.3 : 0.45, left), c2 = smoothstep(o.drag > 0 ? 0.2 : 0.55, 1.0, left); node->kids[0]->instCol[k] = color{hot.r * lerp(0.9, 3.6, c1) + 0.4 * c2, hot.g * hot.g * lerp(0.15, 3.0, c1) + 0.9 * c2, hot.b * lerp(0.1, 1.2, c1) + 0.12 * c2} * (o.drag > 0 ? blink : 1); }   // cools from yellow to dark red if (p.y < o.ground + 0.01) { p.y = o.ground + 0.01 + 0.35 * (o.ground - p.y); v.y = -v.y * 0.4; }
    m = mat4::compose(p, quat::between({1, 0, 0}, normalize(v)), o.drag > 0 ? vec3{o.thick * big * (1.3 + 0.35 * std::min(length(v), 6.0)), o.thick * big, o.thick * big} * smoothstep(0, 0.12, left) * smoothstep(0, 0.12, u) : vec3{0.03 + 0.035 * length(v) * left, o.thick * left, o.thick * left});
  }
  node->kids[0]->instDirty = true;
}

void embers(World& w, vec3 at, vec3 half, int count, vec3 wind, double size, double life, double seed, const std::string& col) {
  auto s = w.keep(std::make_shared<Sparks>(SparksOpt{.at = at, .start = -2.5 * life, .to = 1e6, .count = count, .speed = 1.2, .cone = 1.2, .life = life, .thick = size * 0.5, .ground = -1e6, .col = col, .seed = seed, .half = half, .wind = wind, .drag = 1.6, .swirl = 0.16 * std::max(1.0, length(wind)) }));
  w.add(s->node); s->show(0); w.tick([=](double t, World&) { s->show(t); }); }

// ------------------------------------------------------------------ volumes and their light
static double flicker(double t, double seed) { auto n = [](double x) { const double i = std::floor(x), f = x - i; auto h = [](double q) { const double s = std::sin(q * 127.1) * 43758.5453; return s - std::floor(s); }; return lerp(h(i), h(i + 1), f * f * (3 - 2 * f)); }; return 1 + 0.16 * (n(t * 9 + seed * 17) - 0.5) + 0.12 * (n(t * 21 + seed * 31) - 0.5); }
static vec3 toward(vec3 from, vec3 aim) { vec3 d = aim - from; d.y = 0; const double l = length(d); return l > 1e-6 ? d / l : vec3{0, 0, 1}; }
void lightFromFire(World& w, double sun, double shade, double bounce) { w.look.sun.k *= sun; w.look.amb.k *= shade; w.look.side.k *= shade; w.rich = true; w.bounce = bounce; }
void fire(World& w, Volume v, vec3 aim, double power) {
  v.kind = "fire"; const size_t me = w.volumes.size(); w.volumes.push_back(v); w.rich = true; if (w.bounce <= 0) w.bounce = 0.5; const double len = std::max(0.01, length(v.via - v.from) + length(v.to - v.via)); auto along = [v](double u) { return (v.from * (1 - u) + v.via * u) * (1 - u) + (v.via * (1 - u) + v.to * u) * u; };
  struct L { vec3 p; double k, reach, u; const char* c; }; std::vector<L> l; const double z = v.pool > 0 ? v.pool : 2.6 * std::max(v.r0, v.r1); const vec3 out = toward(v.to, aim);
  l.push_back({v.to + out * (0.4 * z) + vec3{0, 0.72 * z, 0}, 6.2 * z * z, std::max(4.0, 8.5 * z), 1, "#ff8c38"}); if (len > 3 * z) { l.push_back({along(0.12), 0.62 * z * z, 4.7 * z, 0.12, "#ffb060"}); l.push_back({along(0.45), 2.2 * z * z, 6.4 * z, 0.45, "#ff9440"}); l.push_back({along(0.75), 2.2 * z * z, 6.4 * z, 0.75, "#ff9640"}); }
  const size_t first = w.lamps.size(); if (first + l.size() > 8) fprintf(stderr, "fire(): only eight lamps can shine at a time, %zu are too many\n", first + l.size() - 8); for (auto& q : l) w.lamps.push_back({q.p, v.tint.empty() ? hex(q.c) : hex(v.tint), 0, q.reach}); if (w.keyLamp < 0) { w.keyLamp = (int)first; w.keyAim = aim; }
  { const bool from0 = v.start <= 0; const double T = std::max(0.0, v.start), long_ = v.stop < 1e8 ? v.stop - T : 1e9; if (!from0) w.cues.push_back({T, "whoosh", -10}); w.cues.push_back({T, len > 3 * z ? "breath" : "fire", len > 3 * z ? -9.0 : -15.0, long_}); }
  auto set = [=](double t, World& q) { if (v.move) { Volume& u = q.volumes[me]; u.move(t, u.from, u.via, u.to); for (size_t k = 0; k < l.size(); k++) { auto curve = [&](const Volume& a) { const double s = l[k].u; return (a.from * (1 - s) + a.via * s) * (1 - s) + (a.via * (1 - s) + a.to * s) * s; }; q.lamps[first + k].at = l[k].p + curve(u) - curve(v); } }
    for (size_t k = 0; k < l.size(); k++) { const double front = (t - v.start) * 15 * v.speed / len, tail = (t - v.stop) * 15 * v.speed / len; q.lamps[first + k].k = l[k].k * power * v.bright * flicker(t, k + 1.0 + v.seed) * smoothstep(l[k].u * 0.8, l[k].u + 0.35, front) * (1 - smoothstep(l[k].u - 0.1, l[k].u + 0.5, tail)); } }; w.tick(set); set(0, w); }
void smokeColumn(World& w, vec3 from, vec3 to, double r0, double r1, const std::string& col, const std::string& glow, double speed, double start) {
  Volume v; v.kind = "smoke"; v.from = from; v.to = to; v.via = {from.x + (to.x - from.x) * 0.2, (from.y + to.y) / 2, from.z + (to.z - from.z) * 0.2}; v.r0 = r0; v.r1 = r1; v.speed = speed; v.start = start; v.col = col; v.glow = glow; v.seed = 1 + w.volumes.size() * 2.3; w.volumes.push_back(v); }
void explode(World& w, vec3 at, double t0, double size, vec3 aim, const std::string& col, int bits) {
  Volume v; v.kind = "blast"; v.from = v.via = v.to = at; v.size = size; v.start = t0; v.life = 2.2 + 0.25 * size; v.col = col; v.seed = 1 + w.volumes.size() * 1.7; w.volumes.push_back(v); w.rich = true;
  w.cues.push_back({t0, "blast", -1}); w.cues.push_back({t0 + 0.35, "debris", -13});
  if (bits > 0) for (int k = 0; k < 2; k++) { SparksOpt s; s.at = at; s.start = t0; s.count = k ? bits / 2 : bits; s.speed = (k ? 3.4 : 5.2) * std::sqrt(size) * 1.6; s.cone = k ? 2.2 : 1.7; s.life = k ? 1.9 : 1.15; s.thick = (k ? 0.030 : 0.020) * std::sqrt(size); s.ground = at.y - 0.6 * std::min(1.0, at.y / 0.6); s.seed = v.seed + k; if (k) { s.drag = 1.8; s.wind = {0.4, 1.1, 0.1}; s.swirl = 0.3; } auto q = w.keep(std::make_shared<Sparks>(s)); w.add(q->node); w.tick([=](double t, World&) { q->show(t); }); } if (w.bounce <= 0) w.bounce = 0.5;
  const size_t n = w.lamps.size(); w.lamps.push_back({at + toward(at, aim) * (0.5 * size) + vec3{0, 0.8 * size, 0}, hex("#ffa04a"), 0, 9 * size}); if (n >= 8) fprintf(stderr, "explode(): only eight lamps can shine at a time\n"); if (w.keyLamp < 0) { w.keyLamp = (int)n; w.keyAim = aim; }
  w.tick([=](double t, World& q) { const double a = t - t0; q.lamps[n].k = a <= 0 ? 0 : 7 * size * size * smoothstep(0, 0.05, a) * std::exp(-2.6 * a) * flicker(t, 3 + v.seed); }); }
void lightning(World& w, vec3 from, vec3 to, double t0, double thick, double seed, const std::string& col) {
  auto g = std::make_shared<Geometry>(); rng r((uint32_t)(seed * 977 + 5)); const vec3 side0 = normalize(cross(to - from, vec3{0.13, 0.05, 1}));
  std::function<void(vec3, vec3, double, int)> run = [&](vec3 a, vec3 b, double wide, int deep) {
    std::vector<vec3> P{a, b}; double off = length(b - a) * 0.13; for (int q = 0; q < 6; q++) { std::vector<vec3> Q; for (size_t k = 0; k + 1 < P.size(); k++) { Q.push_back(P[k]); Q.push_back((P[k] + P[k + 1]) * 0.5 + vec3{r() - 0.5, (r() - 0.5) * 0.4, r() - 0.5} * (2 * off)); } Q.push_back(P.back()); P = Q; off *= 0.52; }
    for (int turn = 0; turn < 2; turn++) for (size_t k = 0; k + 1 < P.size(); k++) { const vec3 d = normalize(P[k + 1] - P[k]), s = normalize(turn ? cross(d, side0) : side0); auto at = [&](size_t i) { return wide * (deep ? 1 - 0.9 * i / P.size() : 1) * 0.5; }; g->quad(P[k] - s * at(k), P[k] + s * at(k), P[k + 1] + s * at(k + 1), P[k + 1] - s * at(k + 1)); }
    if (deep < 2) for (int q = 0; q < (deep ? 1 : 4); q++) { const size_t k = (size_t)(P.size() * (0.15 + 0.6 * r())); const vec3 d = b - a; run(P[k], P[k] + d * (0.16 + 0.2 * r()) + vec3{r() - 0.5, 0, r() - 0.5} * (length(d) * 0.35), wide * 0.45, deep + 1); } };
  { const double d = length(vec3{(from.x + to.x) / 2, 1.6, (from.z + to.z) / 2}); w.cues.push_back({t0, "zap", -12}); w.cues.push_back({t0 + clamp(d / 340, 0.05, 1.5), "thunder", -3}); }
  run(from, to, thick, 0); N n = mesh(g, surf("#ffffff", {.pattern = Pat::None, .ink = 0, .emit = 5, .emitCol = col, .side = Side::Double, .unlit = true, .fog = false})); n->cast = false; n->visible = false; w.add(n);
  const size_t L = w.lamps.size(); const double far = length(to - from); w.lamps.push_back({(from + to) * 0.5, hex(col), 0, far * 4}); if (L >= 8) fprintf(stderr, "lightning(): only eight lamps can shine at a time\n");
  w.tick([=](double t, World& q) { const double a = t - t0, k = a < 0 || a > 0.35 ? 0 : a < 0.1 ? 1 : a < 0.16 ? 0.12 : 0.85 * (1 - (a - 0.16) / 0.19); n->visible = k > 0.05; q.lamps[L].k = 0.35 * k * std::pow(far * 0.5, 1.8); }); }
struct BakedShape::Impl { std::string file; double fps = 30; std::vector<uint64_t> at; std::vector<Geo> got; bool loop = false; };
BakedShape::BakedShape(const std::string& file, Mat m, bool loop) : I(std::make_shared<Impl>()) {
  std::ifstream f(file, std::ios::binary); char tag[4]; uint32_t n = 0; float fps = 30; f.read(tag, 4); f.read((char*)&n, 4); f.read((char*)&fps, 4); if (!f || std::string(tag, 4) != "SHP1" || !n) throw std::runtime_error("BakedShape: cannot read " + file + " (make it with short.py simulate, next to the scene: shapeFile(__FILE__, \"name.shape\"))");
  I->file = file; I->fps = fps; I->loop = loop; I->at.resize(n); I->got.resize(n); f.read((char*)I->at.data(), n * 8); length = n / (double)fps; node = mesh(geometry(), m); show(0); }
void BakedShape::show(double t) {
  const int n = (int)I->at.size(); int k = (int)std::floor(t * I->fps + 1e-6); k = I->loop ? ((k % n) + n) % n : std::clamp(k, 0, n - 1); Geo& g = I->got[k];
  if (!g) { g = std::make_shared<Geometry>(); std::ifstream f(I->file, std::ios::binary); f.seekg((std::streamoff)I->at[k]); uint32_t c[2]; f.read((char*)c, 8); g->v.resize(c[0]); g->i.resize(c[1]); f.read((char*)g->v.data(), c[0] * sizeof(Vertex)); f.read((char*)g->i.data(), c[1] * 4); if (!f) throw std::runtime_error("BakedShape: " + I->file + " is cut off"); }
  node->visible = !g->i.empty(); if (node->visible) node->geo = g; }
std::string shapeFile(const std::string& scene, const std::string& name) { return scene.substr(0, scene.find_last_of("/\\") + 1) + name; }
N tubWater(World& w, vec3 at, TubWaterOpt o) {
  N n = group(); n->dynamic = true; n->pos = at; const double low = (o.bottom > 0 ? o.bottom : o.r * 0.8) * 0.97; const auto m = surf(o.floor, {.rough = 0.8, .side = Side::Double, .local = true}); n->add(mesh(cylinderGeo(low, low, 0.004, 40), m, {0, -o.deep, 0}), mesh(cylinderGeo(o.r * 0.985, low, o.deep, 40, true), m, {0, -o.deep / 2, 0}));
  N top = mesh(cylinderGeo(o.r, o.r, 0.002, 48), uniqueMat(o.col, {.pattern = Pat::None, .rough = 0.12, .env = 0.35, .opacity = o.opacity, .blend = Blend::Alpha, .depthWrite = false})); top->order = 7; top->cast = false; n->add(top);
  for (auto& f : o.dips) for (int k = 0; k < 3; k++) {                                     // one ring stays at the arm, two run outward
    auto q = uniqueMat("#ffffff", {.pattern = Pat::None, .opacity = 0.9, .blend = Blend::Alpha, .depthWrite = false, .unlit = true}); N ring = mesh(torusGeo(1, k ? 0.03 : 0.09, 6, 40), q); ring->order = 8; ring->cast = false; ring->dynamic = true; n->add(ring);
    w.lateTick([=](double t, World&) { const vec3 h = f(t); const double u = std::fmod(t * 1.3 + k * 0.5, 1.0), size = k ? 0.05 + 0.07 * u : 0.042 + 0.003 * std::sin(t * 17), x = h.x - at.x, z = h.z - at.z; const bool in = h.y < at.y + 0.02 && std::hypot(x, z) + size < o.r; ring->visible = in; ring->pos = {x, 0.004, z}; ring->rot = euler(PI / 2, 0, 0); ring->scl = {size, size, size}; ring->mat->s.opacity = k ? 0.75 * (1 - u) : 0.9; });
  }
  w.add(n); return n;
}
}  // namespace rk
