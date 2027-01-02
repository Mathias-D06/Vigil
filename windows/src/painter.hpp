// Four passes: eye -> characters -> glow -> screen. Only the last one runs at full resolution, and it is just lookups.
#pragma once
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include "eye.hpp"
#include "gl.hpp"
#include "link.hpp"

struct Programs { // shared by every monitor
    struct SceneU {
        GLint uRes, uSub, uPx, uPosY, uMouse, uLight, uS, uCell, uT, uOpen, uPupil, uSlit, uStorm, uPh, uDust, uNoise, uLash, uLift, uForm, uGaze;
        GLint uClock, uDig, uVar, uPup, uK, uA, uB, uW, uShock, uBgStyle, uCursorFx, uCompanion, uWorld, uEye, uOwn, uAct, uWt, uDet;
        GLint uHead, uViewOff, uViewScale, uSpine, uTrail, uPart, uLink, uNear, uNearE, uGal, uGalB, uFlash;
        void load(GLuint p) {
            auto g = [&](const char* n) { return glGetUniformLocation(p, n); };
            uRes = g("uRes"); uSub = g("uSub"); uPx = g("uPx"); uPosY = g("uPosY"); uMouse = g("uMouse"); uLight = g("uLight");
            uS = g("uS"); uCell = g("uCell"); uT = g("uT"); uOpen = g("uOpen"); uPupil = g("uPupil"); uSlit = g("uSlit");
            uStorm = g("uStorm"); uPh = g("uPh"); uDust = g("uDust"); uNoise = g("uNoise"); uLash = g("uLash"); uLift = g("uLift");
            uForm = g("uForm"); uGaze = g("uGaze"); uClock = g("uClock"); uDig = g("uDig"); uVar = g("uVar"); uPup = g("uPup");
            uK = g("uK"); uA = g("uA"); uB = g("uB"); uW = g("uW"); uShock = g("uShock"); uBgStyle = g("uBgStyle");
            uCursorFx = g("uCursorFx"); uCompanion = g("uCompanion"); uWorld = g("uWorld"); uEye = g("uEye"); uOwn = g("uOwn");
            uAct = g("uAct"); uWt = g("uWt"); uDet = g("uDet"); uHead = g("uHead"); uViewOff = g("uViewOff"); uViewScale = g("uViewScale");
            uSpine = g("uSpine"); uTrail = g("uTrail"); uPart = g("uPart"); uLink = g("uLink"); uNear = g("uNear"); uNearE = g("uNearE"); uGal = g("uGal"); uGalB = g("uGalB"); uFlash = g("uFlash");
        }
    };
    struct CellsU {
        GLint uTex, uInk, uPrev, uGrid, uN, uT, uStorm, uShape, uKeep, uOrder, uCon, uBri, uShadow, uCover, uFlick;
        void load(GLuint p) {
            auto g = [&](const char* n) { return glGetUniformLocation(p, n); };
            uTex = g("uTex"); uInk = g("uInk"); uPrev = g("uPrev"); uGrid = g("uGrid"); uN = g("uN"); uT = g("uT"); uStorm = g("uStorm");
            uShape = g("uShape"); uKeep = g("uKeep"); uOrder = g("uOrder"); uCon = g("uCon"); uBri = g("uBri"); uShadow = g("uShadow");
            uCover = g("uCover"); uFlick = g("uFlick");
        }
    };
    struct BloomU {
        GLint uTex, uAdd, uSize, uPix, uUp, uKeepW, uAddW;
        void load(GLuint p) {
            auto g = [&](const char* n) { return glGetUniformLocation(p, n); };
            uTex = g("uTex"); uAdd = g("uAdd"); uSize = g("uSize"); uPix = g("uPix"); uUp = g("uUp"); uKeepW = g("uKeepW"); uAddW = g("uAddW");
        }
    };
    struct ComposeU {
        GLint uCells, uAtlas, uGlowTex, uTex, uPx, uGrid, uCellPx, uOff, uT, uGlow, uFx, uBraille, uFinish, uAmt, uBack;
        void load(GLuint p) {
            auto g = [&](const char* n) { return glGetUniformLocation(p, n); };
            uCells = g("uCells"); uAtlas = g("uAtlas"); uGlowTex = g("uGlowTex"); uTex = g("uTex"); uPx = g("uPx"); uGrid = g("uGrid");
            uCellPx = g("uCellPx"); uOff = g("uOff"); uT = g("uT"); uGlow = g("uGlow"); uFx = g("uFx"); uBraille = g("uBraille");
            uFinish = g("uFinish"); uAmt = g("uAmt"); uBack = g("uBack");
        }
    };
    struct SceneEntry { int key = -1; GLuint p = 0; SceneU u{}; };
    std::string sceneSrc, error, lastError; std::vector<SceneEntry> scenes; std::vector<int> failedKeys;
    GLuint cells = 0, bloom = 0, compose = 0, vao = 0; CellsU cu{}; BloomU bu{}; ComposeU pu{};
    GLuint build(std::string fs, std::string& err) {
        size_t nl = fs.find('\n'); fs = "#version 330 core" + fs.substr(nl); GLuint p = glCreateProgram();
        const char* src[2] = {"#version 330 core\nvoid main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0,1);}", fs.c_str()};
        for (int i = 0; i < 2; i++) {
            GLuint s = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); GLint ok; char log[2048]; glShaderSource(s, 1, &src[i], nullptr); glCompileShader(s);
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { glGetShaderInfoLog(s, sizeof log, nullptr, log); err += log; } glAttachShader(p, s); glDeleteShader(s);
        }
        GLint ok; char log[2048]; glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glGetProgramInfoLog(p, sizeof log, nullptr, log); err += log; }
        return p;
    }
    void init(std::string sc, const std::string& ce, const std::string& bl, const std::string& co) {
        sceneSrc = std::move(sc); error.clear(); lastError.clear(); failedKeys.clear();
        glGenVertexArrays(1, &vao); glBindVertexArray(vao);
        if (!getScene(0, 0, 0, true)) error += lastError;
        cells = build(ce, error); cu.load(cells);
        bloom = build(bl, error); bu.load(bloom);
        compose = build(co, error); pu.load(compose);
    }
    SceneEntry* getScene(int bg, int comp, int cfx, bool eye, bool linked = false) {
        int key = (bg & 15) | ((comp & 15) << 4) | ((cfx & 15) << 8) | (eye ? 1 << 12 : 0) | (linked ? 1 << 13 : 0);
        for (size_t i = 0; i < scenes.size(); i++) if (scenes[i].key == key) {
            if (i + 1 != scenes.size()) { SceneEntry e = scenes[i]; scenes.erase(scenes.begin() + i); scenes.push_back(e); }
            return &scenes.back();
        }
        for (int k : failedKeys) if (k == key) return nullptr;
        size_t nl = sceneSrc.find('\n');
        std::string defs = std::string("\n#define BG ") + std::to_string(bg) + "\n#define COMP " + std::to_string(comp) + "\n#define CFX " + std::to_string(cfx) + "\n#define EYE " + (eye ? "true" : "false") + (linked ? "\n#define LINK 1\n" : "\n");
        std::string err;
        GLuint p = build(sceneSrc.substr(0, nl) + defs + sceneSrc.substr(nl + 1), err);
        if (!err.empty() || !p) { lastError = err.empty() ? "scene program failed" : err; failedKeys.push_back(key); if (p) glDeleteProgram(p); return nullptr; }
        lastError.clear();
        SceneEntry e; e.key = key; e.p = p; e.u.load(p); scenes.push_back(e);
        if (scenes.size() > 12) { glDeleteProgram(scenes.front().p); scenes.erase(scenes.begin()); }
        return &scenes.back();
    }
    void release() {
        for (auto& e : scenes) if (e.p) glDeleteProgram(e.p); scenes.clear(); failedKeys.clear();
        if (cells) glDeleteProgram(cells); if (bloom) glDeleteProgram(bloom); if (compose) glDeleteProgram(compose);
        if (vao) glDeleteVertexArrays(1, &vao);
        cells = bloom = compose = vao = 0;
    }
};

