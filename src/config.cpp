// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "config.hpp"
#include "metrics_math.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <mutex>

namespace ramrocket {

namespace {

constexpr wchar_t kRunKeyPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValueName[] = L"RamRocket";

std::wstring GetFallbackConfigFilePath() {
    DWORD needed = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);
    if (needed <= 1) return {};
    std::wstring dir(static_cast<std::size_t>(needed - 1), L'\0');
    const DWORD written = GetEnvironmentVariableW(L"APPDATA", dir.data(), needed);
    if (written == 0 || written >= needed) return {};
    dir.resize(written);
    if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') {
        dir += L'\\';
    }
    dir += L"RamRocket";
    return dir + L"\\config.ini";
}

bool AtomicWriteTextFile(const std::wstring& path, const std::string& content, DWORD* outError = nullptr) {
    const std::wstring tmpPath = path + L".tmp";
    HANDLE rawFile = CreateFileW(tmpPath.c_str(), GENERIC_WRITE, 0, nullptr,
                                 CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (rawFile == INVALID_HANDLE_VALUE) {
        if (outError) *outError = GetLastError();
        return false;
    }

    DWORD written = 0;
    BOOL ok = FALSE;
    {
        ScopedHandle hFile{rawFile};
        ok = WriteFile(hFile.h, content.data(), static_cast<DWORD>(content.size()), &written, nullptr);
        if (!ok && outError) *outError = GetLastError();
    }

    if (!ok || written != content.size()) {
        DeleteFileW(tmpPath.c_str());
        return false;
    }

    DWORD lastMoveErr = ERROR_SUCCESS;
    bool moved = false;
    for (int attempt = 0; attempt < 4; ++attempt) {
        if (MoveFileExW(tmpPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            moved = true;
            break;
        }
        lastMoveErr = GetLastError();
        if (lastMoveErr != ERROR_ACCESS_DENIED && lastMoveErr != ERROR_SHARING_VIOLATION) {
            break;
        }
        Sleep(15);
    }
    if (!moved) {
        if (outError) *outError = lastMoveErr;
        DeleteFileW(tmpPath.c_str());
        return false;
    }
    return true;
}

bool IsDirectoryWritable(const std::wstring& dirWithTrailingSlash) {
    if (dirWithTrailingSlash.empty()) return false;
    const std::wstring probe = dirWithTrailingSlash + L".ramrocket_write_probe.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

bool TryGetFileWriteTime(const std::wstring& path, ULONGLONG& outTime) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) {
        return false;
    }
    ULARGE_INTEGER ui{};
    ui.LowPart = fad.ftLastWriteTime.dwLowDateTime;
    ui.HighPart = fad.ftLastWriteTime.dwHighDateTime;
    outTime = ui.QuadPart;
    return true;
}

std::wstring StripQuotesAndSpaces(const std::wstring& s) {
    const auto start = s.find_first_not_of(L" \t\r\n\"");
    if (start == std::wstring::npos) return {};
    const auto end = s.find_last_not_of(L" \t\r\n\"");
    return s.substr(start, end - start + 1);
}

} // namespace

std::string TrimAscii(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return {};
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string ToLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    const int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<std::size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                        out.data(), needed, nullptr, nullptr);
    return out;
}

std::string NormalizeProcessNameKey(const std::string& raw) {
    std::string trimmed = TrimAscii(raw);
    if (trimmed.empty()) return {};

    // Case-fold via Windows Unicode casing when non-ASCII bytes are present.
    bool hasNonAscii = false;
    for (unsigned char c : trimmed) {
        if (c >= 0x80u) { hasNonAscii = true; break; }
    }
    std::string k;
    if (hasNonAscii) {
        std::wstring wide = Utf8ToWide(trimmed);
        if (!wide.empty()) {
            CharLowerBuffW(wide.data(), static_cast<DWORD>(wide.size()));
            k = WideToUtf8(wide);
        } else {
            k = ToLowerAscii(std::move(trimmed));
        }
    } else {
        k = ToLowerAscii(std::move(trimmed));
    }

    if (k.size() > 4 && k.compare(k.size() - 4, 4, ".exe") == 0) {
        k.resize(k.size() - 4);
    }
    if (k.size() > 64) {
        std::size_t cut = 64;
        // Back off UTF-8 continuation bytes (10xxxxxx) so truncation never produces invalid UTF-8.
        while (cut > 0 && (static_cast<unsigned char>(k[cut]) & 0xC0u) == 0x80u) {
            --cut;
        }
        k.resize(cut);
    }
    return k;
}

