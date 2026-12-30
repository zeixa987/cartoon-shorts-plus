#include "day.h"
namespace rk {
namespace {
std::string blend(const std::string& a, const std::string& b, double t) { auto v = [](const std::string& s, int k) { return (int)std::stoul(s.substr(1 + 2 * k, 2), nullptr, 16); }; char c[8]; snprintf(c, sizeof c, "#%02x%02x%02x", (int)std::lround(lerp(v(a, 0), v(b, 0), t)), (int)std::lround(lerp(v(a, 1), v(b, 1), t)), (int)std::lround(lerp(v(a, 2), v(b, 2), t))); return c; }
Tone blend(const Tone& a, const Tone& b, double t) { return {blend(a.col, b.col, t), lerp(a.k, b.k, t)}; }
}
void dayCycle(World& w, double seconds, double from, double to, std::function<void(World&, double)> night) {
  struct Key { double h; Look l; }; std::vector<Key> K; auto key = [&](double h, const char* name, double most) { Look l = look(name); l.sun.k = std::min(l.sun.k, most); if (l.name == "night") { l.amb = {"#6f86bc", 1.05}; l.side = {"#6a7cae", 0.6}; l.sun = {"#c4d4ff", 1.25}; } if (l.name == "dusk") { l.amb = {"#9c8cc6", 0.95}; l.side = {"#a088c4", 0.5}; }  // moonlight a little less blue than in a night film, so that things keep their own colour
    K.push_back({h, l}); };
  key(0, "night", 9); key(4.6, "night", 9); key(6.1, "dawn", 3.2); key(7.6, "golden", 5); key(10, "cityDay", 4.6); key(14.5, "cityDay", 4.6); key(17, "golden", 5.4); key(18.3, "dusk", 4); key(20, "night", 9); key(24, "night", 9);
  const double haze = w.look.haze;
  w.tick([=](double t, World& q) {
    double h = std::fmod(lerp(from, to, clamp(t / seconds)), 24); size_t i = 1; while (i + 1 < K.size() && K[i].h < h) i++; const Look &a = K[i - 1].l, &b = K[i].l; const double k = smoothstep(K[i - 1].h, K[i].h, h); Look& L = q.look;
    L.sun = blend(a.sun, b.sun, k); L.amb = blend(a.amb, b.amb, k); L.side = blend(a.side, b.side, k); L.bounce = blend(a.bounce, b.bounce, k); for (int j = 0; j < 3; j++) L.sky[j] = blend(a.sky[j], b.sky[j], k); L.fogCol = blend(a.fogCol, b.fogCol, k);
    L.clouds = lerp(a.clouds, b.clouds, k); L.dark = lerp(a.dark, b.dark, k); L.stars = lerp(a.stars, b.stars, k); L.moon = lerp(a.moon, b.moon, k); L.face.key = blend(a.face.key, b.face.key, k); L.face.shade = blend(a.face.shade, b.face.shade, k); L.face.cast = blend(a.face.cast, b.face.cast, k); L.face.bodyCol = blend(a.face.bodyCol, b.face.bodyCol, k); L.face.amt = lerp(a.face.amt, b.face.amt, k); L.face.body = lerp(a.face.body, b.face.body, k); L.haze = haze;
    const bool day = h > 5.6 && h < 18.7; const double s = day ? (h - 5.6) / 13.1 : std::fmod(h + 24 - 18.7, 24) / 10.9, up = std::sin(PI * s); q.sun({std::cos(PI * s), 0.1 + 0.95 * up, 0.55}); L.sun.k *= smoothstep(0.0, 0.17, up);
    if (night) night(q, clamp(std::max(smoothstep(17.6, 20, h), 1 - smoothstep(4.6, 6.8, h))));
  });
}
}
