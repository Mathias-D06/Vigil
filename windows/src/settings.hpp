// Settings: same names and defaults as every other version of Vigil. Tables come from the shared engine.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

struct Settings {
    const json *T = nullptr, *lim = nullptr; json user = json::object(); json app = json::object();
    int autoLevel = 3; std::array<std::array<float, 9>, 7> col{}; json look;

    static float num(const json& j) { return j.is_number() ? j.get<float>() : j.is_boolean() ? (j.get<bool>() ? 1.f : 0.f) : 0.f; }
    const json& raw(const std::string& k) const {
        static const json none; auto a = user.find(k); if (a != user.end() && !a->is_null()) return *a;
        auto& d = (*T)["def"]; auto b = d.find(k); return b == d.end() ? none : *b;
    }
    bool has(const std::string& k) const { return (*T)["def"].contains(k); }
    float f(const std::string& k) const { // held to the slider's own range, so an odd file or code can't break anything
        float v = num(raw(k)); auto l = lim->find(k); return l == lim->end() ? v : std::clamp(std::isfinite(v) ? v : 0.f, num((*l)[0]), num((*l)[1])); }
    int i(const std::string& k) const { return (int)std::lround(f(k)); }
    bool on(const std::string& k) const { return f(k) > .5f; }
    std::string s(const std::string& k) const { auto& r = raw(k); return r.is_string() ? r.get<std::string>() : std::string(); }
    float r(const std::string& k) const { if (look.is_object() && look.contains(k)) return num(look[k]); return f(k); }        // a ready-made look comes first
    int level() const { int g = i("gfx"); return g == 0 ? autoLevel : g; }
    float q(const std::string& k) const { int l = level(); return l < 1 || l > 4 ? f(k) : num((*T)["levels"][l][k]); }          // a quality preset comes first
    std::string key(int form) const { return (*T)["keys"][form].get<std::string>(); }
    int appi(const char* k, int d) const { auto a = app.find(k); return a != app.end() && (a->is_number() || a->is_boolean()) ? (int)num(*a) : d; }

    static void rgb(const std::string& h, float* c) { // "#RRGGBB", or "r g b" from 0 to 1 as Wallpaper Engine writes it. Anything else leaves the colour alone
        if (h.size() == 7 && h[0] == '#') { if (h.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return; long x = strtol(h.c_str() + 1, nullptr, 16); c[0] = (x >> 16 & 255) / 255.f; c[1] = (x >> 8 & 255) / 255.f; c[2] = (x & 255) / 255.f; return; }
        float v[3]; const char* p = h.c_str(); for (float& a : v) { char* e; a = std::strtof(p, &e); if (e == p || !std::isfinite(a)) return; p = e; } if (p[std::strspn(p, " \t\r\n")]) return;
        for (int q = 0; q < 3; q++) c[q] = std::clamp(v[q], 0.f, 1.f);
    }
    void load(const json& tables, const json& j) {
        T = &tables; lim = &tables["lim"]; user = j.is_object() ? j : json::object(); app = user.contains("app") && user["app"].is_object() ? user["app"] : json::object();
        int l = i("look"); auto& L = (*T)["looks"]; look = l > 0 && l < (int)L.size() ? L[l] : json();
        const char* part[3] = {"a", "b", "w"};
        for (int n = 0; n < 7; n++) for (int p = 0; p < 3; p++) {
            float c[3]; auto& v = (*T)["themes"][n][part[p]]; for (int q = 0; q < 3; q++) c[q] = v[q].get<float>();
            if (n == 6) rgb(s(std::string("cust_") + part[p]), c);
            for (int q = 0; q < 3; q++) col[n][p * 3 + q] = c[q];
        }
    }
};
