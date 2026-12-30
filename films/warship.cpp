// A warship at sea: opens in the middle of a salvo, the captain reacts, the last word reveals the whole ship.
// Shows the method: shot lengths and gags hang on words (warship_words.txt), sounds stand in warship_sound.txt.
#include "kit.h"
#include "models/warship.h"
using namespace rk;
namespace {
constexpr double SPEED = 11;
struct Set { std::shared_ptr<World> w; std::shared_ptr<Warship> s; };
Set seaSet(double t0) {      // t0: seconds already sailed, so waves and smoke run on over a cut
  auto w = std::make_shared<World>("country"); w->sun({0.55, 0.62, 0.62}); breathe(*w, {.place = "sea", .strength = 0.45}); w->look.lift = 0; w->look.sat = 1.12;
  sea(*w, SPEED, "#7fa6b8"); auto s = w->keep(warship("207")); w->add(s->node);
  Mat green = surf("#4f8a55", {.pattern = Pat::None}); rng r(3);
  for (int k = 0; k < 9; k++) { auto m = mesh(icoGeo(1, 3), green, {-330. + 26 * k + 10 * r(), -3, -300. - 40 * r()}); m->scl = {30 + 18 * r(), 16 + 26 * r(), 24}; w->add(m); }
  Mat foam = surf("#f4fbfb", {.pattern = Pat::None, .ink = 0}); std::vector<std::shared_ptr<Puffs>> P;
  for (int d : {-1, 1}) P.push_back(std::make_shared<Puffs>(260, 2.6, foam, [=](int k, double a, double q) { double z = noise(k + 33.3), s = 0.965 - 0.8 * a; vec3 p = hullAt(s, 0.2, d); return std::pair{vec3{p.x, 0.15 + 1.5 * std::exp(-a * 9) * (0.4 + q), p.z + d * (0.05 + q * q * (0.7 + 6.5 * a))}, (0.2 + 0.6 * z * z + 0.15 * (1 - q)) * (1 - 0.6 * a) * smoothstep(0, 0.03, a) * smoothstep(1, 0.85, a) * (1 + 0.8 * std::exp(-a * 9))}; }, 0.55));
  P.push_back(std::make_shared<Puffs>(240, 4.5, foam, [](int k, double a, double q) { return std::pair{vec3{-32 - 50 * a, 0.12, (q - 0.5) * (8 + 13 * a)}, (0.3 + 0.9 * noise(k + 12.9)) * smoothstep(0, 0.05, a) * smoothstep(1, 0.4, a)}; }, 0.4));
  for (auto& p : P) w->add(p->node);
  w->tick([=](double t, World&) { double T = t + t0; for (auto& p : P) p->show(T); s->show(T); s->node->pos.y = 0.22 * std::sin(T * 1.1); s->node->rot = euler(0.018 * std::sin(T * 0.8), 0, 0.012 * std::sin(T * 1.1 + 1)); });
  w->nearShadow = {{2, 5, 0}, 82, 160}; w->farShadow = {{0, 0, 0}, 260, 420};
  return {w, s};
}
void broadside(Warship& s) { for (int k = 0; k < 3; k++) { s.turrets[k].node->rot = euler(0, k < 2 ? -1.15 : PI + 1.15, 0); s.turrets[k].guns->rot = euler(0, 0, 0.22); } }
Voice voice;
std::shared_ptr<World> salvoShot() {      // frame 0 is already in the flash
  auto [w, s] = seaSet(20); broadside(*s); s->shots = {19.93, 20 + voice.at("again")};
  w->nearShadow = {{16, 8, 4}, 40, 160};
  w->camera = cameraPath({{.t = 0, .p = {41, 9, 21}, .look = vec3{14, 9.5, 4}, .fov = 62}, {.t = voice.at("the"), .p = {45, 13, 11}, .look = vec3{12, 9.5, 5}, .fov = 62, .move = voice.at("the"), .ease = "soft"}});
  return w;
}
std::shared_ptr<World> captainShot() {    // on the bridge wing; shot starts on "The captain"
  const double T0 = voice.at("the"), grin = voice.between("the", "loves"); auto [w, s] = seaSet(20 + T0); broadside(*s); s->shots = {20 + voice.at("again")};
  auto a = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {0.6, 12.45, 3.2}, .base = 0.4})); s->node->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "wince", .pose = "armsUp", .lean = -6, .wind = 1}).key({.t = 0.3, .dur = 0.06, .face = "shock", .pop = 1});
  a->key({.t = grin - 0.12, .dur = 0.1, .gaze = vec2{0, 0}}).key({.t = grin, .dur = 0.06, .face = "grin", .pop = 1}).key({.t = grin, .dur = 0.2, .ease = "back", .pose = "hipsHands", .lean = 0, .wind = 0.4}).key({.t = grin + 0.5, .dur = 0.1, .face = "laugh", .pop = 0.6});
  a->blink({grin - 0.03}); a->live(*w); w->nearShadow = {{0.6, 13.5, 3.2}, 14, 90};
  w->camera = cameraPath({{.t = 0, .p = {1.7, 14.05, 5.8}, .look = vec3{0.6, 13.68, 3.2}, .fov = 66}, {.t = voice.between("the", "ninety"), .p = {1.35, 13.95, 5.25}, .look = vec3{0.6, 13.6, 3.2}, .fov = 66, .move = voice.between("the", "ninety"), .ease = "soft"}});
  return w;
}
std::shared_ptr<World> shipShot() {       // the reveal: starts on "ninety"
  auto [w, s] = seaSet(20 + voice.at("ninety"));
  w->camera = cameraPath({{.t = 0, .p = {47, 6, 16}, .look = vec3{20, 7, 0}, .fov = 62}, {.t = 1.4, .p = {70, 9, 33}, .look = vec3{11, 7, 0}, .fov = 62, .move = 1.4, .creep = 0.8}});
  return w;
}
}
RK_SCENE(warship) {
  voice = voiceWords();
  Film f = joinShots({{"salvo", voice.at("the"), salvoShot}, {"captain", voice.between("the", "ninety"), captainShot}, {"ship", voice.length() + 0.8 - voice.at("ninety"), shipShot}});
  f.captions = voice.captions(); return f;
}
