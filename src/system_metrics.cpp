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
#include <cstddef>
#include <cwctype>
#include <unordered_map>

namespace ramrocket {

namespace {

constexpr std::uint64_t kPdhRetryIntervalMs = 30000ULL;

// Binary-compatible with Windows 10 2004+/11 SDK PROCESS_MEMORY_COUNTERS_EX2
// (not declared in MinGW-w64 psapi.h).
struct RrProcessMemoryCountersEx2 {
    DWORD cb;
    DWORD PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
    SIZE_T PrivateUsage;
    SIZE_T PrivateWorkingSetSize;
    ULONGLONG SharedCommitUsage;
};

static_assert(offsetof(RrProcessMemoryCountersEx2, PrivateWorkingSetSize) == sizeof(PROCESS_MEMORY_COUNTERS_EX),
              "RrProcessMemoryCountersEx2 ABI layout mismatch");

std::uint64_t FileTimeToU64(const FILETIME& ft) {
    ULARGE_INTEGER ui{};
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return ui.QuadPart;
}

std::wstring NormalizeProcessName(const wchar_t* exeFile, std::wstring& lowerKey) {
    std::wstring display = exeFile ? exeFile : L"";
    lowerKey = display;
    if (!lowerKey.empty()) {
        CharLowerBuffW(lowerKey.data(), static_cast<DWORD>(lowerKey.size()));
    }
    if (lowerKey.size() > 4 && lowerKey.compare(lowerKey.size() - 4, 4, L".exe") == 0) {
        display.resize(display.size() - 4);
        lowerKey.resize(lowerKey.size() - 4);
    }
    return display;
}

std::uint64_t QueryProcessActiveWorkingSet(HANDLE hProc) {
    RrProcessMemoryCountersEx2 pmc2{};
    pmc2.cb = sizeof(pmc2);
    if (GetProcessMemoryInfo(hProc, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc2), sizeof(pmc2))) {
        if (pmc2.PrivateWorkingSetSize > 0) {
            return static_cast<std::uint64_t>(pmc2.PrivateWorkingSetSize);
        }
        return static_cast<std::uint64_t>(pmc2.WorkingSetSize);
    }

    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(hProc, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        return static_cast<std::uint64_t>(pmc.WorkingSetSize);
    }
    return 0;
}

std::vector<ProcessRamEntry> QueryTopProcesses(std::size_t maxCount) {
    ScopedHandle snap{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
    if (!snap.h || snap.h == INVALID_HANDLE_VALUE) {
        return {};
    }

    DWORD selfSession = 0;
    const bool haveSelfSession = (ProcessIdToSessionId(GetCurrentProcessId(), &selfSession) != FALSE);

    std::unordered_map<std::wstring, ProcessRamEntry> grouped;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snap.h, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4) continue;
            if (haveSelfSession) {
                DWORD pidSession = 0;
                if (!ProcessIdToSessionId(pe.th32ProcessID, &pidSession) || pidSession != selfSession) {
                    continue;
                }
            }

            ScopedHandle proc{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID)};
            if (!proc.h) continue;

            const std::uint64_t memBytes = QueryProcessActiveWorkingSet(proc.h);
            if (memBytes == 0) continue;

            std::wstring key;
            std::wstring disp = NormalizeProcessName(pe.szExeFile, key);
            if (key.empty()) continue;

            auto& entry = grouped[key];
            if (entry.displayName.empty()) {
                entry.displayName = std::move(disp);
                entry.processKey = WideExeToProcessKey(pe.szExeFile);
            }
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

void FillMemorySnapshot(SystemSnapshot& snap) {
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
    EnsureDiskQuery();
}

SystemMetricsCollector::~SystemMetricsCollector() {
    CloseGpuQuery();
    CloseDiskQuery();
}

void SystemMetricsCollector::CloseDiskQuery() {
    if (pdhQuery_) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(pdhQuery_));
        pdhQuery_ = nullptr;
        diskCounter_ = nullptr;
        pdhReady_ = false;
    }
}

