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
        CHECK(cl.i("bg_style") == 4 && cl.i("cursor_fx") == 0 && cl.i("companion") == 3, "Living Worlds settings clamped: %d %d %d", cl.i("bg_style"), cl.i("cursor_fx"), cl.i("companion"));
        Settings ds = with({{"companion", 1}}); Eye de(&ds, 1);
        de.tap(.5f, .2f);
        bool dragonSpark = false; for (auto& pt : de.parts) if (pt.life > 0 && pt.kind == 1) dragonSpark = true;
        for (int i = 0; i < 120; i++) de.update(1 / 60.f, 0, 2, 1);
        bool dragonOk = true; for (auto& n : de.spine) if (!std::isfinite(n.x) || !std::isfinite(n.y) || !std::isfinite(n.z) || !std::isfinite(n.w)) dragonOk = false;
        CHECK(dragonOk && dragonSpark, "dragon updates 16 finite spine nodes and tap emits fire sparks");
        Settings ss = with({{"companion", 2}}); Eye se(&ss, 2);
        for (int i = 0; i < 120; i++) se.update(1 / 60.f, 0, 2, 1);
        CHECK(se.spine[0].w > 0 && std::fabs(se.spine[1].y - 1.35f) < 1e-4f, "spider advances walk phase (%.2f) and anchors silk (%.2f)", se.spine[0].w, se.spine[1].y);
        float top = 0; for (int i = 0; i < 36000; i++) { se.update(1 / 60.f, 0, 2, 1); top = std::max(top, se.spine[0].w); }
        CHECK(top > 3 && top < 6.3f, "the spider's walk phase starts again every turn (highest %.2f)", top);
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
    printf("%d failed\n", bad); return bad != 0;
}
