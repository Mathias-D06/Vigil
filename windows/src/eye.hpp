// How the eye behaves: gaze, blinks, forms, shockwaves. No Windows or OpenGL in here, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <cstring>
#include <random>
#include "settings.hpp"

struct Eye;
struct Tile { float l = 0, t = 0, r = 0, b = 0, u = 1; float cx() const { return (l + r) / 2; } float cy() const { return (t + b) / 2; } float ex() const { return (r - l) / 2 / u; } float ey() const { return (b - t) / 2 / u; } }; // a display in pixels, and how many of them make a world unit
struct Peer { Eye* e = nullptr; float x = 0, y = 0, k = 1; }; // another display: my world units times k, plus x and y, are its world units
struct Link { // displays that share a world, filled in by link.hpp. Without a lead this display is on its own
    Eye* lead = nullptr; Peer up; Tile at; std::vector<Peer> peers; std::vector<std::array<float, 4>> rects; int idx = 0; // up: into the units of the lead, which has the creature. rects: every display, in my units
    float gal[5][4] = {}, galB[5][4] = {}, flash[4] = {}, gust = -1, gustDir = 1; double clock = 0; // the galaxies, the wind from next door
};
struct Eye {
    const Settings* S; float yaw = 0, pitch = 0, vy = 0, vp = 0, open = 0, openBase = 0, pupil = .36f, slit = 0, storm = 0, lift = 0, light = 0; double gt = 0, ph = 20; // doubles: a float clock stops after about 36 hours
    int form = 0, style = 0, pending = -1; int over[5] = {-1, -1, -1, -1, -1}; std::array<float, 9> col{};
    struct Shock { float x = 0, y = 0; double at = 0; float on = 0; } shocks[4]; double now = 0, lastMove = -99; float mx = 0, my = 0, smx = 0, smy = 0; bool smInit = false;
    struct Trail { float x = 0, y = 0, age = 9, on = 0; } trail[8];
    struct Part { float x = 0, y = 0, vx = 0, vy = 0, life = 0, max = 1; int kind = 0; } parts[24];
    struct Node { float x = 0, y = 0, z = 0, w = 0; }; std::array<Node, 16> spine{};
    float prevMx = 0, prevMy = 0, emitT = 0, trailAt = 0, speed = 0; // speed of the cursor, evened out as many mice report less often than the screen refreshes
    bool trailInit = false, hasParts = false; int initComp = -1;
    // living worlds. Creatures and flowers live in world units: the middle is 0,0 and the shorter half of the screen is 1, so they use the whole screen whatever its shape
    struct Foot { float fx = 0, fy = 0, tx = 0, ty = 0, t = 1; } feet[8]; struct Puff { float dx = 1, dy = 0, age = -1, grow = 1; } puffs[3];
    struct Walk { float rest[4][2] = {}, v = 0, turn = 0, step = 0, stop = 0; } walk[5]; float heads[3][3] = {};
    float hw = 1.3f, hh = .8f, py = 0, wu = 1, ex = 1, ey = 1, goalX = 0, goalY = 0, turn = 0, goalWait = 0, nextPuff = 9, strike = 0, curl = 1; double wc = 0; // wu: a world unit in eye units; ex, ey: half the screen in world units; wc: the worlds' own clock
    int cfx = 0, comp = 0, bg = 0; float wsize = 1, wspeed = 1; bool eyeOn = true;
    float blinkT = -1, wx = 0, wy = 0; double nextBlink = 3, nextWander = 0, stormSwap = 0, clicks[3] = {-9, -9, -9}; int shockAt = 0; bool wasCorner = false; std::mt19937 rng;

    Link lk;

