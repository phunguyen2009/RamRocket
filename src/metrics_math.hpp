// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>

namespace ramrocket {

inline int ClampPercent(double value) {
    if (!std::isfinite(value)) return 0;
    if (value < 0.0) return 0;
    if (value > 100.0) return 100;
    return static_cast<int>(std::lround(value));
}

inline int ComputeGpuPercentFromSamples(const double* values, std::size_t count) {
    if (!values || count == 0) return 0;
    double sum = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        if (std::isfinite(values[i]) && values[i] > 0.0) {
            sum += values[i];
        }
    }
    return ClampPercent(sum);
}

inline std::wstring FormatNetRateCompact(std::uint64_t bytesPerSec) {
    constexpr double kKB = 1024.0;
    constexpr double kMB = 1024.0 * 1024.0;
    constexpr double kGB = 1024.0 * 1024.0 * 1024.0;
    wchar_t buf[32]{};
    const double d = static_cast<double>(bytesPerSec);
    if (d >= 1000.0 * kMB) {
        const double gb = d / kGB;
        if (gb >= 10.0) std::swprintf(buf, 32, L"%.0fG", gb);
        else std::swprintf(buf, 32, L"%.1fG", gb);
    } else if (d >= 1000.0 * kKB) {
        const double mb = d / kMB;
        if (mb >= 10.0) std::swprintf(buf, 32, L"%.0fM", mb);
        else std::swprintf(buf, 32, L"%.1fM", mb);
    } else if (d >= kKB) {
        std::swprintf(buf, 32, L"%.0fK", d / kKB);
    } else {
        std::swprintf(buf, 32, L"%lluB", static_cast<unsigned long long>(bytesPerSec));
    }
    return buf;
}

inline int ComputeNetSparklinePercent(std::uint64_t bytesPerSec) {
    if (bytesPerSec == 0) return 0;
    const double lg = std::log10(static_cast<double>(bytesPerSec));
    const double pct = ((lg - 2.0) / 6.0) * 100.0;
    if (pct < 4.0) return 4;
    return ClampPercent(pct);
}

struct NetAdapterSample {
    std::uint64_t luid = 0;
    std::uint64_t totalOctets = 0;
};

inline std::uint64_t ComputePerAdapterNetDelta(
    std::unordered_map<std::uint64_t, std::uint64_t>& prevByLuid,
    const NetAdapterSample* samples,
    std::size_t count) {
    std::unordered_map<std::uint64_t, std::uint64_t> nextByLuid;
    nextByLuid.reserve(count);
    std::uint64_t deltaTotal = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto luid = samples[i].luid;
        const auto cur = samples[i].totalOctets;
        nextByLuid[luid] = cur;
        auto it = prevByLuid.find(luid);
        // Newly appearing adapters only establish a baseline (0 delta) to avoid reconnect spikes.
        if (it != prevByLuid.end() && cur >= it->second) {
            deltaTotal += (cur - it->second);
        }
    }
    prevByLuid = std::move(nextByLuid);
    return deltaTotal;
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

struct Semver {
    int major = 0;
    int minor = 0;
    int patch = 0;
    bool valid = false;
};

inline Semver ParseSemver(const std::string& tag) {
    Semver out{};
    std::size_t i = 0;
    while (i < tag.size() && (tag[i] == ' ' || tag[i] == '\t')) ++i;
    if (i < tag.size() && (tag[i] == 'v' || tag[i] == 'V')) ++i;
    auto readNum = [&](int& dest) -> bool {
        if (i >= tag.size() || tag[i] < '0' || tag[i] > '9') return false;
        long v = 0;
        int digits = 0;
        while (i < tag.size() && tag[i] >= '0' && tag[i] <= '9') {
            if (++digits > 6) return false;
            v = v * 10 + (tag[i] - '0');
            ++i;
        }
        dest = static_cast<int>(v);
        return true;
    };
    if (!readNum(out.major)) return {};
    if (i >= tag.size() || tag[i] != '.') return {};
    ++i;
    if (!readNum(out.minor)) return {};
    if (i < tag.size() && tag[i] == '.') {
        ++i;
        if (!readNum(out.patch)) return {};
    }
    if (i < tag.size() && tag[i] != '-' && tag[i] != '+' && tag[i] != ' ' && tag[i] != '\t') {
        return {};
    }
    out.valid = true;
    return out;
}

inline int CompareSemver(const Semver& a, const Semver& b) {
    if (a.major != b.major) return (a.major > b.major) ? 1 : -1;
    if (a.minor != b.minor) return (a.minor > b.minor) ? 1 : -1;
    if (a.patch != b.patch) return (a.patch > b.patch) ? 1 : -1;
    return 0;
}

inline bool IsTrustedGitHubReleaseUrl(const std::string& url) {
    static constexpr const char kPrefix[] = "https://github.com/phunguyen2009/RamRocket/releases/";
    constexpr std::size_t kPrefixLen = sizeof(kPrefix) - 1;
    if (url.size() <= kPrefixLen || url.compare(0, kPrefixLen, kPrefix) != 0) {
        return false;
    }
    for (unsigned char ch : url) {
        if (ch <= 0x20 || ch == '"' || ch == '\'' || ch == '<' || ch == '>' || ch == '\\') {
            return false;
        }
    }
    return true;
}

} // namespace ramrocket
