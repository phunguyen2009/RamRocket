# RamRocket

<p align="center">
  <a href="../README.md">English</a> |
  <strong>Tiếng Việt</strong> |
  <a href="README.ru.md">Русский</a> |
  <a href="README.zh-CN.md">简体中文</a> |
  <a href="README.ja.md">日本語</a> |
  <a href="README.es.md">Español</a>
</p>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~725%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

Một tiện ích nổi siêu nhẹ viết thuần **C++20 / Win32 + GDI+** để theo dõi hệ thống (`RAM % | CPU % | DISK %`), **tùy biến giao diện & phóng to/thu nhỏ tự do**, cùng **công cụ dọn RAM Windows trung thực** — dành cho người thích tùy biến desktop và dân hệ thống cần một thanh HUD gọn đẹp, **không cài kernel driver** và hỗ trợ **skin `.ini` cộng đồng**.

**[Trang tải & xem trước trực tiếp 21 skin → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](showcase/01-hero-overview.png)

> **Vì sao RamRocket ra đời**
> Nhiều phần mềm "tăng tốc RAM" thương mại chạy kèm hàng loạt kernel driver, dịch vụ nền và tiến trình quảng cáo (chiếm ~100+ MB RAM), đồng thời phóng đại con số "đã giải phóng 1.8 GB" chỉ vì xóa bộ nhớ đệm Standby vốn đã được Windows tính là `Available`.
>
> **RamRocket** là công cụ Win32/GDI+ độc lập gọn trong **1 file `.exe` portable ~725 KB** (~5.2 MB Active Private RAM, **0 kernel driver**, **0 dịch vụ nền**), hiển thị **mức giảm RAM thực tế trung thực**, hỗ trợ **chỉnh kích thước trực tiếp theo ý muốn**, **tối ưu Windows 11**, và dùng **hệ thống skin `.ini` tải nóng không cần khởi động lại**.

---

## Tính năng nổi bật

- **Sinh ra cho tùy biến desktop (Rainmeter / TaskbarX / Bento)**:
  - **Skin Engine v2**: 3 bố cục (`capsule`, `cards`, `compact`), **6 biểu tượng dọn RAM vector** (`spark`, `bolt`, `sweep`, `ring`, `pulse`, `hex`), biểu đồ **sparkline** 24 mẫu, chọn hiển thị 1–3 chỉ số (`164/224/284px`), nhãn tùy chỉnh, gradient ngang/dọc và ánh kính đỉnh.
  - **Chỉnh kích thước tùy ý (`65%–200%`)**: click vào widget rồi dùng `Ctrl + lăn chuột` (`±5%`, hỗ trợ cuộn mịn touchpad), `Ctrl + / - / 0`, thanh `− / 100% / +` trong ngăn mở rộng, menu chuột phải **Size**, hoặc `scale_pct` trong `config.ini`.
  - **Đổi skin & tự động tải nóng tức thì**: chuyển nhanh (`‹ Theme ›`) trong ngăn mở rộng, thiết kế trực quan bằng **Visual Skin Studio** trên web, hoặc lưu/thả file `.ini` vào `themes/` (`ReadDirectoryChangesW`).
  - **Tối ưu Windows 11 & tiện ích hằng ngày**: menu chuột phải tối tự động, EcoQoS, chế độ xuyên chuột **Click-through** (`WS_EX_TRANSPARENT`), tự ẩn khi toàn màn hình (**Auto-hide in Fullscreen**), đồng bộ giao diện Sáng/Tối theo Windows, `Lock Position`, `Opacity` (50%–100%), **Auto-clean thông minh** (chống giật lặp & tạm dừng khi chơi game toàn màn hình), phím tắt toàn cục tùy chỉnh (`Ctrl + Alt + R`), ô chỉ số thứ 3 chuyển được sang **GPU %** (đa engine) hoặc **Network** (Down/Up), khởi động quyền Admin không UAC qua Task Scheduler COM, và kiểm tra cập nhật thủ công `Check for Updates...`.
- **Công cụ dọn RAM Windows trung thực (không kernel driver)**:
  - Cắt gọn working set của các tiến trình người dùng (`EmptyWorkingSet`) kèm tùy chọn **Skip Active Window** và danh sách ngoại lệ **Excluded Processes** (`exclude_processes`).
  - Hỗ trợ tùy chọn chạy quyền Admin với NT memory list (`NtSetSystemInformation` `SystemMemoryListInformation`): `MemoryEmptyWorkingSets` (khi không lọc), `MemoryPurgeStandbyList` và `MemoryFlushModifiedList`.
  - Báo cáo **lượng RAM vật lý `In-Use` thực sự giảm** (`beforeInUse - afterInUse`) tách biệt hoàn toàn với phần Standby/System Cache.
