# RamRocket

<p align="center">
  <a href="../README.md">English</a> |
  <a href="README.vi.md">Tiếng Việt</a> |
  <a href="README.ru.md">Русский</a> |
  <strong>简体中文</strong> |
  <a href="README.ja.md">日本語</a> |
  <a href="README.es.md">Español</a>
</p>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~725%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

一款轻量、**支持自定义主题与自由缩放的原生 C++20 / Win32 + GDI+** 桌面悬浮监控条（`RAM % | CPU % | DISK %`）与**诚实的 Windows 内存清理工具**——专为桌面美化玩家与系统爱好者打造，**零内核驱动**，支持**社区 `.ini` 皮肤热重载**。

**[在线交互预览 21 套皮肤与下载 → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](showcase/01-hero-overview.png)

> **为什么开发 RamRocket**
> 许多臃肿的商业“内存加速球”往往常驻多个内核过滤驱动、后台服务与广告任务（占用 100+ MB 内存），并把清理 Windows 本就视为可用（`Available`）的 Standby 缓存夸大显示为“已释放 1.8 GB”。
>
> **RamRocket** 采用纯原生 Win32/GDI+ 编写，单个**便携式 `.exe` 仅 ~725 KB**（约 5.2 MB 活动私有内存，**0 内核驱动**，**0 后台服务**），提供**真实内存释放统计**、**自由缩放尺寸**、**Windows 11 深度适配**以及**无需重启的 `.ini` 皮肤引擎**。

---

## 核心特性

- **专为桌面美化打造（适配 Rainmeter / TaskbarX / Bento 风格）**：
  - **Skin Engine v2**：3 种布局（`capsule`、`cards`、`compact`）、**6 种矢量清理图标**（`spark`、`bolt`、`sweep`、`ring`、`pulse`、`hex`）、24 点实时 **sparkline** 折线图、1–3 项可选指标（`164/224/284px`）、自定义短标签、水平/垂直渐变及玻璃高光。
  - **自由缩放（`65%–200%`）**：`Ctrl + 鼠标滚轮`（`±5%`）、`Ctrl + / - / 0`、抽屉内 `− / 100% / +`、右键 **Size** 预设或 `config.ini` 中的 `scale_pct`。
  - **实时切换与自动热重载**：支持抽屉切换（`‹ Theme ›`）、浏览器端 **Visual Skin Studio** 可视化配色，以及 `themes/` 目录自动监控（`ReadDirectoryChangesW`）。
  - **Windows 11 与日常控制**：原生暗色右键菜单、EcoQoS 效率模式、鼠标穿透 **Click-through**（`WS_EX_TRANSPARENT`）、全屏自动隐藏、跟随系统浅色/深色主题、`Lock Position`、`Opacity`（50%–100%）、**自适应 Auto-clean**（迟滞回退 + 全屏游戏暂停）、可配置全局快捷键（默认 `Ctrl + Alt + R`）、第 3 项指标切换 **Disk / GPU % / Network (Down/Up)**、Task Scheduler COM 免 UAC 管理员开机启动，以及手动 `Check for Updates...`。
- **诚实的 Windows 内存清理（零内核驱动）**：
  - 普通权限即可修剪用户进程工作集（`EmptyWorkingSet`），支持 **Skip Active Window** 与 **Excluded Processes** 白名单（`exclude_processes`）。
  - 可选管理员权限调用 `NtSetSystemInformation`（`SystemMemoryListInformation`）：`MemoryEmptyWorkingSets`、`MemoryPurgeStandbyList`、`MemoryFlushModifiedList`。
  - 将**实际物理 `In-Use` 内存减少量**与 Standby/系统缓存回收分开清晰展示。
- **可交互实时诊断抽屉**：
  - 物理内存、Commit Charge、**内核非分页/分页池（Kernel NP / P）**（异常压力高亮）与系统缓存。
  - **可交互 Top 4 进程**（按 Active Private Working Set，仅展开时以 `PROCESS_QUERY_LIMITED_INFORMATION` 查询）：左键单独修剪，右键 **Trim Only**、**Exclude from Trim** 或 **End Process**（系统关键进程保护 + 二次确认）。
  - 清理开关、`Always on Top`、`Auto-clean`、`Elevate`、`Copy Diagnostics` 与 `Exit`。

