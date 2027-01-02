// Vigil for Windows. Three threads: this one runs the tray and settings window, one looks after the
// wallpaper windows (they live inside Explorer, so they must always answer quickly), and one draws.
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wtsapi32.h>
#include <mmsystem.h>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>
#include "desktop.hpp"
#include "painter.hpp"
#include "update.hpp"
#include "webview.hpp"

enum { WM_TRAY = WM_APP + 1, WM_STATS, WM_TAP, WM_CMD, WM_MAKE, WM_DROPALL, WM_SHOWUI, WM_DRESS, WM_UPDATE };
enum { ID_OPEN = 100, ID_NEXT, ID_SURPRISE, ID_PAUSE, ID_START, ID_QUIT, ID_ICONS, ID_BAR, ID_UPDATE };
static const wchar_t *APP = L"Vigil", *RUN = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

struct Options { bool background = false, test = false, quitAfter = false; int w = 0, h = 0, screens = 1; double seconds = 0; std::wstring snapshot, settings, bench, updates; bool updated = false, replace = false; } opt;
static HINSTANCE inst; static HWND mainWnd, uiWnd, hostWnd; static std::wstring dataDir, localDir; static json tables, state, presets = json::array(); static UINT taskbarMsg; static WebView web; static bool uiReady = false;

static void logf(const char* f, ...) { static std::mutex m; std::lock_guard<std::mutex> g(m); FILE* o = _wfopen((localDir + L"\\vigil.log").c_str(), L"a"); if (!o) return; SYSTEMTIME t; GetLocalTime(&t); fprintf(o, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond); va_list a; va_start(a, f); vfprintf(o, f, a); va_end(a); fputc('\n', o); fclose(o); }
static std::string resource(int id) { HRSRC r = FindResourceW(inst, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA); return r ? std::string((const char*)LockResource(LoadResource(inst, r)), SizeofResource(inst, r)) : std::string(); }
static std::string jstr(const json& o, const char* k, const std::string& d = "") { auto a = o.find(k); return a != o.end() && a->is_string() ? a->get<std::string>() : d; }
static int jint(const json& o, const char* k, int d = 0) { auto a = o.find(k); return a != o.end() && (a->is_number() || a->is_boolean()) ? (int)Settings::num(*a) : d; }
static bool jbool(const json& o, const char* k, bool d = false) { auto a = o.find(k); return a != o.end() && (a->is_boolean() || a->is_number()) ? Settings::num(*a) != 0.f : d; }
static json joff(const json& o) { auto a = o.find("app"); if (a == o.end() || !a->is_object()) return json::array(); auto f = a->find("off"); return f != a->end() && f->is_array() ? *f : json::array(); }
static void sanitizeSettings(json& j) {
    if (!j.is_object()) { j = json::object(); return; }
    if (j.contains("app")) { auto& a = j["app"]; if (!a.is_object()) j.erase("app"); else for (auto it = a.begin(); it != a.end();) { if (it.key() == "off") { if (!it->is_array()) { it = a.erase(it); continue; } json clean = json::array(); for (auto& x : *it) if (x.is_string()) clean.push_back(x); *it = std::move(clean); ++it; } else it = it->is_number() || it->is_boolean() ? std::next(it) : a.erase(it); } }
    for (const char* k : {"form", "look"}) if (j.contains(k) && !j[k].is_number()) j.erase(k);
    if (j.contains("displays")) { auto& d = j["displays"]; if (!d.is_object()) j.erase("displays"); else for (auto it = d.begin(); it != d.end();) it = !it.key().empty() && it->is_object() ? std::next(it) : d.erase(it); }
    j.erase("presets");
}
static json sanitizePresets(const json& p) { json out = json::array(); if (p.is_array()) for (auto& x : p) if (x.is_object() && out.size() < 24) out.push_back(x); return out; }

// ---------------------------------------------------------------- shared between threads
struct Stats { double fps = 0, gpu = 0, cpu = 0; int w = 0, h = 0, cols = 0, rows = 0, level = 3, form = 0, style = 0, hz = 60, screens = 0, active = 0; std::string gpuName, why; };
static struct Shared {
    std::mutex m; json settings; bool fresh = false; std::vector<std::pair<int, std::string>> cmds, clears; std::vector<POINT> taps; std::vector<int> cover; std::vector<desktop::Monitor> mons; Stats stats; std::vector<std::pair<HWND, desktop::Monitor>> wins;
    std::atomic<bool> made{false}, quit{false}, rebuild{false}, paused{false}, locked{false}, dark{false}, battery{false}; HANDLE wake = nullptr;
} sh;

// ---------------------------------------------------------------- wallpaper windows
static const std::string EVERY = "*"; // who a command is for: one display's id, "" for those that follow the look for all displays, or every one
static std::vector<desktop::Monitor> screensNow() { // in a window, for tests: one or more of them side by side
    auto ms = desktop::monitors(); if (!opt.w) return ms; desktop::Monitor t; if (!ms.empty()) t = ms[0]; ms.clear();
    for (int k = 0; k < opt.screens; k++) { int x = 40 + k * (opt.w + 20); t.rc = {x, 40, x + opt.w, 40 + opt.h}; t.name = t.id = k ? L"Test window " + std::to_wstring(k + 1) : L"Test window"; ms.push_back(t); }
    return ms;
}
static LRESULT CALLBACK wallProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_ERASEBKGND: return 1; case WM_PAINT: { ValidateRect(h, nullptr); if (GetUpdateRect(h, nullptr, FALSE)) { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); } return 0; } case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_LBUTTONUP: if (opt.w) { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); { std::lock_guard<std::mutex> g(sh.m); sh.taps.push_back(p); } SetEvent(sh.wake); } return 0;
        case WM_CLOSE: if (opt.w) PostMessageW(mainWnd, WM_COMMAND, ID_QUIT, 0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static desktop::Layer layer; // guarded by sh.m
static desktop::Layer layerNow() { std::lock_guard<std::mutex> g(sh.m); return layer; }
static LRESULT CALLBACK hostProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static std::vector<HWND> mine;
    if (m == WM_DROPALL || m == WM_MAKE) {
        { std::lock_guard<std::mutex> g(sh.m); sh.wins.clear(); sh.made = false; } // or the timer would take this for Explorer restarting
        for (HWND x : mine) if (IsWindow(x)) DestroyWindow(x); mine.clear(); if (m == WM_DROPALL) return 0; std::vector<std::pair<HWND, desktop::Monitor>> out; json off; { std::lock_guard<std::mutex> g(sh.m); off = joff(sh.settings); }
        auto ms = screensNow(); if (!opt.w) { auto l = desktop::find(); std::lock_guard<std::mutex> g(sh.m); layer = l; }
        HWND last = nullptr;
        for (auto& mo : ms) {
            if (std::find(off.begin(), off.end(), WebView::narrow(mo.id.c_str())) != off.end()) continue;
            HWND x = CreateWindowExW(opt.w ? 0 : WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"VigilWallpaper", opt.w ? L"Vigil test" : L"Vigil wallpaper", WS_POPUP, mo.rc.left, mo.rc.top, mo.rc.right - mo.rc.left, mo.rc.bottom - mo.rc.top + (opt.w ? 0 : 1), nullptr, nullptr, inst, nullptr);
            if (!x) continue; if (opt.w) ShowWindow(x, SW_SHOWNOACTIVATE); else { desktop::place(x, layer, mo.rc, last); last = x; } mine.push_back(x); out.push_back({x, mo});
        }
        desktop::sink(layer, last); logf("wallpaper windows: %d of %d screens, %s desktop", (int)out.size(), (int)ms.size(), opt.w ? "test" : layer.raised ? "raised" : layer.parent ? "classic" : "no"); std::lock_guard<std::mutex> g(sh.m); sh.wins = out; sh.mons = ms; sh.made = true; PostMessageW(mainWnd, WM_DRESS, 0, 0); /* the timer that hides the icons and the taskbar stops while paused */ return (LRESULT)out.size();
    }
    return DefWindowProcW(h, m, w, l);
}
static void hostThread(HANDLE ready) {
    WNDCLASSW c = {}; c.lpfnWndProc = hostProc; c.hInstance = inst; c.lpszClassName = L"VigilHost"; RegisterClassW(&c); hostWnd = CreateWindowW(L"VigilHost", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, inst, nullptr); SetEvent(ready);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { if (m.message == WM_QUIT) break; DispatchMessageW(&m); }
}

