// How the eye behaves: gaze, blinks, forms, shockwaves. No Windows or OpenGL in here, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <random>
#include "settings.hpp"

struct Eye {
    const Settings* S; float yaw = 0, pitch = 0, vy = 0, vp = 0, open = 0, openBase = 0, pupil = .36f, slit = 0, storm = 0, lift = 0, light = 0; double gt = 0, ph = 20; // doubles: a float clock stops after about 36 hours
    int form = 0, style = 0, pending = -1; int over[5] = {-1, -1, -1, -1, -1}; std::array<float, 9> col{};
    struct Shock { float x = 0, y = 0; double at = 0; float on = 0; } shocks[4]; double now = 0, lastMove = -99; float mx = 0, my = 0;
    struct Trail { float x = 0, y = 0, age = 9, on = 0; } trail[8];
    struct Part { float x = 0, y = 0, vx = 0, vy = 0, life = 0, max = 1; int kind = 0; } parts[24];
    struct Node { float x = 0, y = 0, z = 0, w = 0; } spine[16];
    float prevMx = 0, prevMy = 0, emitT = 0, trailAt = 0, spiderGoalX = -1.05f, spiderGoalY = .38f, spiderWait = 1.2f;
    bool trailInit = false, hasParts = false; int initComp = -1, cachedCfx = 0, cachedComp = 0;
    float blinkT = -1, wx = 0, wy = 0; double nextBlink = 3, nextWander = 0, stormSwap = 0, clicks[3] = {-9, -9, -9}; int shockAt = 0; bool wasCorner = false; std::mt19937 rng;

