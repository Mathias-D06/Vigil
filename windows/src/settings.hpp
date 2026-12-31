// Settings: same names and defaults as every other version of Vigil. Tables come from the shared engine.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

struct Settings {
    const json *T = nullptr, *lim = nullptr; json user = json::object(); json app = json::object();
    int autoLevel = 3; std::array<std::array<float, 9>, 7> col{}; json look;
    struct Fast {
        float scale = 100, pos = 0, light = 50, dust = 50, noise = 40, glitch = 100, tracking = 100;
        float contrast = 100, bright = 0, shadows = 0, coverage = 100, flicker = 15, glow = 60, finish_amt = 70, backdrop = 0;
        float world_size = 100, world_speed = 100, world_detail = 100;
        float gfx_scale = 100, gfx_cols = 480;
        int world = 0, world_col = 1, bg_style = 0, cursor_fx = 0, companion = 0, form = 0, click = 0, theme = 0;
        int dial_sec = 0, iris_pupil = 0, finish = 0, look = 0, chars = 0, gfx = 0, fps = 7, gfx_samp = 2;
        int cover = 0, battery = 2, span = 0, clicks = 1, eye = 0; // eye: the one last picked in the settings window
        bool eye_show = false, lashes = true, squint = true, dial_24 = true, gfx_idle = false, gfx_fx = true, gfx_shape = true;
        int form_style[5]{}, form_color[5]{}; bool form_on[5]{true, true, true, true, true}; float form_speed[5]{100, 100, 100, 100, 100};
        std::array<float, 4> ctrl[5]{};
    } c;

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
    void syncLevel() {
        c.gfx_scale = q("gfx_scale"); c.gfx_samp = (int)std::lround(q("gfx_samp"));
        c.gfx_cols = q("gfx_cols"); c.gfx_shape = q("gfx_shape") > .5f; c.gfx_fx = q("gfx_fx") > .5f;
    }
    void load(const json& tables, const json& j) {
        T = &tables; lim = &tables["lim"]; user = j.is_object() ? j : json::object(); app = user.contains("app") && user["app"].is_object() ? user["app"] : json::object();
        int l = i("look"); auto& L = (*T)["looks"]; look = l > 0 && l < (int)L.size() ? L[l] : json();
        const char* part[3] = {"a", "b", "w"};
        for (int n = 0; n < 7; n++) for (int p = 0; p < 3; p++) {
            float c_[3]; auto& v = (*T)["themes"][n][part[p]]; for (int q = 0; q < 3; q++) c_[q] = v[q].get<float>();
            if (n == 6) rgb(s(std::string("cust_") + part[p]), c_);
            for (int q = 0; q < 3; q++) col[n][p * 3 + q] = c_[q];
        }
        c.scale = f("scale"); c.pos = f("pos"); c.light = f("light"); c.dust = f("dust"); c.noise = r("noise");
        c.glitch = f("glitch"); c.tracking = f("tracking"); c.contrast = r("contrast"); c.bright = f("bright");
        c.shadows = f("shadows"); c.coverage = f("coverage"); c.flicker = r("flicker"); c.glow = r("glow");
        c.finish_amt = r("finish_amt"); c.backdrop = r("backdrop"); c.world_size = f("world_size");
        c.world_speed = f("world_speed"); c.world_detail = f("world_detail");
        c.world = i("world"); c.world_col = i("world_col"); c.bg_style = i("bg_style"); c.cursor_fx = i("cursor_fx");
        c.companion = i("companion"); c.form = i("form"); c.click = i("click"); c.theme = i("theme");
        c.dial_sec = i("dial_sec"); c.iris_pupil = i("iris_pupil"); c.finish = (int)r("finish");
        c.look = l; c.chars = (int)std::lround(r("chars")); c.gfx = i("gfx"); c.fps = i("fps");
        c.cover = appi("cover", 0); c.battery = appi("battery", 2); c.span = appi("span", 0); c.clicks = appi("clicks", 1);
        auto e = user.find("eye"); c.eye = e != user.end() && e->is_number() ? (int)std::clamp(num(*e), 0.f, 4.f) : 0;
        c.eye_show = on("eye_show"); c.lashes = on("lashes"); c.squint = on("squint"); c.dial_24 = on("dial_24"); c.gfx_idle = on("gfx_idle");
        for (int k = 0; k < 5; k++) {
            std::string pre = key(k);
            c.form_style[k] = i(pre + "_style"); c.form_color[k] = i(pre + "_color"); c.form_on[k] = on(pre + "_on");
            std::string sp = pre + "_speed"; c.form_speed[k] = has(sp) ? f(sp) : 100.f;
        }
        c.ctrl[0] = {f("iris_detail") / 100, f("iris_tone") / 100, f("iris_size") / 100, 0};
        c.ctrl[1] = {f("dial_width") / 100, c.dial_sec == 2 ? 0.f : 1.f, f("dial_glow") / 100, 0};
        c.ctrl[2] = {f("chip_detail") / 100, 0, f("chip_core") / 100, 0};
        c.ctrl[3] = {std::round(f("gal_arms")), 7 * f("gal_twist") / 100, 1 + f("gal_tilt") / 50, 0};
        c.ctrl[4] = {f("hole_angle") * 3.14159265f / 180, f("hole_size") / 100, 0, 0};
        syncLevel();
    }
};

// ---- a look for each display. Quality, frame rate and the app's own settings are shared by all of them
inline bool shared(const std::string& k) { return k == "app" || k.rfind("gfx", 0) == 0 || k.rfind("fps", 0) == 0; }
inline const json* ownLook(const json& all, const std::string& id) { // null: this display follows the look for all displays
    auto a = all.find("app"); if (a != all.end() && a->is_object()) { auto s = a->find("span"); if (s != a->end() && Settings::num(*s) != 0) return nullptr; } // one picture across every display
    auto d = all.find("displays"); if (d == all.end() || !d->is_object()) return nullptr; auto o = d->find(id); return o != d->end() && o->is_object() ? &*o : nullptr;
}
inline json lookFor(const json& all, const std::string& id) {
    const json* own = ownLook(all, id); json j = json::object();
    for (auto& e : all.items()) if (e.key() != "displays" && (!own || shared(e.key()))) j[e.key()] = e.value();
    if (own) for (auto& e : own->items()) if (!shared(e.key())) j[e.key()] = e.value();
    return j;
}
inline void stableIds(json& all, const std::vector<std::pair<std::string, std::string>>& ids) { // before 1.2 a switched-off display was saved as DISPLAY2, a name Windows can hand to another display
    auto a = all.find("app"); if (a == all.end() || !a->is_object()) return; auto off = a->find("off"); if (off == a->end() || !off->is_array()) return;
    for (auto& o : *off) for (auto& p : ids) if (o == p.first) { o = p.second; break; }
}
