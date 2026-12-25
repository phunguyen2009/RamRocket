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
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

Một tiện ích nổi siêu nhẹ viết thuần **C++20 / Win32 + GDI+** để theo dõi hệ thống (`RAM % | CPU % | DISK %`), **tùy biến giao diện & phóng to/thu nhỏ tự do**, cùng **công cụ dọn RAM Windows trung thực** — dành cho người thích tùy biến desktop và dân hệ thống cần một thanh HUD gọn đẹp, **không cài kernel driver** và hỗ trợ **skin `.ini` cộng đồng**.

**[Trang tải & xem trước trực tiếp 19 skin → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket Themes Showcase](themes-preview.png)

> **Vì sao RamRocket ra đời**
> Nhiều phần mềm "tăng tốc RAM" thương mại chạy kèm hàng loạt kernel driver, dịch vụ nền và tiến trình quảng cáo (chiếm ~100+ MB RAM), đồng thời phóng đại con số "đã giải phóng 1.8 GB" chỉ vì xóa bộ nhớ đệm Standby vốn đã được Windows tính là `Available`.
>
> **RamRocket** là công cụ Win32/GDI+ độc lập gọn trong **1 file `.exe` portable ~465 KB** (~5 MB Private RAM, **0 kernel driver**, **0 dịch vụ nền**), hiển thị **mức giảm RAM thực tế trung thực**, hỗ trợ **chỉnh kích thước trực tiếp theo ý muốn**, và dùng **hệ thống skin `.ini` tải nóng không cần khởi động lại**.

---

## Tính năng nổi bật

- **Sinh ra cho tùy biến desktop (Rainmeter / TaskbarX / Bento)**:
  - **3 bố cục gốc** chọn theo từng skin: `capsule` (thanh kính nổi kèm thanh tiến trình mảnh), `cards` (các ô Bento tách biệt), và `compact` (dải siêu mỏng 34px hợp với taskbar căn giữa).
  - **4 biểu tượng dọn RAM vector sắc nét**: `spark`, `bolt`, `sweep`, `ring`, đặt được ở bên `left` hoặc `right`.
  - **Chỉnh kích thước tùy ý (`65%–200%`)**: click vào widget rồi giữ `Ctrl + lăn chuột` (hỗ trợ cả cuộn mịn touchpad, mỗi bước `5%`), bấm thanh `− / 100% / +` ngay trong ngăn mở rộng (bấm vào `%` để về `100%`), chọn mức sẵn trong menu chuột phải **Size**, hoặc nhập số chính xác ở khóa `scale_pct` trong `config.ini`.
  - **Đổi skin & tự động tải nóng tức thì**: chuyển nhanh (`‹ Theme ›`) trong ngăn mở rộng, hoặc lưu/thả file `.ini` vào `themes/` — RamRocket tự theo dõi thư mục (`ReadDirectoryChangesW`) và nạp lại ngay không cần khởi động lại.
  - **Đầy đủ tùy chỉnh hằng ngày**: `Lock Position`, chỉnh độ mờ `Opacity` (50%–100%), chọn ngưỡng `Auto-clean` (`75%–95%`), phím tắt toàn cục tùy chọn `Ctrl + Alt + R` dọn RAM nhanh, tự hít mép màn hình, tự lật ngăn theo biên màn hình và Per-Monitor DPI Awareness V2.
- **Công cụ dọn RAM Windows trung thực (không kernel driver)**:
  - Cắt gọn working set của các tiến trình người dùng (`EmptyWorkingSet`) ngay ở chế độ thường.
  - Hỗ trợ tùy chọn chạy quyền Admin với NT memory list (`NtSetSystemInformation` `SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList` và tùy chọn `MemoryFlushModifiedList`.
  - Báo cáo **lượng RAM vật lý `In-Use` thực sự giảm** (`beforeInUse - afterInUse`) tách biệt hoàn toàn với phần Standby/System Cache.
- **Ngăn chẩn đoán mở rộng trực tiếp**:
  - Theo dõi RAM vật lý, Commit Charge, **Kernel Nonpaged / Paged Pool** và System Cache.
  - Top 4 tiến trình dùng Working Set cao nhất (chỉ truy vấn khi mở ngăn bằng quyền nhẹ `PROCESS_QUERY_LIMITED_INFORMATION`, thân thiện với anti-cheat và tiết kiệm CPU).
  - Nút bật/tắt từng chế độ dọn, `Always on Top`, `Auto-clean` theo ngưỡng có cooldown, nút `Elevate` nâng quyền một chạm và `Exit`.

---

## Skin đi kèm & Đóng góp cộng đồng

RamRocket tích hợp sẵn **19 skin tinh tuyển** trong thư mục [`themes/`](../themes/) (xem trước trực tiếp tại [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

| Nhóm | Danh sách skin |
|---|---|
| **Sáng & giấy (4)** | **Mica Daylight** (`cards`), **Catppuccin Latte** (`cards`), **Paper Ink** (`compact`), **Alabaster Sage** (`capsule`) |
| **Kinh điển dev/ricer (7)** | **Obsidian Glass** *(mặc định)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Tối giản & phần cứng (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure** (`compact`), **Graphite Strip** (`compact`), **Taskbar Minimal** (`compact`) |

**Muốn chia sẻ skin của riêng bạn?**
1. Xem hướng dẫn ngắn gọn trong [`themes/README.md`](../themes/README.md).
2. Thả hoặc chỉnh file `.ini` trong `themes/` — RamRocket tự động nạp nóng tức thì khi lưu.
3. Xem trước và gửi nhanh bằng nút **Gửi skin** trên [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev), hoặc mở **Pull Request** thêm `themes/<ten-skin>.ini` và cập nhật `themes/manifest.json`.

---

## Mức tiêu thụ đo thực tế (Windows 10 LTSC x64)

| Chỉ số | RamRocket (Release x64) |
|---|---|
| Dung lượng file `.exe` độc lập (MinGW static UCRT) | **~465 KB** |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Kernel driver / Dịch vụ nền | **0 / 0** |
| Thư viện DLL ngoài cần cài thêm | **Không có** (chỉ dùng DLL hệ thống Windows + UCRT) |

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
