# RamRocket

<p align="center">
  <strong>English</strong> |
  <a href="docs/README.vi.md">Tiếng Việt</a> |
  <a href="docs/README.ru.md">Русский</a> |
  <a href="docs/README.zh-CN.md">简体中文</a> |
  <a href="docs/README.ja.md">日本語</a> |
  <a href="docs/README.es.md">Español</a>
</p>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

A lightweight, **themeable and freely resizable native C++20 / Win32 + GDI+** floating desktop monitor (`RAM % | CPU % | DISK %`) and **honest Windows memory trimmer** — built for desktop customizers and systems enthusiasts who want a clean, original HUD with **zero kernel drivers** and **community-made `.ini` skins**.

**[Live Interactive Download & Skin Preview → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket Themes Showcase](docs/themes-preview.png)

> **Why RamRocket exists**
> Heavy commercial "RAM booster" widgets often run multiple kernel filter drivers, background services, and ad tasks (~100+ MB commit) while displaying inflated "1.8 GB released" popups that merely cleared Standby Cache Windows already treated as `Available`.
>
> **RamRocket** is an original, clean-room Win32/GDI+ utility in a single **~465 KB portable `.exe`** (~5 MB Active Private RAM, **0 kernel drivers**, **0 background services**) with **honest memory delta telemetry**, **live custom sizing**, and a **hot-reloadable `.ini` skin engine** anyone can theme and share.

---

## Highlights

- **Built for desktop customization (Rainmeter / TaskbarX / Bento setups)**:
  - **3 original layouts** selectable per skin: `capsule` (floating glass bar + micro progress bars), `cards` (Bento split tiles), and `compact` (ultra-slim 34px strip for centered taskbars).
  - **4 original clean glyphs**: `spark`, `bolt`, `sweep`, `ring`, placed on either `left` or `right`.
  - **Custom live widget sizing (`65%–200%`)**: click the widget and use `Ctrl + Mouse Wheel` (`±5%`, with precision touchpad support), the inline `− / 100% / +` size bar inside the expanded drawer (click `%` to reset), right-click **Size** presets, or any exact integer `scale_pct` in `config.ini`.
  - **Live skin switching & automatic hot reload**: cycle skins inline (`‹ Theme ›`) inside the drawer, or edit/drop any `.ini` file inside `themes/` — RamRocket watches `themes/` (`ReadDirectoryChangesW`) and reloads automatically with zero restart.
  - **Ricer & daily controls**: `Lock Position`, per-widget `Opacity` (50%–100%), configurable `Auto-clean` threshold (`75%–95%`), optional global hotkey `Ctrl + Alt + R` to trim RAM anytime, edge snapping, auto-flip above/below monitor edges, and Per-Monitor DPI Awareness V2.
