// Paper lantern that hangs from a hook, 0.45 m wide. Light for roomLight: 0.5 m under the hook.
#pragma once
#include "kit.h"
inline rk::N lantern(const std::string& paper = "#d8432e", double drop = 0.25) {
  using namespace rk; N n = group(); const Mat skin = surf(paper, {.emit = 0.75, .side = Side::Double}), wood = surf("#3a2620"), gold = surf("#e0ac3e");
  n->add(bar({0, 0, 0}, {0, -drop, 0}, 0.014, wood, true)); std::vector<vec2> p; for (int k = 0; k <= 48; k++) { const double u = k / 48.0; p.push_back({0.1 + 0.125 * std::sin(PI * u) + 0.006 * std::cos(u * 2 * PI * 8), -drop - 0.04 - 0.36 * u}); }
  N s = mesh(latheGeo(p, 32), skin); s->cast = false; n->add(s, mesh(cylinderGeo(0.11, 0.11, 0.04, 28), wood, {0, -drop - 0.03, 0}), mesh(cylinderGeo(0.11, 0.11, 0.04, 28), wood, {0, -drop - 0.41, 0}), bar({0, -drop - 0.42, 0}, {0, -drop - 0.62, 0}, 0.03, gold, true)); return n;
}
