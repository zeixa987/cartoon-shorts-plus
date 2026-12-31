// Finds things that go through each other. Used by `short.py touch`.
#pragma once
#include "scene.h"
#include <string>
#include <vector>
namespace rk { /** Figures whose arms lie across each other in this frame: filled by the figures themselves, read by touchReport. */ struct Crossed { Node* who; double size; vec3 at; const char* kind = "arms"; /* "arms": crossed. "face": a hand hidden behind his own head */ }; inline std::vector<Crossed> crossedArms; /** Where every hand is drawn in this frame. grip: it holds a point in the room. */ struct HandAt { Node* who; vec3 at; bool grip; }; inline std::vector<HandAt> handsAt; /** Prints one line per case: shot kind who what from to worst size x y z px py shown always. Looks every step seconds. */ int touchReport(Film& f, double step); int keptReport(Film& f, double step = 0.2); int bareReport(World& w, double t, double aspect); }