// ---------------------------------------------------------------- drawing
struct Screen { HWND h; HDC dc; desktop::Monitor mon; std::string id; bool own; Settings S, old; Eye eye; Painter p; int w, ht, swap = -1; bool dirty = true; Screen(HWND a, const desktop::Monitor& m, const json& all, int level, Programs& pr, unsigned seed) : h(a), dc(GetDC(a)), mon(m), id(WebView::narrow(m.id.c_str())), S(settings(all, id, level)), eye(&S, seed), p(pr) { own = ownLook(all, id); RECT r; GetClientRect(h, &r); w = r.right; ht = r.bottom; }
    static Settings settings(const json& all, const std::string& id, int level) { Settings s; s.load(tables, lookFor(all, id)); s.autoLevel = level; s.syncLevel(); return s; }
    bool hears(const std::string& to) const { return to == EVERY || (to.empty() ? !own : to == id); } };
static void pixelFormat(HDC dc) { PIXELFORMATDESCRIPTOR d = {}; d.nSize = sizeof d; d.nVersion = 1; d.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER | 0x8000 /* PFD_SUPPORT_COMPOSITION */; d.iPixelType = PFD_TYPE_RGBA; d.cColorBits = 32; SetPixelFormat(dc, ChoosePixelFormat(dc, &d), &d); }
static double seconds() { static LARGE_INTEGER f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q; }(); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void savePicture(const std::wstring& path, int w, int h) {
    std::vector<BYTE> b(size_t(w) * h * 4); glBindFramebuffer(GL_FRAMEBUFFER, 0); glReadBuffer(GL_BACK); glPixelStorei(GL_PACK_ALIGNMENT, 4); glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, b.data());
    BITMAPFILEHEADER f = {0x4D42, (DWORD)(54 + b.size()), 0, 0, 54}; BITMAPINFOHEADER i = {40, w, h, 1, 32, BI_RGB}; if (FILE* o = _wfopen(path.c_str(), L"wb")) { fwrite(&f, 14, 1, o); fwrite(&i, 40, 1, o); fwrite(b.data(), 1, b.size(), o); fclose(o); }
}
static bool layoutChanged(const Settings& a, const Settings& b) {
    return a.level() != b.level() || a.i("gfx") != b.i("gfx") || a.i("look") != b.i("look") ||
        a.r("chars") != b.r("chars") || a.r("density") != b.r("density") || a.s("own_chars") != b.s("own_chars") ||
        a.c.gfx_scale != b.c.gfx_scale || a.c.gfx_samp != b.c.gfx_samp || a.c.gfx_cols != b.c.gfx_cols || a.c.gfx_shape != b.c.gfx_shape;
}
static bool drawUntil() { // true: the graphics driver was reset, so start again with a fresh context
    WNDCLASSW c = {}; c.style = CS_OWNDC; c.lpfnWndProc = wallProc; c.hInstance = inst; c.lpszClassName = L"VigilWallpaper"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW); RegisterClassW(&c);
    WNDCLASSW kc = {}; kc.style = CS_OWNDC; kc.lpfnWndProc = DefWindowProcW; kc.hInstance = inst; kc.lpszClassName = L"VigilKeep"; RegisterClassW(&kc);
    HWND keep = nullptr; HDC kdc = nullptr; HGLRC boot = nullptr; // a hidden window keeps the context alive. Message-only if the driver allows it, so nothing Windows sends to every window has to wait for this thread
    for (HWND parent : {HWND_MESSAGE, (HWND)nullptr}) {
        keep = CreateWindowW(L"VigilKeep", L"", WS_POPUP, 0, 0, 1, 1, parent, nullptr, inst, nullptr); if (!keep) continue; kdc = GetDC(keep); pixelFormat(kdc); boot = wglCreateContext(kdc); if (boot && wglMakeCurrent(kdc, boot)) break;
        if (boot) wglDeleteContext(boot); boot = nullptr; ReleaseDC(keep, kdc); DestroyWindow(keep); keep = nullptr;
    }
    auto mk = boot ? (PFNWGLCREATECONTEXTATTRIBSARBPROC)(void*)wglGetProcAddress("wglCreateContextAttribsARB") : nullptr; const int at[] = {0x2091, 3, 0x2092, 3, 0x9126, 1, 0x2094, 4 /* robust */, 0x8256, 0x8252 /* tell us about resets */, 0}, plain[] = {0x2091, 3, 0x2092, 3, 0x9126, 1, 0}; HGLRC gl = mk ? mk(kdc, nullptr, at) : nullptr; if (!gl && mk) gl = mk(kdc, nullptr, plain); if (gl) { wglMakeCurrent(kdc, gl); wglDeleteContext(boot); } else gl = boot;
    const char *ren = gl ? (const char*)glGetString(GL_RENDERER) : nullptr, *ver = gl ? (const char*)glGetString(GL_VERSION) : nullptr;
    std::string gpu = ren ? ren : "unknown"; bool ok = gl && loadGL(); Programs prog; auto resetStatus = gl ? (GLenum(APIENTRY*)())(void*)wglGetProcAddress("glGetGraphicsResetStatusARB") : nullptr; auto swapInterval = gl ? (BOOL(WINAPI*)(int))(void*)wglGetProcAddress("wglSwapIntervalEXT") : nullptr;
    if (ok) prog.init(resource(10), resource(11), resource(12), resource(13));
    logf("graphics: %s, OpenGL %s", gpu.c_str(), ver ? ver : "unknown");
    if (!ok || !prog.error.empty()) { logf("graphics failed: %s", prog.error.empty() ? "no OpenGL context" : prog.error.c_str()); if (gl) { prog.release(); wglMakeCurrent(nullptr, nullptr); wglDeleteContext(gl); } if (keep) { ReleaseDC(keep, kdc); DestroyWindow(keep); } std::lock_guard<std::mutex> g(sh.m); sh.stats.gpuName = gpu; sh.stats.why = "This graphics driver can't run Vigil. Updating it usually helps."; PostMessageW(mainWnd, WM_STATS, 0, 0); return false; }
    json all; Settings S, old; { std::lock_guard<std::mutex> g(sh.m); all = sh.settings; S.load(tables, all); sh.stats.gpuName = gpu; } std::vector<std::unique_ptr<Screen>> scr; std::vector<int> cover; std::vector<Shown> shown; bool first = true; HDC curDC = kdc;
    GLuint query[4]; glGenQueries(4, query); int qi = 0; bool qbusy[4] = {}; double gpuMs = 0, cpuMs = 0; bool hiRes = false, periodOn = false; HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* high resolution */, TIMER_ALL_ACCESS); if (!timer) { timer = CreateWaitableTimerW(nullptr, FALSE, nullptr); hiRes = true; timeBeginPeriod(1); periodOn = true; }
    double last = seconds(), next = last, since = last, began = last, judged = last; int frames = 0, total = 0, top = 4, tried = 0, badSwaps = 0, over = 0, wasHz = 0; double held = last, hold = 120; size_t wasLive = 0, toldN = 0; std::string told; bool wasPaced = false, slept = false, lost = false, paced = false, eco = false, noVsync = false, snapped = false; double fps = 0;

    while (!sh.quit && !lost) {
        for (int i = 0; !sh.quit && i < 64; i++) { MSG m; if (!PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) break; DispatchMessageW(&m); }
        if (sh.quit) break;
        bool remake; { std::lock_guard<std::mutex> g(sh.m); remake = sh.rebuild.exchange(false) || first; if (remake) sh.made = false; }
        if (remake) { // screens changed, or Explorer restarted
            if (!wglMakeCurrent(kdc, gl)) { lost = true; break; } curDC = kdc; wasHz = 0; // the old windows may be gone already, and nothing is freed without a context
            for (auto& s : scr) { s->p.release(); ReleaseDC(s->h, s->dc); } scr.clear(); SendMessageW(hostWnd, WM_MAKE, 0, 0); std::vector<std::pair<HWND, desktop::Monitor>> w; { std::lock_guard<std::mutex> g(sh.m); w = sh.wins; }
            for (auto& x : w) { auto s = std::make_unique<Screen>(x.first, x.second, all, S.autoLevel, prog, opt.test ? 1u : GetTickCount() + (unsigned)scr.size() * 77); pixelFormat(s->dc); scr.push_back(std::move(s)); } first = false; next = last = seconds();
        }
        std::vector<std::pair<int, std::string>> cmds, clears; std::vector<POINT> taps; bool fresh = false;
        { std::lock_guard<std::mutex> g(sh.m); cmds.swap(sh.cmds); taps.swap(sh.taps); cover = sh.cover; if (sh.fresh) { old = S; int lv = S.autoLevel; all = sh.settings; S.load(tables, all); S.autoLevel = lv; if (old.c.gfx != S.c.gfx || old.c.fps != S.c.fps) { S.autoLevel = 3; top = 4; judged = seconds(); } S.syncLevel(); clears.swap(sh.clears); fresh = true; sh.fresh = false; } }
        if (fresh) {
            bool leftSpan = old.c.span != 0 && S.c.span == 0 && !scr.empty();
            for (size_t i = 0; i < scr.size(); i++) {
                Screen& s = *scr[i]; s.old = s.S; s.S = Screen::settings(all, s.id, S.autoLevel); s.own = ownLook(all, s.id); int clear = 0; for (auto& c : clears) if (s.hears(c.second)) clear |= c.first;
                if (leftSpan && i > 0) { s.eye.form = scr[0]->eye.form; s.eye.style = scr[0]->eye.style; }
                s.eye.changed(s.old, clear); if (leftSpan && s.own && s.S.i("form") == 0) s.eye.to(s.S.c.eye); if (layoutChanged(s.old, s.S)) s.dirty = true;
            }
        }
        for (auto& [k, to] : cmds) for (auto& s : scr) if (s->hears(to)) { if (k == ID_NEXT) s->eye.next(); else if (k >= 1000) s->eye.to(k - 1000); } // even while hidden, so the right eye is there when it comes back
        POINT cur = {}; GetCursorPos(&cur); int coverMode = S.c.cover, bat = S.c.battery; bool onBat = sh.battery; const char* why = "";
        if (sh.paused) why = "Paused"; else if (sh.locked || sh.dark) why = "Screen off"; else if (onBat && bat == 1) why = "Paused on battery";
        std::vector<Screen*> live; if (!*why) for (size_t i = 0; i < scr.size(); i++) { int cv = i < cover.size() ? cover[i] : 0; if (!(coverMode == 0 ? cv >= 1 : coverMode == 1 ? cv >= 2 : false)) live.push_back(scr[i].get()); } if (!*why && live.empty()) why = scr.empty() ? "No screens" : "Covered by a window";
        if (live.empty()) { // nothing to see, so do nothing at all
            if (!slept || told != why || toldN != scr.size()) { told = why; toldN = scr.size(); { std::lock_guard<std::mutex> g(sh.m); sh.stats.fps = sh.stats.gpu = sh.stats.cpu = 0; sh.stats.why = why; sh.stats.active = 0; sh.stats.screens = (int)scr.size(); } PostMessageW(mainWnd, WM_STATS, 0, 0); }
            if (sh.quit) break;
            if (periodOn) { timeEndPeriod(1); periodOn = false; }
            slept = true; MsgWaitForMultipleObjects(1, &sh.wake, FALSE, INFINITE, QS_ALLINPUT); continue; // whoever changes something sets sh.wake
        }
        bool span = !opt.w && S.c.span != 0 && scr.size() > 1;
        if (slept) { slept = false; wasHz = 0; if (hiRes && !periodOn) { timeBeginPeriod(1); periodOn = true; } if (span) scr[0]->eye.wake(); else for (auto* s : live) s->eye.wake(); last = next = seconds(); }
        std::stable_sort(live.begin(), live.end(), [](Screen* a, Screen* b) { return a->mon.hz < b->mon.hz; }); // the fastest display goes last and sets the pace
        // ---- pacing
        bool rest = S.c.gfx_idle; if (span) rest = rest && scr[0]->eye.resting(); else for (auto* s : live) rest = rest && s->eye.resting(); int cap = tables["fps"][std::clamp(S.c.fps, 0, 7)].get<int>(), hz = live.back()->mon.hz; bool eased = rest || (onBat && bat == 0); if (eased) cap = cap ? std::min(cap, 30) : 30; int want = cap == 0 || cap >= hz ? 1 : 0; if (want && noVsync) { want = 0; cap = hz; }
        paced = want == 1;
        if (rest != eco) { eco = rest; struct { ULONG v, c, s; } t = {1, 1, eco ? 1u : 0u}; static auto set = (BOOL(WINAPI*)(HANDLE, int, LPVOID, DWORD))(void*)GetProcAddress(GetModuleHandleW(L"kernel32"), "SetThreadInformation"); if (set) set(GetCurrentThread(), 3 /* power throttling */, &t, sizeof t); } // let Windows use efficiency cores while resting
        if (!want) { double step = 1.0 / cap, n = seconds(); if (n < next) { LARGE_INTEGER d; d.QuadPart = -(LONGLONG)((next - n) * 1e7); if (d.QuadPart < 0) { SetWaitableTimer(timer, &d, 0, nullptr, nullptr, FALSE); WaitForSingleObject(timer, 100); } } next = std::max(next + step, seconds() - step * .5); }
        double n = seconds(), gap = n - last; last = n; float dt = (float)std::min(.05, gap); double c0 = seconds();
        if (hz != wasHz || paced != wasPaced || live.size() != wasLive) { wasHz = hz; wasPaced = paced; wasLive = live.size(); frames = over = 0; since = n; } // count frames afresh, never half at one speed and half at another
        // ---- draw every visible screen
        if (qbusy[qi]) { GLint r = 0; glGetQueryObjectiv(query[qi], GL_QUERY_RESULT_AVAILABLE, &r); if (r) { GLuint64 ns; glGetQueryObjectui64v(query[qi], GL_QUERY_RESULT, &ns); if (ns < 500000000) gpuMs = gpuMs == 0 ? ns / 1e6 : gpuMs * .9 + ns / 1e7; qbusy[qi] = false; } } bool timing = !qbusy[qi], asking = false; size_t drew = 0; auto asked = [&] { if (asking) { glEndQuery(GL_TIME_ELAPSED); qbusy[qi] = true; qi = (qi + 1) % 4; asking = false; } };
        // ---- update all screens before drawing, leads before followers, so mixed-Hz linked displays stay in lockstep
        for (auto* s : live) if (s->dirty) {
            if (!curDC) { if (!wglMakeCurrent(kdc, gl)) { lost = true; break; } curDC = kdc; }
            s->p.layout(s->S, s->w, s->ht); s->dirty = false;
        }
        if (lost) break;
        SpanBox virt;
        if (span) {
            virt = {scr[0]->mon.rc.left, scr[0]->mon.rc.top, scr[0]->mon.rc.right, scr[0]->mon.rc.bottom};
            for (size_t i = 1; i < scr.size(); i++) { auto& r = scr[i]->mon.rc; virt.left = std::min<int>(virt.left, r.left); virt.top = std::min<int>(virt.top, r.top); virt.right = std::max<int>(virt.right, r.right); virt.bottom = std::max<int>(virt.bottom, r.bottom); }
            SpanSlice vs = spanSlice(virt, virt, S.c.scale, S.c.pos);
            scr[0]->eye.look((cur.x - vs.vcx) / vs.eye, (vs.vcy - cur.y) / vs.eye + vs.posY);
            for (auto& t : taps) if (t.x >= virt.left && t.y >= virt.top && t.x < virt.right && t.y < virt.bottom) scr[0]->eye.tap((t.x - vs.vcx) / vs.eye, (vs.vcy - t.y) / vs.eye + vs.posY);
            scr[0]->eye.update(dt, vs.posY, (virt.right - virt.left) * .5f / vs.eye, (virt.bottom - virt.top) * .5f / vs.eye);
        }
        if (scr.size() > 1) { // displays that touch and show the same world share it
            shown.clear(); for (auto& s : scr) { auto& r = s->mon.rc; bool on = !span && std::find(live.begin(), live.end(), s.get()) != live.end(); shown.push_back({&s->eye, {(float)r.left, (float)r.top, (float)r.right, (float)r.bottom, std::max(1.f, std::min(r.right - r.left, r.bottom - r.top) / 2.f * s->S.c.world_size / 100)}, on}); } linkTopology(shown, opt.w ? 24.f : 2.f);
            if (opt.test) { static int was = 0; int at = S.appi("test_galaxy", 0); if (at != was) { was = at; for (auto& s : scr) s->eye.lk.clock = at; } }
        }
        if (!span) {
            for (auto* s : live) { float e = s->p.eye(s->S); s->eye.room(s->p.posY(s->S), s->p.W / 2.f / e, s->p.H / 2.f / e); if (!s->eye.led()) s->eye.syncComp(); }
            for (auto* s : live) { float ex, ey; POINT q = cur; ScreenToClient(s->h, &q); s->p.toEye(s->S, (float)q.x, (float)q.y, ex, ey); s->eye.look(ex, ey);
                for (auto& t : taps) { POINT a = t; ScreenToClient(s->h, &a); if (a.x >= 0 && a.y >= 0 && a.x < s->w && a.y < s->ht) { s->p.toEye(s->S, (float)a.x, (float)a.y, ex, ey); s->eye.tap(ex, ey); } } }
            for (int pass = 0; pass < 2; pass++) for (auto* s : live) if (s->eye.led() == (pass == 1)) { float e = s->p.eye(s->S); s->eye.update(dt, s->p.posY(s->S), s->p.W / 2.f / e, s->p.H / 2.f / e); }
        }
        if (scr.size() > 1) linkGalaxies(shown);
        for (size_t i = 0; i < live.size(); i++) {
            Screen& s = *live[i]; bool okCur = true;
            if (live.size() == 1 && curDC == s.dc) { if (!IsWindow(s.h)) okCur = false; }
            else { okCur = wglMakeCurrent(s.dc, gl) != FALSE; if (okCur) curDC = s.dc; }
            if (!okCur) { // its window has gone, usually because Explorer restarted
                if (!IsWindow(s.h)) sh.rebuild = true; else if (++badSwaps > 60) lost = true;
                if (!wglMakeCurrent(kdc, gl)) lost = true; else curDC = kdc; if (lost) break; if (i == live.size() - 1) { asked(); paced = false; Sleep(16); } continue; // that one set the pace
            }
            drew++; if (timing && !asking && !qbusy[qi]) { glBeginQuery(GL_TIME_ELAPSED, query[qi]); asking = true; }
            bool drawn;
            if (span) {
                SpanBox mb = {s.mon.rc.left, s.mon.rc.top, s.mon.rc.right, s.mon.rc.bottom};
                SpanSlice sl = spanSlice(virt, mb, S.c.scale, S.c.pos);
                drawn = s.p.draw(scr[0]->eye, sl.viewOffX, sl.viewOffY, sl.viewScale, sl.posY);
            } else drawn = s.p.draw(s.eye);
            if (!drawn && !prog.lastError.empty()) { static std::string lastSceneErr; if (prog.lastError != lastSceneErr) { lastSceneErr = prog.lastError; logf("scene shader failed: %s", lastSceneErr.c_str()); } }
            if (!drawn) { if (i == live.size() - 1) asked(); drew--; continue; }
            if (i == live.size() - 1) asked();
            total++; if (!opt.snapshot.empty() && ((i == 0 && seconds() - began > opt.seconds) || (snapped && i > 0))) { savePicture(i ? opt.snapshot + L"." + std::to_wstring(i + 1) + L".bmp" : opt.snapshot, s.w, s.ht); snapped = true; if (i == live.size() - 1) opt.snapshot.clear(); if (opt.quitAfter && opt.snapshot.empty()) PostMessageW(mainWnd, WM_COMMAND, ID_QUIT, 0); }
            if (i == live.size() - 1) cpuMs = cpuMs * .9 + (seconds() - c0) * 100; 
            int iv = want && i == live.size() - 1 ? 1 : 0; if (swapInterval && (live.size() > 1 || s.swap != iv)) { swapInterval(iv); s.swap = iv; } // waiting on every display in turn would halve the frame rate
            if (SwapBuffers(s.dc)) badSwaps = 0; else { curDC = nullptr; if (IsWindow(s.h) && ++badSwaps > 60) lost = true; }
        }
        if (lost || !drew) { if (!lost && !sh.quit) Sleep(16); continue; }
        // ---- automatic quality: measure real GPU time and leave plenty for everything else
        double budget = 1000.0 / (cap ? std::min(cap, hz) : hz); if (opt.test) { Eye& te = span ? scr[0]->eye : live[0]->eye; static int was = -1; int now_ = te.form * 10 + te.style; if (now_ != was) { logf("eye: form %d style %d", now_ / 10, now_ % 10); was = now_; } static double told = 0; if (n - told > 2) { told = n; logf("%.1f fps, %dx%d, %d columns, level %d%s", fps, live[0]->p.W, live[0]->p.H, live[0]->p.cols - 1, S.level(), rest ? ", resting" : ""); } }
        if (eased) judged = n; // slowed down on purpose, which says nothing about full speed
        else if (S.c.gfx == 0 && n - judged > 1.5 && gpuMs > 0) {
            judged = n; int lv = S.autoLevel; if (gpuMs > budget * .55 && lv > 1) { S.autoLevel = lv - 1; top = std::min(top, S.autoLevel); if (lv == tried) hold = std::min(hold * 2, 3600.0); held = n; } else if (gpuMs < budget * .16) { if (lv < top) S.autoLevel = lv + 1; else if (top < 4 && n - held > hold) { tried = ++top; held = n; } /* a busy spell should not lower the quality for ever */ } if (S.autoLevel != lv) { S.syncLevel(); logf("auto quality %d -> %d (%.2f ms of %.2f)", lv, S.autoLevel, gpuMs, budget); gpuMs = 0; for (auto& s : scr) { s->S.autoLevel = S.autoLevel; s->S.syncLevel(); s->dirty = true; } }
        }
        frames++; if (n - since >= .5) { if (resetStatus && resetStatus()) lost = true; if (opt.test) { static int was = 0; int now_ = S.appi("test_reset", 0); if (now_ != was) lost = true; was = now_; } fps = frames / (n - since); frames = 0; since = n; over = paced && fps > hz * 1.25 ? over + 1 : 0; if (over >= 3) { noVsync = true; logf("vsync is being ignored (%.0f fps on %d Hz), using a timer", fps, hz); } Screen& s = *live.back(); Eye& fe = span ? scr[0]->eye : s.eye; { std::lock_guard<std::mutex> g(sh.m); auto& t = sh.stats; t.fps = fps; t.gpu = gpuMs; t.cpu = cpuMs; t.w = s.p.W; t.h = s.p.H; t.cols = s.p.cols - 1; t.rows = s.p.rows - 1; t.level = S.level(); t.form = fe.form; t.style = fe.style; t.hz = hz; t.why = ""; t.screens = (int)scr.size(); t.active = (int)live.size(); } PostMessageW(mainWnd, WM_STATS, 0, 0); }
    }
    logf("drew %d frames, last %.0f fps, gpu %.2f ms, cpu %.2f ms", total, fps, gpuMs, cpuMs); bool current = wglMakeCurrent(kdc, gl); if (current) glDeleteQueries(4, query); for (auto& s : scr) { if (current) s->p.release(); ReleaseDC(s->h, s->dc); } if (current) prog.release(); wglMakeCurrent(nullptr, nullptr); wglDeleteContext(gl); ReleaseDC(keep, kdc); DestroyWindow(keep); SendMessageW(hostWnd, WM_DROPALL, 0, 0); if (timer) CloseHandle(timer); if (periodOn) timeEndPeriod(1);
    if (lost) logf("the graphics driver was reset, starting again"); return lost;
}
static void renderThread() { while (drawUntil() && !sh.quit) Sleep(1000); }

