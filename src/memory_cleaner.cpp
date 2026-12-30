// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "memory_cleaner.hpp"
#include "config.hpp"
#include "metrics_math.hpp"

#include <psapi.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <cwchar>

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

// RAII guard enabling a token privilege only for the duration of an operation (least privilege).
class ScopedPrivilege {
public:
    explicit ScopedPrivilege(const wchar_t* privilegeName, bool active = true) {
        if (!active || !privilegeName) return;
        HANDLE rawToken = nullptr;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &rawToken)) {
            return;
        }
        token_.h = rawToken;
        if (!LookupPrivilegeValueW(nullptr, privilegeName, &luid_)) {
            return;
        }
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid_;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

        TOKEN_PRIVILEGES prev{};
        DWORD prevLen = sizeof(prev);
        if (AdjustTokenPrivileges(token_.h, FALSE, &tp, sizeof(tp), &prev, &prevLen) &&
            GetLastError() == ERROR_SUCCESS) {
            enabled_ = true;
            wasAlreadyEnabled_ = (prev.PrivilegeCount > 0 &&
                                  (prev.Privileges[0].Attributes & SE_PRIVILEGE_ENABLED) != 0);
        }
    }

    ~ScopedPrivilege() {
        if (enabled_ && !wasAlreadyEnabled_ && token_.h) {
            TOKEN_PRIVILEGES tp{};
            tp.PrivilegeCount = 1;
            tp.Privileges[0].Luid = luid_;
            tp.Privileges[0].Attributes = 0;
            AdjustTokenPrivileges(token_.h, FALSE, &tp, sizeof(tp), nullptr, nullptr);
        }
    }

    ScopedPrivilege(const ScopedPrivilege&) = delete;
    ScopedPrivilege& operator=(const ScopedPrivilege&) = delete;

private:
    ScopedHandle token_;
    LUID luid_{};
    bool enabled_ = false;
    bool wasAlreadyEnabled_ = false;
};

bool IsSameWindowsSession(DWORD pid, DWORD selfSession) {
    DWORD pidSession = 0;
    return ProcessIdToSessionId(pid, &pidSession) != FALSE && pidSession == selfSession;
}

template <typename Fn>
void ForEachUserProcess(bool requireSameSession, Fn&& fn) {
    ScopedHandle snap{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
    if (!snap.h || snap.h == INVALID_HANDLE_VALUE) return;

    const DWORD selfPid = GetCurrentProcessId();
    DWORD selfSession = 0;
    const bool haveSelfSession = (ProcessIdToSessionId(selfPid, &selfSession) != FALSE);

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (!Process32FirstW(snap.h, &pe)) return;
    do {
        if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4 || pe.th32ProcessID == selfPid) {
            continue;
        }
        if (requireSameSession && haveSelfSession && !IsSameWindowsSession(pe.th32ProcessID, selfSession)) {
            continue;
        }
        fn(pe);
    } while (Process32NextW(snap.h, &pe));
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

int TrimAccessibleWorkingSets(const CleanOptions& options) {
    int trimmed = 0;
    ForEachUserProcess(false, [&](const PROCESSENTRY32W& pe) {
        if (options.skipForegroundApp && options.foregroundPid != 0 &&
            pe.th32ProcessID == options.foregroundPid) {
            return;
        }
        if (!options.excludeProcessKeys.empty()) {
            const std::string key = WideExeToProcessKey(pe.szExeFile);
            if (IsProcessExcluded(key, options.excludeProcessKeys)) {
                return;
            }
        }
        ScopedHandle proc{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA,
                                      FALSE, pe.th32ProcessID)};
        if (!proc.h) return;

        if (EmptyWorkingSet(proc.h) != FALSE) {
            ++trimmed;
        }
    });
    return trimmed;
}

} // namespace

bool ShouldUsePerPidTrim(const CleanOptions& options) {
    return options.skipForegroundApp || !options.excludeProcessKeys.empty();
}

DWORD ResolveSkipForegroundPid(bool skipEnabled, DWORD fgPid, DWORD selfPid, DWORD fallbackExternalPid) {
    if (!skipEnabled) return 0;
    if (fgPid != 0 && fgPid != selfPid) return fgPid;
    if (fallbackExternalPid != 0 && fallbackExternalPid != selfPid) return fallbackExternalPid;
    return 0;
}

bool IsProtectedSystemProcess(const std::string& procKey) {
    const std::string k = NormalizeProcessNameKey(procKey);
    if (k.empty()) return true;
    static const char* const kProtected[] = {
        "system", "idle", "system idle process", "registry", "memory compression",
        "secure system", "smss", "csrss", "wininit", "winlogon", "services",
        "lsass", "lsaiso", "lsm", "dwm", "svchost", "fontdrvhost", "sihost",
        "explorer", "audiodg", "conhost", "ctfmon", "dashost",
        "runtimebroker", "shellexperiencehost", "startmenuexperiencehost",
        "textinputhost", "ramrocket"
    };
    for (const char* p : kProtected) {
        if (k == p) return true;
    }
    return false;
}

