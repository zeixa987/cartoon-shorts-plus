// What goes through what: figures (flat cards, only where something is drawn) against solid things, and moving things against everything else.
#include "touch.h"
#include <array>
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

namespace rk {
namespace {
struct Tri { vec3 a, b, c; };
struct BoxOf { vec3 lo{1e30, 1e30, 1e30}, hi{-1e30, -1e30, -1e30}; void put(vec3 p) { for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); } } bool meets(const BoxOf& o) const { for (int k = 0; k < 3; k++) if (lo[k] > o.hi[k] || hi[k] < o.lo[k]) return false; return true; } double span() const { return length(hi - lo); } };
struct Item { Node* n; Node* actor; std::vector<Node*> path; };   // actor: the figure it belongs to, path: from the root down to it
bool isCard(const Node* n) { return n->geo && n->mat && n->mat->special == 1 && n->order == 4; }
bool isSolid(const Node* n) { return n->geo && n->mat && !n->geo->i.empty() && n->mat->special == 0 && n->mat->s.blend == Blend::Opaque && n->mat->s.opacity >= 1 && n->mat->s.offset >= 0 && n->mat->s.colorWrite; }
bool holdsCard(const Node* n) { if (isCard(n)) return true; for (auto& k : n->kids) if (holdsCard(k.get())) return true; return false; }
void walk(Node* n, Node* actor, std::vector<Node*>& path, std::vector<Item>& out) {
  if (!n->visible) return; path.push_back(n); if (!actor && !n->name.empty() && n->dynamic && holdsCard(n)) actor = n;
  if (n->geo && (isCard(n) || isSolid(n))) out.push_back({n, actor, path}); for (auto& k : n->kids) walk(k.get(), actor, path, out); path.pop_back(); }
const std::array<vec3, 2>& boundsOf(const Geometry* g) { static std::map<const Geometry*, std::pair<size_t, std::array<vec3, 2>>> known; auto& q = known[g]; if (q.first != g->v.size()) { BoxOf b; for (auto& v : g->v) b.put({v.p[0], v.p[1], v.p[2]}); q = {g->v.size(), {b.lo, b.hi}}; } return q.second; }
BoxOf worldBox(const Geometry* g, const mat4& M) { const auto& b = boundsOf(g); BoxOf r; for (int k = 0; k < 8; k++) r.put(M.point({b[k & 1].x, b[k >> 1 & 1].y, b[k >> 2 & 1].z})); return r; }
template <class F> void placesOf(const Node* n, F f) { if (n->inst.empty()) f(n->world); else for (auto& q : n->inst) f(n->world * q); }
template <class F> void trianglesOf(const Node* n, const BoxOf& in, F f) {
  placesOf(n, [&](const mat4& M) { if (!worldBox(n->geo.get(), M).meets(in)) return; const auto& V = n->geo->v; const auto& I = n->geo->i; std::vector<vec3> p(V.size()); for (size_t k = 0; k < V.size(); k++) p[k] = M.point({V[k].p[0], V[k].p[1], V[k].p[2]});
    for (size_t k = 0; k + 2 < I.size(); k += 3) { const Tri t{p[I[k]], p[I[k + 1]], p[I[k + 2]]}; BoxOf b; b.put(t.a); b.put(t.b); b.put(t.c); if (b.meets(in)) f(t, b); } }); }

/** Where a triangle cuts the drawn part of a card: metres of cut, and its middle. */
struct Cutting { double size = 0; vec3 sum; };
void cutCard(const Tri& T, const mat4& toCard, const Node* card, double wide, double tall, double foot, Cutting& r) {
  const vec3 q[3] = {toCard.point(T.a), toCard.point(T.b), toCard.point(T.c)}; vec3 e[3]; int n = 0;
  for (int k = 0; k < 3; k++) { const vec3 a = q[k], b = q[(k + 1) % 3]; if ((a.z > 0) != (b.z > 0)) e[n++] = a + (b - a) * (a.z / (a.z - b.z)); } if (n < 2) return;
  const Canvas& C = card->mat->s.map->c; const double len = std::hypot((e[1].x - e[0].x) * wide, (e[1].y - e[0].y) * tall); const int S = std::clamp((int)std::ceil(len / 0.012), 1, 400);
  for (int k = 0; k < S; k++) { const vec3 p = e[0] + (e[1] - e[0]) * ((k + 0.5) / S); if (std::fabs(p.x) >= 0.5 || std::fabs(p.y) >= 0.5) continue; const int x = (int)((p.x + 0.5) * C.w), y = (int)((0.5 - p.y) * C.h); if (C.px[((size_t)y * C.w + x) * 4 + 3] < 140) continue;
    const vec3 w = card->world.point({p.x, p.y, 0}); if (w.y < foot + 0.07) continue; r.size += len / S; r.sum = r.sum + w * (len / S); } }

