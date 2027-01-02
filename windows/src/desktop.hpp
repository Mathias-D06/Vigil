// Finding the layer behind the desktop icons, and noticing when it is covered up.
#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include <dwmapi.h>

namespace desktop {
struct Layer { HWND parent = nullptr, icons = nullptr, worker = nullptr; bool raised = false; };
struct Monitor { RECT rc{}, work{}; std::wstring name, id; int hz = 60; bool primary = false; };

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
        MONITORINFOEXW i = {}; i.cbSize = sizeof i; if (!GetMonitorInfoW(m, &i)) return TRUE; DEVMODEW d = {}; d.dmSize = sizeof d; Monitor o; o.rc = i.rcMonitor; o.work = i.rcWork; o.name = i.szDevice; o.primary = i.dwFlags & MONITORINFOF_PRIMARY;
        if (EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &d) && d.dmDisplayFrequency > 1) o.hz = d.dmDisplayFrequency;
        o.id = o.name; DISPLAY_DEVICEW q = {}; q.cb = sizeof q; // DISPLAY1 and DISPLAY2 can swap over, so remember the monitor itself
        for (DWORD k = 0; EnumDisplayDevicesW(i.szDevice, k, &q, 1 /* EDD_GET_DEVICE_INTERFACE_NAME */); k++) if (q.StateFlags & DISPLAY_DEVICE_ACTIVE && q.DeviceID[0]) { o.id = q.DeviceID; break; }
        ((std::vector<Monitor>*)p)->push_back(o); return TRUE; }, (LPARAM)&v);
    for (size_t i = 0; i < v.size(); i++) {
        bool dup = false;
        for (size_t j = i + 1; j < v.size(); j++) if (v[j].id == v[i].id) { v[j].id = v[j].name; dup = true; }
        if (dup) v[i].id = v[i].name;
    }
    return v;
}
inline void place(HWND h, const Layer& l, const RECT& rc, HWND above) { // above: the display placed before this one, so they stack in order under the icons
    if (!l.parent) { SetWindowPos(h, HWND_BOTTOM, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top + 1, SWP_NOACTIVATE | SWP_SHOWWINDOW); return; }
    SetWindowLongPtrW(h, GWL_STYLE, (GetWindowLongPtrW(h, GWL_STYLE) & ~WS_POPUP) | WS_CHILD); SetParent(h, l.parent);
    if (l.raised) { SetWindowLongPtrW(h, GWL_EXSTYLE, GetWindowLongPtrW(h, GWL_EXSTYLE) | WS_EX_LAYERED); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA); } // only once it is inside: set before the move, Windows 11 never shows the window
    POINT a[2] = {{rc.left, rc.top}, {rc.right, rc.bottom}}; MapWindowPoints(nullptr, l.parent, a, 2);
    SetWindowPos(h, above ? above : l.icons && GetParent(l.icons) == l.parent ? l.icons : HWND_BOTTOM, a[0].x, a[0].y, a[1].x - a[0].x, a[1].y - a[0].y + 1, SWP_NOACTIVATE | SWP_SHOWWINDOW); // one row taller than the display: at exactly its size, a click on the desktop makes the graphics driver treat it as a fullscreen game, which hides the icons and the taskbar
}
inline void show(HWND h, bool on) { if (h && !!(GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE) != on) ShowWindowAsync(h, on ? SW_SHOWNA : SW_HIDE); }
inline HWND iconList(HWND icons) { return icons ? FindWindowExW(icons, nullptr, L"SysListView32", nullptr) : nullptr; }
// Hides the icons or the taskbar, and brings back only what Vigil itself hid. Explorer shows them again when it restarts or feels like it, so this is called often
inline void dress(HWND icons, bool wantIcons, bool wantBar) {
    static bool hidIcons = false, hidBar = false;
    if (!wantIcons || hidIcons) { DWORD off = 0, n = sizeof off; if (wantIcons) RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"HideIcons", RRF_RT_REG_DWORD, nullptr, &off, &n); show(iconList(icons), wantIcons && !off); hidIcons = !wantIcons; } // off: Windows' own setting hides them too
    if (!wantBar || hidBar) { show(FindWindowW(L"Shell_TrayWnd", nullptr), wantBar); for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, L"Shell_SecondaryTrayWnd", nullptr));) show(w, wantBar); hidBar = !wantBar; }
}
inline void sink(const Layer& l, HWND last) { if (l.raised && l.worker && last) SetWindowPos(l.worker, last, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } // Windows' own wallpaper goes under every one of ours
// Only the outermost window counts: File Explorer and the Open and Save dialogs have a SHELLDLL_DefView inside them too
inline bool isDesktop(HWND h) { HWND root = GetAncestor(h, GA_ROOT); wchar_t c[64] = L""; GetClassNameW(root ? root : h, c, 64); for (auto* n : {L"Progman", L"WorkerW", L"VigilWallpaper"}) if (!lstrcmpW(c, n)) return true; return false; }
// An icon was clicked if anything on the desktop is now selected
inline bool iconSelected(HWND icons) { HWND lv = iconList(icons); DWORD_PTR n = 0; return lv && IsWindowVisible(lv) && SendMessageTimeoutW(lv, 0x1032 /* LVM_GETSELECTEDCOUNT */, 0, 0, SMTO_ABORTIFHUNG, 100, &n) && n > 0; }

// For each monitor: 0 visible, 1 covered by a maximised window, 2 covered by something fullscreen
inline std::vector<int> covered(const std::vector<Monitor>& ms, int coverMode = 0, const Layer& lay = {}) {
    HWND desk = lay.icons ? GetAncestor(lay.icons, GA_ROOT) : nullptr;
    struct Ctx { const std::vector<Monitor>& ms; std::vector<int> out; int need, done = 0; HWND desk, parent; } c{ms, std::vector<int>(ms.size(), 0), coverMode == 0 ? 1 : 2, 0, desk, lay.parent};
    if (coverMode >= 2 || ms.empty()) return c.out;
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        auto& c = *(Ctx*)p; if (!IsWindowVisible(h) || IsIconic(h)) return TRUE;
        if ((c.desk && h == c.desk) || (c.parent && h == c.parent)) return FALSE; // everything further down is behind the desktop (e.g. Win+D)
        LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE); if (ex & (WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return TRUE;
        if (ex & WS_EX_LAYERED) { BYTE a = 255; DWORD f = 0; COLORREF k; if (GetLayeredWindowAttributes(h, &k, &a, &f) && (f & LWA_COLORKEY || a < 250)) return TRUE; }
        if (isDesktop(h)) return TRUE;
        BOOL cloaked = FALSE; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked); if (cloaked) return TRUE;
        RECT r; if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r))) GetWindowRect(h, &r);
        for (size_t i = 0; i < c.ms.size(); i++) {
            int was = c.out[i];
            auto in = [&](const RECT& m) { return r.left <= m.left + 1 && r.top <= m.top + 1 && r.right >= m.right - 1 && r.bottom >= m.bottom - 1; };
            if (in(c.ms[i].rc)) c.out[i] = 2; else if (in(c.ms[i].work)) c.out[i] = std::max(c.out[i], 1);
            if (was < c.need && c.out[i] >= c.need) c.done++;
        }
        return c.done < (int)c.ms.size(); }, (LPARAM)&c);
    return c.out;
}
}
