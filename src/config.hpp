#pragma once

#include <string>

namespace ramrocket {

struct AppConfig {
    bool hasSavedPosition = false;
    int pillX = 0;
    int pillY = 0;
    std::string themeId = "obsidian-glass";
    bool alwaysOnTop = true;
    bool lockPosition = false;
    int opacityPct = 100;
    bool trimWorkingSets = true;
    bool purgeStandbyList = true;
    bool flushModifiedList = false;
    bool autoCleanEnabled = false;
    int autoCleanThresholdPct = 85;
};

std::wstring GetExecutablePath();
std::wstring GetConfigFilePath();

AppConfig ParseConfigText(const std::string& content);
std::string SerializeConfigText(const AppConfig& cfg);

AppConfig LoadConfig();
bool SaveConfig(const AppConfig& cfg);

bool IsStartupEnabled();
bool SetStartupEnabled(bool enable);

} // namespace ramrocket
