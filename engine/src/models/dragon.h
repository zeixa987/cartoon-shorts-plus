// A dragon built from nothing but tubes, cones and skins, about 17 m high, wings 22 m wide. y up, metres. It crouches behind the origin (z -10 to -2), looks down toward +z and holds its mouth open. One fixed pose.
// D->mouth is where fire starts, D->breath the direction it blows.
#pragma once
#include "kit.h"
#include "warship.h"   // penLine
namespace rk {
inline double nz(double x, double y, double k = 0) { double v = std::sin(x * 127.1 + y * 311.7 + k * 74.7) * 43758.5453; return v - std::floor(v); }
inline double vnoise(double x, double y, double k = 0) { double i = std::floor(x), j = std::floor(y), a = x - i, b = y - j; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return lerp(lerp(nz(i, j, k), nz(i + 1, j, k), a), lerp(nz(i, j + 1, k), nz(i + 1, j + 1, k), a), b); }
inline double fbm(double x, double y, double k = 0, int n = 5) { double s = 0, a = 0.5, t = 0; for (int q = 0; q < n; q++) { s += a * vnoise(x, y, k + q); t += a; x *= 2.03; y *= 2.03; a *= 0.5; } return s / t; }
struct Rib { vec3 p; double w, h; };                        // a place on the spine, half width, half height
inline vec3 cat(vec3 a, vec3 b, vec3 c, vec3 d, double t) { return (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * 0.5; }
inline Rib ribAt(const std::vector<Rib>& R, double u) { const int n = (int)R.size() - 1; double x = clamp(u) * n; int k = std::min(n - 1, (int)x); double t = x - k; auto g = [&](int i) { return R[std::clamp(i, 0, n)]; }; const Rib a = g(k - 1), b = g(k), c = g(k + 1), d = g(k + 2); const vec3 s = cat({a.w, a.h, 0}, {b.w, b.h, 0}, {c.w, c.h, 0}, {d.w, d.h, 0}, t); return {cat(a.p, b.p, c.p, d.p, t), std::max(0.005, s.x), std::max(0.005, s.y)}; }
struct Frame { vec3 f, r, u; };                             // forward, right, up on the spine
inline Frame frameAt(const std::vector<Rib>& R, double u, vec3 up = {0, 1, 0}) { vec3 f = normalize(ribAt(R, std::min(1.0, u + 0.01)).p - ribAt(R, std::max(0.0, u - 0.01)).p); vec3 r = cross(f, up); if (length(r) < 0.05) r = {1, 0, 0}; r = normalize(r); return {f, r, cross(r, f)}; }
/** Skin over ribs. uv.x runs round the body: 0 = back, 0.5 = belly; uv.y = metres along / tile. square: 1 round .. higher boxier */
inline Geo skin(const std::vector<Rib>& R, int along, int round, double tile, vec3 up = {0, 1, 0}, double square = 1) {
  auto g = std::make_shared<Geometry>(); double run = 0; vec3 last = R[0].p; std::vector<vec3> P;
  for (int i = 0; i <= along; i++) { const double u = (double)i / along; const Rib q = ribAt(R, u); const Frame F = frameAt(R, u, up); run += length(q.p - last); last = q.p;
    for (int j = 0; j <= round; j++) { const double a = 2 * PI * j / round, c = std::cos(a), s = std::sin(a); auto sq = [&](double v) { return std::copysign(std::pow(std::fabs(v), 1 / square), v); }; vec3 d = F.u * (sq(c) * q.h) + F.r * (sq(s) * q.w); P.push_back(q.p + d); g->vert(q.p + d, normalize(F.u * (c / q.h) + F.r * (s / q.w)), {(double)j / round, run / tile}); } }
  for (int i = 0; i < along; i++) for (int j = 0; j < round; j++) { uint32_t a = i * (round + 1) + j, b = a + 1, c = a + round + 1, d = c + 1; vec3 n = cross(P[b] - P[a], P[c] - P[a]); vec3 o{g->v[a].n[0], g->v[a].n[1], g->v[a].n[2]}; if (dot(n, o) > 0) { g->tri(a, b, d); g->tri(a, d, c); } else { g->tri(a, d, b); g->tri(a, c, d); } }
  return g;
}
inline vec3 lerp3(vec3 a, vec3 b, double t) { return a + (b - a) * t; }
inline Geo horn(vec3 a, vec3 b, vec3 c, double r) { return skin({{a, r, r}, {lerp3(a, b, 0.5), r * 0.86, r * 0.86}, {b, r * 0.62, r * 0.62}, {c, 0.01, 0.01}}, 14, 10, 1); }
struct Dragon { N node = group(); vec3 mouth, throat, breath; };
inline Tex scaleSkin() { static Tex t = tex(1024, 1024, [](Canvas& c) {
  c.fillStyle("#1c8f7a"); c.fillRect(0, 0, 1024, 1024); auto g = c.createLinearGradient(0, 0, 1024, 0); g.addColorStop(0, "#0d5d5a"); g.addColorStop(0.22, "#1d9a80"); g.addColorStop(0.4, "#39b98c"); g.addColorStop(0.6, "#39b98c"); g.addColorStop(0.78, "#1d9a80"); g.addColorStop(1, "#0d5d5a"); c.fillStyle(g); c.fillRect(0, 0, 1024, 1024);
  const int N = 32, M = 16; const double w = 1024. / N, h = 1024. / M;
  for (int j = -1; j <= M + 1; j++) for (int i = -1; i <= N; i++) { double x = (i + (j & 1 ? 0.5 : 0)) * w, y = j * h, q = nz(i, (j + M) % M); c.beginPath(); c.moveTo(x, y); c.quadraticCurveTo(x + w * 0.02, y + h * 0.75, x + w / 2, y + h * 1.12); c.quadraticCurveTo(x + w * 0.98, y + h * 0.75, x + w, y); if (q > 0.62) { c.fillStyle(q > 0.85 ? "rgba(150,240,190,0.28)" : "rgba(4,50,60,0.22)"); c.fill(); } c.strokeStyle("rgba(4,44,52,0.75)"); c.lineWidth(4.2); c.stroke(); c.beginPath(); c.moveTo(x + w * 0.2, y + h * 0.35); c.quadraticCurveTo(x + w * 0.25, y + h * 0.7, x + w * 0.48, y + h * 0.92); c.strokeStyle("rgba(190,255,215,0.35)"); c.lineWidth(3); c.stroke(); }
  c.fillStyle("#f2cf8a"); c.fillRect(396, 0, 232, 1024); for (int j = 0; j < 8; j++) { double y = j * 128; auto q = c.createLinearGradient(0, y, 0, y + 128); q.addColorStop(0, "#fbe3a6"); q.addColorStop(0.75, "#e7b56a"); q.addColorStop(1, "#a8683c"); c.fillStyle(q); c.fillRect(396, y, 232, 128); c.fillStyle("#5b2f28"); c.fillRect(396, y + 121, 232, 7); } c.fillStyle("#0a3a40"); c.fillRect(392, 0, 7, 1024); c.fillRect(625, 0, 7, 1024); }, true); return t; }
inline Tex wingSkin() { static Tex t = tex(512, 512, [](Canvas& c) { auto g = c.createLinearGradient(0, 512, 0, 0); g.addColorStop(0, "#8f1f2a"); g.addColorStop(0.5, "#d8482c"); g.addColorStop(1, "#ff9a3c"); c.fillStyle(g); c.fillRect(0, 0, 512, 512); rng r(4); c.lineCap("round"); for (int k = 0; k < 26; k++) { double x = 20 + r() * 472, y = 512; c.beginPath(); c.moveTo(x, y); for (int j = 0; j < 7; j++) { x += (r() - 0.5) * 60; y -= 40 + 30 * r(); c.lineTo(x, y); } c.strokeStyle("rgba(90,14,30,0.35)"); c.lineWidth(2 + 4 * r()); c.stroke(); } }); return t; }
inline std::shared_ptr<Dragon> dragon() {
  auto D = std::make_shared<Dragon>(); N s = group();
  // what it is made of: kit/stuff.h
  const Mat hide = stuff("scales", "", {.map = scaleSkin()}), bone = stuff("bone", "#f3e2bd"), dark = stuff("slime", "#123f44"), plate = stuff("leather", "#e2612e"), green = stuff("scales", "#1f967d", {.size = 1.15}), lid = stuff("scales", "#0f5f5c", {.size = 0.8}), tongue = stuff("slime", "#e8506a");
  const Mat gum = surf("#7a1a2a", {.pattern = Pat::None, .ink = 0, .emit = 0.5, .emitCol = "#ff5a18", .local = true});
  auto put = [&](Geo g, Mat m) { N n = mesh(g, m); s->add(n); return n; };
  // ---- one spine from the tail over the body to the head
  const std::vector<Rib> body{{{-6.6, 1.0, -3.2}, .03, .03}, {{-6.9, 0.5, -5.2}, .16, .16}, {{-5.6, 0.45, -7.4}, .32, .32}, {{-3.4, 0.9, -9.2}, .56, .56}, {{-1.3, 2.2, -10.2}, 1.05, 1.0}, {{0.1, 4.1, -9.7}, 1.7, 1.6}, {{0.35, 6.2, -8.6}, 1.75, 1.6}, {{0.2, 8.1, -8.0}, 1.2, 1.15}, {{-0.5, 9.7, -7.9}, .78, .8}, {{-1.1, 11.2, -7.3}, .64, .68}, {{-1.1, 12.3, -6.0}, .58, .62}, {{-0.6, 12.35, -4.5}, .56, .6}, {{-0.05, 11.6, -3.4}, .55, .56}};
  put(skin(body, 190, 36, 3.6, {0, 0.35, -1}), hide);
  for (int k = 4; k < 46; k++) { double u = 0.03 + 0.93 * k / 46.0; Rib q = ribAt(body, u); Frame F = frameAt(body, u, {0, 0.35, -1}); double z = 0.35 + 0.62 * std::min(1.3, q.w); vec3 b = q.p + F.u * (q.h * 0.92); Geo g = skin({{b - F.f * (z * 0.3), z * .1, z * .42}, {b + F.u * (z * 0.45) - F.f * (z * 0.42), z * .08, z * .3}, {b + F.u * (z * 0.95) - F.f * (z * 0.75), .01, .01}}, 8, 8, 1, F.f); put(g, plate); }
  // ---- head: local x forward, y up, z right
  const vec3 H{0.15, 11.25, -3.05}, f = normalize(vec3{0.42, -0.58, 0.72}), r = normalize(cross(f, vec3{0, 1, 0})), u = cross(r, f); const double S = 1.28; auto at = [&](double x, double y, double z) { return H + (f * x + u * y + r * z) * S; };
  auto part = [&](std::vector<Rib> R, Mat m, double sq = 1.0, vec3 up = {0, 0, 0}) { for (auto& q : R) { q.p = at(q.p.x, q.p.y, q.p.z); q.w *= S; q.h *= S; } return put(skin(R, 26, 22, 3.6, length(up) > 0 ? up : u, sq), m); };
  part({{{-0.75, 0, 0}, .3, .34}, {{-0.45, 0.08, 0}, .56, .52}, {{0.0, 0.16, 0}, .68, .52}, {{0.5, 0.12, 0}, .56, .4}, {{1.05, 0.06, 0}, .4, .27}, {{1.6, 0.08, 0}, .4, .27}, {{1.95, 0.02, 0}, .3, .2}, {{2.08, 0, 0}, .04, .04}}, green, 1.18);
  auto jaw = [&](double x, double y) { const double a = 0.62; const double px = -0.15, py = -0.2; return vec3{px + (x - px) * std::cos(a) + (y - py) * std::sin(a), py - (x - px) * std::sin(a) + (y - py) * std::cos(a), 0}; };
  part({{jaw(-0.35, -0.12), .3, .16}, {jaw(0.1, -0.28), .5, .2}, {jaw(0.7, -0.3), .42, .16}, {jaw(1.3, -0.28), .34, .13}, {jaw(1.72, -0.24), .25, .11}, {jaw(1.86, -0.22), .03, .03}}, lid, 1.15);
  part({{{0.0, -0.17, 0}, .42, .1}, {{0.7, -0.14, 0}, .42, .09}, {{1.3, -0.1, 0}, .3, .08}, {{1.8, -0.08, 0}, .2, .06}}, gum); part({{jaw(0.0, -0.1), .36, .1}, {jaw(0.7, -0.12), .33, .08}, {jaw(1.5, -0.12), .2, .06}}, gum); part({{{-0.35, -0.2, 0}, .34, .3}, {{-0.1, -0.3, 0}, .4, .34}, {{0.1, -0.34, 0}, .3, .26}}, gum);
  part({{jaw(0.15, -0.02), .14, .07}, {jaw(0.7, 0.08), .17, .06}, {jaw(1.2, 0.1), .13, .05}, {jaw(1.6, 0.22), .02, .02}}, tongue);
  auto cone = [&](vec3 a, vec3 d, double r0, Mat m) { vec3 p = at(a.x, a.y, a.z), q = (f * d.x + u * d.y + r * d.z) * S; put(horn(p, p + q * 0.55, p + q, r0 * S), m); };
  for (int e : {-1, 1}) {
    for (int k = 0; k < 7; k++) { double x = 0.5 + 0.22 * k, w = (k < 3 ? 0.44 - 0.03 * k : 0.36 - 0.02 * (k - 3)); cone({x, -0.06, e * w}, {0.02, k == 6 || k == 1 ? -0.36 : -0.22, 0}, k == 6 || k == 1 ? .07 : .052, bone); vec3 j = jaw(0.55 + 0.19 * k, -0.18); cone({j.x, j.y, e * (0.36 - 0.022 * k)}, {0.1, k == 6 ? 0.32 : 0.19, 0}, k == 6 ? .062 : .046, bone); }
    N ball = mesh(sphereGeo(0.215 * S, 24, 16), surf("#ffd53a", {.pattern = Pat::None, .rough = 0.15, .ink = 0, .emit = 0.75, .emitCol = "#ffb300", .local = true}), at(0.28, 0.42, e * 0.42)); s->add(ball); N slit = mesh(sphereGeo(1, 16, 12), surf("#1a0d12", {.pattern = Pat::None, .rough = 0.2, .ink = 0, .local = true}), at(0.395, 0.45, e * 0.53)); Frame F{f, r, u}; mat4 m = mat4::compose({}, quat::between({1, 0, 0}, normalize(f * 0.72 + r * (e * 0.68) + u * 0.1)), {0.09 * S, 0.17 * S, 0.055 * S}); slit->geo->apply(m); s->add(slit);
    part({{{0.02, 0.5, e * 0.5}, .05, .05}, {{0.2, 0.66, e * 0.5}, .16, .1}, {{0.5, 0.52, e * 0.46}, .13, .09}, {{0.74, 0.32, e * 0.36}, .04, .04}}, lid);
    cone({-0.3, 0.48, e * 0.34}, {-1.5, 0.75, e * 0.42}, .17, bone); cone({-0.42, 0.2, e * 0.55}, {-0.9, 0.2, e * 0.55}, .11, bone); cone({-0.36, -0.1, e * 0.52}, {-0.62, -0.12, e * 0.42}, .085, bone); cone({1.55, 0.3, e * 0.17}, {-0.1, 0.24, e * 0.04}, .085, lid);
    s->add(mesh(sphereGeo(0.075 * S, 12, 8), dark, at(1.86, 0.17, e * 0.2)));
  }
  D->mouth = at(1.55, -0.35, 0); D->throat = at(0.4, -0.35, 0); D->breath = normalize(f * 1.0 - u * 0.26);
  // ---- wings
  for (int e : {-1, 1}) {
    const vec3 sh{0.25 + e * 1.25, 7.3, -9.0}, el{e * 4.1, 11.3, -10.2}, wr{e * 5.0, 15.0, -9.0}; const std::vector<vec3> tip{{e * 9.6, 17.6, -9.6}, {e * 11.0, 12.0, -10.4}, {e * 9.4, 7.4, -10.8}, {e * 6.0, 4.9, -10.8}, {0.2 + e * 1.35, 4.6, -10.0}};
    auto limb = [&](std::vector<vec3> P, double a, double b, Mat m) { std::vector<Rib> R; for (size_t k = 0; k < P.size(); k++) { double q = lerp(a, b, (double)k / (P.size() - 1)); R.push_back({P[k], q, q}); } put(skin(R, 24, 12, 1.8, {0, 0, 1}), m); };
    limb({sh, lerp3(sh, el, 0.5) + vec3{0, -0.2, 0}, el}, .62, .36, hide); limb({el, lerp3(el, wr, 0.5) + vec3{e * 0.25, 0, 0}, wr}, .38, .26, hide); put(horn(wr, wr + vec3{-e * 0.35, 0.8, 0.3}, wr + vec3{-e * 0.2, 1.5, 0.9}, .17), bone);
    auto ray = [&](int k, double t) { const vec3 o = k == 4 ? lerp3(wr, sh, 0.0) : wr; vec3 p = lerp3(o, tip[k], t); return p + vec3{e * 0.6, 0.75, 0.5} * (std::sin(PI * t) * (k < 4 ? 0.7 : 0.2)); };
    for (int k = 0; k < 4; k++) limb({ray(k, 0), ray(k, 0.25), ray(k, 0.5), ray(k, 0.75), ray(k, 1)}, .17, .035, lid);
    const Mat web = surf("#ffffff", {.pattern = Pat::None, .rough = 0.5, .ink = 0, .emit = 0.16, .side = Side::Double, .map = wingSkin(), .local = true, .real = 1});
    for (int k = 0; k < 4; k++) { auto g = gridGeo(18, 22, [&](double a, double t) { double dip = 1 - 0.2 * std::sin(PI * a); vec3 p = lerp3(ray(k, t * dip), ray(k + 1, t * dip), a); return p + vec3{0, 0, -0.75} * (std::sin(PI * a) * std::sin(PI * std::min(1.0, t * 0.8)) * t); }); N n = put(g, web); n->order = 0; }
  }
  // ---- legs: they hold on to the rock
  for (int e : {-1, 1}) for (int back : {0, 1}) {
    const vec3 a = back ? vec3{-0.9 + e * 1.0, 3.0, -9.9} : vec3{0.4 + e * 1.35, 6.5, -7.8}, k = back ? vec3{-0.6 + e * 2.9, 3.1, -7.8} : vec3{0.4 + e * 2.7, 4.3, -7.4}, h = back ? vec3{-0.6 + e * 2.7, 0.75, -8.6} : vec3{0.4 + e * 2.1, 2.1, -5.9}, t = back ? vec3{-0.6 + e * 2.9, 0.42, -7.3} : vec3{0.4 + e * 2.1, 1.62, -5.0}; const double z = back ? 1.0 : 0.72;
    put(skin({{a, z * .8, z * .9}, {lerp3(a, k, 0.5), z * .85, z * .85}, {k, z * .56, z * .56}, {lerp3(k, h, 0.55), z * .42, z * .42}, {h, z * .36, z * .36}, {t, z * .42, z * .25}}, 40, 18, 3.6, {0.01, 0, 1}), hide); put(horn(k + vec3{0, 0, -0.1}, k + vec3{e * 0.3, 0.35, -0.3}, k + vec3{e * 0.45, 0.8, -0.7}, z * .2), bone);
    for (int q = -1; q <= 1; q++) { vec3 b = t + vec3{q * 0.34 * z, 0.0, 0.0}, d{q * 0.32, -0.05, 0.75}; put(skin({{b - vec3{0, 0, 0.3}, z * .2, z * .2}, {b + d * (0.5 * z), z * .19, z * .2}, {b + d * z, z * .13, z * .14}}, 8, 10, 1), green); put(horn(b + d * (0.85 * z) + vec3{0, 0.06, 0}, b + d * (1.35 * z) + vec3{0, 0.08, 0}, b + d * (1.75 * z) + vec3{0, -0.25, 0}, z * .13), bone); }
  }
  penLine(s, 0.045); D->node->add(s); return D;
}
}  // namespace rk
