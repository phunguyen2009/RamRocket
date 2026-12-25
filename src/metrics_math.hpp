// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ramrocket {

inline int ClampPercent(double value) {
    if (!std::isfinite(value)) return 0;
    if (value < 0.0) return 0;
    if (value > 100.0) return 100;
    return static_cast<int>(std::lround(value));
}

inline double ComputeCpuUsagePercent(
    std::uint64_t prevIdle, std::uint64_t prevKernel, std::uint64_t prevUser,
    std::uint64_t currIdle, std::uint64_t currKernel, std::uint64_t currUser) {
    if (currIdle < prevIdle || currKernel < prevKernel || currUser < prevUser) {
        return 0.0;
    }
    const std::uint64_t deltaIdle = currIdle - prevIdle;
    const std::uint64_t deltaKernel = currKernel - prevKernel;
    const std::uint64_t deltaUser = currUser - prevUser;
    const std::uint64_t total = deltaKernel + deltaUser;
    if (total == 0 || deltaIdle >= total) {
        return 0.0;
    }
    const std::uint64_t busy = total - deltaIdle;
    return std::clamp((static_cast<double>(busy) * 100.0) / static_cast<double>(total), 0.0, 100.0);
}

inline std::uint64_t ComputeFreedBytes(std::uint64_t beforeInUse, std::uint64_t afterInUse) {
    return (beforeInUse > afterInUse) ? (beforeInUse - afterInUse) : 0;
}

inline std::wstring FormatBytesHuman(std::uint64_t bytes) {
    constexpr double kKB = 1024.0;
    constexpr double kMB = 1024.0 * 1024.0;
    constexpr double kGB = 1024.0 * 1024.0 * 1024.0;
    wchar_t buf[64]{};
    const double d = static_cast<double>(bytes);
    if (d >= kGB) {
        std::swprintf(buf, 64, L"%.2f GB", d / kGB);
    } else if (d >= kMB) {
        std::swprintf(buf, 64, L"%.0f MB", d / kMB);
    } else if (d >= kKB) {
        std::swprintf(buf, 64, L"%.0f KB", d / kKB);
    } else {
        std::swprintf(buf, 64, L"%llu B", static_cast<unsigned long long>(bytes));
    }
    return buf;
}

inline std::wstring FormatBytesCompact(std::uint64_t bytes) {
    constexpr double kMB = 1024.0 * 1024.0;
    constexpr double kGB = 1024.0 * 1024.0 * 1024.0;
    wchar_t buf[64]{};
    const double d = static_cast<double>(bytes);
    if (d >= kGB) {
        std::swprintf(buf, 64, L"%.1f GB", d / kGB);
    } else {
        std::swprintf(buf, 64, L"%.0f MB", d / kMB);
    }
    return buf;
}

struct RectI {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    bool Contains(int px, int py) const {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

struct ClampedPosition {
    int x = 0;
    int y = 0;
    bool openPanelBelow = false;
};

inline ClampedPosition ClampPillToWorkArea(
    int pillX, int pillY, int pillW, int pillH, int panelNeededH,
    int workLeft, int workTop, int workRight, int workBottom,
    int snapDistance = 12) {
    const int maxX = (std::max)(workLeft, workRight - pillW);
    const int maxY = (std::max)(workTop, workBottom - pillH);

    int x = std::clamp(pillX, workLeft, maxX);
    int y = std::clamp(pillY, workTop, maxY);

    if (snapDistance > 0) {
        if (std::abs(x - workLeft) <= snapDistance) x = workLeft;
        else if (std::abs(x - maxX) <= snapDistance) x = maxX;
        if (std::abs(y - workTop) <= snapDistance) y = workTop;
        else if (std::abs(y - maxY) <= snapDistance) y = maxY;
    }

    const int spaceAbove = y - workTop;
    const int spaceBelow = workBottom - (y + pillH);
    const bool canOpenAbove = spaceAbove >= panelNeededH;
    const bool canOpenBelow = spaceBelow >= panelNeededH;
    bool openBelow = false;
    if (!canOpenAbove && canOpenBelow) {
        openBelow = true;
    } else if (!canOpenAbove && !canOpenBelow) {
        openBelow = (spaceBelow > spaceAbove);
    }
    return {x, y, openBelow};
}

inline int ClampWindowYToWorkArea(
    int pillY, int pillOffsetY, int winH, int workTop, int workBottom) {
    const int desiredY = pillY - pillOffsetY;
    const int maxY = (std::max)(workTop, workBottom - winH);
    return std::clamp(desiredY, workTop, maxY);
}

struct WheelStepResult {
    int steps = 0;
    int newAccum = 0;
};

inline WheelStepResult AccumulateWheelSteps(int accum, int delta, int wheelDelta = 120) {
    if (delta == 0 || wheelDelta <= 0) {
        return {0, 0};
    }
    if ((accum > 0 && delta < 0) || (accum < 0 && delta > 0)) {
        accum = 0;
    }
    accum += delta;
    const int steps = accum / wheelDelta;
    accum -= steps * wheelDelta;
    return {steps, accum};
}

} // namespace ramrocket
