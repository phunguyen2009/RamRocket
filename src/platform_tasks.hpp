// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include "metrics_math.hpp"

#include <atomic>
#include <string>

namespace ramrocket {

std::wstring FormatTaskActionPath(const std::wstring& exePath);
bool IsPathInAdminProtectedDirectory(const std::wstring& exePath);

bool IsElevatedStartupTaskEnabled(const std::wstring& exePath);
bool SetElevatedStartupTaskEnabled(bool enable, const std::wstring& exePath);

class UpdateCancelState {
public:
    UpdateCancelState();
    ~UpdateCancelState();

    UpdateCancelState(const UpdateCancelState&) = delete;
    UpdateCancelState& operator=(const UpdateCancelState&) = delete;

    bool IsCancelled() const;
    void Cancel();
    void* NativeEventHandle() const { return cancelEvent_; }

private:
    std::atomic<bool> cancelled_{false};
    void* cancelEvent_ = nullptr; // Manual-reset Win32 HANDLE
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
