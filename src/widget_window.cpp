#include "widget_window.hpp"

#include <shellapi.h>

#include <algorithm>
#include <cstdio>

namespace ramrocket {

namespace {

constexpr UINT_PTR kTimerMetrics = 1;
constexpr UINT_PTR kTimerToast = 2;
constexpr UINT_PTR kTimerAnim = 3;

constexpr UINT kTrayIconId = 1001;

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

constexpr UINT kCmdOpacity100 = 2100;
constexpr UINT kCmdOpacity90 = 2101;
constexpr UINT kCmdOpacity80 = 2102;
constexpr UINT kCmdOpacity65 = 2103;
constexpr UINT kCmdOpacity50 = 2104;

constexpr UINT kCmdThemeBase = 2200;
constexpr UINT kCmdThemeMax = 2263;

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

} // namespace

WidgetWindow::WidgetWindow() {
    config_ = LoadConfig();
    state_.config = config_;
    state_.isElevated = IsProcessElevated();
    ReloadThemes(true);
    taskbarCreatedMsg_ = RegisterWindowMessageW(L"TaskbarCreated");
}

WidgetWindow::~WidgetWindow() {
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }
    RemoveTrayIcon();
    if (trayIcon_) {
        DestroyIcon(trayIcon_);
        trayIcon_ = nullptr;
    }
}

void WidgetWindow::ReloadThemes(bool keepCurrentId) {
    const std::string targetId = keepCurrentId ? config_.themeId : std::string("obsidian-glass");
    themes_ = LoadAllThemes();
    activeThemeIdx_ = FindThemeIndexById(themes_, targetId);
    state_.theme = themes_[activeThemeIdx_];
    state_.themeCount = static_cast<int>(themes_.size());
    config_.themeId = state_.theme.id;
}

void WidgetWindow::ApplyThemeIndex(std::size_t idx, bool persist) {
    if (themes_.empty()) return;
    activeThemeIdx_ = idx % themes_.size();
    state_.theme = themes_[activeThemeIdx_];
    config_.themeId = state_.theme.id;
    if (persist) {
        SaveConfig(config_);
    }
    ClampPositionAndUpdateLayout();
    UpdateTrayIcon(true);
    RenderNow();
}

void WidgetWindow::CycleTheme(int delta) {
    if (themes_.size() <= 1) return;
    const std::size_t count = themes_.size();
    const std::size_t next = (activeThemeIdx_ + count + static_cast<std::size_t>(delta % static_cast<int>(count))) % count;
    ApplyThemeIndex(next, true);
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
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWidgetWindowClass;
    RegisterClassExW(&wc);

    const DWORD exStyle = WS_EX_LAYERED | WS_EX_TOOLWINDOW |
                          (config_.alwaysOnTop ? WS_EX_TOPMOST : 0);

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

    UpdateDpi();
    ComputeDefaultPositionIfNeeded();
    state_.snapshot = collector_.Sample(false);
    ClampPositionAndUpdateLayout();
    InitTrayIcon();
    RenderNow();

    SetTimer(hwnd_, kTimerMetrics, 1000, nullptr);
    return true;
}

