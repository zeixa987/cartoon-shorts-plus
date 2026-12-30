// Rich things for a palace, a hall, an old house: every surface has a pattern, a grain and an edge that catches the light. Metres. Foot (or middle of the wall piece) at `at`, front along +z, turned by `turn`.
#pragma once
#include "../rk/scene.h"
namespace rk {
N wallpaper(vec3 foot, double w, double h, double turn = 0, const std::string& col = "#1f4a38", const std::string& motif = "#2f6a4e");           // embossed leaves
N marbleFloor(vec3 middle, double w, double d, double tile = 0.7, const std::string& light = "#d9d0bd", const std::string& dark = "#46635a");       // two colours of veined tiles; goes with polishedFloor()
N wainscot(vec3 foot, double w, double h = 0.95, double turn = 0, const std::string& wood = "#7a4526");                                              // wooden panels along the foot of a wall
N cornice(vec3 top, double w, double turn = 0, const std::string& stone = "#cbb892", const std::string& band = "#8f2420");                          // moulding under the ceiling, with teeth and gold flowers. top = its upper edge
N curtains(vec3 foot, double w, double h, double turn = 0, const std::string& cloth = "#a81620", const std::string& gold = "#d9a032");               // a pair in deep folds, tied, with a swag on top
N richRug(vec3 at, double w = 3.2, double d = 2.2, const std::string& col = "#9a1c22", const std::string& border = "#1f4a38", const std::string& gold = "#d8b060");
N gildedFrame(vec3 middle, double w, double h, Tex painting, double turn = 0);
N flutedColumn(vec3 at, double h = 3.8, double r = 0.24, const std::string& stone = "#cfc0a2");
struct CandlePiece { N node; vec3 light; };
CandlePiece candelabra(vec3 at, double h = 1.7);                                                                                                      // five candles; hand `light` to roomLight
}  // namespace rk
