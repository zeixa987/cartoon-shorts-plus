// Passers-by, customers, people in a queue: new faces for every film. The people who matter in the story do NOT come from here, they have their fixed look in the project's tokoh/tokoh.h.
//   auto a = Actor(npc(5, 0));  Actor(npc(5, 1, "woman"));  for (auto& n : npcs(5, 7)) ...      5 = number of the film, then the number of the person in it
// The same two numbers always give the same person, so one customer stays the same through all shots. Another film number gives another crowd.
// kind: "man", "woman", "oldman", "oldwoman", "boy", "girl"; empty = mixed.
#pragma once
#include "kit/people.h"
#include <random>
namespace rk {
namespace npc_detail {
/** Card n of a deck shuffled for this film: neighbours in a queue never get the same card. */
template <class T> const T& kartu(const std::vector<T>& v, int film, int n, int jenis) { std::vector<int> i(v.size()); for (size_t k = 0; k < i.size(); k++) i[k] = int(k); std::mt19937 r(unsigned(film * 7919 + jenis * 104729 + 17)); for (size_t k = i.size(); k > 1; k--) std::swap(i[k - 1], i[r() % k]); return v[size_t(i[size_t(n) % i.size()])]; }
}
inline std::string npc(int film, int n, std::string kind = "") {
  using npc_detail::kartu; using S = std::string; using L = std::vector<S>;
  const bool campur = kind.empty(); if (campur) kind = kartu(L{"man", "woman", "man", "girl", "woman", "oldman", "woman", "man", "boy", "oldwoman", "man"}, film, n, 1);
  const bool lk = kind == "man" || kind == "oldman" || kind == "boy", tua = kind.rfind("old", 0) == 0, anak = kind == "boy" || kind == "girl"; const int J = (lk ? 100 : 200) + (tua ? 20 : anak ? 40 : 0);
  const int w = campur ? n : n + (kind == "man" ? 0 : kind == "woman" ? 3 : kind == "girl" ? 5 : kind == "oldman" ? 7 : kind == "boy" ? 9 : 11);   // so that man 1, woman 1 and girl 1 do not wear the same colour
  Outfit o; auto p = [&](const L& v, int j) { return kartu(v, film, n, J + j); };
  // no yellow, so that a main character in yellow stays alone in it
  const L cerah = {"#c8402c", "#2f7a48", "#4f86b8", "#8f5fb0", "#d8643a", "#1f8a8a", "#e06a92", "#6fae7a", "#33466e", "#a82850", "#e8e2d2", "#8a5a34", "#7a8a3a"}, kedua = {"#fff0d8", "#f2efe4", "#2b2f3c", "#f0c04a", "#8fc4d8", "#c8402c", "#f4a8b8"}, celana = {"#2b2f3c", "#33466e", "#5a4634", "#4a4438", "#3b5a4a", "#6a3a44", "#5b6470", "#7a6a4a"};
  o.topColor = kartu(cerah, film, w, 2); o.topColor2 = kartu(kedua, film, w, 3); if (o.topColor2 == o.topColor || (o.topColor == "#e8e2d2" && (o.topColor2 == "#fff0d8" || o.topColor2 == "#f2efe4"))) o.topColor2 = "#2b2f3c"; o.pantsColor = kartu(celana, film, w, 4); o.sleeves = p({"short", "long", "short"}, 5);
  o.hairColor = tua ? p({"#d8d4cc", "#8d8a88", "#b8b2ac", "#6a6668"}, 6) : p({"#1f1c22", "#4a2a1c", "#2b2226", "#6a3a22", "#17161c", "#8a4a24", "#3a2622"}, 6);
  if (lk && !anak) { o.face = tua ? "old" : p({"plain", "small", "wide", "small freckles", "big", "close"}, 7); o.hair = tua ? p({"tufts", "short", "sidePart"}, 8) : p({"short", "sidePart", "quiff", "curls", "curtain", "spiky", "afro", "spikes"}, 8); o.hat = tua ? p({"peci", "none", "straw", "bucket", "none"}, 9) : p({"none", "cap", "none", "beanie", "none", "bucket", "none", "peci", "none"}, 9); if (o.hat != "none") o.hair = "short"; o.hatColor = o.hat == "straw" ? S("#d8b878") : o.hat == "peci" ? S() : kartu(cerah, film, n + 5, 10); o.beard = p({"none", "moustache", "none", "goatee", "none"}, 11); o.top = p({"tee", "shirt", "stripes", "batik", "jacket", "sweater", "shirt", "cardigan"}, 12); o.pants = p(tua ? L{"long", "longSkirt", "long"} : L{"long", "long", "short"}, 13); o.build = p({"normal", "stout", "slim", "tall", "normal", "stout"}, 14); }
  else if (!lk && !anak) { o.face = tua ? "old lashes" : p({"lashes blush", "lashes", "big lashes", "lashes freckles", "big lashes blush"}, 7); o.hair = tua ? p({"bun", "bob", "curls"}, 8) : p({"bob", "long", "ponytail", "bun", "curls", "fringe", "afro"}, 8); o.hat = tua ? S("none") : p({"none", "none", "bucket", "none", "straw", "none"}, 9); if (o.hat != "none") o.hair = p({"long", "bob"}, 8); o.hatColor = o.hat == "straw" ? S("#d8b878") : kartu(cerah, film, n + 5, 10); o.top = p({"dress", "sweater", "batik", "cardigan", "shirt", "stripes", "tee", "jacket"}, 12); o.pants = o.top == "dress" ? S("plain") : p({"longSkirt", "long", "longSkirt"}, 13); o.build = p({"normal", "slim", "stout", "normal", "tall"}, 14); }
  else { o.face = p({"big blush", "big freckles", "wide blush", "small blush", "big"}, 7); o.build = "child"; o.hair = lk ? p({"spiky", "short", "curtain", "curls", "spikes"}, 8) : p({"pigtails", "bob", "ponytail", "curls", "long"}, 8); o.hat = lk ? p({"none", "cap", "none", "none"}, 9) : S("none"); if (o.hat != "none") o.hair = "short"; o.hatColor = kartu(cerah, film, n + 5, 10); o.top = lk ? p({"tee", "stripes", "shirt"}, 12) : p({"dress", "tee", "stripes", "dress"}, 12); o.pants = o.top == "dress" ? S("plain") : S(lk ? "short" : "longSkirt"); }
  o.glasses = anak ? S("none") : p({"none", "none", "round", "none", "none", "none"}, 15); o.height = anak ? 1.0 : kartu(std::vector<double>{1.0, 0.95, 1.05, 0.98, 1.03}, film, n, 16);
  const S nama = "npc_" + std::to_string(film) + "_" + std::to_string(n) + (campur ? "_x" : "_") + kind; dress(nama, o); return nama; }
/** The first `count` people of this film, mixed. */
inline std::vector<std::string> npcs(int film, int count, int from = 0) { std::vector<std::string> v; for (int i = 0; i < count; i++) v.push_back(npc(film, from + i)); return v; }
}
