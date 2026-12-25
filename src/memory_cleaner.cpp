#include "memory_cleaner.hpp"
#include "config.hpp"
#include "metrics_math.hpp"

#include <psapi.h>
#include <shellapi.h>
#include <tlhelp32.h>

namespace ramrocket {

namespace {

using NtSetSystemInformationFn = LONG(NTAPI*)(ULONG SystemInformationClass,
                                              PVOID SystemInformation,
                                              ULONG SystemInformationLength);

// Windows NT SystemMemoryListInformation (class 80) commands
constexpr ULONG kSystemMemoryListInformation = 80;
constexpr ULONG kMemoryEmptyWorkingSets = 2;
constexpr ULONG kMemoryFlushModifiedList = 3;
constexpr ULONG kMemoryPurgeStandbyList = 4;

struct ScopedHandle {
    HANDLE h = nullptr;
    ~ScopedHandle() {
        if (h && h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
    }
};

bool EnableTokenPrivilege(const wchar_t* privilegeName) {
    HANDLE rawToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &rawToken)) {
        return false;
    }
    ScopedHandle token{rawToken};

    LUID luid{};
    if (!LookupPrivilegeValueW(nullptr, privilegeName, &luid)) {
        return false;
    }

    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (!AdjustTokenPrivileges(token.h, FALSE, &tp, sizeof(tp), nullptr, nullptr)) {
        return false;
    }
    return GetLastError() == ERROR_SUCCESS;
}

bool RunNtMemoryListCommand(ULONG command) {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return false;

    auto fn = reinterpret_cast<NtSetSystemInformationFn>(
        reinterpret_cast<void*>(GetProcAddress(ntdll, "NtSetSystemInformation")));
    if (!fn) return false;

    ULONG cmd = command;
    const LONG status = fn(kSystemMemoryListInformation, &cmd, sizeof(cmd));
    return status >= 0; // NT_SUCCESS
}

struct QuickMemState {
    std::uint64_t inUseBytes = 0;
    std::uint64_t cacheBytes = 0;
    int ramPct = 0;
};

QuickMemState ReadQuickMemState() {
    QuickMemState st{};
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms) && ms.ullTotalPhys > 0) {
        st.inUseBytes = (ms.ullTotalPhys >= ms.ullAvailPhys)
                            ? (ms.ullTotalPhys - ms.ullAvailPhys)
                            : 0;
        st.ramPct = ClampPercent((static_cast<double>(st.inUseBytes) * 100.0) /
                                 static_cast<double>(ms.ullTotalPhys));
    }

    PERFORMANCE_INFORMATION pi{};
    pi.cb = sizeof(pi);
    if (GetPerformanceInfo(&pi, sizeof(pi))) {
        st.cacheBytes = static_cast<std::uint64_t>(pi.SystemCache) *
                        static_cast<std::uint64_t>(pi.PageSize);
    }
    return st;
}

int TrimAccessibleWorkingSets() {
    ScopedHandle snap{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
    if (!snap.h || snap.h == INVALID_HANDLE_VALUE) {
        return 0;
    }

    const DWORD selfPid = GetCurrentProcessId();
    int trimmed = 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snap.h, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4 || pe.th32ProcessID == selfPid) {
                continue;
            }
            ScopedHandle proc{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA,
                                          FALSE, pe.th32ProcessID)};
            if (!proc.h) continue;

            if (EmptyWorkingSet(proc.h) != FALSE) {
                ++trimmed;
            }
        } while (Process32NextW(snap.h, &pe));
    }
    return trimmed;
}

} // namespace

bool IsProcessElevated() {
    HANDLE rawToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawToken)) {
        return false;
    }
    ScopedHandle token{rawToken};
    TOKEN_ELEVATION elev{};
    DWORD outSize = 0;
    if (!GetTokenInformation(token.h, TokenElevation, &elev, sizeof(elev), &outSize)) {
        return false;
    }
    return elev.TokenIsElevated != 0;
}

bool RestartProcessElevated(HWND ownerWindow) {
    const std::wstring exe = GetExecutablePath();
    if (exe.empty()) return false;
    const auto res = reinterpret_cast<INT_PTR>(
        ShellExecuteW(ownerWindow, L"runas", exe.c_str(), L"--elevated-restart", nullptr, SW_SHOWNORMAL));
    return res > 32;
}

CleanReport ExecuteMemoryClean(const CleanOptions& options) {
    CleanReport report{};
    report.isElevated = IsProcessElevated();

    const QuickMemState before = ReadQuickMemState();
    report.beforeInUseBytes = before.inUseBytes;
    report.beforeCacheBytes = before.cacheBytes;
    report.beforeRamPct = before.ramPct;

    if (report.isElevated) {
        EnableTokenPrivilege(SE_PROF_SINGLE_PROCESS_NAME);
        EnableTokenPrivilege(SE_INCREASE_QUOTA_NAME);
    }

    if (options.trimWorkingSets) {
        report.trimmedProcessCount = TrimAccessibleWorkingSets();
        if (report.isElevated) {
            report.ntWorkingSetRan = RunNtMemoryListCommand(kMemoryEmptyWorkingSets);
        }
    }

    if (report.isElevated && options.flushModifiedList) {
        report.ntModifiedFlushed = RunNtMemoryListCommand(kMemoryFlushModifiedList);
    }

    if (report.isElevated && options.purgeStandbyList) {
        report.ntStandbyPurged = RunNtMemoryListCommand(kMemoryPurgeStandbyList);
    }

    // Brief settle window so reported delta reflects actual sustained memory release.
    Sleep(180);

    const QuickMemState after = ReadQuickMemState();
    report.afterInUseBytes = after.inUseBytes;
    report.afterCacheBytes = after.cacheBytes;
    report.afterRamPct = after.ramPct;
    report.freedInUseBytes = ComputeFreedBytes(before.inUseBytes, after.inUseBytes);
    report.freedCacheBytes = ComputeFreedBytes(before.cacheBytes, after.cacheBytes);

    return report;
}

} // namespace ramrocket
