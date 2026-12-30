// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include "config.hpp"
#include "metrics_math.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ramrocket {

struct ProcessRamEntry {
    std::wstring displayName;
    std::string processKey;
    std::uint64_t workingSetBytes = 0;
    int instanceCount = 0;
};

struct SystemSnapshot {
    int ramPercent = 0;
    int cpuPercent = 0;
    int diskPercent = 0;
    int gpuPercent = 0;
    std::uint64_t netBytesPerSec = 0;
    std::uint64_t netDownBytesPerSec = 0;
    std::uint64_t netUpBytesPerSec = 0;

    std::uint64_t totalPhysBytes = 0;
    std::uint64_t usedPhysBytes = 0;

    std::uint64_t commitTotalBytes = 0;
    std::uint64_t commitLimitBytes = 0;
    std::uint64_t kernelNonpagedBytes = 0;
    std::uint64_t kernelPagedBytes = 0;
    std::uint64_t systemCacheBytes = 0;

    std::vector<ProcessRamEntry> topProcesses;
};

class SystemMetricsCollector {
public:
    SystemMetricsCollector();
    ~SystemMetricsCollector();

    SystemMetricsCollector(const SystemMetricsCollector&) = delete;
    SystemMetricsCollector& operator=(const SystemMetricsCollector&) = delete;

    void SetThirdMetricMode(ThirdMetricMode mode);
    SystemSnapshot Sample(bool includeTopProcesses);
    // Refreshes RAM, Commit, Kernel Pools, System Cache, and optional Top Processes
    // without touching 1-second CPU/Disk/GPU/Net delta baselines.
    void SampleInstantMemory(SystemSnapshot& snap, bool includeTopProcesses) const;

private:
    void CloseDiskQuery();
    void EnsureDiskQuery();
    void CloseGpuQuery();
    void EnsureGpuQuery();
    int SampleDiskPercent();
    int SampleGpuPercent();
    void SampleNetBytesPerSec(std::uint64_t& outTotal, std::uint64_t& outDown, std::uint64_t& outUp);

    ThirdMetricMode thirdMode_ = ThirdMetricMode::Disk;

    void* pdhQuery_ = nullptr;
    void* diskCounter_ = nullptr;
    bool pdhReady_ = false;
    std::uint64_t lastDiskInitAttemptMs_ = 0;

    void* gpuPdhQuery_ = nullptr;
    void* gpuCounter_ = nullptr;
    bool gpuPdhReady_ = false;
    std::uint64_t lastGpuInitAttemptMs_ = 0;
    std::vector<unsigned char> gpuBuffer_;
    std::vector<GpuEngineSample> gpuSamples_;

    bool hasPrevNet_ = false;
    std::unordered_map<std::uint64_t, std::uint64_t> prevNetInByLuid_;
    std::unordered_map<std::uint64_t, std::uint64_t> prevNetOutByLuid_;
    std::uint64_t prevNetTickMs_ = 0;

    bool hasPrevCpu_ = false;
    std::uint64_t prevIdle_ = 0;
    std::uint64_t prevKernel_ = 0;
    std::uint64_t prevUser_ = 0;
};

} // namespace ramrocket
