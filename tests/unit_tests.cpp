// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "config.hpp"
#include "memory_cleaner.hpp"
#include "metrics_math.hpp"
#include "platform_tasks.hpp"
#include "renderer.hpp"
#include "system_metrics.hpp"
#include "theme.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <set>
#include <string>
#include <unordered_map>

namespace {

int gFailures = 0;

void Check(bool cond, const char* expr, int line) {
    if (!cond) {
        std::fprintf(stderr, "FAIL (line %d): %s\n", line, expr);
        ++gFailures;
    }
}

#define CHECK(expr) Check(static_cast<bool>(expr), #expr, __LINE__)

void TestMetricsMath() {
    using namespace ramrocket;

    CHECK(ClampPercent(std::numeric_limits<double>::quiet_NaN()) == 0);
    CHECK(ClampPercent(std::numeric_limits<double>::infinity()) == 0);
    CHECK(ClampPercent(-5.0) == 0);
    CHECK(ClampPercent(105.0) == 100);
    CHECK(ClampPercent(49.6) == 50);

    CHECK(ComputeCpuUsagePercent(100, 200, 100, 150, 300, 200) == 75.0);
    CHECK(ComputeCpuUsagePercent(100, 200, 100, 100, 200, 100) == 0.0);
    CHECK(ComputeCpuUsagePercent(200, 200, 100, 100, 300, 200) == 0.0); // counter rollback
    CHECK(ComputeCpuUsagePercent(100, 200, 100, 300, 300, 100) == 0.0); // idle >= total

    CHECK(ComputeFreedBytes(500, 300) == 200);
    CHECK(ComputeFreedBytes(300, 500) == 0);

    CHECK(FormatBytesHuman(512) == L"512 B");
    CHECK(FormatBytesHuman(2048) == L"2 KB");
    CHECK(FormatBytesHuman(10ULL * 1024 * 1024) == L"10 MB");
    CHECK(FormatBytesHuman(2ULL * 1024 * 1024 * 1024) == L"2.00 GB");
    CHECK(FormatBytesCompact(512ULL * 1024 * 1024) == L"512 MB");
    CHECK(FormatBytesCompact(3ULL * 1024 * 1024 * 1024) == L"3.0 GB");

    // Smooth-scroll touchpad fractional wheel accumulation
    auto w1 = AccumulateWheelSteps(0, 40, 120);
    CHECK(w1.steps == 0 && w1.newAccum == 40);
    auto w2 = AccumulateWheelSteps(w1.newAccum, 40, 120);
    CHECK(w2.steps == 0 && w2.newAccum == 80);
    auto w3 = AccumulateWheelSteps(w2.newAccum, 60, 120);
    CHECK(w3.steps == 1 && w3.newAccum == 20);
    // Direction reversal discards residual opposite accumulation
    auto w4 = AccumulateWheelSteps(w3.newAccum, -120, 120);
    CHECK(w4.steps == -1 && w4.newAccum == 0);
    auto w5 = AccumulateWheelSteps(50, 0, 120);
    CHECK(w5.steps == 0 && w5.newAccum == 0);

    // Review Focus #4: GPU multi-engine sample summation & clamping
    CHECK(ComputeGpuPercentFromSamples(nullptr, 0) == 0);
    const double gpuSamples1[] = {12.4, 30.6, -5.0, std::numeric_limits<double>::quiet_NaN()};
    CHECK(ComputeGpuPercentFromSamples(gpuSamples1, 4) == 43);
    const double gpuSamplesOver[] = {80.0, 60.0};
    CHECK(ComputeGpuPercentFromSamples(gpuSamplesOver, 2) == 100);

    // Compact network rate formatting (<= 5 chars to fit pill & compact strip)
    CHECK(FormatNetRateCompact(0) == L"0B");
    CHECK(FormatNetRateCompact(800) == L"800B");
    CHECK(FormatNetRateCompact(12ULL * 1024) == L"12K");
    CHECK(FormatNetRateCompact(4500000ULL) == L"4.3M");
    CHECK(FormatNetRateCompact(1288490188ULL) == L"1.2G");

    // Monotonic logarithmic sparkline scaling for network traffic
    const int n0 = ComputeNetSparklinePercent(0);
    const int n10k = ComputeNetSparklinePercent(10ULL * 1024);
    const int n1m = ComputeNetSparklinePercent(1024ULL * 1024);
    const int n100m = ComputeNetSparklinePercent(100ULL * 1024 * 1024);
    CHECK(n0 == 0);
    CHECK(n10k >= 15 && n10k <= 40);
    CHECK(n1m > n10k && n1m >= 50 && n1m <= 75);
    CHECK(n100m == 100);

    // Fix #3: per-LUID network delta prevents fake multi-GB/s spike on NIC reconnect
    std::unordered_map<std::uint64_t, std::uint64_t> netPrev;
    const NetAdapterSample tick1[] = {{1001ULL, 50000000000ULL}};
    CHECK(ComputePerAdapterNetDelta(netPrev, tick1, 1) == 0);
    const NetAdapterSample tick2[] = {{1001ULL, 50001000000ULL}};
    CHECK(ComputePerAdapterNetDelta(netPrev, tick2, 1) == 1000000ULL);
    // NIC 2002 reconnects with 80 GB lifetime octets -> must contribute 0 on first appearance
    const NetAdapterSample tick3[] = {{1001ULL, 50001500000ULL}, {2002ULL, 80000000000ULL}};
    CHECK(ComputePerAdapterNetDelta(netPrev, tick3, 2) == 500000ULL);
    // NIC 2002 disappears and NIC 1001 counter rolls back -> 0 delta and LUID 2002 pruned
    const NetAdapterSample tick4[] = {{1001ULL, 100ULL}};
    CHECK(ComputePerAdapterNetDelta(netPrev, tick4, 1) == 0);
    CHECK(netPrev.size() == 1);

    // Semver parsing & comparison (including prerelease precedence)
    const Semver v141 = ParseSemver("v1.4.1");
    const Semver v150 = ParseSemver("1.5.0");
    const Semver v1100 = ParseSemver("v1.10.0");
    const Semver v199 = ParseSemver("v1.9.9");
    const Semver v160rc1 = ParseSemver("v1.6.0-rc.1");
    const Semver v160 = ParseSemver("v1.6.0");
    CHECK(v141.valid && v141.major == 1 && v141.minor == 4 && v141.patch == 1);
    CHECK(v150.valid && CompareSemver(v150, v141) == 1);
    CHECK(CompareSemver(v141, v150) == -1);
    CHECK(CompareSemver(v150, ParseSemver("v1.5.0")) == 0);
    CHECK(CompareSemver(v1100, v199) == 1);
    CHECK(v160rc1.valid && v160rc1.prerelease == "rc.1");
    CHECK(CompareSemver(v160rc1, v160) == -1);
    CHECK(CompareSemver(v160, v160rc1) == 1);
    CHECK(CompareSemver(v160rc1, v150) == 1);
    CHECK(!ParseSemver("v1.6.0-").valid);
    CHECK(!ParseSemver("not-a-version").valid);

    // Multi-engine per-adapter GPU utilization aggregation (Task Manager parity)
    const GpuEngineSample gpuMulti[] = {
        {L"pid_100_luid_0x00000000_0x0000AAAA_phys_0_eng_0_engtype_3D", 30.0},
        {L"pid_200_luid_0x00000000_0x0000AAAA_phys_0_eng_0_engtype_3D", 25.0},
        {L"pid_300_luid_0x00000000_0x0000AAAA_phys_0_eng_2_engtype_VideoDecode", 40.0},
        {L"pid_400_luid_0x00000000_0x0000BBBB_phys_0_eng_0_engtype_3D", 45.0},
        {L"pid_500_luid_0x00000000_0x0000BBBB_phys_0_eng_0_engtype_3D", std::numeric_limits<double>::quiet_NaN()}
    };
    // Adapter A eng_0 = 55%, Adapter A VideoDecode = 40%, Adapter B eng_0 = 45% => max = 55% (not 140%)
    CHECK(ComputeMultiEngineGpuPercent(gpuMulti, 5) == 55);
    const GpuEngineSample gpuVideoOnly[] = {
        {L"pid_999_luid_0x00000000_0x0000AAAA_phys_0_eng_3_engtype_VideoEncode", 72.4}
    };
    CHECK(ComputeMultiEngineGpuPercent(gpuVideoOnly, 1) == 72);

    // Passive memory pressure classification (Kernel Nonpaged Pool & Commit Limit)
    constexpr std::uint64_t kGB = 1024ULL * 1024 * 1024;
    CHECK(ClassifyKernelNonpagedPressure(400ULL * 1024 * 1024, 16ULL * kGB) == PressureLevel::Normal);
    CHECK(ClassifyKernelNonpagedPressure(1200ULL * 1024 * 1024, 16ULL * kGB) == PressureLevel::Warn);
    CHECK(ClassifyKernelNonpagedPressure(2500ULL * 1024 * 1024, 32ULL * kGB) == PressureLevel::Crit);
    CHECK(ClassifyCommitPressure(10ULL * kGB, 20ULL * kGB) == PressureLevel::Normal);
    CHECK(ClassifyCommitPressure(18ULL * kGB, 20ULL * kGB) == PressureLevel::Warn);
    CHECK(ClassifyCommitPressure(19500ULL * 1024 * 1024, 20ULL * kGB) == PressureLevel::Crit);

    // Adaptive Auto-clean policy: fullscreen suppression, hysteresis, and low-yield backoff
    AutoCleanPolicy acp;
    // Fullscreen suppresses even at 95% RAM
    CHECK(!acp.ShouldTrigger(true, false, true, 95, 85, 100));
    // Triggers on desktop at 88%
    CHECK(acp.ShouldTrigger(true, false, false, 88, 85, 100));
    // Low-yield clean (< 2% drop and < 128 MB) backs off cooldown from 60s -> 180s
    acp.RecordCleanResult(88, 87, 40ULL * 1024 * 1024);
    CHECK(acp.cooldownSec == 180);
    CHECK(!acp.ShouldTrigger(true, false, false, 88, 85, 165)); // blocked at +65s
    CHECK(acp.ShouldTrigger(true, false, false, 88, 85, 280));  // allowed at +180s
    acp.RecordCleanResult(88, 88, 10ULL * 1024 * 1024);
    CHECK(acp.cooldownSec == 600);
    // Dropping <= threshold - 5% resets backoff to 60s
    CHECK(!acp.ShouldTrigger(true, false, false, 80, 85, 300));
    CHECK(acp.cooldownSec == 60);
    CHECK(acp.ShouldTrigger(true, false, false, 86, 85, 345));  // +65s after 280s now allowed

    // Hotkey spec parser
    const HotkeySpec hkDef = ParseHotkeySpec("Ctrl+Alt+R");
    CHECK(hkDef.valid && hkDef.vk == 'R' && hkDef.canonical == "Ctrl+Alt+R");
    const HotkeySpec hkAlt = ParseHotkeySpec(" ctrl + shift + alt + f9 ");
    CHECK(hkAlt.valid && hkAlt.vk == VK_F9 && hkAlt.canonical == "Ctrl+Shift+Alt+F9");
    CHECK(!ParseHotkeySpec("R").valid);
    CHECK(!ParseHotkeySpec("Ctrl+UnknownKey").valid);

    // Trusted GitHub Release URL allowlist & depth-aware release JSON parsing
    CHECK(IsTrustedGitHubReleaseUrl("https://github.com/phunguyen2009/RamRocket/releases/tag/v1.5.0"));
    CHECK(!IsTrustedGitHubReleaseUrl("http://github.com/phunguyen2009/RamRocket/releases/tag/v1.5.0"));
    CHECK(!IsTrustedGitHubReleaseUrl("https://evil.example/RamRocket/releases/tag/v1.5.0"));
    CHECK(!IsTrustedGitHubReleaseUrl("javascript:alert(1)"));

    const std::string fakeRelJson =
        "{\"tag_name\":\"v1.6.0\",\"html_url\":\"https://github.com/phunguyen2009/RamRocket/releases/tag/v1.6.0\"}";
    const UpdateCheckResult upAvail = ParseGitHubReleaseJson(fakeRelJson, v150);
    CHECK(upAvail.ok && upAvail.hasUpdate && upAvail.latestTag == "v1.6.0");

    const UpdateCheckResult upSame = ParseGitHubReleaseJson(
        "{\"tag_name\":\"v1.5.0\",\"html_url\":\"https://github.com/phunguyen2009/RamRocket/releases/tag/v1.5.0\"}",
        v150);
    CHECK(upSame.ok && !upSame.hasUpdate);

    const UpdateCheckResult upHostile = ParseGitHubReleaseJson(
        "{\"tag_name\":\"v9.9.9\",\"html_url\":\"https://evil.example/malware.exe\"}",
        v150);
    CHECK(!upHostile.ok);

    // Must ignore nested author.html_url and decoy tag_name inside body markdown
    const std::string nestedDecoyJson =
        "{\"author\":{\"html_url\":\"https://github.com/phunguyen2009\",\"tag_name\":\"v9.9.9\"},"
        "\"body\":\"Notes mention \\\"tag_name\\\": \\\"v8.8.8\\\" in prose\","
        "\"tag_name\":\"v1.6.0\","
        "\"html_url\":\"https:\\u002F\\u002Fgithub.com/phunguyen2009/RamRocket/releases/tag/v1.6.0\"}";
    const UpdateCheckResult upNested = ParseGitHubReleaseJson(nestedDecoyJson, v150);
    CHECK(upNested.ok && upNested.hasUpdate && upNested.latestTag == "v1.6.0" &&
          upNested.releaseUrl == "https://github.com/phunguyen2009/RamRocket/releases/tag/v1.6.0");

    // Fix #4: pre-cancelled UpdateCancelState aborts CheckLatestGitHubRelease immediately
    UpdateCancelState cancelState;
    cancelState.Cancel();
    const UpdateCheckResult upCancelled = CheckLatestGitHubRelease(v150, &cancelState);
    CHECK(!upCancelled.ok);
}

void TestClampingAndMidScreenDrawer() {
    using namespace ramrocket;

    // Edge snap within 12px
    const auto snapped = ClampPillToWorkArea(8, 10, 288, 50, 0, 0, 0, 1920, 1040, 12);
    CHECK(snapped.x == 0);
    CHECK(snapped.y == 0);

    // 1080p @ 150% DPI: work area 1020px, expanded panel ~513px, pill 75px, mid-screen y=480
    // Neither above nor below fits completely; must pick larger side and clamp window Y on-screen.
    const Theme t = MakeDefaultTheme();
    const WidgetLayout probe = ComputeWidgetLayout(1.5f, PanelMode::Expanded, false, t);
    const int panelNeededH = probe.winH - probe.pillRect.h;

    const auto mid = ClampPillToWorkArea(400, 480, probe.winW, probe.pillRect.h,
                                         panelNeededH, 0, 0, 1920, 1020, 0);
    // spaceAbove = 480, spaceBelow = 1020 - (480 + 75) = 465 => opens above, but winY clamps >= 0
    CHECK(!mid.openPanelBelow);
    const WidgetLayout layAbove = ComputeWidgetLayout(1.5f, PanelMode::Expanded, mid.openPanelBelow, t);
    const int winYAbove = ClampWindowYToWorkArea(mid.y, layAbove.pillOffsetY, layAbove.winH, 0, 1020);
    CHECK(winYAbove >= 0);
    CHECK(winYAbove + layAbove.winH <= 1020);

    const auto midHigh = ClampPillToWorkArea(400, 450, probe.winW, probe.pillRect.h,
                                             panelNeededH, 0, 0, 1920, 1020, 0);
    // spaceAbove = 450, spaceBelow = 1020 - (450 + 75) = 495 => opens below, winY stays inside work area
    CHECK(midHigh.openPanelBelow);
    const WidgetLayout layBelow = ComputeWidgetLayout(1.5f, PanelMode::Expanded, midHigh.openPanelBelow, t);
    const int winYBelow = ClampWindowYToWorkArea(midHigh.y, layBelow.pillOffsetY, layBelow.winH, 0, 1020);
    CHECK(winYBelow >= 0);
    CHECK(winYBelow + layBelow.winH <= 1020);

    // 1080p @ 150% DPI + 200% user scale: effective scale cap keeps expanded drawer on-screen
    const float cappedScale = ClampEffectiveScaleForWorkArea(1.5f, 200, 420.0f, 1040, 16);
    const WidgetLayout layCapped = ComputeWidgetLayout(cappedScale, PanelMode::Expanded, false, t);
    CHECK(layCapped.winH <= 1040);
    CHECK(cappedScale < 3.0f && cappedScale >= 2.0f);
}

void TestConfigParser() {
    using namespace ramrocket;

    // UTF-8 BOM on line 1, case-insensitive keys, on/off/True bools, clamping
    const std::string withBom =
        "\xEF\xBB\xBFtheme=nord-frost\n"
        "PILL_X=320\n"
        "pill_y=240\n"
        "always_on_top=False\n"
        "lock_position=on\n"
        "opacity_pct=15\n"
        "scale_pct=135\n"
        "auto_clean_enabled=True\n"
        "auto_clean_threshold_pct=999\n"
        "hotkey_enabled=0\n"
        "follow_system_theme=1\n"
        "dark_theme=Tokyo-Night\n"
        "light_theme=Paper-Ink\n"
        "auto_hide_fullscreen=yes\n"
        "click_through=1\n"
        "skip_foreground_app=1\n"
        "exclude_processes= ,Chrome.exe, obs64 , CHROME , \n"
        "third_metric=gpu\n";
    const AppConfig parsed = ParseConfigText(withBom);
    CHECK(parsed.hasSavedPosition);
    CHECK(parsed.pillX == 320);
    CHECK(parsed.pillY == 240);
    CHECK(parsed.themeId == "nord-frost");
    CHECK(!parsed.alwaysOnTop);
    CHECK(parsed.lockPosition);
    CHECK(parsed.opacityPct == 40);
    CHECK(parsed.scalePct == 135);
    CHECK(parsed.autoCleanEnabled);
    CHECK(parsed.autoCleanThresholdPct == 98);
    CHECK(!parsed.hotkeyEnabled);
    CHECK(parsed.followSystemTheme);
    CHECK(parsed.darkThemeId == "tokyo-night");
    CHECK(parsed.lightThemeId == "paper-ink");
    CHECK(parsed.autoHideFullscreen);
    CHECK(parsed.clickThrough);
    CHECK(parsed.skipForegroundApp);
    CHECK(parsed.thirdMetric == ThirdMetricMode::Gpu);
    CHECK(ParseConfigText("third_metric=net\n").thirdMetric == ThirdMetricMode::Net);
    CHECK(ParseConfigText("third_metric=weird\n").thirdMetric == ThirdMetricMode::Disk);
    CHECK(parsed.excludeProcesses.size() == 2);
    CHECK(parsed.excludeProcesses[0] == "chrome");
    CHECK(parsed.excludeProcesses[1] == "obs64");
    CHECK(NormalizeProcessNameKey(" OBS64.EXE ") == "obs64");
    CHECK(IsProcessExcluded("OBS64.exe", parsed.excludeProcesses));
    CHECK(!IsProcessExcluded("notepad", parsed.excludeProcesses));

    // Round-trip serialization
    const AppConfig roundTrip = ParseConfigText(SerializeConfigText(parsed));
    CHECK(roundTrip.hasSavedPosition == parsed.hasSavedPosition);
    CHECK(roundTrip.pillX == parsed.pillX);
    CHECK(roundTrip.pillY == parsed.pillY);
    CHECK(roundTrip.themeId == parsed.themeId);
    CHECK(roundTrip.alwaysOnTop == parsed.alwaysOnTop);
    CHECK(roundTrip.lockPosition == parsed.lockPosition);
    CHECK(roundTrip.opacityPct == parsed.opacityPct);
    CHECK(roundTrip.scalePct == parsed.scalePct);
    CHECK(roundTrip.autoCleanEnabled == parsed.autoCleanEnabled);
    CHECK(roundTrip.autoCleanThresholdPct == parsed.autoCleanThresholdPct);
    CHECK(roundTrip.hotkeyEnabled == parsed.hotkeyEnabled);
    CHECK(roundTrip.followSystemTheme == parsed.followSystemTheme);
    CHECK(roundTrip.darkThemeId == parsed.darkThemeId);
    CHECK(roundTrip.lightThemeId == parsed.lightThemeId);
    CHECK(roundTrip.autoHideFullscreen == parsed.autoHideFullscreen);
    CHECK(roundTrip.clickThrough == parsed.clickThrough);
    CHECK(roundTrip.skipForegroundApp == parsed.skipForegroundApp);
    CHECK(roundTrip.excludeProcesses == parsed.excludeProcesses);
    CHECK(roundTrip.thirdMetric == parsed.thirdMetric);

    // Exclude list must cap at 32 unique entries
    std::string many;
    for (int i = 0; i < 40; ++i) {
        many += "app" + std::to_string(i) + ",";
    }
    CHECK(ParseExcludeList(many).size() == 32);

    // Review Focus #1: filtered trim must route through per-PID trim even when elevated
    CleanOptions unfiltered{};
    CHECK(!ShouldUsePerPidTrim(unfiltered));
    CleanOptions skipFg{};
    skipFg.skipForegroundApp = true;
    CHECK(ShouldUsePerPidTrim(skipFg));
    CleanOptions withExcl{};
    withExcl.excludeProcessKeys = {"obs64"};
    CHECK(ShouldUsePerPidTrim(withExcl));

    // Fix #1: Skip Active Window falls back to last external foreground PID when widget itself is active
    CHECK(ResolveSkipForegroundPid(false, 9000, 1000, 4242) == 0);
    CHECK(ResolveSkipForegroundPid(true, 9000, 1000, 4242) == 9000);
    CHECK(ResolveSkipForegroundPid(true, 1000, 1000, 4242) == 4242);
    CHECK(ResolveSkipForegroundPid(true, 0, 1000, 4242) == 4242);
    CHECK(ResolveSkipForegroundPid(true, 1000, 1000, 1000) == 0);

    // Fix #6: per-process group trim must refuse protected OS processes
    CHECK(!ShouldAllowProcessGroupTrim("dwm"));
    CHECK(!ShouldAllowProcessGroupTrim("svchost.exe"));
    CHECK(!ShouldAllowProcessGroupTrim("RamRocket"));
    CHECK(ShouldAllowProcessGroupTrim("chrome"));

    // Review Focus #2: critical OS processes & RamRocket itself cannot be terminated
    CHECK(IsProtectedSystemProcess(""));
    CHECK(IsProtectedSystemProcess("system"));
    CHECK(IsProtectedSystemProcess("idle"));
    CHECK(IsProtectedSystemProcess("csrss.exe"));
    CHECK(IsProtectedSystemProcess("LSASS"));
    CHECK(IsProtectedSystemProcess("smss"));
    CHECK(IsProtectedSystemProcess("wininit"));
    CHECK(IsProtectedSystemProcess("winlogon"));
    CHECK(IsProtectedSystemProcess("services"));
    CHECK(IsProtectedSystemProcess("dwm"));
    CHECK(IsProtectedSystemProcess("svchost"));
    CHECK(IsProtectedSystemProcess("lsaiso"));
    CHECK(IsProtectedSystemProcess("secure system"));
    CHECK(IsProtectedSystemProcess("explorer.exe"));
    CHECK(IsProtectedSystemProcess("audiodg"));
    CHECK(IsProtectedSystemProcess("shellexperiencehost"));
    CHECK(IsProtectedSystemProcess("startmenuexperiencehost"));
    CHECK(IsProtectedSystemProcess("RamRocket.exe"));
    CHECK(!IsProtectedSystemProcess("chrome"));
    CHECK(!IsProtectedSystemProcess("Code.exe"));
    CHECK(!IsProtectedSystemProcess("notepad"));

    // Custom hotkey config round-trip & theme lowercase normalization
    const AppConfig hkCfg = ParseConfigText("theme=Nord-Frost\nhotkey=Ctrl+Shift+Alt+R\n");
    CHECK(hkCfg.themeId == "nord-frost");
    CHECK(hkCfg.hotkeySpec == "Ctrl+Shift+Alt+R");
    const AppConfig hkRt = ParseConfigText(SerializeConfigText(hkCfg));
    CHECK(hkRt.hotkeySpec == "Ctrl+Shift+Alt+R");

    // Unicode process key case-folding & UTF-8 safe 64-byte truncation
    CHECK(WideExeToProcessKey(L"\u0422\u0435\u0441\u0442.EXE") == WideExeToProcessKey(L"\u0442\u0435\u0441\u0442.exe"));
    std::string longUtf8;
    for (int i = 0; i < 40; ++i) longUtf8 += "\xC3\xA9"; // 80 bytes of 2-byte UTF-8 'e-acute'
    const std::string truncKey = NormalizeProcessNameKey(longUtf8);
    CHECK(truncKey.size() <= 64);
    CHECK((truncKey.size() % 2) == 0); // never splits a 2-byte UTF-8 character

    // ReadSmallFile succeeds even while an editor holds an open write handle (FILE_SHARE_WRITE)
    wchar_t tmpDir[MAX_PATH]{};
    if (GetTempPathW(MAX_PATH, tmpDir) > 0) {
        const std::wstring tmpFile = std::wstring(tmpDir) + L"ramrocket_share_test.ini";
        HANDLE hWriter = CreateFileW(tmpFile.c_str(), GENERIC_WRITE,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                     nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK(hWriter != INVALID_HANDLE_VALUE);
        if (hWriter != INVALID_HANDLE_VALUE) {
            const char sample[] = "[Meta]\nname=LiveEdit\n";
            DWORD written = 0;
            WriteFile(hWriter, sample, static_cast<DWORD>(sizeof(sample) - 1), &written, nullptr);
            FlushFileBuffers(hWriter);
            const std::string liveRead = ReadSmallFile(tmpFile, 65536);
            CHECK(liveRead == sample);
            CloseHandle(hWriter);
            DeleteFileW(tmpFile.c_str());
        }
    }

    // Admin-protected directory detection for Task Scheduler security warning
    CHECK(!IsPathInAdminProtectedDirectory(L"C:\\Users\\Alice\\Downloads\\RamRocket\\RamRocket.exe"));
    wchar_t pfBuf[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"ProgramFiles", pfBuf, MAX_PATH) > 0) {
        CHECK(IsPathInAdminProtectedDirectory(std::wstring(pfBuf) + L"\\RamRocket\\RamRocket.exe"));
    }

    // Task Scheduler action path validation (Review Focus #5)
    CHECK(FormatTaskActionPath(L"").empty());
    CHECK(FormatTaskActionPath(L"C:\\RamRocket\\RamRocket.exe\r\n").empty());
    CHECK(FormatTaskActionPath(L"\"C:\\RamRocket\\RamRocket.exe\"") == L"C:\\RamRocket\\RamRocket.exe");
    CHECK(FormatTaskActionPath(L"C:\\Tools\\RamRocket.exe") == L"C:\\Tools\\RamRocket.exe");

    // Click-through WS_EX_TRANSPARENT style helper preserves all unrelated ex-style bits
    const DWORD baseEx = WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
    const DWORD withCt = ApplyClickThroughExStyle(baseEx, true);
    CHECK((withCt & WS_EX_TRANSPARENT) != 0);
    CHECK((withCt & baseEx) == baseEx);
    const DWORD withoutCt = ApplyClickThroughExStyle(withCt, false);
    CHECK((withoutCt & WS_EX_TRANSPARENT) == 0);
    CHECK(withoutCt == baseEx);

    // System Light/Dark theme selection + empty fallbacks
    CHECK(SelectThemeForSystemMode(parsed, false) == "tokyo-night");
    CHECK(SelectThemeForSystemMode(parsed, true) == "paper-ink");
    AppConfig emptyThemePrefs{};
    emptyThemePrefs.darkThemeId.clear();
    emptyThemePrefs.lightThemeId.clear();
    CHECK(SelectThemeForSystemMode(emptyThemePrefs, false) == "obsidian-glass");
    CHECK(SelectThemeForSystemMode(emptyThemePrefs, true) == "mica-daylight");

    // Fullscreen notification state filter (QUNS_BUSY=2, QUNS_RUNNING_D3D_FULL_SCREEN=3, QUNS_PRESENTATION_MODE=4)
    CHECK(!ShouldAutoHideForNotificationState(1));
    CHECK(ShouldAutoHideForNotificationState(2));
    CHECK(ShouldAutoHideForNotificationState(3));
    CHECK(ShouldAutoHideForNotificationState(4));
    CHECK(!ShouldAutoHideForNotificationState(5));
    CHECK(!ShouldAutoHideForNotificationState(7));

    // Read-only portable folder must prefer AppData config even when a stale portable file exists
    CHECK(ChoosePreferredConfigText(false, "theme=old", "theme=new", false) == "theme=new");
    CHECK(ChoosePreferredConfigText(true, "theme=old", "theme=new", true) == "theme=new");
    CHECK(ChoosePreferredConfigText(true, "theme=portable", "theme=appdata", false) == "theme=portable");
    CHECK(ChoosePreferredConfigText(true, "", "theme=appdata", false) == "theme=appdata");
    CHECK(ChoosePreferredConfigText(false, "theme=portable", "", false) == "theme=portable");

    // Corrupted pill_x must not count as a valid saved position; out-of-range scale clamps to [65, 200]
    const AppConfig badPos = ParseConfigText("pill_x=garbage\npill_y=100\nopacity_pct=nope\nscale_pct=20\n");
    CHECK(!badPos.hasSavedPosition);
    CHECK(badPos.opacityPct == 100);
    CHECK(badPos.scalePct == 65);
    CHECK(ParseConfigText("scale_pct=500\n").scalePct == 200);
}

void TestThemeParser() {
    using namespace ramrocket;

    ColorArgb c{};
    CHECK(ParseHexColor("#112233", c) && c.a == 255 && c.r == 0x11 && c.g == 0x22 && c.b == 0x33);
    CHECK(ParseHexColor("#80AABBCC", c) && c.a == 0x80 && c.r == 0xAA && c.g == 0xBB && c.b == 0xCC);
    CHECK(!ParseHexColor("#12345", c));
    CHECK(!ParseHexColor("#GGGGGG", c));

    // NaN / Inf floats must fall back safely rather than passing through std::clamp
    const std::string hostile =
        "\xEF\xBB\xBF[Meta]\n"
        "name=Hostile & Test\n"
        "[Layout]\n"
        "layout_style=cards\n"
        "clean_icon=bolt\n"
        "clean_position=right\n"
        "corner_radius=nan\n"
        "border_width=inf\n"
        "show_progress_bars=off\n"
        "[Colors]\n"
        "accent=#FF00FF88\n";
    const Theme t = ParseThemeText("hostile", hostile);
    CHECK(t.id == "hostile");
    CHECK(t.name == L"Hostile & Test");
    CHECK(t.layout == LayoutStyle::Cards);
    CHECK(t.cleanIcon == CleanIconStyle::Bolt);
    CHECK(t.cleanOnRight);
    CHECK(!t.showProgressBars);
    CHECK(std::isfinite(t.cornerRadius) && t.cornerRadius == 12.0f);
    CHECK(std::isfinite(t.borderWidth) && t.borderWidth == 1.0f);
    CHECK(t.accent.r == 0x00 && t.accent.g == 0xFF && t.accent.b == 0x88);

    // Skin Engine v2 keys: sparkline, pulse/hex glyphs, horizontal gradient, glass sheen, metric filtering & labels
    const std::string v2Ini =
        "[Meta]\nname=Engine V2\n"
        "[Layout]\n"
        "layout_style=capsule\n"
        "metric_style=sparkline\n"
        "clean_icon=pulse\n"
        "gradient_angle=horizontal\n"
        "glass_sheen=25\n"
        "show_ram=1\n"
        "show_cpu=0\n"
        "show_disk=0\n"
        "ram_label=MEMORYTOOLONG\n";
    const Theme v2 = ParseThemeText("v2", v2Ini);
    CHECK(v2.metricStyle == MetricStyle::Sparkline);
    CHECK(v2.cleanIcon == CleanIconStyle::Pulse);
    CHECK(v2.horizontalGradient);
    CHECK(v2.glassSheenPct == 25);
    CHECK(v2.showRam && !v2.showCpu && !v2.showDisk);
    CHECK(v2.ramLabel == L"MEMORY");

    // Safety guard: disabling all 3 metrics forces showRam=true
    const Theme allOff = ParseThemeText("off", "[Layout]\nshow_ram=0\nshow_cpu=0\nshow_disk=0\nclean_icon=hex\n");
    CHECK(allOff.showRam && !allOff.showCpu && !allOff.showDisk);
    CHECK(allOff.cleanIcon == CleanIconStyle::Hex);

    // 1-metric pill shrinks width to ~164px while expanded drawer stays full 284px
    const WidgetLayout miniCollapsed = ComputeWidgetLayout(1.0f, PanelMode::Collapsed, false, v2);
    CHECK(miniCollapsed.visibleMetricCount == 1);
    CHECK(miniCollapsed.pillRect.w == 164);
    const WidgetLayout miniExpanded = ComputeWidgetLayout(1.0f, PanelMode::Expanded, false, v2);
    CHECK(miniExpanded.pillRect.w == 164);
    CHECK(miniExpanded.panelRect.w == 284);
    CHECK(miniExpanded.winW >= miniExpanded.panelRect.w);

    // Light vs Dark theme classification (matches website isLightTheme threshold >= 0.50)
    Theme darkDef = MakeDefaultTheme();
    CHECK(!IsLightTheme(darkDef));
    Theme lightSample = ParseThemeText("light", "[Colors]\nbg_top=#F0F3F6FB\n");
    CHECK(IsLightTheme(lightSample));

    // Validate all bundled themes/*.ini files on disk when running from repo tree
    const std::wstring candidateDirs[] = {L"themes", L"..\\themes", L"..\\..\\themes"};
    for (const auto& dir : candidateDirs) {
        WIN32_FIND_DATAW fd{};
        HANDLE hFind = FindFirstFileW((dir + L"\\*.ini").c_str(), &fd);
        if (hFind == INVALID_HANDLE_VALUE) continue;
        int parsedCount = 0;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            const std::string raw = ReadSmallFile(dir + L"\\" + fd.cFileName, 131072);
            CHECK(!raw.empty());
            const Theme bt = ParseThemeText("bundled", raw);
            CHECK(!bt.name.empty() && bt.name != L"bundled");
            CHECK(std::isfinite(bt.cornerRadius) && bt.cornerRadius >= 0.0f && bt.cornerRadius <= 22.0f);
            CHECK(std::isfinite(bt.borderWidth) && bt.borderWidth >= 0.0f && bt.borderWidth <= 3.0f);
            ++parsedCount;
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
        CHECK(parsedCount >= 21);
        break;
    }
}

void TestLayoutAndHitTesting() {
    using namespace ramrocket;

    const float scales[] = {0.65f, 0.85f, 1.0f, 1.25f, 1.5f, 2.0f, 3.0f};
    const LayoutStyle styles[] = {LayoutStyle::Capsule, LayoutStyle::Compact, LayoutStyle::Cards};

    for (float sc : scales) {
        for (LayoutStyle style : styles) {
            for (bool cleanRight : {false, true}) {
                Theme t = MakeDefaultTheme();
                t.layout = style;
                t.cleanOnRight = cleanRight;

                const WidgetLayout l = ComputeWidgetLayout(sc, PanelMode::Expanded, false, t);
                CHECK(l.winW > 0 && l.winH > 0);

                // Drawer rows must never overlap dividers or adjacent sections
                const int memRowsEnd = l.drawerMemY + static_cast<int>(std::lround(16.0f * sc)) +
                                       4 * static_cast<int>(std::lround(16.0f * sc));
                const int procRowsEnd = l.drawerTopProcsY + static_cast<int>(std::lround(16.0f * sc)) +
                                        4 * static_cast<int>(std::lround(15.0f * sc));
                CHECK(l.themeBarRect.y + l.themeBarRect.h < l.sizeBarRect.y);
                CHECK(l.sizeBarRect.y + l.sizeBarRect.h < l.drawerMemY);
                CHECK(memRowsEnd < l.drawerDivY1);
                CHECK(l.drawerDivY1 < l.drawerTopProcsY);
                CHECK(procRowsEnd < l.drawerDivY2);
                CHECK(l.drawerDivY2 < l.chkWorkingSetRect.y);
                CHECK(l.chkModifiedRect.y + l.chkModifiedRect.h < l.btnTopmostRect.y);
                CHECK(l.btnExitRect.y + l.btnExitRect.h < l.panelRect.y + l.panelRect.h);

                // Hit testing centers of all interactive elements
                auto hitCenter = [&](const RectI& r) {
                    return HitTestLayout(l, r.x + r.w / 2, r.y + r.h / 2);
                };
                CHECK(hitCenter(l.cleanRect) == HitZone::CleanButton);
                CHECK(hitCenter(l.chevronRect) == HitZone::ChevronButton);
                CHECK(hitCenter(l.metricRects[1]) == HitZone::PillDrag);
                CHECK(hitCenter(l.themePrevRect) == HitZone::ThemePrev);
                CHECK(hitCenter(l.themeNextRect) == HitZone::ThemeNext);
                CHECK(hitCenter(l.sizeDecRect) == HitZone::SizeDecrease);
                CHECK(hitCenter(l.sizeResetRect) == HitZone::SizeReset);
                CHECK(hitCenter(l.sizeIncRect) == HitZone::SizeIncrease);
                CHECK(hitCenter(l.chkWorkingSetRect) == HitZone::ToggleWorkingSet);
                CHECK(hitCenter(l.chkStandbyRect) == HitZone::ToggleStandby);
                CHECK(hitCenter(l.chkModifiedRect) == HitZone::ToggleModified);
                const HitZone procZones[4] = {
                    HitZone::TopProc0, HitZone::TopProc1, HitZone::TopProc2, HitZone::TopProc3
                };
                for (int pi = 0; pi < 4; ++pi) {
                    CHECK(l.topProcRects[pi].w > 0 && l.topProcRects[pi].h > 0);
                    CHECK(l.topProcRects[pi].y + l.topProcRects[pi].h <= l.drawerDivY2);
                    if (pi > 0) {
                        CHECK(l.topProcRects[pi].y >= l.topProcRects[pi - 1].y + l.topProcRects[pi - 1].h);
                    }
                    CHECK(hitCenter(l.topProcRects[pi]) == procZones[pi]);
                }
                CHECK(hitCenter(l.btnTopmostRect) == HitZone::ActionTopmost);
                CHECK(hitCenter(l.btnAutoCleanRect) == HitZone::ActionAutoClean);
                CHECK(hitCenter(l.btnAdminRect) == HitZone::ActionAdmin);
                CHECK(hitCenter(l.btnExitRect) == HitZone::ActionExit);
            }
        }
    }
}

void TestDownscaleTextCrispness() {
    using namespace ramrocket;

    // 1. Legible font floor and anti-blobbing policy when scaled down (65%..80%)
    const ScaledFontSpec s65 = ComputeScaledFontSpec(0.65f);
    CHECK(s65.tinyPx >= 8);
    CHECK(s65.labelPx >= 8);
    CHECK(s65.bodyPx >= 9);
    CHECK(s65.compactValPx >= 10);
    CHECK(s65.valPx >= 12);
    CHECK(s65.bigPx >= 17);
    CHECK(s65.useSemiboldFaceForSmall);
    CHECK(s65.downgradeSmallCustomBold);

    const ScaledFontSpec s100 = ComputeScaledFontSpec(1.0f);
    CHECK(s100.tinyPx == 10);
    CHECK(s100.labelPx == 10);
    CHECK(s100.bodyPx == 12);
    CHECK(s100.compactValPx == 13);
    CHECK(s100.valPx == 17);
    CHECK(s100.bigPx == 25);
    CHECK(!s100.useSemiboldFaceForSmall);

    // 2. Luminance-mask compositing removes ClearType chromatic fringing & preserves exact PARGB
    const std::uint32_t neutralDark = 0xFF141414u;
    const ColorArgb white{255, 255, 255, 255};
    CHECK(CompositeClearTypeMaskPixel(neutralDark, 0x00000000u, white, 1.0f) == neutralDark);

    const std::uint32_t redFringeOut = CompositeClearTypeMaskPixel(neutralDark, 0x00FF2000u, white, 1.0f);
    const int rR = static_cast<int>((redFringeOut >> 16) & 0xFFu);
    const int rG = static_cast<int>((redFringeOut >> 8) & 0xFFu);
    const int rB = static_cast<int>(redFringeOut & 0xFFu);
    CHECK(rR == rG && rG == rB);
    CHECK(rR > 0x14);

    const std::uint32_t blueFringeOut = CompositeClearTypeMaskPixel(neutralDark, 0x000020FFu, white, 1.0f);
    const int bR = static_cast<int>((blueFringeOut >> 16) & 0xFFu);
    const int bG = static_cast<int>((blueFringeOut >> 8) & 0xFFu);
    const int bB = static_cast<int>(blueFringeOut & 0xFFu);
    CHECK(bR == bG && bG == bB);
    CHECK(bR > 0x14);

    // Translucent background + reduced opacity must preserve premultiplied invariant (rgb <= a)
    const std::uint32_t semiBg = 0xC8101824u; // A=200, premultiplied dark blue
    const std::uint32_t semiOut = CompositeClearTypeMaskPixel(semiBg, 0x00808080u, white, 0.65f);
    const int sA = static_cast<int>((semiOut >> 24) & 0xFFu);
    const int sR = static_cast<int>((semiOut >> 16) & 0xFFu);
    const int sG = static_cast<int>((semiOut >> 8) & 0xFFu);
    const int sB = static_cast<int>(semiOut & 0xFFu);
    CHECK(sA >= 200 && sA <= 255);
    CHECK(sR <= sA && sG <= sA && sB <= sA);

    // Dark text on light background uses linear (non-bloated) coverage
    const std::uint32_t whiteBg = 0xFFFFFFFFu;
    const ColorArgb black{255, 0, 0, 0};
    const std::uint32_t darkOnLight = CompositeClearTypeMaskPixel(whiteBg, 0x00808080u, black, 1.0f);
    const int dlR = static_cast<int>((darkOnLight >> 16) & 0xFFu);
    CHECK(dlR >= 125 && dlR <= 130);

    // 3. Expanded drawer action chips give "Auto 85%" extra width over "Top" at 65% scale
    const Theme t = MakeDefaultTheme();
    const WidgetLayout l65 = ComputeWidgetLayout(0.65f, PanelMode::Expanded, false, t);
    CHECK(l65.btnAutoCleanRect.w > l65.btnTopmostRect.w);
    CHECK(l65.btnAdminRect.w >= l65.btnTopmostRect.w);
    CHECK(l65.btnExitRect.x + l65.btnExitRect.w <= l65.panelRect.x + l65.panelRect.w);

    // 4. Adaptive checkbox checkmark chooses light tick on dark accent and dark tick on bright accent
    const ColorArgb darkAccent{255, 24, 32, 56};
    const ColorArgb brightAccent{255, 123, 147, 255};
    const ColorArgb tickOnDark = ChooseCheckmarkColor(darkAccent);
    const ColorArgb tickOnBright = ChooseCheckmarkColor(brightAccent);
    CHECK(tickOnDark.r > 200 && tickOnDark.g > 200 && tickOnDark.b > 200);
    CHECK(tickOnBright.r < 32 && tickOnBright.g < 32 && tickOnBright.b < 32);

    // 5. ThirdMetricView and render fingerprint dirty-detection
    SystemSnapshot snap{};
    snap.ramPercent = 42;
    snap.cpuPercent = 15;
    snap.diskPercent = 8;
    snap.gpuPercent = 63;
    snap.netBytesPerSec = 2ULL * 1024 * 1024;
    AppConfig cfg{};
    cfg.thirdMetric = ThirdMetricMode::Gpu;
    const ThirdMetricView gpuV = ComputeThirdMetricView(snap, cfg, t);
    CHECK(gpuV.label == L"GPU" && gpuV.valueText == L"63%");
    cfg.thirdMetric = ThirdMetricMode::Net;
    const ThirdMetricView netV = ComputeThirdMetricView(snap, cfg, t);
    CHECK(netV.label == L"NET" && netV.valueText == L"2.0M");

    RenderState rs{};
    rs.theme = t;
    rs.config = cfg;
    rs.snapshot = snap;
    const WidgetLayout l100 = ComputeWidgetLayout(1.0f, PanelMode::Collapsed, false, t);
    const std::uint64_t h1 = ComputeRenderFingerprint(l100, rs);
    const std::uint64_t h2 = ComputeRenderFingerprint(l100, rs);
    CHECK(h1 == h2);
    rs.snapshot.ramPercent = 43;
    CHECK(ComputeRenderFingerprint(l100, rs) != h1);
}

void TestLiveSystemMetricsSmoke() {
    using namespace ramrocket;

    SystemMetricsCollector collector;
    Sleep(50);
    SystemSnapshot snap = collector.Sample(true);
    CHECK(snap.totalPhysBytes > 0);
    CHECK(snap.usedPhysBytes <= snap.totalPhysBytes);
    CHECK(snap.ramPercent >= 0 && snap.ramPercent <= 100);
    CHECK(snap.cpuPercent >= 0 && snap.cpuPercent <= 100);
    CHECK(snap.diskPercent >= 0 && snap.diskPercent <= 100);
    // Confirms PROCESS_QUERY_LIMITED_INFORMATION + PrivateWorkingSetSize returns live processes
    CHECK(!snap.topProcesses.empty());
    CHECK(snap.topProcesses[0].workingSetBytes > 0);
    CHECK(!snap.topProcesses[0].processKey.empty());

    // SampleInstantMemory must preserve delta-based cpuPercent while refreshing memory/processes
    snap.cpuPercent = 77;
    collector.SampleInstantMemory(snap, true);
    CHECK(snap.cpuPercent == 77);
    CHECK(!snap.topProcesses.empty());

    // Runtime smoke check for lazy GPU PDH & GetIfTable2 Net mode switching
    collector.SetThirdMetricMode(ThirdMetricMode::Gpu);
    Sleep(50);
    const SystemSnapshot gpuSnap = collector.Sample(false);
    CHECK(gpuSnap.gpuPercent >= 0 && gpuSnap.gpuPercent <= 100);
    collector.SetThirdMetricMode(ThirdMetricMode::Net);
    (void)collector.Sample(false);
    Sleep(50);
    const SystemSnapshot netSnap = collector.Sample(false);
    CHECK(!FormatNetRateCompact(netSnap.netBytesPerSec).empty());
    CHECK(netSnap.netDownBytesPerSec + netSnap.netUpBytesPerSec == netSnap.netBytesPerSec);
    collector.SetThirdMetricMode(ThirdMetricMode::Disk);
}

int RunValidateThemesMode(const std::wstring& dir) {
    using namespace ramrocket;

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW((dir + L"\\*.ini").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        std::fprintf(stderr, "No .ini themes found in target directory.\n");
        return 1;
    }

    auto relLum = [](ColorArgb c) -> double {
        auto lin = [](std::uint8_t ch) -> double {
            const double s = static_cast<double>(ch) / 255.0;
            return (s <= 0.03928) ? (s / 12.92) : std::pow((s + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b);
    };
    auto contrast = [&](ColorArgb a, ColorArgb b) -> double {
        const double l1 = relLum(a), l2 = relLum(b);
        return ((std::max)(l1, l2) + 0.05) / ((std::min)(l1, l2) + 0.05);
    };

    std::set<std::wstring> seenNames;
    int count = 0;
    int errs = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const std::wstring fname = fd.cFileName;
        const std::string raw = ReadSmallFile(dir + L"\\" + fname, 131072);
        if (raw.empty()) {
            std::fprintf(stderr, "Empty or unreadable theme file: %ls\n", fname.c_str());
            ++errs;
            continue;
        }
        const std::string stem = WideToUtf8(fname.substr(0, fname.size() - 4));
        const Theme t = ParseThemeText(stem, raw);
        if (t.name.empty() || t.name == Utf8ToWide(stem)) {
            std::fprintf(stderr, "Missing [Meta] name= in %ls\n", fname.c_str());
            ++errs;
        }
        if (!seenNames.insert(t.name).second) {
            std::fprintf(stderr, "Duplicate theme name '%ls' in %ls\n", t.name.c_str(), fname.c_str());
            ++errs;
        }
        const double textCr = contrast(t.textColor, t.bgTop);
        if (textCr < 4.5) {
            std::fprintf(stderr, "Low text contrast (%.2f:1) in %ls\n", textCr, fname.c_str());
            ++errs;
        }
        const WidgetLayout lay = ComputeWidgetLayout(1.0f, PanelMode::Expanded, false, t);
        if (lay.winW <= 0 || lay.winH <= 0) {
            std::fprintf(stderr, "Invalid layout for %ls\n", fname.c_str());
            ++errs;
        }
        ++count;
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    if (count < 1) {
        std::fprintf(stderr, "Zero themes validated.\n");
        return 1;
    }
    if (errs > 0) {
        std::fprintf(stderr, "Theme validation failed with %d error(s) across %d skin(s).\n", errs, count);
        return 1;
    }
    std::printf("Validated %d skin(s) via C++ Skin Engine v2 parser.\n", count);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc >= 3 && std::strcmp(argv[1], "--validate-themes") == 0) {
        return RunValidateThemesMode(ramrocket::Utf8ToWide(argv[2]));
    }

    TestMetricsMath();
    TestClampingAndMidScreenDrawer();
    TestConfigParser();
    TestThemeParser();
    TestLayoutAndHitTesting();
    TestDownscaleTextCrispness();
    TestLiveSystemMetricsSmoke();

    if (gFailures > 0) {
        std::fprintf(stderr, "%d test check(s) failed.\n", gFailures);
        return 1;
    }
    std::printf("All RamRocket unit tests passed.\n");
    return 0;
}
