// Finding the layer behind the desktop icons, and noticing when it is covered up.
#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include <dwmapi.h>

namespace desktop {
struct Layer { HWND parent = nullptr, icons = nullptr, worker = nullptr; bool raised = false; };
struct Monitor { RECT rc{}, work{}; std::wstring name; int hz = 60; bool primary = false; };

inline Layer find() {
    Layer l; HWND pm = FindWindowW(L"Progman", nullptr); if (!pm) return l; DWORD_PTR r; SendMessageTimeoutW(pm, 0x052C, 0xD, 0x1, SMTO_NORMAL, 1000, &r); SendMessageTimeoutW(pm, 0x052C, 0, 0, SMTO_NORMAL, 1000, &r);
    // Windows 11 24H2 and later keep the icons and the wallpaper inside Progman itself
    l.raised = (GetWindowLongPtrW(pm, GWL_EXSTYLE) & 0x00200000 /* WS_EX_NOREDIRECTIONBITMAP */) != 0;
    if (l.raised) { l.parent = pm; l.icons = FindWindowExW(pm, nullptr, L"SHELLDLL_DefView", nullptr); l.worker = FindWindowExW(pm, nullptr, L"WorkerW", nullptr); return l; }
    EnumWindows([](HWND h, LPARAM p) -> BOOL { auto& l = *(Layer*)p; if (HWND d = FindWindowExW(h, nullptr, L"SHELLDLL_DefView", nullptr)) { l.icons = d; l.parent = FindWindowExW(nullptr, h, L"WorkerW", nullptr); } return TRUE; }, (LPARAM)&l);
    for (HWND w = nullptr; !l.parent && (w = FindWindowExW(nullptr, w, L"WorkerW", nullptr));) { // the worker can sit anywhere in the stack, so also look for a big visible one without icons
        RECT r; GetWindowRect(w, &r); if (IsWindowVisible(w) && !FindWindowExW(w, nullptr, L"SHELLDLL_DefView", nullptr) && r.right - r.left >= GetSystemMetrics(SM_CXSCREEN)) l.parent = w;
    }
    if (!l.parent) l.parent = pm; // older layout with no separate worker
    return l;
}
inline std::vector<Monitor> monitors() {
    std::vector<Monitor> v; EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        MONITORINFOEXW i; i.cbSize = sizeof i; GetMonitorInfoW(m, &i); DEVMODEW d = {}; d.dmSize = sizeof d; Monitor o; o.rc = i.rcMonitor; o.work = i.rcWork; o.name = i.szDevice; o.primary = i.dwFlags & MONITORINFOF_PRIMARY;
        if (EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &d) && d.dmDisplayFrequency > 1) o.hz = d.dmDisplayFrequency; ((std::vector<Monitor>*)p)->push_back(o); return TRUE; }, (LPARAM)&v);
    return v;
}
inline void place(HWND h, const Layer& l, const RECT& rc, HWND above) { // above: the display placed before this one, so they stack in order under the icons
    if (!l.parent) { SetWindowPos(h, HWND_BOTTOM, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, SWP_NOACTIVATE | SWP_SHOWWINDOW); return; }
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE); if (l.raised) { SetWindowLongPtrW(h, GWL_EXSTYLE, ex | WS_EX_LAYERED); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA); }
    SetWindowLongPtrW(h, GWL_STYLE, (GetWindowLongPtrW(h, GWL_STYLE) & ~WS_POPUP) | WS_CHILD); SetParent(h, l.parent);
    POINT a[2] = {{rc.left, rc.top}, {rc.right, rc.bottom}}; MapWindowPoints(nullptr, l.parent, a, 2);
    SetWindowPos(h, above ? above : l.icons && GetParent(l.icons) == l.parent ? l.icons : HWND_BOTTOM, a[0].x, a[0].y, a[1].x - a[0].x, a[1].y - a[0].y, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
inline void sink(const Layer& l, HWND last) { if (l.raised && l.worker && last) SetWindowPos(l.worker, last, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } // Windows' own wallpaper goes under every one of ours
// Only the outermost window counts: File Explorer and the Open and Save dialogs have a SHELLDLL_DefView inside them too
inline bool isDesktop(HWND h) { HWND root = GetAncestor(h, GA_ROOT); wchar_t c[64] = L""; GetClassNameW(root ? root : h, c, 64); for (auto* n : {L"Progman", L"WorkerW", L"VigilWallpaper"}) if (!lstrcmpW(c, n)) return true; return false; }
// An icon was clicked if anything on the desktop is now selected
inline bool iconSelected(HWND icons) { HWND lv = icons ? FindWindowExW(icons, nullptr, L"SysListView32", nullptr) : nullptr; DWORD_PTR n = 0; return lv && SendMessageTimeoutW(lv, 0x1032 /* LVM_GETSELECTEDCOUNT */, 0, 0, SMTO_ABORTIFHUNG, 100, &n) && n > 0; }

// For each monitor: 0 visible, 1 covered by a maximised window, 2 covered by something fullscreen
inline std::vector<int> covered(const std::vector<Monitor>& ms) {
    struct Ctx { const std::vector<Monitor>& ms; std::vector<int> out; } c{ms, std::vector<int>(ms.size(), 0)};
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        auto& c = *(Ctx*)p; if (!IsWindowVisible(h) || IsIconic(h) || isDesktop(h)) return TRUE; BOOL cloaked = FALSE; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked); if (cloaked) return TRUE;
        LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE); if (ex & (WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return TRUE; if (ex & WS_EX_LAYERED) { BYTE a = 255; DWORD f = 0; COLORREF k; if (GetLayeredWindowAttributes(h, &k, &a, &f) && (f & LWA_COLORKEY || a < 250)) return TRUE; }
        RECT r; if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r))) GetWindowRect(h, &r);
        for (size_t i = 0; i < c.ms.size(); i++) { auto in = [&](const RECT& m) { return r.left <= m.left + 1 && r.top <= m.top + 1 && r.right >= m.right - 1 && r.bottom >= m.bottom - 1; }; if (in(c.ms[i].rc)) c.out[i] = 2; else if (in(c.ms[i].work)) c.out[i] = std::max(c.out[i], 1); }
        return TRUE; }, (LPARAM)&c);
    return c.out;
}
}