// ---------------------------------------------------------------- settings on disk
static std::wstring settingsPath() { return opt.settings.empty() ? dataDir + L"\\settings.json" : opt.settings; }
static json readSettings() { std::ifstream f(settingsPath().c_str(), std::ios::binary); json j = json::parse(f, nullptr, false); 
    if (!j.is_object()) { if (f.is_open()) { f.close(); CopyFileW(settingsPath().c_str(), (settingsPath() + L".broken").c_str(), FALSE); logf("settings file could not be read, kept a copy"); } return json::object(); }
    presets = j.contains("presets") ? sanitizePresets(j["presets"]) : json::array(); // kept apart, so moving a slider does not carry them round
    sanitizeSettings(j); return j; }
static void knowDisplays() { std::vector<std::pair<std::string, std::string>> ids; for (auto& m : screensNow()) ids.push_back({WebView::narrow(m.name.c_str()), WebView::narrow(m.id.c_str())}); stableIds(state, ids); }
static void writeSettings() { std::wstring p = settingsPath(), t = p + L".new"; { json all = state; if (!presets.empty()) all["presets"] = presets; std::ofstream f(t.c_str(), std::ios::binary); f << all.dump(1, ' ', false, json::error_handler_t::replace); f.close(); if (!f) { logf("could not save settings"); DeleteFileW(t.c_str()); return; } }
    for (int k = 0; !MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING); k++) { DWORD e = GetLastError(); if (k < 5 && (e == ERROR_SHARING_VIOLATION || e == ERROR_ACCESS_DENIED)) { Sleep(30); continue; } /* a virus scanner or backup may have it open */ logf("could not save settings: error %lu", e); DeleteFileW(t.c_str()); return; } } // never leaves a half-written file