---

## 内置皮肤与社区投稿

RamRocket 在 [`themes/`](../themes/) 中内置 **21 套精选皮肤**（可在 [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev) 实时预览并在 **Visual Skin Studio** 中定制）：

| 分组 | 皮肤列表 |
|---|---|
| **Engine v2 展示 (2)** | **Telemetry Pulse**（`cards` + `sparkline` + `pulse`）、**RAM Only Mini**（`capsule` 单指标 `MEM` + `sparkline` + `hex`） |
| **浅色与纸感 (4)** | **Mica Daylight**、**Catppuccin Latte**、**Paper Ink**、**Alabaster Sage** |
| **经典开发配色 (7)** | **Obsidian Glass** *（默认）*、**Tokyo Night**、**Catppuccin Mocha**、**Nord Frost**、**Gruvbox Warm**、**Kanagawa Wave**、**Everforest Dark** |
| **极简与终端 (8)** | **Dracula Soft**、**Rosé Pine**、**Espresso Brass**、**Amber CRT**、**Cyber Mono**、**OLED Pure**、**Graphite Strip**、**Taskbar Minimal** |

**想发布你自己的皮肤？**
1. 阅读 [`themes/README.md`](../themes/README.md) 中的单页制作指南。
2. 将 `.ini` 皮肤放入 `themes/`，RamRocket 会自动热重载。
3. 通过 **Visual Skin Studio** 投稿，或提交 **Pull Request** 添加 `themes/<your-skin>.ini` 并更新 `themes/manifest.json`。

---

## 实测资源占用（Windows 10 LTSC x64）

| 指标 | RamRocket (Release x64) |
|---|---|
| 独立可执行文件体积（MinGW 静态 UCRT） | **~725 KB** *（含 6 尺寸应用图标）* |
| 活动私有工作集 / 私有提交内存 | **~5.2 MB / ~6.0 MB** |
| 内核驱动 / 后台服务 | **0 / 0** |
| 外部运行库 DLL 依赖 | **无**（仅依赖 Windows 系统 DLL + UCRT） |

*（关于未签名开源二进制文件的 SmartScreen / 杀毒误报说明及完整 API 清单，请参阅 [`README.md`](../README.md) 中的 **Security, Transparency & Antivirus False Positives** 章节。）*

---

## 快速开始

### 方式一：下载便携版压缩包
从 **Releases** 下载 `RamRocket-x64.zip`，将 `RamRocket.exe` 和 `themes/` 文件夹解压到同一目录后直接运行。配置以原子写入方式保存在同目录 `config.ini` 中；若放在只读目录（如 `Program Files`），会自动回退至 `%APPDATA%\RamRocket\config.ini`。

### 方式二：从源码编译

**环境要求：** Windows 10/11 (x64)、CMake 3.20+，以及 **MinGW-w64 (UCRT GCC / Ninja)** 或 **Visual Studio 2022 (MSVC)**。

#### MinGW-w64 + Ninja（自动编译、运行单元测试并清理缓存）
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
附加 `-KeepCache` 可保留中间 `build/` 目录。

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
将 `themes/` 复制到 `build\Release\RamRocket.exe` 同级目录即可加载全部内置皮肤。

---

## 支持作者

如果 RamRocket 对你有帮助，欢迎赞助支持项目的持续维护与开发：

- **PayPal.Me：** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **PayPal 直接赞助链接：** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **越南银行转账（Techcombank — VietQR / Napas 247）：**
  - **户名：** `NGUYEN HOANG PHU`
  - **账号：** `1907 6665 9990 14`

<p align="left">
  <img src="donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## 贡献与开源协议

欢迎提交代码改进与社区皮肤——请参阅 [CONTRIBUTING.md](../CONTRIBUTING.md) 和 [`themes/README.md`](../themes/README.md)。
本项目基于 [GNU General Public License v2.0](../LICENSE)（`GPL-2.0-only`）开源发布。
