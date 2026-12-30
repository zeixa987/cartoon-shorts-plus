// The dragon and the knight stand still, the light goes from one morning to the next: a look at every material in every light.
#include "dragon.cpp"
namespace { std::shared_ptr<World> dayShot() { return dragonScene(12); } }
RK_SCENE(day_night) { return joinShots({{"day", 12, dayShot}}); }