static int appi(const char* k, int d) { auto a = state.find("app"); if (a == state.end() || !a->is_object()) return d; auto v = a->find(k); return v != a->end() && (v->is_number() || v->is_boolean()) ? (int)Settings::num(*v) : d; } // the file may say true where the window says 1
static void dress(bool restore = false) { if (!opt.w) desktop::dress(layerNow().icons, restore || appi("icons", 1), restore || appi("taskbar", 1)); }
static std::vector<std::pair<ULONGLONG, POINT>> due; // clicks wait a moment, so the desktop has time to select the icon under them
static bool allCovered = false;
static void rawInput(bool on) {
    static bool cur = false; if (opt.w || on == cur) return; cur = on;
    RAWINPUTDEVICE r = {1, 2, on ? (DWORD)RIDEV_INPUTSINK : (DWORD)RIDEV_REMOVE, on ? mainWnd : nullptr};
    RegisterRawInputDevices(&r, 1, sizeof r);
    if (!on) { due.clear(); if (mainWnd) KillTimer(mainWnd, 5); }
}
static void nudge() { // something changed. While nothing can be seen, the timer and raw mouse input stop too
    static bool ticking = false; bool want = !(sh.paused || sh.locked || sh.dark || (sh.battery && appi("battery", 2) == 1)); if (want != ticking) { ticking = want; if (want) SetTimer(mainWnd, 1, 500, nullptr); else KillTimer(mainWnd, 1); } rawInput(want && !allCovered && appi("clicks", 1) != 0); dress(); SetEvent(sh.wake);
}
static void push(int clear = 0, const std::string& to = "") { { std::lock_guard<std::mutex> g(sh.m); sh.settings = state; sh.fresh = true; if (clear) sh.clears.push_back({clear, to}); } nudge(); SetTimer(mainWnd, 2, 500, nullptr); }
static void command(int id, const std::string& to) { { std::lock_guard<std::mutex> g(sh.m); sh.cmds.push_back({id, to}); } SetEvent(sh.wake); }

