// A small fighter with a pilot's seat, two engines and a tail number. #include "models/jet.h". Nose +x, wheels on y = 0, 10.4 m long, 7.4 m wide.
#pragma once
#include "kit.h"
namespace rk {
struct Jet {
  N node = group(), body = group(), gear = group(); std::vector<std::shared_ptr<Flame>> flames; double yMid = 1.75;   // body: turn and tilt this one, its axis is the middle of the plane
  vec3 seat{2.05, 0.28, 0};                                    // in `body`: hip of the pilot
  std::vector<vec3> engines{{-5.05, 0.02, 0.42}, {-5.05, 0.02, -0.42}}, tips{{-2.55, -0.02, 3.7}, {-2.55, -0.02, -3.7}};   // in `body`: where the flames start, the wing tips
  /** A point of the plane in the space of `node`. */
  vec3 on(vec3 p) const { return body->pos + body->rot * p; }
  void show(double t, double power = 0) { for (auto& f : flames) f->show(t, power); }
};
struct JetOpt { std::string col = "#e9ecf0", second = "#d8382f", dark = "#2a2f3c", number = "07"; double flame = 4.6; bool wheels = true; };
inline std::shared_ptr<Jet> jet(JetOpt o = {}) {
  auto J = std::make_shared<Jet>(); const Mat skin = surf(o.col, {.pattern = Pat::None, .rough = 0.45, .local = true}), red = surf(o.second, {.pattern = Pat::None, .rough = 0.45, .local = true}), dark = surf(o.dark, {.pattern = Pat::None, .rough = 0.6, .local = true}), steel = surf("#8d929d", {.pattern = Pat::None, .rough = 0.35, .metal = 0.4, .local = true}), glass = surf("#bfe3f5", {.pattern = Pat::None, .rough = 0.1, .local = true, .env = 0.3, .opacity = 0.28, .blend = Blend::Alpha, .depthWrite = false});
  N hull = group(); auto side = [](double x) { return 0.62 * std::pow(clamp((5.35 - x) / 3.6), 0.62) * lerp(0.82, 1, smoothstep(-5, -2.5, x)); };                    // half width along the plane
  auto skinAt = [=](double u, double v, double a0, double a1) { const double x = lerp(a0, a1, v), w = side(x), a = u * 2 * PI, sq = 0.86; const double c = std::cos(a), s = std::sin(a); return vec3{x, 0.02 - 0.10 * smoothstep(2.5, 5.3, x) + w * 0.94 * (s > 0 ? 1 : 0.86) * (s < 0 ? -1 : 1) * std::pow(std::fabs(s), sq), (w + 0.42 * smoothstep(1.6, -0.8, x)) * (c < 0 ? -1 : 1) * std::pow(std::fabs(c), sq)}; };
  hull->add(mesh(gridGeo(40, 40, [=](double u, double v) { return skinAt(u, v, -4.7, 3.7); }, true), skin), mesh(gridGeo(40, 14, [=](double u, double v) { return skinAt(u, v, 3.7, 5.35); }, true), red));
  hull->add(bar({5.3, -0.08, 0}, {5.95, -0.10, 0}, 0.045, steel, true));
  auto plate = [](std::vector<vec2> p, double thick) { auto g = extrudeGeo(Shape(p), {.depth = thick, .bevel = thick * 0.3}); g->translate(0, 0, -thick / 2); return g; };
  for (int s : {1, -1}) {
    auto flat = [&](std::vector<vec2> p, double thick, double y, double z, Mat m) { for (auto& q : p) q.y *= s; if (s < 0) std::reverse(p.begin(), p.end()); auto g = plate(p, thick); g->rotateX(PI / 2); g->translate(0, y, z * s); hull->add(mesh(g, m)); };
    flat({{1.3, 0}, {-3.3, 0}, {-3.0, 2.95}, {-1.75, 2.95}}, 0.12, -0.02, 0.62, skin); flat({{-1.72, 2.93}, {-3.0, 2.93}, {-2.95, 3.1}, {-1.75, 3.1}}, 0.13, -0.02, 0.62, red); flat({{-3.6, 0}, {-5.3, 0}, {-5.6, 1.45}, {-4.75, 1.45}}, 0.10, -0.05, 0.75, skin); flat({{-4.6, 1.15}, {-5.53, 1.15}, {-5.6, 1.45}, {-4.75, 1.45}}, 0.11, -0.05, 0.75, red);
    hull->add(bar({-1.4, -0.02, 3.72 * s}, {-3.2, -0.02, 3.72 * s}, 0.13, dark, true));
    auto fin = plate({{-2.7, 0}, {-5.0, 0}, {-5.55, 1.75}, {-4.55, 1.75}}, 0.10); fin->rotateX(0.24 * s); fin->translate(0, 0.42, 0.5 * s); hull->add(mesh(fin, red));
    hull->add(mesh(roundBoxGeo(2.0, 0.72, 0.5, 0.12), skin, {0.35, -0.12, 0.98 * s}), mesh(roundBoxGeo(0.12, 0.6, 0.4, 0.08), dark, {1.34, -0.12, 0.98 * s}));
    auto pipe = cylinderGeo(0.40, 0.34, 0.75, 24, true); pipe->rotateZ(PI / 2); hull->add(mesh(pipe, steel, {-4.75, 0.02, 0.42 * s})); auto hole = circleGeo(0.36, 24); hole->rotateY(-PI / 2); hull->add(mesh(hole, dark, {-5.0, 0.02, 0.42 * s}));
    Tex num = tex(256, 160, [=](Canvas& c) { c.clear(); c.font("Anton-Regular", 150); c.textAlign("center"); c.fillStyle(o.dark); c.fillText(o.number, 128, 142); }); hull->add(decal(num, 0.95, 0.6, {2.9, 0.02, 0.60 * s}, {.rot = {0, s > 0 ? 0.13 : PI - 0.13, 0}, .local = true}));
  }
  J->body->add(bake(hull)); N top = group(); const double cx = 2.0, cl = 1.45;                                            // cockpit: a dark tub, a seat, the frame and the glass
  top->add(box({1.7, 0.1, 0.72}, {cx, 0.46, 0}, dark), mesh(roundBoxGeo(0.2, 1.05, 0.52, 0.08), red, {cx - 0.42, 0.88, 0})); J->body->add(bake(top));
  N dome = mesh(gridGeo(24, 16, [=](double u, double v) { const double a = u * PI, b = v * PI, x = cx - cl * std::cos(b), r = std::pow(std::sin(b), 0.6); return vec3{x, 0.42 + 1.32 * r * std::sin(a), 0.60 * r * std::cos(a)}; }), glass); dome->cast = false; dome->order = 5; J->body->add(dome);
  for (double q : {0.27, 0.80}) { std::vector<vec3> hoop; const double b = q * PI, r = std::pow(std::sin(b), 0.6); for (int k = 0; k <= 16; k++) { const double a = k / 16.0 * PI; hoop.push_back({cx - cl * std::cos(b), 0.42 + 1.33 * r * std::sin(a), 0.61 * r * std::cos(a)}); } J->body->add(mesh(tubeGeo(hoop, 0.035, 8), skin)); }
  for (auto& p : J->engines) { auto f = std::make_shared<Flame>(FlameOpt{.length = o.flame, .width = 0.36, .seed = 1 + p.z}); f->node->pos = p; J->body->add(f->node); J->flames.push_back(f); }
  J->body->pos = {0, J->yMid, 0}; J->node->add(J->body);
  if (o.wheels) { for (vec3 p : {vec3{3.0, 0, 0}, vec3{-1.9, 0, 1.0}, vec3{-1.9, 0, -1.0}}) { J->gear->add(bar({p.x, 0.3, p.z}, {p.x - 0.15, 1.5, p.z * 0.8}, 0.12, steel, true)); auto w = cylinderGeo(0.3, 0.3, 0.22, 20); w->rotateX(PI / 2); J->gear->add(mesh(w, dark, {p.x, 0.3, p.z}));} J->node->add(bake(J->gear)); }
  return J;
}
}  // namespace rk
