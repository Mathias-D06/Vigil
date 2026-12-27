// Stands in for Explorer under Wine: same window classes and parenting as the real desktop. Usage: fake_explorer classic|raised
#include <windows.h>
#include <commctrl.h>
#include <cstring>
#include <initializer_list>
static bool raised; static HWND pm, view, list, worker, cover;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == 0x052C && !worker) { // Windows makes the wallpaper worker when asked
        RECT r; GetClientRect(pm, &r);
        if (raised) { worker = CreateWindowExW(0, L"WorkerW", L"", WS_CHILD | WS_VISIBLE, 0, 0, r.right, r.bottom, pm, nullptr, nullptr, nullptr); SetWindowPos(worker, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); }
        else { HWND top = CreateWindowExW(WS_EX_TOOLWINDOW, L"WorkerW", L"icons", WS_POPUP | WS_VISIBLE, 0, 0, r.right, r.bottom, nullptr, nullptr, nullptr, nullptr); SetWindowRgn(top, CreateRectRgn(20, 20, 110, 80), TRUE); /* the real one is see-through around the icons */ SetParent(view, top); worker = CreateWindowExW(WS_EX_TOOLWINDOW, L"WorkerW", L"", WS_POPUP | WS_VISIBLE, 0, 0, r.right, r.bottom, nullptr, nullptr, nullptr, nullptr); SetWindowPos(worker, top, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); ShowWindow(pm, SW_HIDE); }
        return 0;
    }
    if (m == WM_TIMER && w == 1) { cover = CreateWindowExW(0, L"FakeGame", L"Game", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(0), GetSystemMetrics(1), nullptr, nullptr, nullptr, nullptr); KillTimer(h, 1); SetTimer(h, 2, 5000, nullptr); }
    if (m == WM_TIMER && w == 2) { DestroyWindow(cover); KillTimer(h, 2); }
    if (m == WM_TIMER && w == 3) PostQuitMessage(0);
    return DefWindowProcW(h, m, w, l);
}
int WINAPI WinMain(HINSTANCE i, HINSTANCE, LPSTR c, int) {
    raised = strstr(c, "raised"); InitCommonControls(); WNDCLASSW k = {}; k.hInstance = i; k.lpfnWndProc = proc; k.hbrBackground = CreateSolidBrush(RGB(120, 20, 20)); for (auto* n : {L"Progman", L"WorkerW", L"FakeGame"}) { k.lpszClassName = n; RegisterClassW(&k); } k.hbrBackground = nullptr; k.lpszClassName = L"SHELLDLL_DefView"; RegisterClassW(&k);
    int W = GetSystemMetrics(0), H = GetSystemMetrics(1); pm = CreateWindowExW(WS_EX_TOOLWINDOW | (raised ? 0x00200000 : 0), L"Progman", L"Program Manager", WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, W, H, nullptr, nullptr, i, nullptr);
    view = CreateWindowExW(0, L"SHELLDLL_DefView", L"", WS_CHILD | WS_VISIBLE, 20, 20, 90, 60, pm, nullptr, i, nullptr); list = CreateWindowExW(0, L"SysListView32", L"FolderView", WS_CHILD | WS_VISIBLE | LVS_LIST, 0, 0, 90, 60, view, nullptr, i, nullptr);
    LVITEMW v = {}; v.mask = LVIF_TEXT; v.pszText = (LPWSTR)L"Recycle Bin"; SendMessageW(list, LVM_INSERTITEMW, 0, (LPARAM)&v); SetTimer(pm, 1, 11000, nullptr); SetTimer(pm, 3, 26000, nullptr);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
