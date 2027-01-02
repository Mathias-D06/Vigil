// Looks for a newer Vigil on GitHub, and puts it in place when asked to. It sends nothing about the person or the PC.
#pragma once
#include <cctype>
#include <string>
#include <nlohmann/json.hpp>

namespace update {
inline const char *API = "https://api.github.com/repos/Mathias-D06/Vigil/releases/latest", *HOME = "https://github.com/Mathias-D06/Vigil/releases/";
constexpr size_t MOST = 64u << 20; // no Vigil is anywhere near this big
struct Release { std::string version, page, url, sha; };

inline bool parts(const std::string& s, int (&v)[3]) { // "1.4.0" or "v1.4.0", and nothing else
    size_t i = !s.empty() && s[0] == 'v'; for (int k = 0; k < 3; k++) { size_t from = i; v[k] = 0; while (i < s.size() && std::isdigit((unsigned char)s[i]) && i - from < 5) v[k] = v[k] * 10 + (s[i++] - '0'); if (i == from || (k < 2 && (i >= s.size() || s[i++] != '.'))) return false; } return i == s.size();
}
inline bool newer(const std::string& a, const std::string& b) { int x[3], y[3]; if (!parts(a, x) || !parts(b, y)) return false; for (int k = 0; k < 3; k++) if (x[k] != y[k]) return x[k] > y[k]; return false; }
inline bool read(const std::string& body, const std::string& home, Release& r) { // what GitHub says about the latest release. False unless every part is there and comes from Vigil's own page
    auto j = nlohmann::json::parse(body, nullptr, false); if (!j.is_object()) return false; auto text = [](const nlohmann::json& o, const char* k) { auto a = o.find(k); return a != o.end() && a->is_string() ? a->get<std::string>() : std::string(); };
    auto flag = [&](const char* k) { auto a = j.find(k); return a != j.end() && a->is_boolean() && a->get<bool>(); }; int v[3]; if (flag("draft") || flag("prerelease") || !parts(text(j, "tag_name"), v)) return false;
    Release n; n.version = std::to_string(v[0]) + "." + std::to_string(v[1]) + "." + std::to_string(v[2]); n.page = text(j, "html_url"); auto a = j.find("assets"); if (a == j.end() || !a->is_array()) return false;
    for (auto& x : *a) if (x.is_object() && text(x, "name") == "Vigil.exe") { n.url = text(x, "browser_download_url"); n.sha = text(x, "digest"); }
    if (n.page.rfind(home, 0) || n.url.rfind(home, 0) || n.sha.rfind("sha256:", 0) || n.sha.size() != 71 || n.sha.find_first_not_of("0123456789abcdef", 7) != std::string::npos) return false;
    n.sha.erase(0, 7); r = n; return true;
}
}

#ifdef _WIN32
#include <functional>
#include <mutex>
#include <vector>
#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>
namespace update {
struct Cancel { // lets shutdown abort a waiting WinHTTP request without double-closing it
    std::mutex m; HINTERNET h = nullptr; bool stop = false;
    bool attach(HINTERNET x) { std::lock_guard<std::mutex> g(m); if (stop) return false; h = x; return true; }
    void close(HINTERNET& x) { HINTERNET c = nullptr; { std::lock_guard<std::mutex> g(m); if (h == x) { c = h; h = nullptr; } else if (!stop) c = x; } x = nullptr; if (c) WinHttpCloseHandle(c); }
    void abort() { HINTERNET c = nullptr; { std::lock_guard<std::mutex> g(m); stop = true; c = h; h = nullptr; } if (c) WinHttpCloseHandle(c); }
};
inline bool get(const std::wstring& url, bool local, size_t most, std::string& out, const std::function<void(int)>& at, Cancel* cancel = nullptr) { // local: a test's own server, which is the only one that may go without https
    struct H { HINTERNET h; ~H() { if (h) WinHttpCloseHandle(h); } operator HINTERNET() const { return h; } }; out.clear();
    wchar_t host[256], path[2048]; URL_COMPONENTS u = {}; u.dwStructSize = sizeof u; u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = path; u.dwUrlPathLength = 2048; if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u)) return false; bool tls = u.nScheme == INTERNET_SCHEME_HTTPS; if (!tls && !(local && !lstrcmpW(host, L"127.0.0.1"))) return false;
    H s{WinHttpOpen(L"Vigil", local ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)}; if (!s) return false; WinHttpSetTimeouts(s, 10000, 10000, 10000, 15000);
    H c{WinHttpConnect(s, host, u.nPort, 0)}; if (!c) return false; HINTERNET rh = WinHttpOpenRequest(c, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, tls ? WINHTTP_FLAG_SECURE : 0); if (!rh) return false; // a redirect from https to http is refused by default
    if (cancel && !cancel->attach(rh)) { WinHttpCloseHandle(rh); return false; }
    struct R { HINTERNET& h; Cancel* c; ~R() { if (c) c->close(h); else if (h) WinHttpCloseHandle(h); } } rg{rh, cancel};
    if (!WinHttpSendRequest(rh, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(rh, nullptr)) return false;
    DWORD code = 0, size = 0, n = sizeof code; if (!WinHttpQueryHeaders(rh, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr) || code != 200) return false; n = sizeof size; if (!WinHttpQueryHeaders(rh, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &size, &n, nullptr)) size = 0;
    for (int was = -1;;) { char b[32768]; DWORD got = 0; if (!WinHttpReadData(rh, b, sizeof b, &got)) return false; if (!got) break; out.append(b, got); if (out.size() > most) return false; int p = size ? (int)(out.size() * 100ull / size) : 0; if (at && p != was) at(was = p); }
    return !size || out.size() == size;
}
inline std::string sha256(const std::string& b) { UCHAR h[32]; if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)b.data(), (ULONG)b.size(), h, 32)) return ""; std::string s; for (UCHAR x : h) { s += "0123456789abcdef"[x >> 4]; s += "0123456789abcdef"[x & 15]; } return s; }
inline bool readFile(const std::wstring& path, std::string& out, size_t most = MOST) {
    out.clear(); HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz = {}; bool ok = GetFileSizeEx(f, &sz) && sz.QuadPart >= 0 && (size_t)sz.QuadPart <= most;
    if (ok) { out.resize((size_t)sz.QuadPart); DWORD n = 0; ok = out.empty() || (ReadFile(f, out.data(), (DWORD)out.size(), &n, nullptr) && n == out.size()); }
    CloseHandle(f); if (!ok) out.clear(); return ok;
}

