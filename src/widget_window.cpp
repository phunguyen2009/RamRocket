// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "widget_window.hpp"

#include <shellapi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace ramrocket {

namespace {

constexpr UINT_PTR kTimerMetrics = 1;
constexpr UINT_PTR kTimerToast = 2;
constexpr UINT_PTR kTimerAnim = 3;
constexpr UINT_PTR kTimerThemesDebounce = 4;
constexpr UINT_PTR kTimerProcFeedback = 5;

constexpr UINT kTrayIconId = 1001;
constexpr UINT kAppIconResId = 101;
constexpr int kHotkeyCleanId = 1;

constexpr UINT kCmdCleanNow = 2001;
constexpr UINT kCmdToggleVisible = 2002;
constexpr UINT kCmdToggleTopmost = 2003;
constexpr UINT kCmdToggleLockPos = 2004;
constexpr UINT kCmdToggleStartup = 2005;
constexpr UINT kCmdResetPosition = 2006;
constexpr UINT kCmdRestartAdmin = 2007;
constexpr UINT kCmdReloadThemes = 2008;
constexpr UINT kCmdOpenThemesFolder = 2009;
constexpr UINT kCmdExit = 2010;
constexpr UINT kCmdToggleHotkey = 2011;
constexpr UINT kCmdToggleFollowTheme = 2012;
constexpr UINT kCmdToggleAutoHideFs = 2013;
constexpr UINT kCmdToggleClickThrough = 2014;
constexpr UINT kCmdToggleSkipForeground = 2015;
constexpr UINT kCmdCheckUpdates = 2016;
constexpr UINT kCmdCopyDiagnostics = 2017;
constexpr UINT kCmdClearExcludes = 2018;

constexpr UINT kCmdOpacity100 = 2100;
constexpr UINT kCmdOpacity90 = 2101;
constexpr UINT kCmdOpacity80 = 2102;
constexpr UINT kCmdOpacity65 = 2103;
constexpr UINT kCmdOpacity50 = 2104;

constexpr UINT kCmdSizeDec = 2120;
constexpr UINT kCmdSizeInc = 2121;
constexpr UINT kCmdSizePresetBase = 2130;
constexpr int kSizePresets[] = {75, 85, 100, 115, 130, 150, 175, 200};

constexpr UINT kCmdAutoOff = 2150;
constexpr UINT kCmdAutoThresholdBase = 2151;
constexpr int kAutoCleanThresholds[] = {75, 80, 85, 90, 95};

constexpr UINT kCmdMetricDisk = 2170;
constexpr UINT kCmdMetricGpu = 2171;
constexpr UINT kCmdMetricNet = 2172;

constexpr UINT kCmdThemeBase = 2200;
constexpr UINT kCmdThemeMax = 2327;

constexpr UINT kCmdExcludeRemoveBase = 2350;
constexpr UINT kCmdExcludeRemoveMax = 2381;

constexpr UINT kCmdProcTrim = 2401;
constexpr UINT kCmdProcToggleExclude = 2402;
constexpr UINT kCmdProcKill = 2403;

using GetDpiForWindowFn = UINT(WINAPI*)(HWND);

float QueryWindowDpiScale(HWND hwnd) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        auto fn = reinterpret_cast<GetDpiForWindowFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "GetDpiForWindow")));
        if (fn && hwnd) {
            const UINT dpi = fn(hwnd);
            if (dpi >= 96 && dpi <= 480) {
                return static_cast<float>(dpi) / 96.0f;
            }
        }
    }
    HDC hdc = GetDC(hwnd);
    const int dpi = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(hwnd, hdc);
    return (dpi >= 96 && dpi <= 480) ? (static_cast<float>(dpi) / 96.0f) : 1.0f;
}

RECT GetWorkAreaForPoint(int x, int y) {
    POINT pt{x, y};
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (mon && GetMonitorInfoW(mon, &mi)) {
        return mi.rcWork;
    }
    RECT rc{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0);
    return rc;
}

std::wstring EscapeMenuText(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) {
        if (c == L'&') out += L"&&";
        else out += c;
    }
    return out;
}

void FlushSystemMenuTheme() {
    HMODULE uxtheme = GetModuleHandleW(L"uxtheme.dll");
    if (!uxtheme) return;
    using FlushMenuThemesFn = void(WINAPI*)();
    auto flushMenus = reinterpret_cast<FlushMenuThemesFn>(
        reinterpret_cast<void*>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(136))));
    if (flushMenus) flushMenus();
}

} // namespace

WidgetWindow::WidgetWindow() {
    config_ = LoadConfig();
    state_.config = config_;
    state_.isElevated = IsProcessElevated();
    collector_.SetThirdMetricMode(config_.thirdMetric);
    ReloadThemes(true);
    taskbarCreatedMsg_ = RegisterWindowMessageW(L"TaskbarCreated");
}

WidgetWindow::~WidgetWindow() {
    StopThemeWatcher();
    if (updateCancel_) {
        updateCancel_->Cancel();
    }
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }
    if (updateThread_.joinable()) {
        updateThread_.join();
    }
    RemoveTrayIcon();
    if (trayIcon_) {
        DestroyIcon(trayIcon_);
        trayIcon_ = nullptr;
    }
}

void WidgetWindow::ReloadThemes(bool keepCurrentId) {
    std::string targetId = keepCurrentId ? config_.themeId : std::string("obsidian-glass");
    if (keepCurrentId && config_.followSystemTheme) {
        targetId = SelectThemeForSystemMode(config_, IsSystemLightTheme());
    }
    themes_ = LoadAllThemes();
    activeThemeIdx_ = FindThemeIndexById(themes_, targetId);
    state_.theme = themes_[activeThemeIdx_];
    config_.themeId = state_.theme.id;
}

void WidgetWindow::ApplyThemeIndex(std::size_t idx, bool persist) {
    if (themes_.empty()) return;
    activeThemeIdx_ = idx % themes_.size();
    state_.theme = themes_[activeThemeIdx_];
    config_.themeId = state_.theme.id;
    if (IsLightTheme(state_.theme)) {
        config_.lightThemeId = state_.theme.id;
    } else {
        config_.darkThemeId = state_.theme.id;
    }
    if (persist) {
        SaveConfig(config_);
    }
    ClampPositionAndUpdateLayout();
    UpdateTrayIcon(true);
    RenderNow(true);
}

void WidgetWindow::SyncSystemTheme(bool persistIfChanged) {
    if (!config_.followSystemTheme || themes_.empty()) return;
    const std::string desired = SelectThemeForSystemMode(config_, IsSystemLightTheme());
    const std::size_t nextIdx = FindThemeIndexById(themes_, desired);
    if (nextIdx != activeThemeIdx_) {
        ApplyThemeIndex(nextIdx, persistIfChanged);
    }
}

bool WidgetWindow::QueryFullscreenActive() const {
    QUERY_USER_NOTIFICATION_STATE quns = QUNS_ACCEPTS_NOTIFICATIONS;
    return SUCCEEDED(SHQueryUserNotificationState(&quns)) &&
           ShouldAutoHideForNotificationState(static_cast<int>(quns));
}

void WidgetWindow::UpdateFullscreenAutoHide(bool fullscreenActive) {
    if (!hwnd_) return;
    if (!config_.autoHideFullscreen || !widgetVisible_) {
        if (hiddenByFullscreen_) {
            hiddenByFullscreen_ = false;
            if (widgetVisible_) {
                ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
                ApplyTopmostStyle();
                RenderNow(true);
            }
        }
        return;
    }
    if (dragging_ || panelMode_ == PanelMode::Expanded) {
        return;
    }
    if (fullscreenActive && !hiddenByFullscreen_) {
        hiddenByFullscreen_ = true;
        ShowWindow(hwnd_, SW_HIDE);
    } else if (!fullscreenActive && hiddenByFullscreen_) {
        hiddenByFullscreen_ = false;
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
        ApplyTopmostStyle();
        RenderNow(true);
    }
}

void WidgetWindow::CycleTheme(int delta) {
    if (themes_.size() <= 1) return;
    const int count = static_cast<int>(themes_.size());
    const int cur = static_cast<int>(activeThemeIdx_ % themes_.size());
    const int next = ((cur + (delta % count)) + count) % count;
    ApplyThemeIndex(static_cast<std::size_t>(next), true);
}

