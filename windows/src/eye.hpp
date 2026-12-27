// How the eye behaves: gaze, blinks, forms, shockwaves. No Windows or OpenGL in here, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <random>
#include "settings.hpp"

struct Eye {
    const Settings* S; float yaw = 0, pitch = 0, vy = 0, vp = 0, open = 0, openBase = 0, pupil = .36f, slit = 0, storm = 0, lift = 0, light = 0; double gt = 0, ph = 20; // doubles: a float clock stops after about 36 hours
    int form = 0, style = 0, pending = -1; int over[5] = {-1, -1, -1, -1, -1}; std::array<float, 9> col{};
    struct Shock { float x = 0, y = 0; double at = 0; float on = 0; } shocks[4]; double now = 0, lastMove = -99; float mx = 0, my = 0;
    float blinkT = -1, wx = 0, wy = 0; double nextBlink = 3, nextWander = 0, stormSwap = 0, clicks[3] = {-9, -9, -9}; int shockAt = 0; bool wasCorner = false; std::mt19937 rng;

    Eye(const Settings* s, unsigned seed) : S(s), rng(seed) { form = std::max(0, S->i("form") - 1); style = want(form); col = S->col[theme()]; }
    float rnd() { return std::uniform_real_distribution<float>(0, 1)(rng); }
    int want(int f) const { return over[f] >= 0 ? over[f] : std::clamp(S->i(S->key(f) + "_style"), 0, 3); }
    int theme() const { int own = S->i(S->key(form) + "_color"); return std::clamp(own > 0 ? own - 1 : S->i("theme"), 0, 6); }
    void blink() { if (blinkT < 0) blinkT = 0; }
    void to(int f) { blink(); pending = f; }
    void look(float x, float y) { if (std::fabs(x - mx) + std::fabs(y - my) > .002f) { mx = x; my = y; lastMove = now; } }
    void wake() { open = openBase = 0; nextBlink = now + 2.5f; }
    bool resting() const { return now - lastMove > 20 && storm == 0; }
    void changed(const Settings& old) { // called after new settings arrive
        int show = -1;
        for (int f = 0; f < 5; f++) {
            std::string k = S->key(f); if (old.i(k + "_style") != S->i(k + "_style")) over[f] = -1;
            for (auto& e : (*S->T)["def"].items()) if (e.key().rfind(k + "_", 0) == 0 && e.key() != k + "_on" && old.raw(e.key()) != S->raw(e.key())) show = f;
        }
        if (S->i("form") > 0) { if (form != S->i("form") - 1) to(S->i("form") - 1); }
        else if (show >= 0 && form != show) to(show);
    }
    void next() {
        int cur = pending >= 0 ? pending : form, mode = S->i("click");
        if (mode == 1) { over[cur] = (want(cur) + 1) % 4; blink(); }
        else if (S->i("form") == 0 && mode != 3) {
            int n = cur; for (int i = 1; i <= 5; i++) if (S->on(S->key((cur + i) % 5) + "_on")) { n = (cur + i) % 5; break; }
            if (mode == 2) over[n] = rng() % 4;
            to(n);
        } else blink();
    }
    void tap(float x, float y) {
        mx = x; my = y; lastMove = now; shocks[shockAt] = {x, y, now, 1}; shockAt = (shockAt + 1) % 4;
        clicks[0] = clicks[1]; clicks[1] = clicks[2]; clicks[2] = now; next();
        if (now - clicks[0] < 1.1f) { storm = 1; stormSwap = now + .3f; }
    }
    static float ease(float a, float b, float r, float dt) { return a + (b - a) * (1 - std::exp(-r * dt)); }