void WidgetWindow::Show() {
    if (!hwnd_) return;
    widgetVisible_ = true;
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    ApplyTopmostStyle();
    RenderNow();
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

        case WM_RBUTTONUP: {
            POINT pt{};
            GetCursorPos(&pt);
            OnContextMenu(pt);
            return 0;
        }

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                const bool clickable = (state_.hovered != HitZone::None && state_.hovered != HitZone::PillDrag);
                SetCursor(LoadCursorW(nullptr, clickable ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;

        case WM_DPICHANGED: {
            const UINT newDpi = HIWORD(wParam);
            if (newDpi >= 96 && newDpi <= 480) {
                dpiScale_ = static_cast<float>(newDpi) / 96.0f;
                ClampPositionAndUpdateLayout();
                RenderNow();
            }
            return 0;
        }

        case WM_DISPLAYCHANGE:
            ClampPositionAndUpdateLayout();
            RenderNow();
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
                } else {
                    TriggerClean(false);
                }
            } else if (lParam == WM_LBUTTONUP) {
                if (!widgetVisible_) {
                    Show();
                } else {
                    SetWindowPos(hwnd_, config_.alwaysOnTop ? HWND_TOPMOST : HWND_TOP,
                                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                }
            }
            return 0;

        case WM_APP_CLEAN_DONE:
            OnCleanFinished(reinterpret_cast<CleanReport*>(lParam));
            return 0;

        case WM_APP_BRING_TO_FRONT:
            Show();
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd_, kTimerMetrics);
            KillTimer(hwnd_, kTimerToast);
            KillTimer(hwnd_, kTimerAnim);
            if (cleanThread_.joinable()) {
                cleanThread_.join();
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

void WidgetWindow::ComputeDefaultPositionIfNeeded() {
    const WidgetLayout collapsed = ComputeWidgetLayout(dpiScale_, PanelMode::Collapsed, false, state_.theme);
    if (config_.hasSavedPosition) {
        pillScreenX_ = config_.pillX;
        pillScreenY_ = config_.pillY;
        return;
    }
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int margin = static_cast<int>(18.0f * dpiScale_);
    pillScreenX_ = work.right - collapsed.winW - margin;
    pillScreenY_ = work.bottom - collapsed.winH - margin;
}

void WidgetWindow::ClampPositionAndUpdateLayout() {
    const WidgetLayout probe = ComputeWidgetLayout(dpiScale_, panelMode_, false, state_.theme);
    const int panelNeededH = probe.winH - probe.pillRect.h;
    const RECT work = GetWorkAreaForPoint(pillScreenX_ + probe.winW / 2, pillScreenY_ + probe.pillRect.h / 2);

    const ClampedPosition clamped = ClampPillToWorkArea(
        pillScreenX_, pillScreenY_,
        probe.winW, probe.pillRect.h,
        panelNeededH,
        work.left, work.top, work.right, work.bottom,
        dragging_ ? 12 : 0);

    pillScreenX_ = clamped.x;
    pillScreenY_ = clamped.y;
    openBelow_ = clamped.openPanelBelow;

    layout_ = ComputeWidgetLayout(dpiScale_, panelMode_, openBelow_, state_.theme);
    winScreenX_ = pillScreenX_;
    winScreenY_ = pillScreenY_ - layout_.pillOffsetY;
}

void WidgetWindow::RenderNow() {
    if (!hwnd_ || !widgetVisible_) return;
    state_.config = config_;
    renderer_.RenderToLayeredWindow(hwnd_, winScreenX_, winScreenY_, layout_, state_);
}

void WidgetWindow::OnTimer(UINT_PTR timerId) {
    if (timerId == kTimerMetrics) {
        const bool needTopProcs = (panelMode_ == PanelMode::Expanded) && widgetVisible_;
        state_.snapshot = collector_.Sample(needTopProcs);
        UpdateTrayIcon(false);
        RenderNow();

        if (config_.autoCleanEnabled && !cleaning_.load() &&
            state_.snapshot.ramPercent >= config_.autoCleanThresholdPct) {
            const auto now = std::chrono::steady_clock::now();
            const bool cooledDown = !hasAutoCleanedOnce_ ||
                                    std::chrono::duration_cast<std::chrono::seconds>(now - lastAutoCleanTime_).count() >= 60;
            if (cooledDown) {
                lastAutoCleanTime_ = now;
                hasAutoCleanedOnce_ = true;
                TriggerClean(true);
            }
        }
    } else if (timerId == kTimerToast) {
        KillTimer(hwnd_, kTimerToast);
        if (panelMode_ == PanelMode::Toast) {
            panelMode_ = PanelMode::Collapsed;
            state_.hovered = HitZone::None;
            ClampPositionAndUpdateLayout();
            RenderNow();
        }
    } else if (timerId == kTimerAnim) {
        if (cleaning_.load()) {
            state_.animFrame = (state_.animFrame + 1) % 60;
            RenderNow();
        } else {
            KillTimer(hwnd_, kTimerAnim);
        }
    }
}

void WidgetWindow::OnMouseMove(int x, int y) {
    if (dragging_) {
        POINT cur{};
        GetCursorPos(&cur);
        pillScreenX_ = dragStartPillX_ + (cur.x - dragStartCursor_.x);
        pillScreenY_ = dragStartPillY_ + (cur.y - dragStartCursor_.y);
        ClampPositionAndUpdateLayout();
        RenderNow();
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
            TriggerClean(false);
            break;

        case HitZone::ChevronButton:
            KillTimer(hwnd_, kTimerToast);
            panelMode_ = (panelMode_ == PanelMode::Expanded) ? PanelMode::Collapsed : PanelMode::Expanded;
            if (panelMode_ == PanelMode::Expanded) {
                state_.snapshot = collector_.Sample(true);
            }
            ClampPositionAndUpdateLayout();
            RenderNow();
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

        case HitZone::ActionTopmost:
            config_.alwaysOnTop = !config_.alwaysOnTop;
            SaveConfig(config_);
            ApplyTopmostStyle();
            RenderNow();
            break;

        case HitZone::ActionAutoClean:
            config_.autoCleanEnabled = !config_.autoCleanEnabled;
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
            AppendMenuW(themesMenu, flags, kCmdThemeBase + static_cast<UINT>(i), themes_[i].name.c_str());
        }
        AppendMenuW(themesMenu, MF_SEPARATOR, 0, nullptr);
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

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (widgetVisible_ ? MF_CHECKED : 0), kCmdToggleVisible, L"Show Widget");
    AppendMenuW(menu, MF_STRING | (config_.alwaysOnTop ? MF_CHECKED : 0), kCmdToggleTopmost, L"Always on Top");
    AppendMenuW(menu, MF_STRING | (config_.lockPosition ? MF_CHECKED : 0), kCmdToggleLockPos, L"Lock Position");
    AppendMenuW(menu, MF_STRING | (IsStartupEnabled() ? MF_CHECKED : 0), kCmdToggleStartup, L"Start with Windows");
    AppendMenuW(menu, MF_STRING, kCmdResetPosition, L"Reset Position");

    if (!state_.isElevated) {
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, kCmdRestartAdmin, L"Restart as Administrator (Full Standby Clean)");
    }

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdExit, L"Exit RamRocket");

    SetForegroundWindow(hwnd_);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                   screenPt.x, screenPt.y, 0, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