    Eye(const Settings* s, unsigned seed) : S(s), rng(seed) { form = S->i("form") > 0 ? S->i("form") - 1 : S->c.eye; style = want(form); col = S->col[theme()]; read();
        auto& T = *S->T; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) heads[i][j] = T["heads"][i][j];
        for (auto& e : T["walk"].items()) { Walk& w = walk[std::stoi(e.key())]; auto& j = e.value(); for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) w.rest[i][k] = j["rest"][i][k]; w.v = j["v"]; w.turn = j["turn"]; w.step = j["step"]; w.stop = j["stop"]; } }
    void read() { cfx = S->c.cursor_fx; comp = S->c.companion; bg = S->c.bg_style; wsize = S->c.world_size / 100; wspeed = S->c.world_speed / 100; eyeOn = !S->c.world || S->c.eye_show; } // kept, as these are needed every frame
    void room(float offY, float halfW, float halfH) { hw = halfW; hh = halfH; py = offY; wu = std::max(1e-3f, std::min(hw, hh) * wsize); ex = hw / wu; ey = hh / wu; }
    float rnd() { return std::uniform_real_distribution<float>(0, 1)(rng); }
    void spawnPart(float x, float y, float vx, float vy, float life, int kind) {
        int pick = -1; for (int i = 0; i < 24; i++) if (parts[i].life <= 0) { pick = i; break; }
        if (pick < 0) pick = int(rnd() * 24) % 24;
        parts[pick] = {x, y, vx, vy, life, life, kind}; hasParts = true;
    }
    static float wrap(float a) { return a - 6.2831853f * std::round(a / 6.2831853f); }
    void restAt(int i, float& x, float& y) const { const Node& b = spine[0]; const float* r = walk[comp].rest[i % 4]; float s = i < 4 ? 1 : -1, c = std::cos(b.z), n = std::sin(b.z); x = b.x + c * r[0] - n * r[1] * s; y = b.y + n * r[0] + c * r[1] * s; }
    void syncComp() {
        if (initComp == comp) return;
        initComp = comp; goalWait = strike = 0;
        if (comp == 1) { turn = 0; for (int i = 0; i < 16; i++) spine[i] = {-ex * .2f - i * .155f, .1f, 0, .074f * (1 - .74f * std::pow(i / 15.f, 1.5f))}; }
        else if (comp == 2 || comp == 4) { spine[0] = {-ex * .45f, ey * .25f, -.4f, 0}; for (int i = 0; i < 8; i++) { Foot& f = feet[i]; restAt(i, f.tx, f.ty); f.fx = f.tx; f.fy = f.ty; f.t = 1; } }
        else if (comp == 3) for (int i = 0; i < 16; i++) spine[i] = {std::cos(i * .39f) * ex * .8f, std::sin(i * .39f) * ey * .7f, 1, .02f};
    }
    // ---- the room a creature has: this display, or every display it shares a world with
    bool led() const { return lk.lead && lk.lead != this; }
    bool inside(float x, float y) const { if (lk.rects.empty()) return std::fabs(x) <= ex && std::fabs(y) <= ey; for (auto& r : lk.rects) if (x >= r[0] && y >= r[1] && x <= r[2] && y <= r[3]) return true; return false; }
    void hold(float& x, float& y) const { if (lk.rects.empty()) { x = std::clamp(x, -ex, ex); y = std::clamp(y, -ey, ey); return; } float bx = x, by = y, best = 1e9f; for (auto& r : lk.rects) { float a = std::clamp(x, r[0], r[2]), b = std::clamp(y, r[1], r[3]), d = std::hypot(a - x, b - y); if (d < best) { best = d; bx = a; by = b; } } x = bx; y = by; }
    void spot(float& x, float& y) { std::array<float, 4> r = {-ex, -ey, ex, ey}; if (!lk.rects.empty()) r = lk.rects[size_t(rnd() * lk.rects.size()) % lk.rects.size()]; float a = rnd() * 2 - 1, b = rnd() * 2 - 1; x = (r[0] + r[2]) / 2 + a * (r[2] - r[0]) / 2 * .8f; y = (r[1] + r[3]) / 2 + b * (r[3] - r[1]) / 2 * .75f; }
    void area(float& cx, float& cy, float& w, float& h) const { cx = cy = 0; w = ex; h = ey; if (lk.rects.empty()) return; std::array<float, 4> b = lk.rects[0]; for (auto& r : lk.rects) b = {std::min(b[0], r[0]), std::min(b[1], r[1]), std::max(b[2], r[2]), std::max(b[3], r[3])}; cx = (b[0] + b[2]) / 2; cy = (b[1] + b[3]) / 2; w = (b[2] - b[0]) / 2; h = (b[3] - b[1]) / 2; }
    void adopt(const Eye& o, const Peer& m) { // take over the creature and the clocks of another display, where they are
        auto put = [&](float& x, float& y) { x = x * m.k + m.x; y = y * m.k + m.y; }; initComp = o.initComp; spine = o.spine; for (auto& n : spine) put(n.x, n.y); for (int i = 0; i < 8; i++) { feet[i] = o.feet[i]; put(feet[i].fx, feet[i].fy); put(feet[i].tx, feet[i].ty); }
        goalX = o.goalX; goalY = o.goalY; put(goalX, goalY); turn = o.turn; goalWait = o.goalWait; strike = o.strike; curl = o.curl; wc = o.wc; lk.clock = o.lk.clock;
    }
    void blow(int i, float x, float y, bool far_ = false) { Puff& p = puffs[i]; if (p.grow < .6f) return; if (!far_) for (auto& q : lk.peers) if (q.e->lk.gust < 0) { q.e->lk.gust = 0; q.e->lk.gustDir = q.x > 1e-3f ? -1.f : 1.f; } /* the wind carries on next door */ float dx = heads[i][0] * ex - x, dy = heads[i][1] * ey - y, l = std::hypot(dx, dy); p = {l > .01f ? dx / l : 1, l > .01f ? dy / l : 0, 0, 0}; }
    void worlds(float dt, bool idle, float mv) {
        float qx = mx / wu, qy = (my - py) / wu; Node& h = spine[0]; if (dt > 0) speed += (mv / dt - speed) * (1 - std::exp(-dt / .04f)); const bool quick = speed > 1.8f * wu; dt *= wspeed; wc += dt; if (led()) { wc = lk.lead->wc; initComp = -1; } else syncComp(); if (lk.lead == this && bg == 5 && (lk.clock += dt) > 1445) lk.clock = 0;
        float ax, ay, aw, ah; area(ax, ay, aw, ah);
        if (led()) {} // the lead moves the creature for all of them
        else if (comp == 1) { // the dragon steers like a swimmer: it can only turn so fast
            bool free = idle || !inside(qx, qy); const double slow = ex / aw, low = ey / ah; // the cursor may be on another screen
            float gx = free ? ax + float(std::cos(wc * .23 * slow)) * aw * .74f : qx, gy = free ? ay + float(std::sin(wc * .37 * low)) * ah * .56f : qy, far_ = std::hypot(gx - h.x, gy - h.y), d = wrap(std::atan2(gy - h.y, gx - h.x) - turn);
            turn = wrap(turn + std::clamp(d * 2, -1.6f, 1.6f) * dt); h.z = turn + .34f * float(std::sin(wc * 2.2)); float v = (.60f + .35f * std::clamp(far_ - .3f, 0.f, 1.f)) * dt; h.x += std::cos(h.z) * v; h.y += std::sin(h.z) * v;
            for (int i = 1; i < 16; i++) { Node &p = spine[i - 1], &c = spine[i]; c.z = p.z + std::clamp(wrap(std::atan2(p.y - c.y, p.x - c.x) - p.z), -.42f, .42f); c.x = p.x - std::cos(c.z) * .155f; c.y = p.y - std::sin(c.z) * .155f; } // each joint only bends so far, or a tight turn folds the body flat on itself
        } else if (comp == 2 || comp == 4) { // spider and scorpion: feet stay where they are put until the body has moved on
            const Walk& w = walk[comp];
            if (!idle) { goalX = qx; goalY = qy; hold(goalX, goalY); }
            else if ((goalWait -= dt) <= 0) { goalWait = (2.5f + rnd() * 4) * (lk.rects.empty() ? 1 : 1.6f); spot(goalX, goalY); }
            float dx = goalX - h.x, dy = goalY - h.y, far_ = std::hypot(dx, dy), d = wrap(std::atan2(dy, dx) - h.z), stop = idle ? .08f : w.stop;
            if (far_ > stop * .6f) h.z = wrap(h.z + std::clamp(d * 4, -w.turn, w.turn) * dt);
            float v = w.v * std::clamp((far_ - stop) * 4, 0.f, 1.f) * std::max(0.f, std::cos(d)) * dt; h.x += std::cos(h.z) * v; h.y += std::sin(h.z) * v;
            int busy[2] = {}; for (int i = 0; i < 8; i++) if (feet[i].t < 1) busy[(i + (i >> 2)) % 2]++;
            for (int i = 0; i < 8; i++) {
                Foot& f = feet[i]; int g = (i + (i >> 2)) % 2; float rx, ry; restAt(i, rx, ry);
                if (f.t >= 1) { float ox = rx - f.tx, oy = ry - f.ty, o = std::hypot(ox, oy); if ((o > w.step && !busy[1 - g]) || o > w.step * 2.4f) { f = {f.tx, f.ty, rx + ox / o * w.step * .7f, ry + oy / o * w.step * .7f, 0}; busy[g]++; } }
                else f.t = std::min(1.f, f.t + dt * 7);
                float e = f.t * f.t * (3 - 2 * f.t); spine[1 + i] = {f.fx + (f.tx - f.fx) * e, f.fy + (f.ty - f.fy) * e, std::sin(f.t * 3.14159265f), 0};
            }
            strike = ease(strike, 0, 2.2f, dt); curl = ease(curl, std::sin(wc * .21) >= 0 ? 1.f : -1.f, 1.5f, dt); spine[9].z = std::clamp(strike, 0.f, 1.f); spine[9].w = curl;
        } else if (comp == 3) for (int i = 0; i < 16; i++) {
            Node& f = spine[i]; double a = wc * (.22 + (i % 5) * .08) + i * 1.91; float tx = ax + float(std::cos(a)) * aw * (.55f + (i % 4) * .13f), ty = ay + float(std::sin(a * .85 + i * .7)) * ah * (.45f + (i % 3) * .17f);
            if (!idle) { float dx = tx - qx, dy = ty - qy, d = std::hypot(dx, dy); if (d < .65f) { float q = (.65f - d) * .75f / (d + .08f); tx += dx * q; ty += dy * q; } }
            f.x = ease(f.x, tx, 2.2f, dt); f.y = ease(f.y, ty, 2.2f, dt); f.z = .35f + .65f * (.5f + .5f * float(std::sin(wc * (2.2 + (i % 4) * .6) + i * 2.7))); f.w = .018f + (i % 3) * .007f;
        }
        if (bg != 6) return; // dandelions: a quick stroke or a click blows them, and they grow back
        for (int i = 0; i < 3; i++) {
            Puff& p = puffs[i]; if (p.age >= 0 && (p.age += dt) > 8) p.age = -1; if (p.age < 0 || p.age > 3.5f) p.grow = std::min(1.f, p.grow + dt / 5);
            if (!idle && quick && std::hypot(heads[i][0] * ex - qx, heads[i][1] * ey - qy) < heads[i][2]) blow(i, qx, qy);
        }
        if (lk.gust >= 0) { lk.gust += dt; for (int i = 0; i < 3; i++) if (lk.gust > .5f + (heads[i][0] * lk.gustDir + 1) * .7f) blow(i, heads[i][0] * ex - lk.gustDir, heads[i][1] * ey - .2f, true); if (lk.gust > 2.2f) lk.gust = -1; }
        if ((nextPuff -= dt) <= 0) { nextPuff = 14 + rnd() * 16; int i = int(rnd() * 3) % 3; blow(i, heads[i][0] * ex - 1, heads[i][1] * ey - .2f); }
    }
    int want(int f) const { return over[f] >= 0 ? over[f] : std::clamp(S->c.form_style[f], 0, 3); }
    int theme() const { int own = S->c.form_color[form]; return std::clamp(own > 0 ? own - 1 : S->c.theme, 0, 6); }
    void blink() { if (blinkT < 0) blinkT = 0; }
    void to(int f) { blink(); pending = f; }
    void look(float x, float y) { if (std::fabs(x - mx) + std::fabs(y - my) > .002f) { mx = x; my = y; if (!smInit) { smx = x; smy = y; smInit = true; } lastMove = now; } }
    void wake() { open = openBase = 0; nextBlink = now + 2.5f; }
    bool resting() const { return now - lastMove > 20 && storm == 0; }
    void changed(const Settings& old, int clear = 0) { // called after new settings arrive
        int show = -1; bool wasEyeOn = eyeOn;
        for (int f = 0; f < 5; f++) {
            std::string k = S->key(f);
            if ((clear & (1 << f)) || old.i(k + "_style") != S->i(k + "_style")) over[f] = -1; // only a style pick or reset wins over a clicked style
            for (auto& e : (*S->T)["def"].items()) if (e.key().rfind(k + "_", 0) == 0 && e.key() != k + "_on" && old.raw(e.key()) != S->raw(e.key())) show = f;
        }
        if (old.c.eye != S->c.eye) show = S->c.eye;
        if (S->i("form") > 0) { if (form != S->i("form") - 1) to(S->i("form") - 1); }
        else if (show >= 0 && form != show) to(show);
        read(); room(py, hw, hh);
        if (!wasEyeOn && eyeOn) wake();
    }
    void next() {
        int cur = pending >= 0 ? pending : form, mode = S->c.click;
        if (mode == 1) { over[cur] = (want(cur) + 1) % 4; blink(); }
        else if (S->c.form == 0 && mode != 3) {
            int n = cur; for (int i = 1; i <= 5; i++) if (S->c.form_on[(cur + i) % 5]) { n = (cur + i) % 5; break; }
            if (mode == 2) over[n] = rng() % 4;
            to(n);
        } else blink();
    }
    void tap(float x, float y) {
        mx = x; my = y; if (!smInit) { smx = x; smy = y; smInit = true; } lastMove = now; shocks[shockAt] = {x, y, now, 1}; shockAt = (shockAt + 1) % 4;
        if (!led()) syncComp();
        float qx = x / wu, qy = (y - py) / wu;
        for (auto& q : lk.peers) { Eye& o = *q.e; o.shocks[o.shockAt] = {(qx * q.k + q.x) * o.wu, (qy * q.k + q.y) * o.wu + o.py, o.now, 1}; o.shockAt = (o.shockAt + 1) % 4; } // seen from next door
        if (comp == 1) { // the dragon breathes fire at the click
            const Node& h = led() ? lk.lead->spine[0] : spine[0]; float hx = h.x + std::cos(h.z) * .22f, hy = h.y + std::sin(h.z) * .22f; if (led()) { hx = (hx - lk.up.x) / lk.up.k; hy = (hy - lk.up.y) / lk.up.k; } float a0 = std::atan2(qy - hy, qx - hx);
            for (int i = 0; i < 14; i++) { float a = a0 + (rnd() - .5f) * .7f, sp = (.7f + rnd() * 1.9f) * wu; float life = .55f + rnd() * .65f; spawnPart(hx * wu, hy * wu + py, std::cos(a) * sp, std::sin(a) * sp, life, 1); for (auto& q : lk.peers) { Eye& o = *q.e; float v = sp / wu * q.k * o.wu; o.spawnPart((hx * q.k + q.x) * o.wu, (hy * q.k + q.y) * o.wu + o.py, std::cos(a) * v, std::sin(a) * v, life, 1); } }
        }
        if (comp == 4) (led() ? lk.lead->strike : strike) = 1.6f;
        if (bg == 6) for (int i = 0; i < 3; i++) if (std::hypot(heads[i][0] * ex - qx, heads[i][1] * ey - qy) < heads[i][2] + .35f) blow(i, qx, qy);
        if (cfx == 3) {
            for (int i = 0; i < 6; i++) { float sx = (rnd() - .5f) * 1.4f, sy = rnd() < .5f ? .38f : -.30f, dx = sx - x, dy = sy - y, l = std::hypot(dx, dy); if (l < 1e-4f) l = 1; spawnPart(sx, sy, dx / l * .9f + (rnd() - .5f) * .3f, dy / l * .5f + .25f + rnd() * .3f, 1.8f + rnd() * 1.4f, 0); }
        }
        if (!eyeOn) return; // with the eye away, a click belongs to the scene
        clicks[0] = clicks[1]; clicks[1] = clicks[2]; clicks[2] = now; next();
        if (now - clicks[0] < 1.1f) { storm = 1; stormSwap = now + .3f; }
    }
    static float ease(float a, float b, float r, float dt) { return a + (b - a) * (1 - std::exp(-r * dt)); }

    void update(float dt, float offY, float halfW, float halfH) { // halfW and halfH: half the screen, in eye units
        room(offY, halfW, halfH); now += dt; gt += dt; bool idle = now - lastMove > 7; float tx = mx, ty = my;
        if (idle) {
            if (now > nextWander) { nextWander = now + 1.1f + rnd() * 2.8f; bool home = rnd() < .3f; wx = home ? 0 : (rnd() - .5f) * 2.6f; wy = home ? 0 : (rnd() - .5f) * 1.3f; }
            tx = wx; ty = wy;
        }
        bool corner = !idle && mx > halfW * .84f && my - offY > halfH * .78f; if (corner && !wasCorner) { blink(); nextBlink = now + .42f; } wasCorner = corner;
        float g = S->c.tracking / 100, jx = .012f * float(std::sin(now * 1.7) * std::sin(now * .63)), jy = .009f * float(std::sin(now * 1.31 + 2));
        float gy = std::tanh(tx * .85f) * .50f + jx, gp = std::tanh(ty) * .30f + jy, k = (idle ? 190 : 120) * g * g + 4, c = 2 * std::sqrt(k) * .86f, h = dt / 2;
        for (int i = 0; i < 2; i++) { vy += (k * (gy - yaw) - c * vy) * h; yaw += vy * h; vp += (k * (gp - pitch) - c * vp) * h; pitch += vp * h; }
        float dist = std::hypot(mx, my * 1.5f), near_ = idle ? .5f : std::clamp((dist - .35f) / 1.9f, 0.f, 1.f);
        bool hov = !idle && S->c.squint && std::fabs(mx) < .95f && std::fabs(my) < .42f;
        pupil = ease(pupil, .25f + .19f * near_ + .012f * float(std::sin(now * .9)), 5, dt); slit = ease(slit, hov ? 1 : 0, 8, dt);
        ph += dt * (hov ? 2.4f : 1) * S->c.form_speed[form] / 100;
        if (style != want(form) && blinkT < 0) blink();
        bool lit = lastMove > -50 && now - lastMove < 4;
        light = ease(light, lit ? 1.f : 0.f, lit ? 10.f : 2.6f, dt);
        smx = ease(smx, mx, 18.f, dt); smy = ease(smy, my, 18.f, dt);
        lift = ease(lift, pitch * .22f, 9, dt);
        if (now > nextBlink) { blink(); nextBlink = now + (rnd() < .18f ? .4f : 2.6f + rnd() * 5); }
        float lid = 1;
        if (blinkT >= 0) {
            blinkT += dt; const float cl = .085f, hold = .045f, op = .17f;
            lid = blinkT < cl ? 1 - blinkT / cl : blinkT < cl + hold ? 0 : std::min(1.f, (blinkT - cl - hold) / op); lid = lid * lid * (3 - 2 * lid);
            if (blinkT >= cl) { if (blinkT < cl + hold) { if (ph > 3600) ph = 20; if (gt > 3600) gt -= 3600; } /* start again while the eye is shut, so nobody sees it. Dust and rain repeat every 3600 */ if (pending >= 0) { form = pending; pending = -1; } style = want(form); }
            if (blinkT > cl + hold + op) blinkT = -1;
        }
        openBase = ease(openBase, (hov ? .66f : 1) - (idle ? .05f : 0) + pitch * .12f, 8, dt); open = openBase * lid;
        if (storm > 0) { storm = std::max(0.f, storm - dt / 1.5f); if (now > stormSwap && storm > .25f && S->c.form == 0) { int n = form; do n = (n + 1) % 5; while (n != form && !S->c.form_on[n]); form = n; style = want(form); stormSwap = now + .34f; } }
        for (auto& s : shocks) if (now - s.at > 3) s.on = 0;
        if (!trailInit) { prevMx = mx; prevMy = my; trailInit = true; }
        float mv = std::hypot(mx - prevMx, my - prevMy); prevMx = mx; prevMy = my;
        for (auto& tr : trail) { tr.age += dt; if (tr.age > .65f) tr.on = 0; }
        trailAt += dt;
        if (!idle && (mv > .022f || (trailAt > .06f && mv > .005f))) {
            trailAt = 0; for (int i = 7; i > 0; i--) trail[i] = trail[i - 1];
            trail[0] = {mx, my, 0, std::clamp(mv * 18.f, .2f, 1.f)};
        }
        emitT += dt;
        if (cfx == 3 && emitT > .14f) {
            emitT = 0; float sx = eyeOn ? (rnd() - .5f) * 1.5f : (rnd() * 1.6f - 1) * hw, sy = eyeOn ? (rnd() < .5f ? .42f : -.34f) : py + (rnd() * 1.4f - .8f) * hh;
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
        worlds(dt, idle, mv);
        auto& t = S->col[theme()]; for (int i = 0; i < 9; i++) col[i] = ease(col[i], t[i], 7, dt);
    }
    std::array<float, 4> controls() const { return S->c.ctrl[form]; }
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
