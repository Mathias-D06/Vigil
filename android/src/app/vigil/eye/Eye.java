package app.vigil.eye;

import java.util.*;

/** How the eye behaves: gaze, blinks, forms, shockwaves. No Android or OpenGL in here, so it can be tested on its own. */
final class Eye {
    Settings S;
    float yaw, pitch, vy, vp, open, openBase, pupil = .36f, slit, storm, lift, light; double gt, ph = 20; // doubles: a float clock slows down and stops after long use
    int form, style, pending = -1;
    final Integer[] over = new Integer[5];
    float[] col;
    final float[][] shocks = new float[4][3];         // x, y, on
    final double[] shockTime = new double[4];
    private int shockAt;
    double now, lastMove = -99; float mx, my, tiltX, tiltY;
    private float blink = -1, wx, wy; private double nextBlink = 3, nextWander, stormSwap;
    private final double[] clicks = {-9, -9, -9};
    private final Random rnd;

    Eye(Settings s, long seed) { rnd = new Random(seed); S = s; form = Math.max(0, s.i("form") - 1); style = want(form); col = s.col[theme()].clone(); }

    void settings(Settings s) { settings(s, 0); }
    void settings(Settings s, int clear) {
        Settings old = S; S = s;
        for (int f = 0; f < 5; f++) {
            String k = s.key(f) + "_style";
            if ((clear & (1 << f)) != 0 || old.i(k) != s.i(k)) over[f] = null;
        }
        if (s.i("form") > 0 && form != s.i("form") - 1) blinkTo(s.i("form") - 1);
    }

    int want(int f) { return over[f] != null ? over[f] : Math.max(0, Math.min(3, S.i(S.key(f) + "_style"))); }
    int theme() { int own = S.i(S.key(form) + "_color"); return Math.max(0, Math.min(6, own > 0 ? own - 1 : S.i("theme"))); }
    void blink() { if (blink < 0) blink = 0; }
    void blinkTo(int f) { blink(); pending = f; }
    void look(float x, float y) { mx = x; my = y; lastMove = now; }
    /** The screen came on: start closed and open up. */
    void wake() { openBase = open = 0; nextBlink = now + 2.5f; nextWander = now + .8f; wx = wy = 0; }
    boolean resting() { return now - lastMove > 12 && storm == 0; }

    void tap(float x, float y) {
        look(x, y); shocks[shockAt] = new float[]{x, y, 1}; shockTime[shockAt] = now; shockAt = (shockAt + 1) % 4;
        clicks[0] = clicks[1]; clicks[1] = clicks[2]; clicks[2] = now;
        int cur = pending >= 0 ? pending : form, mode = S.i("click");
        if (mode == 1) { over[cur] = (want(cur) + 1) % 4; blink(); }
        else if (S.i("form") == 0 && mode != 3) {
            int n = cur;
            for (int i = 1; i <= 5; i++) if (S.on(S.key((cur + i) % 5) + "_on")) { n = (cur + i) % 5; break; }
            if (mode == 2) over[n] = rnd.nextInt(4);
            blinkTo(n);
        } else blink();
        if (now - clicks[0] < 1.1f) { storm = 1; stormSwap = now + .3f; }
    }

    static float ease(float a, float b, float r, float dt) { return a + (b - a) * (1 - (float) Math.exp(-r * dt)); }
    static float clamp(float x, float a, float b) { return Math.min(b, Math.max(a, x)); }

