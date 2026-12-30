// Words of the voice. Gags hang on words, not on seconds: when the real recording arrives only <film>_words.txt changes and every gag slides to its word.
#pragma once
#include "../rk/scene.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace rk {
/** auto v = voiceWords();  reads <film>_words.txt next to the scene file: one word per line, "from to word", seconds of the film.
 *    v.at("drops")          when the word starts (third time it is said: v.at("drops", 3))
 *    v.end("drops")         when it is over
 *    v.between("closing", "drops")   seconds from one word to the other: the length of a shot, or a moment inside a shot that starts on "closing"
 *    f.captions = v.captions();      one or two words at a time, no gaps */
struct Voice {
  std::vector<Word> words;
  static std::string plain(const std::string& s) { std::string o; for (unsigned char c : s) if (std::isalnum(c) || c >= 128) o += (char)std::tolower(c); return o; }
  const Word& find(const std::string& word, int nth = 1) const {
    int n = 0; for (auto& w : words) if (plain(w.text) == plain(word) && ++n == nth) return w;
    std::string all; for (auto& w : words) all += " " + w.text; throw std::runtime_error("error: the voice does not say \"" + word + "\"" + (nth > 1 ? " " + std::to_string(nth) + " times" : "") + ". It says:" + all);
  }
  double at(const std::string& word, int nth = 1) const { return find(word, nth).from; }
  double end(const std::string& word, int nth = 1) const { return find(word, nth).to; }
  double between(const std::string& a, const std::string& b, int nthA = 1, int nthB = 1) const { return at(b, nthB) - at(a, nthA); }
  double length() const { return words.empty() ? 0 : words.back().to; }
  /** letters: a caption takes a second word while both together stay this short */
  std::vector<Word> captions(int letters = 11) const {
    std::vector<Word> out; for (size_t k = 0; k < words.size(); k++) { Word c = words[k]; const bool stops = c.text.find_first_of(".,!?;:") != std::string::npos; if (!stops && k + 1 < words.size() && c.text.size() + words[k + 1].text.size() < (size_t)letters) { c.text += " " + words[++k].text; c.to = words[k].to; } out.push_back(c); }
    for (size_t k = 0; k + 1 < out.size(); k++) out[k].to = out[k + 1].from - out[k].to > 2 ? out[k].to + 0.7 : out[k + 1].from; return out;  // a long pause: the last word goes away
  }
};
inline Voice voiceWords(const char* source = __builtin_FILE()) {
  std::string p = source; p = p.substr(0, p.rfind('.')) + "_words.txt"; std::ifstream in(p); if (!in) throw std::runtime_error("error: there is no " + p + ". Make it with: short.py words <scene.cpp> --text script.txt [--voice voice.mp3]");
  loadMouths(source); Voice v; std::string l; while (std::getline(in, l)) { if (size_t c = l.find('#'); c != std::string::npos) l = l.substr(0, c); std::stringstream s(l); Word w; if (s >> w.from >> w.to >> w.text) v.words.push_back(w); } return v;
}
}  // namespace rk