    Eye(const Settings* s, unsigned seed) : S(s), rng(seed) { form = std::max(0, S->i("form") - 1); style = want(form); col = S->col[theme()]; cachedCfx = S->i("cursor_fx"); cachedComp = S->i("companion"); }
    float rnd() { return std::uniform_real_distribution<float>(0, 1)(rng); }
    void spawnPart(float x, float y, float vx, float vy, float life, int kind) {
        int pick = -1; for (int i = 0; i < 24; i++) if (parts[i].life <= 0) { pick = i; break; }
        if (pick < 0) pick = int(rnd() * 24) % 24;
        parts[pick] = {x, y, vx, vy, life, life, kind}; hasParts = true;
    }
    void syncComp(int comp) {
        if (initComp == comp) return;
        initComp = comp;
        if (comp == 1) for (int i = 0; i < 16; i++) spine[i] = {-1.3f - i * .105f, .55f, 0, .082f * (1 - i / 22.f)};
        else if (comp == 2) { spine[0] = {-1.15f, .42f, -.2f, 0}; spine[1] = {-1.15f, 1.35f, 0, 0}; spiderGoalX = -1.05f; spiderGoalY = .38f; }
        else if (comp == 3) for (int i = 0; i < 16; i++) spine[i] = {std::cos(i * .39f) * 1.3f, std::sin(i * .39f) * .75f, 1, .026f};
    }
    int want(int f) const { return over[f] >= 0 ? over[f] : std::clamp(S->i(S->key(f) + "_style"), 0, 3); }
    int theme() const { int own = S->i(S->key(form) + "_color"); return std::clamp(own > 0 ? own - 1 : S->i("theme"), 0, 6); }
    void blink() { if (blinkT < 0) blinkT = 0; }
    void to(int f) { blink(); pending = f; }
    void look(float x, float y) { if (std::fabs(x - mx) + std::fabs(y - my) > .002f) { mx = x; my = y; lastMove = now; } }
    void wake() { open = openBase = 0; nextBlink = now + 2.5f; }
    bool resting() const { return now - lastMove > 20 && storm == 0; }
    void changed(const Settings& old, int clear = 0) { // called after new settings arrive
        int show = -1;
        for (int f = 0; f < 5; f++) {
            std::string k = S->key(f);
            if ((clear & (1 << f)) || old.i(k + "_style") != S->i(k + "_style")) over[f] = -1; // only a style pick or reset wins over a clicked style
            for (auto& e : (*S->T)["def"].items()) if (e.key().rfind(k + "_", 0) == 0 && e.key() != k + "_on" && old.raw(e.key()) != S->raw(e.key())) show = f;
        }
        if (S->i("form") > 0) { if (form != S->i("form") - 1) to(S->i("form") - 1); }
        else if (show >= 0 && form != show) to(show);
        cachedCfx = S->i("cursor_fx"); cachedComp = S->i("companion");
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
        syncComp(S->i("companion"));
        if (S->i("companion") == 1) {
            const Node& h = spine[0]; float a0 = std::atan2(y - h.y, x - h.x);
            for (int i = 0; i < 8; i++) { float a = a0 + (rnd() - .5f) * .9f, sp = .8f + rnd() * 1.4f; spawnPart(h.x + std::cos(h.z) * .12f, h.y + std::sin(h.z) * .12f, std::cos(a) * sp, std::sin(a) * sp, .55f + rnd() * .45f, 1); }
        }
        if (S->i("cursor_fx") == 3) {
            for (int i = 0; i < 6; i++) { float sx = (rnd() - .5f) * 1.4f, sy = rnd() < .5f ? .38f : -.30f, dx = sx - x, dy = sy - y, l = std::hypot(dx, dy); if (l < 1e-4f) l = 1; spawnPart(sx, sy, dx / l * .9f + (rnd() - .5f) * .3f, dy / l * .5f + .25f + rnd() * .3f, 1.8f + rnd() * 1.4f, 0); }
        }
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
            if (blinkT >= cl) { if (blinkT < cl + hold) { if (ph > 3600) ph = 20; if (gt > 3600) gt -= 3600; } /* start again while the eye is shut, so nobody sees it. Dust and rain repeat every 3600 */ if (pending >= 0) { form = pending; pending = -1; } style = want(form); }
            if (blinkT > cl + hold + op) blinkT = -1;
        }
        openBase = ease(openBase, (hov ? .66f : 1) - (idle ? .05f : 0) + pitch * .12f, 8, dt); open = openBase * lid;
        if (storm > 0) { storm = std::max(0.f, storm - dt / 1.5f); if (now > stormSwap && storm > .25f && S->i("form") == 0) { int n = form; do n = (n + 1) % 5; while (n != form && !S->on(S->key(n) + "_on")); form = n; style = want(form); stormSwap = now + .34f; } }
        for (auto& s : shocks) if (now - s.at > 1.15) s.on = 0;
        if (!trailInit) { prevMx = mx; prevMy = my; trailInit = true; }
        float mv = std::hypot(mx - prevMx, my - prevMy); prevMx = mx; prevMy = my;
        for (auto& tr : trail) { tr.age += dt; if (tr.age > .65f) tr.on = 0; }
        trailAt += dt;
        if (!idle && (mv > .022f || (trailAt > .06f && mv > .005f))) {
            trailAt = 0; for (int i = 7; i > 0; i--) trail[i] = trail[i - 1];
            trail[0] = {mx, my, 0, std::clamp(mv * 18.f, .2f, 1.f)};
        }
        int cfx = cachedCfx, comp = cachedComp;
        emitT += dt;
        if (cfx == 3 && emitT > .14f) {
            emitT = 0; float sx = (rnd() - .5f) * 1.5f, sy = rnd() < .5f ? .42f : -.34f;
            spawnPart(sx, sy, .28f + rnd() * .35f, .06f + (rnd() - .3f) * .3f, 2.2f + rnd() * 1.6f, 0);
        }
        if (hasParts) {
            bool any = false;
            for (auto& pt : parts) {
                if (pt.life <= 0) continue;
                pt.life -= dt; if (pt.life <= 0) { pt.life = 0; continue; }
                any = true;
                if (pt.kind == 0) {
                    float dx = pt.x - mx, dy = pt.y - my, d = std::hypot(dx, dy);
                    if (!idle && d < .9f) { float f = (1 - d / .9f) * 1.4f * dt / (d + .15f); pt.vx += dx * f; pt.vy += dy * f; }
                    pt.vx += float(std::sin(now * 1.5 + pt.y * 3)) * .12f * dt; pt.vy += .08f * dt;
                    float drag = std::exp(-.55f * dt); pt.vx *= drag; pt.vy *= drag;
                } else {
                    pt.vy += .45f * dt; float drag = std::exp(-1.9f * dt); pt.vx *= drag; pt.vy *= drag;
                }
                pt.x += pt.vx * dt; pt.y += pt.vy * dt;
            }
            hasParts = any;
        }
        syncComp(comp);
        if (comp == 1) {
            Node& h = spine[0];
            float gx = idle ? float(std::cos(now * .42)) * 1.38f : std::clamp(mx + float(std::cos(now * .9)) * .55f, -1.55f, 1.55f);
            float gy = idle ? float(std::sin(now * .66)) * .48f + .08f : std::clamp(my + float(std::sin(now * 1.2)) * .34f, -.55f, .70f);
            h.x = ease(h.x, gx, 1.6f, dt); h.y = ease(h.y, gy, 1.6f, dt);
            float dx = gx - h.x, dy = gy - h.y; if (std::hypot(dx, dy) > .02f) h.z = std::atan2(dy, dx);
            for (int i = 1; i < 16; i++) {
                Node &pr = spine[i - 1], &cu = spine[i]; float sx = pr.x - cu.x, sy = pr.y - cu.y, l = std::hypot(sx, sy); if (l < .001f) l = .001f;
                cu.x = pr.x - sx / l * .105f; cu.y = pr.y - sy / l * .105f; cu.z = std::atan2(sy, sx); cu.w = .082f * (1 - i / 22.f);
            }
        } else if (comp == 2) {
            Node &bp = spine[0], &an = spine[1];
            if (!idle && std::hypot(mx - bp.x, my - bp.y) < 1.4f) { spiderGoalX = std::clamp(mx - .25f, -1.9f, 1.9f); spiderGoalY = std::clamp(my + .12f, -.75f, .95f); }
            else if ((spiderWait -= dt) <= 0) { spiderWait = 2.2f + rnd() * 2.5f; spiderGoalX = (rnd() < .5f ? -1.f : 1.f) * (.95f + rnd() * .7f); spiderGoalY = -.25f + rnd() * 1.05f; }
            float dx = spiderGoalX - bp.x, dy = spiderGoalY - bp.y, d = std::hypot(dx, dy);
            if (d > .02f) { float step = std::min(d, dt * .58f); bp.x += dx / d * step; bp.y += dy / d * step; bp.z = std::atan2(dy, dx); bp.w = std::fmod(bp.w + step * 22.f, 6.2831853f); }
            an.x = ease(an.x, bp.x, 1.1f, dt); an.y = 1.35f;
        } else if (comp == 3) {
            for (int i = 0; i < 16; i++) {
                Node& fi = spine[i]; double a = now * (.22 + (i % 5) * .08) + i * 1.91;
                float tx = float(std::cos(a)) * (1.18f + (i % 4) * .24f), ty = float(std::sin(a * .85 + i * .7)) * (.62f + (i % 3) * .18f);
                if (!idle) { float dx = tx - mx, dy = ty - my, d = std::hypot(dx, dy); if (d < .65f) { float f = (.65f - d) * .75f / (d + .08f); tx += dx * f; ty += dy * f; } }
                fi.x = ease(fi.x, tx, 2.2f, dt); fi.y = ease(fi.y, ty, 2.2f, dt);
                fi.z = .35f + .65f * (.5f + .5f * float(std::sin(now * (2.2 + (i % 4) * .6) + i * 2.7)));
                fi.w = .022f + (i % 3) * .008f;
            }
        }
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

struct SpanBox { int left = 0, top = 0, right = 0, bottom = 0; };
struct SpanSlice { float viewOffX = 0, viewOffY = 0, viewScale = 1, posY = 0, eye = 1, vcx = 0, vcy = 0; };
inline SpanSlice spanSlice(const SpanBox& virt, const SpanBox& mon, float scalePct, float posPct) {
    float vw = std::max(1.f, float(virt.right - virt.left)), vh = std::max(1.f, float(virt.bottom - virt.top));
    float mw = std::max(1.f, float(mon.right - mon.left)), mh = std::max(1.f, float(mon.bottom - mon.top));
    float vcx = (virt.left + virt.right) * .5f, vcy = (virt.top + virt.bottom) * .5f;
    float mcx = (mon.left + mon.right) * .5f, mcy = (mon.top + mon.bottom) * .5f;
    float sc = scalePct / 100.f;
    float vEye = std::max(1.f, std::min(vw * .385f, vh * .62f) * sc);
    float mEye = std::max(1.f, std::min(mw * .385f, mh * .62f) * sc);
    return {(mcx - vcx) / vEye, (vcy - mcy) / vEye, mEye / vEye, .09f - posPct / 100.f * vh / vEye, vEye, vcx, vcy};
}
