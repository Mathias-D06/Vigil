// Displays that touch and show the same world share it: one creature for all of them, light and wind that carry on next door.
#pragma once
#include "eye.hpp"

struct Shown { Eye* e; Tile at; bool on; };
inline bool touching(const Tile& a, const Tile& b, float slack) { // side by side or one above the other, with some edge in common
    float w = std::min(a.r, b.r) - std::max(a.l, b.l), h = std::min(a.b, b.b) - std::max(a.t, b.t); return (h >= 64 && w >= -slack && w <= slack) || (w >= 64 && h >= -slack && h <= slack);
}
inline bool sameWorld(const Eye& a, const Eye& b) { return a.bg == b.bg && a.comp == b.comp && (a.comp > 0 || a.bg == 3 || a.bg == 5 || a.bg == 6); }
inline Peer into(const Tile& from, const Tile& to, Eye* e) { return {e, (from.cx() - to.cx()) / to.u, (to.cy() - from.cy()) / to.u, from.u / to.u}; }

// ---- two galaxies drift together, collide and live on as one for a while. Then it all starts again
struct Stage { float sep = 1, turn = 0, each = 1, both = 0, flash = -1; };
constexpr double GAL_DRIFT = 600, GAL_SPIRAL = 780, GAL_HIT = 796, GAL_SPLIT = 1400, GAL_END = 1445;
inline Stage galaxies(double t) {
    Stage s; auto smooth = [](double a, double b, double x) { double k = std::clamp((x - a) / (b - a), 0., 1.); return (float)(k * k * (3 - 2 * k)); };
    if (t < GAL_DRIFT) return s;
    if (t < GAL_SPIRAL) { float u = float((t - GAL_DRIFT) / (GAL_SPIRAL - GAL_DRIFT)); s.sep = 1 - .78f * u * u * (1.5f - .5f * u); s.turn = .5f * u * u * u; return s; }
    if (t < GAL_HIT) { float u = float((t - GAL_SPIRAL) / (GAL_HIT - GAL_SPIRAL)); s.sep = .22f * (1 - u) * (1 + .6f * u); s.turn = .5f + .1333f * u + 5.4f * u * u; } // faster and faster round each other
    else if (t < GAL_SPLIT) { s.sep = 0; s.turn = 6.0333f; }
    else { s.sep = smooth(GAL_SPLIT, GAL_END, t); }
    s.both = smooth(GAL_HIT - 1.5, GAL_HIT + 2.5, t) - smooth(GAL_SPLIT, GAL_SPLIT + 9, t); s.each = 1 - s.both; if (t >= GAL_HIT - .2 && t < GAL_HIT + 7) s.flash = float(t - GAL_HIT + .2); return s;
}

struct LinkScratch {
    struct Group { size_t ids[4]; size_t n = 0; };
    struct Move { Eye *to, *from; Tile at; };
    std::vector<Eye*> was, fresh, leads; std::vector<int> g; std::vector<Group> sets; std::vector<Move> moves; std::vector<Eye> olds;
};
inline LinkScratch& linkScratch() { static thread_local LinkScratch s; return s; }

inline void linkGalaxies(std::vector<Shown>& all) { // where each galaxy is, in the units of every display that may see it
    auto& sc = linkScratch();
    for (auto& s : sc.sets) {
        if (s.n < 2 || all[s.ids[0]].e->bg != 5) continue;
        Stage st = galaxies(sc.leads[s.ids[0]]->lk.clock); float gx = 0, gy = 0, l = 1e9f, t = 1e9f, r = -1e9f, b = -1e9f, refU = 0;
        for (size_t k = 0; k < s.n; k++) { const Tile& a = all[s.ids[k]].at; gx += a.cx() / s.n; gy += a.cy() / s.n; l = std::min(l, a.l); t = std::min(t, a.t); r = std::max(r, a.r); b = std::max(b, a.b); refU = std::max(refU, a.u); }
        if (s.n == 2) { const Tile &a = all[s.ids[0]].at, &c = all[s.ids[1]].at; gx = (std::max(a.l, c.l) + std::min(a.r, c.r)) / 2; gy = (std::max(a.t, c.t) + std::min(a.b, c.b)) / 2; } // the middle of the edge they share
        float dn = std::max(1.f, .84f * std::max(r - l, b - t) / 2 / std::max(1.f, refU) / 1.62f); // same star grid across differently sized displays
        for (size_t kv = 0; kv < s.n; kv++) {
            size_t v = s.ids[kv]; const Tile& me = all[v].at; Link& o = all[v].e->lk; std::memset(o.gal, 0, sizeof o.gal); std::memset(o.galB, 0, sizeof o.galB); int k = 0; float c = std::cos(st.turn), q = std::sin(st.turn);
            for (size_t ki = 0; ki < s.n; ki++) { size_t i = s.ids[ki]; const Tile& a = all[i].at; bool tall = a.ey() > a.ex(); float hx = a.cx() - .05f * a.ex() * a.u - gx, hy = a.cy() - .02f * a.u - gy, x = gx + (hx * c - hy * q) * st.sep, y = gy + (hx * q + hy * c) * st.sep;
                const float A[4] = {(x - me.cx()) / me.u, (me.cy() - y) / me.u, std::min(std::max(a.ex(), a.ey()) * .94f, tall ? 1.50f : 1.62f) * a.u / me.u, st.each}, B[4] = {tall ? -1.15f : -.34f, tall ? 1.55f : 1.95f, 1, i * 2.1f}; std::memcpy(o.gal[k], A, sizeof A); std::memcpy(o.galB[k++], B, sizeof B); }
            bool tall = b - t > r - l; float size = .84f * std::max(r - l, b - t) / 2; const float A[4] = {(gx - me.cx()) / me.u, (me.cy() - gy) / me.u, size / me.u, st.both}, B[4] = {tall ? -1.15f : -.34f, tall ? 1.55f : 1.95f, dn, 0}, F[4] = {A[0], A[1], st.flash, A[2]};
            std::memcpy(o.gal[4], A, sizeof A); std::memcpy(o.galB[4], B, sizeof B); std::memcpy(o.flash, F, sizeof F);
        }
    }
}

