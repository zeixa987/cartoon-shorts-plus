#include "shine.h"
namespace rk {
void wetGround(World& w, const WetOpt& o) {
  if (o.at.empty() || o.at.size() > 2) { fprintf(stderr, "wetGround(): one or two heights, not %d\n", (int)o.at.size()); exit(1); }
  w.shine = {.k = clamp(o.k), .at = o.at, .puddles = clamp(o.puddles), .damp = 0.55, .rough = clamp(o.rough), .rain = clamp(o.rain)};
}
void polishedFloor(World& w, double y, double k, double rough) { w.shine = {.k = clamp(k), .at = {y}, .puddles = 0, .damp = 0.92, .rough = clamp(rough), .rain = 0}; }
void realLamps(World& w, double violet) {
  if (!w.rich) w.look.faceLight = 0.35; w.rich = true; w.look.violet = clamp(violet); if (w.lamps.size() > 8) fprintf(stderr, "realLamps(): only eight lamps can shine at a time\n");
  for (int k = 0; k < std::min(8, (int)w.lamps.size()); k++) {
    bool has = k == w.keyLamp; for (auto& q : w.keys) has = has || q.lamp == k; if (has) continue;
    const vec3 aim = w.lamps[k].at + vec3{0, -3, 0.02}; if (w.keyLamp < 0) { w.keyLamp = k; w.keyAim = aim; w.keyFov = 150; } else w.keys.push_back({k, aim, 150});
  }
}
void deepLook(World& w, double k) {
  Look& L = w.look; L.deep = k = clamp(k); L.violet = std::max(L.violet, 0.4 * k); L.vig = std::max(L.vig, lerp(L.vig, 0.24, k)); L.bloom = std::max(L.bloom, lerp(L.bloom, 0.24, k)); L.lift *= 1 - 0.6 * k;
}
}  // namespace rk
