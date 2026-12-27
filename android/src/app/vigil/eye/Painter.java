package app.vigil.eye;

import android.graphics.*;
import android.opengl.GLUtils;
import org.json.JSONObject;
import java.nio.*;
import java.util.*;
import static android.opengl.GLES30.*;

/** Draws the eye with OpenGL ES 3, using the same two shaders as the PC version. */
final class Painter {
    private int scene, ascii, copy, atlas, tex, fbo, outTex, outFbo, vao;
    private final Map<String, Integer> loc = new HashMap<>();
    int sw, sh, W, H, cw, ch, cols, rows, N, subX = 2, subY = 2, order; boolean edge, ok;

    Painter(String sceneSrc, String asciiSrc) {
        scene = program(sceneSrc); ascii = program(asciiSrc);
        copy = program("#version 300 es\nprecision highp float;uniform sampler2D uTex;uniform vec2 uPx;out vec4 o;void main(){o=texture(uTex,gl_FragCoord.xy/uPx);}");
        int[] t = new int[3]; glGenTextures(3, t, 0); atlas = t[0]; tex = t[1]; outTex = t[2];
        glGenFramebuffers(2, t, 0); fbo = t[0]; outFbo = t[1]; glGenVertexArrays(1, t, 0); vao = t[0]; glBindVertexArray(vao);
    }