/** Do two triangles really cross (not only touch)? at = where. */
bool crosses(const Tri& A, const Tri& B, vec3& at) {
  const vec3 a[3] = {A.a, A.b, A.c}, b[3] = {B.a, B.b, B.c}; vec3 nb = cross(B.b - B.a, B.c - B.a), na = cross(A.b - A.a, A.c - A.a); const double lb = length(nb), la = length(na); if (la < 1e-10 || lb < 1e-10) return false; nb = nb * (1 / lb); na = na * (1 / la);
  double da[3], db[3], ap = 0, an = 0, bp = 0, bn = 0; for (int k = 0; k < 3; k++) { da[k] = dot(nb, a[k] - B.a); db[k] = dot(na, b[k] - A.a); ap = std::max(ap, da[k]); an = std::max(an, -da[k]); bp = std::max(bp, db[k]); bn = std::max(bn, -db[k]); }
  if (std::min(ap, an) < 1e-5 || std::min(bp, bn) < 1e-5) return false;
  auto inside = [](vec3 p, const vec3* t, vec3 n) { for (int k = 0; k < 3; k++) if (dot(cross(t[(k + 1) % 3] - t[k], p - t[k]), n) < -1e-9) return false; return true; };
  for (int k = 0; k < 3; k++) { const int j = (k + 1) % 3; if ((da[k] > 0) != (da[j] > 0)) { const vec3 p = a[k] + (a[j] - a[k]) * (da[k] / (da[k] - da[j])); if (inside(p, b, nb)) { at = p; return true; } } if ((db[k] > 0) != (db[j] > 0)) { const vec3 p = b[k] + (b[j] - b[k]) * (db[k] / (db[k] - db[j])); if (inside(p, a, na)) { at = p; return true; } } }
  return false; }

struct Case { std::string shot, kind, who, what; vec3 at; double from = 1e9, to = -1e9, worst = 0, worstAt = 0, least = 1e9; int seen = 0; double px = -1, py = -1; bool shown = false; };
std::string paint(const Node* n) { std::string s = n->name.empty() ? "" : n->name + "_"; for (char& c : s) if (c == ' ') c = '_'; return s + toHex(n->mat->col); }
std::string nameOf(const std::vector<Node*>& path, const Node* own) { for (size_t k = path.size(); k-- > 0;) if (!path[k]->name.empty()) { std::string s = path[k]->name; for (char& c : s) if (c == ' ') c = '_'; return s; } return toHex(own->mat->col); }
}  // namespace

