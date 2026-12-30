// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ramrocket {

enum class LayoutStyle {
    Capsule, // Modern sleek floating card with micro progress bars
    Compact, // Ultra-slim single-row strip for centered taskbar / minimal desktops
    Cards    // Bento-style translucent split tiles
};

enum class CleanIconStyle {
    Spark, // 4-point geometric clean sparkle
    Bolt,  // Crisp minimal lightning purge
    Sweep, // Dual-wave refresh sweep
    Ring,  // Radial pulse ring
    Pulse, // Precision telemetry waveform
    Hex    // Industrial hexagon core
};

enum class MetricStyle {
    Bars,      // Micro rounded progress bars
    Sparkline, // Live 24-sample telemetry history line
    None       // Clean typography only
};

struct ColorArgb {
    std::uint8_t a = 255;
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
};

struct Theme {
    std::string id = "obsidian-glass";
    std::wstring name = L"Obsidian Glass";

    LayoutStyle layout = LayoutStyle::Capsule;
    CleanIconStyle cleanIcon = CleanIconStyle::Spark;
    MetricStyle metricStyle = MetricStyle::Bars;
    bool cleanOnRight = false;
    bool showProgressBars = true;
    bool showDividers = true;
    bool horizontalGradient = false;
    int glassSheenPct = 11;

    bool showRam = true;
    bool showCpu = true;
    bool showDisk = true;
    std::wstring ramLabel = L"RAM";
    std::wstring cpuLabel = L"CPU";
    std::wstring diskLabel = L"DISK";

    float cornerRadius = 12.0f;
    float borderWidth = 1.0f;

    std::wstring fontFamily = L"Segoe UI";
    bool boldValues = true;

    ColorArgb bgTop{228, 18, 21, 32};
    ColorArgb bgBottom{224, 11, 14, 22};
    ColorArgb tileBg{155, 28, 34, 52};
    ColorArgb borderColor{140, 74, 86, 122};
    ColorArgb dividerColor{78, 100, 114, 150};

    ColorArgb accent{255, 124, 144, 255};
    ColorArgb accentHover{255, 154, 172, 255};
    ColorArgb labelColor{210, 148, 160, 188};
    ColorArgb textColor{250, 232, 238, 252};
    ColorArgb textMuted{200, 132, 146, 176};

    ColorArgb okColor{255, 108, 212, 182};
    ColorArgb warnColor{255, 246, 193, 92};
    ColorArgb critColor{255, 243, 114, 128};
    ColorArgb barTrack{95, 62, 72, 102};

    ColorArgb panelBgTop{236, 18, 22, 34};
    ColorArgb panelBgBottom{232, 11, 14, 23};
    ColorArgb panelBorder{150, 78, 92, 130};
};

bool ParseHexColor(const std::string& hex, ColorArgb& out);
bool IsLightColor(ColorArgb c);
bool IsLightTheme(const Theme& t);
Theme MakeDefaultTheme();
Theme ParseThemeText(const std::string& id, const std::string& content);

std::wstring GetThemesDirectoryPath();
std::vector<Theme> LoadAllThemes();
std::size_t FindThemeIndexById(const std::vector<Theme>& themes, const std::string& id);

} // namespace ramrocket