static std::wstring modulePath() {
    std::wstring b(MAX_PATH, 0);
    for (;;) { DWORD n = GetModuleFileNameW(nullptr, b.data(), (DWORD)b.size()); if (n == 0) return L""; if (n < b.size()) { b.resize(n); return b; } if (b.size() >= 32768) return L""; b.resize(b.size() * 2); }
}
static const wchar_t* APPROVED = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
static bool startsWithWindows() { BYTE b[64] = {}; DWORD bn = sizeof b; if (!RegGetValueW(HKEY_CURRENT_USER, APPROVED, APP, RRF_RT_REG_BINARY, nullptr, b, &bn) && b[0] & 1) return false; /* switched off in Task Manager */ HKEY k; bool r = false; if (!RegOpenKeyExW(HKEY_CURRENT_USER, RUN, 0, KEY_READ, &k)) { r = !RegQueryValueExW(k, APP, nullptr, nullptr, nullptr, nullptr); RegCloseKey(k); } return r; }
static void startWithWindows(bool on) {
    if (opt.test) { logf("test mode: start with Windows -> %d (not written)", on); return; } HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN, 0, KEY_WRITE, &k)) return;
    if (on) { std::wstring p = modulePath(); if (!p.empty()) { std::wstring v = L"\"" + p + L"\" --background"; RegSetValueExW(k, APP, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)(v.size() + 1) * 2); RegDeleteKeyValueW(HKEY_CURRENT_USER, APPROVED, APP); } } else RegDeleteValueW(k, APP); RegCloseKey(k);
}
static bool screenOff(const std::string& id) { json off = joff(state); return std::find(off.begin(), off.end(), id) != off.end(); }
static bool eyeAway(const json& look) { Settings s; s.load(tables, look); return s.i("world") && !s.on("eye_show"); } // a living world has the screen to itself
static bool noEye() { for (auto& m : screensNow()) { std::string id = WebView::narrow(m.id.c_str()); if (!screenOff(id) && !eyeAway(lookFor(state, id))) return false; } return true; }
static bool noFollower() { for (auto& m : screensNow()) { std::string id = WebView::narrow(m.id.c_str()); if (!screenOff(id) && !ownLook(state, id)) return false; } return true; } // every display has its own look, which the tray leaves alone
static void surprise() { // a random form, style, colours and look
    static std::mt19937 r(opt.test ? 7 : GetTickCount()); auto n = [&](int k) { return (int)(r() % k); }; int f = n(5); std::string k = tables["keys"][f]; for (auto& l : tables["looks"]) if (l.is_object()) for (auto& e : l.items()) state.erase(e.key());
    state[k + "_style"] = n(4); state[k + "_color"] = 1 + n(6); state.erase("look"); if (n(4)) for (auto& e : tables["looks"][1 + n((int)tables["looks"].size() - 1)].items()) state[e.key()] = e.value(); /* plain values, so the sliders still work */ if (f == 0) state["iris_pupil"] = n(5); if (f == 3) state["gal_arms"] = 2 + n(4); if (state.value("form", 0) > 0) state["form"] = f + 1; if (eyeAway(state)) state["eye_show"] = true; if (f) state["eye"] = f; else state.erase("eye"); push(31); command(1000 + f, "");
}

// ---------------------------------------------------------------- updates: looked for on a joinable thread, as the answer may take a while. Nothing is put in place until Update is pressed
static struct { update::Release r; std::string s, why; int got = 0; } up; // kept by sh.m. s: nothing, "ready", "getting" or "failed"
static update::Cancel upCancel; static std::thread upThread; static bool upChecking = false, upGetting = false, upWant = false, restart = false; enum { UP_LOOKED, UP_OFFLINE, UP_MORE, UP_GOT, UP_FAILED };
static const std::wstring& exePath() { static const std::wstring e = modulePath(); return e; }
static void sendUpdate() { if (!uiReady) return; json j; { std::lock_guard<std::mutex> g(sh.m); j = {{"t", "update"}, {"v", up.r.version}, {"s", up.s}, {"why", up.why}, {"got", up.got}}; } web.post(j.dump()); }
static void lookForUpdate() {
    if ((opt.test && opt.updates.empty()) || !appi("updates", 1) || upChecking || upGetting) return; // a test only looks at a release it brings itself
    if (upThread.joinable()) upThread.join(); upChecking = true;
    upThread = std::thread([] { const bool own = !opt.updates.empty(); std::string body, home = own ? WebView::narrow(opt.updates.substr(0, opt.updates.rfind(L'/') + 1).c_str()) : update::HOME; update::Release r;
        bool ok = update::get(own ? opt.updates : WebView::widen(update::API), own, 1 << 20, body, {}, &upCancel), good = ok && update::read(body, home, r), more = good && update::newer(r.version, VIGIL_VERSION);
        logf("looked for an update: %s", !ok ? "no answer" : !good ? "nothing that can be installed" : more ? r.version.c_str() : "this is the latest"); if (more) { std::lock_guard<std::mutex> g(sh.m); if (up.r.version != r.version) up.s = ""; up.r = r; if (up.s.empty()) up.s = "ready"; }
        PostMessageW(mainWnd, WM_UPDATE, ok ? UP_LOOKED : UP_OFFLINE, 0); });
}
static void getUpdate() {
    if (upGetting) return;
    if (upChecking) { std::lock_guard<std::mutex> g(sh.m); if (up.s == "ready" || up.s == "failed") upWant = true; return; }
    update::Release r; { std::lock_guard<std::mutex> g(sh.m); if (up.s != "ready" && up.s != "failed") return; up.s = "getting"; up.why.clear(); up.got = 0; r = up.r; }
    if (upThread.joinable()) upThread.join(); upGetting = true; sendUpdate();
    upThread = std::thread([r] { std::string b; const char* why = "";
        if (!update::get(WebView::widen(r.url), !opt.updates.empty(), update::MOST, b, [](int p) { { std::lock_guard<std::mutex> g(sh.m); up.got = p; } PostMessageW(mainWnd, WM_UPDATE, UP_MORE, 0); }, &upCancel)) why = "The download stopped.";
        else if (b.rfind("MZ", 0) || update::sha256(b) != r.sha) why = "The download was damaged."; else if (!update::keep(exePath(), b)) why = "Vigil could not save to its own folder.";
        logf("update to %s: %s", r.version.c_str(), *why ? why : "downloaded and checked"); { std::lock_guard<std::mutex> g(sh.m); up.got = *why ? 0 : 100; if (*why) { up.s = "failed"; up.why = why; } } PostMessageW(mainWnd, WM_UPDATE, *why ? UP_FAILED : UP_GOT, 0); });
}
static void onUpdate(int what) {
    if (what == UP_LOOKED || what == UP_OFFLINE) { if (upThread.joinable()) upThread.join(); upChecking = false; }
    if (what == UP_GOT || what == UP_FAILED) { if (upThread.joinable()) upThread.join(); upGetting = false; }
    if (what == UP_OFFLINE) SetTimer(mainWnd, 6, 3600000, nullptr); // not online yet, perhaps
    if (what == UP_GOT) { std::string sha; { std::lock_guard<std::mutex> g(sh.m); sha = up.r.sha; } if (update::swap(exePath(), sha)) { restart = true; PostMessageW(mainWnd, WM_COMMAND, ID_QUIT, 0); } else { logf("update: could not replace the exe"); std::lock_guard<std::mutex> g(sh.m); up.s = "failed"; up.why = "Vigil could not replace its own file."; } }
    if (!appi("updates", 1)) { upWant = false; std::lock_guard<std::mutex> g(sh.m); if (!upGetting) up.s.clear(); } sendUpdate(); // switched off meanwhile
    if ((what == UP_LOOKED || what == UP_OFFLINE) && upWant) { upWant = false; getUpdate(); }
}
static std::wstring quoteArg(const std::wstring& s) { // Windows CommandLineToArgvW quoting: double backslashes before '"' and before the closing '"'
    std::wstring o = L"\""; size_t bs = 0;
    for (wchar_t ch : s) { if (ch == L'\\') bs++; else if (ch == L'"') { o.append(bs * 2 + 1, L'\\'); o += L'"'; bs = 0; } else { o.append(bs, L'\\'); o += ch; bs = 0; } }
    o.append(bs * 2, L'\\'); o += L'"'; return o;
}
static std::wstring passOn() { std::wstring args; int n; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n); if (!a) return args; for (int k = 1; k < n; k++) if (lstrcmpW(a[k], L"--background") && lstrcmpW(a[k], L"--updated") && lstrcmpW(a[k], L"--replace")) args += L" " + quoteArg(a[k]); LocalFree(a); return args; }
static void startAgain() { // the last thing this one does
    std::wstring args = passOn(), exe = exePath();
    if (update::start(exe, args + L" --updated")) return; logf("update: the new one did not start, going back"); if (update::move(update::before(exe), exe)) update::start(exe, args);
}

