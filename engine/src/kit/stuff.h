// Ready materials: say what a thing is made of, not how it shines. Checked once against Blender by day, at night and next to a fire.
#pragma once
#include "../rk/scene.h"
#include <vector>
namespace rk {
struct StuffOpt { double size = 1; bool wet = false; Tex map = nullptr; Side side = Side::Front; };  // size: scale of the drawing in it (2 = scales twice as big). wet: darker and glossy. map: own picture in place of the colour
/** What it is made of: stuff("gold"), stuff("carPaint", "#c0201c"), stuff("scales", "#1c8f7a", {.size = 2}), stuff("rock", "", {.wet = true}). An empty colour is the one it has in nature. */
Mat stuff(const std::string& what, const std::string& col = "", const StuffOpt& o = {});
std::vector<std::string> stuffNames();
}
