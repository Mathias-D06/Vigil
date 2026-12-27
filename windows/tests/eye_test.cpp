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
    printf("%d failed\n", bad); return bad != 0;
}
