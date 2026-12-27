// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#pragma once

#include <string>

namespace ramrocket {

std::wstring FormatTaskActionPath(const std::wstring& exePath);

bool IsElevatedStartupTaskEnabled(const std::wstring& exePath);
bool SetElevatedStartupTaskEnabled(bool enable, const std::wstring& exePath);

} // namespace ramrocket
