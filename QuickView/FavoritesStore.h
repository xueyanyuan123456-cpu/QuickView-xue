#pragma once
// Favorites: records image PATHS only (no copies). UI-thread only.
// Stored as UTF-8 text, one path per line, next to QuickView.ini.
#include <string>
#include <vector>
#include <algorithm>
#include <iterator>
#include <windows.h>
#include "AppStrings.h"
#include "EditState.h"

// Tiny localisation helper for strings added by this fork (en / zh-CN / zh-TW).
inline const wchar_t* QvTr(const wchar_t* en, const wchar_t* zhCn, const wchar_t* zhTw = nullptr) {
    const wchar_t* loc = AppStrings::g.CurrentLocale;
    if (loc && _wcsnicmp(loc, L"zh", 2) == 0) {
        if (zhTw && _wcsicmp(loc, L"zh-tw") == 0) return zhTw;
        return zhCn;
    }
    return en;
}

namespace QuickView::Favorites {

inline std::vector<std::wstring>& Items() { static std::vector<std::wstring> v; return v; }
inline bool& LoadedFlag() { static bool b = false; return b; }

inline std::wstring FilePath() {
    std::wstring ini = GetConfigPath();
    if (ini.empty()) {
        wchar_t exe[MAX_PATH * 2]{};
        DWORD n = GetModuleFileNameW(nullptr, exe, (DWORD)std::size(exe));
        ini.assign(exe, n);
    }
    size_t p = ini.find_last_of(L"\\/");
    std::wstring dir = (p == std::wstring::npos) ? L"" : ini.substr(0, p + 1);
    return dir + L"QuickView_favorites.txt";
}

inline bool Same(const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) == 0; }

inline void Load() {
    LoadedFlag() = true;
    Items().clear();
    HANDLE h = CreateFileW(FilePath().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER sz{};
    std::string buf;
    if (GetFileSizeEx(h, &sz) && sz.QuadPart > 0 && sz.QuadPart < (64LL << 20)) {
        buf.resize((size_t)sz.QuadPart);
        DWORD rd = 0;
        if (!ReadFile(h, buf.data(), (DWORD)buf.size(), &rd, nullptr)) rd = 0;
        buf.resize(rd);
    }
    CloseHandle(h);
    if (buf.size() >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF) buf.erase(0, 3);
    size_t pos = 0;
    while (pos <= buf.size()) {
        size_t e = buf.find('\n', pos);
        if (e == std::string::npos) e = buf.size();
        std::string line = buf.substr(pos, e - pos);
        pos = e + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty()) continue;
        int wl = MultiByteToWideChar(CP_UTF8, 0, line.data(), (int)line.size(), nullptr, 0);
        if (wl <= 0) continue;
        std::wstring w(wl, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, line.data(), (int)line.size(), w.data(), wl);
        bool dup = false;
        for (const auto& x : Items()) if (Same(x, w)) { dup = true; break; }
        if (!dup) Items().push_back(std::move(w));
    }
}

inline void EnsureLoaded() { if (!LoadedFlag()) Load(); }

inline void Save() {
    std::string out;
    for (const auto& w : Items()) {
        int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        if (n <= 0) continue;
        std::string s(n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
        out += s; out += "\r\n";
    }
    const std::wstring path = FilePath();
    const std::wstring tmp = path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD wr = 0;
    const BOOL ok = WriteFile(h, out.data(), (DWORD)out.size(), &wr, nullptr);
    CloseHandle(h);
    if (!ok || wr != out.size()) { DeleteFileW(tmp.c_str()); return; }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) DeleteFileW(tmp.c_str());
}

inline bool Contains(const std::wstring& path) {
    if (path.empty()) return false;
    EnsureLoaded();
    for (const auto& x : Items()) if (Same(x, path)) return true;
    return false;
}

// Returns true when the path is a favorite after the call.
inline bool Toggle(const std::wstring& path) {
    EnsureLoaded();
    auto& v = Items();
    for (size_t i = 0; i < v.size(); ++i) {
        if (Same(v[i], path)) { v.erase(v.begin() + i); Save(); return false; }
    }
    v.push_back(path);
    Save();
    return true;
}

// Newest first, only files that still exist.
inline std::vector<std::wstring> GetExisting() {
    EnsureLoaded();
    std::vector<std::wstring> r;
    for (auto it = Items().rbegin(); it != Items().rend(); ++it)
        if (GetFileAttributesW(it->c_str()) != INVALID_FILE_ATTRIBUTES) r.push_back(*it);
    return r;
}

} // namespace QuickView::Favorites
