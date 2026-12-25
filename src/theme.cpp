// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "theme.hpp"
#include "config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace ramrocket {

namespace {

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
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

int HexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool ParseByteHex(const std::string& s, std::size_t idx, std::uint8_t& out) {
    const int hi = HexNibble(s[idx]);
    const int lo = HexNibble(s[idx + 1]);
    if (hi < 0 || lo < 0) return false;
    out = static_cast<std::uint8_t>((hi << 4) | lo);
    return true;
}

float ParseFloatVal(const std::string& v, float fallback) {
    char* end = nullptr;
    const float parsed = std::strtof(v.c_str(), &end);
    if (end == v.c_str() || (end && *end != '\0') || !std::isfinite(parsed)) return fallback;
    return parsed;
}

} // namespace

bool ParseHexColor(const std::string& hex, ColorArgb& out) {
    std::string s = TrimAscii(hex);
    if (!s.empty() && s[0] == '#') s.erase(0, 1);

    if (s.size() == 6) {
        ColorArgb c{};
        c.a = 255;
        if (!ParseByteHex(s, 0, c.r) || !ParseByteHex(s, 2, c.g) || !ParseByteHex(s, 4, c.b)) {
            return false;
        }
        out = c;
        return true;
    }
    if (s.size() == 8) {
        ColorArgb c{};
        if (!ParseByteHex(s, 0, c.a) || !ParseByteHex(s, 2, c.r) ||
            !ParseByteHex(s, 4, c.g) || !ParseByteHex(s, 6, c.b)) {
            return false;
        }
        out = c;
        return true;
    }
    return false;
}

bool IsLightTheme(const Theme& t) {
    auto lin = [](std::uint8_t ch) -> double {
        const double s = static_cast<double>(ch) / 255.0;
        return (s <= 0.03928) ? (s / 12.92) : std::pow((s + 0.055) / 1.055, 2.4);
    };
    const double lum = 0.2126 * lin(t.bgTop.r) + 0.7152 * lin(t.bgTop.g) + 0.0722 * lin(t.bgTop.b);
    return lum >= 0.50;
}

Theme MakeDefaultTheme() {
    return Theme{};
}

