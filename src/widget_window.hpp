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

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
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
    float EffectiveScaleForWorkArea(const RECT& work, PanelMode mode) const;
    void SetScalePct(int newScalePct);
    void ComputeDefaultPositionIfNeeded();
    void ClampPositionAndUpdateLayout();
    void RenderNow(bool force = false);

    void ReloadThemes(bool keepCurrentId);
    void ApplyThemeIndex(std::size_t idx, bool persist);
    void CycleTheme(int delta);
    void SyncSystemTheme(bool persistIfChanged);
    bool QueryFullscreenActive() const;
    void UpdateFullscreenAutoHide(bool fullscreenActive);

    void OnTimer(UINT_PTR timerId);
    void OnMouseMove(int x, int y);
    void OnMouseLeave();
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnMouseWheel(short delta, WPARAM keys);
    void OnKeyDown(WPARAM vk);
    void OnContextMenu(POINT screenPt);
    void OnProcessContextMenu(POINT screenPt, const ProcessRamEntry& entry);
    void OnCommand(UINT cmdId);

    void TriggerClean(bool fromAutoClean = false);
    void OnCleanFinished();
    void TriggerProcessTrim(const ProcessRamEntry& entry);
    void OnProcessTrimFinished();
    void ToggleExcludeProcess(const std::string& procKey);
    void TriggerUpdateCheck();
    void OnUpdateCheckFinished();
    void CopyDiagnosticsToClipboard();

    void StartThemeWatcher();
    void StopThemeWatcher();
    void ApplyGlobalHotkey();

    void PushHistorySample(const SystemSnapshot& snap);
    std::wstring BuildTrayTooltip() const;
    void ShowTrayBalloon(const wchar_t* title, const wchar_t* body);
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
    bool cleanTriggeredByAuto_ = false;
    CleanReport pendingCleanReport_{};
    std::thread cleanThread_;
    bool checkingUpdates_ = false;
    UpdateCheckResult pendingUpdateResult_{};
    std::shared_ptr<UpdateCancelState> updateCancel_;
    std::thread updateThread_;
    HWND lastExternalFg_ = nullptr;
    HANDLE themeWatchStopEvent_ = nullptr;
    std::atomic<bool> themeWatchActive_{false};
    std::thread themeWatchThread_;
    bool hotkeyRegistered_ = false;
    std::string activeHotkeyLabel_ = "Ctrl+Alt+R";
    AutoCleanPolicy autoCleanPolicy_{};
    bool startupTaskCached_ = false;
    unsigned int topProcTick_ = 0;

    std::uint64_t lastRenderHash_ = 0;
    bool hasRenderedOnce_ = false;

    HICON trayIcon_ = nullptr;
    int lastTrayRam_ = -1;
    std::wstring lastTrayTip_;
    ULONGLONG lastTrayShowTick_ = 0;
    bool trayAdded_ = false;
    UINT taskbarCreatedMsg_ = 0;
};

} // namespace ramrocket