// ---------------------------------------------------------------- tray
static NOTIFYICONDATAW tray;
static void trayAdd() { tray = {}; tray.cbSize = sizeof tray; tray.hWnd = mainWnd; tray.uID = 1; tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; tray.uCallbackMessage = WM_TRAY; tray.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); lstrcpyW(tray.szTip, L"Vigil"); Shell_NotifyIconW(NIM_ADD, &tray); }
static void trayMenu() {
    HMENU m = CreatePopupMenu(); { std::lock_guard<std::mutex> g(sh.m); if (!up.s.empty()) AppendMenuW(m, 0, ID_UPDATE, WebView::widen("Vigil " + up.r.version + " is ready\u2026").c_str()); } AppendMenuW(m, 0, ID_OPEN, L"Open Vigil"); AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, noEye() ? MF_GRAYED : 0, ID_NEXT, L"Next eye"); AppendMenuW(m, noFollower() ? MF_GRAYED : 0, ID_SURPRISE, L"Surprise me"); AppendMenuW(m, sh.paused ? MF_CHECKED : 0, ID_PAUSE, L"Pause");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, appi("icons", 1) ? MF_CHECKED : 0, ID_ICONS, L"Show desktop icons"); AppendMenuW(m, appi("taskbar", 1) ? MF_CHECKED : 0, ID_BAR, L"Show taskbar"); AppendMenuW(m, startsWithWindows() ? MF_CHECKED : 0, ID_START, L"Start with Windows"); AppendMenuW(m, 0, ID_QUIT, L"Quit Vigil"); SetMenuDefaultItem(m, ID_OPEN, FALSE); POINT p; GetCursorPos(&p); SetForegroundWindow(mainWnd); TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, mainWnd, nullptr); PostMessageW(mainWnd, WM_NULL, 0, 0); DestroyMenu(m);
}

// ---------------------------------------------------------------- settings window
static void sendState() {
    if (!uiReady) return; json s = json::array(); std::vector<desktop::Monitor> ms = screensNow(); json off = joff(state);
    for (auto& m : ms) { std::string n = WebView::narrow(m.id.c_str()); s.push_back({{"id", n}, {"x", m.rc.left}, {"y", m.rc.top}, {"w", m.rc.right - m.rc.left}, {"h", m.rc.bottom - m.rc.top}, {"hz", m.hz}, {"primary", m.primary}, {"on", std::find(off.begin(), off.end(), n) == off.end()}}); }
    web.post(json{{"t", "state"}, {"s", state}, {"presets", presets}, {"screens", s}, {"start", startsWithWindows()}, {"paused", (bool)sh.paused}}.dump());
}
static void sendStats() {
    Stats t; { std::lock_guard<std::mutex> g(sh.m); t = sh.stats; } std::wstring tip = L"Vigil"; if (!t.why.empty()) tip += L" - " + WebView::widen(t.why); if (tip != tray.szTip) { lstrcpynW(tray.szTip, tip.c_str(), 128); tray.uFlags = NIF_TIP; Shell_NotifyIconW(NIM_MODIFY, &tray); }
    if (uiReady) web.post(json{{"t", "stats"}, {"fps", t.fps}, {"gpu", t.gpu}, {"cpu", t.cpu}, {"w", t.w}, {"h", t.h}, {"cols", t.cols}, {"rows", t.rows}, {"level", t.level}, {"form", t.form}, {"style", t.style}, {"hz", t.hz}, {"name", t.gpuName}, {"why", t.why}, {"screens", t.screens}, {"active", t.active}}.dump());
}
static void onMessage(const std::string& s) {
    try {
        json j = json::parse(s, nullptr, false); if (!j.is_object()) return; std::string t = jstr(j, "t");
        if (t == "ready") { uiReady = true; sendState(); sendStats(); sendUpdate(); if (opt.updated) { opt.updated = false; web.post(json{{"t", "updated"}, {"v", VIGIL_VERSION}}.dump()); } }
        else if (t == "save" && j.contains("s") && j["s"].is_object()) { json off = joff(state); int upd = appi("updates", 1); json next = j["s"]; sanitizeSettings(next); state = std::move(next); if (appi("updates", 1) != upd) { if (upd) { upWant = false; { std::lock_guard<std::mutex> g(sh.m); if (!upGetting) up.s.clear(); } sendUpdate(); } else lookForUpdate(); } bool re = joff(state) != off; int cl = jint(j, "clear", 0); push(cl, jstr(j, "to")); if (re) { sh.rebuild = true; SetEvent(sh.wake); } }
        else if (t == "presets" && j.contains("p") && j["p"].is_array()) { presets = sanitizePresets(j["p"]); SetTimer(mainWnd, 2, 500, nullptr); }
        else if (t == "start") { startWithWindows(jbool(j, "on", false)); sendState(); } else if (t == "pause") { sh.paused = jbool(j, "on", false); nudge(); sendState(); } else if (t == "next") command(ID_NEXT, EVERY); else if (t == "show") command(1000 + std::clamp(jint(j, "form", 0), 0, 4), jstr(j, "to"));
        else if (t == "tint") { COLORREF c = (COLORREF)jint(j, "c", 0); DwmSetWindowAttribute(uiWnd, 35 /* caption colour */, &c, sizeof c); DwmSetWindowAttribute(uiWnd, 34 /* border colour */, &c, sizeof c); }
        else if (t == "copy") { std::wstring w = WebView::widen(jstr(j, "text")); bool open = false; for (int k = 0; k < 10 && !(open = OpenClipboard(uiWnd)); k++) Sleep(15); if (open) { EmptyClipboard(); if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * 2)) { if (void* p = GlobalLock(g)) { memcpy(p, w.c_str(), (w.size() + 1) * 2); GlobalUnlock(g); if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); } else GlobalFree(g); } CloseClipboard(); } }
        else if (t == "reload") { uiReady = false; web.load(); } else if (t == "update") getUpdate();
        else if (t == "news") { std::string page; { std::lock_guard<std::mutex> g(sh.m); page = up.r.page; } if (opt.test) logf("test mode: open %s (not opened)", page.c_str()); else if (!page.empty()) ShellExecuteW(nullptr, L"open", WebView::widen(page).c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        else if (t == "folder") ShellExecuteW(nullptr, L"open", dataDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL); else if (t == "quit") PostMessageW(mainWnd, WM_COMMAND, ID_QUIT, 0);
    } catch (...) { logf("ignored malformed settings message"); }
}
static LRESULT CALLBACK uiProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_MOVE: web.moved(); return 0; case WM_SIZE: web.show(w != SIZE_MINIMIZED); web.resize(); return 0; case WM_SETFOCUS: web.focus(); return 0; case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); HBRUSH b = CreateSolidBrush(RGB(16, 22, 25)); FillRect((HDC)w, &r, b); DeleteObject(b); return 1; }
        case WM_GETMINMAXINFO: { UINT d = GetDpiForWindow(h); ((MINMAXINFO*)l)->ptMinTrackSize = {MulDiv(900, d, 96), MulDiv(620, d, 96)}; return 0; } case WM_DPICHANGED: { auto* r = (RECT*)l; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
        case WM_DESTROY: uiReady = false; web.close(); uiWnd = nullptr; SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); return 0; // closing the window frees the browser completely
    }
    return DefWindowProcW(h, m, w, l);
}
static HMODULE loadWebViewLoader() { // extracted once, hash-verified against our embedded copy, loaded from System32 only
    static HMODULE mod = nullptr; if (mod) return mod;
    std::string body = resource(30), want = update::sha256(body); if (body.empty() || want.empty()) return nullptr;
    std::wstring dll = localDir + L"\\WebView2Loader.dll", tmp = dll + L".tmp";
    std::string onDisk;
    if (!update::readFile(dll, onDisk) || update::sha256(onDisk) != want) {
        HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD n = 0; bool wrote = f != INVALID_HANDLE_VALUE && WriteFile(f, body.data(), (DWORD)body.size(), &n, nullptr) && n == body.size() && FlushFileBuffers(f);
        if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
        if (!wrote || !update::move(tmp, dll)) { DeleteFileW(tmp.c_str()); if (!update::readFile(dll, onDisk) || update::sha256(onDisk) != want) return nullptr; }
    }
    mod = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); return mod;
}
static void openUi() {
    if (uiWnd) { if (IsIconic(uiWnd)) ShowWindow(uiWnd, SW_RESTORE); SetForegroundWindow(uiWnd); return; } UINT d = GetDpiForSystem(); int w = MulDiv(1240, d, 96), h = MulDiv(800, d, 96); RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); w = std::min<int>(w, a.right - a.left - 40); h = std::min<int>(h, a.bottom - a.top - 40);
    uiWnd = CreateWindowExW(0, L"VigilSettings", L"Vigil", WS_OVERLAPPEDWINDOW, a.left + (a.right - a.left - w) / 2, a.top + (a.bottom - a.top - h) / 2, w, h, nullptr, nullptr, inst, nullptr); BOOL on = TRUE; DwmSetWindowAttribute(uiWnd, 20 /* dark title bar */, &on, sizeof on); COLORREF c = RGB(16, 22, 25); DwmSetWindowAttribute(uiWnd, 35, &c, sizeof c); ShowWindow(uiWnd, SW_SHOW); SetForegroundWindow(uiWnd);
    web.onMessage = onMessage; web.onFail = [](HRESULT hr) { logf("settings window failed: 0x%08lx", (unsigned long)hr); MessageBoxW(uiWnd, L"Vigil's settings window needs Microsoft Edge WebView2, which comes with Windows 11.\n\nInstall the WebView2 Runtime from Microsoft, then open Vigil again. The wallpaper keeps working without it.", APP, MB_ICONINFORMATION); if (uiWnd) PostMessageW(uiWnd, WM_CLOSE, 0, 0); };
    HMODULE dll = loadWebViewLoader(); if (!dll) { web.onFail(E_FAIL); return; }
    web.open(uiWnd, dll, localDir + L"\\WebView2", WebView::widen(resource(20)));
}

