#pragma once

#include "config.hpp"
#include "memory_cleaner.hpp"
#include "metrics_math.hpp"
#include "system_metrics.hpp"
#include "theme.hpp"

#include <windows.h>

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
    ToggleWorkingSet,
    ToggleStandby,
    ToggleModified,
    ActionTopmost,
    ActionAutoClean,
    ActionAdmin,
    ActionExit
};

struct WidgetLayout {
    float scale = 1.0f;
    PanelMode mode = PanelMode::Collapsed;
    LayoutStyle layoutStyle = LayoutStyle::Capsule;
    bool openBelow = false;

    int winW = 0;
    int winH = 0;
    int pillOffsetY = 0;

    RectI pillRect{};
    RectI cleanRect{};
    RectI chevronRect{};
    RectI metricRects[3]{};

    RectI panelRect{};
    RectI toastCloseRect{};

    RectI themePrevRect{};
    RectI themeNextRect{};
    RectI themeBarRect{};

    RectI chkWorkingSetRect{};
    RectI chkStandbyRect{};
    RectI chkModifiedRect{};

    RectI btnTopmostRect{};
    RectI btnAutoCleanRect{};
    RectI btnAdminRect{};
    RectI btnExitRect{};
};

struct RenderState {
    SystemSnapshot snapshot{};
    AppConfig config{};
    Theme theme{};
    CleanReport lastClean{};
    bool hasLastClean = false;
    bool isElevated = false;
    bool isCleaning = false;
    int animFrame = 0;
    int themeCount = 1;
    HitZone hovered = HitZone::None;
};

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
    bool RenderToPngFile(const wchar_t* pngPath, const WidgetLayout& layout,
                         const RenderState& state, ColorArgb backdropColor);
    HICON CreateTrayIcon(int ramPercent, const Theme& theme) const;

private:
    void EnsureBackBuffer(int width, int height);
    void ReleaseBackBuffer();

    ULONG_PTR gdiplusToken_ = 0;
    bool gdiplusReady_ = false;

    HDC memDc_ = nullptr;
    HBITMAP dibBmp_ = nullptr;
    HBITMAP oldBmp_ = nullptr;
    void* dibBits_ = nullptr;
    int bufW_ = 0;
    int bufH_ = 0;
};

} // namespace ramrocket
