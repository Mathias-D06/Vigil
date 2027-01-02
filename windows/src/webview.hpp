// A very small WebView2 host: one page, text messages both ways.
#pragma once
#include <functional>
#include <string>
#include <windows.h>
#include "wv2_slots.hpp"

struct WebView {
    struct Handler final { // enough COM to be called back once or many times
        struct V { HRESULT(STDMETHODCALLTYPE* qi)(Handler*, REFIID, void**); ULONG(STDMETHODCALLTYPE* add)(Handler*); ULONG(STDMETHODCALLTYPE* rel)(Handler*); HRESULT(STDMETHODCALLTYPE* invoke)(Handler*, void*, void*); } const* v;
        LONG n = 1; std::function<void(void*, void*)> f;
        static HRESULT STDMETHODCALLTYPE QI(Handler* h, REFIID r, void** o) {
            if (IsEqualGUID(r, IID_IUnknown) || IsEqualGUID(r, wv::IID_EnvDone) || IsEqualGUID(r, wv::IID_CtlDone) || IsEqualGUID(r, wv::IID_Msg) || IsEqualGUID(r, wv::IID_NavStart) || IsEqualGUID(r, wv::IID_NewWin)) { *o = h; InterlockedIncrement(&h->n); return S_OK; } *o = nullptr; return E_NOINTERFACE; } static ULONG STDMETHODCALLTYPE Add(Handler* h) { return (ULONG)InterlockedIncrement(&h->n); }
        static ULONG STDMETHODCALLTYPE Rel(Handler* h) { ULONG k = (ULONG)InterlockedDecrement(&h->n); if (!k) delete h; return k; } static HRESULT STDMETHODCALLTYPE Inv(Handler* h, void* a, void* b) { h->f(a, b); return S_OK; }
        explicit Handler(std::function<void(void*, void*)> g) : f(std::move(g)) { static const V t = {QI, Add, Rel, Inv}; v = &t; }
    };
    template <class... A> static HRESULT call(void* o, int slot, A... a) { using F = HRESULT(STDMETHODCALLTYPE*)(void*, A...); return ((*(F**)o)[slot])(o, a...); }
    static void addref(void* o) { ((IUnknown*)o)->AddRef(); } static void drop(void*& o) { if (o) ((IUnknown*)o)->Release(); o = nullptr; }

    void *env = nullptr, *ctl = nullptr, *web = nullptr; HWND hwnd = nullptr; int turn = 0; bool allowNav = false; std::wstring page; /* turn: which opening of the window a late answer belongs to */ std::function<void(std::string)> onMessage; std::function<void(HRESULT)> onFail;

    static std::string narrow(const wchar_t* w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr); s.resize(n ? n - 1 : 0); return s; }
    static std::wstring widen(const std::string& u) { int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), w.data(), n); return w; }

    void open(HWND h, HMODULE dll, const std::wstring& data, std::wstring html) {
        hwnd = h; page = std::move(html); const int mine = ++turn; using Create = HRESULT(STDAPICALLTYPE*)(PCWSTR, PCWSTR, void*, void*); auto create = dll ? (Create)(void*)GetProcAddress(dll, "CreateCoreWebView2EnvironmentWithOptions") : nullptr;
        if (!create) { onFail(HRESULT_FROM_WIN32(GetLastError())); return; }
        auto* made = new Handler([this, mine](void* hr, void* e) {
            if (mine != turn) return; if (FAILED((HRESULT)(LONG_PTR)hr) || !e) { onFail((HRESULT)(LONG_PTR)hr); return; } addref(e); env = e;
            auto* ready = new Handler([this, mine](void* hr2, void* c) {
                if (mine != turn) { if (c) call(c, wv::Controller_Close); return; } if (FAILED((HRESULT)(LONG_PTR)hr2) || !c) { onFail((HRESULT)(LONG_PTR)hr2); return; } addref(c); ctl = c;
                HRESULT wHr = call(ctl, wv::Controller_CoreWebView2, &web); if (FAILED(wHr) || !web) { onFail(FAILED(wHr) ? wHr : E_FAIL); return; }
                void* s = nullptr; call(web, wv::Web_Settings, &s); if (s) { call(s, wv::Settings_AreDefaultContextMenusEnabled, (BOOL)FALSE); call(s, wv::Settings_AreDevToolsEnabled, (BOOL)FALSE); call(s, wv::Settings_IsStatusBarEnabled, (BOOL)FALSE); call(s, wv::Settings_IsZoomControlEnabled, (BOOL)FALSE); drop(s); }
                void* c2 = nullptr; if (SUCCEEDED(((IUnknown*)ctl)->QueryInterface(wv::IID_Controller2, &c2)) && c2) { struct { BYTE a, r, g, b; } col = {255, 16, 22, 25}; DWORD d; memcpy(&d, &col, 4); call(c2, wv::Controller2_DefaultBackgroundColor, d); drop(c2); }
                INT64 tok;
                auto* nav = new Handler([this](void*, void* a) { wchar_t* u = nullptr; bool ok = false; if (SUCCEEDED(call(a, wv::NavigationStartingEventArgs_Uri, &u)) && u) { if (allowNav && (!lstrcmpW(u, L"about:blank") || !wcsncmp(u, L"data:text/html", 14))) { allowNav = false; ok = true; } CoTaskMemFree(u); } if (!ok) call(a, wv::NavigationStartingEventArgs_Cancel, (BOOL)TRUE); });
                call(web, wv::Web_add_NavigationStarting, (void*)nav, &tok); nav->v->rel(nav);
                auto* nw = new Handler([](void*, void* a) { call(a, wv::NewWindowRequestedEventArgs_Handled, (BOOL)TRUE); });
                call(web, wv::Web_add_NewWindowRequested, (void*)nw, &tok); nw->v->rel(nw);
                auto* msg = new Handler([this](void*, void* a) { wchar_t* t = nullptr; if (SUCCEEDED(call(a, wv::WebMessageReceivedEventArgs_TryGetWebMessageAsString, &t)) && t) { std::string s = narrow(t); CoTaskMemFree(t); onMessage(s); } });
                call(web, wv::Web_add_WebMessageReceived, (void*)msg, &tok); msg->v->rel(msg); resize(); load();
            });
            call(env, wv::Environment_CreateCoreWebView2Controller, hwnd, (void*)ready); ready->v->rel(ready);
        });
        HRESULT hr = create(nullptr, data.c_str(), nullptr, made); made->v->rel(made); if (FAILED(hr)) onFail(hr);
    }
    void load() { if (web) { allowNav = true; call(web, wv::Web_NavigateToString, (LPCWSTR)page.c_str()); } }
    void moved() { if (ctl) call(ctl, wv::Controller_NotifyParentWindowPositionChanged); }  // keeps the colour picker beside its button
    void resize() { if (!ctl) return; RECT r; GetClientRect(hwnd, &r); using F = HRESULT(STDMETHODCALLTYPE*)(void*, RECT); ((*(F**)ctl)[wv::Controller_Bounds])(ctl, r); }
    void show(bool v) { if (ctl) call(ctl, wv::Controller_IsVisible, (BOOL)v); }
    void focus() { if (ctl) call(ctl, wv::Controller_MoveFocus, 0); }
    void post(const std::string& s) { if (web) { std::wstring w = widen(s); call(web, wv::Web_PostWebMessageAsString, (LPCWSTR)w.c_str()); } }
    void close() { hwnd = nullptr; ++turn; if (ctl) call(ctl, wv::Controller_Close); drop(web); drop(ctl); drop(env); }
};