// ---------------------------------------------------------------- main window: hidden, handles everything Windows tells us
static void power() { SYSTEM_POWER_STATUS p; sh.battery = GetSystemPowerStatus(&p) && p.ACLineStatus == 0; nudge(); }
static LRESULT CALLBACK mainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == taskbarMsg && taskbarMsg) { trayAdd(); sh.rebuild = true; SetEvent(sh.wake); return 0; } // Explorer restarted
    switch (m) {
        case WM_TRAY: if (LOWORD(l) == WM_LBUTTONUP) openUi(); else if (LOWORD(l) == WM_RBUTTONUP) trayMenu(); return 0;
        case WM_SHOWUI: openUi(); return 0; case WM_DRESS: dress(); return 0; case WM_UPDATE: onUpdate((int)w); return 0; case WM_STATS: sendStats(); return 0;
        case WM_COMMAND: switch (LOWORD(w)) { case ID_OPEN: case ID_UPDATE: openUi(); break; case ID_NEXT: command(ID_NEXT, EVERY); break; case ID_SURPRISE: surprise(); sendState(); break; case ID_PAUSE: sh.paused = !sh.paused; nudge(); sendState(); break; case ID_START: startWithWindows(!startsWithWindows()); sendState(); break; case ID_ICONS: case ID_BAR: { const char* k = LOWORD(w) == ID_ICONS ? "icons" : "taskbar"; int on = !appi(k, 1); if (!state["app"].is_object()) state["app"] = json::object(); state["app"][k] = on; push(); sendState(); break; } case ID_QUIT: DestroyWindow(h); } return 0;
        case WM_TIMER:
            if (w == 1) { dress(); std::vector<desktop::Monitor> ms; desktop::Layer lay; { std::lock_guard<std::mutex> g(sh.m); if (!sh.made) return 0; /* new windows are on their way */ lay = layer; bool gone = !opt.w && !layer.parent && FindWindowW(L"Progman", nullptr); /* started before Explorer was ready */ for (auto& x : sh.wins) { ms.push_back(x.second); gone = gone || !IsWindow(x.first); } if (gone) { sh.rebuild = true; SetEvent(sh.wake); return 0; } }
                int cm = appi("cover", 0); auto c = (opt.w || cm >= 2) ? std::vector<int>(ms.size(), 0) : desktop::covered(ms, cm, lay); bool cov = !c.empty() && cm < 2; for (int v : c) if (!(cm == 0 ? v >= 1 : v >= 2)) { cov = false; break; }
                bool ch; { std::lock_guard<std::mutex> g(sh.m); ch = c != sh.cover; sh.cover = c; } if (cov != allCovered) { allCovered = cov; nudge(); } else if (ch) SetEvent(sh.wake); }
            if (w == 2) { KillTimer(h, 2); writeSettings(); } if (w == 6) { SetTimer(h, 6, 86400000, nullptr); DeleteFileW(update::before(exePath()).c_str()); if (!upGetting) DeleteFileW(update::fresh(exePath()).c_str()); lookForUpdate(); } /* once a day */ if (w == 4) { static FILETIME seen; WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExW(settingsPath().c_str(), GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &seen)) { bool go = seen.dwLowDateTime != 0; seen = a.ftLastWriteTime; if (go) { json j = readSettings(); if (!j.empty()) { state = j; logf("test mode: reload settings"); if (appi("test_update", 0)) getUpdate(); { std::lock_guard<std::mutex> g(sh.m); sh.settings = state; sh.fresh = true; } nudge(); } } } } if (w == 5) { ULONGLONG now = GetTickCount64() + 16; /* the clock's own step */ while (!due.empty() && due[0].first <= now) { PostMessageW(h, WM_TAP, due[0].second.x, due[0].second.y); due.erase(due.begin()); } if (due.empty()) KillTimer(h, 5); else SetTimer(h, 5, (UINT)(due[0].first + 16 - now), nullptr); } if (w == 3) { KillTimer(h, 3); knowDisplays(); { std::lock_guard<std::mutex> g(sh.m); sh.settings = state; } sh.rebuild = true; SetEvent(sh.wake); sendState(); } return 0;
        case WM_DISPLAYCHANGE: SetTimer(h, 3, 700, nullptr); return 0;
        case WM_SETTINGCHANGE: if (w == SPI_SETWORKAREA) { auto now = desktop::monitors(); std::lock_guard<std::mutex> g(sh.m); for (auto& x : sh.wins) for (auto& q : now) if (q.name == x.second.name) x.second.work = q.work; } return 0; /* the taskbar moved or hid itself */ case WM_POWERBROADCAST: if (w == PBT_POWERSETTINGCHANGE) { auto* p = (POWERBROADCAST_SETTING*)l; if (p->DataLength == 4) sh.dark = *(DWORD*)p->Data == 0; } power(); return TRUE;
        case WM_WTSSESSION_CHANGE: if (w == WTS_SESSION_LOCK) sh.locked = true; if (w == WTS_SESSION_UNLOCK) sh.locked = false; nudge(); return 0;
        case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && r.data.mouse.usButtonFlags) {
            static POINT from; static bool mine = false; bool swapped = GetSystemMetrics(SM_SWAPBUTTON); USHORT b = r.data.mouse.usButtonFlags; POINT p = {}; GetCursorPos(&p);
            if (b & (swapped ? RI_MOUSE_RIGHT_BUTTON_DOWN : RI_MOUSE_LEFT_BUTTON_DOWN)) { from = p; mine = desktop::isDesktop(WindowFromPoint(p)); }
            if (b & (swapped ? RI_MOUSE_RIGHT_BUTTON_UP : RI_MOUSE_LEFT_BUTTON_UP)) { bool still = std::abs(p.x - from.x) <= 6 && std::abs(p.y - from.y) <= 6; if (mine && still && desktop::isDesktop(WindowFromPoint(p))) { due.push_back({GetTickCount64() + 120, p}); if (due.size() == 1) SetTimer(h, 5, 120, nullptr); } mine = false; } } return DefWindowProcW(h, m, w, l); }
        case WM_TAP: if (!sh.paused && !sh.locked && !sh.dark && appi("clicks", 1) && !desktop::iconSelected(layerNow().icons)) { std::lock_guard<std::mutex> g(sh.m); sh.taps.push_back({(LONG)w, (LONG)l}); SetEvent(sh.wake); } return 0;
        case WM_ENDSESSION: if (w) writeSettings(); return 0;
        case WM_DESTROY: KillTimer(h, 1); rawInput(false); dress(true); if (uiWnd) DestroyWindow(uiWnd); Shell_NotifyIconW(NIM_DELETE, &tray); writeSettings(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static int say(const std::string& t, UINT kind) { return opt.test ? 0 : MessageBoxW(nullptr, WebView::widen(t).c_str(), APP, kind | MB_SETFOREGROUND); } // a test has nobody to press the button
enum Over { LEAVE, MOVED, GONE }; // the older one stays, this one now runs in its place, or the older one has closed and this one carries on from here
static std::wstring processPath(HANDLE p) {
    std::wstring b(MAX_PATH, 0);
    for (;;) { DWORD n = (DWORD)b.size(); if (QueryFullProcessImageNameW(p, 0, b.data(), &n)) { b.resize(n); return b; } if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || b.size() >= 32768) return L""; b.resize(b.size() * 2); }
}
static Over takeOver(HWND o) { // versions before 1.4.0 cannot update themselves, so opening a newer Vigil does it for them
    DWORD pid = 0; GetWindowThreadProcessId(o, &pid); HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid); if (!p) return LEAVE; std::wstring old = processPath(p); std::string v = update::version(old); Over r = LEAVE;
    if (update::newer(VIGIL_VERSION, v) && (opt.test ? opt.replace : say("Vigil " + v + " is running. Replace it with " VIGIL_VERSION "?\n\nYour settings and presets are kept.", MB_YESNO | MB_ICONQUESTION) == IDYES)) {
        PostMessageW(o, WM_CLOSE, 0, 0); // it saves its settings and puts the desktop back first
        DWORD w; while ((w = WaitForSingleObject(p, 10000)) != WAIT_OBJECT_0 && say("Vigil " + v + " has not closed. Quit it from its icon near the clock, then press Retry.", MB_RETRYCANCEL | MB_ICONWARNING) == IDRETRY) {}
        if (w == WAIT_OBJECT_0) { r = GONE; std::string me;
            if (update::readFile(exePath(), me) && !me.empty() && update::keep(old, me) && update::swap(old, update::sha256(me))) { if (update::start(old, passOn() + L" --updated")) r = MOVED; else update::move(update::before(old), old); }
            if (r == GONE) say("The older Vigil could not be replaced, so " VIGIL_VERSION " will run from where you opened it. Keep it somewhere permanent, and delete the old file:\n\n" + WebView::narrow(old.c_str()), MB_OK | MB_ICONINFORMATION); } // shortcuts and the startup entry go on working
    }
    CloseHandle(p); return r;
}

