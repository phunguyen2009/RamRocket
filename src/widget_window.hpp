#pragma once

#include "config.hpp"
#include "memory_cleaner.hpp"
#include "renderer.hpp"
#include "system_metrics.hpp"
#include "theme.hpp"

#include <windows.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

namespace ramrocket {

constexpr wchar_t kWidgetWindowClass[] = L"RamRocketWidgetWindowClass_v1";
constexpr UINT WM_APP_TRAY_ICON = WM_APP + 1;
constexpr UINT WM_APP_CLEAN_DONE = WM_APP + 2;
constexpr UINT WM_APP_BRING_TO_FRONT = WM_APP + 3;

class WidgetWindow {
public:
    WidgetWindow();
    ~WidgetWindow();

    WidgetWindow(const WidgetWindow&) = delete;
    WidgetWindow& operator=(const WidgetWindow&) = delete;

    bool Create(HINSTANCE hInstance);
    void Show();
    int RunMessageLoop();

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void UpdateDpi();
    void ComputeDefaultPositionIfNeeded();
    void ClampPositionAndUpdateLayout();
    void RenderNow();

    void ReloadThemes(bool keepCurrentId);
    void ApplyThemeIndex(std::size_t idx, bool persist);
    void CycleTheme(int delta);

    void OnTimer(UINT_PTR timerId);
    void OnMouseMove(int x, int y);
    void OnMouseLeave();
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnContextMenu(POINT screenPt);
    void OnCommand(UINT cmdId);

    void TriggerClean(bool fromAutoClean);
    void OnCleanFinished(CleanReport* report);

    void InitTrayIcon();
    void UpdateTrayIcon(bool forceIconRefresh = false);
    void RemoveTrayIcon();
    void ApplyTopmostStyle();

    HWND hwnd_ = nullptr;
    HINSTANCE hInstance_ = nullptr;
    float dpiScale_ = 1.0f;

    SystemMetricsCollector collector_;
    WidgetRenderer renderer_;
    AppConfig config_;
    std::vector<Theme> themes_;
    std::size_t activeThemeIdx_ = 0;
    RenderState state_;
    WidgetLayout layout_;
    PanelMode panelMode_ = PanelMode::Collapsed;
    bool openBelow_ = false;
    bool widgetVisible_ = true;

    int pillScreenX_ = 0;
    int pillScreenY_ = 0;
    int winScreenX_ = 0;
    int winScreenY_ = 0;

    bool dragging_ = false;
    POINT dragStartCursor_{};
    int dragStartPillX_ = 0;
    int dragStartPillY_ = 0;
    bool trackingMouse_ = false;

    std::atomic<bool> cleaning_{false};
    std::thread cleanThread_;
    std::chrono::steady_clock::time_point lastAutoCleanTime_{};
    bool hasAutoCleanedOnce_ = false;

    HICON trayIcon_ = nullptr;
    int lastTrayPct_ = -1;
    bool trayAdded_ = false;
    UINT taskbarCreatedMsg_ = 0;
};

} // namespace ramrocket