std::string WideExeToProcessKey(const wchar_t* exeFile) {
    if (!exeFile || exeFile[0] == L'\0') return {};
    std::wstring w(exeFile);
    CharLowerBuffW(w.data(), static_cast<DWORD>(w.size()));
    return NormalizeProcessNameKey(WideToUtf8(w));
}

std::vector<std::string> ParseExcludeList(const std::string& csv) {
    std::vector<std::string> out;
    std::size_t pos = 0;
    while (pos <= csv.size() && out.size() < 32) {
        const std::size_t comma = csv.find(',', pos);
        const std::string token = (comma == std::string::npos)
                                      ? csv.substr(pos)
                                      : csv.substr(pos, comma - pos);
        pos = (comma == std::string::npos) ? (csv.size() + 1) : (comma + 1);

        const std::string key = NormalizeProcessNameKey(token);
        if (key.empty()) continue;
        if (std::find(out.begin(), out.end(), key) == out.end()) {
            out.push_back(key);
        }
    }
    return out;
}

std::string SerializeExcludeList(const std::vector<std::string>& items) {
    std::string out;
    std::size_t count = 0;
    for (const auto& item : items) {
        if (count >= 32) break;
        const std::string key = NormalizeProcessNameKey(item);
        if (key.empty()) continue;
        if (!out.empty()) out += ',';
        out += key;
        ++count;
    }
    return out;
}

bool IsProcessExcluded(const std::string& procKey, const std::vector<std::string>& excluded) {
    const std::string norm = NormalizeProcessNameKey(procKey);
    if (norm.empty()) return false;
    return std::find(excluded.begin(), excluded.end(), norm) != excluded.end();
}

void StripUtf8Bom(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

bool ParseBoolAscii(const std::string& v, bool fallback) {
    const std::string lo = ToLowerAscii(v);
    if (lo == "1" || lo == "true" || lo == "yes" || lo == "on") return true;
    if (lo == "0" || lo == "false" || lo == "no" || lo == "off") return false;
    return fallback;
}

bool TryParseInt(const std::string& v, int& out) {
    if (v.empty()) return false;
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(v.c_str(), &end, 10);
    if (errno == ERANGE || end == v.c_str() || (end && *end != '\0')) return false;
    if (parsed < INT_MIN || parsed > INT_MAX) return false;
    out = static_cast<int>(parsed);
    return true;
}

std::string ReadSmallFile(const std::wstring& path, std::uint64_t maxBytes) {
    HANDLE raw = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 3; ++attempt) {
        raw = CreateFileW(path.c_str(), GENERIC_READ,
                          FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                          nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (raw != INVALID_HANDLE_VALUE) break;
        const DWORD err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) break;
        Sleep(25);
    }
    ScopedHandle hFile{raw};
    if (!hFile.h || hFile.h == INVALID_HANDLE_VALUE) return {};

    LARGE_INTEGER sz{};
    std::string data;
    if (GetFileSizeEx(hFile.h, &sz) && sz.QuadPart > 0 &&
        static_cast<std::uint64_t>(sz.QuadPart) <= maxBytes) {
        data.resize(static_cast<std::size_t>(sz.QuadPart));
        DWORD readBytes = 0;
        if (ReadFile(hFile.h, data.data(), static_cast<DWORD>(data.size()), &readBytes, nullptr)) {
            data.resize(readBytes);
        } else {
            data.clear();
        }
    }
    return data;
}

namespace {
std::mutex gDiagMutex;
constexpr std::size_t kMaxDiagEntries = 24;
std::array<std::wstring, kMaxDiagEntries> gDiagRing;
std::size_t gDiagHead = 0;
std::size_t gDiagCount = 0;
} // namespace

void DiagLog(const wchar_t* tag, const std::wstring& msg) {
    std::wstring line = L"[RamRocket][";
    line += (tag ? tag : L"INFO");
    line += L"] ";
    line += msg;
    {
        std::lock_guard<std::mutex> lk(gDiagMutex);
        const std::size_t idx = (gDiagHead + gDiagCount) % kMaxDiagEntries;
        gDiagRing[idx] = line;
        if (gDiagCount < kMaxDiagEntries) {
            ++gDiagCount;
        } else {
            gDiagHead = (gDiagHead + 1) % kMaxDiagEntries;
        }
    }
    line += L"\r\n";
    OutputDebugStringW(line.c_str());
}