bool WidgetWindow::Create(HINSTANCE hInstance) {
    hInstance_ = hInstance;
    if (!renderer_.IsInitialized()) {
        return false;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &WidgetWindow::StaticWndProc;
    wc.hInstance = hInstance_;
    wc.hIcon = static_cast<HICON>(LoadImageW(
        hInstance_, MAKEINTRESOURCEW(kAppIconResId), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR | LR_SHARED));
    wc.hIconSm = static_cast<HICON>(LoadImageW(
        hInstance_, MAKEINTRESOURCEW(kAppIconResId), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR | LR_SHARED));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWidgetWindowClass;
    RegisterClassExW(&wc);

    const DWORD exStyle = ApplyClickThroughExStyle(
        WS_EX_LAYERED | WS_EX_TOOLWINDOW | (config_.alwaysOnTop ? WS_EX_TOPMOST : 0),
        config_.clickThrough);

    hwnd_ = CreateWindowExW(
        exStyle,
        kWidgetWindowClass,
        L"RamRocket",
        WS_POPUP,
        0, 0, 10, 10,
        nullptr,
        nullptr,
        hInstance_,
        this);

    if (!hwnd_) {
        return false;
    }

    // Allow medium-integrity Explorer / second-instance messages when running elevated.
    ChangeWindowMessageFilterEx(hwnd_, WM_APP_BRING_TO_FRONT, MSGFLT_ALLOW, nullptr);
    if (taskbarCreatedMsg_ != 0) {
        ChangeWindowMessageFilterEx(hwnd_, taskbarCreatedMsg_, MSGFLT_ALLOW, nullptr);
    }

    UpdateDpi();
    ComputeDefaultPositionIfNeeded();
    state_.snapshot = collector_.Sample(false);
    PushHistorySample(state_.snapshot);
    ClampPositionAndUpdateLayout();
    startupTaskCached_ = IsElevatedStartupTaskEnabled(GetExecutablePath());
    InitTrayIcon();
    ApplyGlobalHotkey();
    StartThemeWatcher();
    RenderNow(true);

    SetTimer(hwnd_, kTimerMetrics, 1000, nullptr);
    return true;
}

void WidgetWindow::Show() {
    if (!hwnd_) return;
    widgetVisible_ = true;
    hiddenByFullscreen_ = false;
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    SetWindowPos(hwnd_, config_.alwaysOnTop ? HWND_TOPMOST : HWND_TOP,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    RenderNow(true);
}

int WidgetWindow::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK WidgetWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    WidgetWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<WidgetWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<WidgetWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT WidgetWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    if (taskbarCreatedMsg_ != 0 && msg == taskbarCreatedMsg_) {
        trayAdded_ = false;
        InitTrayIcon();
        return 0;
    }

    switch (msg) {
        case WM_TIMER:
            OnTimer(wParam);
            return 0;

        case WM_MOUSEMOVE:
            OnMouseMove(static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)));
            return 0;

        case WM_MOUSELEAVE:
            OnMouseLeave();
            return 0;

        case WM_LBUTTONDOWN:
            OnLButtonDown(static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)));
            return 0;

        case WM_LBUTTONUP:
            OnLButtonUp(static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)));
            return 0;

        case WM_MOUSEWHEEL:
            OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam), GET_KEYSTATE_WPARAM(wParam));
            return 0;

        case WM_KEYDOWN:
            OnKeyDown(wParam);
            return 0;

        case WM_ACTIVATE:
            if (LOWORD(wParam) != WA_INACTIVE) {
                HWND prevFg = reinterpret_cast<HWND>(lParam);
                if (prevFg && prevFg != hwnd_) {
                    lastExternalFg_ = prevFg;
                }
            }
            return 0;

        case WM_CAPTURECHANGED:
            if (dragging_) {
                dragging_ = false;
                config_.hasSavedPosition = true;
                config_.pillX = pillScreenX_;
                config_.pillY = pillScreenY_;
                SaveConfig(config_);
            }
            return 0;

        case WM_RBUTTONUP: {
            POINT pt{};
            GetCursorPos(&pt);
            const int cx = static_cast<short>(LOWORD(lParam));
            const int cy = static_cast<short>(HIWORD(lParam));
            if (panelMode_ == PanelMode::Expanded) {
                const HitZone hz = HitTestLayout(layout_, cx, cy);
                int procIdx = -1;
                if (hz == HitZone::TopProc0) procIdx = 0;
                else if (hz == HitZone::TopProc1) procIdx = 1;
                else if (hz == HitZone::TopProc2) procIdx = 2;
                else if (hz == HitZone::TopProc3) procIdx = 3;
                if (procIdx >= 0 && static_cast<std::size_t>(procIdx) < state_.snapshot.topProcesses.size()) {
                    const ProcessRamEntry entry = state_.snapshot.topProcesses[static_cast<std::size_t>(procIdx)];
                    OnProcessContextMenu(pt, entry);
                    return 0;
                }
            }
            OnContextMenu(pt);
            return 0;
        }

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                bool clickable = (state_.hovered != HitZone::None && state_.hovered != HitZone::PillDrag);
                if (state_.hovered == HitZone::TopProc0 && state_.snapshot.topProcesses.size() < 1) clickable = false;
                if (state_.hovered == HitZone::TopProc1 && state_.snapshot.topProcesses.size() < 2) clickable = false;
                if (state_.hovered == HitZone::TopProc2 && state_.snapshot.topProcesses.size() < 3) clickable = false;
                if (state_.hovered == HitZone::TopProc3 && state_.snapshot.topProcesses.size() < 4) clickable = false;
                SetCursor(LoadCursorW(nullptr, clickable ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;

        case WM_DPICHANGED: {
            const UINT newDpi = HIWORD(wParam);
            if (newDpi >= 96 && newDpi <= 480) {
                dpiScale_ = static_cast<float>(newDpi) / 96.0f;
                ClampPositionAndUpdateLayout();
                UpdateTrayIcon(true);
                RenderNow(true);
            }
            return 0;
        }

        case WM_DISPLAYCHANGE:
            ClampPositionAndUpdateLayout();
            RenderNow(true);
            return 0;

        case WM_SETTINGCHANGE:
            if (lParam != 0 && _wcsicmp(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet") == 0) {
                FlushSystemMenuTheme();
                SyncSystemTheme(true);
            }
            return 0;

        case WM_COMMAND:
            OnCommand(LOWORD(wParam));
            return 0;

        case WM_APP_TRAY_ICON:
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                POINT pt{};
                GetCursorPos(&pt);
                OnContextMenu(pt);
            } else if (lParam == WM_LBUTTONDBLCLK) {
                if (!widgetVisible_) {
                    Show();
                    lastTrayShowTick_ = GetTickCount64();
                } else if (GetTickCount64() - lastTrayShowTick_ > GetDoubleClickTime()) {
                    TriggerClean();
                }
            } else if (lParam == WM_LBUTTONUP) {
                if (!widgetVisible_) {
                    Show();
                    lastTrayShowTick_ = GetTickCount64();
                } else {
                    SetWindowPos(hwnd_, config_.alwaysOnTop ? HWND_TOPMOST : HWND_TOP,
                                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                }
            }
            return 0;

        case WM_HOTKEY:
            if (static_cast<int>(wParam) == kHotkeyCleanId) {
                TriggerClean();
            }
            return 0;

        case WM_APP_CLEAN_DONE:
            OnCleanFinished();
            return 0;

        case WM_APP_PROC_TRIM_DONE:
            OnProcessTrimFinished();
            return 0;

        case WM_APP_UPDATE_DONE:
            OnUpdateCheckFinished();
            return 0;

        case WM_APP_THEMES_CHANGED:
            SetTimer(hwnd_, kTimerThemesDebounce, 200, nullptr);
            return 0;

        case WM_APP_BRING_TO_FRONT:
            Show();
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd_, kTimerMetrics);
            KillTimer(hwnd_, kTimerToast);
            KillTimer(hwnd_, kTimerAnim);
            KillTimer(hwnd_, kTimerThemesDebounce);
            KillTimer(hwnd_, kTimerProcFeedback);
            if (hotkeyRegistered_) {
                UnregisterHotKey(hwnd_, kHotkeyCleanId);
                hotkeyRegistered_ = false;
            }
            StopThemeWatcher();
            if (updateCancel_) {
                updateCancel_->Cancel();
            }
            if (cleanThread_.joinable()) {
                cleanThread_.join();
            }
            if (updateThread_.joinable()) {
                updateThread_.join();
            }
            RemoveTrayIcon();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, msg, wParam, lParam);
}

void WidgetWindow::UpdateDpi() {
    dpiScale_ = QueryWindowDpiScale(hwnd_);
}

float WidgetWindow::EffectiveScale() const {
    const float userScale = static_cast<float>(std::clamp(config_.scalePct, 65, 200)) / 100.0f;
    return dpiScale_ * userScale;
}

