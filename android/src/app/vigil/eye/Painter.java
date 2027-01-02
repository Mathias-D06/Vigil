package app.vigil.eye;

import android.graphics.*;
import android.opengl.GLUtils;
import org.json.JSONObject;
import java.nio.*;
import java.util.*;
import static android.opengl.GLES30.*;

/** Draws the eye with OpenGL ES 3, using the same four passes as the PC version: picture, characters, glow, screen. */
final class Painter {
    private static final class Target { final int t, f; int w, h; Target(int t, int f) { this.t = t; this.f = f; } }
    private static final class Prog {
        final int id; final Map<String, Integer> u = new HashMap<>();
        Prog(int id) { this.id = id; }
        int u(String n) { Integer v = u.get(n); if (v == null) u.put(n, v = glGetUniformLocation(id, n)); return v; }
    }
    private static final int[] ATT0 = {GL_COLOR_ATTACHMENT0};
    private final String sceneSrc; private final Map<Integer, Prog> scenes = new LinkedHashMap<>(16, .75f, true);
    private int lastSceneKey = -1; private Prog lastScene;
    private final Prog cells, bloom, compose, copy; private final int atlas, ink; private final boolean half; private int flip;
    private final Target pic, out, cell[] = new Target[2], down[] = new Target[5], up[] = new Target[4];
    private final float[] bufShock = new float[16], bufHead = new float[24], bufSpine = new float[64], bufTrail = new float[32], bufPart = new float[96];
    private TimeZone tz = TimeZone.getDefault(); private long tzAt;
    int sw, sh, W, H, cw, ch, cols, rows, N, subX = 2, subY = 2, order; boolean shape, ok;

    Painter(String sceneSrc, String cellsSrc, String bloomSrc, String composeSrc) {
        this.sceneSrc = sceneSrc; cells = new Prog(program(cellsSrc)); bloom = new Prog(program(bloomSrc)); compose = new Prog(program(composeSrc));
        copy = new Prog(program("#version 300 es\nprecision highp float;uniform sampler2D uTex;uniform vec2 uPx;out vec4 o;void main(){o=texture(uTex,gl_FragCoord.xy/uPx);}"));
        int[] t = new int[15], f = new int[13]; glGenTextures(15, t, 0); glGenFramebuffers(13, f, 0); Target[] all = new Target[13]; for (int i = 0; i < 13; i++) all[i] = new Target(t[i], f[i]);
        pic = all[0]; out = all[1]; System.arraycopy(all, 2, cell, 0, 2); System.arraycopy(all, 4, down, 0, 5); System.arraycopy(all, 9, up, 0, 4); atlas = t[13]; ink = t[14];
        glGenVertexArrays(1, t, 0); glBindVertexArray(t[0]);
        String e = glGetString(GL_EXTENSIONS); boolean can = e != null && (e.contains("GL_EXT_color_buffer_float") || e.contains("GL_EXT_color_buffer_half_float")); // 16-bit colour avoids banding
        if (can) { size(pic, 4, 4, true, GL_RGBA16F); can = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; } half = can;
    }