void DiagLogCode(const wchar_t* tag, const wchar_t* prefix, long long code) {
    wchar_t buf[160]{};
    std::swprintf(buf, 160, L"%ls (%lld)", prefix ? prefix : L"code", code);
    DiagLog(tag, buf);
}

std::wstring GetRecentDiagLogs() {
    std::lock_guard<std::mutex> lk(gDiagMutex);
    std::wstring out;
    for (std::size_t i = 0; i < gDiagCount; ++i) {
        out += gDiagRing[(gDiagHead + i) % kMaxDiagEntries];
        out += L"\r\n";
    }
    return out;
}

std::wstring GetExecutablePath() {
    std::wstring buf(MAX_PATH, L'\0');
    for (;;) {
        const DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (len == 0) return {};
        if (len < buf.size() - 1) {
            buf.resize(len);
            return buf;
        }
        buf.resize(buf.size() * 2);
    }
}

std::wstring GetExecutableDir() {
    std::wstring exe = GetExecutablePath();
    const auto slash = exe.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    return exe.substr(0, slash + 1);
}

std::wstring GetConfigFilePath() {
    return GetExecutableDir() + L"config.ini";
}

AppConfig ParseConfigText(const std::string& content) {
    AppConfig cfg;
    bool sawX = false;
    bool sawY = false;

    std::size_t pos = 0;
    while (pos <= content.size()) {
        std::size_t next = content.find('\n', pos);
        std::string line = (next == std::string::npos)
                               ? content.substr(pos)
                               : content.substr(pos, next - pos);
        pos = (next == std::string::npos) ? (content.size() + 1) : (next + 1);

        StripUtf8Bom(line);
        line = TrimAscii(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        const std::string key = ToLowerAscii(TrimAscii(line.substr(0, eq)));
        const std::string val = TrimAscii(line.substr(eq + 1));

        int parsedInt = 0;
        if (key == "pill_x") {
            if (TryParseInt(val, parsedInt)) {
                cfg.pillX = parsedInt;
                sawX = true;
            }
        } else if (key == "pill_y") {
            if (TryParseInt(val, parsedInt)) {
                cfg.pillY = parsedInt;
                sawY = true;
            }
        } else if (key == "theme" && !val.empty()) {
            cfg.themeId = ToLowerAscii(val);
        } else if (key == "always_on_top") {
            cfg.alwaysOnTop = ParseBoolAscii(val, cfg.alwaysOnTop);
        } else if (key == "lock_position") {
            cfg.lockPosition = ParseBoolAscii(val, cfg.lockPosition);
        } else if (key == "opacity_pct") {
            if (TryParseInt(val, parsedInt)) {
                cfg.opacityPct = std::clamp(parsedInt, 40, 100);
            }
        } else if (key == "scale_pct") {
            if (TryParseInt(val, parsedInt)) {
                cfg.scalePct = std::clamp(parsedInt, 65, 200);
            }
        } else if (key == "trim_working_sets") {
            cfg.trimWorkingSets = ParseBoolAscii(val, cfg.trimWorkingSets);
        } else if (key == "purge_standby_list") {
            cfg.purgeStandbyList = ParseBoolAscii(val, cfg.purgeStandbyList);
        } else if (key == "flush_modified_list") {
            cfg.flushModifiedList = ParseBoolAscii(val, cfg.flushModifiedList);
        } else if (key == "auto_clean_enabled") {
            cfg.autoCleanEnabled = ParseBoolAscii(val, cfg.autoCleanEnabled);
        } else if (key == "auto_clean_threshold_pct") {
            if (TryParseInt(val, parsedInt)) {
                cfg.autoCleanThresholdPct = std::clamp(parsedInt, 50, 98);
            }
        } else if (key == "hotkey_enabled") {
            cfg.hotkeyEnabled = ParseBoolAscii(val, cfg.hotkeyEnabled);
        } else if (key == "hotkey" && !val.empty()) {
            const HotkeySpec spec = ParseHotkeySpec(val);
            if (spec.valid) {
                cfg.hotkeySpec = spec.canonical;
            }
        } else if (key == "follow_system_theme") {
            cfg.followSystemTheme = ParseBoolAscii(val, cfg.followSystemTheme);
        } else if (key == "dark_theme" && !val.empty()) {
            cfg.darkThemeId = ToLowerAscii(val);
        } else if (key == "light_theme" && !val.empty()) {
            cfg.lightThemeId = ToLowerAscii(val);
        } else if (key == "auto_hide_fullscreen") {
            cfg.autoHideFullscreen = ParseBoolAscii(val, cfg.autoHideFullscreen);
        } else if (key == "click_through") {
            cfg.clickThrough = ParseBoolAscii(val, cfg.clickThrough);
        } else if (key == "skip_foreground_app") {
            cfg.skipForegroundApp = ParseBoolAscii(val, cfg.skipForegroundApp);
        } else if (key == "exclude_processes") {
            cfg.excludeProcesses = ParseExcludeList(val);
        } else if (key == "third_metric") {
            const std::string lo = ToLowerAscii(val);
            if (lo == "gpu") cfg.thirdMetric = ThirdMetricMode::Gpu;
            else if (lo == "net" || lo == "network") cfg.thirdMetric = ThirdMetricMode::Net;
            else cfg.thirdMetric = ThirdMetricMode::Disk;
        }
    }

    cfg.hasSavedPosition = sawX && sawY;
    return cfg;
}

std::string SerializeConfigText(const AppConfig& cfg) {
    std::string out;
    out.reserve(320);
    out += "[RamRocket]\n";
    if (cfg.hasSavedPosition) {
        out += "pill_x=" + std::to_string(cfg.pillX) + "\n";
        out += "pill_y=" + std::to_string(cfg.pillY) + "\n";
    }
    out += "theme=" + (cfg.themeId.empty() ? std::string("obsidian-glass") : cfg.themeId) + "\n";
    out += std::string("always_on_top=") + (cfg.alwaysOnTop ? "1\n" : "0\n");
    out += std::string("lock_position=") + (cfg.lockPosition ? "1\n" : "0\n");
    out += "opacity_pct=" + std::to_string(std::clamp(cfg.opacityPct, 40, 100)) + "\n";
    out += "scale_pct=" + std::to_string(std::clamp(cfg.scalePct, 65, 200)) + "\n";
    out += std::string("trim_working_sets=") + (cfg.trimWorkingSets ? "1\n" : "0\n");
    out += std::string("purge_standby_list=") + (cfg.purgeStandbyList ? "1\n" : "0\n");
    out += std::string("flush_modified_list=") + (cfg.flushModifiedList ? "1\n" : "0\n");
    out += std::string("auto_clean_enabled=") + (cfg.autoCleanEnabled ? "1\n" : "0\n");
    out += "auto_clean_threshold_pct=" + std::to_string(std::clamp(cfg.autoCleanThresholdPct, 50, 98)) + "\n";
    out += std::string("hotkey_enabled=") + (cfg.hotkeyEnabled ? "1\n" : "0\n");
    if (!cfg.hotkeySpec.empty() && cfg.hotkeySpec != "Ctrl+Alt+R") {
        out += "hotkey=" + cfg.hotkeySpec + "\n";
    }
    out += std::string("follow_system_theme=") + (cfg.followSystemTheme ? "1\n" : "0\n");
    out += "dark_theme=" + (cfg.darkThemeId.empty() ? std::string("obsidian-glass") : cfg.darkThemeId) + "\n";
    out += "light_theme=" + (cfg.lightThemeId.empty() ? std::string("mica-daylight") : cfg.lightThemeId) + "\n";
    out += std::string("auto_hide_fullscreen=") + (cfg.autoHideFullscreen ? "1\n" : "0\n");
    out += std::string("click_through=") + (cfg.clickThrough ? "1\n" : "0\n");
    out += std::string("skip_foreground_app=") + (cfg.skipForegroundApp ? "1\n" : "0\n");
    out += "exclude_processes=" + SerializeExcludeList(cfg.excludeProcesses) + "\n";
    const char* metricStr = (cfg.thirdMetric == ThirdMetricMode::Gpu)
                                ? "gpu"
                                : ((cfg.thirdMetric == ThirdMetricMode::Net) ? "net" : "disk");
    out += std::string("third_metric=") + metricStr + "\n";
    return out;
}

std::string SelectThemeForSystemMode(const AppConfig& cfg, bool systemIsLight) {
    if (systemIsLight) {
        return cfg.lightThemeId.empty() ? std::string("mica-daylight") : cfg.lightThemeId;
    }
    return cfg.darkThemeId.empty() ? std::string("obsidian-glass") : cfg.darkThemeId;
}

bool ShouldAutoHideForNotificationState(int qunsState) {
    // QUNS_BUSY (2), QUNS_RUNNING_D3D_FULL_SCREEN (3), QUNS_PRESENTATION_MODE (4)
    return qunsState == 2 || qunsState == 3 || qunsState == 4;
}

bool IsSystemLightTheme() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                      0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD val = 0;
    DWORD type = 0;
    DWORD size = sizeof(val);
    const LSTATUS st = RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, &type,
                                        reinterpret_cast<BYTE*>(&val), &size);
    RegCloseKey(hKey);
    return (st == ERROR_SUCCESS && type == REG_DWORD && val != 0);
}

