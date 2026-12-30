# RamRocket

<p align="center">
  <a href="../README.md">English</a> |
  <a href="README.vi.md">Tiếng Việt</a> |
  <strong>Русский</strong> |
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

Лёгкий, **настраиваемый и свободно масштабируемый нативный виджет на C++20 / Win32 + GDI+** для мониторинга (`RAM % | CPU % | DISK %`) и **честной очистки памяти Windows** — создан для любителей кастомизации рабочего стола и системных энтузиастов, которым нужен чистый HUD **без драйверов ядра** и с **поддержкой пользовательских `.ini`-скинов**.

**[Интерактивная загрузка и предпросмотр 21 скина → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](showcase/01-hero-overview.png)

> **Зачем нужен RamRocket**
> Тяжёлые коммерческие «ускорители ОЗУ» часто устанавливают драйверы фильтров ядра, фоновые службы и рекламные задачи (~100+ МБ commit), при этом рисуя завышенные отчёты «освобождено 1.8 ГБ» за счёт очистки Standby Cache, который Windows уже считала доступной памятью (`Available`).
>
> **RamRocket** — это чистая утилита на Win32/GDI+ в одном **портативном `.exe` размером ~725 КБ** (~5.2 МБ активной приватной памяти, **0 драйверов ядра**, **0 фоновых служб**) с **честной телеметрией освобождения памяти**, **плавным изменением размера**, **оптимизациями для Windows 11** и **движком `.ini`-скинов с горячей перезагрузкой**.

---

## Основные возможности

- **Создан для кастомизации рабочего стола (Rainmeter / TaskbarX / Bento)**:
  - **Skin Engine v2**: 3 макета (`capsule`, `cards`, `compact`), **6 векторных значков** (`spark`, `bolt`, `sweep`, `ring`, `pulse`, `hex`), живые графики **sparkline** (24 отсчёта), выборочное отображение 1–3 метрик (`164/224/284px`), свои подписи, горизонтальные/вертикальные градиенты и настраиваемый блик стекла.
  - **Произвольный размер (`65%–200%`)**: `Ctrl + колесо мыши` (`±5%`), `Ctrl + / - / 0`, панель `− / 100% / +` в шторке, подменю ПКМ **Size** или `scale_pct` в `config.ini`.
  - **Мгновенная смена и автоперезагрузка скинов**: переключение (`‹ Theme ›`), визуальный редактор **Visual Skin Studio** в браузере и отслеживание папки `themes/` через `ReadDirectoryChangesW`.
  - **Windows 11 и ежедневные функции**: тёмные контекстные меню, EcoQoS, режим **Click-through** (`WS_EX_TRANSPARENT`), автоскрытие в полноэкранном режиме, синхронизация со светлой/тёмной темой Windows, `Lock Position`, `Opacity` (50%–100%), **адаптивный Auto-clean** (гистерезис и пауза в полноэкранных играх), глобальная клавиша (`Ctrl + Alt + R`, настраиваемая), 3-й слот **Disk / GPU % / Network (Down/Up)**, автозапуск от имени администратора без UAC через Task Scheduler COM и ручная проверка обновлений `Check for Updates...`.
- **Честная очистка памяти Windows (без драйверов ядра)**:
  - Сжимает рабочие наборы процессов (`EmptyWorkingSet`) с опциями **Skip Active Window** и списком исключений **Excluded Processes** (`exclude_processes`).
  - В режиме администратора вызывает `NtSetSystemInformation` (`SystemMemoryListInformation`): `MemoryEmptyWorkingSets` (без фильтров), `MemoryPurgeStandbyList` и `MemoryFlushModifiedList`.
  - Показывает **реальное снижение физической памяти `In-Use`** отдельно от сброса Standby/System Cache.