int touchReport(Film& f, double step) {
  std::map<World*, std::vector<std::pair<double, std::string>>> when; for (double t = f.from; t < f.to - 1e-6; t += step) { std::string shot = "film"; for (auto& c : f.cuts) if (t >= c.from - 1e-6 && t < c.to - 1e-6) shot = c.name; when[f.pick ? f.pick(t) : f.world.get()].push_back({t, shot}); }
  for (auto& [w, times] : when) {
    auto show = [&](double t) { w->update(f.clock ? f.clock(t) : t); };
    std::map<Node*, mat4> first; std::set<Node*> moves; std::function<void(Node*)> watch = [&](Node* n) { const mat4 m = n->matrix(); auto it = first.find(n); if (it == first.end()) first[n] = m; else if (!moves.count(n)) for (int k = 0; k < 16; k++) if (std::fabs(it->second.m[k] - m.m[k]) > 1e-4) { moves.insert(n); break; } for (auto& k : n->kids) watch(k.get()); };
    for (auto& q : times) { show(q.first); watch(w->root.get()); }
    std::map<std::pair<Node*, Node*>, Case> found; std::set<std::pair<Node*, Node*>> now;
    auto note = [&](Node* a, Node* b, const std::string& shot, const char* kind, const std::string& who, const std::string& what, double size, vec3 at, double t) {
      Case& c = found[{a, b}]; c.seen++; c.least = std::min(c.least, size); c.from = std::min(c.from, t); c.to = std::max(c.to, t); if (size > c.worst) { c.worst = size; c.worstAt = t; c.at = at; c.shot = shot; c.kind = kind; c.who = who; c.what = what; const vec3 v = w->cam.view().point(at); const double q = 1 / (std::max(0.01, -v.z) * std::tan(rad(w->cam.fov) / 2)); const vec3 p{v.x * q * 16 / 9, v.y * q, 0}; c.shown = v.z < 0 && std::fabs(p.x) < 1 && std::fabs(p.y) < 1; c.px = 50 + 50 * p.x; c.py = 50 - 50 * p.y; } };
    for (auto& [t, shot] : times) {
      crossedArms.clear(); handsAt.clear(); show(t); for (auto& c : crossedArms) note(c.who, nullptr, shot, c.kind, c.who->name, c.kind, c.size, c.at, t); std::vector<Item> all; std::vector<Node*> path; walk(w->root.get(), nullptr, path, all);
      for (auto& c : all) if (isCard(c.n) && c.n->mat->s.map) {   // people against solid things
        const mat4 M = c.n->world, I = inverse(M); const double wide = length(M.point({1, 0, 0}) - M.point({})), tall = length(M.point({0, 1, 0}) - M.point({})); const BoxOf B = [&] { BoxOf b; for (double x : {-0.5, 0.5}) for (double y : {-0.5, 0.5}) b.put(M.point({x, y, 0})); return b; }(); const double foot = c.actor ? c.actor->world.point({}).y : B.lo.y;
        for (auto& s : all) { if (!isSolid(s.n) || (c.actor && s.actor == c.actor)) continue; Cutting r; trianglesOf(s.n, B, [&](const Tri& q, const BoxOf&) { cutCard(q, I, c.n, wide, tall, foot, r); }); if (r.size > 0.05) note(c.n, s.n, shot, "person", c.actor ? c.actor->name : "figure", paint(s.n), r.size, r.sum * (1 / r.size), t); } }
      std::map<Node*, std::vector<const Item*>> groups; for (auto& s : all) if (isSolid(s.n) && !s.actor && s.n->inst.empty()) for (Node* p : s.path) if (moves.count(p)) { groups[p].push_back(&s); break; }
      std::map<Node*, std::string> inHand;   // moving things with a hand on them now, and whose
      {   // things in a hand: is the hand on the handle? Measured in the picture, because hands are drawn on the card of the figure
        const mat4 V = w->cam.view(); const double T = std::tan(rad(w->cam.fov) / 2); auto flat = [&](vec3 p) { const vec3 v = V.point(p); const double q = 1 / (std::max(0.05, -v.z) * T); return vec3{v.x * q, v.y * q, -v.z}; };
        std::function<void(Node*, bool)> look = [&](Node* n, bool going) { if (!n->visible) return; going = going || moves.count(n); if (n->handle.on && going) { const vec3 a = flat(n->world.point(n->handle.a)), b = flat(n->world.point(n->handle.b)); if (a.z > 0.05 && std::fabs(a.x) < 0.7 && std::fabs(a.y) < 1.1) { double best = 9; const HandAt* near = nullptr; for (auto& h : handsAt) { const vec3 q = flat(h.at); const vec2 d{b.x - a.x, b.y - a.y}, e{q.x - a.x, q.y - a.y}; const double k = clamp((d.x * e.x + d.y * e.y) / std::max(1e-9, d.x * d.x + d.y * d.y), 0, 1), far = std::hypot(e.x - d.x * k, e.y - d.y * k) * a.z * T; if (far < best) { best = far; near = &h; } }
              if (best > 0.05) note(n, n, shot, "grip", near && best < 1 ? near->who->name : "nobody", n->name.empty() ? "thing" : n->name, std::min(best, 1.0), n->world.point(n->handle.a), t); } } for (auto& k : n->kids) look(k.get(), going); }; look(w->root.get(), false);
        for (auto& [root, parts] : groups) { BoxOf B; for (auto* s : parts) { const BoxOf b = worldBox(s->n->geo.get(), s->n->world); B.put(b.lo); B.put(b.hi); } if (B.span() > 2 || B.span() < 0.03) continue; vec3 lo{9, 9, 0}, hi{-9, -9, 0}; for (int k = 0; k < 8; k++) { const vec3 q = flat({k & 1 ? B.lo.x : B.hi.x, k & 2 ? B.lo.y : B.hi.y, k & 4 ? B.lo.z : B.hi.z}); lo.x = std::min(lo.x, q.x); lo.y = std::min(lo.y, q.y); hi.x = std::max(hi.x, q.x); hi.y = std::max(hi.y, q.y); }
          for (auto& h : handsAt) { const vec3 q = flat(h.at); const double m = 0.05 / (q.z * T); if (h.grip && q.x > lo.x - m && q.x < hi.x + m && q.y > lo.y - m && q.y < hi.y + m && length(B.lo * 0.5 + B.hi * 0.5 - h.at) < 1.2) { note(root, root + 1, shot, "held", h.who->name, nameOf({root}, parts[0]->n), 1 + std::fmod(t * 0.618 * 7, 1.0), h.at, t); inHand[root] = h.who->name; break; } } } }
      for (auto& [root, parts] : groups) {   // moving things against everything that does not move with them
        BoxOf B; size_t many = 0; for (auto* s : parts) { const BoxOf b = worldBox(s->n->geo.get(), s->n->world); B.put(b.lo); B.put(b.hi); many += s->n->geo->i.size() / 3; } if (B.span() > 60 || B.span() < 0.05 || many > 150000) continue; const double cell = std::max(0.05, B.span() / 40);
        std::vector<std::pair<Tri, BoxOf>> mine; std::map<std::array<int, 3>, std::vector<int>> grid; auto cells = [&](const BoxOf& b, auto g) { int lo[3], hi[3]; for (int k = 0; k < 3; k++) { lo[k] = (int)std::floor((std::max(b.lo[k], B.lo[k]) - B.lo[k]) / cell); hi[k] = (int)std::floor((std::min(b.hi[k], B.hi[k]) - B.lo[k]) / cell); } for (int x = lo[0]; x <= hi[0]; x++) for (int y = lo[1]; y <= hi[1]; y++) for (int z = lo[2]; z <= hi[2]; z++) g(std::array<int, 3>{x, y, z}); }; bool made = false;
        for (auto& s : all) { if (!isSolid(s.n) || std::find(s.path.begin(), s.path.end(), root) != s.path.end() || s.actor) continue; bool other = false; for (Node* p : s.path) if (moves.count(p)) { other = p < root && groups.count(p); break; } if (other) continue;   // two moving things: once is enough
          bool near = false; placesOf(s.n, [&](const mat4& M) { near = near || worldBox(s.n->geo.get(), M).meets(B); }); if (!near) continue;
          if (!made) { made = true; for (auto* q : parts) trianglesOf(q->n, B, [&](const Tri& a, const BoxOf& b) { mine.push_back({a, b}); cells(b, [&](std::array<int, 3> k) { grid[k].push_back((int)mine.size() - 1); }); }); }
          double deep = 0; vec3 at; trianglesOf(s.n, B, [&](const Tri& q, const BoxOf& b) { vec3 n = cross(q.b - q.a, q.c - q.a); const double ln = length(n); if (ln < 1e-10) return; n = n * (1 / ln); double sunk = -1;   // sunk: how far the moving thing reaches through this triangle's plane, the shorter side
            cells(b, [&](std::array<int, 3> k) { auto it = grid.find(k); if (it == grid.end()) return; for (int m : it->second) if (mine[m].second.meets(b)) { vec3 p; if (sunk >= 0 && sunk <= deep) return; if (!crosses(mine[m].first, q, p)) continue; if (sunk < 0) { double front = 0, back = 0; const size_t hop = std::max<size_t>(1, mine.size() / 1500); for (size_t k = 0; k < mine.size(); k += hop) for (const vec3& v : {mine[k].first.a, mine[k].first.b, mine[k].first.c}) { const double d = dot(n, v - q.a); front = std::max(front, d); back = std::max(back, -d); } sunk = std::min(front, back); } if (sunk > deep) { deep = sunk; at = p; } return; } }); }); if (deep > 0.03) note(root, s.n, shot, "thing", nameOf({root}, parts[0]->n), paint(s.n), deep, at, t);
          if (deep > 0.05 && inHand.count(root) && !(parts[0]->path.size() > 2 && s.path.size() > 1 && parts[0]->path[1] != root && parts[0]->path[1] == s.path[1])) {   // a lid and its own box belong together   // a thing in a hand that something big cuts through: how wide is the cut one sees
            BoxOf big; placesOf(s.n, [&](const mat4& M) { const BoxOf b = worldBox(s.n->geo.get(), M); big.put(b.lo); big.put(b.hi); }); BoxOf cut; int hits = 0;
            if (big.span() > 0.6) trianglesOf(s.n, B, [&](const Tri& q, const BoxOf& b) { vec3 n = cross(q.b - q.a, q.c - q.a); const double ln = length(n); if (ln < 1e-10) return; n = n * (1 / ln); double front = 0, back = 0; for (int k = 0; k < 8; k++) { const double d = dot(n, vec3{k & 1 ? B.lo.x : B.hi.x, k & 2 ? B.lo.y : B.hi.y, k & 4 ? B.lo.z : B.hi.z} - q.a); front = std::max(front, d); back = std::max(back, -d); } if (std::min(front, back) < 0.05) return; std::set<int> done; cells(b, [&](std::array<int, 3> k) { auto it = grid.find(k); if (it != grid.end()) for (int m : it->second) { vec3 p; if (mine[m].second.meets(b) && done.insert(m).second && crosses(mine[m].first, q, p)) { cut.put(p); hits++; } } }); });
            if (hits > 1 && cut.span() > std::max(0.08, 0.3 * B.span())) note(root, s.n + 1, shot, "carry", inHand[root], nameOf({root}, parts[0]->n) + ">" + paint(s.n), cut.span(), (cut.lo + cut.hi) * 0.5, t); } } }
    }
    for (auto& [k, c] : found) { const bool always = c.seen == (int)times.size(); if (c.kind == "thing" && always && c.least > 0.5 * c.worst) continue;   // built into each other: wheels in the road
      printf("%s %s %s %s %.3f %.3f %.3f %.3f %.2f %.2f %.2f %.0f %.0f %d %d\n", c.shot.c_str(), c.kind.c_str(), c.who.c_str(), c.what.c_str(), c.from, c.to, c.worstAt, c.worst, c.at.x, c.at.y, c.at.z, c.px, c.py, c.shown, always); } }
  return 0;
}

