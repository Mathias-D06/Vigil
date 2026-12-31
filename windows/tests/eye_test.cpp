// Layer 0: the eye's behaviour on its own, no Windows needed. g++ -std=c++17 -Iinc -Isrc tests/eye_test.cpp -o out/eye_test && out/eye_test
#include <cstdio>
#include <fstream>
#include "eye.hpp"
static int bad = 0;
#define CHECK(x, ...) do { bool ok_ = (x); if (!ok_) bad++; printf("%s  ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); puts(""); } while (0)
static json T;
static Settings with(json j) { Settings s; s.load(T, j); return s; }
int main() { setbuf(stdout, nullptr);
    std::ifstream f("assets/tables.json"); T = json::parse(f);
    { // three days of running at 165 Hz: time must keep moving at the right speed
        Settings s = with({}); Eye e(&s, 1); double real = 0; int blinks = 0; bool shut = false; double want = 0, from = 0;
        for (long i = 0; i < 3L * 86400 * 165; i++) { e.update(1 / 165.f, 0, 2, 1); real += 1 / 165.0; if (real > 2.9 * 86400) { if (!from) { from = e.now; want = real; } bool c = e.open < .05f; if (c && !shut) blinks++; shut = c; } }
        double ran = e.now - from, should = real - want; CHECK(std::fabs(ran / should - 1) < .01, "after 3 days time runs at %.2fx", ran / should); CHECK(blinks > 1000, "still blinking after 3 days: %d blinks in 2.4 h", blinks); CHECK(e.ph < 3800 && e.gt < 3800, "animation phase stays small enough for the graphics card: %.0f, %.0f", (double)e.ph, (double)e.gt);
    }
    { // a glitch storm must not show eyes that are switched off
        Settings s = with({{"dial_on", false}, {"chip_on", false}}); bool seen = false; for (unsigned k = 0; k < 40; k++) { Eye e(&s, k); for (int i = 0; i < 900; i++) { if (i == 300 || i == 315 || i == 330) e.tap(0, 0); e.update(1 / 60.f, 0, 2, 1); seen = seen || e.form == 1 || e.form == 2; } } CHECK(!seen, "storm skips eyes that are switched off");
    }
    { // nonsense in a hand-edited or shared settings file
        Settings s = with({{"density", 0}, {"scale", 0}, {"gfx", 99}, {"form", 77}, {"iris_pupil", -4}, {"tracking", 1e30}, {"theme", "red"}, {"app", 5}}); CHECK(s.f("density") >= 100 && s.f("scale") >= 40, "density %.0f and scale %.0f held in range", s.f("density"), s.f("scale")); CHECK(s.level() <= 5 && s.i("form") <= 5 && s.i("iris_pupil") >= 0, "choices held in range");
        Eye e(&s, 1); for (int i = 0; i < 600; i++) e.update(1 / 60.f, 0, 2, 1); CHECK(std::isfinite(e.yaw) && e.form < 5, "eye still behaves: yaw %.2f", e.yaw);
    }
    { // next, repeated while the wallpaper is hidden, must land where it should
        Settings s = with({}); Eye e(&s, 1); e.next(); e.next(); e.next(); for (int i = 0; i < 60; i++) e.update(1 / 60.f, 0, 2, 1); CHECK(e.form == 3, "three nexts in a row reach form %d", e.form);
    }
    { // custom colours: "#RRGGBB", Wallpaper Engine's "r g b", and rubbish, which must leave the default alone
        auto red = [](const char* c) { return with({{"cust_a", c}}).col[6]; }; auto is = [](const std::array<float, 9>& c, float r, float g, float b) { return std::fabs(c[0] - r) + std::fabs(c[1] - g) + std::fabs(c[2] - b) < .01f; };
        CHECK(is(red("#3366FF"), .2f, .4f, 1) && is(red("0.2 0.9 0.4"), .2f, .9f, .4f) && is(red(" 2 -1 0.5 "), 1, 0, .5f), "hex and \"r g b\" colours are read, and held between 0 and 1");
        for (const char* c : {"#12345G", "#0x1234", "#-12345", "#12345", "", "red", "0.2 0.9", "0.2 0.9 x", "0.2 0.9 0.4 x", "nan 0 0"}) CHECK(is(red(c), .10f, .86f, .66f), "rubbish colour \"%s\" is ignored", c);
    }
    { // a clicked style stays through unrelated edits, and gives way to a style pick or reset even when saved JSON is unchanged
        Settings s = with({{"click", 1}, {"iris_style", 1}}), old = s; Eye e(&s, 1); e.next(); CHECK(e.want(0) == 2, "a click moves on to style %d", e.want(0));
        s = with({{"click", 1}, {"iris_style", 1}, {"bright", 15}}); e.changed(old); CHECK(e.want(0) == 2, "an unrelated slider keeps clicked style %d", e.want(0));
        old = s; s = with({{"click", 1}, {"iris_style", 1}}); e.changed(old, 1 << 0); CHECK(e.want(0) == 1, "picking the saved style again brings it back");
        e.next(); e.over[3] = 2; old = s; s = with({}); e.changed(old, 31); CHECK(e.want(0) == 0 && e.want(3) == 0, "a reset clears every clicked style");
    }
    { // the clock goes back exactly an hour, and only while the eye is shut
        Settings s = with({}); Eye e(&s, 1); e.gt = 3599.5; double was = e.gt; bool ok = false; for (int i = 0; i < 1200 && !ok; i++) { e.update(1 / 60.f, 0, 2, 1); if (e.gt < was) { ok = e.open == 0 && std::fabs(was + 1 / 60.0 - 3600 - e.gt) < 1e-6; break; } was = e.gt; } CHECK(ok, "the clock goes back an hour behind a closed lid");
    }
    { // Living Worlds settings clamp, companions, particles, trail, and multi-monitor span continuity
        Settings cl = with({{"bg_style", 99}, {"cursor_fx", -5}, {"companion", 42}});
        CHECK(cl.i("bg_style") == 7 && cl.i("cursor_fx") == 0 && cl.i("companion") == 4, "Living Worlds settings clamped: %d %d %d", cl.i("bg_style"), cl.i("cursor_fx"), cl.i("companion"));
        Settings ds = with({{"companion", 1}}); Eye de(&ds, 1);
        de.tap(.5f, .2f);
        bool dragonSpark = false; for (auto& pt : de.parts) if (pt.life > 0 && pt.kind == 1) dragonSpark = true;
        for (int i = 0; i < 120; i++) de.update(1 / 60.f, 0, 2, 1);
        CHECK(dragonSpark, "a click makes the dragon breathe sparks");
        for (auto [hw, hh] : {std::pair{2.f, 1.f}, std::pair{1.f, 2.2f}, std::pair{6.f, 1.f}}) for (int c = 1; c <= 4; c++) { // six hours each, on a wide, a tall and a very wide screen
            Settings s = with({{"companion", c}, {"world", 1}, {"world_speed", 300}}); Eye e(&s, c); bool ok = true; float far_ = 0, gap = 0;
            for (long i = 0; i < 6L * 3600 * 30; i++) { if (i % 9000 == 0) e.look(std::sin(i * .7f) * hw, std::cos(i * .3f) * hh); if (i % 9000 == 60) e.tap(e.mx, e.my); e.update(1 / 30.f, 0, hw, hh);
                for (auto& n : e.spine) { ok = ok && std::isfinite(n.x + n.y + n.z + n.w); far_ = std::max(far_, std::max(std::fabs(n.x) / e.ex, std::fabs(n.y) / e.ey)); }
                if (c == 2 || c == 4) for (int k = 0; k < 8; k++) gap = std::max(gap, std::hypot(e.spine[1 + k].x - e.spine[0].x, e.spine[1 + k].y - e.spine[0].y)); }
            CHECK(ok && far_ < 3.8f && gap < 1.1f, "creature %d stays whole and near a %.0f by %.0f screen for six hours (reach %.2f, longest leg %.2f)", c, hw * 10, hh * 10, far_, gap);
        }
        { Settings s = with({{"world", 1}, {"companion", 1}}); Eye e(&s, 1); float bend = 0; for (int i = 0; i < 3600; i++) { e.look(.4f + (i & 1) * .01f, .1f); e.update(1 / 60.f, 0, 2, 1); if (i > 300) for (int k = 2; k < 16; k++) { auto &a = e.spine[k - 2], &b = e.spine[k - 1], &c = e.spine[k]; bend = std::max(bend, std::fabs(Eye::wrap(std::atan2(a.y - b.y, a.x - b.x) - std::atan2(b.y - c.y, b.x - c.x)))); } }
          CHECK(bend > .2f && bend < .43f, "circling a still cursor the dragon curls without folding (sharpest joint %.0f degrees)", bend * 57.3f); }
        for (int c : {1, 2, 4}) { Settings s = with({{"world", 1}, {"companion", c}}); Eye e(&s, 4); int on = 0; for (int i = 0; i < 3600; i++) { e.look(9 + (i & 1) * .1f, -5); e.update(1 / 60.f, 0, 2, 1); on += i > 600 && std::fabs(e.spine[0].x) < e.ex && std::fabs(e.spine[0].y) < e.ey; }
          CHECK(on > 2700, "creature %d stays on its own screen while the cursor is on another one (%d%% of the time)", c, on * 100 / 2999); }
        { Settings s = with({{"world", 7}, {"companion", 4}}); Eye e(&s, 5); for (int i = 0; i < 60; i++) e.update(1 / 60.f, 0, 2, 1); int was = e.form; for (int i = 0; i < 4; i++) e.tap(0, 0); e.update(1 / 60.f, 0, 2, 1);
          CHECK(!e.eyeOn && e.form == was && e.pending < 0 && e.storm == 0 && e.spine[9].z > .5f, "with the eye away a click makes the scorpion strike (%.2f) and changes no eye", e.spine[9].z);
          Settings old = s; s = with({{"world", 7}, {"companion", 4}, {"eye_show", true}}); e.changed(old); e.tap(0, 0); CHECK(e.eyeOn && e.pending >= 0, "with the eye back, a click changes it again"); }
        for (float hz : {30.f, 60.f, 240.f}) for (int every : {1, 2}) for (float speed : {1.f, 3.f}) { // the same stroke over a dandelion, on slow and fast displays, and with a mouse that reports only every second frame
            Settings s = with({{"world", 6}, {"bg_style", 6}}); Eye e(&s, 6); e.nextPuff = 99; e.update(1 / hz, 0, 2, 1); float x = e.heads[1][0] * e.ex, y = e.heads[1][1] * e.ey; bool blown = false; e.look((x - .6f) * e.wu, y * e.wu); e.update(1 / hz, 0, 2, 1); e.puffs[1].grow = 1; e.puffs[1].age = -1;
            int n = 0; for (float at = -.6f; at < .6f; at += speed / hz) { if (n++ % every == 0) e.look((x + at) * e.wu, y * e.wu); e.update(1 / hz, 0, 2, 1); blown |= e.puffs[1].age >= 0; }
            CHECK(blown == (speed > 2), "a %s stroke at %.0f Hz, cursor every %d, %s the seeds", speed > 2 ? "quick" : "slow", hz, every, speed > 2 ? "blows" : "leaves"); }
        { Settings s = with({{"world", 6}, {"bg_style", 6}}); Eye e(&s, 6); e.update(1 / 60.f, 0, 2, 1); e.tap(e.heads[1][0] * e.ex * e.wu, e.heads[1][1] * e.ey * e.wu); bool blown = e.puffs[1].grow == 0 && e.puffs[1].age == 0 && e.puffs[0].grow == 1; for (int i = 0; i < 60 * 9; i++) { e.nextPuff = 99; e.update(1 / 60.f, 0, 2, 1); }
          CHECK(blown && e.puffs[1].grow == 1 && e.puffs[1].age == -1, "a click blows one dandelion and it grows back in nine seconds"); int n = 0; e.nextPuff = 1; for (int i = 0; i < 60 * 120; i++) { e.update(1 / 60.f, 0, 2, 1); for (auto& p : e.puffs) n += p.age == 0; } CHECK(n >= 4, "left alone, the wind takes one now and then (%d in two minutes)", n); }
        Settings fs = with({{"companion", 3}, {"cursor_fx", 3}}); Eye fe(&fs, 3);
        fe.look(-.8f, .1f); fe.update(1 / 60.f, 0, 2, 1); fe.look(.6f, .4f); fe.update(1 / 60.f, 0, 2, 1);
        bool trailOn = fe.trail[0].on > 0;
        for (int i = 0; i < 60; i++) fe.update(1 / 60.f, 0, 2, 1);
        bool ffOk = true; for (auto& n : fe.spine) if (!std::isfinite(n.x) || !std::isfinite(n.y)) ffOk = false;
        bool windSeed = false; for (auto& pt : fe.parts) if (pt.life > 0 && pt.kind == 0) windSeed = true;
        bool trailDecayed = true; for (auto& tr : fe.trail) if (tr.on > 0) trailDecayed = false;
        CHECK(ffOk && windSeed && trailOn && trailDecayed, "fireflies orbit, wind spawns seeds, trail activates and decays");
        SpanBox virt{0, -420, 3000, 1500}, m1{0, 0, 1920, 1080}, m2{1920, -420, 3000, 1500};
        SpanSlice s1 = spanSlice(virt, m1, 115, 12), s2 = spanSlice(virt, m2, 115, 12);
        float m1Eye = std::min(1920 * .385f, 1080 * .62f) * 1.15f, m2Eye = std::min(1080 * .385f, 1920 * .62f) * 1.15f;
        float ex1 = (960.f / m1Eye) * s1.viewScale + s1.viewOffX, ey1 = (540.f / m1Eye) * s1.viewScale + s1.viewOffY + s1.posY;
        float ex2 = (-540.f / m2Eye) * s2.viewScale + s2.viewOffX, ey2 = (540.f / m2Eye) * s2.viewScale + s2.viewOffY + s2.posY;
        CHECK(std::fabs(ex1 - ex2) < 1e-4f && std::fabs(ey1 - ey2) < 1e-4f, "spanSlice seam matches across landscape+portrait (dx %.6f, dy %.6f)", ex1 - ex2, ey1 - ey2);
    }
    { // a look for each display: its own settings, everybody's quality, and nothing left over from the look for all displays
        json all = {{"world", 4}, {"bg_style", 4}, {"chars", 3}, {"gfx", 2}, {"fps", 1}, {"app", {{"battery", 1}}}, {"displays", {{"B", {{"world", 5}, {"bg_style", 5}, {"gfx", 4}}}, {"C", json::object()}}}};
        json a = lookFor(all, "A"), b = lookFor(all, "B"), c = lookFor(all, "C");
        CHECK(!ownLook(all, "A") && a["world"] == 4 && a["chars"] == 3 && !a.contains("displays"), "a display that was never changed follows the look for all displays");
        CHECK(ownLook(all, "B") && b["world"] == 5 && !b.contains("chars") && b["gfx"] == 2 && b["fps"] == 1 && b["app"]["battery"] == 1, "a display's own look replaces the shared one, but not quality, frame rate or app settings");
        CHECK(ownLook(all, "C") && !c.contains("world") && c["gfx"] == 2, "an empty look of its own is the original eye, not the shared look");
        all["app"]["span"] = 1; CHECK(!ownLook(all, "B") && lookFor(all, "B")["world"] == 4, "one picture across every display uses the shared look");
        for (json bad_ : {json(5), json::array(), json("x"), json{{"B", 7}}}) { json j = {{"world", 4}, {"displays", bad_}}; CHECK(!ownLook(j, "B") && lookFor(j, "B")["world"] == 4, "rubbish in place of display looks is ignored: %s", bad_.dump().c_str()); }
        json old = {{"app", {{"off", {"\\\\.\\DISPLAY2", "elsewhere"}}}}}; stableIds(old, {{"\\\\.\\DISPLAY1", "mon-one"}, {"\\\\.\\DISPLAY2", "mon-two"}}); CHECK(old["app"]["off"] == json({"mon-two", "elsewhere"}), "a display switched off by an older Vigil stays off: %s", old["app"]["off"].dump().c_str());
        json none = {{"app", {{"off", 3}}}}; stableIds(none, {{"x", "y"}}); json empty = json::object(); stableIds(empty, {{"x", "y"}}); CHECK(none["app"]["off"] == 3 && empty.empty(), "and a file without that list is left alone");
    }
    { // the eye picked in the settings window is there after a restart, and changing it moves to it
        Settings s = with({{"eye", 3}}), old = s; Eye e(&s, 1); CHECK(e.form == 3, "starts with the eye that was picked: %d", e.form); s = with({{"eye", 1}}); e.changed(old); for (int i = 0; i < 60; i++) e.update(1 / 60.f, 0, 2, 1); CHECK(e.form == 1, "picking another moves to it: %d", e.form);
        s = with({{"eye", 3}, {"form", 2}}); Eye p(&s, 1); CHECK(p.form == 1, "always show this eye still wins"); for (json v : {json(99), json(-4), json("x")}) { s = with({{"eye", v}}); Eye q(&s, 1); CHECK(q.form >= 0 && q.form < 5, "rubbish eye %s is held in range", v.dump().c_str()); }
    }
    { // full speed by default when the desktop is showing: no idle drop and no battery throttle
        Settings s = with({}); CHECK(!s.c.gfx_idle && s.c.battery == 2 && s.c.fps == 7, "defaults keep full speed: idle=%d battery=%d fps=%d", s.c.gfx_idle, s.c.battery, s.c.fps);
    }
    printf("%d failed\n", bad); return bad != 0;
}
