// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <cstdint>
#include <string>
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

    SystemSnapshot Sample(bool includeTopProcesses);

private:
    void* pdhQuery_ = nullptr;
    void* diskCounter_ = nullptr;
    bool pdhReady_ = false;

    bool hasPrevCpu_ = false;
    std::uint64_t prevIdle_ = 0;
    std::uint64_t prevKernel_ = 0;
    std::uint64_t prevUser_ = 0;
};

} // namespace ramrocket