float WidgetWindow::EffectiveScaleForWorkArea(const RECT& work, PanelMode mode) const {
    const int workH = static_cast<int>(work.bottom - work.top);
    const float pillLogicalH = (state_.theme.layout == LayoutStyle::Compact)
                                   ? 34.0f
                                   : ((state_.theme.layout == LayoutStyle::Cards) ? 52.0f : 50.0f);
    float maxLogicalH = pillLogicalH + 4.0f;
    if (mode == PanelMode::Expanded) {
        maxLogicalH += 6.0f + 358.0f;
    } else if (mode == PanelMode::Toast) {
        maxLogicalH += 6.0f + 94.0f;
    }
    return ClampEffectiveScaleForWorkArea(dpiScale_, config_.scalePct, maxLogicalH, workH, 16);
}

void WidgetWindow::SetScalePct(int newScalePct) {
    const int clamped = std::clamp(newScalePct, 65, 200);
    if (clamped == config_.scalePct) return;
    config_.scalePct = clamped;
    SaveConfig(config_);
    ClampPositionAndUpdateLayout();
    RenderNow(true);
}

void WidgetWindow::ComputeDefaultPositionIfNeeded() {
    const float sc = EffectiveScale();
    const WidgetLayout collapsed = ComputeWidgetLayout(sc, PanelMode::Collapsed, false, state_.theme);
    if (config_.hasSavedPosition) {
        pillScreenX_ = config_.pillX;
        pillScreenY_ = config_.pillY;
        return;
    }
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int margin = static_cast<int>(18.0f * sc);
    pillScreenX_ = work.right - collapsed.winW - margin;
    pillScreenY_ = work.bottom - collapsed.winH - margin;
}

void WidgetWindow::ClampPositionAndUpdateLayout() {
    const RECT initialWork = GetWorkAreaForPoint(pillScreenX_, pillScreenY_);
    const float sc = EffectiveScaleForWorkArea(initialWork, panelMode_);
    const WidgetLayout probe = ComputeWidgetLayout(sc, panelMode_, false, state_.theme);
    const RECT work = GetWorkAreaForPoint(pillScreenX_ + probe.winW / 2, pillScreenY_ + probe.pillRect.h / 2);
    const float finalSc = EffectiveScaleForWorkArea(work, panelMode_);
    const WidgetLayout finalProbe = (finalSc == sc) ? probe : ComputeWidgetLayout(finalSc, panelMode_, false, state_.theme);
    const int finalPanelNeededH = finalProbe.winH - finalProbe.pillRect.h;

    const ClampedPosition clamped = ClampPillToWorkArea(
        pillScreenX_, pillScreenY_,
        finalProbe.winW, finalProbe.pillRect.h,
        finalPanelNeededH,
        work.left, work.top, work.right, work.bottom,
        dragging_ ? 12 : 0);

    pillScreenX_ = clamped.x;
    pillScreenY_ = clamped.y;
    openBelow_ = clamped.openPanelBelow;

    layout_ = ComputeWidgetLayout(finalSc, panelMode_, openBelow_, state_.theme);
    winScreenX_ = pillScreenX_;
    winScreenY_ = ClampWindowYToWorkArea(pillScreenY_, layout_.pillOffsetY, layout_.winH,
                                         work.top, work.bottom);
}

void WidgetWindow::RenderNow(bool force) {
    if (!hwnd_ || !widgetVisible_ || hiddenByFullscreen_) return;
    state_.config = config_;
    const std::uint64_t nextHash = ComputeRenderFingerprint(layout_, state_);
    if (!force && hasRenderedOnce_ && nextHash == lastRenderHash_) {
        return;
    }
    if (renderer_.RenderToLayeredWindow(hwnd_, winScreenX_, winScreenY_, layout_, state_)) {
        lastRenderHash_ = nextHash;
        hasRenderedOnce_ = true;
    }
}

void WidgetWindow::OnTimer(UINT_PTR timerId) {
    if (timerId == kTimerMetrics) {
        const bool fullscreenActive = QueryFullscreenActive();
        UpdateFullscreenAutoHide(fullscreenActive);
        const bool effectivelyVisible = widgetVisible_ && !hiddenByFullscreen_;
        const bool expandedVisible = (panelMode_ == PanelMode::Expanded) && effectivelyVisible;
        const bool refreshTopProcs = expandedVisible && ((topProcTick_++ % 2u) == 0u);
        const auto prevTopProcs = state_.snapshot.topProcesses;
        state_.snapshot = collector_.Sample(refreshTopProcs);
        if (expandedVisible && !refreshTopProcs) {
            state_.snapshot.topProcesses = prevTopProcs;
        }
        PushHistorySample(state_.snapshot);
        UpdateTrayIcon(false);
        RenderNow();

        const auto nowSec = std::chrono::duration_cast<std::chrono::seconds>(
                                std::chrono::steady_clock::now().time_since_epoch())
                                .count();
        if (autoCleanPolicy_.ShouldTrigger(config_.autoCleanEnabled, cleaning_, fullscreenActive,
                                           state_.snapshot.ramPercent, config_.autoCleanThresholdPct, nowSec)) {
            TriggerClean(true);
        }
    } else if (timerId == kTimerToast) {
        KillTimer(hwnd_, kTimerToast);
        if (panelMode_ == PanelMode::Toast) {
            panelMode_ = PanelMode::Collapsed;
            state_.hovered = HitZone::None;
            ClampPositionAndUpdateLayout();
            RenderNow(true);
        }
    } else if (timerId == kTimerAnim) {
        if (cleaning_) {
            state_.animFrame = (state_.animFrame + 1) % 60;
            RenderNow();
        } else {
            KillTimer(hwnd_, kTimerAnim);
        }
    } else if (timerId == kTimerThemesDebounce) {
        KillTimer(hwnd_, kTimerThemesDebounce);
        ReloadThemes(true);
        ClampPositionAndUpdateLayout();
        UpdateTrayIcon(true);
        RenderNow(true);
    } else if (timerId == kTimerProcFeedback) {
        KillTimer(hwnd_, kTimerProcFeedback);
        state_.procFeedbackText.clear();
        RenderNow();
    }
}