std::string ChoosePreferredConfigText(bool portableWritable, const std::string& portableText,
                                      const std::string& appDataText, bool appDataNewer) {
    if (portableText.empty()) return appDataText;
    if (appDataText.empty()) return portableText;
    if (!portableWritable || appDataNewer) return appDataText;
    return portableText;
}

AppConfig LoadConfig() {
    const std::wstring portablePath = GetConfigFilePath();
    const std::wstring fallbackPath = GetFallbackConfigFilePath();
    const std::string portableText = ReadSmallFile(portablePath, 65536);
    const std::string appDataText = fallbackPath.empty() ? std::string{} : ReadSmallFile(fallbackPath, 65536);

    bool portableWritable = true;
    bool appDataNewer = false;
    if (!portableText.empty() && !appDataText.empty()) {
        portableWritable = IsDirectoryWritable(GetExecutableDir());
        ULONGLONG tPortable = 0, tAppData = 0;
        if (TryGetFileWriteTime(portablePath, tPortable) && TryGetFileWriteTime(fallbackPath, tAppData)) {
            appDataNewer = tAppData > tPortable;
        }
    }
    return ParseConfigText(ChoosePreferredConfigText(portableWritable, portableText, appDataText, appDataNewer));
}

bool SaveConfig(const AppConfig& cfg) {
    const std::string content = SerializeConfigText(cfg);
    static const bool kPortableDirWritable = IsDirectoryWritable(GetExecutableDir());
    if (kPortableDirWritable) {
        DWORD err = ERROR_SUCCESS;
        if (AtomicWriteTextFile(GetConfigFilePath(), content, &err)) {
            return true;
        }
        // Only fall back to %APPDATA% if the folder itself is now non-writable,
        // avoiding silent config splits from transient Defender/OneDrive file locks.
        if (IsDirectoryWritable(GetExecutableDir())) {
            DiagLogCode(L"Config", L"Portable config.ini save failed under transient lock", static_cast<long long>(err));
            return false;
        }
    }
    const std::wstring fallback = GetFallbackConfigFilePath();
    if (!fallback.empty()) {
        const auto slash = fallback.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            CreateDirectoryW(fallback.substr(0, slash).c_str(), nullptr);
        }
        const bool ok = AtomicWriteTextFile(fallback, content);
        if (!ok) {
            DiagLog(L"Config", L"Fallback %APPDATA% config.ini save failed");
        }
        return ok;
    }
    return false;
}

