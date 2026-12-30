// One empty body that never stops turning: face, hair, hat, top and trousers come one by one, then it is five different people. Shows dress().
#include "kit.h"
using namespace rk;
namespace {
struct Step { std::string who, word; Outfit look; };
const double TURN = 1.5;                                            // seconds for once round. Clothes change while we see the back
std::vector<Step> steps() {
  std::vector<Step> s; Outfit o{.face = "blank"}; auto put = [&](const char* word) { s.push_back({"step" + std::to_string(s.size()), word, o}); };
  put("POLOS"); o.face = "big"; put("MUKA"); o.hair = "short"; put("RAMBUT"); o.hat = "cap"; put("TOPI"); o.top = "jacket"; o.sleeves = "long"; put("BAJU"); o.pants = "long"; put("CELANA");
  s.push_back({"budi", "BUDI", {.face = "blush", .hair = "short", .hat = "peci", .beard = "moustache", .beardColor = "#2a2024", .top = "batik", .sleeves = "short", .pants = "long", .pantsColor = "#2b2f3c"}});
  s.push_back({"siti", "SITI", {.face = "big lashes", .hair = "long", .top = "dress"}});
  s.push_back({"joko", "JOKO", {.face = "freckles", .hair = "afro", .top = "hoodie", .sleeves = "long", .pants = "short", .build = "slim"}});
  s.push_back({"skipper", "KAPTEN", {.face = "old", .hair = "tufts", .hat = "captain", .beard = "longBeard", .top = "suit", .sleeves = "long", .pants = "long", .build = "stout"}});
  s.push_back({"ani", "ANI", {.hair = "pigtails", .glasses = "round", .top = "sweater", .sleeves = "long", .pants = "skirt", .build = "child"}});
  return s;
}
std::shared_ptr<World> street() { auto w = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet()); return w; }
const vec3 P{-1, WALK_Y, 7.4};
/** One look, once round, from back to back: so the next one can take over unseen. */
std::shared_ptr<World> lookShot(int i) {
  auto w = street(); const Step s = steps()[i]; dress(s.who, s.look); auto a = w->keep(std::make_shared<Actor>(s.who, ActorOpt{.at = P, .base = PI})); w->add(a->node);
  a->key({.t = 0, .dur = 0, .face = i > 6 && i % 2 ? "cheerful" : "content", .pose = "relaxed", .turn = -PI}).key({.t = 0.001, .dur = TURN - 0.001, .ease = "linear", .turn = PI}); a->live(*w);
  w->nearShadow = {P, 8}; w->camera = cameraPath({{.t = 0, .p = P + vec3{0.25, 0.75, -2.9}, .look = P + vec3{0, 0.82, 0}, .fov = 50}}); return w;
}
std::shared_ptr<World> everybodyShot() {
  auto w = street(); const auto all = steps(); const char* face[] = {"grin", "happy", "laugh", "smug", "cheerful"}; const char* pose[] = {"hipsHands", "wave", "armsUp", "handOnHip", "wave"}; const double x[] = {1.08, -0.54, 0.54, -1.08, 0};
  for (int i = 0; i < 5; i++) { const auto& s = all[6 + i]; dress(s.who, s.look); auto a = w->keep(std::make_shared<Actor>(s.who, ActorOpt{.at = P + vec3{x[i], 0, i == 4 ? -0.5 : 0}, .base = PI})); w->add(a->node); const double t = 0.15 + i * 0.12;
    a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .turn = -PI}).key({.t = t, .dur = 0.7, .ease = "back", .turn = 0}).key({.t = t + 0.5, .dur = 0.1, .face = face[i]}).key({.t = t + 0.5, .dur = 0.2, .ease = "back", .pose = pose[i]}); a->live(*w); }
  w->nearShadow = {P, 10}; w->camera = cameraPath({{.t = 0, .p = P + vec3{0.05, 0.95, -4.4}, .look = P + vec3{0, 0.8, 0}, .fov = 63, .creep = 0.08}}); return w;
}
}
RK_SCENE(dress_up) {
  const auto all = steps(); const int n = (int)all.size(); std::vector<Shot> shots; for (int i = 0; i < n; i++) shots.push_back({all[i].who, TURN, [i] { return lookShot(i); }}); shots.push_back({"everybody", 3, everybodyShot});
  Film f = joinShots(shots); for (int i = 0; i < n; i++) f.captions.push_back({all[i].word, i * TURN, (i + 1) * TURN}); return f;
}