void WidgetWindow::OnMouseMove(int x, int y) {
    if (dragging_) {
        POINT cur{};
        GetCursorPos(&cur);
        pillScreenX_ = dragStartPillX_ + (cur.x - dragStartCursor_.x);
        pillScreenY_ = dragStartPillY_ + (cur.y - dragStartCursor_.y);
        const bool prevOpenBelow = openBelow_;
        const int prevWinW = layout_.winW;
        const int prevWinH = layout_.winH;
        ClampPositionAndUpdateLayout();
        if (openBelow_ == prevOpenBelow && layout_.winW == prevWinW && layout_.winH == prevWinH) {
            SetWindowPos(hwnd_, nullptr, winScreenX_, winScreenY_, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        } else {
            RenderNow();
        }
        return;
    }

    if (!trackingMouse_) {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd_;
        TrackMouseEvent(&tme);
        trackingMouse_ = true;
    }

    const HitZone hz = HitTestLayout(layout_, x, y);
    if (hz != state_.hovered) {
        state_.hovered = hz;
        RenderNow();
    }
}

void WidgetWindow::OnMouseLeave() {
    trackingMouse_ = false;
    wheelAccum_ = 0;
    if (state_.hovered != HitZone::None) {
        state_.hovered = HitZone::None;
        RenderNow();
    }
}

void WidgetWindow::OnLButtonDown(int x, int y) {
    const HitZone hz = HitTestLayout(layout_, x, y);
    state_.hovered = hz;

    switch (hz) {
        case HitZone::CleanButton:
            TriggerClean();
            break;

        case HitZone::ChevronButton:
            KillTimer(hwnd_, kTimerToast);
            panelMode_ = (panelMode_ == PanelMode::Expanded) ? PanelMode::Collapsed : PanelMode::Expanded;
            if (panelMode_ == PanelMode::Expanded) {
                topProcTick_ = 1;
                collector_.SampleInstantMemory(state_.snapshot, true);
            }
            ClampPositionAndUpdateLayout();
            RenderNow(true);
            break;

        case HitZone::ToastClose:
            KillTimer(hwnd_, kTimerToast);
            panelMode_ = PanelMode::Collapsed;
            state_.hovered = HitZone::None;
            ClampPositionAndUpdateLayout();
            RenderNow();
            break;

        case HitZone::ThemePrev:
            CycleTheme(-1);
            break;

        case HitZone::ThemeNext:
            CycleTheme(1);
            break;

        case HitZone::SizeDecrease:
            SetScalePct(config_.scalePct - 5);
            break;

        case HitZone::SizeReset:
            SetScalePct(100);
            break;

        case HitZone::SizeIncrease:
            SetScalePct(config_.scalePct + 5);
            break;

        case HitZone::ToggleWorkingSet:
            config_.trimWorkingSets = !config_.trimWorkingSets;
            SaveConfig(config_);
            RenderNow();
            break;

        case HitZone::ToggleStandby:
            config_.purgeStandbyList = !config_.purgeStandbyList;
            SaveConfig(config_);
            RenderNow();
            break;

        case HitZone::ToggleModified:
            config_.flushModifiedList = !config_.flushModifiedList;
            SaveConfig(config_);
            RenderNow();
            break;

        case HitZone::TopProc0:
        case HitZone::TopProc1:
        case HitZone::TopProc2:
        case HitZone::TopProc3: {
            const std::size_t idx = (hz == HitZone::TopProc0) ? 0
                                    : (hz == HitZone::TopProc1 ? 1 : (hz == HitZone::TopProc2 ? 2 : 3));
            if (idx < state_.snapshot.topProcesses.size()) {
                TriggerProcessTrim(state_.snapshot.topProcesses[idx]);
            }
            break;
        }

        case HitZone::ActionTopmost:
            config_.alwaysOnTop = !config_.alwaysOnTop;
            SaveConfig(config_);
            ApplyTopmostStyle();
            RenderNow();
            break;

        case HitZone::ActionAutoClean:
            config_.autoCleanEnabled = !config_.autoCleanEnabled;
            autoCleanPolicy_.Reset();
            SaveConfig(config_);
            RenderNow();
            break;

        case HitZone::ActionAdmin:
            if (!state_.isElevated) {
                if (RestartProcessElevated(hwnd_)) {
                    DestroyWindow(hwnd_);
                }
            }
            break;

        case HitZone::ActionExit:
            DestroyWindow(hwnd_);
            break;

        case HitZone::PillDrag:
            if (!config_.lockPosition) {
                dragging_ = true;
                GetCursorPos(&dragStartCursor_);
                dragStartPillX_ = pillScreenX_;
                dragStartPillY_ = pillScreenY_;
                SetCapture(hwnd_);
            }
            break;

        case HitZone::None:
            break;
    }
}

void WidgetWindow::OnLButtonUp(int /*x*/, int /*y*/) {
    if (dragging_) {
        dragging_ = false;
        ReleaseCapture();
        config_.hasSavedPosition = true;
        config_.pillX = pillScreenX_;
        config_.pillY = pillScreenY_;
        SaveConfig(config_);
    }
}

void WidgetWindow::OnMouseWheel(short delta, WPARAM keys) {
    const bool ctrlHeld = ((keys & MK_CONTROL) != 0) || ((GetKeyState(VK_CONTROL) & 0x8000) != 0);
    if (!ctrlHeld || delta == 0) {
        wheelAccum_ = 0;
        return;
    }
    const WheelStepResult res = AccumulateWheelSteps(wheelAccum_, static_cast<int>(delta), WHEEL_DELTA);
    wheelAccum_ = res.newAccum;
    if (res.steps != 0) {
        SetScalePct(config_.scalePct + res.steps * 5);
    }
}

void WidgetWindow::OnKeyDown(WPARAM vk) {
    if (vk == VK_ESCAPE) {
        if (panelMode_ != PanelMode::Collapsed) {
            KillTimer(hwnd_, kTimerToast);
            panelMode_ = PanelMode::Collapsed;
            state_.hovered = HitZone::None;
            ClampPositionAndUpdateLayout();
            RenderNow(true);
        }
        return;
    }
    const bool ctrlHeld = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    if (ctrlHeld) {
        if (vk == VK_OEM_PLUS || vk == VK_ADD) {
            SetScalePct(config_.scalePct + 5);
            return;
        }
        if (vk == VK_OEM_MINUS || vk == VK_SUBTRACT) {
            SetScalePct(config_.scalePct - 5);
            return;
        }
        if (vk == '0' || vk == VK_NUMPAD0) {
            SetScalePct(100);
            return;
        }
    }
    if (panelMode_ == PanelMode::Expanded) {
        if (vk == VK_LEFT) {
            CycleTheme(-1);
        } else if (vk == VK_RIGHT) {
            CycleTheme(1);
        }
    }
}

void WidgetWindow::OnContextMenu(POINT screenPt) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    AppendMenuW(menu, MF_STRING, kCmdCleanNow, L"Clean RAM Now");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    // Themes submenu
    HMENU themesMenu = CreatePopupMenu();
    if (themesMenu) {
        const std::size_t maxItems = (std::min)(themes_.size(), static_cast<std::size_t>(kCmdThemeMax - kCmdThemeBase + 1));
        for (std::size_t i = 0; i < maxItems; ++i) {
            const UINT flags = MF_STRING | (i == activeThemeIdx_ ? MF_CHECKED : 0);
            const std::wstring label = EscapeMenuText(themes_[i].name);
            AppendMenuW(themesMenu, flags, kCmdThemeBase + static_cast<UINT>(i), label.c_str());
        }
        AppendMenuW(themesMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(themesMenu, MF_STRING | (config_.followSystemTheme ? MF_CHECKED : 0),
                    kCmdToggleFollowTheme, L"Follow Windows Light/Dark");
        AppendMenuW(themesMenu, MF_STRING, kCmdReloadThemes, L"Reload Skins");
        AppendMenuW(themesMenu, MF_STRING, kCmdOpenThemesFolder, L"Open themes/ Folder...");
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(themesMenu), L"Skins / Themes");
    }

    // Opacity submenu
    HMENU opacityMenu = CreatePopupMenu();
    if (opacityMenu) {
        AppendMenuW(opacityMenu, MF_STRING | (config_.opacityPct == 100 ? MF_CHECKED : 0), kCmdOpacity100, L"100% (Default)");
        AppendMenuW(opacityMenu, MF_STRING | (config_.opacityPct == 90 ? MF_CHECKED : 0), kCmdOpacity90, L"90%");
        AppendMenuW(opacityMenu, MF_STRING | (config_.opacityPct == 80 ? MF_CHECKED : 0), kCmdOpacity80, L"80%");
        AppendMenuW(opacityMenu, MF_STRING | (config_.opacityPct == 65 ? MF_CHECKED : 0), kCmdOpacity65, L"65%");
        AppendMenuW(opacityMenu, MF_STRING | (config_.opacityPct == 50 ? MF_CHECKED : 0), kCmdOpacity50, L"50%");
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(opacityMenu), L"Opacity");
    }

    // Size / Scale submenu
    HMENU sizeMenu = CreatePopupMenu();
    if (sizeMenu) {
        AppendMenuW(sizeMenu, MF_STRING, kCmdSizeInc, L"Larger (+5%)\tCtrl+Wheel Up");
        AppendMenuW(sizeMenu, MF_STRING, kCmdSizeDec, L"Smaller (-5%)\tCtrl+Wheel Down");
        AppendMenuW(sizeMenu, MF_SEPARATOR, 0, nullptr);
        for (std::size_t i = 0; i < ARRAYSIZE(kSizePresets); ++i) {
            const int pct = kSizePresets[i];
            wchar_t itemText[32]{};
            if (pct == 100) {
                std::swprintf(itemText, 32, L"100%% (Default)");
            } else {
                std::swprintf(itemText, 32, L"%d%%", pct);
            }
            const UINT flags = MF_STRING | (config_.scalePct == pct ? MF_CHECKED : 0);
            AppendMenuW(sizeMenu, flags, kCmdSizePresetBase + static_cast<UINT>(i), itemText);
        }
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(sizeMenu), L"Size");
    }

    // 3rd Metric submenu (Disk / GPU / Network)
    HMENU metricMenu = CreatePopupMenu();
    if (metricMenu) {
        AppendMenuW(metricMenu, MF_STRING | (config_.thirdMetric == ThirdMetricMode::Disk ? MF_CHECKED : 0),
                    kCmdMetricDisk, L"Disk % (Default)");
        AppendMenuW(metricMenu, MF_STRING | (config_.thirdMetric == ThirdMetricMode::Gpu ? MF_CHECKED : 0),
                    kCmdMetricGpu, L"GPU % (3D Engine)");
        AppendMenuW(metricMenu, MF_STRING | (config_.thirdMetric == ThirdMetricMode::Net ? MF_CHECKED : 0),
                    kCmdMetricNet, L"Network (Up + Down)");
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(metricMenu), L"3rd Metric");
    }

    // Auto-clean threshold submenu
    HMENU autoMenu = CreatePopupMenu();
    if (autoMenu) {
        AppendMenuW(autoMenu, MF_STRING | (!config_.autoCleanEnabled ? MF_CHECKED : 0), kCmdAutoOff, L"Off");
        AppendMenuW(autoMenu, MF_SEPARATOR, 0, nullptr);
        for (std::size_t i = 0; i < ARRAYSIZE(kAutoCleanThresholds); ++i) {
            const int pct = kAutoCleanThresholds[i];
            wchar_t itemText[32]{};
            if (pct == 85) {
                std::swprintf(itemText, 32, L"At %d%% RAM (Default)", pct);
            } else {
                std::swprintf(itemText, 32, L"At %d%% RAM", pct);
            }
            const UINT flags = MF_STRING | ((config_.autoCleanEnabled && config_.autoCleanThresholdPct == pct) ? MF_CHECKED : 0);
            AppendMenuW(autoMenu, flags, kCmdAutoThresholdBase + static_cast<UINT>(i), itemText);
        }
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(autoMenu), L"Auto-clean");
    }

    // Excluded processes management submenu (so excluded apps remain visible outside Top 4)
    HMENU exclMenu = CreatePopupMenu();
    if (exclMenu) {
        if (config_.excludeProcesses.empty()) {
            AppendMenuW(exclMenu, MF_STRING | MF_GRAYED, 0, L"(None — right-click a Top Process to exclude)");
        } else {
            const std::size_t maxExcl = (std::min)(
                config_.excludeProcesses.size(),
                static_cast<std::size_t>(kCmdExcludeRemoveMax - kCmdExcludeRemoveBase + 1));
            for (std::size_t i = 0; i < maxExcl; ++i) {
                const std::wstring itemLbl = EscapeMenuText(Utf8ToWide(config_.excludeProcesses[i])) + L" (Click to Remove)";
                AppendMenuW(exclMenu, MF_STRING | MF_CHECKED,
                            kCmdExcludeRemoveBase + static_cast<UINT>(i), itemLbl.c_str());
            }
            AppendMenuW(exclMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(exclMenu, MF_STRING, kCmdClearExcludes, L"Clear All Exclusions");
        }
        wchar_t exclTitle[48]{};
        if (config_.excludeProcesses.empty()) {
            std::swprintf(exclTitle, 48, L"Excluded Processes");
        } else {
            std::swprintf(exclTitle, 48, L"Excluded Processes (%zu)", config_.excludeProcesses.size());
        }
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(exclMenu), exclTitle);
    }

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (widgetVisible_ ? MF_CHECKED : 0), kCmdToggleVisible, L"Show Widget");
    AppendMenuW(menu, MF_STRING | (config_.alwaysOnTop ? MF_CHECKED : 0), kCmdToggleTopmost, L"Always on Top");
    AppendMenuW(menu, MF_STRING | (config_.autoHideFullscreen ? MF_CHECKED : 0), kCmdToggleAutoHideFs, L"Auto-hide in Fullscreen");
    AppendMenuW(menu, MF_STRING | (config_.clickThrough ? MF_CHECKED : 0), kCmdToggleClickThrough, L"Click-through (Pass Mouse)");
    AppendMenuW(menu, MF_STRING | (config_.skipForegroundApp ? MF_CHECKED : 0), kCmdToggleSkipForeground, L"Skip Active Window when Trimming");
    AppendMenuW(menu, MF_STRING | (config_.lockPosition ? MF_CHECKED : 0), kCmdToggleLockPos, L"Lock Position");
    const std::wstring hkLabel = L"Global Hotkey (" + Utf8ToWide(activeHotkeyLabel_) +
                                 ((config_.hotkeyEnabled && !hotkeyRegistered_) ? L" — In Use)" : L")");
    AppendMenuW(menu, MF_STRING | ((config_.hotkeyEnabled && hotkeyRegistered_) ? MF_CHECKED : 0),
                kCmdToggleHotkey, hkLabel.c_str());
    const bool startupActive = IsStartupEnabled() || startupTaskCached_;
    const wchar_t* startupLabel = state_.isElevated
                                      ? L"Start with Windows (Admin, No UAC)"
                                      : L"Start with Windows";
    AppendMenuW(menu, MF_STRING | (startupActive ? MF_CHECKED : 0), kCmdToggleStartup, startupLabel);
    AppendMenuW(menu, MF_STRING, kCmdResetPosition, L"Reset Position");

    if (!state_.isElevated) {
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, kCmdRestartAdmin, L"Restart as Administrator (Full Standby Clean)");
    }

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (checkingUpdates_ ? MF_GRAYED : 0), kCmdCheckUpdates,
                checkingUpdates_ ? L"Checking for Updates..." : L"Check for Updates...");
    AppendMenuW(menu, MF_STRING, kCmdCopyDiagnostics, L"Copy Diagnostics");
    AppendMenuW(menu, MF_STRING, kCmdExit, L"Exit RamRocket");

    HWND curFg = GetForegroundWindow();
    if (curFg && curFg != hwnd_) {
        lastExternalFg_ = curFg;
    }
    SetForegroundWindow(hwnd_);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                   screenPt.x, screenPt.y, 0, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

