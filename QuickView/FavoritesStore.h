#pragma once
// Favorites: records image PATHS only (no copies). UI-thread only.
// Stored as UTF-8 text, one path per line, next to QuickView.ini.
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>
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

struct FileStamp {
    bool exists = false;
    uint64_t size = 0;
    uint64_t writeTime = 0;
    bool operator==(const FileStamp& o) const {
        return exists == o.exists && size == o.size && writeTime == o.writeTime;
    }
    bool operator!=(const FileStamp& o) const { return !(*this == o); }
};
inline FileStamp& LoadedStamp() { static FileStamp s; return s; }
inline uint64_t& LastStampCheckTick() { static uint64_t t = 0; return t; }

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

// Canonical form for storage/comparison: absolute, backslashes, no \\?\ prefix.
// (Does not resolve symlinks/hardlinks; those remain distinct entries.)
inline std::wstring NormalizePath(const std::wstring& path) {
    if (path.empty()) return path;
    std::wstring s = path;
    std::replace(s.begin(), s.end(), L'/', L'\\');
    if (s.rfind(L"\\\\?\\UNC\\", 0) == 0) s = L"\\\\" + s.substr(8);
    else if (s.rfind(L"\\\\?\\", 0) == 0) s = s.substr(4);
    DWORD need = GetFullPathNameW(s.c_str(), 0, nullptr, nullptr);
    if (need > 0) {
        std::wstring buf(need, L'\0');
        DWORD got = GetFullPathNameW(s.c_str(), need, buf.data(), nullptr);
        if (got > 0 && got < need) {
            buf.resize(got);
            s = std::move(buf);
        }
    }
    while (s.size() > 3 && s.back() == L'\\') s.pop_back();
    return s;
}

inline bool Same(const std::wstring& a, const std::wstring& b) {
    return _wcsicmp(NormalizePath(a).c_str(), NormalizePath(b).c_str()) == 0;
}

inline FileStamp CurrentStamp() {
    FileStamp st;
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (GetFileAttributesExW(FilePath().c_str(), GetFileExInfoStandard, &fad)) {
        st.exists = true;
        st.size = (static_cast<uint64_t>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
        st.writeTime = (static_cast<uint64_t>(fad.ftLastWriteTime.dwHighDateTime) << 32) |
                       fad.ftLastWriteTime.dwLowDateTime;
    }
    return st;
}

// Cross-process guard: several QuickView instances share one favorites file,
// so read-modify-write must be serialized or one instance overwrites another.
struct StoreLock {
    HANDLE h = nullptr;
    bool locked = false;
    StoreLock() {
        h = CreateMutexW(nullptr, FALSE, L"Local\\QuickViewFavoritesStore");
        if (h) {
            DWORD r = WaitForSingleObject(h, 5000);
            locked = (r == WAIT_OBJECT_0 || r == WAIT_ABANDONED);
        }
    }
    ~StoreLock() {
        if (locked) ReleaseMutex(h);
        if (h) CloseHandle(h);
    }
    StoreLock(const StoreLock&) = delete;
    StoreLock& operator=(const StoreLock&) = delete;
};

inline void LoadUnlocked() {
    LoadedFlag() = true;
    Items().clear();
    HANDLE h = CreateFileW(FilePath().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { LoadedStamp() = CurrentStamp(); return; }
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
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        int wl = MultiByteToWideChar(CP_UTF8, 0, line.data(), (int)line.size(), nullptr, 0);
        if (wl <= 0) continue;
        std::wstring w(wl, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, line.data(), (int)line.size(), w.data(), wl);
        w = NormalizePath(w);
        bool dup = false;
        for (const auto& x : Items()) if (_wcsicmp(x.c_str(), w.c_str()) == 0) { dup = true; break; }
        if (!dup) Items().push_back(std::move(w));
    }
    LoadedStamp() = CurrentStamp();
}

inline void EnsureLoadedUnlocked(bool forceReload = false) {
    if (!LoadedFlag() || forceReload) { LoadUnlocked(); return; }
    // Pick up edits made by another instance (checked at most ~4x/sec so
    // toolbar layout does not stat the file on every pass).
    const uint64_t now = GetTickCount64();
    if (now - LastStampCheckTick() >= 250) {
        LastStampCheckTick() = now;
        if (CurrentStamp() != LoadedStamp()) LoadUnlocked();
    }
}

inline bool SaveUnlocked() {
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
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    const BOOL ok = WriteFile(h, out.data(), (DWORD)out.size(), &wr, nullptr);
    const BOOL flushed = ok && FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok || !flushed || wr != out.size()) { DeleteFileW(tmp.c_str()); return false; }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    LoadedStamp() = CurrentStamp();
    LastStampCheckTick() = GetTickCount64();
    return true;
}

inline bool Contains(const std::wstring& path) {
    if (path.empty()) return false;
    StoreLock lock;
    EnsureLoadedUnlocked();
    const std::wstring norm = NormalizePath(path);
    for (const auto& x : Items()) if (_wcsicmp(x.c_str(), norm.c_str()) == 0) return true;
    return false;
}

// Returns 1 when added, 0 when removed, -1 when saving failed (list unchanged).
inline int Toggle(const std::wstring& path) {
    StoreLock lock;
    LoadUnlocked(); // always start from the on-disk list, never a stale cache
    const std::wstring norm = NormalizePath(path);
    auto& v = Items();
    int result = 1;
    bool found = false;
    for (size_t i = 0; i < v.size(); ++i) {
        if (_wcsicmp(v[i].c_str(), norm.c_str()) == 0) {
            v.erase(v.begin() + (std::ptrdiff_t)i);
            found = true;
            result = 0;
            break;
        }
    }
    if (!found) v.push_back(norm);
    if (!SaveUnlocked()) {
        LoadUnlocked(); // roll back to what is actually on disk
        return -1;
    }
    return result;
}

// Newest first, only files that still exist (directories excluded).
inline std::vector<std::wstring> GetExisting() {
    StoreLock lock;
    LoadUnlocked();
    std::vector<std::wstring> r;
    for (auto it = Items().rbegin(); it != Items().rend(); ++it) {
        DWORD attrs = GetFileAttributesW(it->c_str());
        if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY))
            r.push_back(*it);
    }
    return r;
}

} // namespace QuickView::Favorites