    private static void size(Target o, int w, int h, boolean linear, int fmt) {
        int type = fmt == GL_RGBA16F ? GL_HALF_FLOAT : fmt == GL_RGB10_A2 ? GL_UNSIGNED_INT_2_10_10_10_REV : GL_UNSIGNED_BYTE;
        o.w = w; o.h = h; bind(0, o.t); glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, GL_RGBA, type, null); param(linear ? GL_LINEAR : GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, o.f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, o.t, 0); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    }
    private static void bind(int n, int t) { glActiveTexture(GL_TEXTURE0 + n); glBindTexture(GL_TEXTURE_2D, t); }

    private static int program(String fs) {
        int p = glCreateProgram();
        String vs = "#version 300 es\nvoid main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0,1);}";
        for (int i = 0; i < 2; i++) {
            int s = glCreateShader(i == 0 ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER); int[] r = new int[1];
            glShaderSource(s, i == 0 ? vs : fs); glCompileShader(s); glGetShaderiv(s, GL_COMPILE_STATUS, r, 0);
            if (r[0] == 0) throw new RuntimeException("Shader: " + glGetShaderInfoLog(s));
            glAttachShader(p, s); glDeleteShader(s); // it goes together with the program
        }
        int[] r = new int[1]; glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, r, 0);
        if (r[0] == 0) throw new RuntimeException("Link: " + glGetProgramInfoLog(p));
        return p;
    }

    /** The scene shader for just the background, companion, cursor effect and eye in use: all of them in one take far longer to build. */
    private Prog scene(Settings S, boolean eye) {
        int key = (S.i("bg_style") & 15) | ((S.i("companion") & 15) << 4) | ((S.i("cursor_fx") & 15) << 8) | (eye ? 1 << 12 : 0);
        if (key == lastSceneKey && lastScene != null) return lastScene;
        Prog p = scenes.get(key);
        if (p == null) {
            String defs = "\n#define BG " + S.i("bg_style") + "\n#define COMP " + S.i("companion") + "\n#define CFX " + S.i("cursor_fx") + "\n#define EYE " + eye + "\n";
            int n = sceneSrc.indexOf('\n');
            scenes.put(key, p = new Prog(program(sceneSrc.substring(0, n) + defs + sceneSrc.substring(n + 1))));
            if (scenes.size() > 12) { Iterator<Prog> old = scenes.values().iterator(); Prog ev = old.next(); glDeleteProgram(ev.id); old.remove(); if (ev == lastScene) { lastScene = null; lastSceneKey = -1; } }
        }
        lastSceneKey = key; lastScene = p; return p;
    }

    private static void param(int filter) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void layout(Settings S, int width, int height) {
        sw = Math.max(1, width); sh = Math.max(1, height); float k = S.q("gfx_scale") / 100;
        W = Math.max(2, Math.round(sw * k)); H = Math.max(2, Math.round(sh * k));
        JSONObject set = S.sets.optJSONObject(Math.max(0, Math.min(S.sets.length() - 1, Math.round(S.r("chars")))));
        order = set.optInt("o"); int smp = Math.round(S.q("gfx_samp"));
        subX = order == 3 ? 2 : smp == 0 ? 1 : smp == 2 ? 4 : 2; subY = order == 3 ? 4 : subX;
        cw = Math.max(4, Math.round(Math.max(W, Math.min(H * 1.1f, W * 1.6f)) / Math.min(S.r("density"), S.q("gfx_cols")))); if (order == 3) cw += cw % 2;
        ch = (int) Math.round(cw * set.optDouble("a", 1.62)); cols = (int) Math.ceil(W / (double) cw) + 1; rows = (int) Math.ceil(H / (double) ch) + 1;
        Bitmap b = atlasBitmap(set, S.s("own_chars"), set == S.sets.optJSONObject(0), S.q("gfx_shape") > .5f);
        bind(0, atlas); GLUtils.texImage2D(GL_TEXTURE_2D, 0, b, 0); param(GL_NEAREST); b.recycle();
        int cellFmt = half ? GL_RGBA16F : GL_RGBA8;
        size(pic, cols * subX, rows * subY, true, GL_RGB10_A2); size(cell[0], cols, rows, false, cellFmt); size(cell[1], cols, rows, false, cellFmt);
        int bw = Math.min(480, cols * subX), bh = Math.max(2, (int) Math.round(bw * (double) rows * ch / (cols * cw)));
        for (int i = 0; i < 5; i++) { size(down[i], Math.max(2, bw >> i), Math.max(2, bh >> i), true, GL_RGB10_A2); if (i < 4) size(up[i], down[i].w, down[i].h, true, cellFmt); }
        if (W != sw || H != sh) size(out, W, H, true, GL_RGBA8);
        else if (out.w > 0) { bind(0, out.t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 0, 0, 0, GL_RGBA, GL_UNSIGNED_BYTE, null); out.w = out.h = 0; }
        ok = true;
    }

    private Bitmap atlasBitmap(JSONObject set, String own, boolean first, boolean shapes) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG); p.setColor(Color.WHITE); String drawn = set.optString("draw", ""); shape = false;
        if (drawn.length() > 0) {
            N = 17; Bitmap b = Bitmap.createBitmap(cw * (N + 4), ch, Bitmap.Config.ARGB_8888); b.eraseColor(Color.BLACK); Canvas c = new Canvas(b);
            for (int i = 1; i < N; i++) {
                float t = i / (N - 1f), cx = (i + .5f) * cw, cy = ch / 2f, r = cw / 2f, q; c.save(); c.clipRect(i * cw, 0, (i + 1) * cw, ch);
                if (drawn.equals("dot")) c.drawCircle(cx, cy, r * (.16f + .84f * (float) Math.sqrt(t)), p);
                else if (drawn.equals("sq")) { q = r * (.45f + .40f * t); c.drawRect(cx - q, cy - q, cx + q, cy + q, p); }
                else if (drawn.equals("dia")) { q = r * (.25f + 1.05f * (float) Math.sqrt(t)); Path a = new Path(); a.moveTo(cx, cy - q); a.lineTo(cx + q, cy); a.lineTo(cx, cy + q); a.lineTo(cx - q, cy); a.close(); c.drawPath(a, p); }
                else if (drawn.equals("plus")) { q = r * (.25f + .75f * t); float w = r * (.12f + .42f * t); c.drawRect(cx - q, cy - w, cx + q, cy + w, p); c.drawRect(cx - w, cy - q, cx + w, cy + q, p); }
                else { float w = ch * (.05f + .40f * t); c.drawRect(i * cw, cy - w, (i + 1) * cw, cy + w, p); }
                c.restore();
            }
            return flip(b);
        }
        p.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD)); p.setTextAlign(Paint.Align.CENTER);
        List<String> list = split(set.optInt("own") == 1 ? (own.trim().isEmpty() ? "VIGIL " : own) : set.optString("c", "."));
        if (order != 0) { list.add(0, " "); N = list.size(); return flip(text(list, p)); }
        shape = shapes; if (shape) { if (first) { list.clear(); for (char k = 33; k < 127; k++) list.add(String.valueOf(k)); } list.add(0, " "); N = list.size(); Bitmap b = text(list, p); measure(b); return flip(b); }
        Bitmap b = text(list, p); final long[] ink = new long[list.size()]; int[] px = new int[b.getWidth() * ch]; b.getPixels(px, 0, b.getWidth(), 0, 0, b.getWidth(), ch);
        for (int i = 0; i < ink.length; i++) for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) ink[i] += px[y * b.getWidth() + i * cw + x] >> 16 & 255;
        b.recycle(); long lo = Long.MAX_VALUE, hi = 0; for (long v : ink) { lo = Math.min(lo, v); hi = Math.max(hi, v); }
        List<String> ramp = new ArrayList<>(); ramp.add(" ");
        for (int i = 0; i < 16; i++) { // about 16 even steps of ink, so brightness ramps smoothly
            double t = lo + (hi - lo) * i / 15.0; int m = 0; for (int j = 1; j < ink.length; j++) if (Math.abs(ink[j] - t) < Math.abs(ink[m] - t)) m = j;
            if (!ramp.contains(list.get(m))) ramp.add(list.get(m));
        }
        N = ramp.size(); return flip(text(ramp, p));
    }

    /** Where each character's ink sits: six regions, plus how streaky it is, so the closest shape can be picked for each spot. */
    private void measure(Bitmap b) {
        int w = b.getWidth(); int[] px = new int[w * ch]; b.getPixels(px, 0, w, 0, 0, w, ch); float[] v = new float[N * 6]; float top = 1; byte[] o = new byte[N * 8];
        for (int i = 1; i < N; i++) for (int z = 0; z < 6; z++) {
            int x0 = i * cw + ((z & 1) == 1 ? cw / 2 : 0), x1 = i * cw + ((z & 1) == 1 ? cw : (cw + 1) / 2), y0 = Math.round(ch * (1 - ((z >> 1) + 1) / 3f)), y1 = Math.round(ch * (1 - (z >> 1) / 3f)); float t = 0;
            for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) t += px[y * w + x] >> 16 & 255;
            v[i * 6 + z] = t / ((x1 - x0) * Math.max(1, y1 - y0)); top = Math.max(top, v[i * 6 + z]);
        }
        for (int i = 1; i < N; i++) {
            for (int z = 0; z < 6; z++) o[i * 8 + z] = (byte) (v[i * 6 + z] / top * 255);
            float[] q = new float[4]; float m = 0, d = 0; for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) q[Math.min(3, x * 4 / cw)] += px[y * w + i * cw + x] >> 16 & 255;
            for (float k : q) m += k / 4; if (m <= 0) m = 1; for (float k : q) d += (k / m - 1) * (k / m - 1); o[i * 8 + 6] = (byte) (Math.min(1, Math.sqrt(d / 4) / 1.2) * 255);
        }
        ByteBuffer d = ByteBuffer.allocateDirect(o.length).order(ByteOrder.nativeOrder()); d.put(o).position(0);
        bind(0, ink); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, d); param(GL_NEAREST);
    }

    private static List<String> split(String s) {
        List<String> l = new ArrayList<>();
        for (int i = 0; i < s.length() && l.size() < 64; ) { int c = s.codePointAt(i); l.add(new String(Character.toChars(c))); i += Character.charCount(c); }
        return l;
    }

    private Bitmap text(List<String> list, Paint p) {
        Bitmap b = Bitmap.createBitmap(cw * list.size(), ch, Bitmap.Config.ARGB_8888); b.eraseColor(Color.BLACK); Canvas c = new Canvas(b);
        p.setTextSize(100); float wide = 30; for (String s : list) wide = Math.max(wide, p.measureText(s));
        p.setTextSize(Math.min(cw / wide * 104, ch * 1.02f)); float mid = ch * .52f - (p.ascent() + p.descent()) / 2;
        for (int i = 0; i < list.size(); i++) { c.save(); c.clipRect(i * cw, 0, (i + 1) * cw, ch); c.drawText(list.get(i), (i + .5f) * cw, mid, p); c.restore(); }
        return b;
    }

    private static Bitmap flip(Bitmap b) { // OpenGL counts rows from the bottom
        Matrix m = new Matrix(); m.setScale(1, -1); Bitmap f = Bitmap.createBitmap(b, 0, 0, b.getWidth(), b.getHeight(), m, false);
        if (f != b) b.recycle(); return f;
    }

    float size(Settings S) { return Math.min(W * .385f, H * .62f) * S.f("scale") / 100; }
    float posY(Settings S) { return .09f - S.f("pos") / 100 * H / size(S); }
    /** Screen position to eye units. */
    float[] toEye(Settings S, float x, float y) { float s = size(S), k = W / (float) sw; return new float[]{(x * k - W / 2f) / s, (H / 2f - y * k) / s + posY(S)}; }

    private void pass(Target to, Target from, int add, float isUp, float keep, float more) {
        Prog p = bloom; glBindFramebuffer(GL_FRAMEBUFFER, to.f); glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, ATT0, 0); glViewport(0, 0, to.w, to.h); bind(1, add); bind(0, from.t);
        glUniform2f(p.u("uSize"), to.w, to.h); glUniform2f(p.u("uPix"), 1f / from.w, 1f / from.h); glUniform1f(p.u("uUp"), isUp); glUniform1f(p.u("uKeepW"), keep); glUniform1f(p.u("uAddW"), more); glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    private static final float[] KEEP = {.30f, .34f, .38f, .42f}, MORE = {.80f, .82f, .85f, .80f};
    private static void flat(float[][] a, float[] o) { for (int i = 0; i < a.length; i++) System.arraycopy(a[i], 0, o, i * 4, 4); }

    void draw(Eye e) {
        Settings S = e.S; float s = size(S), storm = e.storm * e.storm * (3 - 2 * e.storm) * S.f("glitch") / 100; Prog p = scene(S, e.eyeOn);
        glBindFramebuffer(GL_FRAMEBUFFER, pic.f); glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, ATT0, 0); glViewport(0, 0, pic.w, pic.h); glUseProgram(p.id);
        int l;
        glUniform2f(p.u("uRes"), cols * subX, rows * subY); glUniform2f(p.u("uSub"), subX, subY); glUniform2f(p.u("uPx"), cols * cw, rows * ch);
        glUniform1f(p.u("uPosY"), posY(S)); glUniform2f(p.u("uMouse"), e.smx, e.smy); glUniform1f(p.u("uLight"), e.light * S.f("light") / 100);
        glUniform1f(p.u("uS"), s); glUniform1f(p.u("uCell"), cw / s); glUniform1f(p.u("uT"), (float) e.gt);
        glUniform1f(p.u("uOpen"), e.open); glUniform1f(p.u("uPupil"), e.pupil); glUniform1f(p.u("uSlit"), e.slit); glUniform1f(p.u("uStorm"), storm);
        glUniform1f(p.u("uPh"), (float) e.ph); glUniform1f(p.u("uDust"), S.f("dust") / 100); glUniform1f(p.u("uNoise"), S.r("noise") / 100);
        glUniform1f(p.u("uLash"), S.f("lashes")); glUniform1f(p.u("uLift"), e.lift); glUniform1i(p.u("uForm"), e.form); glUniform2f(p.u("uGaze"), e.yaw, e.pitch);
        long nowMs = System.currentTimeMillis(); if (tzAt == 0 || nowMs - tzAt > 2000L || nowMs < tzAt) { tz = TimeZone.getDefault(); tzAt = nowMs; }
        long local = nowMs + tz.getOffset(nowMs), dayMs = local % 86400000L; if (dayMs < 0) dayMs += 86400000L;
        int h24 = (int) (dayMs / 3600000L), mi = (int) ((dayMs / 60000L) % 60L), si = (int) ((dayMs / 1000L) % 60L), ms = (int) (dayMs % 1000L);
        double T = Math.PI * 2, sec = si + (S.i("dial_sec") == 1 ? 0 : ms / 1000.0), min = mi + sec / 60, hr = h24 % 12 + min / 60;
        glUniform3f(p.u("uClock"), (float) (hr / 12 * T), (float) (min / 60 * T), (float) (sec / 60 * T));
        int h = S.on("dial_24") ? h24 : h24 % 12 == 0 ? 12 : h24 % 12; glUniform4i(p.u("uDig"), h / 10, h % 10, mi / 10, mi % 10);
        glUniform1i(p.u("uVar"), e.style); glUniform1i(p.u("uPup"), S.i("iris_pupil")); glUniform4fv(p.u("uK"), 1, e.controls(), 0);
        glUniform3f(p.u("uA"), e.col[0], e.col[1], e.col[2]); glUniform3f(p.u("uB"), e.col[3], e.col[4], e.col[5]); glUniform3f(p.u("uW"), e.col[6], e.col[7], e.col[8]);
        if ((l = p.u("uShock")) >= 0) { for (int i = 0; i < 4; i++) { float[] k = e.shocks[i]; bufShock[i * 4] = k[0]; bufShock[i * 4 + 1] = k[1]; bufShock[i * 4 + 2] = (float) (e.now - e.shockTime[i]); bufShock[i * 4 + 3] = k[2]; } glUniform4fv(l, 4, bufShock, 0); }
        if ((l = p.u("uBgStyle")) >= 0) glUniform1i(l, S.i("bg_style")); if ((l = p.u("uCursorFx")) >= 0) glUniform1i(l, S.i("cursor_fx")); if ((l = p.u("uCompanion")) >= 0) glUniform1i(l, S.i("companion"));
        if ((l = p.u("uViewOff")) >= 0) glUniform2f(l, 0, 0); if ((l = p.u("uViewScale")) >= 0) glUniform1f(l, 1);
        glUniform4f(p.u("uWorld"), e.wu, e.ex, e.ey, 0); if ((l = p.u("uEye")) >= 0) glUniform1f(l, e.eyeOn ? 1 : 0); glUniform1f(p.u("uOwn"), S.i("world") > 0 && S.i("world_col") > 0 ? 1 : 0); glUniform1f(p.u("uAct"), e.light); glUniform1f(p.u("uWt"), (float) (e.wc % 3600)); glUniform1f(p.u("uDet"), S.f("world_detail") / 100);
        if ((l = p.u("uHead")) >= 0) { for (int i = 0; i < 3; i++) { float[] a = e.heads[i], b = e.puffs[i]; int o = i * 4; bufHead[o] = a[0] * e.ex; bufHead[o + 1] = a[1] * e.ey; bufHead[o + 2] = a[2]; bufHead[o + 3] = b[3]; bufHead[12 + o] = b[0]; bufHead[13 + o] = b[1]; bufHead[14 + o] = b[2]; bufHead[15 + o] = 0; } glUniform4fv(l, 6, bufHead, 0); }
        if ((l = p.u("uSpine")) >= 0) { flat(e.spine, bufSpine); glUniform4fv(l, 16, bufSpine, 0); }
        if ((l = p.u("uTrail")) >= 0) { flat(e.trail, bufTrail); glUniform4fv(l, 8, bufTrail, 0); }
        if ((l = p.u("uPart")) >= 0) { for (int i = 0; i < 24; i++) { float[] a = e.parts[i]; bufPart[i * 4] = a[0]; bufPart[i * 4 + 1] = a[1]; bufPart[i * 4 + 2] = a[4] > 0 ? Eye.clamp(a[4] / Math.max(a[5], .01f), 0, 1) : 0; bufPart[i * 4 + 3] = a[6]; } glUniform4fv(l, 24, bufPart, 0); }
        glDrawArrays(GL_TRIANGLES, 0, 3);

        Target old = cell[flip], cur = cell[flip ^= 1]; p = cells; glBindFramebuffer(GL_FRAMEBUFFER, cur.f); glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, ATT0, 0); glViewport(0, 0, cols, rows); glUseProgram(p.id); bind(2, old.t); bind(1, ink); bind(0, pic.t); // remembers last frame's choice so nothing jitters
        glUniform1i(p.u("uTex"), 0); glUniform1i(p.u("uInk"), 1); glUniform1i(p.u("uPrev"), 2); glUniform2f(p.u("uGrid"), cols, rows); glUniform1f(p.u("uN"), N); glUniform1f(p.u("uT"), (float) e.gt); glUniform1f(p.u("uStorm"), storm);
        glUniform1f(p.u("uShape"), shape ? 1 : 0); glUniform1f(p.u("uKeep"), 1); glUniform1i(p.u("uOrder"), order); glUniform1f(p.u("uCon"), S.r("contrast") / 100); glUniform1f(p.u("uBri"), S.f("bright") / 100);
        glUniform1f(p.u("uShadow"), S.f("shadows") / 100); glUniform1f(p.u("uCover"), S.f("coverage") / 100); glUniform1f(p.u("uFlick"), S.r("flicker") / 100); glDrawArrays(GL_TRIANGLES, 0, 3);

        boolean fx = S.q("gfx_fx") > .5f, glow = fx && S.r("glow") > 0, scaled = W != sw || H != sh;
        if (glow) {
            glUseProgram(bloom.id); glUniform1i(bloom.u("uTex"), 0); glUniform1i(bloom.u("uAdd"), 1); for (int i = 0; i < 5; i++) { Target from = i > 0 ? down[i - 1] : pic; pass(down[i], from, from.t, 0, 0, 0); }
            for (int i = 3; i >= 0; i--) pass(up[i], i == 3 ? down[4] : up[i + 1], down[i].t, 1, KEEP[i], MORE[i]);
        }
        p = compose; glBindFramebuffer(GL_FRAMEBUFFER, scaled ? out.f : 0); if (scaled) glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, ATT0, 0); glViewport(0, 0, W, H); glUseProgram(p.id); bind(3, pic.t); bind(2, up[0].t); bind(1, atlas); bind(0, cur.t);
        glUniform1i(p.u("uCells"), 0); glUniform1i(p.u("uAtlas"), 1); glUniform1i(p.u("uGlowTex"), 2); glUniform1i(p.u("uTex"), 3); glUniform2f(p.u("uPx"), W, H); glUniform2f(p.u("uGrid"), cols, rows); glUniform2f(p.u("uCellPx"), cw, ch);
        glUniform2f(p.u("uOff"), (float) Math.floor((W - cols * cw) / 2f), (float) Math.floor((H - rows * ch) / 2f)); glUniform1f(p.u("uT"), (float) e.gt); glUniform1f(p.u("uGlow"), glow ? S.r("glow") / 100 : 0); glUniform1f(p.u("uFx"), fx ? 1 : 0);
        glUniform1i(p.u("uBraille"), order == 3 ? 1 : 0); glUniform1i(p.u("uFinish"), Math.round(S.r("finish"))); glUniform1f(p.u("uAmt"), S.r("finish_amt") / 100); glUniform1f(p.u("uBack"), S.r("backdrop") / 100); glDrawArrays(GL_TRIANGLES, 0, 3);
        if (scaled) { // stretch the smaller picture over the whole screen
            glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, sw, sh); glUseProgram(copy.id); bind(0, out.t);
            glUniform1i(copy.u("uTex"), 0); glUniform2f(copy.u("uPx"), sw, sh); glDrawArrays(GL_TRIANGLES, 0, 3);
        }
    }
}
