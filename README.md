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
![Binary Size](https://img.shields.io/badge/binary-~725%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

A lightweight, **themeable and freely resizable native C++20 / Win32 + GDI+** floating desktop monitor (`RAM % | CPU % | DISK %`) and **honest Windows memory trimmer** — built for desktop customizers and systems enthusiasts who want a clean, original HUD with **zero kernel drivers** and **community-made `.ini` skins**.

**[Live Interactive Download & Skin Preview → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](docs/showcase/01-hero-overview.png)

> **Why RamRocket exists**
> Heavy commercial "RAM booster" widgets often run multiple kernel filter drivers, background services, and ad tasks (~100+ MB commit) while displaying inflated "1.8 GB released" popups that merely cleared Standby Cache Windows already treated as `Available`.
>
> **RamRocket** is an original, clean-room Win32/GDI+ utility in a single **~725 KB portable `.exe`** (~5.2 MB Active Private RAM, **0 kernel drivers**, **0 background services**) with **honest memory delta telemetry**, **live custom sizing**, **Windows 11 optimizations**, and a **hot-reloadable `.ini` skin engine** anyone can theme and share.

---

## Highlights

- **Built for desktop customization (Rainmeter / TaskbarX / Bento setups)**:
  - **Skin Engine v2**: 3 layouts (`capsule`, `cards`, `compact`), 6 vector clean glyphs (`spark`, `bolt`, `sweep`, `ring`, `pulse`, `hex`), optional live 24-sample **sparklines**, selective 1–3 visible metrics (`164/224/284px`), custom short labels, horizontal/vertical gradients, and configurable glass sheen.
  - **Custom live widget sizing (`65%–200%`)**: click the widget and use `Ctrl + Mouse Wheel` (`±5%`, with precision touchpad support), keyboard `Ctrl + / - / 0` (and `Esc` / `←` / `→` in the drawer), the inline `− / 100% / +` size bar inside the expanded drawer (click `%` to reset), right-click **Size** presets, or any exact integer `scale_pct` in `config.ini` (with automatic work-area height cap on high-DPI displays).
  - **Live skin switching & automatic hot reload**: cycle skins inline (`‹ Theme ›`) inside the drawer, design visually in the browser **Visual Skin Studio**, or edit/drop any `.ini` file inside `themes/` (`ReadDirectoryChangesW`).
  - **Windows 11 & daily controls**: native dark right-click menus, EcoQoS efficiency mode, **Click-through** pass-through HUD (`WS_EX_TRANSPARENT`) with tray recovery tip, optional **Auto-hide in Fullscreen**, optional **Follow Windows Light/Dark** skin sync, `Lock Position`, per-widget `Opacity` (50%–100%), **adaptive `Auto-clean`** (`75%–95%` with hysteresis, low-yield exponential backoff, and automatic fullscreen/game pause), configurable global hotkey (default `Ctrl + Alt + R`, with conflict detection), optional **GPU %** (multi-engine per-adapter) or **Network** (`Down / Up` split) in the 3rd metric slot (0 kernel drivers), **Excluded Processes** submenu, User-SID-scoped UAC-free elevated startup via Task Scheduler COM, `Copy Diagnostics`, and manual on-demand `Check for Updates...`.
- **Honest Windows memory trimmer (zero kernel drivers)**:
  - Trims accessible user-process working sets (`EmptyWorkingSet`) out of the box, with optional **Skip Active Window** and a per-app **Exclude List** (`exclude_processes`).
  - Optional elevated NT memory-list cleanup (`NtSetSystemInformation` `SystemMemoryListInformation`): `MemoryEmptyWorkingSets` (when unfiltered), `MemoryPurgeStandbyList`, and optional `MemoryFlushModifiedList`.
  - Reports **real physical `In-Use` reduction** (`beforeInUse - afterInUse`) separately from Standby/System Cache eviction.
- **Interactive expandable diagnostics drawer**:
  - Physical RAM, Commit Charge (with pressure alerts), **Kernel Nonpaged / Paged Pool** (with leak/pressure alerts), and System Cache.
  - **Interactive Top 4 processes** by true **Active Private Working Set** (`PROCESS_MEMORY_COUNTERS_EX2`, queried only while expanded via `PROCESS_QUERY_LIMITED_INFORMATION` within the active Windows session): left-click a row to trim that process group only, or right-click to **Trim Only**, **Exclude from Trim**, or **End Process** (protected OS/shell processes blocked + confirmation prompt).
  - Granular cleanup toggles, `Always on Top`, optional `Auto-clean` threshold with cooldown, one-click `Elevate`, and `Exit`.

---

## Showcase

**v1.5 Features — Interactive Top Processes, Exclude List, Switchable 3rd Telemetry Slot & Live Scaling**

![RamRocket v1.5 Features](docs/showcase/03-v15-features-showcase.png)

**Windows 11 Light vs Dark Mode (`Follow Windows Light/Dark`)**

![Windows 11 Light vs Dark Mode](docs/showcase/04-light-vs-dark-win11.png)

---

## Included Skins & Community Submissions

RamRocket ships with **21 curated starter skins** inside [`themes/`](themes/) (preview all 21 live and craft custom skins in **Visual Skin Studio** at [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

![All 21 Bundled Skins](docs/showcase/02-all-21-skins-gallery.png)

| Group | Skins |
|---|---|
| **Engine v2 Showcase (2)** | **Telemetry Pulse** (`cards` + `sparkline` + `pulse`), **RAM Only Mini** (`capsule` 1-metric `MEM` + `sparkline` + `hex`) |
| **Light & Paper (4)** | **Mica Daylight** (`cards`), **Catppuccin Latte** (`cards`), **Paper Ink** (`compact`), **Alabaster Sage** (`capsule`) |
| **Classic Dev & Ricer (7)** | **Obsidian Glass** *(default)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Minimal, Hardware & Terminal (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure** (`compact`), **Graphite Strip** (`compact`), **Taskbar Minimal** (`compact`) |

**Want to publish your own skin?**
1. Read the 1-page authoring guide in [`themes/README.md`](themes/README.md).
2. Drop your `.ini` skin in `themes/` — RamRocket hot-reloads it automatically while you edit.
3. Preview & submit directly via the browser **Visual Skin Studio** on [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev), or open a **Pull Request** adding `themes/<your-skin>.ini` and updating `themes/manifest.json`.

![Visual Skin Studio](docs/showcase/05-visual-skin-studio.png)

---

## Measured Footprint (Windows 10 LTSC x64)

| Metric | RamRocket (Release x64) |
|---|---|
| Standalone binary size (MinGW static UCRT) | **~725 KB** *(includes 6-size app icon)* |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Kernel drivers / Background services | **0 / 0** |
| External runtime DLL dependencies | **None** (Windows system DLLs + UCRT only) |

---

## Security, Transparency & Antivirus False Positives

If **Windows SmartScreen**, **Windows Defender**, or a few **VirusTotal** scanners flag `RamRocket.exe` (for example `Wacatac`, `Gen:Variant`, or generic heuristic/AI alerts), **it is a false positive caused by two standard factors**:

1. **Unsigned open-source binary:** RamRocket is a free, solo-maintained open-source tool without a paid EV code-signing certificate, so Windows SmartScreen warns on newly released unsigned `.exe` files by default.
2. **Real Windows memory & process APIs:** A real RAM trimmer and process inspector must call `EmptyWorkingSet`, `NtSetSystemInformation` (`SystemMemoryListInformation`), `OpenProcess` / `TerminateProcess`, and optional Task Scheduler COM (`ITaskService`). Heuristic/AI antivirus engines routinely flag small native C++ binaries that import those APIs.

### Everything RamRocket touches (100% auditable in [`src/`](src/))

| Surface | Exact behavior | Source |
|---|---|---|
| **Kernel drivers & services** | **None.** Pure user-mode Win32/GDI+ executable; zero `.sys` drivers, zero background services. | [`CMakeLists.txt`](CMakeLists.txt) |
| **Network traffic** | **Zero background requests, zero telemetry.** The only outbound call is a single HTTPS `GET` to `api.github.com/repos/phunguyen2009/RamRocket/releases/latest` when you manually click **Check for Updates...** (it never auto-downloads or auto-runs anything). | [`src/platform_tasks.cpp`](src/platform_tasks.cpp) |
| **Memory & processes** | Trims user-mode working sets (`EmptyWorkingSet`), optionally purges Standby/Modified lists when elevated (`NtSetSystemInformation`), and reads top processes via `PROCESS_QUERY_LIMITED_INFORMATION` only while the drawer is open. Protected OS processes cannot be ended. | [`src/memory_cleaner.cpp`](src/memory_cleaner.cpp), [`src/system_metrics.cpp`](src/system_metrics.cpp) |
| **Registry & startup** | Reads `HKCU\...\Themes\Personalize\AppsUseLightTheme` for Light/Dark detection. Only writes `HKCU\...\Run\RamRocket` or Scheduled Task `\RamRocket` if you explicitly enable **Start with Windows**, and deletes them when unchecked. | [`src/config.cpp`](src/config.cpp), [`src/platform_tasks.cpp`](src/platform_tasks.cpp) |
| **Files written** | Only `config.ini` beside `RamRocket.exe` (or `%APPDATA%\RamRocket\config.ini` if the folder is read-only). | [`src/config.cpp`](src/config.cpp) |

### Don't trust prebuilt binaries? Verify or build it yourself

- **Transparent GitHub Actions CI builds & checksums:** Every official `RamRocket-x64.zip` published under **Releases** is compiled directly from this public repository on Microsoft-hosted GitHub Actions runners ([`.github/workflows/build.yml`](.github/workflows/build.yml), verified on both MSVC x64 and MinGW-w64) with published `SHA256SUMS.txt` and GitHub build provenance attestation.
- **Small, readable C++ codebase:** The entire app is 8 small `.cpp` files under [`src/`](src/) with zero obfuscation and zero bundled third-party binaries. Audit the code yourself and compile your own `RamRocket.exe` in seconds below.

---

## Quick Start

### Option 1: Download Prebuilt Portable Package
Download `RamRocket-x64.zip` from **Releases**, extract `RamRocket.exe` and the `themes/` folder together, and run `RamRocket.exe`. Settings are saved portably (and atomically) in `config.ini` next to the executable, with automatic fallback to `%APPDATA%\RamRocket\config.ini` if placed in a read-only folder. *(See [Security, Transparency & Antivirus False Positives](#security-transparency--antivirus-false-positives) if SmartScreen or an AV scanner warns on the unsigned binary.)*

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
│   ├── showcase/                            # High-res v1.5 overview, features & 21-skin gallery
│   ├── themes-preview.png                   # Legacy compact preview image
│   ├── donate-techcombank-qr.png            # Techcombank VietQR donation code
│   └── README.{vi,ru,zh-CN,ja,es}.md        # Localized documentation
├── resources/
│   ├── app.manifest                         # PerMonitorV2 DPI & Win10/11 manifest
│   ├── app.rc                               # Version metadata, icon & manifest
│   └── ramrocket.ico                        # 6-size Windows application icon (16–256px)
├── src/
│   ├── main.cpp                             # Entry point, DPI v2, EcoQoS & dark menus
│   ├── metrics_math.hpp                     # Pure math, formatting, semver & net helpers
│   ├── config.hpp / .cpp                    # Atomic config.ini, AppData fallback & filters
│   ├── theme.hpp / .cpp                     # Skin Engine v2 parser & themes/ scanner
│   ├── system_metrics.hpp / .cpp            # RAM, CPU, Disk/GPU/Net, pools & top procs
│   ├── memory_cleaner.hpp / .cpp            # Filtered/group working-set trim & NT purge
│   ├── platform_tasks.hpp / .cpp            # Task Scheduler COM startup & manual WinHTTP update
│   ├── renderer.hpp / .cpp                  # GDI+ 32-bit PARGB sparkline & drawer renderer
│   └── widget_window.hpp / .cpp             # Win32 layered HUD, click-through & tray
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