/** Surfaces without any texture that fill much of the picture. A small depth picture is drawn on the processor, so what is hidden behind something else does not count. Prints: colour, share of the picture in percent, middle of it (percent from the left, from the top), metres away. Many small copies (grass, tiles) are a texture of their own and are left out. */
int bareReport(World& w, double t, double aspect) {
  w.update(t); w.update(t); const int W = aspect > 1 ? 192 : 108, H = std::max(8, int(W / aspect)); std::vector<float> z(W * H, 1e9f); std::vector<int> id(W * H, -1); std::vector<Material*> mats; std::map<Material*, int> of;
  const mat4 V = w.cam.view(); const double f = 1 / std::tan(rad(w.cam.fov) / 2);
  auto plainOne = [](const Material* m) { const Surf& s = m->s; return !m->special && (s.pattern == Pat::None || s.pattern == Pat::Paint) && !s.map && s.grime < 0.3 && s.bump <= 0 && s.emit <= 0 && s.metal < 0.5 && s.env < 0.1 && s.opacity > 0.99 && !s.unlit && s.sheen.empty(); };
  struct P { double x, y, z; };   // z = metres in front of the lens
  auto flat = [&](P a, P b, P c, int k) { auto sx = [&](P& q) { q.x = (0.5 + 0.5 * q.x * f / aspect / q.z) * W; q.y = (0.5 - 0.5 * q.y * f / q.z) * H; }; sx(a); sx(b); sx(c); const double area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); if (std::fabs(area) < 1e-9) return;
    const int x0 = std::max(0.0, std::floor(std::min({a.x, b.x, c.x}))), x1 = std::min<double>(W - 1, std::max({a.x, b.x, c.x})), y0 = std::max(0.0, std::floor(std::min({a.y, b.y, c.y}))), y1 = std::min<double>(H - 1, std::max({a.y, b.y, c.y}));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const double X = x + 0.5, Y = y + 0.5, u = ((b.x - X) * (c.y - Y) - (b.y - Y) * (c.x - X)) / area, v = ((c.x - X) * (a.y - Y) - (c.y - Y) * (a.x - X)) / area, q = 1 - u - v; if (u < 0 || v < 0 || q < 0) continue; const float d = 1 / (u / a.z + v / b.z + q / c.z); if (d < z[y * W + x]) { z[y * W + x] = d; id[y * W + x] = k; } } };
  std::function<void(Node*)> walk2 = [&](Node* n) { if (!n->visible) return; const Material* m = n->mat.get();
    if (n->geo && m && !n->geo->i.empty() && m->s.colorWrite && !m->s.unlit && m->special != 2 && m->special != 3 && (m->s.blend == Blend::Opaque || m->s.blend == Blend::Card) && m->s.opacity > 0.9) {
      int k = -1; if (n->inst.empty() && plainOne(m)) { auto [it, fresh] = of.try_emplace(n->mat.get(), (int)mats.size()); if (fresh) mats.push_back(n->mat.get()); k = it->second; }
      auto one = [&](const mat4& M) { const mat4 A = V * M; std::vector<P> v(n->geo->v.size()); auto big = [&](size_t i) { auto p = [&](int j) { auto& q = n->geo->v[n->geo->i[i + j]]; return n->world.point({q.p[0], q.p[1], q.p[2]}); }; const vec3 a = p(0); return length(cross(p(1) - a, p(2) - a)) > 0.03 ? k : -1; }; for (size_t i = 0; i < v.size(); i++) { auto& q = n->geo->v[i]; const vec3 c = A.point({q.p[0], q.p[1], q.p[2]}); v[i] = {c.x, c.y, -c.z}; }
        for (size_t i = 0; i + 2 < n->geo->i.size(); i += 3) { P q[3] = {v[n->geo->i[i]], v[n->geo->i[i + 1]], v[n->geo->i[i + 2]]}, o[4]; int c = 0; const double near = 0.08; if (q[0].z > near && q[1].z > near && q[2].z > near) { flat(q[0], q[1], q[2], k < 0 ? k : big(i)); continue; } for (int j = 0; j < 3; j++) { const P &a = q[j], &b = q[(j + 1) % 3]; if (a.z > near) o[c++] = a; if ((a.z > near) != (b.z > near)) { const double u = (near - a.z) / (b.z - a.z); o[c++] = {a.x + u * (b.x - a.x), a.y + u * (b.y - a.y), near}; } } if (c >= 3) flat(o[0], o[1], o[2], k); if (c == 4) flat(o[0], o[2], o[3], k); } };
      if (n->inst.empty()) one(n->world); else for (auto& i : n->inst) one(n->world * i); }
    for (auto& c : n->kids) walk2(c.get()); };
  walk2(w.root.get()); std::vector<double> px(mats.size()), sx(px), sy(px), sz(px); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (int k = id[y * W + x]; k >= 0) { px[k]++; sx[k] += x; sy[k] += y; sz[k] += z[y * W + x]; }
  std::map<std::string, std::array<double, 4>> by; for (size_t k = 0; k < mats.size(); k++) { auto& q = by[toHex(mats[k]->col)]; q[0] += px[k]; q[1] += sx[k]; q[2] += sy[k]; q[3] += sz[k]; }
  for (auto& [c, q] : by) if (q[0] > 0.01 * W * H) printf("%s %.1f %.0f %.0f %.1f\n", c.c_str(), 100 * q[0] / (W * H), 100 * q[1] / q[0] / W, 100 * q[2] / q[0] / H, q[3] / q[0]);
  return 0;
}

