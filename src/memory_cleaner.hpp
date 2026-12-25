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
    bool ntWorkingSetRan = false;
    bool ntStandbyPurged = false;
    bool ntModifiedFlushed = false;

    std::uint64_t beforeInUseBytes = 0;
    std::uint64_t afterInUseBytes = 0;
    std::uint64_t freedInUseBytes = 0;

    std::uint64_t beforeCacheBytes = 0;
    std::uint64_t afterCacheBytes = 0;
    std::uint64_t freedCacheBytes = 0;

    int beforeRamPct = 0;
    int afterRamPct = 0;
};

bool IsProcessElevated();
bool RestartProcessElevated(HWND ownerWindow);
CleanReport ExecuteMemoryClean(const CleanOptions& options);

} // namespace ramrocket
