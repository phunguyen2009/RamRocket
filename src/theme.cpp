#include "theme.hpp"
#include "config.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace ramrocket {

namespace {

std::string TrimStr(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    const auto b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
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

bool ParseBoolVal(const std::string& v, bool fallback) {
    const std::string lo = ToLowerAscii(v);
    if (lo == "1" || lo == "true" || lo == "yes" || lo == "on") return true;
    if (lo == "0" || lo == "false" || lo == "no" || lo == "off") return false;
    return fallback;
}

float ParseFloatVal(const std::string& v, float fallback) {
    char* end = nullptr;
    const float parsed = std::strtof(v.c_str(), &end);
    if (end == v.c_str() || (end && *end != '\0')) return fallback;
    return parsed;
}

std::string ReadSmallFile(const std::wstring& path) {
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return {};

    LARGE_INTEGER sz{};
    std::string data;
    if (GetFileSizeEx(hFile, &sz) && sz.QuadPart > 0 && sz.QuadPart <= 131072) {
        data.resize(static_cast<std::size_t>(sz.QuadPart));
        DWORD readBytes = 0;
        if (ReadFile(hFile, data.data(), static_cast<DWORD>(data.size()), &readBytes, nullptr)) {
            data.resize(readBytes);
        } else {
            data.clear();
        }
    }
    CloseHandle(hFile);
    return data;
}

} // namespace

bool ParseHexColor(const std::string& hex, ColorArgb& out) {
    std::string s = TrimStr(hex);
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

Theme MakeDefaultTheme() {
    return Theme{};
}

Theme ParseThemeText(const std::string& id, const std::string& content) {
    Theme t = MakeDefaultTheme();
    if (!id.empty()) {
        t.id = id;
        t.name = Utf8ToWide(id);
    }

    std::size_t pos = 0;
    while (pos <= content.size()) {
        std::size_t next = content.find('\n', pos);
        std::string line = (next == std::string::npos)
                               ? content.substr(pos)
                               : content.substr(pos, next - pos);
        pos = (next == std::string::npos) ? (content.size() + 1) : (next + 1);

        // Strip UTF-8 BOM if present on first line
        if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }

        line = TrimStr(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        const std::string key = ToLowerAscii(TrimStr(line.substr(0, eq)));
        const std::string val = TrimStr(line.substr(eq + 1));

        if (key == "name" && !val.empty()) {
            t.name = Utf8ToWide(val);
        } else if (key == "author" && !val.empty()) {
            t.author = Utf8ToWide(val);
        } else if (key == "description") {
            t.description = Utf8ToWide(val);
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
            else t.cleanIcon = CleanIconStyle::Spark;
        } else if (key == "clean_position") {
            t.cleanOnRight = (ToLowerAscii(val) == "right");
        } else if (key == "show_progress_bars") {
            t.showProgressBars = ParseBoolVal(val, t.showProgressBars);
        } else if (key == "show_dividers") {
            t.showDividers = ParseBoolVal(val, t.showDividers);
        } else if (key == "corner_radius") {
            t.cornerRadius = std::clamp(ParseFloatVal(val, t.cornerRadius), 0.0f, 22.0f);
        } else if (key == "border_width") {
            t.borderWidth = std::clamp(ParseFloatVal(val, t.borderWidth), 0.0f, 3.0f);
        } else if (key == "font_family" && !val.empty()) {
            t.fontFamily = Utf8ToWide(val);
        } else if (key == "bold_values") {
            t.boldValues = ParseBoolVal(val, t.boldValues);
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

    return t;
}

std::wstring GetThemesDirectoryPath() {
    std::wstring exe = GetExecutablePath();
    const auto slash = exe.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return L"themes";
    return exe.substr(0, slash + 1) + L"themes";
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
            std::string content = ReadSmallFile(dir + L"\\" + filename);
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
