// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>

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
    CloseGpuQuery();
    if (pdhQuery_) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(pdhQuery_));
        pdhQuery_ = nullptr;
        diskCounter_ = nullptr;
        pdhReady_ = false;
    }
}

void SystemMetricsCollector::CloseGpuQuery() {
    if (gpuPdhQuery_) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(gpuPdhQuery_));
        gpuPdhQuery_ = nullptr;
        gpuCounter_ = nullptr;
        gpuPdhReady_ = false;
    }
    gpuBuffer_.clear();
    gpuBuffer_.shrink_to_fit();
}

void SystemMetricsCollector::EnsureGpuQuery() {
    if (gpuPdhReady_ && gpuPdhQuery_ && gpuCounter_) return;
    PDH_HQUERY query = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &query) == ERROR_SUCCESS && query) {
        PDH_HCOUNTER counter = nullptr;
        if (PdhAddEnglishCounterW(query, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &counter) == ERROR_SUCCESS) {
            gpuPdhQuery_ = query;
            gpuCounter_ = counter;
            PdhCollectQueryData(query);
            gpuPdhReady_ = true;
        } else {
            PdhCloseQuery(query);
        }
    }
}

void SystemMetricsCollector::SetThirdMetricMode(ThirdMetricMode mode) {
    if (thirdMode_ == mode) return;
    thirdMode_ = mode;
    if (mode == ThirdMetricMode::Gpu) {
        EnsureGpuQuery();
    } else {
        CloseGpuQuery();
    }
    hasPrevNet_ = false;
    prevNetByLuid_.clear();
    prevNetTickMs_ = 0;
}

int SystemMetricsCollector::SampleGpuPercent() {
    if (!gpuPdhReady_ || !gpuPdhQuery_ || !gpuCounter_) {
        return 0;
    }
    if (PdhCollectQueryData(static_cast<PDH_HQUERY>(gpuPdhQuery_)) != ERROR_SUCCESS) {
        return 0;
    }
    DWORD bufSize = static_cast<DWORD>(gpuBuffer_.size());
    DWORD itemCount = 0;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(
        static_cast<PDH_HCOUNTER>(gpuCounter_),
        PDH_FMT_DOUBLE,
        &bufSize,
        &itemCount,
        bufSize > 0 ? reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(gpuBuffer_.data()) : nullptr);
    if (st == static_cast<PDH_STATUS>(PDH_MORE_DATA) && bufSize > 0 && bufSize <= 1024u * 1024u) {
        gpuBuffer_.resize(bufSize);
        itemCount = 0;
        st = PdhGetFormattedCounterArrayW(
            static_cast<PDH_HCOUNTER>(gpuCounter_),
            PDH_FMT_DOUBLE,
            &bufSize,
            &itemCount,
            reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(gpuBuffer_.data()));
    }
    if (st != ERROR_SUCCESS || itemCount == 0 || gpuBuffer_.empty()) {
        return 0;
    }

    const auto* items = reinterpret_cast<const PDH_FMT_COUNTERVALUE_ITEM_W*>(gpuBuffer_.data());
    std::vector<double> vals;
    vals.reserve(itemCount);
    for (DWORD i = 0; i < itemCount; ++i) {
        const DWORD cst = items[i].FmtValue.CStatus;
        if (cst == PDH_CSTATUS_VALID_DATA || cst == PDH_CSTATUS_NEW_DATA) {
            vals.push_back(items[i].FmtValue.doubleValue);
        }
    }
    return ComputeGpuPercentFromSamples(vals.data(), vals.size());
}

std::uint64_t SystemMetricsCollector::SampleNetBytesPerSec() {
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR || !table) {
        return 0;
    }
    std::vector<NetAdapterSample> samples;
    samples.reserve(table->NumEntries);
    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2& row = table->Table[i];
        if (row.OperStatus != IfOperStatusUp) continue;
        if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK || row.Type == IF_TYPE_TUNNEL) continue;
        if (row.InterfaceAndOperStatusFlags.FilterInterface) continue;
        if (!row.InterfaceAndOperStatusFlags.HardwareInterface) continue;
        samples.push_back({
            static_cast<std::uint64_t>(row.InterfaceLuid.Value),
            static_cast<std::uint64_t>(row.InOctets) + static_cast<std::uint64_t>(row.OutOctets)
        });
    }
    FreeMibTable(table);

    const std::uint64_t deltaBytes = ComputePerAdapterNetDelta(prevNetByLuid_, samples.data(), samples.size());
    const std::uint64_t nowMs = GetTickCount64();
    std::uint64_t rate = 0;
    if (hasPrevNet_ && nowMs > prevNetTickMs_) {
        const std::uint64_t deltaMs = nowMs - prevNetTickMs_;
        rate = static_cast<std::uint64_t>((static_cast<double>(deltaBytes) * 1000.0) / static_cast<double>(deltaMs));
    }
    prevNetTickMs_ = nowMs;
    hasPrevNet_ = true;
    return rate;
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

    if (thirdMode_ == ThirdMetricMode::Disk) {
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
    } else if (thirdMode_ == ThirdMetricMode::Gpu) {
        snap.gpuPercent = SampleGpuPercent();
    } else if (thirdMode_ == ThirdMetricMode::Net) {
        snap.netBytesPerSec = SampleNetBytesPerSec();
    }

    if (includeTopProcesses) {
        snap.topProcesses = QueryTopProcesses(4);
    }

    return snap;
}

} // namespace ramrocket