struct Painter {
    struct Target { GLuint t = 0, f = 0; int w = 0, h = 0; };
    Programs& P; Target scene, cells[2], down[5], up[4], out; GLuint atlas = 0, ink = 0; int flip = 0;
    int sw = 0, sh = 0, W = 0, H = 0, cw = 0, ch = 0, cols = 0, rows = 0, N = 0, subX = 2, subY = 2, order = 0; bool shape = false;
    explicit Painter(Programs& p) : P(p) {}

    static void bind(int n, GLuint t) { glActiveTexture(GL_TEXTURE0 + n); glBindTexture(GL_TEXTURE_2D, t); }
    static void params(int filter) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }
    void size(Target& o, int w, int h, bool linear, int fmt = GL_RGBA16F) {
        if (!o.t) { glGenTextures(1, &o.t); glGenFramebuffers(1, &o.f); }
        GLenum type = fmt == GL_RGB10_A2 ? GL_UNSIGNED_INT_2_10_10_10_REV : GL_UNSIGNED_BYTE;
        o.w = w; o.h = h; bind(0, o.t); glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, GL_RGBA, type, nullptr); params(linear ? GL_LINEAR : GL_NEAREST);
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
        size(scene, cols * subX, rows * subY, true, GL_RGB10_A2); size(cells[0], cols, rows, false, GL_RGBA16F); size(cells[1], cols, rows, false, GL_RGBA16F);
        int bw = std::min(480, cols * subX), bh = std::max(2, (int)std::lround(bw * (double)rows * ch / (cols * cw)));
        for (int i = 0; i < 5; i++) { size(down[i], std::max(2, bw >> i), std::max(2, bh >> i), true, GL_RGB10_A2); if (i < 4) size(up[i], down[i].w, down[i].h, true, GL_RGBA16F); }
        if (W != sw || H != sh) size(out, W, H, true, GL_RGBA8); else if (out.t) { glDeleteTextures(1, &out.t); glDeleteFramebuffers(1, &out.f); out = {}; }
    }
    float eye(const Settings& S) const { return std::min(W * .385f, H * .62f) * S.c.scale / 100; }
    float posY(const Settings& S) const { return .09f - S.c.pos / 100 * H / eye(S); }
    void toEye(const Settings& S, float x, float y, float& ex, float& ey) const { float s = eye(S), k = W / (float)sw; ex = (x * k - W / 2.f) / s; ey = (H / 2.f - y * k) / s + posY(S); }

    void pass(Target& dst, const Target& src, GLuint add, float isUp, float keep, float more) {
        const auto& b = P.bu; glBindFramebuffer(GL_FRAMEBUFFER, dst.f); glViewport(0, 0, dst.w, dst.h); bind(1, add ? add : src.t); bind(0, src.t);
        glUniform2f(b.uSize, dst.w, dst.h); glUniform2f(b.uPix, 1.f / src.w, 1.f / src.h); glUniform1f(b.uUp, isUp); glUniform1f(b.uKeepW, keep); glUniform1f(b.uAddW, more); glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    bool draw(const Eye& e, float viewOffX = 0, float viewOffY = 0, float viewScale = 1, float overridePosY = 1e9f) {
        const Settings& S = *e.S; auto* se = P.getScene(S.c.bg_style, S.c.companion, S.c.cursor_fx, e.eyeOn, e.lk.lead != nullptr); if (!se) return false;
        const auto& u = se->u; float s = eye(S), storm = e.storm * e.storm * (3 - 2 * e.storm) * S.c.glitch / 100; glBindVertexArray(P.vao);
        glBindFramebuffer(GL_FRAMEBUFFER, scene.f); glViewport(0, 0, scene.w, scene.h); glUseProgram(se->p);
        glUniform2f(u.uRes, scene.w, scene.h); glUniform2f(u.uSub, subX, subY); glUniform2f(u.uPx, cols * cw, rows * ch); glUniform1f(u.uPosY, overridePosY < 1e8f ? overridePosY : posY(S)); glUniform2f(u.uMouse, e.smx, e.smy); glUniform1f(u.uLight, e.light * S.c.light / 100);
        glUniform1f(u.uS, s); glUniform1f(u.uCell, cw / s); glUniform1f(u.uT, (float)e.gt); glUniform1f(u.uOpen, e.open); glUniform1f(u.uPupil, e.pupil); glUniform1f(u.uSlit, e.slit); glUniform1f(u.uStorm, storm); glUniform1f(u.uPh, (float)e.ph);
        glUniform1f(u.uDust, S.c.dust / 100); glUniform1f(u.uNoise, S.c.noise / 100); glUniform1f(u.uLash, S.c.lashes ? 1.f : 0.f); glUniform1f(u.uLift, e.lift); glUniform1i(u.uForm, e.form); glUniform2f(u.uGaze, e.yaw, e.pitch);
        SYSTEMTIME t; GetLocalTime(&t); const double T = 6.283185307; double sec = t.wSecond + (S.c.dial_sec == 1 ? 0 : t.wMilliseconds / 1000.0), min = t.wMinute + sec / 60, hr = t.wHour % 12 + min / 60;
        glUniform3f(u.uClock, (float)(hr / 12 * T), (float)(min / 60 * T), (float)(sec / 60 * T)); int h = S.c.dial_24 ? t.wHour : t.wHour % 12 ? t.wHour % 12 : 12; glUniform4i(u.uDig, h / 10, h % 10, t.wMinute / 10, t.wMinute % 10);
        glUniform1i(u.uVar, e.style); glUniform1i(u.uPup, S.c.iris_pupil); auto k = e.controls(); glUniform4fv(u.uK, 1, k.data());
        glUniform3f(u.uA, e.col[0], e.col[1], e.col[2]); glUniform3f(u.uB, e.col[3], e.col[4], e.col[5]); glUniform3f(u.uW, e.col[6], e.col[7], e.col[8]);
        if (u.uShock >= 0) { float q[16]; for (int i = 0; i < 4; i++) { q[i * 4] = e.shocks[i].x; q[i * 4 + 1] = e.shocks[i].y; q[i * 4 + 2] = float(e.now - e.shocks[i].at); q[i * 4 + 3] = e.shocks[i].on; } glUniform4fv(u.uShock, 4, q); }
        glUniform1i(u.uBgStyle, S.c.bg_style); glUniform1i(u.uCursorFx, S.c.cursor_fx); glUniform1i(u.uCompanion, S.c.companion);
        glUniform4f(u.uWorld, e.wu, e.ex, e.ey, 0); glUniform1f(u.uEye, e.eyeOn); glUniform1f(u.uOwn, S.c.world && S.c.world_col); glUniform1f(u.uAct, e.light); glUniform1f(u.uWt, (float)std::fmod(e.wc, 3600)); glUniform1f(u.uDet, S.c.world_detail / 100);
        if (u.uHead >= 0) { float hd[24]; for (int i = 0; i < 3; i++) { auto& p_ = e.puffs[i]; const float v[8] = {e.heads[i][0] * e.ex, e.heads[i][1] * e.ey, e.heads[i][2], p_.grow, p_.dx, p_.dy, p_.age, 0}; for (int m = 0; m < 4; m++) { hd[i * 4 + m] = v[m]; hd[12 + i * 4 + m] = v[4 + m]; } } glUniform4fv(u.uHead, 6, hd); }
        glUniform2f(u.uViewOff, viewOffX, viewOffY); glUniform1f(u.uViewScale, viewScale);
        if (e.lk.lead) { // the world goes on next door
            const Link& l = e.lk; float a[12] = {}, b[12] = {}; for (size_t i = 0; i < l.peers.size() && i < 3; i++) { const Peer& p = l.peers[i]; const float A[4] = {p.x, p.y, p.k, 1}, B[4] = {p.e->lk.at.ex(), p.e->lk.at.ey(), (float)p.e->lk.idx, 0}; std::memcpy(a + i * 4, A, sizeof A); std::memcpy(b + i * 4, B, sizeof B); }
            glUniform4f(u.uLink, l.up.x, l.up.y, l.up.k, (float)l.idx); glUniform4fv(u.uNear, 3, a); glUniform4fv(u.uNearE, 3, b); glUniform4fv(u.uGal, 5, l.gal[0]); glUniform4fv(u.uGalB, 5, l.galB[0]); glUniform4fv(u.uFlash, 1, l.flash);
        }
        if (u.uSpine >= 0) { const auto& spine = e.led() ? e.lk.lead->spine : e.spine; float sp[64]; for (int i = 0; i < 16; i++) { sp[i * 4] = spine[i].x; sp[i * 4 + 1] = spine[i].y; sp[i * 4 + 2] = spine[i].z; sp[i * 4 + 3] = spine[i].w; } glUniform4fv(u.uSpine, 16, sp); }
        if (u.uTrail >= 0) { float tr[32]; for (int i = 0; i < 8; i++) { tr[i * 4] = e.trail[i].x; tr[i * 4 + 1] = e.trail[i].y; tr[i * 4 + 2] = e.trail[i].age; tr[i * 4 + 3] = e.trail[i].on; } glUniform4fv(u.uTrail, 8, tr); }
        if (u.uPart >= 0) { float pt[96]; for (int i = 0; i < 24; i++) { pt[i * 4] = e.parts[i].x; pt[i * 4 + 1] = e.parts[i].y; pt[i * 4 + 2] = e.parts[i].life > 0 ? std::clamp(e.parts[i].life / std::max(e.parts[i].max, .01f), 0.f, 1.f) : 0.f; pt[i * 4 + 3] = float(e.parts[i].kind); } glUniform4fv(u.uPart, 24, pt); }
        glDrawArrays(GL_TRIANGLES, 0, 3);

        Target &old = cells[flip], &cur = cells[flip ^= 1]; const auto& c = P.cu; glBindFramebuffer(GL_FRAMEBUFFER, cur.f); glViewport(0, 0, cols, rows); glUseProgram(P.cells); bind(2, old.t); if (ink) bind(1, ink); bind(0, scene.t);
        glUniform1i(c.uTex, 0); glUniform1i(c.uInk, 1); glUniform1i(c.uPrev, 2); glUniform2f(c.uGrid, cols, rows); glUniform1f(c.uN, N); glUniform1f(c.uT, (float)e.gt); glUniform1f(c.uStorm, storm); glUniform1f(c.uShape, shape); glUniform1f(c.uKeep, 1); glUniform1i(c.uOrder, order);
        glUniform1f(c.uCon, S.c.contrast / 100); glUniform1f(c.uBri, S.c.bright / 100); glUniform1f(c.uShadow, S.c.shadows / 100); glUniform1f(c.uCover, S.c.coverage / 100); glUniform1f(c.uFlick, S.c.flicker / 100); glDrawArrays(GL_TRIANGLES, 0, 3);

        bool fx = S.c.gfx_fx, glow = fx && S.c.glow > 0;
        if (glow) {
            glUseProgram(P.bloom); glUniform1i(P.bu.uTex, 0); glUniform1i(P.bu.uAdd, 1); for (int i = 0; i < 5; i++) pass(down[i], i ? down[i - 1] : scene, 0, 0, 0, 0);
            const float keep[4] = {.30f, .34f, .38f, .42f}, more[4] = {.80f, .82f, .85f, .80f}; for (int i = 3; i >= 0; i--) pass(up[i], i == 3 ? down[4] : up[i + 1], down[i].t, 1, keep[i], more[i]);
        }
        bool scaled = W != sw || H != sh; const auto& q = P.pu; glBindFramebuffer(GL_FRAMEBUFFER, scaled ? out.f : 0); glViewport(0, 0, W, H); glUseProgram(P.compose); bind(3, scene.t); bind(2, up[0].t); bind(1, atlas); bind(0, cur.t);
        glUniform1i(q.uCells, 0); glUniform1i(q.uAtlas, 1); glUniform1i(q.uGlowTex, 2); glUniform1i(q.uTex, 3); glUniform2f(q.uPx, W, H); glUniform2f(q.uGrid, cols, rows); glUniform2f(q.uCellPx, cw, ch); glUniform2f(q.uOff, std::floor((W - cols * cw) / 2.f), std::floor((H - rows * ch) / 2.f));
        glUniform1f(q.uT, (float)e.gt); glUniform1f(q.uGlow, glow ? S.c.glow / 100 : 0); glUniform1f(q.uFx, fx); glUniform1i(q.uBraille, order == 3); glUniform1i(q.uFinish, S.c.finish); glUniform1f(q.uAmt, S.c.finish_amt / 100); glUniform1f(q.uBack, S.c.backdrop / 100); glDrawArrays(GL_TRIANGLES, 0, 3);
        if (scaled) { glBindFramebuffer(GL_READ_FRAMEBUFFER, out.f); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); glBlitFramebuffer(0, 0, W, H, 0, 0, sw, sh, GL_COLOR_BUFFER_BIT, GL_LINEAR); }
        return true;
    }
};