void WidgetWindow::OnCommand(UINT cmdId) {
    if (cmdId >= kCmdThemeBase && cmdId <= kCmdThemeMax) {
        const std::size_t idx = static_cast<std::size_t>(cmdId - kCmdThemeBase);
        if (idx < themes_.size()) {
            ApplyThemeIndex(idx, true);
        }
        return;
    }

    switch (cmdId) {
        case kCmdCleanNow:
            TriggerClean(false);
            break;

        case kCmdReloadThemes:
            ReloadThemes(true);
            ClampPositionAndUpdateLayout();
            UpdateTrayIcon(true);
            RenderNow();
            break;

        case kCmdOpenThemesFolder: {
            const std::wstring dir = GetThemesDirectoryPath();
            CreateDirectoryW(dir.c_str(), nullptr);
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

        case kCmdToggleStartup:
            SetStartupEnabled(!IsStartupEnabled());
            break;

        case kCmdResetPosition:
            config_.hasSavedPosition = false;
            ComputeDefaultPositionIfNeeded();
            config_.hasSavedPosition = true;
            config_.pillX = pillScreenX_;
            config_.pillY = pillScreenY_;
            SaveConfig(config_);
            ClampPositionAndUpdateLayout();
            RenderNow();
            break;

        case kCmdRestartAdmin:
            if (!state_.isElevated && RestartProcessElevated(hwnd_)) {
                DestroyWindow(hwnd_);
            }
            break;

        case kCmdExit:
            DestroyWindow(hwnd_);
            break;
    }
}

void WidgetWindow::TriggerClean(bool /*fromAutoClean*/) {
    bool expected = false;
    if (!cleaning_.compare_exchange_strong(expected, true)) {
        return;
    }
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }

    state_.isCleaning = true;
    state_.animFrame = 0;
    SetTimer(hwnd_, kTimerAnim, 45, nullptr);
    RenderNow();

    CleanOptions opts{};
    opts.trimWorkingSets = config_.trimWorkingSets;
    opts.purgeStandbyList = config_.purgeStandbyList;
    opts.flushModifiedList = config_.flushModifiedList;

    HWND targetHwnd = hwnd_;
    cleanThread_ = std::thread([this, opts, targetHwnd]() {
        auto* rep = new CleanReport(ExecuteMemoryClean(opts));
        cleaning_.store(false);
        if (!PostMessageW(targetHwnd, WM_APP_CLEAN_DONE, 0, reinterpret_cast<LPARAM>(rep))) {
            delete rep;
        }
    });
}

void WidgetWindow::OnCleanFinished(CleanReport* report) {
    if (cleanThread_.joinable()) {
        cleanThread_.join();
    }
    KillTimer(hwnd_, kTimerAnim);
    state_.isCleaning = false;

    if (report) {
        state_.lastClean = *report;
        state_.hasLastClean = true;
        delete report;
    }

    state_.snapshot = collector_.Sample(panelMode_ == PanelMode::Expanded);
    UpdateTrayIcon(false);

    if (widgetVisible_ && panelMode_ != PanelMode::Expanded) {
        panelMode_ = PanelMode::Toast;
        ClampPositionAndUpdateLayout();
        SetTimer(hwnd_, kTimerToast, 4500, nullptr);
    }
    RenderNow();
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
    trayIcon_ = renderer_.CreateTrayIcon(state_.snapshot.ramPercent, state_.theme);
    lastTrayPct_ = state_.snapshot.ramPercent;
    nid.hIcon = trayIcon_ ? trayIcon_ : LoadIconW(nullptr, IDI_APPLICATION);
    std::swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"RamRocket - RAM %d%% | CPU %d%% | Disk %d%%",
                  state_.snapshot.ramPercent, state_.snapshot.cpuPercent, state_.snapshot.diskPercent);

    if (Shell_NotifyIconW(NIM_ADD, &nid)) {
        trayAdded_ = true;
    }
}

void WidgetWindow::UpdateTrayIcon(bool forceIconRefresh) {
    if (!hwnd_ || !trayAdded_) return;

    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_TIP;

    std::swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"RamRocket - RAM %d%% | CPU %d%% | Disk %d%%",
                  state_.snapshot.ramPercent, state_.snapshot.cpuPercent, state_.snapshot.diskPercent);

    if (forceIconRefresh || state_.snapshot.ramPercent != lastTrayPct_) {
        HICON nextIcon = renderer_.CreateTrayIcon(state_.snapshot.ramPercent, state_.theme);
        if (nextIcon) {
            if (trayIcon_) DestroyIcon(trayIcon_);
            trayIcon_ = nextIcon;
            lastTrayPct_ = state_.snapshot.ramPercent;
            nid.uFlags |= NIF_ICON;
            nid.hIcon = trayIcon_;
        }
    }

    Shell_NotifyIconW(NIM_MODIFY, &nid);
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

} // namespace ramrocket