inline std::wstring fresh(const std::wstring& exe) { return exe + L".update"; }
inline std::wstring before(const std::wstring& exe) { return exe + L".before-update"; }
inline bool keep(const std::wstring& exe, const std::string& b) { // beside the exe, so that putting it in place is only a change of name
    HANDLE f = CreateFileW(fresh(exe).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; DWORD n = 0; bool ok = WriteFile(f, b.data(), (DWORD)b.size(), &n, nullptr) && n == b.size() && FlushFileBuffers(f); CloseHandle(f); if (!ok) DeleteFileW(fresh(exe).c_str()); return ok;
}
inline bool move(const std::wstring& a, const std::wstring& b) { for (int k = 0; !MoveFileExW(a.c_str(), b.c_str(), MOVEFILE_REPLACE_EXISTING); k++) { DWORD e = GetLastError(); if (k >= 10 || (e != ERROR_SHARING_VIOLATION && e != ERROR_ACCESS_DENIED)) return false; Sleep(50); } return true; } // a virus scanner may have it open
inline bool swap(const std::wstring& exe, const std::string& expectSha = "") { // Windows lets a running exe change its name, but not be written over. Holds an exclusive lock while hashing and renaming so nothing can tamper in between
    HANDLE f = CreateFileW(fresh(exe).c_str(), GENERIC_READ | DELETE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    auto drop = [&](bool moved) { CloseHandle(f); if (moved) move(before(exe), exe); DeleteFileW(fresh(exe).c_str()); return false; };
    if (!expectSha.empty()) {
        LARGE_INTEGER sz = {}; if (!GetFileSizeEx(f, &sz) || sz.QuadPart <= 2 || (size_t)sz.QuadPart > MOST) return drop(false);
        std::string b((size_t)sz.QuadPart, 0); DWORD got = 0;
        if (!ReadFile(f, b.data(), (DWORD)b.size(), &got, nullptr) || got != b.size() || b.rfind("MZ", 0) || sha256(b) != expectSha) return drop(false);
    }
    if (!move(exe, before(exe))) return drop(false);
    std::vector<BYTE> ri(sizeof(FILE_RENAME_INFO) + exe.size() * sizeof(wchar_t), 0);
    auto* info = (FILE_RENAME_INFO*)ri.data(); info->ReplaceIfExists = TRUE; info->RootDirectory = nullptr; info->FileNameLength = (DWORD)(exe.size() * sizeof(wchar_t)); memcpy(info->FileName, exe.c_str(), info->FileNameLength);
    bool ok = false; for (int k = 0; !(ok = SetFileInformationByHandle(f, FileRenameInfo, info, (DWORD)ri.size()) != FALSE); k++) { DWORD e = GetLastError(); if (k >= 10 || (e != ERROR_SHARING_VIOLATION && e != ERROR_ACCESS_DENIED)) break; Sleep(50); }
    CloseHandle(f); if (ok) return true; move(before(exe), exe); DeleteFileW(fresh(exe).c_str()); return false;
}
inline std::string version(const std::wstring& exe) { // what an exe says it is, or nothing
    DWORD n = GetFileVersionInfoSizeW(exe.c_str(), nullptr); std::string b(n, 0); VS_FIXEDFILEINFO* f = nullptr; UINT k = 0; if (!n || !GetFileVersionInfoW(exe.c_str(), 0, n, b.data()) || !VerQueryValueW(b.data(), L"\\", (void**)&f, &k) || !f) return "";
    return std::to_string(HIWORD(f->dwFileVersionMS)) + "." + std::to_string(LOWORD(f->dwFileVersionMS)) + "." + std::to_string(HIWORD(f->dwFileVersionLS));
}
inline bool start(const std::wstring& exe, const std::wstring& args) { std::wstring c = L"\"" + exe + L"\"" + args; STARTUPINFOW s = {}; s.cb = sizeof s; PROCESS_INFORMATION p; SetErrorMode(SEM_FAILCRITICALERRORS); /* no box about a file that is not an app */ if (!CreateProcessW(exe.c_str(), c.data(), nullptr, nullptr, FALSE, CREATE_DEFAULT_ERROR_MODE, nullptr, nullptr, &s, &p)) return false; CloseHandle(p.hThread); CloseHandle(p.hProcess); return true; }
}
#endif
