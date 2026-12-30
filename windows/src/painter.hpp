// Four passes: eye -> characters -> glow -> screen. Only the last one runs at full resolution, and it is just lookups.
#pragma once
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include "eye.hpp"
#include "gl.hpp"

struct Programs { // shared by every monitor
    GLuint scene = 0, cells = 0, bloom = 0, compose = 0, vao = 0; std::map<std::pair<GLuint, std::string>, GLint> loc; std::string error;
    GLuint build(std::string fs) {
        size_t nl = fs.find('\n'); fs = "#version 330 core" + fs.substr(nl); GLuint p = glCreateProgram();
        const char* src[2] = {"#version 330 core\nvoid main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0,1);}", fs.c_str()};
        for (int i = 0; i < 2; i++) {
            GLuint s = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); GLint ok; char log[2048]; glShaderSource(s, 1, &src[i], nullptr); glCompileShader(s);
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { glGetShaderInfoLog(s, sizeof log, nullptr, log); error += log; } glAttachShader(p, s);
        }
        GLint ok; char log[2048]; glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glGetProgramInfoLog(p, sizeof log, nullptr, log); error += log; }
        return p;
    }
    GLint u(GLuint p, const char* n) { auto k = std::make_pair(p, std::string(n)); auto a = loc.find(k); if (a != loc.end()) return a->second; return loc[k] = glGetUniformLocation(p, n); }
};

struct Painter {
    struct Target { GLuint t = 0, f = 0; int w = 0, h = 0; };
    Programs& P; Target scene, cells[2], down[5], up[4], out; GLuint atlas = 0, ink = 0; int flip = 0;
    int sw = 0, sh = 0, W = 0, H = 0, cw = 0, ch = 0, cols = 0, rows = 0, N = 0, subX = 2, subY = 2, order = 0; bool shape = false;
    explicit Painter(Programs& p) : P(p) {}