inline void linkTopology(std::vector<Shown>& all, float slack) { // groups and hand-over, before displays update
    const size_t n = all.size(); auto& sc = linkScratch();
    sc.was.resize(n); sc.g.assign(n, -1); sc.sets.clear(); sc.moves.clear(); sc.fresh.clear(); sc.leads.assign(n, nullptr); sc.olds.clear();
    for (size_t i = 0; i < n; i++) sc.was[i] = all[i].e->lk.lead;
    for (size_t i = 0; i < n; i++) { if (sc.g[i] >= 0) continue; sc.g[i] = (int)sc.sets.size(); sc.sets.push_back({{i}, 1}); auto& s = sc.sets.back();
        if (all[i].on) for (size_t k = 0; k < s.n; k++) for (size_t j = 0; j < n && s.n < 4; j++) if (sc.g[j] < 0 && all[j].on && sameWorld(*all[s.ids[k]].e, *all[j].e) && touching(all[s.ids[k]].at, all[j].at, slack)) { sc.g[j] = sc.g[i]; s.ids[s.n++] = j; } // shortcut: four displays share a world, which is what the shader has room for
        std::sort(s.ids, s.ids + s.n); }
    for (auto& s : sc.sets) {
        Eye* lead = nullptr; if (s.n > 1) { lead = all[s.ids[0]].e; for (size_t k = 0; k < s.n; k++) { size_t i = s.ids[k]; if (sc.was[i] == all[i].e) { lead = all[i].e; break; } } } // whoever has the creature keeps it
        for (size_t k = 0; k < s.n; k++) sc.leads[s.ids[k]] = lead;
        auto in = [&](Eye* e) { for (size_t k = 0; k < s.n; k++) if (all[s.ids[k]].e == e) return true; return false; };
        if (lead) { if (lead->lk.lead != lead) for (size_t k = 0; k < s.n; k++) { size_t i = s.ids[k]; if (sc.was[i] && !in(sc.was[i])) { size_t l = 0; while (all[l].e != lead) l++; sc.moves.push_back({lead, sc.was[i], all[l].at}); break; } } continue; }
        Shown& a = all[s.ids[0]]; Eye* p = sc.was[s.ids[0]]; if (!p || p == a.e) continue;
        Peer m = into(p->lk.at, a.at, a.e); float x = p->spine[0].x * m.k + m.x, y = p->spine[0].y * m.k + m.y; // on its own again: it keeps the creature that is standing on it
        if (a.on && a.e->comp == p->initComp && a.e->comp > 0 && std::fabs(x) < a.at.ex() && std::fabs(y) < a.at.ey()) sc.moves.push_back({a.e, p, a.at}); else sc.fresh.push_back(a.e);
    }
    sc.olds.reserve(sc.moves.size()); for (auto& m : sc.moves) sc.olds.push_back(*m.from);
    for (size_t i = 0; i < sc.moves.size(); i++) sc.moves[i].to->adopt(sc.olds[i], into(sc.olds[i].lk.at, sc.moves[i].at, nullptr));
    for (Eye* e : sc.fresh) e->initComp = -1;
    for (size_t i = 0; i < n; i++) {
        Link& l = all[i].e->lk; if (!sc.leads[i]) l.clock = 0; l.lead = sc.leads[i]; l.at = all[i].at; l.idx = (int)i; l.peers.clear(); l.rects.clear(); if (!l.lead) { l.gust = -1; continue; }
        auto& s = sc.sets[sc.g[i]];
        for (size_t k = 0; k < s.n; k++) {
            size_t j = s.ids[k]; const Tile& o = all[j].at; Peer p = into(l.at, o, all[j].e), b = into(o, l.at, nullptr); if (j != i) l.peers.push_back(p); if (all[j].e == l.lead) l.up = p;
            l.rects.push_back({b.x - o.ex() * b.k, b.y - o.ey() * b.k, b.x + o.ex() * b.k, b.y + o.ey() * b.k});
        }
    }
}

inline void link(std::vector<Shown>& all, float slack) { linkTopology(all, slack); linkGalaxies(all); }