void SystemMetricsCollector::EnsureDiskQuery() {
    if (pdhReady_ && pdhQuery_ && diskCounter_) return;
    const std::uint64_t now = GetTickCount64();
    if (lastDiskInitAttemptMs_ != 0 && (now - lastDiskInitAttemptMs_) < kPdhRetryIntervalMs) {
        return;
    }
    lastDiskInitAttemptMs_ = now;

    PDH_HQUERY query = nullptr;
    const PDH_STATUS openSt = PdhOpenQueryW(nullptr, 0, &query);
    if (openSt == ERROR_SUCCESS && query) {
        PDH_HCOUNTER counter = nullptr;
        const PDH_STATUS addSt = PdhAddEnglishCounterW(query, L"\\PhysicalDisk(_Total)\\% Idle Time", 0, &counter);
        if (addSt == ERROR_SUCCESS) {
            pdhQuery_ = query;
            diskCounter_ = counter;
            PdhCollectQueryData(query);
            pdhReady_ = true;
            return;
        }
        DiagLogCode(L"PDH", L"Disk counter init failed", static_cast<long long>(addSt));
        PdhCloseQuery(query);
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
    gpuSamples_.clear();
    gpuSamples_.shrink_to_fit();
}

void SystemMetricsCollector::EnsureGpuQuery() {
    if (gpuPdhReady_ && gpuPdhQuery_ && gpuCounter_) return;
    const std::uint64_t now = GetTickCount64();
    if (lastGpuInitAttemptMs_ != 0 && (now - lastGpuInitAttemptMs_) < kPdhRetryIntervalMs) {
        return;
    }
    lastGpuInitAttemptMs_ = now;

    PDH_HQUERY query = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &query) == ERROR_SUCCESS && query) {
        PDH_HCOUNTER counter = nullptr;
        const PDH_STATUS addSt = PdhAddEnglishCounterW(
            query, L"\\GPU Engine(*)\\Utilization Percentage", 0, &counter);
        if (addSt == ERROR_SUCCESS) {
            gpuPdhQuery_ = query;
            gpuCounter_ = counter;
            PdhCollectQueryData(query);
            gpuPdhReady_ = true;
            return;
        }
        DiagLogCode(L"PDH", L"GPU counter init failed", static_cast<long long>(addSt));
        PdhCloseQuery(query);
    }
}

void SystemMetricsCollector::SetThirdMetricMode(ThirdMetricMode mode) {
    if (thirdMode_ == mode) return;
    thirdMode_ = mode;
    if (mode == ThirdMetricMode::Disk) {
        CloseGpuQuery();
        lastDiskInitAttemptMs_ = 0;
        EnsureDiskQuery();
    } else if (mode == ThirdMetricMode::Gpu) {
        CloseDiskQuery();
        lastGpuInitAttemptMs_ = 0;
        EnsureGpuQuery();
    } else {
        CloseDiskQuery();
        CloseGpuQuery();
    }
    hasPrevNet_ = false;
    prevNetInByLuid_.clear();
    prevNetOutByLuid_.clear();
    prevNetTickMs_ = 0;
}

int SystemMetricsCollector::SampleDiskPercent() {
    if (!pdhReady_) {
        EnsureDiskQuery();
    }
    if (!pdhReady_ || !pdhQuery_ || !diskCounter_) {
        return 0;
    }
    if (PdhCollectQueryData(static_cast<PDH_HQUERY>(pdhQuery_)) != ERROR_SUCCESS) {
        return 0;
    }
    PDH_FMT_COUNTERVALUE fmtVal{};
    if (PdhGetFormattedCounterValue(static_cast<PDH_HCOUNTER>(diskCounter_),
                                    PDH_FMT_DOUBLE, nullptr, &fmtVal) == ERROR_SUCCESS) {
        if (fmtVal.CStatus == PDH_CSTATUS_VALID_DATA || fmtVal.CStatus == PDH_CSTATUS_NEW_DATA) {
            return ClampPercent(100.0 - fmtVal.doubleValue);
        }
    }
    return 0;
}

