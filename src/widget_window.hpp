// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include "config.hpp"
#include "memory_cleaner.hpp"
#include "platform_tasks.hpp"
#include "renderer.hpp"
#include "system_metrics.hpp"
#include "theme.hpp"

#include <windows.h>

#include <chrono>
#include <memory>
#include <thread>
#include <vector>

namespace ramrocket {

constexpr wchar_t kWidgetWindowClass[] = L"RamRocketWidgetWindowClass_v1";
constexpr UINT WM_APP_TRAY_ICON = WM_APP + 1;
constexpr UINT WM_APP_CLEAN_DONE = WM_APP + 2;
constexpr UINT WM_APP_BRING_TO_FRONT = WM_APP + 3;
constexpr UINT WM_APP_THEMES_CHANGED = WM_APP + 4;
constexpr UINT WM_APP_PROC_TRIM_DONE = WM_APP + 5;
constexpr UINT WM_APP_UPDATE_DONE = WM_APP + 6;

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
    float EffectiveScale() const;
    void SetScalePct(int newScalePct);
    void ComputeDefaultPositionIfNeeded();
    void ClampPositionAndUpdateLayout();
    void RenderNow();

    void ReloadThemes(bool keepCurrentId);
    void ApplyThemeIndex(std::size_t idx, bool persist);
    void CycleTheme(int delta);
    void SyncSystemTheme(bool persistIfChanged);
    void UpdateFullscreenAutoHide();

    void OnTimer(UINT_PTR timerId);
    void OnMouseMove(int x, int y);
    void OnMouseLeave();
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnMouseWheel(short delta, WPARAM keys);
    void OnContextMenu(POINT screenPt);
    void OnProcessContextMenu(POINT screenPt, const ProcessRamEntry& entry);
    void OnCommand(UINT cmdId);

    void TriggerClean();
    void OnCleanFinished();
    void TriggerProcessTrim(const ProcessRamEntry& entry);
    void OnProcessTrimFinished();
    void ToggleExcludeProcess(const std::string& procKey);
    void TriggerUpdateCheck();
    void OnUpdateCheckFinished();

    void StartThemeWatcher();
    void StopThemeWatcher();
    void ApplyGlobalHotkey();

    void PushHistorySample(const SystemSnapshot& snap);
    void InitTrayIcon();
    void UpdateTrayIcon(bool forceIconRefresh = false);
    void RemoveTrayIcon();
    void ApplyTopmostStyle();
    void ApplyClickThroughStyle();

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
    bool hiddenByFullscreen_ = false;

    int pillScreenX_ = 0;
    int pillScreenY_ = 0;
    int winScreenX_ = 0;
    int winScreenY_ = 0;

    bool dragging_ = false;
    POINT dragStartCursor_{};
    int dragStartPillX_ = 0;
    int dragStartPillY_ = 0;
    bool trackingMouse_ = false;
    int wheelAccum_ = 0;

    bool cleaning_ = false;
    CleanReport pendingCleanReport_{};
    std::wstring pendingProcTrimName_;
    std::thread cleanThread_;
    bool checkingUpdates_ = false;
    UpdateCheckResult pendingUpdateResult_{};
    std::shared_ptr<UpdateCancelState> updateCancel_;
    std::thread updateThread_;
    HWND lastExternalFg_ = nullptr;
    HANDLE themeWatchStopEvent_ = nullptr;
    std::thread themeWatchThread_;
    bool hotkeyRegistered_ = false;
    std::chrono::steady_clock::time_point lastAutoCleanTime_{};
    bool hasAutoCleanedOnce_ = false;

    HICON trayIcon_ = nullptr;
    int lastTrayRam_ = -1;
    int lastTrayCpu_ = -1;
    std::uint64_t lastTrayThird_ = static_cast<std::uint64_t>(-1);
    ULONGLONG lastTrayShowTick_ = 0;
    bool trayAdded_ = false;
    UINT taskbarCreatedMsg_ = 0;
};

} // namespace ramrocket