/** A thing somebody takes away from its place must not stand there again in a later shot. Compares corners, so it also finds things that are baked into a set. */
int keptReport(Film& f, double step) {
  struct Dot { vec3 p; std::string paint; }; struct Taken { std::string shot, who, what; std::vector<Dot> dots; BoxOf box; double t; };
  auto worldAt = [&](double t) { World* w = f.pick ? f.pick(t) : f.world.get(); w->update(f.clock ? f.clock(t) : t); return w; };
  auto dotsOf = [&](Node* root, std::vector<Dot>& out, BoxOf& box) { std::vector<Node*> path; std::vector<Item> l; walk(root, nullptr, path, l); size_t all = 0; for (auto& q : l) if (isSolid(q.n)) all += q.n->geo->v.size(); const size_t hop = std::max<size_t>(1, all / 90); size_t k = 0; for (auto& q : l) if (isSolid(q.n) && q.n->inst.empty()) for (auto& v : q.n->geo->v) { const vec3 p = q.n->world.point({v.p[0], v.p[1], v.p[2]}); box.put(p); if (k++ % hop == 0) out.push_back({p, toHex(q.n->mat->col)}); } };
  std::vector<std::pair<Item, std::string>> all; auto gather = [&](World* w) { all.clear(); std::vector<Node*> path; std::vector<Item> l; walk(w->root.get(), nullptr, path, l); for (auto& s : l) if (isSolid(s.n) && !s.actor) all.push_back({s, toHex(s.n->mat->col)}); };
  auto stands = [&](const Taken& q, Node* but) {   // share of its corners that stand at the old place
    const double e = std::max(0.012, std::min(0.045, 0.1 * q.box.span())); BoxOf B = q.box; B.lo = B.lo - vec3{e, e, e}; B.hi = B.hi + vec3{e, e, e}; std::vector<char> hit(q.dots.size(), 0); std::set<std::string> paints; for (auto& d : q.dots) paints.insert(d.paint);
    for (auto& [s, c] : all) { if (!paints.count(c) || (but && std::find(s.path.begin(), s.path.end(), but) != s.path.end())) continue; placesOf(s.n, [&, &c = c, &s = s](const mat4& M) { if (!worldBox(s.n->geo.get(), M).meets(B)) return; for (auto& v : s.n->geo->v) { const vec3 p = M.point({v.p[0], v.p[1], v.p[2]}); if (p.x < B.lo.x || p.y < B.lo.y || p.z < B.lo.z || p.x > B.hi.x || p.y > B.hi.y || p.z > B.hi.z) continue; for (size_t k = 0; k < hit.size(); k++) if (!hit[k] && q.dots[k].paint == c && length(q.dots[k].p - p) < e) hit[k] = 1; } }); }
    size_t n = 0; for (char h : hit) n += h; return hit.empty() ? 0.0 : double(n) / hit.size(); };
  auto inPicture = [&](World* w, const Taken& q, double& x, double& y) { const vec3 v = w->cam.view().point((q.box.lo + q.box.hi) * 0.5); const double z = 1 / (std::max(0.01, -v.z) * std::tan(rad(w->cam.fov) / 2)); x = 50 + 50 * v.x * z * 16 / 9; y = 50 - 50 * v.y * z; return v.z < 0 && x > 0 && x < 100 && y > 0 && y < 100; };
  std::vector<Taken> gone;
  for (auto& c : f.cuts) {
    const double a = c.from + 0.02, z = c.to - 0.04; if (z <= a) continue; World* w = worldAt(a);
    auto tell = [&](const Taken& q, double t, double share) { double x, y; if (inPicture(w, q, x, y)) printf("%s back %s %s %.3f %.3f %.3f %.3f %.2f %.2f %.2f %.0f %.0f 1 0\n", c.name.c_str(), q.who.c_str(), (q.what + "<" + q.shot).c_str(), c.from, c.to, t, share, (q.box.lo.x + q.box.hi.x) / 2, (q.box.lo.y + q.box.hi.y) / 2, (q.box.lo.z + q.box.hi.z) / 2, x, y); };
    // one pass through the shot: what moves, and which hands are where
    gather(w); std::vector<char> before; for (auto& q : gone) { const double k = stands(q, nullptr); before.push_back(k > 0.85); double x, y; if (k > 0.85) { for (double t : {a, z}) { worldAt(t); if (inPicture(w, q, x, y)) { tell(q, t, k); break; } } worldAt(a); } }
    handsAt.clear(); worldAt(a); const auto hands0 = handsAt; std::map<Node*, mat4> start; std::function<void(Node*)> keep = [&](Node* n) { if (!n->visible || holdsCard(n)) { if (n->visible) for (auto& k : n->kids) keep(k.get()); return; } start[n] = n->world; for (auto& k : n->kids) keep(k.get()); }; keep(w->root.get());
    std::map<Node*, Taken> rest; std::set<Node*> seen; auto touches = [&](const HandAt& h, const BoxOf& b) { vec3 d; for (int k = 0; k < 3; k++) d[k] = std::max(0.0, std::max(b.lo[k] - h.at[k], h.at[k] - b.hi[k])); return h.grip && length(d) < 0.25; };
    auto boxOf = [&](Node* n) { BoxOf b; std::function<void(Node*)> go = [&](Node* m) { if (m->geo && isSolid(m) && m->inst.empty()) { const BoxOf q = worldBox(m->geo.get(), m->world); b.put(q.lo); b.put(q.hi); } for (auto& k : m->kids) if (k->visible) go(k.get()); }; go(n); return b; };
   
    for (double t = a; t < z; t += step) { handsAt.clear(); worldAt(t); if (handsAt.empty()) continue; const auto now = handsAt;
      std::function<void(Node*)> top = [&](Node* n) { auto it = start.find(n); if (it != start.end() && n->dynamic && length(n->world.point({}) - it->second.point({})) > 0.05) { if (rest.count(n) && !rest[n].who.empty()) return; const BoxOf b = boxOf(n); if (b.lo.x > b.hi.x || b.span() < 0.1 || b.span() > 3) return; for (auto& h : now) if (touches(h, b)) { rest[n].who = h.who->name; break; } return; } for (auto& k : n->kids) if (k->visible) top(k.get()); }; top(w->root.get()); }
    worldAt(a); for (auto& [n, q] : rest) { q.shot = c.name; q.t = a; dotsOf(n, q.dots, q.box); std::vector<Node*> path; std::vector<Item> l; walk(n, nullptr, path, l); Node* first = nullptr; for (auto& i : l) if (isSolid(i.n)) { first = i.n; break; } if (first) q.what = nameOf({n}, first); for (auto& h : hands0) if (touches(h, q.box)) { q.dots.clear(); break; } }   // in a hand from the start: that is not its place
    worldAt(z); gather(w); for (size_t k = before.size(); k-- > 0;) if (!before[k] && stands(gone[k], nullptr) > 0.85) gone.erase(gone.begin() + k);   // put back in the picture
    for (auto& [n, q] : rest) { if (q.dots.size() < 8 || q.what.empty() || (n->visible && length(n->world.point({}) - start[n].point({})) < std::max(0.25, 0.5 * q.box.span()))) continue; std::erase_if(all, [&](const auto& i) { for (Node* p : i.first.path) if (!start.count(p) || (p->dynamic && length(p->world.point({}) - start[p].point({})) > 0.05)) return true; return false; });   // its twins that moved up in the row, or came later, are no mistake
      const double k = stands(q, n); double x, y; if (k > 0.85 && inPicture(w, q, x, y)) tell(q, z, k); gone.push_back(q); if (getenv("KEPT")) fprintf(stderr, "taken in %s by %s: %s\n", q.shot.c_str(), q.who.c_str(), q.what.c_str()); }
  }
  return 0;
}
}  // namespace rk
