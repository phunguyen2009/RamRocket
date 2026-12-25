// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "widget_window.hpp"

#include <windows.h>

#include <cwchar>

namespace {

constexpr wchar_t kSingleInstanceMutex[] = L"Local\\RamRocketWidget_SingleInstance_v1";

void EnablePerMonitorDpiV2() {
    using SetDpiCtxFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        auto fn = reinterpret_cast<SetDpiCtxFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
        if (fn && fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
            return;
        }
    }
    SetProcessDPIAware();
}

void EnableEcoQos() {
    // Hint Windows 11 Thread Director / EcoQoS to run idle telemetry on efficiency cores.
    struct RrPowerThrottlingState {
        ULONG Version;
        ULONG ControlMask;
        ULONG StateMask;
    };
    using SetProcessInfoFn = BOOL(WINAPI*)(HANDLE, int, LPVOID, DWORD);
    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!kernel32) return;
    auto fn = reinterpret_cast<SetProcessInfoFn>(
        reinterpret_cast<void*>(GetProcAddress(kernel32, "SetProcessInformation")));
    if (!fn) return;
    constexpr int kProcessPowerThrottling = 4;
    RrPowerThrottlingState state{1u, 1u, 1u};
    fn(GetCurrentProcess(), kProcessPowerThrottling, &state, sizeof(state));
}

bool IsWindowsBuildAtLeast(ULONG minBuild) {
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return false;
    auto fn = reinterpret_cast<RtlGetVersionFn>(
        reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion")));
    if (!fn) return false;
    OSVERSIONINFOW info{};
    info.dwOSVersionInfoSize = sizeof(info);
    return (fn(&info) == 0) && (info.dwMajorVersion > 10 ||
                                (info.dwMajorVersion == 10 && info.dwBuildNumber >= minBuild));
}

void EnableSystemDarkMenus() {
    // Undocumented uxtheme ordinals 135/136 enable native Dark Mode Win32 popup menus on Win10 1903+ and Win11.
    if (!IsWindowsBuildAtLeast(18362)) return;
    HMODULE uxtheme = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!uxtheme) return;
    using SetPreferredAppModeFn = int(WINAPI*)(int);
    using FlushMenuThemesFn = void(WINAPI*)();
    auto setMode = reinterpret_cast<SetPreferredAppModeFn>(
        reinterpret_cast<void*>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(135))));
    auto flushMenus = reinterpret_cast<FlushMenuThemesFn>(
        reinterpret_cast<void*>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(136))));
    if (setMode) setMode(1); // AllowDark: follows Windows Light/Dark mode automatically
    if (flushMenus) flushMenus();
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE /*hPrev*/, PWSTR lpCmdLine, int /*nCmdShow*/) {
    EnablePerMonitorDpiV2();
    EnableEcoQos();
    EnableSystemDarkMenus();

    const bool isElevatedRestart = (lpCmdLine != nullptr && std::wcsstr(lpCmdLine, L"--elevated-restart") != nullptr);

    HANDLE hMutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
    bool ownsMutex = false;
    if (!hMutex && isElevatedRestart && GetLastError() == ERROR_ACCESS_DENIED) {
        // Split-admin UAC: wait briefly for the previous user's mutex handle to close before retrying.
        for (int attempt = 0; attempt < 25 && !hMutex; ++attempt) {
            Sleep(200);
            hMutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
        }
    }
    if (hMutex) {
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            ownsMutex = true;
        } else if (isElevatedRestart) {
            const DWORD waitRes = WaitForSingleObject(hMutex, 10000);
            if (waitRes == WAIT_OBJECT_0 || waitRes == WAIT_ABANDONED) {
                ownsMutex = true;
            }
        }
        if (!ownsMutex) {
            CloseHandle(hMutex);
            hMutex = nullptr;
        }
    }

    if (!hMutex) {
        HWND existing = FindWindowW(ramrocket::kWidgetWindowClass, nullptr);
        if (existing) {
            PostMessageW(existing, ramrocket::WM_APP_BRING_TO_FRONT, 0, 0);
        }
        return 0;
    }

    int exitCode = 0;
    {
        ramrocket::WidgetWindow widget;
        if (widget.Create(hInstance)) {
            widget.Show();
            exitCode = widget.RunMessageLoop();
        } else {
            exitCode = 1;
        }
    }

    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
    return exitCode;
}
