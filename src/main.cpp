#include "widget_window.hpp"

#include <windows.h>

#include <cstring>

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

    HANDLE hMutex = nullptr;
    const int attempts = isElevatedRestart ? 25 : 1;
    for (int i = 0; i < attempts; ++i) {
        hMutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
        if (hMutex && GetLastError() != ERROR_ALREADY_EXISTS) {
            break;
        }
        if (hMutex) {
            CloseHandle(hMutex);
            hMutex = nullptr;
        }
        if (isElevatedRestart) {
            Sleep(100);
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