- **Honest Windows memory trimmer (zero kernel drivers)**:
  - Trims accessible user-process working sets (`EmptyWorkingSet`) out of the box.
  - Optional elevated NT memory-list cleanup (`NtSetSystemInformation` `SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList`, and optional `MemoryFlushModifiedList`.
  - Reports **real physical `In-Use` reduction** (`beforeInUse - afterInUse`) separately from Standby/System Cache eviction.
- **Expandable live diagnostics drawer**:
  - Physical RAM, Commit Charge, **Kernel Nonpaged / Paged Pool**, and System Cache.
  - Top 4 processes by Working Set (queried only while expanded using `PROCESS_QUERY_LIMITED_INFORMATION` so overhead stays minimal and anti-cheat friendly).
  - Granular cleanup toggles, `Always on Top`, optional `Auto-clean` threshold with cooldown, one-click `Elevate`, and `Exit`.

---

## Included Skins & Community Submissions

RamRocket ships with **19 curated starter skins** inside [`themes/`](themes/) (preview all 19 live at [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

| Group | Skins |
|---|---|
| **Light & Paper (4)** | **Mica Daylight** (`cards`), **Catppuccin Latte** (`cards`), **Paper Ink** (`compact`), **Alabaster Sage** (`capsule`) |
| **Classic Dev & Ricer (7)** | **Obsidian Glass** *(default)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Minimal, Hardware & Terminal (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure** (`compact`), **Graphite Strip** (`compact`), **Taskbar Minimal** (`compact`) |

**Want to publish your own skin?**
1. Read the 1-page authoring guide in [`themes/README.md`](themes/README.md).
2. Drop your `.ini` skin in `themes/` — RamRocket hot-reloads it automatically while you edit.
3. Preview & submit directly via the **Submit Skin** dialog on [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev), or open a **Pull Request** adding `themes/<your-skin>.ini` and updating `themes/manifest.json`.

---

## Measured Footprint (Windows 10 LTSC x64)

| Metric | RamRocket (Release x64) |
|---|---|
| Standalone binary size (MinGW static UCRT) | **~465 KB** |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Kernel drivers / Background services | **0 / 0** |
| External runtime DLL dependencies | **None** (Windows system DLLs + UCRT only) |

---

## Quick Start

### Option 1: Download Prebuilt Portable Package
Download `RamRocket-x64.zip` from **Releases**, extract `RamRocket.exe` and the `themes/` folder together, and run `RamRocket.exe`. Settings are saved portably (and atomically) in `config.ini` next to the executable, with automatic fallback to `%APPDATA%\RamRocket\config.ini` if placed in a read-only folder.

### Option 2: Build from Source

**Requirements:** Windows 10/11 (x64), CMake 3.20+, and either **MinGW-w64 (UCRT GCC / Ninja)** or **Visual Studio 2022 (MSVC)**.

#### MinGW-w64 + Ninja (builds, runs unit tests & auto-cleans build cache)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
Pass `-KeepCache` to keep the intermediate `build/` directory.

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Copy `themes/` next to `build\Release\RamRocket.exe` to load all starter skins.

---

## Project Architecture

```text
RamRocket/
├── .github/
│   ├── FUNDING.yml                          # GitHub Sponsor button (PayPal)
│   ├── ISSUE_TEMPLATE/theme_submission.yml  # Community skin submission form
│   ├── PULL_REQUEST_TEMPLATE.md
│   └── workflows/build.yml                  # Windows x64 CI build, tests & Release zip
├── docs/
│   ├── themes-preview.png                   # Rendered showcase of starter skins
│   ├── donate-techcombank-qr.png            # Techcombank VietQR donation code
│   └── README.{vi,ru,zh-CN,ja,es}.md        # Localized documentation
├── resources/
│   ├── app.manifest                         # PerMonitorV2 DPI & Win10/11 manifest
│   └── app.rc                               # Version metadata, copyright & MSVC manifest
├── src/
│   ├── main.cpp                             # Entry point, DPI init, single-instance
│   ├── metrics_math.hpp                     # Pure math, formatting & clamp helpers
│   ├── config.hpp / .cpp                    # Atomic config.ini, AppData fallback & startup
│   ├── theme.hpp / .cpp                     # INI skin engine & themes/ scanner
│   ├── system_metrics.hpp / .cpp            # RAM, CPU, PDH Disk, Kernel pools & top procs
│   ├── memory_cleaner.hpp / .cpp            # EmptyWorkingSet & NtSetSystemInformation
│   ├── renderer.hpp / .cpp                  # GDI+ 32-bit PARGB cached-font renderer
│   └── widget_window.hpp / .cpp             # Win32 layered window, live scaling & tray
├── tests/
│   └── unit_tests.cpp                       # CTest unit suite for math, parsers & layout
├── themes/                                  # Built-in & community .ini skins
├── CMakeLists.txt
├── build.ps1
├── CONTRIBUTING.md
└── LICENSE
```

---

## Support the Author

If RamRocket is useful to you and you'd like to support development, any donation is deeply appreciated:

- **PayPal.Me:** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **PayPal Direct Payment:** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **Vietnam Bank Transfer (Techcombank — VietQR / Napas 247):**
  - **Account Holder:** `NGUYEN HOANG PHU`
  - **Account Number:** `1907 6665 9990 14`

<p align="left">
  <img src="docs/donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## Contributing & License

Contributions and community skins are warmly welcomed — see [CONTRIBUTING.md](CONTRIBUTING.md) and [`themes/README.md`](themes/README.md).
Released under the [GNU General Public License v2.0](LICENSE) (`GPL-2.0-only`).
