package app.vigil.eye;

import org.json.*;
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
    double now, lastMove = -99; float mx, my, smx, smy, tiltX, tiltY, swipeOff; private boolean smInit; private float lastPageOff = -1;
    private float blink = -1, wx, wy; private double nextBlink = 3, nextWander, stormSwap;
    private final double[] clicks = {-9, -9, -9};
    private final Random rnd;
    private final float[] ctrl = new float[4];
    private final int[] busy = new int[2];
    final float[][] trail = new float[8][4], parts = new float[24][7], spine = new float[16][4]; // trail: x, y, age, on. parts: x, y, vx, vy, life, longest life, kind. spine: x, y, z, w
    private float prevMx, prevMy, emitT, trailAt, speed; /* speed of the finger, evened out as it is reported less often than the screen refreshes */ private boolean moved; private int initComp = -1;
    // living worlds, as in the main engine. Creatures and flowers live in world units: the middle is 0,0 and the shorter half of the screen is 1, so they use the whole screen whatever its shape
    final float[][] heads = new float[3][3], puffs = {{1, 0, -1, 1}, {1, 0, -1, 1}, {1, 0, -1, 1}}, feet = new float[8][5]; // puffs: dx, dy, age, grown. feet: from x, y, to x, y, how far
    private final float[][][] rest = new float[5][4][2]; private final float[][] walk = new float[5][4]; // speed, turn, step, stop
    float hw = .8f, hh = 1.7f, py, wu = 1, ex = 1, ey = 1, turn, strike, curl = 1, nextPuff = 9; private float goalX, goalY, goalWait; double wc; // wu: a world unit in eye units; ex, ey: half the screen in world units; wc: the worlds' own clock
    private int cfx, comp, bg; private float wsize = 1, wspeed = 1; boolean eyeOn = true;

    Eye(Settings s, long seed) { rnd = new Random(seed); S = s; form = s.i("form") > 0 ? s.i("form") - 1 : s.eye; style = want(form); col = s.col[theme()].clone(); read();
        for (float[] t : trail) t[2] = 9;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) heads[i][j] = (float) s.heads.optJSONArray(i).optDouble(j);
        for (int c = 0; c < 5; c++) {
            JSONObject w = s.walk.optJSONObject("" + c); if (w == null) continue; String[] k = {"v", "turn", "step", "stop"};
            for (int i = 0; i < 4; i++) { walk[c][i] = (float) w.optDouble(k[i]); for (int j = 0; j < 2; j++) rest[c][i][j] = (float) w.optJSONArray("rest").optJSONArray(i).optDouble(j); }
        }
    }
    private void read() { cfx = S.i("cursor_fx"); comp = S.i("companion"); bg = S.i("bg_style"); wsize = S.f("world_size") / 100; wspeed = S.f("world_speed") / 100; eyeOn = S.i("world") == 0 || S.on("eye_show"); } // kept, as these are needed every frame
    /** How much room there is: the eye's height and half the screen, in eye units. */
    void room(float offY, float halfW, float halfH) { hw = halfW; hh = halfH; py = offY; wu = Math.max(1e-3f, Math.min(hw, hh) * wsize); ex = hw / wu; ey = hh / wu; }

    void settings(Settings s) { settings(s, 0); }
    void settings(Settings s, int clear) {
        Settings old = S; S = s; boolean wasEyeOn = eyeOn;
        for (int f = 0; f < 5; f++) {
            String k = s.styleKey[f];
            if ((clear & (1 << f)) != 0 || old.i(k) != s.i(k)) over[f] = null;
        }
        if (s.i("form") > 0) { if (form != s.i("form") - 1) blinkTo(s.i("form") - 1); }
        else if (old.eye != s.eye) blinkTo(s.eye);
        read(); room(py, hw, hh);
        if (!wasEyeOn && eyeOn) wake();
    }

    int want(int f) { return over[f] != null ? over[f] : Math.max(0, Math.min(3, S.i(S.styleKey[f]))); }
    int theme() { int own = S.i(S.colorKey[form]); return Math.max(0, Math.min(6, own > 0 ? own - 1 : S.i("theme"))); }
    void blink() { if (blink < 0) blink = 0; }
    void blinkTo(int f) { blink(); pending = f; }
    void look(float x, float y) { mx = x; my = y; if (!smInit) { smx = x; smy = y; smInit = true; } lastMove = now; }
    void touchDown(float x, float y) { mx = prevMx = x; my = prevMy = y; speed = 0; moved = true; if (!smInit) { smx = x; smy = y; smInit = true; } lastMove = now; }
    void pageSwipe(float xOff) {
        if (lastPageOff < 0) { lastPageOff = xOff; return; }
        float d = xOff - lastPageOff; lastPageOff = xOff;
        if (Math.abs(d) > .0005f) swipeOff = clamp(swipeOff + d * 2.2f, -1.2f, 1.2f);
    }
    /** The screen came on: start closed and open up. */
    void wake() { openBase = open = 0; swipeOff = 0; lastPageOff = -1; nextBlink = now + 2.5f; nextWander = now + .8f; wx = wy = 0; }
    boolean resting() { return now - lastMove > 12 && storm == 0; }

    void tap(float x, float y) {
        look(x, y); float[] s = shocks[shockAt]; s[0] = x; s[1] = y; s[2] = 1; shockTime[shockAt] = now; shockAt = (shockAt + 1) % 4;
        syncComp(); float qx = x / wu, qy = (y - py) / wu;
        if (comp == 1) { // the dragon breathes fire at the tap
            float[] h = spine[0]; float hx = h[0] + cos(h[2]) * .22f, hy = h[1] + sin(h[2]) * .22f; double a0 = Math.atan2(qy - hy, qx - hx);
            for (int i = 0; i < 14; i++) { double a = a0 + (rnd.nextFloat() - .5f) * .7f; float sp = (.7f + rnd.nextFloat() * 1.9f) * wu; spawn(hx * wu, hy * wu + py, cos(a) * sp, sin(a) * sp, .55f + rnd.nextFloat() * .65f, 1); }
        }
        if (comp == 4) strike = 1.6f;
        if (bg == 6) for (int i = 0; i < 3; i++) if (Math.hypot(heads[i][0] * ex - qx, heads[i][1] * ey - qy) < heads[i][2] + .35f) blow(i, qx, qy);
        if (cfx == 3) for (int i = 0; i < 6; i++) {
            float sx = (rnd.nextFloat() - .5f) * 1.4f, sy = rnd.nextFloat() < .5f ? .38f : -.30f, dx = sx - x, dy = sy - y, l = Math.max(1e-4f, (float) Math.hypot(dx, dy));
            spawn(sx, sy, dx / l * .9f + (rnd.nextFloat() - .5f) * .3f, dy / l * .5f + .25f + rnd.nextFloat() * .3f, 1.8f + rnd.nextFloat() * 1.4f, 0);
        }
        if (!eyeOn) return; // with the eye away, a tap belongs to the scene
        clicks[0] = clicks[1]; clicks[1] = clicks[2]; clicks[2] = now;
        int cur = pending >= 0 ? pending : form, mode = S.i("click");
        if (mode == 1) { over[cur] = (want(cur) + 1) % 4; blink(); }
        else if (S.i("form") == 0 && mode != 3) {
            int n = cur;
            for (int i = 1; i <= 5; i++) if (S.on(S.onKey[(cur + i) % 5])) { n = (cur + i) % 5; break; }
            if (mode == 2) over[n] = rnd.nextInt(4);
            blinkTo(n);
        } else blink();
        if (now - clicks[0] < 1.1f) { storm = 1; stormSwap = now + .3f; }
    }

    private static float cos(double a) { return (float) Math.cos(a); }
    private static float sin(double a) { return (float) Math.sin(a); }
    private static float wrap(double a) { return (float) (a - 2 * Math.PI * Math.rint(a / (2 * Math.PI))); }
    private void spawn(float x, float y, float vx, float vy, float life, int kind) {
        int pick = -1; for (int i = 0; i < 24 && pick < 0; i++) if (parts[i][4] <= 0) pick = i;
        float[] p = parts[pick < 0 ? rnd.nextInt(24) : pick]; p[0] = x; p[1] = y; p[2] = vx; p[3] = vy; p[4] = life; p[5] = life; p[6] = kind;
    }
    private void node(int i, float x, float y, float z, float w) { float[] n = spine[i]; n[0] = x; n[1] = y; n[2] = z; n[3] = w; }
    private float restX(int i) { float[] b = spine[0], r = rest[comp][i % 4]; return b[0] + cos(b[2]) * r[0] - sin(b[2]) * r[1] * (i < 4 ? 1 : -1); }
    private float restY(int i) { float[] b = spine[0], r = rest[comp][i % 4]; return b[1] + sin(b[2]) * r[0] + cos(b[2]) * r[1] * (i < 4 ? 1 : -1); }
    private void syncComp() {
        if (initComp == comp) return;
        initComp = comp; goalWait = strike = 0;
        if (comp == 1) { turn = 0; for (int i = 0; i < 16; i++) node(i, -ex * .2f - i * .155f, .1f, 0, .074f * (1 - .74f * (float) Math.pow(i / 15.0, 1.5))); }
        else if (comp == 2 || comp == 4) { node(0, -ex * .45f, ey * .25f, -.4f, 0); for (int i = 0; i < 8; i++) { float[] f = feet[i]; f[0] = f[2] = restX(i); f[1] = f[3] = restY(i); f[4] = 1; } }
        else if (comp == 3) for (int i = 0; i < 16; i++) node(i, cos(i * .39) * ex * .8f, sin(i * .39) * ey * .7f, 1, .02f);
    }
    private void blow(int i, float x, float y) {
        float[] p = puffs[i]; if (p[3] < .6f) return; float dx = heads[i][0] * ex - x, dy = heads[i][1] * ey - y, l = (float) Math.hypot(dx, dy);
        p[0] = l > .01f ? dx / l : 1; p[1] = l > .01f ? dy / l : 0; p[2] = p[3] = 0;
    }
    private void worlds(float dt, boolean idle, float mv) {
        float qx = mx / wu, qy = (my - py) / wu; float[] h = spine[0]; if (dt > 0) speed += (mv / dt - speed) * (1 - (float) Math.exp(-dt / .04f)); final boolean quick = speed > 1.8f * wu; dt *= wspeed; wc += dt; syncComp();
        if (comp == 1) { // the dragon steers like a swimmer: it can only turn so fast
            boolean free = idle || Math.abs(qx) > ex || Math.abs(qy) > ey;
            float gx = free ? cos(wc * .23) * ex * .74f : qx, gy = free ? sin(wc * .37) * ey * .56f : qy, far = (float) Math.hypot(gx - h[0], gy - h[1]), d = wrap(Math.atan2(gy - h[1], gx - h[0]) - turn);
            turn = wrap(turn + clamp(d * 2, -1.6f, 1.6f) * dt); h[2] = turn + .34f * sin(wc * 2.2); float v = (.60f + .35f * clamp(far - .3f, 0, 1)) * dt; h[0] += cos(h[2]) * v; h[1] += sin(h[2]) * v;
            for (int i = 1; i < 16; i++) { float[] p = spine[i - 1], c = spine[i]; c[2] = p[2] + clamp(wrap(Math.atan2(p[1] - c[1], p[0] - c[0]) - p[2]), -.42f, .42f); c[0] = p[0] - cos(c[2]) * .155f; c[1] = p[1] - sin(c[2]) * .155f; } // each joint only bends so far, or a tight turn folds the body flat on itself
        } else if (comp == 2 || comp == 4) { // spider and scorpion: feet stay where they are put until the body has moved on
            float[] w = walk[comp];
            if (!idle) { goalX = clamp(qx, -ex, ex); goalY = clamp(qy, -ey, ey); }
            else if ((goalWait -= dt) <= 0) { goalWait = 2.5f + rnd.nextFloat() * 4; goalX = (rnd.nextFloat() * 2 - 1) * ex * .8f; goalY = (rnd.nextFloat() * 2 - 1) * ey * .75f; }
            float dx = goalX - h[0], dy = goalY - h[1], far = (float) Math.hypot(dx, dy), d = wrap(Math.atan2(dy, dx) - h[2]), stop = idle ? .08f : w[3];
            if (far > stop * .6f) h[2] = wrap(h[2] + clamp(d * 4, -w[1], w[1]) * dt);
            float v = w[0] * clamp((far - stop) * 4, 0, 1) * Math.max(0, cos(d)) * dt; h[0] += cos(h[2]) * v; h[1] += sin(h[2]) * v;
            busy[0] = busy[1] = 0; for (int i = 0; i < 8; i++) if (feet[i][4] < 1) busy[(i + (i >> 2)) % 2]++;
            for (int i = 0; i < 8; i++) {
                float[] f = feet[i]; int g = (i + (i >> 2)) % 2;
                if (f[4] >= 1) {
                    float rx = restX(i), ry = restY(i), ox = rx - f[2], oy = ry - f[3], o = (float) Math.hypot(ox, oy);
                    if (o > w[2] && busy[1 - g] == 0 || o > w[2] * 2.4f) { f[0] = f[2]; f[1] = f[3]; f[2] = rx + ox / o * w[2] * .7f; f[3] = ry + oy / o * w[2] * .7f; f[4] = 0; busy[g]++; }
                } else f[4] = Math.min(1, f[4] + dt * 7);
                float e = f[4] * f[4] * (3 - 2 * f[4]); node(1 + i, f[0] + (f[2] - f[0]) * e, f[1] + (f[3] - f[1]) * e, sin(f[4] * Math.PI), 0);
            }
            strike = ease(strike, 0, 2.2f, dt); curl = ease(curl, Math.sin(wc * .21) >= 0 ? 1 : -1, 1.5f, dt); spine[9][2] = clamp(strike, 0, 1); spine[9][3] = curl;
        } else if (comp == 3) for (int i = 0; i < 16; i++) {
            double a = wc * (.22 + (i % 5) * .08) + i * 1.91; float tx = cos(a) * ex * (.55f + (i % 4) * .13f), ty = sin(a * .85 + i * .7) * ey * (.45f + (i % 3) * .17f);
            if (!idle) { float dx = tx - qx, dy = ty - qy, d = (float) Math.hypot(dx, dy); if (d < .65f) { float q = (.65f - d) * .75f / (d + .08f); tx += dx * q; ty += dy * q; } }
            float[] f = spine[i]; node(i, ease(f[0], tx, 2.2f, dt), ease(f[1], ty, 2.2f, dt), .35f + .65f * (.5f + .5f * sin(wc * (2.2 + (i % 4) * .6) + i * 2.7)), .018f + (i % 3) * .007f);
        }
        if (bg != 6) return; // dandelions: a quick stroke or a tap blows them, and they grow back
        for (int i = 0; i < 3; i++) {
            float[] p = puffs[i]; if (p[2] >= 0 && (p[2] += dt) > 8) p[2] = -1; if (p[2] < 0 || p[2] > 3.5f) p[3] = Math.min(1, p[3] + dt / 5);
            if (!idle && quick && Math.hypot(heads[i][0] * ex - qx, heads[i][1] * ey - qy) < heads[i][2]) blow(i, qx, qy);
        }
        if ((nextPuff -= dt) <= 0) { nextPuff = 14 + rnd.nextFloat() * 16; int i = rnd.nextInt(3); blow(i, heads[i][0] * ex - 1, heads[i][1] * ey - .2f); }
    }
    /** The trail behind the finger, and the drifting seeds and sparks. */
    private float effects(float dt, boolean idle) {
        if (!moved) { prevMx = mx; prevMy = my; moved = true; }
        float mv = (float) Math.hypot(mx - prevMx, my - prevMy); prevMx = mx; prevMy = my;
        for (float[] t : trail) { t[2] += dt; if (t[2] > .65f) t[3] = 0; }
        trailAt += dt;
        if (!idle && (mv > .022f || trailAt > .06f && mv > .005f)) { trailAt = 0; float[] t = trail[7]; System.arraycopy(trail, 0, trail, 1, 7); trail[0] = t; t[0] = mx; t[1] = my; t[2] = 0; t[3] = clamp(mv * 18, .2f, 1); }
        emitT += dt;
        if (cfx == 3 && emitT > .14f) {
            emitT = 0; float x = eyeOn ? (rnd.nextFloat() - .5f) * 1.5f : (rnd.nextFloat() * 1.6f - 1) * hw, y = eyeOn ? (rnd.nextFloat() < .5f ? .42f : -.34f) : py + (rnd.nextFloat() * 1.4f - .8f) * hh;
            spawn(x, y, .28f + rnd.nextFloat() * .35f, .06f + (rnd.nextFloat() - .3f) * .3f, 2.2f + rnd.nextFloat() * 1.6f, 0);
        }
        for (float[] p : parts) {
            if (p[4] <= 0) continue;
            p[4] -= dt; if (p[4] <= 0) { p[4] = 0; continue; }
            boolean seed = p[6] == 0;
            if (seed) {
                float dx = p[0] - mx, dy = p[1] - my, d = (float) Math.hypot(dx, dy);
                if (!idle && d < .9f) { float f = (1 - d / .9f) * 1.4f * dt / (d + .15f); p[2] += dx * f; p[3] += dy * f; }
                p[2] += sin(now * 1.5 + p[1] * 3) * .12f * dt;
            }
            p[3] += (seed ? .08f : .45f) * dt; float drag = (float) Math.exp((seed ? -.55f : -1.9f) * dt); p[2] *= drag; p[3] *= drag;
            p[0] += p[2] * dt; p[1] += p[3] * dt;
        }
        return mv;
    }

    static float ease(float a, float b, float r, float dt) { return a + (b - a) * (1 - (float) Math.exp(-r * dt)); }
    static float clamp(float x, float a, float b) { return Math.min(b, Math.max(a, x)); }

    /** offY is where the eye's centre sits; halfW and halfH are half the screen. All in the same units as the touch position. */
    void update(float dt, float offY, float halfW, float halfH) {
        room(offY, halfW, halfH);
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
        tx += swipeOff;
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
        String sp = S.speedKey[form];
        ph += dt * (hov ? 2.4f : 1) * (S.def.has(sp) ? S.f(sp) : 100) / 100;
        if (style != want(form) && blink < 0) blink();
        boolean lit = ago < 2.2;
        light = ease(light, lit ? 1 : 0, lit ? 10 : 2.6f, dt);
        smx = ease(smx, mx, 18, dt); smy = ease(smy, my, 18, dt);
        swipeOff = ease(swipeOff, 0, 5.5f, dt); if (Math.abs(swipeOff) < 1e-4f) swipeOff = 0;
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
            if (now > stormSwap && storm > .25f && S.i("form") == 0) { int n = form; do n = (n + 1) % 5; while (n != form && !S.on(S.onKey[n])); form = n; style = want(form); stormSwap = now + .34f; }
        }
        for (int i = 0; i < 4; i++) if (now - shockTime[i] > 3) shocks[i][2] = 0;
        worlds(dt, idle, effects(dt, idle));
        float[] to = S.col[theme()];
        for (int i = 0; i < 9; i++) col[i] = ease(col[i], to[i], 7, dt);
    }

    /** The current form's own four controls, as the shader expects them. */
    float[] controls() {
        switch (form) {
            case 0: ctrl[0] = S.f("iris_detail") / 100; ctrl[1] = S.f("iris_tone") / 100; ctrl[2] = S.f("iris_size") / 100; ctrl[3] = 0; break;
            case 1: ctrl[0] = S.f("dial_width") / 100; ctrl[1] = S.i("dial_sec") == 2 ? 0 : 1; ctrl[2] = S.f("dial_glow") / 100; ctrl[3] = 0; break;
            case 2: ctrl[0] = S.f("chip_detail") / 100; ctrl[1] = 0; ctrl[2] = S.f("chip_core") / 100; ctrl[3] = 0; break;
            case 3: ctrl[0] = Math.round(S.f("gal_arms")); ctrl[1] = 7 * S.f("gal_twist") / 100; ctrl[2] = 1 + S.f("gal_tilt") / 100 * 2; ctrl[3] = 0; break;
            default: ctrl[0] = S.f("hole_angle") * (float) Math.PI / 180; ctrl[1] = S.f("hole_size") / 100; ctrl[2] = 0; ctrl[3] = 0; break;
        }
        return ctrl;
    }
}