    private static int program(String fs) {
        int p = glCreateProgram();
        String vs = "#version 300 es\nvoid main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0,1);}";
        for (int i = 0; i < 2; i++) {
            int s = glCreateShader(i == 0 ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER); int[] r = new int[1];
            glShaderSource(s, i == 0 ? vs : fs); glCompileShader(s); glGetShaderiv(s, GL_COMPILE_STATUS, r, 0);
            if (r[0] == 0) throw new RuntimeException("Shader: " + glGetShaderInfoLog(s));
            glAttachShader(p, s);
        }
        int[] r = new int[1]; glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, r, 0);
        if (r[0] == 0) throw new RuntimeException("Link: " + glGetProgramInfoLog(p));
        return p;
    }

    private int u(int p, String n) {
        String k = p + n; Integer v = loc.get(k);
        if (v == null) loc.put(k, v = glGetUniformLocation(p, n)); return v;
    }

    private static void param(int min, int mag) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void layout(Settings S, int width, int height) {
        sw = width; sh = height; float k = S.q("gfx_scale") / 100;
        W = Math.max(2, Math.round(width * k)); H = Math.max(2, Math.round(height * k));
        JSONObject set = S.sets.optJSONObject(Math.max(0, Math.min(S.sets.length() - 1, Math.round(S.r("chars")))));
        order = set.optInt("o"); edge = set.optInt("edge") == 1; int smp = Math.round(S.q("gfx_samp"));
        subX = order == 3 ? 2 : smp == 0 ? 1 : smp == 2 ? 4 : 2; subY = order == 3 ? 4 : subX;
        cw = Math.max(4, Math.round(Math.max(W, Math.min(H * 1.1f, W * 1.6f)) / Math.min(S.r("density"), S.q("gfx_cols")))); if (order == 3) cw += cw % 2;
        ch = (int) Math.round(cw * set.optDouble("a", 1.62)); cols = (int) Math.ceil(W / (double) cw) + 1; rows = (int) Math.ceil(H / (double) ch) + 1;
        Bitmap b = atlasBitmap(set, S.s("own_chars"));
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, atlas); GLUtils.texImage2D(GL_TEXTURE_2D, 0, b, 0); param(GL_NEAREST, GL_NEAREST); b.recycle();
        glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cols * subX, rows * subY, 0, GL_RGBA, GL_UNSIGNED_BYTE, null); param(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        if (W != sw || H != sh) {
            glBindTexture(GL_TEXTURE_2D, outTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, null); param(GL_LINEAR, GL_LINEAR);
            glBindFramebuffer(GL_FRAMEBUFFER, outFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, outTex, 0);
        }
        ok = true;
    }

    private Bitmap atlasBitmap(JSONObject set, String own) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG); p.setColor(Color.WHITE); String shape = set.optString("draw", null);
        if (shape != null && shape.length() > 0) {
            N = 17; Bitmap b = Bitmap.createBitmap(cw * (N + 4), ch, Bitmap.Config.ARGB_8888); b.eraseColor(Color.BLACK); Canvas c = new Canvas(b);
            for (int i = 1; i < N; i++) {
                float t = i / (N - 1f), cx = (i + .5f) * cw, cy = ch / 2f, r = cw / 2f, q; c.save(); c.clipRect(i * cw, 0, (i + 1) * cw, ch);
                if (shape.equals("dot")) c.drawCircle(cx, cy, r * (.16f + .84f * (float) Math.sqrt(t)), p);
                else if (shape.equals("sq")) { q = r * (.45f + .40f * t); c.drawRect(cx - q, cy - q, cx + q, cy + q, p); }
                else if (shape.equals("dia")) { q = r * (.25f + 1.05f * (float) Math.sqrt(t)); Path a = new Path(); a.moveTo(cx, cy - q); a.lineTo(cx + q, cy); a.lineTo(cx, cy + q); a.lineTo(cx - q, cy); a.close(); c.drawPath(a, p); }
                else if (shape.equals("plus")) { q = r * (.25f + .75f * t); float w = r * (.12f + .42f * t); c.drawRect(cx - q, cy - w, cx + q, cy + w, p); c.drawRect(cx - w, cy - q, cx + w, cy + q, p); }
                else { float w = ch * (.05f + .40f * t); c.drawRect(i * cw, cy - w, (i + 1) * cw, cy + w, p); }
                c.restore();
            }
            return flip(b);
        }
        p.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD)); p.setTextAlign(Paint.Align.CENTER);
        List<String> list = split(set.optInt("own") == 1 ? (own.trim().isEmpty() ? "VIGIL " : own) : set.optString("c", "."));
        if (order != 0) { list.add(0, " "); N = list.size(); return flip(text(list, p)); }
        Bitmap b = text(list, p); final long[] ink = new long[list.size()]; int[] px = new int[b.getWidth() * ch]; b.getPixels(px, 0, b.getWidth(), 0, 0, b.getWidth(), ch);
        for (int i = 0; i < ink.length; i++) for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) ink[i] += px[y * b.getWidth() + i * cw + x] >> 16 & 255;
        b.recycle(); long lo = Long.MAX_VALUE, hi = 0; for (long v : ink) { lo = Math.min(lo, v); hi = Math.max(hi, v); }
        List<String> ramp = new ArrayList<>(); ramp.add(" ");
        for (int i = 0; i < 16; i++) { // about 16 even steps of ink, so brightness ramps smoothly
            double t = lo + (hi - lo) * i / 15.0; int m = 0; for (int j = 1; j < ink.length; j++) if (Math.abs(ink[j] - t) < Math.abs(ink[m] - t)) m = j;
            if (!ramp.contains(list.get(m))) ramp.add(list.get(m));
        }
        N = ramp.size(); ramp.addAll(Arrays.asList("-", "/", "|", "\\")); return flip(text(ramp, p));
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

    void draw(Eye e) {
        Settings S = e.S; float s = size(S), storm = e.storm * e.storm * (3 - 2 * e.storm) * S.f("glitch") / 100; int p = scene;
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, cols * subX, rows * subY); glUseProgram(p);
        glUniform2f(u(p, "uRes"), cols * subX, rows * subY); glUniform2f(u(p, "uSub"), subX, subY); glUniform2f(u(p, "uPx"), cols * cw, rows * ch);
        glUniform1f(u(p, "uPosY"), posY(S)); glUniform2f(u(p, "uMouse"), e.mx, e.my); glUniform1f(u(p, "uLight"), e.light * S.f("light") / 100);
        glUniform1f(u(p, "uS"), s); glUniform1f(u(p, "uCell"), cw / s); glUniform1f(u(p, "uT"), (float) e.gt);
        glUniform1f(u(p, "uOpen"), e.open); glUniform1f(u(p, "uPupil"), e.pupil); glUniform1f(u(p, "uSlit"), e.slit); glUniform1f(u(p, "uStorm"), storm);
        glUniform1f(u(p, "uPh"), (float) e.ph); glUniform1f(u(p, "uDust"), S.f("dust") / 100); glUniform1f(u(p, "uNoise"), S.r("noise") / 100);
        glUniform1f(u(p, "uLash"), S.f("lashes")); glUniform1f(u(p, "uLift"), e.lift); glUniform1i(u(p, "uForm"), e.form); glUniform2f(u(p, "uGaze"), e.yaw, e.pitch);
        Calendar c = Calendar.getInstance(); double T = Math.PI * 2, sec = c.get(Calendar.SECOND) + (S.i("dial_sec") == 1 ? 0 : c.get(Calendar.MILLISECOND) / 1000.0);
        int h24 = c.get(Calendar.HOUR_OF_DAY), mi = c.get(Calendar.MINUTE); double min = mi + sec / 60, hr = h24 % 12 + min / 60;
        glUniform3f(u(p, "uClock"), (float) (hr / 12 * T), (float) (min / 60 * T), (float) (sec / 60 * T));
        int h = S.on("dial_24") ? h24 : h24 % 12 == 0 ? 12 : h24 % 12; glUniform4i(u(p, "uDig"), h / 10, h % 10, mi / 10, mi % 10);
        glUniform1i(u(p, "uVar"), e.style); glUniform1i(u(p, "uPup"), S.i("iris_pupil")); glUniform4fv(u(p, "uK"), 1, e.controls(), 0);
        glUniform3f(u(p, "uA"), e.col[0], e.col[1], e.col[2]); glUniform3f(u(p, "uB"), e.col[3], e.col[4], e.col[5]); glUniform3f(u(p, "uW"), e.col[6], e.col[7], e.col[8]);
        float[] q = new float[16]; for (int i = 0; i < 4; i++) { float[] k = e.shocks[i]; q[i * 4] = k[0]; q[i * 4 + 1] = k[1]; q[i * 4 + 2] = (float) (e.now - e.shockTime[i]); q[i * 4 + 3] = k[2]; }
        glUniform4fv(u(p, "uShock"), 4, q, 0); glDrawArrays(GL_TRIANGLES, 0, 3);

        boolean scaled = W != sw || H != sh; p = ascii;
        glBindFramebuffer(GL_FRAMEBUFFER, scaled ? outFbo : 0); glViewport(0, 0, W, H); glUseProgram(p);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, atlas); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glGenerateMipmap(GL_TEXTURE_2D);
        glUniform1i(u(p, "uTex"), 0); glUniform1i(u(p, "uAtlas"), 1); glUniform2f(u(p, "uPx"), W, H); glUniform2f(u(p, "uGrid"), cols, rows); glUniform2f(u(p, "uCellPx"), cw, ch);
        glUniform2f(u(p, "uOff"), (float) Math.floor((W - cols * cw) / 2f), (float) Math.floor((H - rows * ch) / 2f)); glUniform2f(u(p, "uSub"), subX, subY);
        glUniform1f(u(p, "uLod"), subX == 4 ? 2 : subX == 2 ? 1 : 0); glUniform1f(u(p, "uFx"), S.q("gfx_fx")); glUniform1f(u(p, "uN"), N); glUniform1f(u(p, "uT"), (float) (e.now % 3600));
        glUniform1f(u(p, "uStorm"), storm); glUniform1f(u(p, "uGlow"), S.r("glow") / 100); glUniform1i(u(p, "uOrder"), order); glUniform1f(u(p, "uEdge"), edge ? 1 : 0);
        glUniform1i(u(p, "uFinish"), Math.round(S.r("finish"))); glUniform1f(u(p, "uAmt"), S.r("finish_amt") / 100); glUniform1f(u(p, "uCon"), S.r("contrast") / 100);
        glUniform1f(u(p, "uBri"), S.f("bright") / 100); glUniform1f(u(p, "uShadow"), S.f("shadows") / 100); glUniform1f(u(p, "uCover"), S.f("coverage") / 100);
        glUniform1f(u(p, "uBack"), S.r("backdrop") / 100); glUniform1f(u(p, "uFlick"), S.r("flicker") / 100); glDrawArrays(GL_TRIANGLES, 0, 3);
        if (scaled) { // stretch the smaller picture over the whole screen
            glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, sw, sh); glUseProgram(copy); glBindTexture(GL_TEXTURE_2D, outTex);
            glUniform1i(u(copy, "uTex"), 0); glUniform2f(u(copy, "uPx"), sw, sh); glDrawArrays(GL_TRIANGLES, 0, 3);
        }
    }
}
