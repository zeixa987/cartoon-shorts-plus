// Paints one frame of a figure: head, hair, torso, limbs, seat belt. Line rules:
// the figure is a thick cut-out: its whole silhouette is dragged toward the shade side, so head, hair and body get a contour of 4 units there where the light comes from and 16 opposite. limbs 5.5 % of the head's width, hands plain discs twice the arm, shade a soft blue that creeps in from the edge.
#include "people_int.h"

namespace rk::people {

// ------------------------------------------------------------------ cut-out thickness
/** Figures are thick cut-outs: seen from the side their edge shows as a band of ink. wall = how far the back face slides, in units. */
static void thickness(Canvas& c, vec2 wall, double rot, const std::function<void()>& silhouette) {
  double len = length(wall); if (len < 0.4) return; double a = rad(-rot); vec2 w{wall.x * std::cos(a) - wall.y * std::sin(a), wall.x * std::sin(a) + wall.y * std::cos(a)};
  int n = std::max(2, (int)std::ceil(len / 3)); for (int i = n; i > 0; i--) { c.save(); c.translate(w.x * i / n, w.y * i / n); silhouette(); c.restore(); }
}

// ------------------------------------------------------------------ head
/** Which way the ink side of the cut-out shows: with the shade, but always low. wall = extra when the camera looks at the figure from the side. */
static vec2 inkSide(const Light& L, vec2 wall) { double a = rad(L.ang); vec2 d{0.9 * std::cos(a), 0.44 + 0.56 * std::sin(a)}; d = d * (1 / length(d)); vec2 w = d * FAT + wall * 0.45; double l = length(w); return w * (clamp(l, FAT * 0.8, FAT) / l); }
constexpr double LOCK = 0.55;   // a lock of hair is thinner paper than the head: its shade side gets 9 units instead of 14, or a big quiff ends in a black slab
/** Radius of the head in direction a. The cut turns a little with the head, so a turning head keeps changing shape. */
static double headR(double a, const HeadCut& h, double yaw) { double r = 1; for (int n = 0; n < 5; n++) r += h.k[n][0] * 0.01 * std::cos((n + 2) * (a - rad(h.k[n][1] + foldYaw(yaw) * 14))); return 101 * r; }
double headRadius(double a, const HeadCut& h, double yaw) { return headR(a, h, yaw); }
/** The paper gives: a dropped jaw makes the head longer, a hard start drags the cheeks back, where they flap. */
struct Pull { double jaw = 0, slam = 0, time = 0, yaw = 0; double at(double a) const {
  if (jaw <= 0 && slam <= 0) return 0; double down = std::max(0.0, std::sin(a)), r = jaw * std::pow(down, 3.2);
  if (slam > 0) for (int s : {-1, 1}) { double d = std::remainder(a - (s > 0 ? rad(24) : PI - rad(24)), 2 * PI) / rad(21), back = 1 - 0.75 * clamp(yaw * s * 1.4); r += slam * back * (12 + 5 * std::sin(time * 47 + s * 1.3) + 2.5 * std::sin(time * 29 + s)) * std::exp(-d * d); }
  return r; } };
static Pull pullOf(const Fig& f) { return {f.face.skin.jaw, f.slam, f.time, f.s.yaw}; }
static void headPath(Canvas& c, const HeadCut& h, double yaw, const Pull& q = {}) { radial(c, [&](double a) { return headR(a, h, yaw) + q.at(a); }, 120); }
static thread_local double limbRound = 0, limbAng = 0; static thread_local Rgba limbRim("#ffd98c");   // set by drawFigure: limbs know nothing of the light otherwise
/** Volume on a ball or barrel: the far side sinks into dusk, a glow sits where the light lands, and the light from behind draws a crisp warm edge. Everything stays inside the path. */
static void swell(Canvas& c, const Light& L, double rot, vec2 mid, double R, double dark, double shine, const std::function<void()>& path, double edge = 15) {
  if (L.round <= 0) return; const double a = rad(L.ang - rot), k = L.round; const vec2 d{std::cos(a), std::sin(a)}; path(); clipped(c, [&] {
    c.save(); c.globalCompositeOperation("multiply"); Gradient g = c.createRadialGradient(mid.x - d.x * R * 0.55, mid.y - d.y * R * 0.55, R * 0.5, mid.x - d.x * R * 0.55, mid.y - d.y * R * 0.55, R * 1.62);
    g.addColorStop(0, rgba(L.dusk, 0)).addColorStop(0.28, rgba(L.dusk, dark * k * 0.12)).addColorStop(0.55, rgba(L.dusk, dark * k * 0.62)).addColorStop(0.8, rgba(L.dusk, dark * k)).addColorStop(1, rgba(L.dusk, dark * k * 0.8)); path(); c.fillStyle(Paint(g)); c.fill(); c.globalCompositeOperation("source-over");
    if (shine > 0) { Gradient s = c.createRadialGradient(mid.x - d.x * R * 0.5, mid.y - d.y * R * 0.5, 0, mid.x - d.x * R * 0.5, mid.y - d.y * R * 0.5, R * 0.62); s.addColorStop(0, rgba(Rgba("#fff6e0"), shine * k)).addColorStop(1, rgba(Rgba("#fff6e0"), 0)); path(); c.fillStyle(Paint(s)); c.fill(); }
    Gradient e = c.createRadialGradient(mid.x - d.x * R * 0.7, mid.y - d.y * R * 0.7, R * 1.2, mid.x - d.x * R * 0.7, mid.y - d.y * R * 0.7, R * 1.62); e.addColorStop(0, rgba(L.rim, 0)).addColorStop(0.45, rgba(L.rim, 0.95 * k)).addColorStop(1, rgba(L.rim, k)); if (edge > 0) { path(); paint(c, strokeInk(Paint(e), edge)); } c.restore(); });
}
/** The warm edge of hair: only where the hair is the outline of the head, never along the forehead. */
static void hairEdge(Canvas& c, const Light& L, double rot, const Pts& p, const std::function<void()>& path, double low = 1) {   // low: 0 = no edge along the lower rim, where long hair hangs on
  if (L.round <= 0 || p.size() < 3) return; const double a = rad(L.ang - rot); const vec2 d{std::cos(a), std::sin(a)}; Pts q = p; q.push_back(p.front()); path(); clipped(c, [&] {
    for (size_t i = 0; i + 1 < q.size(); i++) { const vec2 A{q[i].x, q[i].y}, B{q[i + 1].x, q[i + 1].y}, m = (A + B) * 0.5; const double l = length(m), along = (m.x * d.x + m.y * d.y) / std::max(1.0, l), k = smoothstep(99, 104, l) * smoothstep(-0.1, 0.35, along) * lerp(low, 1, 1 - smoothstep(20, 50, m.y)); if (k > 0.02) line(c, {{A.x, A.y}, {B.x, B.y}}, rgba(L.rim, k * L.round), 15 * smoothstep(-0.1, 0.6, along)); } });
}
static void shadeHead(Canvas& c, const Light& L, double rot) {   // fills the current path (much cheaper than a clip and a big rectangle)
  double a = rad(L.ang - rot); vec2 d{std::cos(a), std::sin(a)};
  Gradient g = c.createRadialGradient(-d.x * 44, -d.y * 44, 88, -d.x * 44, -d.y * 44, 156);                       // soft shade: starts near the edge, deepest on the rim
  g.addColorStop(0, rgba(L.shade, 0)).addColorStop(0.3, rgba(L.shade, L.amt * 0.12)).addColorStop(0.6, rgba(L.shade, L.amt * 0.45)).addColorStop(0.86, rgba(L.shade, L.amt * 0.95)).addColorStop(1, rgba(mixHex(L.shade, "#86aeff", 0.5), L.amt));
  c.fillStyle(Paint(g)); c.fill();
}

// ------------------------------------------------------------------ hair
static vec3 hairPoint(double lonDeg, double y) { double k = std::sqrt(std::max(0.0, 1 - y * y / 11000)), a = rad(lonDeg); return {100 * k * std::sin(a), y, 100 * k * std::cos(a)}; }
/** Smooth copy of the hairline with corners kept, as points on the head ball. */
static std::vector<vec3> hairline(const Hair& h) {
  std::vector<vec3> out; int n = (int)h.line.size(); auto P = [&](int i) { auto& q = h.line[std::clamp(i, 0, n - 1)]; return vec2{q.x, q.y}; };
  for (int i = 0; i + 1 < n; i++) for (int s = 0; s < 8; s++) {
    double t = s / 8.0, t2 = t * t, t3 = t2 * t; vec2 a = P(i - 1), b = P(i), d = P(i + 1), e = P(i + 2); if (h.line[i].corner) a = b; if (h.line[i + 1].corner) e = d;
    vec2 q = (b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * 0.5; out.push_back(hairPoint(q.x, q.y));
  }
  out.push_back(hairPoint(h.line.back().x, h.line.back().y)); return out;
}
/** The part of the hair cap we can see: along the visible hairline, then back over the top of the head. */
/** A brow that shoots up wrinkles the forehead: the hair over it moves up too, so brow and hair stay two shapes. */
static double lifted(double y, double up) { return y - up * smoothstep(-25, -55, y) * (1 - 0.6 * smoothstep(-75, -140, y)); }   // the hairline gives way, the crest stays under the roof
/** Seen from close by the outline of curly hair is uneven; a hard start presses it back and out, where it flutters. */
static double closeCap(const Hair& h, const Fig& f, double t, double up) {
  double r = f.close * h.ragged * (0.6 * std::sin(t * 7.3 + 1.1 + foldYaw(f.s.yaw) * 3) + 0.45 * std::sin(t * 12.7 + 0.4)); if (f.slam > 0) { double side = std::fabs(std::cos(t)); r += f.slam * (up * -9 * (1 - side) + side * up * 15 + up * 6 * std::sin(f.time * 41 + t * 9)); } if (f.wind > 0 && h.locks.empty()) r += f.wind * up * (3 + 4 * std::sin(f.time * 23 - t * 5) + 2 * std::sin(f.time * 37 + t * 11)); return r;   // short curls tremble in the wind
}
static Pts capShape(const Hair& h, const HeadCut& cut, double yaw, double pitch, double up, const Fig* F = nullptr) {
  auto L = hairline(h); for (auto& p : L) p.y = lifted(p.y, up); std::vector<vec3> w; for (auto& p : L) w.push_back(turnHead(p, yaw, pitch));
  int n = (int)w.size(), mid = 0; for (int i = 0; i < n; i++) if (w[i].z > w[mid].z) mid = i;                    // the point facing us most, then outward both ways until the line goes behind the head
  int a = mid, b = mid; while (a > 0 && w[a - 1].z > 0) a--; while (b < n - 1 && w[b + 1].z > 0) b++;
  if (std::cos(yaw * 0.95) < 0) { while (b - a < n - 1 && w[((a - 1) % n + n) % n].z > 0) a--; while (b - a < n - 1 && w[(b + 1) % n].z > 0) b++; }   // from behind the two ends of the line meet at the nape
  auto P = [&](int i) { return w[(i % n + n) % n]; }; Pts p; for (int i = a; i <= b; i++) p.push_back({P(i).x, P(i).y});
  double a0 = std::atan2(P(b).y, P(b).x), a1 = std::atan2(P(a).y, P(a).x); while (a1 > a0) a1 -= 2 * PI; while (a0 - a1 > 2 * PI) a1 += 2 * PI;     // from the right end counter-clockwise over the top to the left end
  int m = std::max(8, (int)((a0 - a1) / 0.045)); for (int i = 0; i <= m; i++) {
    double u = i / double(m), t = lerp(a0, a1, u), up = std::max(0.0, -std::sin(t)), edge = std::min(1.0, std::min(u, 1 - u) * 9);
    double bump = h.bumps ? h.bump * (0.5 + 0.5 * std::cos(t * h.bumps + foldYaw(yaw) * 5)) * edge : 0; double r = headR(t, cut, yaw) + (h.volume + h.top * up * up) * edge + 0.6 + bump; if (F && (F->close > 0 || F->slam > 0 || (F->wind > 0 && h.locks.empty()))) r += closeCap(h, *F, t, up) * edge; p.push_back({std::cos(t) * r, std::sin(t) * r});
  }
  return p;
}
static Pts project(const std::vector<P3>& l, const Fig& f, double yaw, double sway) {
  Pts o; for (auto& q : l) { vec3 w = turnHead({q.x, lifted(q.y, f.hairUp), yaw > 0 && q.zr < 1e8 ? q.zr : q.z}, yaw, f.s.pitch); double k = sway * std::pow(clamp((-40 - q.y) / 110), 1.3), b = f.wind * std::pow(clamp((-45 - q.y) / 100), 1.1) * sway, u = f.time * 6 * PI - q.x * 0.022;
    o.push_back({w.x + f.hairLag * k + b * (3 + 9 * std::sin(u) + 2.5 * std::sin(u * 2.3 + 1)), w.y + std::fabs(f.hairLag) * k * 0.25 + b * 3.4 * std::sin(u - 1.1), q.corner}); } return o;   // wind: 3 waves a second run through the lock from root to tip
}
/** Hair colour: flat, a soft lit side, and one harder step into shade. Fills the current path. */
static void shadeHair(Canvas& c, const Hair& h, const Light& L, double rot, double reach) {
  double a = rad(L.ang - rot); vec2 d{std::cos(a) * reach, std::sin(a) * reach};
  Gradient g = c.createLinearGradient(-d.x, -d.y, d.x, d.y); g.addColorStop(0, rgba(h.hi, 0.85)).addColorStop(0.3, rgba(h.hi, 0.1)).addColorStop(0.5, rgba(h.dark, 0)).addColorStop(0.66, rgba(h.dark, 0.12)).addColorStop(0.7, rgba(h.dark, 0.62)).addColorStop(1, rgba(h.dark, 0.85));
  c.fillStyle(Paint(g)); c.fill();
}
/** Head space -> figure height, to know when hair would touch the roof. */
struct Roof { double y0 = 0, rot = 0, ceiling = -1e9; double high(P2 p) const { return y0 + p.x * std::sin(rad(rot)) + p.y * std::cos(rad(rot)); } };
/** Pressed under a car roof, hair gets lower and wider. */
struct LockShape { Pts p; double press = 1; Pts flat(Pts q) const { for (auto& a : q) if (a.y < -58) { a.y = -58 + (a.y + 58) * press; a.x *= 1 + (1 - press) * 0.35; } return q; } };
static LockShape lockShape(const Lock& k, const Fig& f, double yaw, const Roof& roof) {
  LockShape o; Pts p = project(k.p, f, yaw, k.sway);
  if (k.sheet > 0) { double a = 1e9, b = -1e9; for (auto& q : p) { a = std::min(a, q.x); b = std::max(b, q.x); } const double s = smoothstep(0.3, 0.75, (b - a) / (2 * k.sheet)); if (s < 0.02) return o; for (auto& q : p) if (q.y < -78) q.y = -78 + (q.y + 78) * s; }
  double top = 1e9; for (auto& q : p) top = std::min(top, roof.high(q));
  if (top < roof.ceiling) o.press = clamp((roof.high({0, -58}) - roof.ceiling) / (roof.high({0, -58}) - top), 0.6, 1); o.p = o.flat(p); return o;
}
static void drawLock(Canvas& c, const Hair& h, const Lock& k, const Fig& f, double yaw, const Light& L, double rot, const Roof& roof, vec2 side) {
  const Rgba ink(INK); const LockShape s = lockShape(k, f, yaw, roof); if (s.p.empty()) return; auto path = [&] { curve(c, s.p); };
  thickness(c, side * 0.25, rot, [&] { path(); paint(c, bothInk(ink, ink, 2 * THIN)); }); path(); paint(c, bothInk(ink, ink, 2 * THIN)); path(); paint(c, fillInk(Rgba(h.col))); path(); shadeHair(c, h, L, rot, 120); swell(c, L, rot, {0, 0}, 104, 0.5, 0, path, 0);
  if (!k.shine.empty()) { curve(c, s.flat(project(k.shine, f, yaw, k.sway))); paint(c, fillInk(rgba(h.hi, 0.9))); }
  int n = 0; for (auto& r : k.strands) { Pts q = s.flat(project(r, f, yaw, k.sway)); double w = n++ % 2 ? 3.6 : 5.6; if (q.size() == 3) taper(c, {q[0].x, q[0].y}, {q[1].x * 2 - (q[0].x + q[2].x) / 2, q[1].y * 2 - (q[0].y + q[2].y) / 2}, {q[2].x, q[2].y}, w * 0.7, w, 0.6, ink); else penStroke(c, q, ink, w); }   // strands: heavy at the root, run out to nothing
}
/** Is this lock on the far side of the head? For figures that turn all the way; the others only know in front and behind. */
static bool farLock(const Lock& k, const Fig& f) { if (!f.around || (k.behind && !f.locksApart)) return k.behind; double z = 0; for (auto& q : k.p) z += turnHead({q.x, q.y, q.z}, f.s.yaw, f.s.pitch).z; return z < 0; }
/** Seen from above: the hair grows out of one point on the crown and runs down the ball on all sides, with a band of light round it. That is what tells the eye the head is round. */
static void crownOf(Canvas& c, const Hair& h, const Fig& f, const Light& L, double rot) {
  const double on = smoothstep(0.1, 0.32, L.tip), back = rad(14); auto spot = [&](double turn, double away) { vec3 p{std::sin(away) * std::sin(turn), -std::cos(away), std::sin(away) * std::cos(turn)}; p = {p.x, p.y * std::cos(back) + p.z * std::sin(back), p.z * std::cos(back) + p.y * std::sin(back)}; const double r = 104 + h.volume * 0.5; return turnHead(p * r, f.s.yaw, f.s.pitch); };   // the crown lies a little behind the top
  auto run = [&](double a0, double a1, double turn, double curl, Rgba col, double w, double ends) { Pts q; for (int i = 0; i <= 8; i++) { const double u = i / 8.0; const vec3 p = spot(turn + curl * u, lerp(a0, a1, u)); if (p.z < 4) break; q.push_back({p.x, p.y}); } if (q.size() > 2) penStroke(c, q, col, w, ends); };
  const double lit = rad(L.ang - rot) + PI; Pts band; for (int i = 0; i <= 14; i++) { const double t = lit + PI / 2 + (i / 14.0 - 0.5) * 2.1; const vec3 p = spot(-t + PI / 2 + PI / 2, rad(33 + 3 * std::sin(i * 2.1))); if (p.z > 4) band.push_back({p.x, p.y}); } if (band.size() > 3) penStroke(c, band, rgba(Rgba(h.hi), 0.85 * on), 9, 0.1);
  if (h.bumps == 0 && h.locks.empty()) for (int i = 0; i < 9; i++) run(rad(5), rad(i % 2 ? 34 : 47), i * 2 * PI / 9 + 0.2, 0.5, rgba(Rgba(INK), 0.7 * on), i % 2 ? 2.8 : 3.6, 0.15);
}
static void drawHair(Canvas& c, const Hair& h, const HeadCut& cut, const Fig& f, const Light& L, double rot, const Roof& roof, vec2 side) {
  const Rgba ink(INK); double yaw = f.s.yaw; Pts cap = capShape(h, cut, yaw, f.s.pitch, f.hairUp, &f); auto path = [&] { poly(c, cap); };
  path(); paint(c, bothInk(ink, ink, 2 * THIN)); path(); paint(c, fillInk(Rgba(h.col))); path(); shadeHair(c, h, L, rot, 105); swell(c, L, rot, {0, 0}, 104, 0.5, 0.34, path, 0); hairEdge(c, L, rot, cap, path, h.locks.empty() ? 1 : 1 - smoothstep(0.1, 0.5, -std::cos(yaw))); path(); clipped(c, [&] {
    if (h.dots > 0) { rng r(7); for (int i = 0; i < 150; i++) { double lon = -170 + r() * 340, y = -85 + r() * 110; vec3 w = turnHead(hairPoint(lon, y), yaw, f.s.pitch); if (w.z > 0 && r() < h.dots) ell(c, w.x, w.y, 1.7, 1.7, 0, fillInk(rgba(h.dark, 0.65))); } }
    for (auto& s : h.strands) { Pts q; for (auto& p : s) { vec3 w = turnHead(hairPoint(p.x, p.y), yaw, f.s.pitch); if (w.z > -10) q.push_back({w.x * 1.03, w.y * 1.03}); } if (q.size() > 1) penStroke(c, q, rgba(ink, 0.8 * (h.closeStrands.empty() ? 1 : 1 - f.close)), 3.4, 0.3); }
  });
  if (f.close > 0.02 && !h.closeStrands.empty()) { path(); clipped(c, [&] {                       // close up: curls are lines that roll in, with light on their shoulders
    for (int pass = 0; pass < 2; pass++) for (auto& s : pass ? h.closeStrands : h.closeShine) { Pts q; double near = 1e9; for (auto& p : s) { vec3 w = turnHead({p.x, lifted(p.y, f.hairUp), p.z}, yaw, f.s.pitch); near = std::min(near, w.z); q.push_back({w.x * 1.04, w.y * 1.06}); } const double k = f.close * smoothstep(0, 7, near); if (k > 0.03) penStroke(c, q, rgba(pass ? ink : Rgba(h.hi), k * (pass ? 1 : 0.7)), pass ? 5.6 : 6, 0.12); } }); }
  if (L.tip > 0.1) { path(); clipped(c, [&] { crownOf(c, h, f, L, rot); }); }
  for (auto& k : h.locks) if (!farLock(k, f) && !k.behind) drawLock(c, h, k, f, yaw, L, rot, roof, side);
}

/** Hair that hangs down on the far side of the body: long hair and tails seen from the front. Drawn before the body. */
static void drawFarHair(Canvas& c, const Cast& who, const Fig& f, const Light& L) {
  if (!f.locksApart || !who.hair.on) return; const HeadAt h = headAt(who, f); at(c, {.x = h.p.x, .y = h.p.y, .rot = h.rot}, [&] { for (auto& k : who.hair.locks) if (farLock(k, f)) drawLock(c, who.hair, k, f, f.s.yaw, L, h.rot, {}, inkSide(L, f.wall)); });
}
static void drawHead(Canvas& c, const Cast& who, const Fig& f, const Light& L0) {
  Light L = L0; if (!who.skin.empty()) { const Rgba s(who.skin), p("#fcf1de"); L.skin = {std::min(1.f, L0.skin.r * s.r / p.r), std::min(1.f, L0.skin.g * s.g / p.g), std::min(1.f, L0.skin.b * s.b / p.b)}; L.shade = {L0.shade.r * s.r, L0.shade.g * s.g, L0.shade.b * s.b}; }
  const Rgba ink(INK); const HeadAt h0 = headAt(who, f); const vec2 at0 = h0.p; const double rot = h0.rot; const Pull give = pullOf(f);
  at(c, {.x = at0.x, .y = at0.y, .rot = rot}, [&] {
    const Roof roof{at0.y, rot, f.ceiling}; const vec2 side = inkSide(L, f.wall); const Hair& hair = who.hair;
    thickness(c, side, rot, [&] {   // one contour for head and hair together
      headPath(c, who.cut, f.s.yaw, give); paint(c, bothInk(ink, ink, 2 * THIN)); if (!hair.on) return;
      poly(c, capShape(hair, who.cut, f.s.yaw, f.s.pitch, f.hairUp, &f)); paint(c, bothInk(ink, ink, 2 * THIN)); });
    thickness(c, side * LOCK, rot, [&] { if (hair.on) for (auto& k : hair.locks) if (!f.locksApart || !farLock(k, f)) { const Pts q = lockShape(k, f, f.s.yaw, k.behind ? Roof{} : roof).p; if (q.empty()) continue; curve(c, q); paint(c, bothInk(ink, ink, 2 * THIN)); } });
    for (auto& k : hair.locks) if (hair.on && (f.locksApart ? k.behind && !farLock(k, f) : farLock(k, f))) drawLock(c, hair, k, f, f.s.yaw, L, rot, {}, {});
    headPath(c, who.cut, f.s.yaw, give); paint(c, bothInk(ink, ink, 2 * THIN)); headPath(c, who.cut, f.s.yaw, give); paint(c, fillInk(L.skin)); headPath(c, who.cut, f.s.yaw, give); shadeHead(c, L, rot); swell(c, L, rot, {0, 0}, 101, 0.82, 0.5, [&] { headPath(c, who.cut, f.s.yaw, give); });
    if (L.round > 0 && hair.on) { headPath(c, who.cut, f.s.yaw, give); clipped(c, [&] { c.save(); c.globalCompositeOperation("multiply"); const Pts cap = capShape(hair, who.cut, f.s.yaw, f.s.pitch, f.hairUp, &f); for (double o : {4.0, 8.0, 12.0}) { c.save(); c.translate(0, o); poly(c, cap); paint(c, fillInk(rgba(L.dusk, 0.26 * L.round))); c.restore(); } c.restore(); }); }   // the hair stands off the forehead and throws a soft shade on it
    if (!hair.on || f.hairUp < 10) { double a = rad(L.ang - rot) + PI; Pts q; for (int i = 0; i <= 6; i++) { double b = a + (i / 6.0 - 0.5) * 1.1, r = headR(b, who.cut, f.s.yaw) - 7 - 2.5 * std::cos((i / 6.0 - 0.5) * PI); q.push_back({std::cos(b) * r, std::sin(b) * r}); } penStroke(c, q, Rgba("rgba(240,176,128,.55)"), 2.4, 0.05); }   // the light catches the edge of the paper. Under hair it does not show, so not when the hair moves up
    if (hair.on) drawHair(c, hair, who.cut, f, L, rot, roof, side);
    FaceView v; v.yaw = f.s.yaw; v.pitch = f.s.pitch; v.eyeX = who.eyeX; v.eyeY = who.eyeY; v.eyeS = who.eyeS; v.browY = who.browY; v.browTop = who.browTop; v.mouthY = who.mouthY; v.gaze = f.gaze; v.blink = f.blink; v.sweat = f.sweat; v.sweatSize = f.sweatSize; v.glassesAt = f.glasses; v.time = f.time; v.bold = f.bold; v.glasses = who.glasses; v.skin = L.skin; v.lift = std::fabs(f.hairLag) * -0.12; v.shades = f.shades; v.glint = f.glint; v.slam = f.slam; v.shadesHere = f.inHand <= 0; v.tip = L.tip;
    Face face = f.face; face.browL.y -= f.browL; face.browR.y -= f.browR; if (who.under) who.under(c, f.s.yaw, f.s.pitch); if (!who.faceless) drawFace(c, face, v);
    if (f.around && who.extraAround) who.extraAround(c, f.s.yaw, f.s.pitch); else if (who.extra) who.extra(c, f.s.yaw, f.s.pitch);
    if (who.hat) who.hat(c, f.s.yaw, f.s.pitch, L);
    if (f.hat > 0) drawHat(c, foldYaw(f.s.yaw), L, 12 + L.tip * 180 / PI);
  });
}

// ------------------------------------------------------------------ pen
void penStroke(Canvas& c, const Pts& p, Rgba col, double w, double ends) {
  if (p.size() < 2) return; auto q = resample(p, 22); Pts l, r; const int n = (int)q.size(); double seed = p[0].x * 0.37 + p[0].y * 0.71;
  for (int i = 0; i < n; i++) { vec2 d = q[std::min(i + 1, n - 1)] - q[std::max(i - 1, 0)]; double u = i / double(n - 1), m = std::max(1e-6, length(d)), k = w / 2 * lerp(ends, 1, std::pow(std::sin(PI * clamp(u * 0.94 + 0.03)), 0.55)) * (1 + 0.13 * std::sin(u * 5.1 + seed) + 0.07 * std::sin(u * 11.7 + seed * 2)); l.push_back({q[i].x + d.y / m * k, q[i].y - d.x / m * k}); r.push_back({q[i].x - d.y / m * k, q[i].y + d.x / m * k}); }
  std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); poly(c, l); paint(c, bothInk(col, col, 0.35));
}
void piece(Canvas& c, const std::function<void()>& shape, Paint fill, Rgba ink, double thin, double heavy, vec2 toward) {
  int n = std::max(2, (int)std::ceil(heavy / 1.2)); for (int i = n; i >= 0; i--) { c.save(); c.translate(toward.x * heavy * i / n, toward.y * heavy * i / n); shape(); paint(c, bothInk(ink, ink, 2 * thin)); c.restore(); } shape(); paint(c, fillInk(fill));
}
void button(Canvas& c, double x, double y, double r, Rgba col, double squeeze) {
  ell(c, x + 0.7, y + 1.3, r * squeeze + 1.9, r + 2.1, 0, fillInk(Rgba(INK))); ell(c, x, y, r * squeeze, r, 0, fillInk(col)); ell(c, x + r * 0.2, y + r * 0.35, r * 0.62 * squeeze, r * 0.5, 0, fillInk(mixHex(col, "#000000", 0.16))); ell(c, x - r * 0.3 * squeeze, y - r * 0.35, r * 0.26 * squeeze, r * 0.26, 0, fillInk(Rgba("#ffffff")));
}
void weave(Canvas& c, const Body& b, Rgba dark, Rgba light, int seed, double amount) {
  rng r(seed); for (int i = 0, n = (int)(70 * amount); i < n; i++) { double x = (r() - 0.5) * 2.1 * b.wb, y = r() * b.h, len = 1.5 + r() * 3.5; line(c, {{x, y}, {x + len, y - 0.5 + r()}}, i % 3 ? rgba(dark, 0.32) : rgba(light, 0.45), 0.9 + r() * 0.7, false); }
}

// ------------------------------------------------------------------ torso
/** The torso is no capsule either: the side in the shade bulges a little more and lower, the lit side runs straighter. */
static void bodyPath(Canvas& c, const Body& b) {
  if (b.flap != 0 || b.ripple != 0) {                          // a coat in the wind: the hem swings out and waves
    const double h = b.h, o = 0.05 * b.wb, f = b.flap, r = b.ripple; curve(c, {{-b.wt * 0.5, -14}, {b.wt * 0.5, -14}, {b.wt, h * 0.05}, {b.wm + o * 0.6 + f * 0.2, h * 0.43}, {b.wb + o + f * 0.75 + r * 0.5, h * (1 - b.ch * 1.5)}, {b.wb * 0.98 + o + f + r, h * (1 - b.ch * 0.3) + r}, {b.wb * 0.45 + f, h * 1.0 - r}, {f, h * 1.01 + r * 0.8}, {-b.wb * 0.5 + f, h * 1.0 - r}, {-b.wb * 0.96 + f + r, h * (1 - b.ch * 0.3) + r}, {-b.wb + f * 0.75 - r * 0.5, h * (1 - b.ch * 1.3)}, {-b.wm + f * 0.2, h * 0.47}, {-b.wt, h * 0.05}}); return;
  }
  if (b.low > 0) {                                               // from above: the hem is the near half of a circle
    const double h = b.h, o = 0.05 * b.wb, w = b.wb + o, y = h * (1 - b.ch * 0.8); Pts p{{-b.wt * 0.5, -14}, {b.wt * 0.5, -14}, {b.wt, h * 0.05}, {b.wm + o * 0.6, h * 0.43}}; for (int i = 0; i <= 12; i++) { const double a = PI * i / 12; p.push_back({w * std::cos(a), y + (b.low + h * b.ch * 0.8) * std::pow(std::sin(a), 0.8)}); } p.push_back({-b.wm, h * 0.47}); p.push_back({-b.wt, h * 0.05}); curve(c, p); return;
  }
  const double h = b.h, o = 0.05 * b.wb; curve(c, {{-b.wt * 0.5, -14}, {b.wt * 0.5, -14}, {b.wt, h * 0.05}, {b.wm + o * 0.6, h * 0.43}, {b.wb + o, h * (1 - b.ch * 1.5)}, {b.wb * 0.95 + o, h * (1 - b.ch * 0.52)}, {b.wb * b.cr + o, h * 0.975}, {0, h * 1.004},
    {-b.wb * b.cr, h * 0.99}, {-b.wb * 0.92, h * (1 - b.ch * 0.55)}, {-b.wb, h * (1 - b.ch * 1.3)}, {-b.wm, h * 0.47}, {-b.wt, h * 0.05}});
}
static void shadeBody(Canvas& c, const Body& b, const Light& L, double rot) {
  double a = rad(L.ang - rot); vec2 d{std::cos(a), std::sin(a)}; double W = b.wb, H = b.h;
  Gradient g = c.createLinearGradient((d.x < 0 ? 1 : -1) * W * 0.9, H * 0.42, (d.x < 0 ? -1 : 1) * W, H * 0.56);                 // shade side of the cloth
  g.addColorStop(0, rgba(L.bodyCol, 0)).addColorStop(0.42, rgba(L.bodyCol, L.body * 0.12)).addColorStop(0.60, rgba(L.bodyCol, std::min(1.0, L.body * 1.35))).addColorStop(0.72, rgba(L.bodyCol, std::min(1.0, L.body * 1.5))).addColorStop(0.86, rgba(L.bodyCol, L.body * 0.85)).addColorStop(1, rgba(L.bodyCol, std::min(1.0, L.body * 1.8)));   // satin: a dark band, a little light coming back, dark again at the edge
  c.globalCompositeOperation("multiply"); c.fillStyle(Paint(g)); bodyPath(c, b); c.fill();
  Gradient n = c.createLinearGradient(0, 0, 0, H * 0.3); n.addColorStop(0, rgba(L.bodyCol, 0.55)).addColorStop(0.45, rgba(L.bodyCol, 0.3)).addColorStop(1, rgba(L.bodyCol, 0)); c.fillStyle(Paint(n)); c.fillRect(-W * 1.3, -30, W * 2.6, H * 0.3 + 30);   // the head throws shade on the chest
  c.globalCompositeOperation("source-over");
  Gradient r = c.createLinearGradient(-d.x * W, 0, d.x * W * 0.2, 0); r.addColorStop(0, "rgba(255,246,225,.42)").addColorStop(0.6, "rgba(255,246,225,.08)").addColorStop(1, "rgba(255,246,225,0)");   // thin light inside the lit edge
  c.save(); c.translate(d.x * 5.5, 0); bodyPath(c, b); paint(c, strokeInk(Paint(r), 2.6)); c.restore();
}
static const char *STRAP = "#28272f", *STRAP_EDGE = "#a8987f";
static void strap(Canvas& c, const Pts& p, double w) { line(c, p, Rgba(STRAP_EDGE), w + 3); line(c, p, Rgba(STRAP), w); }
static void beltOnBody(Canvas& c, const Body& b, int d) {      // from the shoulder on side d across to the other hip, plus the lap part
  vec2 top{d * b.wt * 0.72, -16}, end{-d * b.wb * 0.42, b.h * 0.78}; double y = b.h * 0.84;
  poly(c, {{-d * b.wb * 0.5, y - 9}, {d * b.wb * 1.2, y - 15}, {d * b.wb * 1.2, y + 7}, {-d * b.wb * 0.5, y + 11}}); paint(c, bothInk(Rgba(STRAP), Rgba(STRAP_EDGE), 2.4));
  strap(c, {{top.x, top.y}, {(top.x + end.x) / 2 + d * 3, (top.y + end.y) / 2 + 3}, {end.x, end.y}}, 21);
  line(c, {{top.x - d * 5, top.y}, {(top.x + end.x) / 2 + d * -2, (top.y + end.y) / 2 - 1}, {end.x - d * 4, end.y - 4}}, Rgba("rgba(120,118,140,.35)"), 3);
}
static void beltBuckle(Canvas& c, const Cast& who, const Fig& f) {
  const Body& b = who.body; vec2 n = neckOf(who, f.s); int d = f.beltDir; at(c, {.x = n.x, .y = n.y, .rot = f.s.lean}, [&] {
    double x = -d * b.wb * 0.42, y = b.h * 0.84; line(c, {{x, y + 12}, {x - 1, y + 46}}, Rgba("#1c1a20"), 7, false); poly(c, {{x - 13, y - 17}, {x + 13, y - 17}, {x + 14, y + 20}, {x - 14, y + 20}}); paint(c, bothInk(Rgba("#2b2930"), Rgba("#17151a"), 4));
    c.beginPath(); c.roundRect(x - 9.5, y - 9, 19, 14, 2.5); paint(c, bothInk(Rgba("#e0202a"), Rgba("#8d1016"), 1.6)); line(c, {{x - 4.5, y - 2}, {x + 4.5, y - 2}}, Rgba("#ffd6d6"), 2.2, false); });
}
static void drawBody(Canvas& c, const Cast& who, const Fig& f, const Light& L) {
  const Rgba ink(INK); Body waving; if (f.flap != 0) { waving = who.body; waving.flap = f.flap * std::sin(f.time * 31); waving.ripple = std::fabs(f.flap) * 0.55 * std::sin(f.time * 47 + 1); } const Body& b = f.flap != 0 ? waving : who.body; vec2 n = neckOf(who, f.s);
  at(c, {.x = n.x, .y = n.y, .rot = f.s.lean}, [&] {
    auto outline = [&] { bodyPath(c, b); paint(c, bothInk(ink, ink, 2 * THIN * b.t / 5.6)); };
    thickness(c, inkSide(L, f.wall), f.s.lean, outline); outline(); bodyPath(c, b); paint(c, fillInk(Rgba(b.col)));
    bodyPath(c, b); clipped(c, [&] { c.save(); Body d = b; if (b.low > 0) { c.translate(0, b.low * 0.85); c.scale(1, b.h / b.full); d.h = b.full; d.low = 0; } if (f.around && who.around) who.around(c, d, f.turn + std::asin(clamp(f.s.bodyYaw, -1.1, 1.1) * 46 / 68)); else if (who.outfit) who.outfit(c, d, f.s.bodyYaw); c.restore(); shadeBody(c, b, L, f.s.lean); if (L.round > 0) { c.save(); c.translate(0, b.h * 0.5); c.scale(1, b.h * 0.62 / b.wb); swell(c, L, f.s.lean, {0, 0}, b.wb, 0.72, 0.3, [&] { c.save(); c.scale(1, b.wb / (b.h * 0.62)); c.translate(0, -b.h * 0.5); bodyPath(c, b); c.restore(); }, 11); c.restore(); } if (f.belt) beltOnBody(c, b, f.beltDir); });
  });
}

// ------------------------------------------------------------------ limbs
/** A limb whose width changes from w0 to w1, with round ends and an optional hand. */
static void drawLimb(Canvas& c, const double p[LIMB][2], double w0, double w1, double hand, Rgba col, const Round& o = {}) {
  vec2 q[LIMB]; for (int i = 0; i < LIMB; i++) q[i] = {p[i][0], p[i][1]};
  Pts l, r; for (int i = 0; i < LIMB; i++) { vec2 d = q[std::min(i + 1, LIMB - 1)] - q[std::max(i - 1, 0)]; double n = length(d), w = lerp(w0, w1, i / double(LIMB - 1)) / 2; if (n < 1e-6) n = 1; l.push_back({q[i].x + d.y / n * w, q[i].y - d.x / n * w}); r.push_back({q[i].x - d.y / n * w, q[i].y + d.x / n * w}); }
  if (std::fabs(w0 - w1) < 0.3) { Pts m; for (auto& a : q) m.push_back({a.x, a.y}); line(c, m, col, w0); }
  else { std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); curve(c, l); paint(c, fillInk(col)); ell(c, q[0].x, q[0].y, w0 / 2, w0 / 2, 0, fillInk(col)); ell(c, q[LIMB - 1].x, q[LIMB - 1].y, w1 / 2, w1 / 2, 0, fillInk(col)); }
  if (hand > 0) { c.save(); c.transform(o.a, o.b, o.c, o.d, q[LIMB - 1].x, q[LIMB - 1].y); ell(c, 0, 0, hand, hand, 0, fillInk(col)); c.restore(); }   // always a true circle, also on the wheel
  if (limbRound > 0) { const vec2 s{std::cos(limbAng), std::sin(limbAng)}; Pts m; for (int i = 0; i < LIMB; i++) { if (hand > 0 && length(q[i] - q[LIMB - 1]) < hand) break; const double w = lerp(w0, w1, i / double(LIMB - 1)); m.push_back({q[i].x + s.x * w * 0.3, q[i].y + s.y * w * 0.3}); } if (m.size() > 1) line(c, m, rgba(limbRim, 0.6 * limbRound), std::max(1.6, w0 * 0.17), false);
    if (hand > 0) { const vec2 h = q[LIMB - 1]; Pts e; for (int i = 0; i <= 10; i++) { const double a = limbAng + (i / 10.0 - 0.5) * 2.3; e.push_back({h.x + std::cos(a) * hand * 0.72, h.y + std::sin(a) * hand * 0.72}); } penStroke(c, e, rgba(limbRim, 0.95 * limbRound), hand * 0.36, 0.1); Gradient g = c.createRadialGradient(h.x - s.x * hand * 0.4, h.y - s.y * hand * 0.4, 0, h.x - s.x * hand * 0.4, h.y - s.y * hand * 0.4, hand * 0.7); g.addColorStop(0, rgba(Rgba("#b08a86"), 0.6 * limbRound)).addColorStop(1, rgba(Rgba("#b08a86"), 0)); ell(c, h.x, h.y, hand * 0.9, hand * 0.9, 0, fillInk(Paint(g))); } }
}
/** Cloth round a limb from u0 to u1 (0..1 of its length). */
static void tube(Canvas& c, const double a[LIMB][2], double u0, double u1, double w, const std::string& col, double far) {
  if (u1 - u0 < 0.02) return; double p[LIMB][2]; for (int n = 0; n < LIMB; n++) { const double u = lerp(u0, u1, n / double(LIMB - 1)) * (LIMB - 1); const int q = std::min(LIMB - 2, (int)u); for (int d = 0; d < 2; d++) p[n][d] = lerp(a[q][d], a[q + 1][d], u - q); }
  vec2 q[LIMB]; for (int i = 0; i < LIMB; i++) q[i] = {p[i][0], p[i][1]}; Pts l, r; for (int i = 0; i < LIMB; i++) { vec2 d = q[std::min(i + 1, LIMB - 1)] - q[std::max(i - 1, 0)]; const double m = std::max(1e-6, length(d)), h = lerp(w, w + 4, i / double(LIMB - 1)) / 2; l.push_back({q[i].x + d.y / m * h, q[i].y - d.x / m * h}); r.push_back({q[i].x - d.y / m * h, q[i].y + d.x / m * h}); }
  std::reverse(r.begin(), r.end()); l.insert(l.end(), r.begin(), r.end()); poly(c, l); paint(c, bothInk(mixHex(mixHex(Rgba(col), Rgba("#1d1420"), 0.12), Rgba("#3a3350"), 0.3 * far), Rgba(INK), 5));
  if (limbRound > 0) for (int side : {-1, 1}) { Pts m; double on = 0; for (int i = 0; i < LIMB; i++) { const vec2 d = q[std::min(i + 1, LIMB - 1)] - q[std::max(i - 1, 0)]; const double n = std::max(1e-6, length(d)), h = lerp(w, w + 4, i / double(LIMB - 1)) / 2; const vec2 e{d.y / n * side, -d.x / n * side}; on += (e.x * std::cos(limbAng) + e.y * std::sin(limbAng)) / LIMB; m.push_back({q[i].x + e.x * (h - 3.4), q[i].y + e.y * (h - 3.4)}); }   // a sleeve or trouser leg is a pipe: warm edge on the far side with dusk beside it, a soft gloss on the near side
    if (on > 0.05) { for (int j = 0; j < 4; j++) { const double u = 0.10 + 0.13 * j; Pts in; for (int i = 0; i < LIMB; i++) in.push_back({lerp(m[i].x, q[i].x, u), lerp(m[i].y, q[i].y, u)}); line(c, in, rgba(mixHex(Rgba(col), Rgba("#241a3a"), 0.6), 0.2 * limbRound), w * (0.12 + 0.1 * j), false); } line(c, m, rgba(limbRim, limbRound * smoothstep(0.05, 0.5, on) * (1 - 0.5 * far)), 2.6, false); } else if (on < -0.05) line(c, m, rgba(Rgba("#fff6e0"), 0.3 * limbRound), 2.6, false); }
}
static void drawLeg(Canvas& c, const Cast& who, const Fig& f, bool right, Rgba col, double far) { const auto* a = right ? f.s.legR : f.s.legL; drawLimb(c, a, 11.4, 11.4, 0, col); if (who.legLen > 0) tube(c, a, 0, who.legLen, 19, who.pantsCol, far);
  if (f.swap.on() && f.swap.kind == Swap::Pants && f.swap.v < PANTS_ON && f.swap.piece->legLen > 0) { const Cast& g = *f.swap.piece; const double k = ease(clamp((f.swap.v - 0.12) / (PANTS_ON - 0.12)), "inOut"), low = lerp(0.97, g.legLen, k); tube(c, a, lerp(0.93, 0, k), low, lerp(27, 19, k), g.pantsCol, far); } }   // pulled up from the ankles
