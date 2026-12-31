#include "fly.h"
namespace rk {
CameraMove cameraFlight(std::vector<Stop> S, double soft) {
  if (S.empty()) { fprintf(stderr, "cameraFlight(): needs at least one stop\n"); exit(1); }
  std::sort(S.begin(), S.end(), [](const Stop& a, const Stop& b) { return a.t < b.t; });
  using Row = std::array<double, 8>; auto K = std::make_shared<std::vector<Row>>(); auto T = std::make_shared<std::vector<double>>();   // place, point looked at, width of the lens, roll
  for (auto& s : S) { if (!T->empty() && s.t - T->back() < 1e-4) { fprintf(stderr, "cameraFlight(): two stops at %.2f s\n", s.t); exit(1); }
    const vec3 l = s.look ? *s.look : s.p + eulerYXZ(s.pitch, s.yaw, 0) * vec3{0, 0, -4}; T->push_back(s.t); K->push_back({s.p.x, s.p.y, s.p.z, l.x, l.y, l.z, s.fov, s.roll}); }
  const size_t n = K->size(); auto G = std::make_shared<std::vector<Row>>(n);                            // speed at every stop
  for (size_t i = 0; i < n; i++) for (int c = 0; c < 8; c++) { if (n == 1) { (*G)[i][c] = 0; continue; }
    auto d = [&](size_t a) { return ((*K)[a + 1][c] - (*K)[a][c]) / ((*T)[a + 1] - (*T)[a]); };
    if (i == 0) (*G)[i][c] = 0.35 * d(0); else if (i + 1 == n) (*G)[i][c] = 0; else { const double h0 = (*T)[i] - (*T)[i - 1], h1 = (*T)[i + 1] - (*T)[i], a = d(i - 1), b = d(i); double m = (a * h1 + b * h0) / (h0 + h1);
      if (c > 5 || a * b <= 0) { m = a * b <= 0 ? (c > 5 ? 0 : m * 0.5) : m; } const double top = 3 * std::max(std::fabs(a), std::fabs(b)); (*G)[i][c] = clamp(m, -top, top); } }
  auto raw = [=](double t) { if (n == 1 || t >= T->back()) return K->back(); if (t <= T->front()) { Row r = K->front(); for (int c = 0; c < 8; c++) r[c] += (*G)[0][c] * (t - T->front()); return r; }
    size_t i = 0; while (i + 2 < n && t >= (*T)[i + 1]) i++; const double h = (*T)[i + 1] - (*T)[i], u = (t - (*T)[i]) / h, u2 = u * u, u3 = u2 * u; Row r;
    for (int c = 0; c < 8; c++) r[c] = (2 * u3 - 3 * u2 + 1) * (*K)[i][c] + (u3 - 2 * u2 + u) * h * (*G)[i][c] + (3 * u2 - 2 * u3) * (*K)[i + 1][c] + (u3 - u2) * h * (*G)[i + 1][c]; return r; };
  const double creep = S.back().creep ? S.back().creep : 0.08, last = T->back();
  return [=](double t, Camera& c) { Row r{}; double sum = 0; for (int k = -6; k <= 6; k++) { const double w = std::exp(-0.5 * (k / 2.5) * (k / 2.5)); const Row q = raw(t + soft * k / 2.5); for (int j = 0; j < 8; j++) r[j] += w * q[j]; sum += w; } for (auto& x : r) x /= sum;
    c.pos = {r[0], r[1], r[2]}; c.fov = r[6]; c.lookAt({r[3], r[4], r[5]}, r[7]); const double q = t - last + 0.5; if (q > 0) c.pos += c.forward() * (creep * (q < 1 ? q * q / 2 : q - 0.5)); };
}
CameraMove chaseCam(std::function<vec3(double)> path, vec3 offset, vec3 look, double fov, double lag) {
  return [=](double t, Camera& c) { vec3 late, now; double a = 0, b = 0; for (int k = 0; k < 12; k++) { const double w = std::exp(-k / 4.0); late += path(t - lag * k / 2.5) * w; a += w; } for (int k = -2; k <= 2; k++) { now += path(t + 0.02 * k); b += 1; }
    c.pos = late * (1 / a) + offset; c.fov = fov; c.lookAt(mix(now * (1 / b), late * (1 / a), 0.35) + look); };
}
CameraMove kicked(CameraMove m, Kick k) { return [=](double t, Camera& c) { m(t, c); const vec3 d = k(t); c.pos += c.rot * d; c.rot = c.rot * quat::axis({0, 0, 1}, k.roll(t)); }; }
}  // namespace rk