void WidgetWindow::OnProcessContextMenu(POINT screenPt, const ProcessRamEntry& entry) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    const std::wstring safeName = EscapeMenuText(entry.displayName);
    const std::wstring trimLbl = L"Trim " + safeName + L" Only";
    const bool isExcl = IsProcessExcluded(entry.processKey, config_.excludeProcesses);
    const std::wstring exclLbl = L"Exclude " + safeName + L" from Trim";
    const bool isProt = IsProtectedSystemProcess(entry.processKey);
    const std::wstring killLbl = L"End " + safeName + (entry.instanceCount > 1 ? L" Processes..." : L" Process...");

    AppendMenuW(menu, MF_STRING | (isProt ? MF_GRAYED : 0), kCmdProcTrim, trimLbl.c_str());
    AppendMenuW(menu, MF_STRING | (isExcl ? MF_CHECKED : 0), kCmdProcToggleExclude, exclLbl.c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (isProt ? MF_GRAYED : 0), kCmdProcKill, killLbl.c_str());

    SetForegroundWindow(hwnd_);
    const UINT chosen = static_cast<UINT>(TrackPopupMenu(
        menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
        screenPt.x, screenPt.y, 0, hwnd_, nullptr));
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);

    if (chosen == kCmdProcTrim && !isProt) {
        TriggerProcessTrim(entry);
    } else if (chosen == kCmdProcToggleExclude) {
        ToggleExcludeProcess(entry.processKey);
    } else if (chosen == kCmdProcKill && !isProt) {
        const std::wstring prompt =
            L"End all running \"" + entry.displayName + L"\" process(es)?\nUnsaved work in this application will be lost.";
        const int ans = MessageBoxW(hwnd_, prompt.c_str(), L"RamRocket — End Process",
                                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 | MB_TOPMOST);
        if (ans == IDYES) {
            const int killed = TerminateProcessGroup(entry.processKey);
            collector_.SampleInstantMemory(state_.snapshot, panelMode_ == PanelMode::Expanded);
            wchar_t fb[64]{};
            if (killed > 0) {
                std::swprintf(fb, 64, L"ENDED %d PROC%ls", killed, killed > 1 ? L"S" : L"");
            } else {
                std::swprintf(fb, 64, L"END DENIED");
            }
            state_.procFeedbackText = fb;
            SetTimer(hwnd_, kTimerProcFeedback, 3000, nullptr);
            UpdateTrayIcon(false);
            RenderNow();
        }
    }
}

void WidgetWindow::ToggleExcludeProcess(const std::string& procKey) {
    const std::string key = NormalizeProcessNameKey(procKey);
    if (key.empty()) return;
    auto it = std::find(config_.excludeProcesses.begin(), config_.excludeProcesses.end(), key);
    if (it != config_.excludeProcesses.end()) {
        config_.excludeProcesses.erase(it);
    } else if (config_.excludeProcesses.size() < 32) {
        config_.excludeProcesses.push_back(key);
    }
    SaveConfig(config_);
    RenderNow();
}

void WidgetWindow::TriggerProcessTrim(const ProcessRamEntry& entry) {
    if (cleaning_ || entry.processKey.empty()) return;
    if (!ShouldAllowProcessGroupTrim(entry.processKey)) {
        state_.procFeedbackText = L"PROTECTED";
        SetTimer(hwnd_, kTimerProcFeedback, 3000, nullptr);
        RenderNow();
        return;
    }
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }

    cleaning_ = true;
    state_.isCleaning = true;
    state_.animFrame = 0;
    SetTimer(hwnd_, kTimerAnim, 45, nullptr);
    RenderNow();

    const std::string key = entry.processKey;
    HWND targetHwnd = hwnd_;
    cleanThread_ = std::thread([this, key, targetHwnd]() {
        pendingCleanReport_ = ExecuteProcessGroupTrim(key);
        PostMessageW(targetHwnd, WM_APP_PROC_TRIM_DONE, 0, 0);
    });
}