bool IsStartupEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    LSTATUS st = RegQueryValueExW(hKey, kRunValueName, nullptr, &type, nullptr, &size);
    if (st != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size <= sizeof(wchar_t)) {
        RegCloseKey(hKey);
        return false;
    }

    std::wstring value(size / sizeof(wchar_t), L'\0');
    st = RegQueryValueExW(hKey, kRunValueName, nullptr, &type,
                          reinterpret_cast<BYTE*>(value.data()), &size);
    RegCloseKey(hKey);
    if (st != ERROR_SUCCESS) return false;

    while (!value.empty() && value.back() == L'\0') value.pop_back();
    const std::wstring storedPath = StripQuotesAndSpaces(value);
    const std::wstring exePath = GetExecutablePath();
    if (storedPath.empty() || exePath.empty()) return false;
    return _wcsicmp(storedPath.c_str(), exePath.c_str()) == 0;
}

bool SetStartupEnabled(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    LSTATUS st = ERROR_SUCCESS;
    if (enable) {
        const std::wstring exe = GetExecutablePath();
        if (exe.empty()) {
            RegCloseKey(hKey);
            return false;
        }
        const std::wstring cmd = L"\"" + exe + L"\"";
        st = RegSetValueExW(
            hKey,
            kRunValueName,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(cmd.c_str()),
            static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        st = RegDeleteValueW(hKey, kRunValueName);
        if (st == ERROR_FILE_NOT_FOUND) st = ERROR_SUCCESS;
    }
    RegCloseKey(hKey);
    return st == ERROR_SUCCESS;
}

} // namespace ramrocket
