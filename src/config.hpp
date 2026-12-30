// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

namespace ramrocket {

struct ScopedHandle {
    HANDLE h = nullptr;
    ~ScopedHandle() {
        if (h && h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
    }
    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;
    ScopedHandle(HANDLE handle = nullptr) : h(handle) {}
};

enum class ThirdMetricMode {
    Disk,
    Gpu,
    Net
};

struct AppConfig {
    bool hasSavedPosition = false;
    int pillX = 0;
    int pillY = 0;
    std::string themeId = "obsidian-glass";
    bool alwaysOnTop = true;
    bool lockPosition = false;
    int opacityPct = 100;
    int scalePct = 100;
    bool trimWorkingSets = true;
    bool purgeStandbyList = true;
    bool flushModifiedList = false;
    bool autoCleanEnabled = false;
    int autoCleanThresholdPct = 85;
    bool hotkeyEnabled = true;
    std::string hotkeySpec = "Ctrl+Alt+R";
    bool followSystemTheme = false;
    std::string darkThemeId = "obsidian-glass";
    std::string lightThemeId = "mica-daylight";
    bool autoHideFullscreen = false;
    bool clickThrough = false;
    bool skipForegroundApp = false;
    std::vector<std::string> excludeProcesses;
    ThirdMetricMode thirdMetric = ThirdMetricMode::Disk;
};

std::string TrimAscii(const std::string& s);
std::string ToLowerAscii(std::string s);
std::wstring Utf8ToWide(const std::string& s);
std::string WideToUtf8(const std::wstring& w);
std::string NormalizeProcessNameKey(const std::string& raw);
std::string WideExeToProcessKey(const wchar_t* exeFile);
std::vector<std::string> ParseExcludeList(const std::string& csv);
std::string SerializeExcludeList(const std::vector<std::string>& items);
bool IsProcessExcluded(const std::string& procKey, const std::vector<std::string>& excluded);
void StripUtf8Bom(std::string& line);
bool ParseBoolAscii(const std::string& v, bool fallback);
bool TryParseInt(const std::string& v, int& out);
std::string ReadSmallFile(const std::wstring& path, std::uint64_t maxBytes = 65536);

void DiagLog(const wchar_t* tag, const std::wstring& msg);
void DiagLogCode(const wchar_t* tag, const wchar_t* prefix, long long code);
std::wstring GetRecentDiagLogs();

std::wstring GetExecutablePath();
std::wstring GetExecutableDir();
std::wstring GetConfigFilePath();

AppConfig ParseConfigText(const std::string& content);
std::string SerializeConfigText(const AppConfig& cfg);
std::string ChoosePreferredConfigText(bool portableWritable, const std::string& portableText,
                                      const std::string& appDataText, bool appDataNewer);
std::string SelectThemeForSystemMode(const AppConfig& cfg, bool systemIsLight);
bool ShouldAutoHideForNotificationState(int qunsState);
bool IsSystemLightTheme();

inline DWORD ApplyClickThroughExStyle(DWORD currentExStyle, bool enabled) {
    return enabled ? (currentExStyle | WS_EX_TRANSPARENT) : (currentExStyle & ~static_cast<DWORD>(WS_EX_TRANSPARENT));
}

AppConfig LoadConfig();
bool SaveConfig(const AppConfig& cfg);

bool IsStartupEnabled();
bool SetStartupEnabled(bool enable);

} // namespace ramrocket