bool ShouldAllowProcessGroupTrim(const std::string& procKey) {
    return !IsProtectedSystemProcess(procKey);
}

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
    report.beforeRamPct = before.ramPct;
    report.afterRamPct = before.ramPct;

    const bool anyAction = options.trimWorkingSets ||
                           (report.isElevated && (options.flushModifiedList || options.purgeStandbyList));
    if (!anyAction) {
        return report;
    }

    {
        ScopedPrivilege profPriv(SE_PROF_SINGLE_PROCESS_NAME, report.isElevated);

        if (options.trimWorkingSets) {
            const bool perPidRequired = ShouldUsePerPidTrim(options);
            if (report.isElevated && !perPidRequired) {
                report.ntWorkingSetEmptied = RunNtMemoryListCommand(kMemoryEmptyWorkingSets);
            }
            if (!report.ntWorkingSetEmptied) {
                ScopedPrivilege debugPriv(SE_DEBUG_NAME, report.isElevated);
                report.trimmedProcessCount = TrimAccessibleWorkingSets(options);
            }
        }

        if (report.isElevated && options.flushModifiedList) {
            report.ntModifiedFlushed = RunNtMemoryListCommand(kMemoryFlushModifiedList);
        }

        if (report.isElevated && options.purgeStandbyList) {
            report.ntStandbyPurged = RunNtMemoryListCommand(kMemoryPurgeStandbyList);
        }
    }

    // Brief settle window so reported delta reflects actual sustained memory release.
    Sleep(180);

    const QuickMemState after = ReadQuickMemState();
    report.afterRamPct = after.ramPct;
    report.freedInUseBytes = ComputeFreedBytes(before.inUseBytes, after.inUseBytes);
    report.freedCacheBytes = ComputeFreedBytes(before.cacheBytes, after.cacheBytes);

    return report;
}

CleanReport ExecuteProcessGroupTrim(const std::string& procKey) {
    CleanReport report{};
    report.isElevated = IsProcessElevated();
    const std::string target = NormalizeProcessNameKey(procKey);
    if (!ShouldAllowProcessGroupTrim(target)) return report;

    const QuickMemState before = ReadQuickMemState();
    report.beforeRamPct = before.ramPct;

    {
        ScopedPrivilege debugPriv(SE_DEBUG_NAME, report.isElevated);
        ForEachUserProcess(true, [&](const PROCESSENTRY32W& pe) {
            if (WideExeToProcessKey(pe.szExeFile) != target) {
                return;
            }
            ScopedHandle proc{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA,
                                          FALSE, pe.th32ProcessID)};
            if (!proc.h) return;
            if (EmptyWorkingSet(proc.h) != FALSE) {
                ++report.trimmedProcessCount;
            }
        });
    }

    Sleep(120);
    const QuickMemState after = ReadQuickMemState();
    report.afterRamPct = after.ramPct;
    report.freedInUseBytes = ComputeFreedBytes(before.inUseBytes, after.inUseBytes);
    report.freedCacheBytes = ComputeFreedBytes(before.cacheBytes, after.cacheBytes);
    return report;
}

int TerminateProcessGroup(const std::string& procKey) {
    const std::string target = NormalizeProcessNameKey(procKey);
    if (IsProtectedSystemProcess(target)) {
        return 0;
    }

    int terminated = 0;
    ScopedPrivilege debugPriv(SE_DEBUG_NAME, IsProcessElevated());
    ForEachUserProcess(true, [&](const PROCESSENTRY32W& pe) {
        if (WideExeToProcessKey(pe.szExeFile) != target) {
            return;
        }
        ScopedHandle proc{OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION,
                                      FALSE, pe.th32ProcessID)};
        if (!proc.h) return;

        // Verify live image basename matches target to prevent PID reuse races.
        wchar_t pathBuf[1024]{};
        DWORD pathLen = static_cast<DWORD>(ARRAYSIZE(pathBuf));
        if (!QueryFullProcessImageNameW(proc.h, 0, pathBuf, &pathLen) || pathLen == 0) {
            return;
        }
        const wchar_t* slash = std::wcsrchr(pathBuf, L'\\');
        const wchar_t* baseName = slash ? (slash + 1) : pathBuf;
        if (WideExeToProcessKey(baseName) != target) {
            return;
        }

        if (TerminateProcess(proc.h, 1) != FALSE) {
            ++terminated;
        }
    });
    return terminated;
}

} // namespace ramrocket
