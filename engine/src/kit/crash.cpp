#include "crash.h"
#include "vfx.h"
namespace rk {
namespace {
/** Where a point of the car goes when one end is pushed in. a = outward direction of that end, b = sideways, E = how far the car reaches that way, Z = depth of the zone that folds, k = 0 .. 1. */
struct Fold { vec3 a, b; double E, Z, D, post; bool ends; double rnd;
  vec3 operator()(vec3 p, double k) const { const double along = dot(p, a), side = dot(p, b), d = clamp((along - (E - Z)) / Z); if (d <= 0 && along < E - Z - 0.8) return p; const double dd = std::pow(d, 1.25); const bool pole = post < 50; const double n = pole ? std::exp(-std::pow((side - post) / 0.42, 2)) : 0; vec3 q = p;
    const double w = pole ? 0.56 + 0.44 * n : 0.88 + 0.12 * std::sin(side * 3.1 + rnd), hard = clamp(D / 0.8); q += a * (-k * D * dd * w);
    if (p.y > 0.62 && ends) q.y += k * 0.36 * std::min(1.2, D) * std::exp(-std::pow((along - (E - 0.55 * Z)) / 0.36, 2)) * (0.7 + 0.5 * std::cos(side * 2.1));   // the sheet folds up
    q += b * (k * 0.17 * std::min(1.0, D) * dd * (side > (pole ? post : 0) ? 1 : -1) * (1 - n));
    // sheet metal breaks into flat faces with sharp edges, it does not wave like cloth: zigzags, not sines
    auto zig = [](double x) { const double f = x - std::floor(x); return 4 * std::fabs(f - 0.5) - 1; }; const double e = k * hard * (0.006 + 0.085 * std::pow(d, 0.8));
    q += a * (e * 1.1 * zig(p.y * 1.9 + side * 0.9 + rnd)); q.y += 0.75 * e * zig(along * 2.3 + side * 1.1 + rnd * 0.7); q += b * (0.8 * e * zig(along * 1.7 - p.y * 2.1 + 0.3));
    if (p.y > 1.0 && D > 0.7) { q.y -= k * 0.12 * hard * std::exp(-std::pow((along - (E - Z)) / 0.5, 2)); q += a * (-k * 0.08 * hard); } q.y = std::max(q.y, 0.05); return q; } };
void biggest(N n, std::map<Mat, size_t>& h) { if (n->geo && n->mat) h[n->mat] += n->geo->i.size() * std::max<size_t>(1, n->inst.size()); for (auto& c : n->kids) biggest(c, h); }
void bend(N n, const mat4& M, const Fold& F, double k, Node* out, const std::vector<N>& leave, Mat from, Mat to) {
  if (!n->visible) return; for (auto& q : leave) if (q == n) return; const mat4 W = M * n->matrix();
  if (n->geo) { auto put = [&](const mat4& A) { Geo g = std::make_shared<Geometry>(*n->geo); g->gpu = 0; g->apply(A); bool moved = false; for (auto& v : g->v) { const vec3 p{v.p[0], v.p[1], v.p[2]}, q = F(p, k); moved = moved || length(q - p) > 1e-4; v.p[0] = float(q.x); v.p[1] = float(q.y); v.p[2] = float(q.z); } if (moved) g->computeNormals(9); N m = mesh(g, n->mat == from ? to : n->mat); m->cast = n->cast; m->receive = n->receive; m->order = n->order; out->add(m); };
    if (n->inst.empty()) put(W); else for (auto& i : n->inst) put(W * i); }
  for (auto& c : n->kids) bend(c, W, F, k, out, leave, from, to); }
}  // namespace
void crash(World& w, std::shared_ptr<Car> c, CrashOpt o) {
  const double T = o.t; rng r(int(o.seed) * 131 + 17); const bool front = o.side == "front", rear = o.side == "rear", left = o.side == "left", right = o.side == "right";
  if (!front && !rear && !left && !right) { fprintf(stderr, "crash(): side is front, rear, left or right, not %s\n", o.side.c_str()); exit(1); }
  if (o.wheel > 3) { fprintf(stderr, "crash(): wheel is 0 to 3\n"); exit(1); }
  Fold F{front ? vec3{1, 0, 0} : rear ? vec3{-1, 0, 0} : vec3{0, 0, left ? -1.0 : 1.0}, front || rear ? vec3{0, 0, 1} : vec3{1, 0, 0}, 0, front || rear ? 1.95 : 0.75, o.depth, o.post, front || rear, o.seed}; if (!F.ends) F.D = std::min(F.D, 0.6);
  std::function<void(N, const mat4&)> reach = [&](N n, const mat4& M) { const mat4 W = M * n->matrix(); if (n->geo) for (auto& v : n->geo->v) F.E = std::max(F.E, dot(W.point({v.p[0], v.p[1], v.p[2]}), F.a)); for (auto& q : n->kids) reach(q, W); }; reach(c->body, {});
  std::map<Mat, size_t> h; biggest(c->body, h); Mat paint; size_t most = 0; for (auto& [m, k] : h) if (k > most) { most = k; paint = m; }
  const color p0 = paint->col; const double grey = (p0.r + p0.g + p0.b) / 3; const std::string dull = toHex(p0 * 0.46 + color{grey, grey, grey} * 0.05), pure = toHex(p0);
  const Mat dented = surf(dull, {.rough = 0.6, .grime = 0.35, .side = Side::Double, .local = true, .env = 0.05});
  // three stages of folding, one after the other within two pictures; the wheels stay out of it
  std::vector<N> whole, stage; for (auto& n : c->node->kids) { bool wheel = false; for (auto& q : c->wheels) wheel = wheel || q == n; if (!wheel) whole.push_back(n); }
  for (double k : {0.45, 0.8, 1.0}) { N g = group(); for (auto& n : whole) bend(n, {}, F, k, g.get(), c->wheels, paint, dented); g->visible = false; stage.push_back(g); } for (auto& g : stage) c->node->add(g);
  N hang; if (o.bumper && F.ends) { hang = group(); const double B = c->width * 0.94; const Mat in = surf("#26262c", {.rough = 0.8, .side = Side::Double, .local = true}); auto skin = [&](double y0, double y1, double out) { return gridGeo(18, 4, [=](double u, double v) { const double z = u * B, s = std::fabs(2 * u - 1); return vec3{out - 0.22 * s * s * s + 0.03 * std::sin(u * 23) + 0.05 * std::sin(PI * v), lerp(y0, y1, v) + 0.012 * std::sin(u * 31), z}; }); };
    hang->add(mesh(skin(-0.13, 0.13, 0), dented), mesh(skin(-0.11, 0.09, -0.05), in)); for (auto& q : hang->kids) q->mat = q->mat == in ? in : dented; hang->visible = false; hang->dynamic = true; c->node->add(hang); }
  const vec3 root = F.a * (F.E - 0.86 * F.D * (o.post < 50 ? 0.62 : 0.95) + 0.05) + vec3{0, 0.47, 0} - F.b * (c->width * 0.47);
  w.tick([=](double t, World&) { const double q = t - T; const int st = q < 0 ? -1 : q < 0.034 ? 0 : q < 0.067 ? 1 : 2; for (auto& n : whole) n->visible = st < 0; for (int i = 0; i < 3; i++) stage[i]->visible = i == st; if (o.wheel >= 0) c->wheels[o.wheel]->visible = q < 0.05;
    if (hang) { hang->visible = q > 0.034; const double drop = 0.20 * (1 - std::exp(-9 * std::max(0.0, q)) * std::cos(17 * std::max(0.0, q))); hang->pos = root; hang->rot = (F.a.x < 0 ? quat::axis({0, 1, 0}, 0) : quat{}) * quat::axis({1, 0, 0}, drop) * quat::axis({0, 1, 0}, F.a.x * 0.10 * clamp(q * 6)); hang->scl = {F.a.x < 0 ? -1.0 : 1.0, 1, 1}; } });
  // the wheel: hops, rolls away, falls over
  if (o.wheel >= 0) { N ban = group(), k = std::make_shared<Node>(*c->wheels[o.wheel]); k->pos = {}; k->visible = true; ban->add(k); ban->dynamic = true; w.add(ban); const double R = c->wheelR; const vec3 a{o.at.x, 0, o.at.z}, b{o.wheelTo.x, 0, o.wheelTo.z}, d = b - a; const double yaw = std::atan2(-d.z, d.x), far = length(d), long_ = clamp(0.45 + 0.28 * far, 0.7, 2.2);
    w.tick([=](double t, World&) { const double q = t - T - 0.05; ban->visible = q > 0; if (q <= 0) { ban->pos = {0, -60, 0}; return; } const double u = clamp(q / long_), e = 1 - (1 - u) * (1 - u), j = clamp((q - long_ * 0.9) / 0.45); const vec3 P = mix(a, b, e); ban->pos = {P.x, o.ground + R + 0.7 * o.power * std::fabs(std::sin(u * PI * 1.9)) * (1 - u) - (R - 0.12) * j * j, P.z}; ban->rot = euler(0, yaw, 0) * euler(1.45 * j * j, 0, 0) * euler(0, 0, -far * e / R); }); }
  // glass, paint, plastic
  const Mat gl = surf("#cfeef2", {.rough = 0.05, .side = Side::Double, .env = 0.5}), pt = surf(pure, {.rough = 0.35, .side = Side::Double, .env = 0.1}), bl = surf("#33333a", {.rough = 0.6, .side = Side::Double}); const vec3 D = normalize(vec3{o.dir.x, 0, o.dir.z}), S{-D.z, 0, D.x};
  const Geo shard = gridGeo(3, 3, [](double u, double v) { return vec3{(u - 0.5) * (1.1 - 0.5 * v) + 0.16 * std::sin(v * 5), 0.12 * std::sin(u * 3 + v * 4), (v - 0.5) * (0.8 + 0.3 * u)}; });
  auto fly = [&](N d, vec3 P, vec3 V, double sp, double G, double stop) { d->dynamic = true; w.add(d); w.tick([=](double t, World&) { const double q = t - T; d->visible = q > 0; if (q <= 0) return; const double land = (V.y + std::sqrt(V.y * V.y + 19.6 * std::max(0.0, P.y - G))) / 9.8, hq = std::min(q, land), s = std::max(0.0, q - land), v2 = 0.28 * std::fabs(V.y - 9.8 * land), t2 = v2 / 4.9, s2 = std::min(s, t2);   // flies, bounces once, lies still
      d->pos = {P.x + V.x * (hq + stop * s2), std::max(G, s > 0 ? G + v2 * s2 - 4.9 * s2 * s2 : P.y + V.y * hq - 4.9 * hq * hq), P.z + V.z * (hq + stop * s2)}; const double a = hq + 0.6 * s2, flat = clamp(s / std::max(0.05, t2)); d->rot = euler(lerp(sp * a, 0.0, flat), sp * 0.7 * a, lerp(sp * 0.4 * a, 0.0, flat)); }); };
  for (int i = 0; i < o.bits; i++) { const int kind = i % 5; const double z = kind < 3 ? 0.03 + 0.05 * r() : 0.07 + 0.17 * r() * r(); N d = mesh(shard, kind < 3 ? gl : kind == 3 ? pt : bl); d->scl = {z, z * 0.7, z}; const vec3 V = D * (o.power * (0.2 + 4.6 * r())) + S * (o.power * 3.4 * (2 * r() - 1)) + vec3{0, o.power * (1.0 + 3.7 * r()), 0}; fly(d, o.at + vec3{0.3 * (2 * r() - 1), 0.3 * (r() - 0.3), 0.3 * (2 * r() - 1)}, V, 5 + 14 * r(), o.ground + 0.02 + 0.05 * z, 0.35); }
  if (o.lens) for (int i = 0; i < o.close; i++) { const double z = 0.10 + 0.11 * r(), hit = 0.24 + 0.28 * r(); const vec3 P = o.at + vec3{0, 0.15, 0}, to = *o.lens + S * ((i % 2 ? 1 : -1) * (0.45 + 0.5 * r())) + vec3{0, 0.55 * (r() - 0.35), 0}, V = (to - P) * (1 / hit) + vec3{0, 4.9 * hit, 0}; N d = mesh(shard, i % 3 == 0 ? bl : i % 3 == 1 ? pt : gl); d->scl = {z, z * 0.7, z}; fly(d, P, V, 6 + 7 * r(), o.ground + 0.03, 0.2); }
  if (o.smoke > 0) { smokeColumn(w, o.at + vec3{0, 0.35, 0}, o.at + vec3{0.6, 3.4, -0.6}, 0.13 * o.smoke, 0.8 * o.smoke, "#8c8a8e", "", 0.5, T + 0.12); const vec3 vent = F.a * (F.E - 0.75 * F.D - 0.45) + vec3{0, 0.85, 0};   // it comes out of the folded bonnet, wherever the car is thrown
    const size_t id = w.volumes.size() - 1; w.lateTick([=](double, World& W) { Volume& v = W.volumes[id]; v.from = c->node->matrix().point(vent); v.to = v.from + vec3{0.5, 3.0, -0.7}; v.via = mix(v.from, v.to, 0.5) + vec3{-0.12, 0, 0.1}; }); }
  if (o.dust > 0) smokeColumn(w, {o.at.x, o.ground + 0.15, o.at.z}, vec3{o.at.x, o.ground + 1.0, o.at.z} + S * 2.6 - D * 0.6, 0.22 * o.dust, 0.7 * o.dust, "#b5a68e", "", 0.8, T), w.volumes.back().stop = T + 0.35;
  w.cues.push_back({T, "hit", 0}); w.cues.push_back({T, "clang", -5}); w.cues.push_back({T + 0.01, "blast", -13}); w.cues.push_back({T + 0.2, "debris", -12});
}
}  // namespace rk
