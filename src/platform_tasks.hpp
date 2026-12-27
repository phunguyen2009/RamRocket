// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include "metrics_math.hpp"

#include <mutex>
#include <string>

namespace ramrocket {

std::wstring FormatTaskActionPath(const std::wstring& exePath);

bool IsElevatedStartupTaskEnabled(const std::wstring& exePath);
bool SetElevatedStartupTaskEnabled(bool enable, const std::wstring& exePath);

struct UpdateCancelState {
    std::mutex mu;
    bool cancelled = false;
    void* activeSession = nullptr; // HINTERNET owned while WinHTTP request is in flight

    bool IsCancelled();
    void Cancel();
};

struct UpdateCheckResult {
    bool ok = false;
    bool hasUpdate = false;
    std::string latestTag;
    std::string releaseUrl;
    std::string error;
};

UpdateCheckResult ParseGitHubReleaseJson(const std::string& json, const Semver& currentVersion);
UpdateCheckResult CheckLatestGitHubRelease(const Semver& currentVersion, UpdateCancelState* cancel = nullptr);

} // namespace ramrocket