/** From the hips down, over the legs, under the top. Sitting or flying there is none: legs that point sideways would poke through. */
static void drawSkirt(Canvas& c, const Cast& who, const Fig& f) {
  if (who.skirt <= 0) return; const vec2 foot = (vec2{f.s.legL[LIMB - 4][0], f.s.legL[LIMB - 4][1]} + vec2{f.s.legR[LIMB - 4][0], f.s.legR[LIMB - 4][1]}) * 0.5, hip{0, f.s.hipY}; if (foot.y - hip.y < 90 * f.flat) return; const double y0 = hip.y - 24, y1 = std::min(hip.y + who.skirt, foot.y - 14), w = who.body.wb * 0.94, lean = (foot.x - hip.x) * 0.5; const double s0 = std::max({w + 18, std::fabs(f.s.legL[LIMB / 2][0]) + 20, std::fabs(f.s.legR[LIMB / 2][0]) + 20});
  auto path = [&] { curve(c, {{-w * 0.8, y0, 1}, {w * 0.8, y0, 1}, {w + 6, lerp(y0, y1, 0.4)}, {lean + s0, y1 - 3, 1}, {lean + s0 * 0.5, y1 + 6}, {lean, y1 + 8}, {lean - s0 * 0.5, y1 + 6}, {lean - s0, y1 - 3, 1}, {-w - 6, lerp(y0, y1, 0.4)}}); }; path(); paint(c, bothInk(Rgba(who.pantsCol), Rgba(INK), 2.6 * THIN));
  for (int i = 0; i < 16; i++) { const double lon = (i + 0.5) * PI / 8 + f.turn; if (std::cos(lon) > 0.12) line(c, {{std::sin(lon) * w * 0.9, y0 + 26}, {lean + std::sin(lon) * s0 * 0.92, y1 + 4 * std::cos(lon)}}, rgba(mixHex(Rgba(who.pantsCol), Rgba("#1d1420"), 0.5), 0.6), 2.4); }
}
constexpr double HAND = 12.4, HAND_FAR = 11.7;   // radius: the ball is twice as wide as the arm
static double wrist(double g) { return 11.6 * lerp(1, g, 0.42); }   // reaching toward the lens the ball grows, the arm only half as much, so the hand stays a hand
/** The index finger: from the ball of the hand to its tip, a little thicker at the root, with a round end. */
static void drawFinger(Canvas& c, vec2 hand, vec2 to, double ball, Rgba col) {
  if (length(to) < ball * 1.05) return; const vec2 u = to * (1 / length(to)), n{-u.y, u.x}, tip = hand + to - u * (ball * 0.36), root = hand + u * (ball * 0.35); const double w0 = ball * 0.46, w1 = ball * 0.36;
  poly(c, {{root.x + n.x * w0, root.y + n.y * w0}, {tip.x + n.x * w1, tip.y + n.y * w1}, {tip.x - n.x * w1, tip.y - n.y * w1}, {root.x - n.x * w0, root.y - n.y * w0}}); paint(c, fillInk(col)); ell(c, tip.x, tip.y, w1, w1, 0, fillInk(col));
}
static void drawArm(Canvas& c, const Cast& who, const Fig& f, bool left) { { const auto* a = left ? f.s.armL : f.s.armR; const double g = left ? f.s.growL : f.s.growR; drawFinger(c, {a[20][0], a[20][1]}, left ? f.fingerL : f.fingerR, 12.4 * g, (left ? f.farL : f.farR) ? INK_FAR : INK); }
  bool far = left ? f.farL : f.farR; double g = left ? f.s.growL : f.s.growR; drawLimb(c, left ? f.s.armL : f.s.armR, 11.6 * lerp(1, g, 0.25), wrist(g), (far ? HAND_FAR : HAND) * g, far ? INK_FAR : INK, left ? f.ballL : f.ballR); tube(c, left ? f.s.armL : f.s.armR, 0, who.armLen, 17, who.sleeveCol, far); }

