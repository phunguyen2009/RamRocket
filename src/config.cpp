#include "config.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdlib>

namespace ramrocket {

namespace {

constexpr wchar_t kRunKeyPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValueName[] = L"RamRocket";

std::string TrimAscii(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return {};
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool ParseBool(const std::string& v, bool fallback) {
    if (v == "1" || v == "true" || v == "TRUE" || v == "yes") return true;
    if (v == "0" || v == "false" || v == "FALSE" || v == "no") return false;
    return fallback;
}

int ParseInt(const std::string& v, int fallback) {
    char* end = nullptr;
    const long parsed = std::strtol(v.c_str(), &end, 10);
    if (end == v.c_str() || (end && *end != '\0')) return fallback;
    return static_cast<int>(parsed);
}

} // namespace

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

std::wstring GetConfigFilePath() {
    std::wstring exe = GetExecutablePath();
    const auto slash = exe.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return L"config.ini";
    return exe.substr(0, slash + 1) + L"config.ini";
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

        line = TrimAscii(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        const std::string key = TrimAscii(line.substr(0, eq));
        const std::string val = TrimAscii(line.substr(eq + 1));

        if (key == "pill_x") {
            cfg.pillX = ParseInt(val, 0);
            sawX = true;
        } else if (key == "pill_y") {
            cfg.pillY = ParseInt(val, 0);
            sawY = true;
        } else if (key == "theme" && !val.empty()) {
            cfg.themeId = val;
        } else if (key == "always_on_top") {
            cfg.alwaysOnTop = ParseBool(val, cfg.alwaysOnTop);
        } else if (key == "lock_position") {
            cfg.lockPosition = ParseBool(val, cfg.lockPosition);
        } else if (key == "opacity_pct") {
            cfg.opacityPct = std::clamp(ParseInt(val, 100), 40, 100);
        } else if (key == "trim_working_sets") {
            cfg.trimWorkingSets = ParseBool(val, cfg.trimWorkingSets);
        } else if (key == "purge_standby_list") {
            cfg.purgeStandbyList = ParseBool(val, cfg.purgeStandbyList);
        } else if (key == "flush_modified_list") {
            cfg.flushModifiedList = ParseBool(val, cfg.flushModifiedList);
        } else if (key == "auto_clean_enabled") {
            cfg.autoCleanEnabled = ParseBool(val, cfg.autoCleanEnabled);
        } else if (key == "auto_clean_threshold_pct") {
            cfg.autoCleanThresholdPct = std::clamp(ParseInt(val, 85), 50, 98);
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
    out += std::string("trim_working_sets=") + (cfg.trimWorkingSets ? "1\n" : "0\n");
    out += std::string("purge_standby_list=") + (cfg.purgeStandbyList ? "1\n" : "0\n");
    out += std::string("flush_modified_list=") + (cfg.flushModifiedList ? "1\n" : "0\n");
    out += std::string("auto_clean_enabled=") + (cfg.autoCleanEnabled ? "1\n" : "0\n");
    out += "auto_clean_threshold_pct=" + std::to_string(std::clamp(cfg.autoCleanThresholdPct, 50, 98)) + "\n";
    return out;
}

AppConfig LoadConfig() {
    const std::wstring path = GetConfigFilePath();
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        return AppConfig{};
    }

    LARGE_INTEGER sz{};
    std::string content;
    if (GetFileSizeEx(hFile, &sz) && sz.QuadPart > 0 && sz.QuadPart <= 65536) {
        content.resize(static_cast<std::size_t>(sz.QuadPart));
        DWORD readBytes = 0;
        if (ReadFile(hFile, content.data(), static_cast<DWORD>(content.size()), &readBytes, nullptr)) {
            content.resize(readBytes);
        } else {
            content.clear();
        }
    }
    CloseHandle(hFile);
    return ParseConfigText(content);
}

bool SaveConfig(const AppConfig& cfg) {
    const std::wstring path = GetConfigFilePath();
    const std::string content = SerializeConfigText(cfg);
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    const BOOL ok = WriteFile(hFile, content.data(), static_cast<DWORD>(content.size()), &written, nullptr);
    CloseHandle(hFile);
    return ok != FALSE && written == content.size();
}

bool IsStartupEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    const LSTATUS st = RegQueryValueExW(hKey, kRunValueName, nullptr, &type, nullptr, &size);
    RegCloseKey(hKey);
    return st == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && size > sizeof(wchar_t);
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
