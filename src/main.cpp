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

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE /*hPrev*/, PWSTR lpCmdLine, int /*nCmdShow*/) {
    EnablePerMonitorDpiV2();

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
