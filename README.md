# RamRocket

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~467%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-MIT-blue?style=flat-square)

A lightweight, **themeable native C++20 / Win32 + GDI+** floating desktop monitor (`RAM % | CPU % | DISK %`) and **honest Windows memory trimmer** — built for desktop customizers and systems enthusiasts who want a clean, original HUD with **zero kernel drivers** and **community-made `.ini` skins**.

![RamRocket Themes Showcase](docs/themes-preview.png)

> **Why RamRocket exists**
> Heavy commercial "RAM booster" widgets often run multiple kernel filter drivers, background services, and ad tasks (~100+ MB commit) while displaying inflated "1.8 GB released" popups that merely cleared Standby Cache Windows already treated as `Available`.
>
> **RamRocket** is an original, clean-room Win32/GDI+ utility in a single **~467 KB portable `.exe`** (~5 MB Active Private RAM, **0 kernel drivers**, **0 background services**) with **honest memory delta telemetry** and a **live `.ini` skin engine** anyone can theme and share.

---

## Highlights

- **Built for desktop customization (Rainmeter / TaskbarX / Bento setups)**:
  - **3 original layouts** selectable per skin: `capsule` (floating glass bar + micro progress bars), `cards` (Bento split tiles), and `compact` (ultra-slim 34px strip for centered taskbars).
  - **4 original clean glyphs**: `spark`, `bolt`, `sweep`, `ring`, placed on either `left` or `right`.
  - **Live skin switching & hot reload**: cycle skins inline (`‹ Theme ›`) inside the drawer or right-click **Skins / Themes -> Reload Skins** with zero restart.
  - **Ricer controls**: `Lock Position`, per-widget `Opacity` (50%–100%), edge snapping, auto-flip above/below monitor edges, and Per-Monitor DPI Awareness V2.
- **Honest Windows memory trimmer (zero kernel drivers)**:
  - Trims accessible user-process working sets (`EmptyWorkingSet`) out of the box.
  - Optional elevated NT memory-list cleanup (`NtSetSystemInformation` `SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList`, and optional `MemoryFlushModifiedList`.
  - Reports **real physical `In-Use` reduction** (`beforeInUse - afterInUse`) separately from Standby/System Cache eviction.
- **Expandable live diagnostics drawer**:
  - Physical RAM, Commit Charge, **Kernel Nonpaged / Paged Pool**, and System Cache.
  - Top 4 processes by Working Set (queried only while expanded so collapsed overhead stays minimal).
  - Granular cleanup toggles, `Always on Top`, optional `Auto-clean` threshold with cooldown, one-click `Elevate`, and `Exit`.

---

## Included Skins & Community Submissions

RamRocket ships with 5 original starter skins inside [`themes/`](themes/):

| Skin | Layout | Style |
|---|---|---|
| **Obsidian Glass** *(default)* | `capsule` | Deep obsidian translucent glass + indigo accents |
| **Catppuccin Mocha** | `cards` | Warm pastel Bento tiles |
| **Taskbar Minimal** | `compact` | Ultra-slim 34px monospace strip for centered taskbars |
| **Nord Frost** | `capsule` | Polar Night glass + arctic cyan ring gauge |
| **Cyber Mono** | `cards` | Sharp terminal HUD + neon emerald telemetry |

**Want to publish your own skin?**
1. Read the 1-page authoring guide in [`themes/README.md`](themes/README.md).
2. Drop your `.ini` skin in `themes/` and test it live with **Reload Skins**.
3. Open a **Pull Request** adding `themes/<your-skin>.ini`, or submit it directly via the **Community Skin Submission** issue template!

---

## Measured Footprint (Windows 10 LTSC x64)

| Metric | RamRocket (Release x64) |
|---|---|
| Standalone binary size (MinGW static UCRT) | **~467 KB** |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Kernel drivers / Background services | **0 / 0** |
| External runtime DLL dependencies | **None** (Windows system DLLs + UCRT only) |

---

## Quick Start

### Option 1: Download Prebuilt Portable Package
Download `RamRocket-x64.zip` from **Releases**, extract `RamRocket.exe` and the `themes/` folder together, and run `RamRocket.exe`. Settings are saved portably in `config.ini` next to the executable.

### Option 2: Build from Source

**Requirements:** Windows 10/11 (x64), CMake 3.20+, and either **MinGW-w64 (UCRT GCC / Ninja)** or **Visual Studio 2022 (MSVC)**.

#### MinGW-w64 + Ninja (auto-cleans build cache)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
Pass `-KeepCache` to keep the intermediate `build/` directory.

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```
Copy `themes/` next to `build\Release\RamRocket.exe` to load all starter skins.

---

## Project Architecture

```text
RamRocket/
├── .github/
│   ├── ISSUE_TEMPLATE/theme_submission.yml  # Community skin submission form
│   ├── PULL_REQUEST_TEMPLATE.md
│   └── workflows/build.yml                  # Windows x64 CI build & Release zip
├── docs/
│   └── themes-preview.png                   # Rendered showcase of starter skins
├── resources/
│   ├── app.manifest                         # PerMonitorV2 DPI & Win10/11 manifest
│   └── app.rc                               # Version metadata & MSVC manifest
├── src/
│   ├── main.cpp                             # Entry point, DPI init, single-instance
│   ├── metrics_math.hpp                     # Pure math, formatting & clamp helpers
│   ├── config.hpp / .cpp                    # Portable config.ini & HKCU Run toggle
│   ├── theme.hpp / .cpp                     # INI skin engine & themes/ scanner
│   ├── system_metrics.hpp / .cpp            # RAM, CPU, PDH Disk, Kernel pools & top procs
│   ├── memory_cleaner.hpp / .cpp            # EmptyWorkingSet & NtSetSystemInformation
│   ├── renderer.hpp / .cpp                  # GDI+ 32-bit PARGB themeable renderer
│   └── widget_window.hpp / .cpp             # Win32 layered window, live skin menu & tray
├── themes/                                  # Built-in & community .ini skins
├── CMakeLists.txt
├── build.ps1
├── CONTRIBUTING.md
└── LICENSE
```

---

## Contributing & License

Contributions and community skins are warmly welcomed — see [CONTRIBUTING.md](CONTRIBUTING.md) and [`themes/README.md`](themes/README.md).
Released under the [MIT License](LICENSE).
