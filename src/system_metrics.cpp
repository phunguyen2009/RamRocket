// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "system_metrics.hpp"
#include "config.hpp"
#include "metrics_math.hpp"

#include <pdh.h>
#include <pdhmsg.h>
#include <psapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cwctype>
#include <unordered_map>

namespace ramrocket {

namespace {

std::uint64_t FileTimeToU64(const FILETIME& ft) {
    ULARGE_INTEGER ui{};
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return ui.QuadPart;
}

std::wstring NormalizeProcessName(const wchar_t* exeFile, std::wstring& lowerKey) {
    std::wstring display = exeFile ? exeFile : L"";
    lowerKey = display;
    std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(),
                   [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    if (lowerKey.size() > 4 && lowerKey.compare(lowerKey.size() - 4, 4, L".exe") == 0) {
        display.resize(display.size() - 4);
        lowerKey.resize(lowerKey.size() - 4);
    }
    return display;
}

std::string WideToUtf8Key(const std::wstring& w) {
    if (w.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                        out.data(), needed, nullptr, nullptr);
    return NormalizeProcessNameKey(out);
}

std::vector<ProcessRamEntry> QueryTopProcesses(std::size_t maxCount) {
    ScopedHandle snap{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
    if (!snap.h || snap.h == INVALID_HANDLE_VALUE) {
        return {};
    }

    std::unordered_map<std::wstring, ProcessRamEntry> grouped;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snap.h, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4) continue;

            ScopedHandle proc{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID)};
            if (!proc.h) continue;

            PROCESS_MEMORY_COUNTERS_EX pmc{};
            pmc.cb = sizeof(pmc);
            if (!GetProcessMemoryInfo(proc.h, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
                continue;
            }

            std::wstring key;
            std::wstring disp = NormalizeProcessName(pe.szExeFile, key);
            if (key.empty()) continue;

            auto& entry = grouped[key];
            if (entry.displayName.empty()) {
                entry.displayName = std::move(disp);
                entry.processKey = WideToUtf8Key(key);
            }
            const std::uint64_t memBytes = (pmc.PrivateUsage > 0)
                                               ? static_cast<std::uint64_t>(pmc.PrivateUsage)
                                               : static_cast<std::uint64_t>(pmc.WorkingSetSize);
            entry.workingSetBytes += memBytes;
            entry.instanceCount += 1;
        } while (Process32NextW(snap.h, &pe));
    }

    std::vector<ProcessRamEntry> result;
    result.reserve(grouped.size());
    for (auto& kv : grouped) {
        result.push_back(std::move(kv.second));
    }
    std::sort(result.begin(), result.end(), [](const ProcessRamEntry& a, const ProcessRamEntry& b) {
        return a.workingSetBytes > b.workingSetBytes;
    });
    if (result.size() > maxCount) {
        result.resize(maxCount);
    }
    return result;
}

} // namespace

SystemMetricsCollector::SystemMetricsCollector() {
    FILETIME idle{}, kernel{}, user{};
    if (GetSystemTimes(&idle, &kernel, &user)) {
        prevIdle_ = FileTimeToU64(idle);
        prevKernel_ = FileTimeToU64(kernel);
        prevUser_ = FileTimeToU64(user);
        hasPrevCpu_ = true;
    }

    PDH_HQUERY query = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &query) == ERROR_SUCCESS && query) {
        PDH_HCOUNTER counter = nullptr;
        if (PdhAddEnglishCounterW(query, L"\\PhysicalDisk(_Total)\\% Idle Time", 0, &counter) == ERROR_SUCCESS) {
            pdhQuery_ = query;
            diskCounter_ = counter;
            PdhCollectQueryData(query);
            pdhReady_ = true;
        } else {
            PdhCloseQuery(query);
        }
    }
}

SystemMetricsCollector::~SystemMetricsCollector() {
    if (pdhQuery_) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(pdhQuery_));
        pdhQuery_ = nullptr;
        diskCounter_ = nullptr;
        pdhReady_ = false;
    }
}

SystemSnapshot SystemMetricsCollector::Sample(bool includeTopProcesses) {
    SystemSnapshot snap{};

    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        snap.totalPhysBytes = ms.ullTotalPhys;
        snap.usedPhysBytes = (ms.ullTotalPhys >= ms.ullAvailPhys)
                                 ? (ms.ullTotalPhys - ms.ullAvailPhys)
                                 : 0;
        if (snap.totalPhysBytes > 0) {
            const double pct = (static_cast<double>(snap.usedPhysBytes) * 100.0) /
                               static_cast<double>(snap.totalPhysBytes);
            snap.ramPercent = ClampPercent(pct);
        } else {
            snap.ramPercent = static_cast<int>(ms.dwMemoryLoad);
        }
    }

    PERFORMANCE_INFORMATION pi{};
    pi.cb = sizeof(pi);
    if (GetPerformanceInfo(&pi, sizeof(pi))) {
        const auto pageSize = static_cast<std::uint64_t>(pi.PageSize);
        snap.commitTotalBytes = static_cast<std::uint64_t>(pi.CommitTotal) * pageSize;
        snap.commitLimitBytes = static_cast<std::uint64_t>(pi.CommitLimit) * pageSize;
        snap.kernelNonpagedBytes = static_cast<std::uint64_t>(pi.KernelNonpaged) * pageSize;
        snap.kernelPagedBytes = static_cast<std::uint64_t>(pi.KernelPaged) * pageSize;
        snap.systemCacheBytes = static_cast<std::uint64_t>(pi.SystemCache) * pageSize;
    }

    FILETIME idle{}, kernel{}, user{};
    if (GetSystemTimes(&idle, &kernel, &user)) {
        const auto cIdle = FileTimeToU64(idle);
        const auto cKernel = FileTimeToU64(kernel);
        const auto cUser = FileTimeToU64(user);
        if (hasPrevCpu_) {
            snap.cpuPercent = ClampPercent(
                ComputeCpuUsagePercent(prevIdle_, prevKernel_, prevUser_, cIdle, cKernel, cUser));
        }
        prevIdle_ = cIdle;
        prevKernel_ = cKernel;
        prevUser_ = cUser;
        hasPrevCpu_ = true;
    }

    if (pdhReady_ && pdhQuery_ && diskCounter_) {
        if (PdhCollectQueryData(static_cast<PDH_HQUERY>(pdhQuery_)) == ERROR_SUCCESS) {
            PDH_FMT_COUNTERVALUE fmtVal{};
            if (PdhGetFormattedCounterValue(static_cast<PDH_HCOUNTER>(diskCounter_),
                                            PDH_FMT_DOUBLE, nullptr, &fmtVal) == ERROR_SUCCESS) {
                if (fmtVal.CStatus == PDH_CSTATUS_VALID_DATA || fmtVal.CStatus == PDH_CSTATUS_NEW_DATA) {
                    snap.diskPercent = ClampPercent(100.0 - fmtVal.doubleValue);
                }
            }
        }
    }

    if (includeTopProcesses) {
        snap.topProcesses = QueryTopProcesses(4);
    }

    return snap;
}

} // namespace ramrocket