void WidgetWindow::OnProcessTrimFinished() {
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }
    KillTimer(hwnd_, kTimerAnim);
    cleaning_ = false;
    state_.isCleaning = false;
    state_.lastClean = pendingCleanReport_;

    collector_.SampleInstantMemory(state_.snapshot, panelMode_ == PanelMode::Expanded);
    UpdateTrayIcon(false);

    if (pendingCleanReport_.trimmedProcessCount > 0) {
        state_.procFeedbackText = L"TRIM -" + FormatBytesCompact(pendingCleanReport_.freedInUseBytes);
    } else {
        state_.procFeedbackText = L"ACCESS DENIED";
    }
    SetTimer(hwnd_, kTimerProcFeedback, 3000, nullptr);
    RenderNow();
}

void WidgetWindow::TriggerUpdateCheck() {
    if (checkingUpdates_) return;
    if (updateThread_.joinable()) {
        updateThread_.join();
    }
    checkingUpdates_ = true;
    updateCancel_ = std::make_shared<UpdateCancelState>();
    auto cancel = updateCancel_;
    const Semver current{RAMROCKET_VER_MAJOR, RAMROCKET_VER_MINOR, RAMROCKET_VER_PATCH, true, {}};
    HWND targetHwnd = hwnd_;
    updateThread_ = std::thread([this, current, cancel, targetHwnd]() {
        pendingUpdateResult_ = CheckLatestGitHubRelease(current, cancel.get());
        if (!cancel->IsCancelled()) {
            PostMessageW(targetHwnd, WM_APP_UPDATE_DONE, 0, 0);
        }
    });
}