Theme ParseThemeText(const std::string& id, const std::string& content) {
    Theme t = MakeDefaultTheme();
    if (!id.empty()) {
        t.id = id;
        t.name = Utf8ToWide(id);
    }

    bool explicitMetricStyle = false;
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

        if (key == "name" && !val.empty()) {
            t.name = Utf8ToWide(val);
        } else if (key == "layout_style") {
            const std::string lo = ToLowerAscii(val);
            if (lo == "compact") t.layout = LayoutStyle::Compact;
            else if (lo == "cards" || lo == "bento") t.layout = LayoutStyle::Cards;
            else t.layout = LayoutStyle::Capsule;
        } else if (key == "clean_icon") {
            const std::string lo = ToLowerAscii(val);
            if (lo == "bolt") t.cleanIcon = CleanIconStyle::Bolt;
            else if (lo == "sweep") t.cleanIcon = CleanIconStyle::Sweep;
            else if (lo == "ring") t.cleanIcon = CleanIconStyle::Ring;
            else if (lo == "pulse") t.cleanIcon = CleanIconStyle::Pulse;
            else if (lo == "hex") t.cleanIcon = CleanIconStyle::Hex;
            else t.cleanIcon = CleanIconStyle::Spark;
        } else if (key == "metric_style") {
            const std::string lo = ToLowerAscii(val);
            explicitMetricStyle = true;
            if (lo == "sparkline" || lo == "graph") {
                t.metricStyle = MetricStyle::Sparkline;
                t.showProgressBars = true;
            } else if (lo == "none" || lo == "minimal") {
                t.metricStyle = MetricStyle::None;
                t.showProgressBars = false;
            } else {
                t.metricStyle = MetricStyle::Bars;
                t.showProgressBars = true;
            }
        } else if (key == "clean_position") {
            t.cleanOnRight = (ToLowerAscii(val) == "right");
        } else if (key == "show_progress_bars") {
            t.showProgressBars = ParseBoolAscii(val, t.showProgressBars);
            if (!explicitMetricStyle) {
                t.metricStyle = t.showProgressBars ? MetricStyle::Bars : MetricStyle::None;
            }
        } else if (key == "show_dividers") {
            t.showDividers = ParseBoolAscii(val, t.showDividers);
        } else if (key == "gradient_angle") {
            const std::string lo = ToLowerAscii(val);
            t.horizontalGradient = (lo == "horizontal" || lo == "90" || lo == "left-right");
        } else if (key == "glass_sheen") {
            int parsed = t.glassSheenPct;
            if (TryParseInt(val, parsed)) {
                t.glassSheenPct = std::clamp(parsed, 0, 100);
            }
        } else if (key == "show_ram") {
            t.showRam = ParseBoolAscii(val, t.showRam);
        } else if (key == "show_cpu") {
            t.showCpu = ParseBoolAscii(val, t.showCpu);
        } else if (key == "show_disk") {
            t.showDisk = ParseBoolAscii(val, t.showDisk);
        } else if (key == "ram_label" && !val.empty()) {
            std::wstring w = Utf8ToWide(val);
            if (w.size() > 6) w.resize(6);
            t.ramLabel = std::move(w);
        } else if (key == "cpu_label" && !val.empty()) {
            std::wstring w = Utf8ToWide(val);
            if (w.size() > 6) w.resize(6);
            t.cpuLabel = std::move(w);
        } else if (key == "disk_label" && !val.empty()) {
            std::wstring w = Utf8ToWide(val);
            if (w.size() > 6) w.resize(6);
            t.diskLabel = std::move(w);
        } else if (key == "corner_radius") {
            t.cornerRadius = std::clamp(ParseFloatVal(val, t.cornerRadius), 0.0f, 22.0f);
        } else if (key == "border_width") {
            t.borderWidth = std::clamp(ParseFloatVal(val, t.borderWidth), 0.0f, 3.0f);
        } else if (key == "font_family" && !val.empty()) {
            t.fontFamily = Utf8ToWide(val);
        } else if (key == "bold_values") {
            t.boldValues = ParseBoolAscii(val, t.boldValues);
        } else if (key == "bg_top") {
            ParseHexColor(val, t.bgTop);
        } else if (key == "bg_bottom") {
            ParseHexColor(val, t.bgBottom);
        } else if (key == "tile_bg") {
            ParseHexColor(val, t.tileBg);
        } else if (key == "border_color") {
            ParseHexColor(val, t.borderColor);
        } else if (key == "divider_color") {
            ParseHexColor(val, t.dividerColor);
        } else if (key == "accent") {
            ParseHexColor(val, t.accent);
        } else if (key == "accent_hover") {
            ParseHexColor(val, t.accentHover);
        } else if (key == "label_color") {
            ParseHexColor(val, t.labelColor);
        } else if (key == "text_color") {
            ParseHexColor(val, t.textColor);
        } else if (key == "text_muted") {
            ParseHexColor(val, t.textMuted);
        } else if (key == "ok_color") {
            ParseHexColor(val, t.okColor);
        } else if (key == "warn_color") {
            ParseHexColor(val, t.warnColor);
        } else if (key == "crit_color") {
            ParseHexColor(val, t.critColor);
        } else if (key == "bar_track") {
            ParseHexColor(val, t.barTrack);
        } else if (key == "panel_bg_top") {
            ParseHexColor(val, t.panelBgTop);
        } else if (key == "panel_bg_bottom") {
            ParseHexColor(val, t.panelBgBottom);
        } else if (key == "panel_border") {
            ParseHexColor(val, t.panelBorder);
        }
    }

    if (!t.showRam && !t.showCpu && !t.showDisk) {
        t.showRam = true;
    }

    return t;
}

std::wstring GetThemesDirectoryPath() {
    const std::wstring dir = GetExecutableDir();
    return dir.empty() ? L"themes" : (dir + L"themes");
}

std::vector<Theme> LoadAllThemes() {
    std::vector<Theme> list;
    const std::wstring dir = GetThemesDirectoryPath();
    const std::wstring pattern = dir + L"\\*.ini";

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW(pattern.c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring filename = fd.cFileName;
            if (filename.size() <= 4) continue;
            std::wstring stem = filename.substr(0, filename.size() - 4);
            std::string id = ToLowerAscii(WideToUtf8(stem));
            std::string content = ReadSmallFile(dir + L"\\" + filename, 131072);
            if (!content.empty()) {
                list.push_back(ParseThemeText(id, content));
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    std::sort(list.begin(), list.end(), [](const Theme& a, const Theme& b) {
        // Keep obsidian-glass first as curated default if present
        if (a.id == "obsidian-glass" && b.id != "obsidian-glass") return true;
        if (b.id == "obsidian-glass" && a.id != "obsidian-glass") return false;
        return a.name < b.name;
    });

    if (list.empty()) {
        list.push_back(MakeDefaultTheme());
    }
    return list;
}

std::size_t FindThemeIndexById(const std::vector<Theme>& themes, const std::string& id) {
    const std::string target = ToLowerAscii(id);
    for (std::size_t i = 0; i < themes.size(); ++i) {
        if (themes[i].id == target) return i;
    }
    return 0;
}

} // namespace ramrocket