int WINAPI wWinMain(HINSTANCE i, HINSTANCE, LPWSTR, int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    inst = i; int n = 0; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n); for (int k = 1; a && k < n; k++) { std::wstring s = a[k]; auto val = [&](const wchar_t* p) { return s.rfind(p, 0) == 0 ? s.substr(lstrlenW(p)) : std::wstring(); };
        if (s == L"--background") opt.background = true; if (s == L"--test-mode") opt.test = true; if (s == L"--quit-after") opt.quitAfter = true; if (s == L"--updated") opt.updated = true; if (s == L"--replace") opt.replace = true; if (auto v = val(L"--updates="); !v.empty()) opt.updates = v; if (auto v = val(L"--windowed="); !v.empty()) swscanf(v.c_str(), L"%dx%d", &opt.w, &opt.h); if (auto v = val(L"--snapshot="); !v.empty()) opt.snapshot = v; if (auto v = val(L"--screens="); !v.empty()) opt.screens = std::clamp(_wtoi(v.c_str()), 1, 4); if (auto v = val(L"--seconds="); !v.empty()) opt.seconds = _wtof(v.c_str()); if (auto v = val(L"--settings="); !v.empty()) opt.settings = v; }
    if (a) LocalFree(a);
    if (!opt.test) opt.updates.clear();
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS*) -> LONG { desktop::dress(layer.icons, true, true); return EXCEPTION_CONTINUE_SEARCH; }); // a crash must not leave the desktop hidden
    HANDLE one = CreateMutexW(nullptr, TRUE, opt.test ? L"VigilTest" : L"VigilWallpaperApp");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        bool owned = false;
        for (int k = 0; k < 30; k++) { // another instance may still be starting up or finishing Quit
            if (HWND o = FindWindowW(L"VigilMain", nullptr)) { Over r = opt.background ? LEAVE : takeOver(o); if (r == MOVED) { CloseHandle(one); return 0; } if (r == GONE) { DWORD w = WaitForSingleObject(one, 5000); if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) { owned = true; break; } k = 0; continue; } DWORD pid; GetWindowThreadProcessId(o, &pid); AllowSetForegroundWindow(pid); PostMessageW(o, WM_SHOWUI, 0, 0); CloseHandle(one); return 0; }
            DWORD w = WaitForSingleObject(one, 100);
            if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) { owned = true; break; }
        }
        if (!owned) { CloseHandle(one); return 0; }
    }
    wchar_t p[MAX_PATH]; SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, p); dataDir = std::wstring(p) + L"\\Vigil"; SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, p); localDir = std::wstring(p) + L"\\Vigil"; CreateDirectoryW(dataDir.c_str(), nullptr); CreateDirectoryW(localDir.c_str(), nullptr); DeleteFileW((localDir + L"\\vigil.log").c_str()); DeleteFileW(update::fresh(exePath()).c_str());
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); tables = json::parse(resource(14)); bool firstRun = GetFileAttributesW(settingsPath().c_str()) == INVALID_FILE_ATTRIBUTES; state = readSettings(); knowDisplays(); sh.settings = state; sh.wake = CreateEventW(nullptr, FALSE, FALSE, nullptr); logf("Vigil %s starting%s", VIGIL_VERSION, opt.test ? " in test mode" : "");
    WNDCLASSW c = {}; c.hInstance = inst; c.lpfnWndProc = mainProc; c.lpszClassName = L"VigilMain"; RegisterClassW(&c); c.lpfnWndProc = uiProc; c.lpszClassName = L"VigilSettings"; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); RegisterClassW(&c);
    mainWnd = CreateWindowW(L"VigilMain", APP, WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr); taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated"); trayAdd(); power(); if (opt.test) SetTimer(mainWnd, 4, 300, nullptr); SetTimer(mainWnd, 6, opt.test ? 500 : 20000, nullptr); WTSRegisterSessionNotification(mainWnd, NOTIFY_FOR_THIS_SESSION);
    static const GUID display = {0x6fe69556, 0x704a, 0x47a0, {0x8f, 0x24, 0xc2, 0x8d, 0x93, 0x6f, 0xda, 0x47}}; RegisterPowerSettingNotification(mainWnd, &display, DEVICE_NOTIFY_WINDOW_HANDLE);
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr); std::thread host(hostThread, ready); WaitForSingleObject(ready, INFINITE); std::thread render(renderThread); if (!opt.test) { HKEY k; if (!RegOpenKeyExW(HKEY_CURRENT_USER, RUN, 0, KEY_READ, &k)) { bool has = !RegQueryValueExW(k, APP, nullptr, nullptr, nullptr, nullptr); RegCloseKey(k); if (has && startsWithWindows()) startWithWindows(true); } } /* the exe may have been moved since */ if (!opt.background && !opt.w) openUi(); (void)firstRun;
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    upCancel.abort(); if (upThread.joinable()) upThread.join();
    sh.quit = true; SetEvent(sh.wake); render.join(); PostThreadMessageW(GetWindowThreadProcessId(hostWnd, nullptr), WM_QUIT, 0, 0); host.join(); if (!opt.w && !opt.test) SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, nullptr, SPIF_SENDCHANGE); // put the normal wallpaper back
    ReleaseMutex(one); CloseHandle(one); if (restart) startAgain(); return 0;
}