void WidgetWindow::OnUpdateCheckFinished() {
    if (updateThread_.joinable()) {
        updateThread_.join();
    }
    checkingUpdates_ = false;
    const UpdateCheckResult res = pendingUpdateResult_;

    wchar_t curVer[32]{};
    std::swprintf(curVer, 32, L"v%d.%d.%d", RAMROCKET_VER_MAJOR, RAMROCKET_VER_MINOR, RAMROCKET_VER_PATCH);

    if (!res.ok) {
        const std::wstring msg = L"Could not check for updates.\n\n" + Utf8ToWide(res.error);
        MessageBoxW(hwnd_, msg.c_str(), L"RamRocket — Check for Updates", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        return;
    }

    if (res.hasUpdate && IsTrustedGitHubReleaseUrl(res.releaseUrl)) {
        const std::wstring msg =
            L"RamRocket " + Utf8ToWide(res.latestTag) + L" is available (current: " + curVer +
            L").\n\nOpen the GitHub Release page in your browser?";
        const int ans = MessageBoxW(hwnd_, msg.c_str(), L"RamRocket — Update Available",
                                    MB_YESNO | MB_ICONINFORMATION | MB_TOPMOST);
        if (ans == IDYES) {
            const std::wstring urlW = Utf8ToWide(res.releaseUrl);
            ShellExecuteW(hwnd_, L"open", urlW.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
    } else {
        const std::wstring msg = L"You are running the latest version (" + std::wstring(curVer) + L").";
        MessageBoxW(hwnd_, msg.c_str(), L"RamRocket — Up to Date", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
    }
}

void WidgetWindow::CopyDiagnosticsToClipboard() {
    wchar_t header[512]{};
    std::swprintf(header, 512,
                  L"RamRocket v%d.%d.%d | Elevated=%d | DPI=%.2f | Scale=%d%% | Theme=%ls | 3rdMetric=%d | Hotkey=%ls(%d) | Excludes=%zu | StartupTask=%d\r\n",
                  RAMROCKET_VER_MAJOR, RAMROCKET_VER_MINOR, RAMROCKET_VER_PATCH,
                  state_.isElevated ? 1 : 0,
                  dpiScale_,
                  config_.scalePct,
                  Utf8ToWide(config_.themeId).c_str(),
                  static_cast<int>(config_.thirdMetric),
                  Utf8ToWide(activeHotkeyLabel_).c_str(),
                  hotkeyRegistered_ ? 1 : 0,
                  config_.excludeProcesses.size(),
                  startupTaskCached_ ? 1 : 0);
    std::wstring diag = header;
    const std::wstring logs = GetRecentDiagLogs();
    if (!logs.empty()) {
        diag += L"--- Recent Events ---\r\n";
        diag += logs;
    }

    if (!OpenClipboard(hwnd_)) return;
    EmptyClipboard();
    const std::size_t bytes = (diag.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        void* dst = GlobalLock(mem);
        if (dst) {
            std::memcpy(dst, diag.c_str(), bytes);
            GlobalUnlock(mem);
            if (!SetClipboardData(CF_UNICODETEXT, mem)) {
                GlobalFree(mem);
            }
        } else {
            GlobalFree(mem);
        }
    }
    CloseClipboard();
    ShowTrayBalloon(L"RamRocket", L"Diagnostics copied to clipboard.");
}

void WidgetWindow::OnCommand(UINT cmdId) {
    if (cmdId >= kCmdThemeBase && cmdId <= kCmdThemeMax) {
        const std::size_t idx = static_cast<std::size_t>(cmdId - kCmdThemeBase);
        if (idx < themes_.size()) {
            ApplyThemeIndex(idx, true);
        }
        return;
    }

    if (cmdId >= kCmdSizePresetBase && cmdId < kCmdSizePresetBase + ARRAYSIZE(kSizePresets)) {
        SetScalePct(kSizePresets[cmdId - kCmdSizePresetBase]);
        return;
    }

    if (cmdId >= kCmdExcludeRemoveBase && cmdId <= kCmdExcludeRemoveMax) {
        const std::size_t idx = static_cast<std::size_t>(cmdId - kCmdExcludeRemoveBase);
        if (idx < config_.excludeProcesses.size()) {
            config_.excludeProcesses.erase(config_.excludeProcesses.begin() + static_cast<std::ptrdiff_t>(idx));
            SaveConfig(config_);
            RenderNow();
        }
        return;
    }

    if (cmdId == kCmdClearExcludes) {
        config_.excludeProcesses.clear();
        SaveConfig(config_);
        RenderNow();
        return;
    }

    if (cmdId == kCmdAutoOff) {
        config_.autoCleanEnabled = false;
        autoCleanPolicy_.Reset();
        SaveConfig(config_);
        RenderNow();
        return;
    }

    if (cmdId >= kCmdAutoThresholdBase && cmdId < kCmdAutoThresholdBase + ARRAYSIZE(kAutoCleanThresholds)) {
        config_.autoCleanThresholdPct = kAutoCleanThresholds[cmdId - kCmdAutoThresholdBase];
        config_.autoCleanEnabled = true;
        autoCleanPolicy_.Reset();
        SaveConfig(config_);
        RenderNow();
        return;
    }

    switch (cmdId) {
        case kCmdToggleHotkey:
            config_.hotkeyEnabled = !config_.hotkeyEnabled;
            SaveConfig(config_);
            ApplyGlobalHotkey();
            break;

        case kCmdToggleFollowTheme:
            config_.followSystemTheme = !config_.followSystemTheme;
            SaveConfig(config_);
            if (config_.followSystemTheme) {
                SyncSystemTheme(true);
            }
            break;

        case kCmdToggleAutoHideFs:
            config_.autoHideFullscreen = !config_.autoHideFullscreen;
            SaveConfig(config_);
            UpdateFullscreenAutoHide(QueryFullscreenActive());
            break;

        case kCmdToggleClickThrough:
            config_.clickThrough = !config_.clickThrough;
            SaveConfig(config_);
            ApplyClickThroughStyle();
            UpdateTrayIcon(true);
            if (config_.clickThrough) {
                ShowTrayBalloon(L"RamRocket — Click-through Enabled",
                                L"Mouse passes through the widget. Right-click the RamRocket tray icon to disable.");
            }
            break;

        case kCmdToggleSkipForeground:
            config_.skipForegroundApp = !config_.skipForegroundApp;
            SaveConfig(config_);
            break;

        case kCmdMetricDisk:
        case kCmdMetricGpu:
        case kCmdMetricNet: {
            const ThirdMetricMode nextMode =
                (cmdId == kCmdMetricGpu) ? ThirdMetricMode::Gpu
                : ((cmdId == kCmdMetricNet) ? ThirdMetricMode::Net : ThirdMetricMode::Disk);
            if (config_.thirdMetric != nextMode) {
                config_.thirdMetric = nextMode;
                SaveConfig(config_);
                collector_.SetThirdMetricMode(nextMode);
                state_.diskHistory.fill(0);
                state_.snapshot.netBytesPerSec = 0;
                state_.snapshot.netDownBytesPerSec = 0;
                state_.snapshot.netUpBytesPerSec = 0;
                collector_.SampleInstantMemory(state_.snapshot, panelMode_ == PanelMode::Expanded);
                UpdateTrayIcon(true);
                RenderNow(true);
            }
            break;
        }

        case kCmdSizeInc:
            SetScalePct(config_.scalePct + 5);
            break;

        case kCmdSizeDec:
            SetScalePct(config_.scalePct - 5);
            break;
        case kCmdCleanNow:
            TriggerClean();
            break;

        case kCmdReloadThemes:
            ReloadThemes(true);
            if (!themeWatchActive_.load(std::memory_order_acquire)) {
                StopThemeWatcher();
                StartThemeWatcher();
            }
            ClampPositionAndUpdateLayout();
            UpdateTrayIcon(true);
            RenderNow(true);
            break;

        case kCmdOpenThemesFolder: {
            const std::wstring dir = GetThemesDirectoryPath();
            CreateDirectoryW(dir.c_str(), nullptr);
            if (!themeWatchActive_.load(std::memory_order_acquire)) {
                StopThemeWatcher();
                StartThemeWatcher();
            }
            ShellExecuteW(hwnd_, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        }

        case kCmdOpacity100:
            config_.opacityPct = 100;
            SaveConfig(config_);
            RenderNow();
            break;
        case kCmdOpacity90:
            config_.opacityPct = 90;
            SaveConfig(config_);
            RenderNow();
            break;
        case kCmdOpacity80:
            config_.opacityPct = 80;
            SaveConfig(config_);
            RenderNow();
            break;
        case kCmdOpacity65:
            config_.opacityPct = 65;
            SaveConfig(config_);
            RenderNow();
            break;
        case kCmdOpacity50:
            config_.opacityPct = 50;
            SaveConfig(config_);
            RenderNow();
            break;

        case kCmdToggleVisible:
            widgetVisible_ = !widgetVisible_;
            hiddenByFullscreen_ = false;
            ShowWindow(hwnd_, widgetVisible_ ? SW_SHOWNOACTIVATE : SW_HIDE);
            if (widgetVisible_) {
                ApplyTopmostStyle();
                RenderNow();
            }
            break;

        case kCmdToggleTopmost:
            config_.alwaysOnTop = !config_.alwaysOnTop;
            SaveConfig(config_);
            ApplyTopmostStyle();
            RenderNow();
            break;

        case kCmdToggleLockPos:
            config_.lockPosition = !config_.lockPosition;
            SaveConfig(config_);
            break;

        case kCmdToggleStartup: {
            const std::wstring exePath = GetExecutablePath();
            const bool elevTaskOn = IsElevatedStartupTaskEnabled(exePath);
            startupTaskCached_ = elevTaskOn;
            const bool regRunOn = IsStartupEnabled();
            if (state_.isElevated) {
                if (elevTaskOn) {
                    if (SetElevatedStartupTaskEnabled(false, exePath)) {
                        startupTaskCached_ = false;
                        SetStartupEnabled(false);
                    } else {
                        MessageBoxW(hwnd_,
                                    L"Could not remove the elevated startup task from Task Scheduler.",
                                    L"RamRocket", MB_OK | MB_ICONWARNING | MB_TOPMOST);
                    }
                } else {
                    bool proceed = true;
                    if (!IsPathInAdminProtectedDirectory(exePath)) {
                        const std::wstring warn =
                            L"RamRocket is running from a user-writable folder:\n" + exePath +
                            L"\n\nRegistering a UAC-free Administrator startup task from a user-writable folder "
                            L"allows any program in your user account to replace the executable before logon.\n\n"
                            L"For stronger security, move RamRocket to Program Files first.\n\n"
                            L"Register the elevated startup task anyway?";
                        proceed = (MessageBoxW(hwnd_, warn.c_str(), L"RamRocket — Security Notice",
                                               MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 | MB_TOPMOST) == IDYES);
                    }
                    if (proceed) {
                        if (SetElevatedStartupTaskEnabled(true, exePath)) {
                            startupTaskCached_ = true;
                            // Remove HKCU\Run entry once elevated task succeeds to prevent double launch.
                            SetStartupEnabled(false);
                        } else {
                            MessageBoxW(hwnd_,
                                        L"Could not register the elevated startup task in Task Scheduler.",
                                        L"RamRocket", MB_OK | MB_ICONWARNING | MB_TOPMOST);
                        }
                    }
                }
            } else {
                if (elevTaskOn) {
                    MessageBoxW(hwnd_,
                                L"RamRocket is configured to start elevated via Task Scheduler.\nRestart as Administrator to disable it.",
                                L"RamRocket", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
                } else {
                    SetStartupEnabled(!regRunOn);
                }
            }
            break;
        }

        case kCmdResetPosition:
            config_.hasSavedPosition = false;
            ComputeDefaultPositionIfNeeded();
            config_.hasSavedPosition = true;
            config_.pillX = pillScreenX_;
            config_.pillY = pillScreenY_;
            SaveConfig(config_);
            ClampPositionAndUpdateLayout();
            RenderNow(true);
            break;

        case kCmdRestartAdmin:
            if (!state_.isElevated && RestartProcessElevated(hwnd_)) {
                DestroyWindow(hwnd_);
            }
            break;

        case kCmdCheckUpdates:
            TriggerUpdateCheck();
            break;

        case kCmdCopyDiagnostics:
            CopyDiagnosticsToClipboard();
            break;

        case kCmdExit:
            DestroyWindow(hwnd_);
            break;
    }
}

void WidgetWindow::TriggerClean(bool fromAutoClean) {
    if (cleaning_) return;
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }

    cleaning_ = true;
    cleanTriggeredByAuto_ = fromAutoClean;
    state_.isCleaning = true;
    state_.animFrame = 0;
    SetTimer(hwnd_, kTimerAnim, 45, nullptr);
    RenderNow();

    CleanOptions opts{};
    opts.trimWorkingSets = config_.trimWorkingSets;
    opts.purgeStandbyList = config_.purgeStandbyList;
    opts.flushModifiedList = config_.flushModifiedList;
    opts.skipForegroundApp = config_.skipForegroundApp;
    opts.excludeProcessKeys = config_.excludeProcesses;
    if (opts.skipForegroundApp) {
        DWORD fgPid = 0;
        HWND fg = GetForegroundWindow();
        if (fg) {
            GetWindowThreadProcessId(fg, &fgPid);
        }
        DWORD extPid = 0;
        if (lastExternalFg_ && IsWindow(lastExternalFg_)) {
            GetWindowThreadProcessId(lastExternalFg_, &extPid);
        }
        opts.foregroundPid = ResolveSkipForegroundPid(
            opts.skipForegroundApp, fgPid, GetCurrentProcessId(), extPid);
    }

    HWND targetHwnd = hwnd_;
    cleanThread_ = std::thread([this, opts, targetHwnd]() {
        pendingCleanReport_ = ExecuteMemoryClean(opts);
        PostMessageW(targetHwnd, WM_APP_CLEAN_DONE, 0, 0);
    });
}

void WidgetWindow::OnCleanFinished() {
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }
    KillTimer(hwnd_, kTimerAnim);
    cleaning_ = false;
    const bool wasAuto = cleanTriggeredByAuto_;
    cleanTriggeredByAuto_ = false;
    state_.isCleaning = false;
    state_.lastClean = pendingCleanReport_;

    if (wasAuto) {
        autoCleanPolicy_.RecordCleanResult(
            pendingCleanReport_.beforeRamPct,
            pendingCleanReport_.afterRamPct,
            pendingCleanReport_.freedInUseBytes);
    }

    collector_.SampleInstantMemory(state_.snapshot, panelMode_ == PanelMode::Expanded);
    UpdateTrayIcon(false);

    if (widgetVisible_ && !hiddenByFullscreen_ && panelMode_ != PanelMode::Expanded) {
        panelMode_ = PanelMode::Toast;
        ClampPositionAndUpdateLayout();
        SetTimer(hwnd_, kTimerToast, 4500, nullptr);
    }
    RenderNow(true);
}

void WidgetWindow::ApplyGlobalHotkey() {
    if (!hwnd_) return;
    if (hotkeyRegistered_) {
        UnregisterHotKey(hwnd_, kHotkeyCleanId);
        hotkeyRegistered_ = false;
    }
    HotkeySpec spec = ParseHotkeySpec(config_.hotkeySpec);
    if (!spec.valid) {
        spec = ParseHotkeySpec("Ctrl+Alt+R");
    }
    activeHotkeyLabel_ = spec.canonical;
    if (config_.hotkeyEnabled && spec.valid) {
        hotkeyRegistered_ = (RegisterHotKey(hwnd_, kHotkeyCleanId, spec.modifiers | MOD_NOREPEAT, spec.vk) != FALSE);
        if (!hotkeyRegistered_) {
            DiagLogCode(L"Hotkey", L"RegisterHotKey failed", static_cast<long long>(GetLastError()));
        }
    }
}

void WidgetWindow::StartThemeWatcher() {
    if (!hwnd_ || themeWatchThread_.joinable()) return;
    const std::wstring dirPath = GetThemesDirectoryPath();
    if (dirPath.empty()) return;

    themeWatchStopEvent_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!themeWatchStopEvent_) return;

    themeWatchActive_.store(true, std::memory_order_release);
    HWND targetHwnd = hwnd_;
    HANDLE stopEvent = themeWatchStopEvent_;
    themeWatchThread_ = std::thread([this, dirPath, targetHwnd, stopEvent]() {
        struct ActiveReset {
            std::atomic<bool>& flag;
            ~ActiveReset() { flag.store(false, std::memory_order_release); }
        } guard{themeWatchActive_};

        ScopedHandle hDir{CreateFileW(
            dirPath.c_str(),
            FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr,
            OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
            nullptr)};
        if (!hDir.h || hDir.h == INVALID_HANDLE_VALUE) return;

        ScopedHandle ioEvent{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
        if (!ioEvent.h) return;

        alignas(DWORD) unsigned char buffer[4096]{};
        HANDLE waitHandles[2] = {stopEvent, ioEvent.h};

        for (;;) {
            ResetEvent(ioEvent.h);
            OVERLAPPED ov{};
            ov.hEvent = ioEvent.h;
            DWORD bytesReturned = 0;

            const BOOL issued = ReadDirectoryChangesW(
                hDir.h,
                buffer,
                sizeof(buffer),
                FALSE,
                FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE,
                &bytesReturned,
                &ov,
                nullptr);
            if (!issued) break;

            const DWORD waited = WaitForMultipleObjects(2, waitHandles, FALSE, INFINITE);
            if (waited == WAIT_OBJECT_0) {
                CancelIoEx(hDir.h, &ov);
                DWORD ignored = 0;
                GetOverlappedResult(hDir.h, &ov, &ignored, TRUE);
                break;
            }
            if (waited != WAIT_OBJECT_0 + 1) break;

            DWORD transferred = 0;
            if (!GetOverlappedResult(hDir.h, &ov, &transferred, FALSE)) break;
            if (transferred > 0) {
                PostMessageW(targetHwnd, WM_APP_THEMES_CHANGED, 0, 0);
            }
        }
    });
}

void WidgetWindow::StopThemeWatcher() {
    if (themeWatchStopEvent_) {
        SetEvent(themeWatchStopEvent_);
    }
    if (themeWatchThread_.joinable()) {
        themeWatchThread_.join();
    }
    themeWatchActive_.store(false, std::memory_order_release);
    if (themeWatchStopEvent_) {
        CloseHandle(themeWatchStopEvent_);
        themeWatchStopEvent_ = nullptr;
    }
}

void WidgetWindow::PushHistorySample(const SystemSnapshot& snap) {
    const auto ram = static_cast<std::uint8_t>(std::clamp(snap.ramPercent, 0, 100));
    const auto cpu = static_cast<std::uint8_t>(std::clamp(snap.cpuPercent, 0, 100));
    const ThirdMetricView thirdView = ComputeThirdMetricView(snap, config_, state_.theme);
    const auto third = static_cast<std::uint8_t>(std::clamp(thirdView.sparklinePct, 0, 100));
    if (state_.historyCount < RenderState::kHistoryLen) {
        state_.ramHistory[state_.historyCount] = ram;
        state_.cpuHistory[state_.historyCount] = cpu;
        state_.diskHistory[state_.historyCount] = third;
        ++state_.historyCount;
    } else {
        for (std::size_t i = 1; i < RenderState::kHistoryLen; ++i) {
            state_.ramHistory[i - 1] = state_.ramHistory[i];
            state_.cpuHistory[i - 1] = state_.cpuHistory[i];
            state_.diskHistory[i - 1] = state_.diskHistory[i];
        }
        state_.ramHistory[RenderState::kHistoryLen - 1] = ram;
        state_.cpuHistory[RenderState::kHistoryLen - 1] = cpu;
        state_.diskHistory[RenderState::kHistoryLen - 1] = third;
    }
}

std::wstring WidgetWindow::BuildTrayTooltip() const {
    const ThirdMetricView third = ComputeThirdMetricView(state_.snapshot, config_, state_.theme);
    const wchar_t* prefix = config_.clickThrough ? L"RamRocket [Click-through]" : L"RamRocket";
    wchar_t buf[128]{};
    std::swprintf(buf, ARRAYSIZE(buf), L"%ls - RAM %d%% | CPU %d%% | %ls",
                  prefix, state_.snapshot.ramPercent, state_.snapshot.cpuPercent, third.trayFragment.c_str());
    return buf;
}

void WidgetWindow::ShowTrayBalloon(const wchar_t* title, const wchar_t* body) {
    if (!hwnd_ || !trayAdded_ || !title || !body) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    std::wcsncpy(nid.szInfoTitle, title, ARRAYSIZE(nid.szInfoTitle) - 1);
    std::wcsncpy(nid.szInfo, body, ARRAYSIZE(nid.szInfo) - 1);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void WidgetWindow::InitTrayIcon() {
    if (!hwnd_) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_APP_TRAY_ICON;

    if (trayIcon_) {
        DestroyIcon(trayIcon_);
        trayIcon_ = nullptr;
    }
    const UINT dpi = static_cast<UINT>(std::lround(dpiScale_ * 96.0f));
    trayIcon_ = renderer_.CreateTrayIcon(state_.snapshot.ramPercent, state_.theme, dpi);
    lastTrayRam_ = state_.snapshot.ramPercent;
    lastTrayTip_ = BuildTrayTooltip();

    HICON fallbackIcon = static_cast<HICON>(LoadImageW(
        hInstance_, MAKEINTRESOURCEW(kAppIconResId), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR | LR_SHARED));
    nid.hIcon = trayIcon_ ? trayIcon_ : (fallbackIcon ? fallbackIcon : LoadIconW(nullptr, IDI_APPLICATION));
    std::wcsncpy(nid.szTip, lastTrayTip_.c_str(), ARRAYSIZE(nid.szTip) - 1);

    if (Shell_NotifyIconW(NIM_ADD, &nid)) {
        trayAdded_ = true;
    }
}

void WidgetWindow::UpdateTrayIcon(bool forceIconRefresh) {
    if (!hwnd_ || !trayAdded_) return;

    const int ram = state_.snapshot.ramPercent;
    const std::wstring tip = BuildTrayTooltip();
    const bool iconChanged = forceIconRefresh || (ram != lastTrayRam_);
    const bool tipChanged = (tip != lastTrayTip_);
    if (!iconChanged && !tipChanged) {
        return;
    }

    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    if (tipChanged) {
        nid.uFlags |= NIF_TIP;
        std::wcsncpy(nid.szTip, tip.c_str(), ARRAYSIZE(nid.szTip) - 1);
    }

    if (iconChanged) {
        const UINT dpi = static_cast<UINT>(std::lround(dpiScale_ * 96.0f));
        HICON nextIcon = renderer_.CreateTrayIcon(ram, state_.theme, dpi);
        if (nextIcon) {
            if (trayIcon_) DestroyIcon(trayIcon_);
            trayIcon_ = nextIcon;
            nid.uFlags |= NIF_ICON;
            nid.hIcon = trayIcon_;
        }
    }

    lastTrayRam_ = ram;
    lastTrayTip_ = tip;
    if (nid.uFlags != 0) {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
}

void WidgetWindow::RemoveTrayIcon() {
    if (!hwnd_ || !trayAdded_) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    trayAdded_ = false;
}

void WidgetWindow::ApplyTopmostStyle() {
    if (!hwnd_) return;
    SetWindowPos(hwnd_, config_.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void WidgetWindow::ApplyClickThroughStyle() {
    if (!hwnd_) return;
    const LONG_PTR cur = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    const DWORD next = ApplyClickThroughExStyle(static_cast<DWORD>(cur), config_.clickThrough);
    if (static_cast<DWORD>(cur) != next) {
        SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, static_cast<LONG_PTR>(next));
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    if (config_.clickThrough) {
        if (dragging_) {
            dragging_ = false;
            ReleaseCapture();
        }
        trackingMouse_ = false;
        state_.hovered = HitZone::None;
        if (panelMode_ == PanelMode::Expanded) {
            panelMode_ = PanelMode::Collapsed;
            ClampPositionAndUpdateLayout();
        }
        RenderNow();
    }
}

} // namespace ramrocket