    void update(float dt, float offY, float halfW, float halfH) { // halfW and halfH: half the screen, in eye units
        now += dt; gt += dt; bool idle = now - lastMove > 7; float tx = mx, ty = my;
        if (idle) {
            if (now > nextWander) { nextWander = now + 1.1f + rnd() * 2.8f; bool home = rnd() < .3f; wx = home ? 0 : (rnd() - .5f) * 2.6f; wy = home ? 0 : (rnd() - .5f) * 1.3f; }
            tx = wx; ty = wy;
        }
        bool corner = !idle && mx > halfW * .84f && my - offY > halfH * .78f; if (corner && !wasCorner) { blink(); nextBlink = now + .42f; } wasCorner = corner;
        float g = S->f("tracking") / 100, jx = .012f * float(std::sin(now * 1.7) * std::sin(now * .63)), jy = .009f * float(std::sin(now * 1.31 + 2));
        float gy = std::tanh(tx * .85f) * .50f + jx, gp = std::tanh(ty) * .30f + jy, k = (idle ? 190 : 120) * g * g + 4, c = 2 * std::sqrt(k) * .86f, h = dt / 2;
        for (int i = 0; i < 2; i++) { vy += (k * (gy - yaw) - c * vy) * h; yaw += vy * h; vp += (k * (gp - pitch) - c * vp) * h; pitch += vp * h; }
        float dist = std::hypot(mx, my * 1.5f), near_ = idle ? .5f : std::clamp((dist - .35f) / 1.9f, 0.f, 1.f);
        bool hov = !idle && S->on("squint") && std::fabs(mx) < .95f && std::fabs(my) < .42f;
        pupil = ease(pupil, .25f + .19f * near_ + .012f * float(std::sin(now * .9)), 5, dt); slit = ease(slit, hov ? 1 : 0, 8, dt);
        std::string sp = S->key(form) + "_speed"; ph += dt * (hov ? 2.4f : 1) * (S->has(sp) ? S->f(sp) : 100) / 100;
        if (style != want(form) && blinkT < 0) blink();
        light = ease(light, lastMove > -50 && now - lastMove < 4 ? 1 : 0, 3, dt); lift = ease(lift, pitch * .22f, 9, dt);
        if (now > nextBlink) { blink(); nextBlink = now + (rnd() < .18f ? .4f : 2.6f + rnd() * 5); }
        float lid = 1;
        if (blinkT >= 0) {
            blinkT += dt; const float cl = .085f, hold = .045f, op = .17f;
            lid = blinkT < cl ? 1 - blinkT / cl : blinkT < cl + hold ? 0 : std::min(1.f, (blinkT - cl - hold) / op); lid = lid * lid * (3 - 2 * lid);
            if (blinkT >= cl) { if (ph > 3600) ph = 20; if (gt > 3600) gt = 0; /* start again while the eye is shut, so nobody sees it */ if (pending >= 0) { form = pending; pending = -1; } style = want(form); }
            if (blinkT > cl + hold + op) blinkT = -1;
        }
        openBase = ease(openBase, (hov ? .66f : 1) - (idle ? .05f : 0) + pitch * .12f, 8, dt); open = openBase * lid;
        if (storm > 0) { storm = std::max(0.f, storm - dt / 1.5f); if (now > stormSwap && storm > .25f && S->i("form") == 0) { int n = form; do n = (n + 1) % 5; while (n != form && !S->on(S->key(n) + "_on")); form = n; style = want(form); stormSwap = now + .34f; } }
        for (auto& s : shocks) if (now - s.at > 1.15) s.on = 0;
        auto& t = S->col[theme()]; for (int i = 0; i < 9; i++) col[i] = ease(col[i], t[i], 7, dt);
    }
    std::array<float, 4> controls() const {
        auto& s = *S;
        switch (form) {
            case 0: return {s.f("iris_detail") / 100, s.f("iris_tone") / 100, s.f("iris_size") / 100, 0};
            case 1: return {s.f("dial_width") / 100, s.i("dial_sec") == 2 ? 0.f : 1.f, s.f("dial_glow") / 100, 0};
            case 2: return {s.f("chip_detail") / 100, 0, s.f("chip_core") / 100, 0};
            case 3: return {std::round(s.f("gal_arms")), 7 * s.f("gal_twist") / 100, 1 + s.f("gal_tilt") / 50, 0};
            default: return {s.f("hole_angle") * 3.14159265f / 180, s.f("hole_size") / 100, 0, 0};
        }
    }
};