    /** offY is where the eye's centre sits, in the same units as the touch position. */
    void update(float dt, float offY) {
        now += dt; gt += dt;
        double ago = now - lastMove; boolean idle = ago > 4;
        float tx = mx, ty = my;
        if (idle) {
            if (now > nextWander) {
                nextWander = now + 1.1f + rnd.nextFloat() * 2.8f; boolean home = rnd.nextFloat() < .3f;
                wx = home ? 0 : (rnd.nextFloat() - .5f) * 2.2f; wy = home ? 0 : (rnd.nextFloat() - .5f) * 1.3f;
            }
            float k = S.f("ph_tilt") / 100, tilt = clamp((float) Math.hypot(tiltX, tiltY) * k * 2, 0, 1);
            tx = wx * (1 - tilt * .8f) + tiltX * k * 2.6f; ty = wy * (1 - tilt * .8f) + tiltY * k * 2.2f;
        }
        float g = S.f("tracking") / 100;
        float jx = .012f * (float) (Math.sin(now * 1.7) * Math.sin(now * .63)), jy = .009f * (float) Math.sin(now * 1.31 + 2);
        float gy = (float) Math.tanh(tx * .85) * .50f + jx, gp = (float) Math.tanh(ty) * .30f + jy;
        float k = (idle ? 190 : 120) * g * g + 4, c = 2 * (float) Math.sqrt(k) * .86f, h = dt / 2;
        for (int i = 0; i < 2; i++) { vy += (k * (gy - yaw) - c * vy) * h; yaw += vy * h; vp += (k * (gp - pitch) - c * vp) * h; pitch += vp * h; }
        float dist = (float) Math.hypot(mx, my * 1.5f);
        boolean hov = !idle && ago < 1.5f && S.on("squint") && Math.abs(mx) < .95f && Math.abs(my) < .42f;
        float near = idle ? .5f : clamp((dist - .35f) / 1.9f, 0, 1);
        pupil = ease(pupil, .25f + .19f * near + .012f * (float) Math.sin(now * .9), 5, dt);
        slit = ease(slit, hov ? 1 : 0, 8, dt);
        String sp = S.key(form) + "_speed";
        ph += dt * (hov ? 2.4f : 1) * (S.def.has(sp) ? S.f(sp) : 100) / 100;
        if (style != want(form) && blink < 0) blink();
        light = ease(light, ago < 2 ? 1 : 0, 3, dt);
        lift = ease(lift, pitch * .22f, 9, dt);
        if (now > nextBlink) { blink(); nextBlink = now + (rnd.nextFloat() < .18f ? .4f : 2.6f + rnd.nextFloat() * 5); }
        float lid = 1;
        if (blink >= 0) {
            blink += dt; float cl = .085f, hold = .045f, op = .17f;
            lid = blink < cl ? 1 - blink / cl : blink < cl + hold ? 0 : Math.min(1, (blink - cl - hold) / op); lid = lid * lid * (3 - 2 * lid);
            if (blink >= cl) { if (blink < cl + hold) { if (ph > 3600) ph = 20; if (gt > 3600) gt -= 3600; } if (pending >= 0) { form = pending; pending = -1; } style = want(form); }
            if (blink > cl + hold + op) blink = -1;
        }
        openBase = ease(openBase, (hov ? .66f : 1) - (idle ? .05f : 0) + pitch * .12f, 8, dt);
        open = openBase * lid;
        if (storm > 0) {
            storm = Math.max(0, storm - dt / 1.5f);
            if (now > stormSwap && storm > .25f && S.i("form") == 0) { int n = form; do n = (n + 1) % 5; while (n != form && !S.on(S.key(n) + "_on")); form = n; style = want(form); stormSwap = now + .34f; }
        }
        for (int i = 0; i < 4; i++) if (now - shockTime[i] > 1.15) shocks[i][2] = 0;
        float[] to = S.col[theme()];
        for (int i = 0; i < 9; i++) col[i] = ease(col[i], to[i], 7, dt);
    }

    /** The current form's own four controls, as the shader expects them. */
    float[] controls() {
        switch (form) {
            case 0: return new float[]{S.f("iris_detail") / 100, S.f("iris_tone") / 100, S.f("iris_size") / 100, 0};
            case 1: return new float[]{S.f("dial_width") / 100, S.i("dial_sec") == 2 ? 0 : 1, S.f("dial_glow") / 100, 0};
            case 2: return new float[]{S.f("chip_detail") / 100, 0, S.f("chip_core") / 100, 0};
            case 3: return new float[]{Math.round(S.f("gal_arms")), 7 * S.f("gal_twist") / 100, 1 + S.f("gal_tilt") / 100 * 2, 0};
            default: return new float[]{S.f("hole_angle") * (float) Math.PI / 180, S.f("hole_size") / 100, 0, 0};
        }
    }
}
