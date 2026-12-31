#include "stuff.h"
#include <map>
#include <stdexcept>
namespace rk {
namespace {
struct Kind { const char* col; double rough, metal, env; Pat pat = Pat::None; double w = 1, h = 0.5, relief = 0; const char* sheen = ""; double ink = 0, bump = 0, bumpScale = 14; };
// Colours and roughness of everything marked * come from the Physically Based database (physicallybased.info, CC0). Roughness 0 became 0.14 to 0.2: a perfect mirror needs neighbours to show. Gold, copper and brass are a little stronger than in nature, so that they still read as such under a blue sky.
const std::map<std::string, Kind>& kinds() {
  static const std::map<std::string, Kind> k{
    // metals
    {"gold", {"#ffcf52", .2, 1, .9}}, {"silver", {"#fefdfc", .18, 1, .9}}, {"copper", {"#f0a27c", .22, 1, .9}}, {"brass", {"#ecc96a", .24, 1, .9}},            // *
    {"steel", {"#d6d1cb", .24, 1, .9}}, {"iron", {"#c0bebb", .38, 1, .8}}, {"castIron", {"#2e2d2d", .4, 1, .8}}, {"chrome", {"#d3d8da", .14, 1, 1}},          // *
    {"aluminum", {"#f5f6f6", .32, 1, .8}}, {"titanium", {"#b1aaa2", .3, 1, .85}}, {"anodized", {"#cb0000", .3, 1, .85}}, {"rust", {"#764423", .95, 0, 0, Pat::Dirt}},  // *
    // made by people
    {"carPaint", {"#a81c1c", .16, 0, .15}}, {"plastic", {"#d8392c", .3, 0, .06}}, {"rubber", {"#2a2a2a", .66, 0, .04}}, {"porcelain", {"#e0e0dd", .15, 0, .12}},        // *
    {"terracotta", {"#c47f5d", .95, 0, 0, Pat::Paint, 1, 0, 0, "", 0, .2, 30}}, {"clay", {"#8a6055", .5, 0, .03}}, {"concrete", {"#bdbdbd", .8, 0, 0, Pat::Dirt, 1, 0, 0, "", 0, .25, 24}},                    // *
    {"brick", {"#8c5746", .95, 0, 0, Pat::Brick, .24, .08, 0, "", .72}}, {"oldBrick", {"#a4513a", .95, 0, 0, Pat::OldBrick, .24, .085, .010}}, {"oldBoards", {"#a5342a", .85, 0, 0, Pat::Boards, .19, 2.4, .008, "", .8}}, {"asphalt", {"#3a3938", .8, 0, 0, Pat::Asphalt}}, {"paper", {"#e6ebf2", .8, 0, 0}},        // *
    {"cardboard", {"#a07e5d", .75, 0, 0}},                                                                                                                              // *
    {"cloth", {"#3f62a8", .9, 0, 0, Pat::Cloth, .02, 0, 0, "#1c1e24"}}, {"velvet", {"#7a1430", .95, 0, 0, Pat::None, 1, 0, 0, "#8a4a5a"}}, {"leather", {"#6b3a22", .42, 0, .06, Pat::Leather}},
    // from nature
    {"wood", {"#a06a3c", .62, 0, .02, Pat::Wood, .5}}, {"polishedWood", {"#8a4a24", .24, 0, .12, Pat::Wood, .5}}, {"rock", {"#7d7671", .9, 0, 0, Pat::Dirt, 1, 0, 0, "", 0, .28, 11}},
    {"marble", {"#ebe6e1", .18, 0, .14, Pat::Marble, 1}}, {"sand", {"#b1a784", .95, 0, 0, Pat::Paint, 1, 0, 0, "", 0, .35, 40}}, {"snow", {"#ededed", .6, 0, .02, Pat::None, 1, 0, 0, "#30364a"}},  // *
    {"grass", {"#5b6639", .9, 0, 0, Pat::Grass}}, {"bone", {"#e6e6d5", .55, 0, .02}}, {"pearl", {"#e7e1da", .16, 0, .24, Pat::None, 1, 0, 0, "#3a2c40"}}, {"charcoal", {"#272727", 1, 0, 0, Pat::Dirt, 1, 0, 0, "", 0, .35, 14}},  // *
    {"chocolate", {"#705545", .42, 0, .05}}, {"skin", {"#e7b99f", .5, 0, .03, Pat::None, 1, 0, 0, "#401c14"}},                                                          // *
    {"scales", {"#1c8f7a", .34, 0, .1, Pat::Scales, .16}}, {"slime", {"#6cbf3a", .14, 0, .14, Pat::None, 1, 0, 0, "#24401a"}},
  };
  return k;
}
}
std::vector<std::string> stuffNames() { std::vector<std::string> v; for (auto& q : kinds()) v.push_back(q.first); return v; }
Mat stuff(const std::string& what, const std::string& col, const StuffOpt& o) {
  auto it = kinds().find(what); if (it == kinds().end()) { std::string s; for (auto& n : stuffNames()) s += (s.empty() ? "" : ", ") + n; throw std::runtime_error("stuff: no material called '" + what + "'. Have: " + s); }
  const Kind& k = it->second; std::string c = !col.empty() ? col : o.map ? "#ffffff" : k.col; double rough = k.rough, env = k.env;
  if (o.wet && k.metal < 0.5) { const color q = hex(c); char b[8]; auto dark = [](double v) { v = std::max(0.0, v) * 0.45; return (int)std::lround(255 * (v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1 / 2.4) - 0.055)); }; snprintf(b, sizeof b, "#%02x%02x%02x", dark(q.r), dark(q.g), dark(q.b)); c = b; rough = std::min(rough, 0.16); env = std::max(env, 0.22); }
  return surf(c, {.pattern = o.map ? Pat::None : k.pat, .w = k.w * o.size, .h = k.h * o.size, .rough = rough, .metal = k.metal, .ink = k.ink, .side = o.side, .map = o.map, .bump = k.bump, .bumpScale = k.bumpScale / o.size, .sheen = k.sheen, .local = true, .env = env, .relief = o.map ? (k.pat == Pat::Scales ? 0.022 : 0) : k.relief * o.size, .real = 1});
}
}