/** An arm of a turned figure. behind: all of it, before the torso is drawn. Then only the parts that lie in front of the torso, so the arm goes round the body bit by bit. */
static void turnedArm(Canvas& c, const Cast& who, const Fig& f, bool left, bool behind) {
  const int i = left ? 0 : 1; const auto* a = left ? f.s.armL : f.s.armR; const double g = left ? f.s.growL : f.s.growR, w0 = 11.6 * lerp(1, g, 0.25), w1 = wrist(g); const Rgba col = mixHex(Rgba(INK), INK_FAR, f.limbFar[i]);
  if (behind) { drawLimb(c, a, w0, w1, HAND * g, col, left ? f.ballL : f.ballR); tube(c, a, 0, who.armLen, 17, who.sleeveCol, f.limbFar[i]); return; }
  for (int j = 0; j < LIMB; j++) { if (!f.armFront[i][j]) continue; int e = j; while (e + 1 < LIMB && f.armFront[i][e + 1]) e++; if (e > j) { double p[LIMB][2]; for (int n = 0; n < LIMB; n++) { const double u = lerp(j, e, n / double(LIMB - 1)); const int q = std::min(LIMB - 2, (int)u); for (int d = 0; d < 2; d++) p[n][d] = lerp(a[q][d], a[q + 1][d], u - q); } drawLimb(c, p, lerp(w0, w1, j / double(LIMB - 1)), lerp(w0, w1, e / double(LIMB - 1)), e == LIMB - 1 ? HAND * g : 0, col, left ? f.ballL : f.ballR); tube(c, a, j / double(LIMB - 1), std::min(who.armLen, e / double(LIMB - 1)), 17, who.sleeveCol, f.limbFar[i]); } j = e; }
}
vec2 neckOf(const Cast& w, const Spine& s) { double a = rad(s.lean), h = -w.body.h; return {-h * std::sin(a), s.hipY + h * std::cos(a)}; }
void drawLap(Canvas& c, const Pts& p, bool far) { double q[LIMB][2]; auto r = resample(p, LIMB); for (int i = 0; i < LIMB; i++) { q[i][0] = r[i].x; q[i][1] = r[i].y; } drawLimb(c, q, 11.6, 11.6, 0, far ? INK_FAR : INK); }
/** The sunglasses while the hand has them. Before the hand has come up with them there is nothing to see. */
static void heldShades(Canvas& c, const Cast& who, const Fig& f) {
  if (f.inHand <= 0 || (f.shades < 0.02 && f.inHand < 0.44)) return; const HeadAt h = shadesAt(who, f); at(c, {.x = h.p.x, .y = h.p.y, .rot = h.rot}, [&] { drawShades(c, h.yaw, h.pitch, std::max(1.0, f.shades), f.glint, f.shades < 0.9); });
  const auto* a = f.s.armR; const double r = 12.4 * f.s.growR; ell(c, a[LIMB - 1][0], a[LIMB - 1][1], r, r, 0, fillInk(Rgba(INK)));                // the hand closes over the arm of the glasses
}
static void paintFigure(Canvas& c, const Cast& who, const Fig& f, const Light& L, Layer layer, bool bodyOn) {
  if (!bodyOn) { if (layer != Layer::Near) drawHead(c, who, f, L); return; }
  if (layer == Layer::Near) {
    auto farHand = [&](bool left) { const auto* a = left ? f.s.armL : f.s.armR; double g = left ? f.s.growL : f.s.growR, p[LIMB][2]; for (int i = 0; i < LIMB; i++) { double u = lerp(LIMB * 0.62, LIMB - 1, i / double(LIMB - 1)); int j = std::min(LIMB - 2, (int)u); for (int k = 0; k < 2; k++) p[i][k] = lerp(a[j][k], a[j + 1][k], u - j); } drawLimb(c, p, 11.6 * lerp(1, g, 0.3), wrist(g), HAND_FAR * g, INK_FAR, left ? f.ballL : f.ballR); };   // forearm and hand only: the rest stays behind the body
    if (f.farL && f.holdL) farHand(true); if (f.farR && f.holdR) farHand(false);
    if (f.nearL) drawArm(c, who, f, true); if (f.nearR) drawArm(c, who, f, false); heldShades(c, who, f); if (f.belt && !f.buckleBack) beltBuckle(c, who, f); return; }
  drawFarHair(c, who, f, L); if (f.turned) {
    const int first = f.limbFar[3] > f.limbFar[2] ? 1 : 0; for (int n = 0; n < 2; n++) { const int i = n ? 1 - first : first; drawLeg(c, who, f, i, mixHex(Rgba(INK), INK_FAR, f.limbFar[2 + i]), f.limbFar[2 + i]); } drawSkirt(c, who, f);
    turnedArm(c, who, f, true, true); turnedArm(c, who, f, false, true); drawBody(c, who, f, L); turnedArm(c, who, f, true, false); turnedArm(c, who, f, false, false); drawHead(c, who, f, L); if (f.overL) drawArm(c, who, f, true); if (f.overR) drawArm(c, who, f, false); return;
  }
  auto show = [&](bool near) { return layer == Layer::All || !near; };
  const bool lapFront = f.lapFront && !f.lap;
  auto sitting = [&](bool right, bool far) { drawLeg(c, who, f, right, far ? INK_FAR : INK, far); if (who.skirt > 0) tube(c, right ? f.s.legR : f.s.legL, 0, clamp(who.skirt / 190, 0.36, 0.74), 30, who.pantsCol, far); };   // on a chair a skirt lies along the thighs
  if (f.lap || lapFront) {} else if (f.chair > 0.5) { sitting(f.farLegR, true); sitting(!f.farLegR, false); } else if (f.farLegR) { drawLeg(c, who, f, true, INK_FAR, 1); drawLeg(c, who, f, false, INK, 0); } else { drawLeg(c, who, f, false, f.farLegL ? INK_FAR : INK, f.farLegL); drawLeg(c, who, f, true, INK, 0); } if (!f.lap && f.chair <= 0.5) drawSkirt(c, who, f);
  if (f.farL) drawArm(c, who, f, true); if (f.farR) drawArm(c, who, f, false);
  drawBody(c, who, f, L); if (lapFront) { sitting(false, false); sitting(true, false); }
  if (!f.farL && !f.overL && show(f.nearL)) drawArm(c, who, f, true); if (!f.farR && !f.overR && show(f.nearR) && !(f.inHand > 0 && layer == Layer::All)) drawArm(c, who, f, false);
  if (f.belt && (layer == Layer::All || f.buckleBack)) beltBuckle(c, who, f);     // seen through the steering wheel it lies behind rim and hands
  drawHead(c, who, f, L); if (f.overL && show(f.nearL)) drawArm(c, who, f, true); if (f.overR && show(f.nearR)) drawArm(c, who, f, false); if (f.inHand > 0 && layer == Layer::All) { drawArm(c, who, f, false); heldShades(c, who, f); }
}
// ------------------------------------------------------------------ putting something on
constexpr double UP = 0.30;                                         // until here a top is lifted from behind the back, then it comes down over the head
struct Held { double off = 0, size = 1, sway = 0; bool behind = false; Body b; };
/** Where a top is and how far the head inside stretches it. Neck space: y down, the finished top hangs from 0. */
static Held topAt(const Cast& g, const Fig& f) {
  Held q; q.b = g.body; const double v = f.swap.v, high = q.b.h + 175 * f.flat, headY = -95 * f.flat; 
  if (v < UP) { const double u = ease(v / UP, "inOut"); q.behind = true; q.size = lerp(0.42, 1, smoothstep(0, 0.8, u)); q.off = lerp(-q.b.h * 0.35, high, u); const double k = 1 + 0.55 * smoothstep(0.35, 1, u); q.b.wt *= k; q.b.wm *= k; q.b.wb *= lerp(1, 1.3, smoothstep(0.35, 1, u)); return q; }
  const double u = clamp((v - UP) / (TOP_ON - 0.04 - UP)), stuck = u + 0.045 * std::sin(u * 3 * 2 * PI) * (1 - u); q.off = high * (1 - ease(clamp(stuck), "inOut")); q.sway = std::sin(u * 5 * PI) * std::sin(PI * u);
  const double yh = headY + q.off; auto wide = [&](double own, double y) { const double d = std::fabs(y - yh) / 175; return std::max(own * lerp(1.55, 1, smoothstep(0.0, 0.35, u)), 119 * (1 - smoothstep(0.35, 1, d))); };   // the head is wider than the shoulders, so the cloth has to give
  q.b.wt = wide(q.b.wt, q.b.h * 0.1); q.b.wm = wide(q.b.wm, q.b.h * 0.45); q.b.wb = wide(q.b.wb, q.b.h * 0.8); return q;
}
static void drawTop(Canvas& c, const Cast& who, const Fig& f, const Light& L, const Held& q) {
  const Cast& g = *f.swap.piece; const vec2 n = neckOf(who, f.s); const Rgba ink(INK); const Body& b = q.b; const double rot = f.s.lean + q.sway * 5;
  at(c, {.x = n.x, .y = n.y, .rot = rot}, [&] { c.translate(q.sway * 7, -q.off); c.scale(q.size, q.size); auto outline = [&] { bodyPath(c, b); paint(c, bothInk(ink, ink, 2 * THIN)); }; thickness(c, inkSide(L, f.wall), rot, outline); outline(); bodyPath(c, b); paint(c, fillInk(Rgba(b.col)));
    bodyPath(c, b); clipped(c, [&] { const double az = f.turn + std::asin(clamp(f.s.bodyYaw, -1.1, 1.1) * 46 / 68); if (g.around) g.around(c, b, az); else if (g.outfit) g.outfit(c, b, f.s.bodyYaw); shadeBody(c, b, L, rot);
      const double pull = smoothstep(60, 119, std::max({b.wt, b.wm, b.wb})) * (q.behind ? 0.4 : 1), yh = -95 + q.off; for (int s : {-1, 1}) for (int i = 0; i < 4; i++) { const double a = rad(28 + i * 22 + 5 * q.sway), r0 = 74, r1 = 118 + 14 * (i % 2); penStroke(c, {{s * std::cos(a) * r0, yh + std::sin(a) * r0}, {s * std::cos(a + 0.06) * (r0 + r1) / 2, yh + std::sin(a + 0.06) * (r0 + r1) / 2}, {s * std::cos(a) * r1, yh + std::sin(a) * r1}}, rgba(mixHex(Rgba(b.col), Rgba("#1d1420"), 0.55), 0.75 * pull), 3.6, 0.1); } });   // creases round the head inside
    ell(c, 0, -13, b.wt * 0.46, 8, 0, bothInk(mixHex(Rgba(b.col), Rgba("#1d1420"), 0.5), ink, 4)); });                                                    // the open collar
}
struct HatHeld { vec2 p; double rot = 0, size = 1; bool behind = false; };
static HatHeld hatAt(const Cast& who, const Fig& f) {
  const HeadAt h = headAt(who, f); const double v = f.swap.v, a = rad(h.rot); HatHeld q; q.rot = h.rot; const vec2 up{std::sin(a), -std::cos(a)}, over = h.p + up * (165 * f.flat); constexpr double lift = 0.40;
  if (v < lift) { const double u = ease(v / lift, "inOut"); q.behind = true; q.size = lerp(0.4, 1, smoothstep(0, 0.75, u)); const vec2 low = neckOf(who, f.s) + vec2{0, 210 * f.flat}; q.p = low + (over - low) * u; q.rot += 14 * std::sin(PI * u); return q; }
  const double u = clamp((v - lift) / (HAT_ON - lift)), k = u < 0.25 ? 0.03 * std::sin(u / 0.25 * PI) * -1 : ease((u - 0.25) / 0.75, "in"); q.p = over + (h.p - over) * k; q.rot += 7 * std::sin(PI * clamp((u - 0.1) / 0.9)); return q;
}
void dressHands(const Cast& who, Fig& f) {
  if (!f.swap.on()) return; const double v = f.swap.v, last = f.swap.kind == Swap::Top ? TOP_ON : f.swap.kind == Swap::Hat ? HAT_ON : PANTS_ON, k = std::min(ease(clamp(v / 0.10), "inOut"), 1 - ease(clamp((v - last - 0.03) / (0.97 - last)), "inOut")); f.nearL = f.nearR = f.farL = f.farR = f.overL = f.overR = false; f.fingerL = f.fingerR = {};
  for (int s : {-1, 1}) { auto* arm = s < 0 ? f.s.armL : f.s.armR; const vec2 was{arm[LIMB - 1][0], arm[LIMB - 1][1]}, n = neckOf(who, f.s); vec2 to;
    if (f.swap.kind == Swap::Top) { const Held q = topAt(*f.swap.piece, f); const double a = rad(f.s.lean + q.sway * 5), y = q.b.h * 0.80, x = s * (q.b.half(y) + 5) * q.size + q.sway * 7, z = y * q.size - q.off; to = n + vec2{x * std::cos(a) - z * std::sin(a), x * std::sin(a) + z * std::cos(a)}; }
    else if (f.swap.kind == Swap::Hat) { const HatHeld q = hatAt(who, f); const double a = rad(q.rot), x = s * 118 * q.size, z = -34 * q.size; to = q.p + vec2{x * std::cos(a) - z * std::sin(a), x * std::sin(a) + z * std::cos(a)}; if (!q.behind) (s < 0 ? f.overL : f.overR) = true; }
    else to = {s * (who.body.wb + 6), f.s.hipY + lerp(70, -26, ease(clamp((v - 0.2) / (PANTS_ON - 0.2)), "inOut"))};
    to = was + (to - was) * k + vec2{s * 50 * std::sin(PI * k), 0}; reachArm(arm, to, s, smoothstep(0, 0.35, k)); arm[LIMB - 1][0] = to.x; arm[LIMB - 1][1] = to.y; }
}
/** Drawn before the figure (behind = true) and after it. */
static void drawSwap(Canvas& c, const Cast& who, const Fig& f, const Light& L, bool behind) {
  if (!f.swap.on()) return; const Cast& g = *f.swap.piece; const double v = f.swap.v;
  if (f.swap.kind == Swap::Top && v < TOP_ON) { const Held q = topAt(g, f); if (q.behind != behind || v < 0.02) return; drawTop(c, who, f, L, q); if (!behind) for (auto* a : {f.s.armL, f.s.armR}) ell(c, a[LIMB - 1][0], a[LIMB - 1][1], HAND, HAND, 0, fillInk(Rgba(INK))); }
  if (f.swap.kind == Swap::Hat && v < HAT_ON) { const HatHeld q = hatAt(who, f); if (q.behind != behind || v < 0.02 || !g.hat) return; at(c, {.x = q.p.x, .y = q.p.y, .rot = q.rot}, [&] { c.scale(q.size, q.size); g.hat(c, f.s.yaw, f.s.pitch, L); }); if (!behind) { drawArm(c, who, f, true); drawArm(c, who, f, false); } }
}
/** The same figure seen from above. The card he is drawn on stays upright, so everything on it gets lower on screen by cos(tip); that is right for lengths, and wrong for thick things: a ball stays round. So lengths are shortened here, and the sheet is stretched back by the same amount. */
static void shorten(Cast& who, double C, double S) { Body& b = who.body; b.full = b.h; b.low = 0.56 * b.wb * S; b.h *= C; who.skirt *= C; }
static Fig tipped(Cast& who, Cast& piece, const Fig& f) {
  Fig g = f; const double C = std::cos(f.tip), S = std::sin(f.tip), h = who.body.h, a = rad(f.s.lean); g.tip = 0; g.flat = C; shorten(who, C, S);
  for (auto* l : {g.s.armL, g.s.armR, g.s.legL, g.s.legR}) for (int i = 0; i < LIMB; i++) l[i][1] *= C; g.s.hipY *= C; const double b = std::atan2(std::sin(a), std::cos(a) * C); who.body.h = h * std::hypot(std::sin(a), std::cos(a) * C); g.s.lean = b * 180 / PI; g.s.tilt += (f.s.lean - g.s.lean) * 0.5; g.s.hy = 95 + C * (f.s.hy - 95);
  g.s.pitch += headTip(f.tip) / 0.16; g.fingerL.y *= C; g.fingerR.y *= C; g.ceiling *= C; for (Round* q : {&g.ballL, &g.ballR}) if (q->b != 0 || q->c != 0 || q->d != 1) { q->b *= C; q->d *= C; }
  if (f.swap.on()) { piece = *f.swap.piece; shorten(piece, C, S); g.swap.piece = &piece; } return g;
}
void drawFigure(Canvas& c, const Cast& who, const Fig& f, const Light& L, Layer layer, bool bodyOn) {
  limbRound = L.round; limbAng = rad(L.ang); limbRim = L.rim;
  if (f.tip > 0.01) { Cast w = who, piece; const Fig g = tipped(w, piece, f); Light M = L; M.tip = headTip(f.tip); c.save(); c.scale(1, 1 / std::cos(f.tip)); drawFigure(c, w, g, M, layer, bodyOn); c.restore(); return; }
  if (f.swap.on() && layer != Layer::Near) drawSwap(c, who, f, L, true); paintFigure(c, who, f, L, layer, bodyOn); if (f.swap.on() && layer != Layer::Near) drawSwap(c, who, f, L, false);
}
}  // namespace rk::people
