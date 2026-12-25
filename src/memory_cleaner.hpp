// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <cstdint>
#include <windows.h>

namespace ramrocket {

struct CleanOptions {
    bool trimWorkingSets = true;
    bool purgeStandbyList = true;
    bool flushModifiedList = false;
};

struct CleanReport {
    bool isElevated = false;
    int trimmedProcessCount = 0;
    bool ntWorkingSetEmptied = false;
    bool ntStandbyPurged = false;

    std::uint64_t freedInUseBytes = 0;
    std::uint64_t freedCacheBytes = 0;

    int beforeRamPct = 0;
    int afterRamPct = 0;
};

bool IsProcessElevated();
bool RestartProcessElevated(HWND ownerWindow);
CleanReport ExecuteMemoryClean(const CleanOptions& options);

} // namespace ramrocket