- **Интерактивная панель диагностики**:
  - Физическая ОЗУ, Commit Charge, **Kernel Nonpaged / Paged Pool** (с индикацией давления) и System Cache.
  - **Интерактивный Топ-4 процессов** по Active Private Working Set (`PROCESS_QUERY_LIMITED_INFORMATION`): ЛКМ — сжать группу процессов, ПКМ — **Trim Only**, **Exclude from Trim** или **End Process** (защита критических процессов Windows + подтверждение).
  - Переключатели очистки, `Always on Top`, `Auto-clean`, `Elevate`, `Copy Diagnostics` и `Exit`.

---

## Встроенные скины и скины сообщества

В поставку входит **21 стартовый скин** в папке [`themes/`](../themes/) (живой предпросмотр и **Visual Skin Studio** — на [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

| Группа | Скины |
|---|---|
| **Engine v2 Showcase (2)** | **Telemetry Pulse** (`cards` + `sparkline` + `pulse`), **RAM Only Mini** (`capsule` 1 метрика `MEM` + `sparkline` + `hex`) |
| **Светлые (4)** | **Mica Daylight** (`cards`), **Catppuccin Latte** (`cards`), **Paper Ink** (`compact`), **Alabaster Sage** (`capsule`) |
| **Классика dev/ricer (7)** | **Obsidian Glass** *(по умолчанию)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Минимализм и терминал (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure** (`compact`), **Graphite Strip** (`compact`), **Taskbar Minimal** (`compact`) |

**Хотите опубликовать свой скин?**
1. Прочитайте руководство в [`themes/README.md`](../themes/README.md).
2. Поместите `.ini`-файл в `themes/` — RamRocket автоматически перезагрузит его на лету.
3. Создайте и отправьте скин через **Visual Skin Studio** или откройте **Pull Request** с файлом `themes/<your-skin>.ini` и обновлением `themes/manifest.json`.

---

## Измеренное потребление ресурсов (Windows 10 LTSC x64)

| Метрика | RamRocket (Release x64) |
|---|---|
| Размер автономного бинарника (MinGW static UCRT) | **~725 КБ** *(включая 6-размерную иконку)* |
| Active Private Working Set / Private Commit | **~5.2 МБ / ~6.0 МБ** |
| Драйверы ядра / Фоновые службы | **0 / 0** |
| Внешние зависимости DLL | **Нет** (только системные DLL Windows + UCRT) |

*(О ложных срабатываниях SmartScreen/антивирусов на неподписанных open-source бинарниках и полном списке используемых API см. раздел **Security, Transparency & Antivirus False Positives** в [`README.md`](../README.md).)*

---

## Быстрый старт

### Вариант 1: Готовая портативная сборка
Скачайте `RamRocket-x64.zip` из раздела **Releases**, распакуйте `RamRocket.exe` вместе с папкой `themes/` и запустите `RamRocket.exe`. Настройки атомарно сохраняются в `config.ini` рядом с программой (а при запуске из папки только для чтения автоматически сохраняются в `%APPDATA%\RamRocket\config.ini`).

### Вариант 2: Сборка из исходников

**Требования:** Windows 10/11 (x64), CMake 3.20+, и **MinGW-w64 (UCRT GCC / Ninja)** или **Visual Studio 2022 (MSVC)**.

#### MinGW-w64 + Ninja (сборка, запуск тестов и автоочистка кэша)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
Передайте `-KeepCache`, чтобы сохранить промежуточную папку `build/`.

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Скопируйте папку `themes/` рядом с `build\Release\RamRocket.exe` для загрузки стартовых скинов.

---

## Поддержать автора

Если RamRocket оказался полезным и вы хотите поддержать дальнейшую разработку проекта:

- **PayPal.Me:** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **Прямой платёж PayPal:** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **Банковский перевод во Вьетнаме (Techcombank — VietQR / Napas 247):**
  - **Получатель:** `NGUYEN HOANG PHU`
  - **Номер счёта:** `1907 6665 9990 14`

<p align="left">
  <img src="donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## Участие в разработке и лицензия

Приветствуются улучшения кода и пользовательские скины — подробности в [CONTRIBUTING.md](../CONTRIBUTING.md) и [`themes/README.md`](../themes/README.md).
Распространяется по лицензии [GNU General Public License v2.0](../LICENSE) (`GPL-2.0-only`).