int SystemMetricsCollector::SampleGpuPercent() {
    if (!gpuPdhReady_) {
        EnsureGpuQuery();
    }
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
    if (st == static_cast<PDH_STATUS>(PDH_MORE_DATA) && bufSize > 0 && bufSize <= 2u * 1024u * 1024u) {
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
    gpuSamples_.clear();
    if (gpuSamples_.capacity() < itemCount) {
        gpuSamples_.reserve(itemCount);
    }
    for (DWORD i = 0; i < itemCount; ++i) {
        const DWORD cst = items[i].FmtValue.CStatus;
        if (cst == PDH_CSTATUS_VALID_DATA || cst == PDH_CSTATUS_NEW_DATA) {
            gpuSamples_.push_back({items[i].szName, items[i].FmtValue.doubleValue});
        }
    }
    return ComputeMultiEngineGpuPercent(gpuSamples_.data(), gpuSamples_.size());
}

void SystemMetricsCollector::SampleNetBytesPerSec(
    std::uint64_t& outTotal, std::uint64_t& outDown, std::uint64_t& outUp) {
    outTotal = 0;
    outDown = 0;
    outUp = 0;

    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR || !table) {
        return;
    }
    std::vector<NetAdapterSample> hwIn, hwOut;
    std::vector<NetAdapterSample> virtIn, virtOut;
    hwIn.reserve(table->NumEntries);
    hwOut.reserve(table->NumEntries);

    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2& row = table->Table[i];
        if (row.OperStatus != IfOperStatusUp) continue;
        if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK || row.Type == IF_TYPE_TUNNEL) continue;
        if (row.InterfaceAndOperStatusFlags.FilterInterface) continue;
        const auto luid = static_cast<std::uint64_t>(row.InterfaceLuid.Value);
        if (row.InterfaceAndOperStatusFlags.HardwareInterface) {
            hwIn.push_back({luid, static_cast<std::uint64_t>(row.InOctets)});
            hwOut.push_back({luid, static_cast<std::uint64_t>(row.OutOctets)});
        } else {
            virtIn.push_back({luid, static_cast<std::uint64_t>(row.InOctets)});
            virtOut.push_back({luid, static_cast<std::uint64_t>(row.OutOctets)});
        }
    }
    FreeMibTable(table);

    // Prefer physical hardware NICs (avoids double-counting VPN-over-LAN),
    // but fall back to virtual/PPPoE NICs when no hardware NIC is UP (e.g. VMs).
    const auto& inSamples = !hwIn.empty() ? hwIn : virtIn;
    const auto& outSamples = !hwOut.empty() ? hwOut : virtOut;

    const std::uint64_t deltaDown = ComputePerAdapterNetDelta(prevNetInByLuid_, inSamples.data(), inSamples.size());
    const std::uint64_t deltaUp = ComputePerAdapterNetDelta(prevNetOutByLuid_, outSamples.data(), outSamples.size());
    const std::uint64_t nowMs = GetTickCount64();
    if (hasPrevNet_ && nowMs > prevNetTickMs_) {
        const std::uint64_t deltaMs = nowMs - prevNetTickMs_;
        outDown = static_cast<std::uint64_t>((static_cast<double>(deltaDown) * 1000.0) / static_cast<double>(deltaMs));
        outUp = static_cast<std::uint64_t>((static_cast<double>(deltaUp) * 1000.0) / static_cast<double>(deltaMs));
        outTotal = outDown + outUp;
    }
    prevNetTickMs_ = nowMs;
    hasPrevNet_ = true;
}

void SystemMetricsCollector::SampleInstantMemory(SystemSnapshot& snap, bool includeTopProcesses) const {
    FillMemorySnapshot(snap);
    if (includeTopProcesses) {
        snap.topProcesses = QueryTopProcesses(4);
    }
}

SystemSnapshot SystemMetricsCollector::Sample(bool includeTopProcesses) {
    SystemSnapshot snap{};
    FillMemorySnapshot(snap);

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
        snap.diskPercent = SampleDiskPercent();
    } else if (thirdMode_ == ThirdMetricMode::Gpu) {
        snap.gpuPercent = SampleGpuPercent();
    } else if (thirdMode_ == ThirdMetricMode::Net) {
        SampleNetBytesPerSec(snap.netBytesPerSec, snap.netDownBytesPerSec, snap.netUpBytesPerSec);
    }

    if (includeTopProcesses) {
        snap.topProcesses = QueryTopProcesses(4);
    }

    return snap;
}

} // namespace ramrocket
