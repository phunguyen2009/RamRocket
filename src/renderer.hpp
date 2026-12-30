// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include "config.hpp"
#include "memory_cleaner.hpp"
#include "metrics_math.hpp"
#include "system_metrics.hpp"
#include "theme.hpp"

#include <windows.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ramrocket {

enum class PanelMode {
    Collapsed,
    Toast,
    Expanded
};

enum class HitZone {
    None,
    PillDrag,
    CleanButton,
    ChevronButton,
    ToastClose,
    ThemePrev,
    ThemeNext,
    SizeDecrease,
    SizeReset,
    SizeIncrease,
    ToggleWorkingSet,
    ToggleStandby,
    ToggleModified,
    TopProc0,
    TopProc1,
    TopProc2,
    TopProc3,
    ActionTopmost,
    ActionAutoClean,
    ActionAdmin,
    ActionExit
};

struct WidgetLayout {
    float scale = 1.0f;
    PanelMode mode = PanelMode::Collapsed;
    bool openBelow = false;

    int winW = 0;
    int winH = 0;
    int pillOffsetY = 0;

    RectI pillRect{};
    RectI cleanRect{};
    RectI chevronRect{};
    int visibleMetricCount = 3;
    int metricIndices[3] = {0, 1, 2};
    RectI metricRects[3]{};

    RectI panelRect{};
    RectI toastCloseRect{};

    RectI themePrevRect{};
    RectI themeNextRect{};
    RectI themeBarRect{};

    RectI sizeBarRect{};
    RectI sizeDecRect{};
    RectI sizeResetRect{};
    RectI sizeIncRect{};

    int drawerMemY = 0;
    int drawerDivY1 = 0;
    int drawerTopProcsY = 0;
    RectI topProcRects[4]{};
    int drawerDivY2 = 0;

    RectI chkWorkingSetRect{};
    RectI chkStandbyRect{};
    RectI chkModifiedRect{};

    RectI btnTopmostRect{};
    RectI btnAutoCleanRect{};
    RectI btnAdminRect{};
    RectI btnExitRect{};
};

struct RenderState {
    static constexpr std::size_t kHistoryLen = 24;

    SystemSnapshot snapshot{};
    AppConfig config{};
    Theme theme{};
    CleanReport lastClean{};
    std::array<std::uint8_t, kHistoryLen> ramHistory{};
    std::array<std::uint8_t, kHistoryLen> cpuHistory{};
    std::array<std::uint8_t, kHistoryLen> diskHistory{};
    std::size_t historyCount = 0;
    bool isElevated = false;
    bool isCleaning = false;
    int animFrame = 0;
    HitZone hovered = HitZone::None;
    std::wstring procFeedbackText;
};

struct ScaledFontSpec {
    int tinyPx = 10;
    int labelPx = 10;
    int bodyPx = 12;
    int compactValPx = 13;
    int valPx = 17;
    int bigPx = 25;
    bool useSemiboldFaceForSmall = false;
    bool downgradeSmallCustomBold = false;
};

ScaledFontSpec ComputeScaledFontSpec(float scale);
ColorArgb ChooseCheckmarkColor(ColorArgb accent);
std::uint32_t CompositeClearTypeMaskPixel(std::uint32_t dstPremul, std::uint32_t maskRgb,
                                          ColorArgb fg, float alphaScale);

struct ThirdMetricView {
    std::wstring label;
    std::wstring compactLabel;
    std::wstring valueText;
    std::wstring trayFragment;
    int sparklinePct = 0;
    ColorArgb valueColor{};
    ColorArgb vizColor{};
};

ThirdMetricView ComputeThirdMetricView(const SystemSnapshot& snap, const AppConfig& cfg, const Theme& theme);
std::uint64_t ComputeRenderFingerprint(const WidgetLayout& layout, const RenderState& state);

WidgetLayout ComputeWidgetLayout(float dpiScale, PanelMode mode, bool openBelow, const Theme& theme);
HitZone HitTestLayout(const WidgetLayout& layout, int x, int y);

class WidgetRenderer {
public:
    WidgetRenderer();
    ~WidgetRenderer();

    WidgetRenderer(const WidgetRenderer&) = delete;
    WidgetRenderer& operator=(const WidgetRenderer&) = delete;

    bool IsInitialized() const { return gdiplusReady_; }
    bool RenderToLayeredWindow(HWND hwnd, int winScreenX, int winScreenY,
                               const WidgetLayout& layout, const RenderState& state);
    HICON CreateTrayIcon(int ramPercent, const Theme& theme, UINT dpi = 0) const;

private:
    struct CachedFonts {
        std::wstring requestedFamily;
        std::wstring resolvedFamily;
        int dpiKey = 0;
        bool boldValues = true;

        HFONT tiny = nullptr;
        HFONT label = nullptr;
        HFONT body = nullptr;
        HFONT bodySemi = nullptr;
        HFONT compactVal = nullptr;
        HFONT val = nullptr;
        HFONT big = nullptr;

        void Release();
        void Ensure(const std::wstring& requested, float scale, bool bold);
    };

    void EnsureBackBuffer(int width, int height);
    void ReleaseBackBuffer();
    void EnsureMaskBuffer(int width, int height);
    void ReleaseMaskBuffer();

    ULONG_PTR gdiplusToken_ = 0;
    bool gdiplusReady_ = false;

    HDC memDc_ = nullptr;
    HBITMAP dibBmp_ = nullptr;
    HBITMAP oldBmp_ = nullptr;
    void* dibBits_ = nullptr;
    int bufW_ = 0;
    int bufH_ = 0;

    HDC maskDc_ = nullptr;
    HBITMAP maskBmp_ = nullptr;
    HBITMAP maskOldBmp_ = nullptr;
    std::uint32_t* maskBits_ = nullptr;
    int maskW_ = 0;
    int maskH_ = 0;

    CachedFonts fonts_{};
};

} // namespace ramrocket