- **Ngăn chẩn đoán tương tác mở rộng**:
  - Theo dõi RAM vật lý, Commit Charge, **Kernel Nonpaged / Paged Pool** (cảnh báo áp lực bất thường) và System Cache.
  - **Top 4 tiến trình tương tác** theo Active Private Working Set (chỉ truy vấn khi mở ngăn bằng `PROCESS_QUERY_LIMITED_INFORMATION`): bấm trái để trim riêng nhóm tiến trình, bấm phải để **Trim Only**, **Exclude from Trim**, hoặc **End Process** (chặn tiến trình hệ thống trọng yếu + hộp thoại xác nhận).
  - Nút bật/tắt từng chế độ dọn, `Always on Top`, `Auto-clean`, `Elevate`, `Copy Diagnostics` và `Exit`.

---

## Skin đi kèm & Đóng góp cộng đồng

RamRocket tích hợp sẵn **21 skin tinh tuyển** trong thư mục [`themes/`](../themes/) (xem trước trực tiếp và tự tạo skin tại [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

| Nhóm | Danh sách skin |
|---|---|
| **Engine v2 Showcase (2)** | **Telemetry Pulse** (`cards` + `sparkline` + `pulse`), **RAM Only Mini** (`capsule` 1 chỉ số `MEM` + `sparkline` + `hex`) |
| **Sáng & giấy (4)** | **Mica Daylight** (`cards`), **Catppuccin Latte** (`cards`), **Paper Ink** (`compact`), **Alabaster Sage** (`capsule`) |
| **Kinh điển dev/ricer (7)** | **Obsidian Glass** *(mặc định)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Tối giản & phần cứng (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure** (`compact`), **Graphite Strip** (`compact`), **Taskbar Minimal** (`compact`) |

**Muốn chia sẻ skin của riêng bạn?**
1. Xem hướng dẫn ngắn gọn trong [`themes/README.md`](../themes/README.md).
2. Thả hoặc chỉnh file `.ini` trong `themes/` — RamRocket tự động nạp nóng tức thì khi lưu.
3. Thiết kế & gửi nhanh bằng **Visual Skin Studio** trên [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev), hoặc mở **Pull Request** thêm `themes/<ten-skin>.ini` và cập nhật `themes/manifest.json`.

---

## Mức tiêu thụ đo thực tế (Windows 10 LTSC x64)

| Chỉ số | RamRocket (Release x64) |
|---|---|
| Dung lượng file `.exe` độc lập (MinGW static UCRT) | **~725 KB** *(gồm icon 6 kích cỡ)* |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Kernel driver / Dịch vụ nền | **0 / 0** |
| Thư viện DLL ngoài cần cài thêm | **Không có** (chỉ dùng DLL hệ thống Windows + UCRT) |

*(Về cảnh báo nhầm SmartScreen/Antivirus cho file mã nguồn mở chưa ký số và danh sách đầy đủ API sử dụng, xem mục **Security, Transparency & Antivirus False Positives** trong [`README.md`](../README.md).)*

---

## Bắt đầu nhanh

### Cách 1: Tải bản Portable dựng sẵn
Tải `RamRocket-x64.zip` ở mục **Releases**, giải nén `RamRocket.exe` cùng thư mục `themes/` vào cùng chỗ rồi chạy `RamRocket.exe`. Thiết lập được lưu an toàn theo kiểu atomic vào `config.ini` cạnh file chạy (tự động chuyển sang `%APPDATA%\RamRocket\config.ini` nếu đặt trong thư mục chỉ đọc như `Program Files`).

### Cách 2: Tự biên dịch từ mã nguồn

**Yêu cầu:** Windows 10/11 (x64), CMake 3.20+, và **MinGW-w64 (UCRT GCC / Ninja)** hoặc **Visual Studio 2022 (MSVC)**.

#### MinGW-w64 + Ninja (biên dịch, chạy unit test & tự dọn thư mục build)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
Thêm `-KeepCache` nếu muốn giữ lại thư mục `build/`.

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Sao chép thư mục `themes/` cạnh `build\Release\RamRocket.exe` để nạp đủ bộ skin.

---

## Ủng hộ tác giả

Nếu RamRocket hữu ích với bạn và bạn muốn mời tác giả một ly cà phê để tiếp tục phát triển dự án:

- **PayPal.Me:** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **PayPal thanh toán trực tiếp:** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **Chuyển khoản ngân hàng (Techcombank — VietQR / Napas 247):**
  - **Chủ tài khoản:** `NGUYEN HOANG PHU`
  - **Số tài khoản:** `1907 6665 9990 14`

<p align="left">
  <img src="donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## Đóng góp & Giấy phép

Mọi đóng góp mã nguồn và skin cộng đồng đều được hoan nghênh — xem [CONTRIBUTING.md](../CONTRIBUTING.md) và [`themes/README.md`](../themes/README.md).
Phát hành theo giấy phép [GNU General Public License v2.0](../LICENSE) (`GPL-2.0-only`).
