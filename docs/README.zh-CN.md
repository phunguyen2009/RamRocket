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
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

一款轻量、**支持自定义主题与自由缩放的原生 C++20 / Win32 + GDI+** 桌面悬浮监控条（`RAM % | CPU % | DISK %`）与**诚实的 Windows 内存清理工具**——专为桌面美化玩家与系统爱好者打造，**零内核驱动**，支持**社区 `.ini` 皮肤热重载**。

![RamRocket Themes Showcase](themes-preview.png)

> **为什么开发 RamRocket**
> 许多臃肿的商业“内存加速球”往往常驻多个内核过滤驱动、后台服务与广告任务（占用 100+ MB 内存），并把清理 Windows 本就视为可用（`Available`）的 Standby 缓存夸大显示为“已释放 1.8 GB”。
>
> **RamRocket** 采用纯原生 Win32/GDI+ 编写，单个**便携式 `.exe` 仅 ~465 KB**（约 5 MB 私有活动内存，**0 内核驱动**，**0 后台服务**），提供**真实内存释放统计**、**自由缩放尺寸**以及**无需重启的 `.ini` 皮肤引擎**。

---

## 核心特性

- **专为桌面美化打造（适配 Rainmeter / TaskbarX / Bento 风格）**：
  - **3 种原创布局**按皮肤切换：`capsule`（悬浮玻璃胶囊 + 微型进度条）、`cards`（Bento 分块卡片）、`compact`（34px 超薄单行条，适配居中任务栏）。
  - **4 种矢量清理图标**：`spark`、`bolt`、`sweep`、`ring`，可放置在左侧（`left`）或右侧（`right`）。
  - **自由调节窗口大小（`65%–200%`）**：悬停时按住 `Ctrl + 鼠标滚轮` 实时缩放（每次 `±5%`），或在展开抽屉中点击 `− / 100% / +`（点击百分比重置为 `100%`）、右键菜单 **Size** 预设，或在 `config.ini` 中指定任意 `scale_pct` 整数。
  - **实时切换与热重载皮肤**：在抽屉内点击 `‹ Theme ›` 切换，或右键 **Skins / Themes -> Reload Skins** 立即生效，无需重启。
  - **桌面细节控制**：位置锁定（`Lock Position`）、透明度（`Opacity` 50%–100%）、屏幕边缘吸附、接近边缘自动上下翻转，以及 Per-Monitor DPI Awareness V2。
- **诚实的 Windows 内存清理（零内核驱动）**：
  - 普通权限即可修剪可访问用户进程的工作集（`EmptyWorkingSet`）。
  - 可选管理员权限调用 NT 内存列表接口（`NtSetSystemInformation` `SystemMemoryListInformation`）：支持 `MemoryEmptyWorkingSets`、`MemoryPurgeStandbyList` 以及可选 `MemoryFlushModifiedList`。
  - 将**实际物理 `In-Use` 内存减少量**与 Standby/系统缓存回收分开清晰展示。
- **可展开的实时诊断抽屉**：
  - 显示物理内存、提交内存（Commit Charge）、**内核非分页/分页池（Kernel NP / P）**与系统缓存。
  - 按工作集占用显示前 4 个进程（仅展开时使用最小权限 `PROCESS_QUERY_LIMITED_INFORMATION` 查询，低开销且对反作弊友好）。
  - 独立清理开关、`Always on Top`、带冷却时间的阈值自动清理（`Auto-clean`）、一键提权（`Elevate`）与退出（`Exit`）。

---

## 内置皮肤与社区投稿

RamRocket 在 [`themes/`](../themes/) 中自带 5 套原创初始皮肤：

| 皮肤 | 布局 | 风格 |
|---|---|---|
| **Obsidian Glass** *（默认）* | `capsule` | 深邃黑曜石半透明玻璃 + 靛蓝点缀 |
| **Catppuccin Mocha** | `cards` | 柔和暖色调 Bento 分块卡片 |
| **Taskbar Minimal** | `compact` | 34px 超薄等宽状态条，适配居中任务栏 |
| **Nord Frost** | `capsule` | 北欧极夜磨砂玻璃 + 冰青色环形图标 |
| **Cyber Mono** | `cards` | 锐利终端 HUD + 霓虹翡翠绿遥测配色 |

**想发布你自己的皮肤？**
1. 阅读 [`themes/README.md`](../themes/README.md) 中的单页制作指南。
2. 将你的 `.ini` 皮肤放入 `themes/`，右键 **Reload Skins** 实时预览。
3. 提交 **Pull Request** 添加 `themes/<your-skin>.ini`，或通过 **Community Skin Submission** Issue 模板直接投稿！

---

## 实测资源占用（Windows 10 LTSC x64）

| 指标 | RamRocket (Release x64) |
|---|---|
| 独立可执行文件体积（MinGW 静态 UCRT） | **~465 KB** |
| 活动私有工作集 / 私有提交内存 | **~5.2 MB / ~6.0 MB** |
| 内核驱动 / 后台服务 | **0 / 0** |
| 外部运行库 DLL 依赖 | **无**（仅依赖 Windows 系统 DLL + UCRT） |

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
