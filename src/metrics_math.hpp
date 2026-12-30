// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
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

struct GpuEngineSample {
    const wchar_t* instanceName = nullptr;
    double utilization = 0.0;
};

// Aggregates PDH "\GPU Engine(*)\Utilization Percentage" matching Windows Task Manager:
// sums per-PID samples sharing the same physical engine (luid + phys + eng),
// then takes the maximum across all engines and adapters (preventing iGPU+dGPU double-counting).
inline int ComputeMultiEngineGpuPercent(const GpuEngineSample* samples, std::size_t count) {
    if (!samples || count == 0) return 0;
    struct EngineBucket {
        std::uint64_t keyHash = 0;
        double total = 0.0;
    };
    constexpr std::size_t kMaxBuckets = 64;
    EngineBucket buckets[kMaxBuckets]{};
    std::size_t bucketCount = 0;

    for (std::size_t i = 0; i < count; ++i) {
        const double val = samples[i].utilization;
        if (!std::isfinite(val) || val <= 0.0) continue;

        const wchar_t* name = samples[i].instanceName;
        std::uint64_t keyHash = 14695981039346656037ULL;
        if (name && name[0] != L'\0') {
            // Strip leading "pid_<digits>_" so all PIDs on the same GPU engine share one bucket.
            const wchar_t* p = name;
            if (p[0] == L'p' && p[1] == L'i' && p[2] == L'd' && p[3] == L'_') {
                p += 4;
                while (*p >= L'0' && *p <= L'9') ++p;
                if (*p == L'_') ++p;
            }
            while (*p != L'\0') {
                wchar_t ch = *p++;
                if (ch >= L'A' && ch <= L'Z') ch = static_cast<wchar_t>(ch - L'A' + L'a');
                keyHash ^= static_cast<std::uint64_t>(static_cast<std::uint16_t>(ch));
                keyHash *= 1099511628211ULL;
            }
        }
        std::size_t idx = 0;
        for (; idx < bucketCount; ++idx) {
            if (buckets[idx].keyHash == keyHash) {
                buckets[idx].total += val;
                break;
            }
        }
        if (idx == bucketCount && bucketCount < kMaxBuckets) {
            buckets[bucketCount++] = {keyHash, val};
        }
    }

    double maxEngine = 0.0;
    for (std::size_t i = 0; i < bucketCount; ++i) {
        if (buckets[i].total > maxEngine) maxEngine = buckets[i].total;
    }
    return ClampPercent(maxEngine);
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

inline float ClampEffectiveScaleForWorkArea(
    float dpiScale, int userScalePct, float logicalMaxHeight, int workAreaHeight, int marginPx = 16) {
    const float desired = dpiScale * (static_cast<float>(std::clamp(userScalePct, 65, 200)) / 100.0f);
    if (logicalMaxHeight <= 1.0f || workAreaHeight <= marginPx + 64) {
        return desired;
    }
    const float maxAllowed = static_cast<float>(workAreaHeight - marginPx) / logicalMaxHeight;
    return (std::max)(0.55f, (std::min)(desired, maxAllowed));
}

enum class PressureLevel {
    Normal,
    Warn,
    Crit
};

inline PressureLevel ClassifyKernelNonpagedPressure(std::uint64_t nonpagedBytes, std::uint64_t totalPhysBytes) {
    constexpr std::uint64_t k1GB = 1024ULL * 1024 * 1024;
    constexpr std::uint64_t k2GB = 2ULL * k1GB;
    if (nonpagedBytes >= k2GB || (totalPhysBytes > 0 && nonpagedBytes * 100ULL >= totalPhysBytes * 18ULL)) {
        return PressureLevel::Crit;
    }
    if (nonpagedBytes >= k1GB || (totalPhysBytes > 0 && nonpagedBytes * 100ULL >= totalPhysBytes * 10ULL)) {
        return PressureLevel::Warn;
    }
    return PressureLevel::Normal;
}

inline PressureLevel ClassifyCommitPressure(std::uint64_t commitTotal, std::uint64_t commitLimit) {
    if (commitLimit == 0) return PressureLevel::Normal;
    const double pct = (static_cast<double>(commitTotal) * 100.0) / static_cast<double>(commitLimit);
    if (pct >= 95.0) return PressureLevel::Crit;
    if (pct >= 88.0) return PressureLevel::Warn;
    return PressureLevel::Normal;
}

// Pure hysteresis + low-yield exponential backoff policy for Auto-clean.
// Prevents periodic 60s thrashing on busy systems and suppresses triggers during fullscreen apps.
struct AutoCleanPolicy {
    static constexpr std::int64_t kBaseCooldownSec = 60;
    static constexpr std::int64_t kMaxCooldownSec = 1800;
    static constexpr int kHysteresisPct = 5;
    static constexpr std::uint64_t kLowYieldBytes = 128ULL * 1024 * 1024;

    bool hasTriggered = false;
    bool awaitingRecovery = false;
    std::int64_t lastTriggerSec = 0;
    std::int64_t cooldownSec = kBaseCooldownSec;

    void Reset() {
        hasTriggered = false;
        awaitingRecovery = false;
        lastTriggerSec = 0;
        cooldownSec = kBaseCooldownSec;
    }

    bool ShouldTrigger(bool enabled, bool busyCleaning, bool fullscreenActive,
                       int ramPct, int thresholdPct, std::int64_t nowSec) {
        if (!enabled || busyCleaning) return false;
        const int rearmPct = (std::max)(35, thresholdPct - kHysteresisPct);
        if (ramPct <= rearmPct) {
            awaitingRecovery = false;
            cooldownSec = kBaseCooldownSec;
            return false;
        }
        if (fullscreenActive) {
            return false;
        }
        if (ramPct < thresholdPct) {
            return false;
        }
        if (hasTriggered && (nowSec - lastTriggerSec) < cooldownSec) {
            return false;
        }
        // When still elevated without ever dipping below hysteresis, require the active backoff window.
        hasTriggered = true;
        awaitingRecovery = true;
        lastTriggerSec = nowSec;
        return true;
    }

    void RecordCleanResult(int beforeRamPct, int afterRamPct, std::uint64_t freedInUseBytes) {
        const int dropPct = beforeRamPct - afterRamPct;
        if (dropPct < 2 && freedInUseBytes < kLowYieldBytes) {
            if (cooldownSec < 180) cooldownSec = 180;
            else if (cooldownSec < 600) cooldownSec = 600;
            else cooldownSec = kMaxCooldownSec;
        } else {
            cooldownSec = kBaseCooldownSec;
        }
    }
};

struct HotkeySpec {
    unsigned int modifiers = 0; // MOD_CONTROL (0x2) | MOD_ALT (0x1) | MOD_SHIFT (0x4) | MOD_WIN (0x8)
    unsigned int vk = 0;
    std::string canonical;
    bool valid = false;
};

inline HotkeySpec ParseHotkeySpec(const std::string& raw) {
    HotkeySpec out{};
    unsigned int mods = 0;
    unsigned int vk = 0;
    std::string keyLabel;

    std::size_t pos = 0;
    while (pos <= raw.size()) {
        const std::size_t plus = raw.find('+', pos);
        std::string tok = (plus == std::string::npos) ? raw.substr(pos) : raw.substr(pos, plus - pos);
        pos = (plus == std::string::npos) ? (raw.size() + 1) : (plus + 1);

        std::size_t s = tok.find_first_not_of(" \t\r\n");
        if (s == std::string::npos) continue;
        std::size_t e = tok.find_last_not_of(" \t\r\n");
        tok = tok.substr(s, e - s + 1);
        std::string lo = tok;
        for (char& c : lo) {
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }

        if (lo == "ctrl" || lo == "control") {
            mods |= 0x0002u; // MOD_CONTROL
        } else if (lo == "alt") {
            mods |= 0x0001u; // MOD_ALT
        } else if (lo == "shift") {
            mods |= 0x0004u; // MOD_SHIFT
        } else if (lo == "win" || lo == "super") {
            mods |= 0x0008u; // MOD_WIN
        } else if (vk == 0) {
            if (lo.size() == 1 && lo[0] >= 'a' && lo[0] <= 'z') {
                vk = static_cast<unsigned int>('A' + (lo[0] - 'a'));
                keyLabel = std::string(1, static_cast<char>(vk));
            } else if (lo.size() == 1 && lo[0] >= '0' && lo[0] <= '9') {
                vk = static_cast<unsigned int>(lo[0]);
                keyLabel = std::string(1, lo[0]);
            } else if (lo.size() >= 2 && lo[0] == 'f') {
                int fnum = 0;
                bool digitsOk = true;
                for (std::size_t k = 1; k < lo.size(); ++k) {
                    if (lo[k] < '0' || lo[k] > '9') { digitsOk = false; break; }
                    fnum = fnum * 10 + (lo[k] - '0');
                }
                if (digitsOk && fnum >= 1 && fnum <= 12) {
                    vk = static_cast<unsigned int>(0x70 + (fnum - 1)); // VK_F1..VK_F12
                    keyLabel = "F" + std::to_string(fnum);
                } else {
                    return {};
                }
            } else {
                return {};
            }
        } else {
            return {};
        }
    }

    if (mods == 0 || vk == 0) return {};
    out.modifiers = mods;
    out.vk = vk;
    if (mods & 0x0002u) out.canonical += "Ctrl+";
    if (mods & 0x0004u) out.canonical += "Shift+";
    if (mods & 0x0001u) out.canonical += "Alt+";
    if (mods & 0x0008u) out.canonical += "Win+";
    out.canonical += keyLabel;
    out.valid = true;
    return out;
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
    std::string prerelease;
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
    if (i < tag.size() && tag[i] == '-') {
        ++i;
        const std::size_t preStart = i;
        while (i < tag.size() && tag[i] != '+' && tag[i] != ' ' && tag[i] != '\t') {
            ++i;
        }
        if (i == preStart) return {};
        out.prerelease = tag.substr(preStart, i - preStart);
    }
    if (i < tag.size() && tag[i] != '+' && tag[i] != ' ' && tag[i] != '\t') {
        return {};
    }
    out.valid = true;
    return out;
}

inline int CompareSemver(const Semver& a, const Semver& b) {
    if (a.major != b.major) return (a.major > b.major) ? 1 : -1;
    if (a.minor != b.minor) return (a.minor > b.minor) ? 1 : -1;
    if (a.patch != b.patch) return (a.patch > b.patch) ? 1 : -1;
    const bool aPre = !a.prerelease.empty();
    const bool bPre = !b.prerelease.empty();
    if (!aPre && !bPre) return 0;
    if (!aPre && bPre) return 1;  // stable > prerelease
    if (aPre && !bPre) return -1; // prerelease < stable
    if (a.prerelease == b.prerelease) return 0;
    return (a.prerelease > b.prerelease) ? 1 : -1;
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