    void f1(GLuint p, const char* n, float a) { glUniform1f(P.u(p, n), a); } void f2(GLuint p, const char* n, float a, float b) { glUniform2f(P.u(p, n), a, b); } void i1(GLuint p, const char* n, int a) { glUniform1i(P.u(p, n), a); }
    static void bind(int n, GLuint t) { glActiveTexture(GL_TEXTURE0 + n); glBindTexture(GL_TEXTURE_2D, t); }
    static void params(int filter) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }
    void size(Target& o, int w, int h, bool linear, int fmt = GL_RGBA16F) {
        if (!o.t) { glGenTextures(1, &o.t); glGenFramebuffers(1, &o.f); }
        o.w = w; o.h = h; bind(0, o.t); glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); params(linear ? GL_LINEAR : GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, o.f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, o.t, 0); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    }
    void release() {
        for (Target* o : {&scene, &cells[0], &cells[1], &down[0], &down[1], &down[2], &down[3], &down[4], &up[0], &up[1], &up[2], &up[3], &out}) if (o->t) { glDeleteTextures(1, &o->t); glDeleteFramebuffers(1, &o->f); *o = {}; }
        if (atlas) glDeleteTextures(1, &atlas); if (ink) glDeleteTextures(1, &ink); atlas = ink = 0;
    }

    // ---- characters
    static std::vector<std::wstring> split(const std::string& u8) {
        int n = MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), -1, w.data(), n); w.resize(n ? n - 1 : 0);
        std::vector<std::wstring> l; for (size_t i = 0; i < w.size() && l.size() < 64;) { int k = i + 1 < w.size() && w[i] >= 0xD800 && w[i] < 0xDC00 ? 2 : 1; l.push_back(w.substr(i, k)); i += k; } return l;
    }
    // Draws at four times the size and shrinks, so tiny letters keep their true shape. Row 0 is the bottom, as OpenGL expects.
    std::vector<BYTE> text(const std::vector<std::wstring>& list) {
        const int SS = 4; int n = (int)list.size(), w = cw * SS, h = ch * SS; std::vector<BYTE> px(size_t(cw) * n * ch);
        BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; void* bits; HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ ob = SelectObject(dc, bm);
        auto font = [&](int px) { HFONT f = nullptr; for (const wchar_t* face : {L"Cascadia Mono", L"Consolas", L"DejaVu Sans Mono", L"Courier New"}) {
            f = CreateFontW(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, FIXED_PITCH, face); HGDIOBJ o = SelectObject(dc, f); wchar_t got[64]; GetTextFaceW(dc, 64, got); SelectObject(dc, o); if (!lstrcmpiW(got, face)) return f; DeleteObject(f); f = nullptr; }
            return CreateFontW(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, nullptr); };
        HFONT f = font(200); HGDIOBJ of = SelectObject(dc, f); int wide = 60; SIZE z; for (auto& s : list) { GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &z); wide = std::max(wide, (int)z.cx); }
        SelectObject(dc, of); DeleteObject(f); int fs = (int)std::min(w * 208.f / wide, h * 1.02f); f = font(fs); of = SelectObject(dc, f); TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); SetTextAlign(dc, TA_CENTER | TA_BASELINE);
        for (int i = 0; i < n; i++) {
            memset(bits, 0, size_t(w) * h * 4); TextOutW(dc, w / 2, (int)(h * .52f + (tm.tmAscent - tm.tmDescent) / 2.f), list[i].c_str(), (int)list[i].size()); GdiFlush(); auto* p = (BYTE*)bits;
            for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) { int t = 0; for (int b = 0; b < SS; b++) for (int a = 0; a < SS; a++) t += p[((y * SS + b) * w + x * SS + a) * 4 + 1]; px[size_t(ch - 1 - y) * cw * n + i * cw + x] = (BYTE)std::min(255.f, 255 * std::pow(t / (255.f * SS * SS), .82f)); }
        }
        SelectObject(dc, of); DeleteObject(f); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc); return px;
    }
    std::vector<BYTE> shapes(const std::string& kind) {
        N = 17; std::vector<BYTE> px(size_t(cw) * N * ch); const int SS = 6;
        for (int i = 1; i < N; i++) for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) {
            float t = i / (N - 1.f), r = cw / 2.f; int in = 0;
            for (int b = 0; b < SS; b++) for (int a = 0; a < SS; a++) {
                float X = std::fabs(x + (a + .5f) / SS - cw / 2.f), Y = std::fabs(y + (b + .5f) / SS - ch / 2.f);
                if (kind == "dot") in += std::hypot(X, Y) < r * (.16f + .84f * std::sqrt(t)); else if (kind == "sq") in += std::max(X, Y) < r * (.45f + .40f * t); else if (kind == "dia") in += X + Y < r * (.25f + 1.05f * std::sqrt(t));
                else if (kind == "plus") { float q = r * (.25f + .75f * t), w = r * (.12f + .42f * t); in += (X < q && Y < w) || (X < w && Y < q); } else in += Y < ch * (.05f + .40f * t);
            }
            px[size_t(y) * cw * N + i * cw + x] = (BYTE)(255 * in / (SS * SS));
        }
        return px;
    }
    void upload(const std::vector<BYTE>& px, int n) {
        if (!atlas) glGenTextures(1, &atlas); bind(0, atlas); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, cw * n, ch, 0, GL_RED, GL_UNSIGNED_BYTE, px.data()); params(GL_NEAREST);
    }
    void layout(const Settings& S, int width, int height) {
        sw = width; sh = height; float k = S.q("gfx_scale") / 100; W = std::max(2, (int)std::lround(width * k)); H = std::max(2, (int)std::lround(height * k));
        auto& sets = (*S.T)["sets"]; auto& set = sets[std::clamp((int)std::lround(S.r("chars")), 0, (int)sets.size() - 1)]; order = set.value("o", 0); int smp = (int)S.q("gfx_samp"); bool first = &set == &sets[0];
        subX = order == 3 ? 2 : smp == 0 ? 1 : smp == 2 ? 4 : 2; subY = order == 3 ? 4 : subX;
        cw = std::max(4, (int)std::lround(std::max((float)W, std::min(H * 1.1f, W * 1.6f)) / std::min(S.r("density"), S.q("gfx_cols")))); if (order == 3) cw += cw % 2;
        ch = (int)std::lround(cw * set.value("a", 1.62)); cols = (W + cw - 1) / cw + 1; rows = (H + ch - 1) / ch + 1; shape = false;
        if (set.contains("draw")) { auto px = shapes(set["draw"]); upload(px, N); }
        else {
            std::vector<std::wstring> list; if (set.contains("own")) { std::string o = S.s("own_chars"); list = split(o.find_first_not_of(' ') == std::string::npos ? "VIGIL " : o); } else list = split(set.value("c", std::string(".")));
            shape = order == 0 && S.q("gfx_shape") > .5f;
            if (shape && first) { list.clear(); for (wchar_t c = 33; c < 127; c++) list.push_back(std::wstring(1, c)); }
            list.insert(list.begin(), L" "); N = (int)list.size(); auto px = text(list); int row = cw * N; auto at = [&](int i, int x, int y) { return (float)px[size_t(y) * row + i * cw + x]; };
            if (shape) { // where each character's ink sits: six regions, plus how streaky it is
                std::vector<float> v(N * 6); float top = 1; std::vector<BYTE> b(N * 8);
                for (int i = 1; i < N; i++) for (int z = 0; z < 6; z++) {
                    int x0 = z & 1 ? cw / 2 : 0, x1 = z & 1 ? cw : (cw + 1) / 2, y0 = (int)std::lround(ch * (z >> 1) / 3.f), y1 = (int)std::lround(ch * ((z >> 1) + 1) / 3.f); float t = 0;
                    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) t += at(i, x, y); v[i * 6 + z] = t / ((x1 - x0) * std::max(1, y1 - y0)); top = std::max(top, v[i * 6 + z]);
                }
                for (int i = 1; i < N; i++) {
                    for (int z = 0; z < 6; z++) b[i * 8 + z] = (BYTE)(v[i * 6 + z] / top * 255);
                    float w[4] = {}, m = 0, d = 0; for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) w[std::min(3, x * 4 / cw)] += at(i, x, y); for (float e : w) m += e / 4; if (m <= 0) m = 1; for (float e : w) d += (e / m - 1) * (e / m - 1);
                    b[i * 8 + 6] = (BYTE)(std::min(1.f, std::sqrt(d / 4) / 1.2f) * 255);
                }
                if (!ink) glGenTextures(1, &ink); bind(0, ink); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, b.data()); params(GL_NEAREST);
            } else if (order == 0) { // about 16 even steps of ink, so brightness ramps smoothly
                std::vector<double> v(N); double lo = 1e18, hi = 0; for (int i = 1; i < N; i++) { for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) v[i] += at(i, x, y); lo = std::min(lo, v[i]); hi = std::max(hi, v[i]); }
                std::vector<int> ramp{0}; for (int s = 0; s < 16; s++) { double t = lo + (hi - lo) * s / 15; int m = 1; for (int i = 2; i < N; i++) if (std::fabs(v[i] - t) < std::fabs(v[m] - t)) m = i; if (std::find(ramp.begin(), ramp.end(), m) == ramp.end()) ramp.push_back(m); }
                std::vector<BYTE> r(size_t(cw) * ramp.size() * ch); for (size_t i = 0; i < ramp.size(); i++) for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) r[y * cw * ramp.size() + i * cw + x] = (BYTE)at(ramp[i], x, y); px = r; N = (int)ramp.size();
            }
            upload(px, N);
        }
        size(scene, cols * subX, rows * subY, true); size(cells[0], cols, rows, false); size(cells[1], cols, rows, false);
        int bw = std::min(480, cols * subX), bh = std::max(2, (int)std::lround(bw * (double)rows * ch / (cols * cw)));
        for (int i = 0; i < 5; i++) { size(down[i], std::max(2, bw >> i), std::max(2, bh >> i), true); if (i < 4) size(up[i], down[i].w, down[i].h, true); }
        if (W != sw || H != sh) size(out, W, H, true, GL_RGBA8); else if (out.t) { glDeleteTextures(1, &out.t); glDeleteFramebuffers(1, &out.f); out = {}; }
    }
    float eye(const Settings& S) const { return std::min(W * .385f, H * .62f) * S.f("scale") / 100; }
    float posY(const Settings& S) const { return .09f - S.f("pos") / 100 * H / eye(S); }
    void toEye(const Settings& S, float x, float y, float& ex, float& ey) const { float s = eye(S), k = W / (float)sw; ex = (x * k - W / 2.f) / s; ey = (H / 2.f - y * k) / s + posY(S); }

    void pass(Target& dst, const Target& src, GLuint add, float isUp, float keep, float more) {
        GLuint p = P.bloom; glBindFramebuffer(GL_FRAMEBUFFER, dst.f); glViewport(0, 0, dst.w, dst.h); bind(1, add ? add : src.t); bind(0, src.t);
        f2(p, "uSize", dst.w, dst.h); f2(p, "uPix", 1.f / src.w, 1.f / src.h); f1(p, "uUp", isUp); f1(p, "uKeepW", keep); f1(p, "uAddW", more); glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    void draw(const Eye& e, float viewOffX = 0, float viewOffY = 0, float viewScale = 1, float overridePosY = 1e9f) {
        const Settings& S = *e.S; float s = eye(S), storm = e.storm * e.storm * (3 - 2 * e.storm) * S.f("glitch") / 100; glBindVertexArray(P.vao); GLuint p = P.scene;
        glBindFramebuffer(GL_FRAMEBUFFER, scene.f); glViewport(0, 0, scene.w, scene.h); glUseProgram(p);
        f2(p, "uRes", scene.w, scene.h); f2(p, "uSub", subX, subY); f2(p, "uPx", cols * cw, rows * ch); f1(p, "uPosY", overridePosY < 1e8f ? overridePosY : posY(S)); f2(p, "uMouse", e.mx, e.my); f1(p, "uLight", e.light * S.f("light") / 100);
        f1(p, "uS", s); f1(p, "uCell", cw / s); f1(p, "uT", (float)e.gt); f1(p, "uOpen", e.open); f1(p, "uPupil", e.pupil); f1(p, "uSlit", e.slit); f1(p, "uStorm", storm); f1(p, "uPh", (float)e.ph);
        f1(p, "uDust", S.f("dust") / 100); f1(p, "uNoise", S.r("noise") / 100); f1(p, "uLash", S.f("lashes")); f1(p, "uLift", e.lift); i1(p, "uForm", e.form); f2(p, "uGaze", e.yaw, e.pitch);
        SYSTEMTIME t; GetLocalTime(&t); const double T = 6.283185307; double sec = t.wSecond + (S.i("dial_sec") == 1 ? 0 : t.wMilliseconds / 1000.0), min = t.wMinute + sec / 60, hr = t.wHour % 12 + min / 60;
        glUniform3f(P.u(p, "uClock"), (float)(hr / 12 * T), (float)(min / 60 * T), (float)(sec / 60 * T)); int h = S.on("dial_24") ? t.wHour : t.wHour % 12 ? t.wHour % 12 : 12; glUniform4i(P.u(p, "uDig"), h / 10, h % 10, t.wMinute / 10, t.wMinute % 10);
        i1(p, "uVar", e.style); i1(p, "uPup", S.i("iris_pupil")); auto k = e.controls(); glUniform4fv(P.u(p, "uK"), 1, k.data());
        glUniform3f(P.u(p, "uA"), e.col[0], e.col[1], e.col[2]); glUniform3f(P.u(p, "uB"), e.col[3], e.col[4], e.col[5]); glUniform3f(P.u(p, "uW"), e.col[6], e.col[7], e.col[8]);
        float q[16]; for (int i = 0; i < 4; i++) { q[i * 4] = e.shocks[i].x; q[i * 4 + 1] = e.shocks[i].y; q[i * 4 + 2] = float(e.now - e.shocks[i].at); q[i * 4 + 3] = e.shocks[i].on; } glUniform4fv(P.u(p, "uShock"), 4, q);
        i1(p, "uBgStyle", S.i("bg_style")); i1(p, "uCursorFx", S.i("cursor_fx")); i1(p, "uCompanion", S.i("companion"));
        glUniform4f(P.u(p, "uWorld"), e.wu, e.ex, e.ey, 0); f1(p, "uEye", e.eyeOn); f1(p, "uOwn", S.i("world") && S.i("world_col")); f1(p, "uAct", e.light); f1(p, "uWt", (float)std::fmod(e.wc, 3600)); f1(p, "uDet", S.f("world_detail") / 100);
        float hd[24]; for (int i = 0; i < 3; i++) { auto& u = e.puffs[i]; const float v[8] = {e.heads[i][0] * e.ex, e.heads[i][1] * e.ey, e.heads[i][2], u.grow, u.dx, u.dy, u.age, 0}; for (int k = 0; k < 4; k++) { hd[i * 4 + k] = v[k]; hd[12 + i * 4 + k] = v[4 + k]; } } glUniform4fv(P.u(p, "uHead"), 6, hd);
        f2(p, "uViewOff", viewOffX, viewOffY); f1(p, "uViewScale", viewScale);
        float sp[64]; for (int i = 0; i < 16; i++) { sp[i * 4] = e.spine[i].x; sp[i * 4 + 1] = e.spine[i].y; sp[i * 4 + 2] = e.spine[i].z; sp[i * 4 + 3] = e.spine[i].w; } glUniform4fv(P.u(p, "uSpine"), 16, sp);
        float tr[32]; for (int i = 0; i < 8; i++) { tr[i * 4] = e.trail[i].x; tr[i * 4 + 1] = e.trail[i].y; tr[i * 4 + 2] = e.trail[i].age; tr[i * 4 + 3] = e.trail[i].on; } glUniform4fv(P.u(p, "uTrail"), 8, tr);
        float pt[96]; for (int i = 0; i < 24; i++) { pt[i * 4] = e.parts[i].x; pt[i * 4 + 1] = e.parts[i].y; pt[i * 4 + 2] = e.parts[i].life > 0 ? std::clamp(e.parts[i].life / std::max(e.parts[i].max, .01f), 0.f, 1.f) : 0.f; pt[i * 4 + 3] = float(e.parts[i].kind); } glUniform4fv(P.u(p, "uPart"), 24, pt);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        Target &old = cells[flip], &cur = cells[flip ^= 1]; p = P.cells; glBindFramebuffer(GL_FRAMEBUFFER, cur.f); glViewport(0, 0, cols, rows); glUseProgram(p); bind(2, old.t); if (ink) bind(1, ink); bind(0, scene.t);
        i1(p, "uTex", 0); i1(p, "uInk", 1); i1(p, "uPrev", 2); f2(p, "uGrid", cols, rows); f1(p, "uN", N); f1(p, "uT", (float)e.gt); f1(p, "uStorm", storm); f1(p, "uShape", shape); f1(p, "uKeep", 1); i1(p, "uOrder", order);
        f1(p, "uCon", S.r("contrast") / 100); f1(p, "uBri", S.f("bright") / 100); f1(p, "uShadow", S.f("shadows") / 100); f1(p, "uCover", S.f("coverage") / 100); f1(p, "uFlick", S.r("flicker") / 100); glDrawArrays(GL_TRIANGLES, 0, 3);

        bool fx = S.q("gfx_fx") > .5f, glow = fx && S.r("glow") > 0;
        if (glow) {
            glUseProgram(P.bloom); i1(P.bloom, "uTex", 0); i1(P.bloom, "uAdd", 1); for (int i = 0; i < 5; i++) pass(down[i], i ? down[i - 1] : scene, 0, 0, 0, 0);
            const float keep[4] = {.30f, .34f, .38f, .42f}, more[4] = {.80f, .82f, .85f, .80f}; for (int i = 3; i >= 0; i--) pass(up[i], i == 3 ? down[4] : up[i + 1], down[i].t, 1, keep[i], more[i]);
        }
        bool scaled = W != sw || H != sh; p = P.compose; glBindFramebuffer(GL_FRAMEBUFFER, scaled ? out.f : 0); glViewport(0, 0, W, H); glUseProgram(p); bind(3, scene.t); bind(2, up[0].t); bind(1, atlas); bind(0, cur.t);
        i1(p, "uCells", 0); i1(p, "uAtlas", 1); i1(p, "uGlowTex", 2); i1(p, "uTex", 3); f2(p, "uPx", W, H); f2(p, "uGrid", cols, rows); f2(p, "uCellPx", cw, ch); f2(p, "uOff", std::floor((W - cols * cw) / 2.f), std::floor((H - rows * ch) / 2.f));
        f1(p, "uT", (float)e.gt); f1(p, "uGlow", glow ? S.r("glow") / 100 : 0); f1(p, "uFx", fx); i1(p, "uBraille", order == 3); i1(p, "uFinish", (int)S.r("finish")); f1(p, "uAmt", S.r("finish_amt") / 100); f1(p, "uBack", S.r("backdrop") / 100); glDrawArrays(GL_TRIANGLES, 0, 3);
        if (scaled) { glBindFramebuffer(GL_READ_FRAMEBUFFER, out.f); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); glBlitFramebuffer(0, 0, W, H, 0, 0, sw, sh, GL_COLOR_BUFFER_BIT, GL_LINEAR); }
    }
};
