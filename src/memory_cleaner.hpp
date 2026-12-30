// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <windows.h>

namespace ramrocket {

struct CleanOptions {
    bool trimWorkingSets = true;
    bool purgeStandbyList = true;
    bool flushModifiedList = false;
    bool skipForegroundApp = false;
    DWORD foregroundPid = 0;
    std::vector<std::string> excludeProcessKeys;
};

struct CleanReport {
    bool isElevated = false;
    int trimmedProcessCount = 0;
    bool ntWorkingSetEmptied = false;
    bool ntStandbyPurged = false;
    bool ntModifiedFlushed = false;

    std::uint64_t freedInUseBytes = 0;
    std::uint64_t freedCacheBytes = 0;

    int beforeRamPct = 0;
    int afterRamPct = 0;
};

bool ShouldUsePerPidTrim(const CleanOptions& options);
DWORD ResolveSkipForegroundPid(bool skipEnabled, DWORD fgPid, DWORD selfPid, DWORD fallbackExternalPid);
bool IsProtectedSystemProcess(const std::string& procKey);
bool ShouldAllowProcessGroupTrim(const std::string& procKey);
bool IsProcessElevated();
bool RestartProcessElevated(HWND ownerWindow);
CleanReport ExecuteMemoryClean(const CleanOptions& options);
CleanReport ExecuteProcessGroupTrim(const std::string& procKey);
int TerminateProcessGroup(const std::string& procKey);

} // namespace ramrocket
