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
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

Лёгкий, **настраиваемый и свободно масштабируемый нативный виджет на C++20 / Win32 + GDI+** для мониторинга (`RAM % | CPU % | DISK %`) и **честной очистки памяти Windows** — создан для любителей кастомизации рабочего стола и системных энтузиастов, которым нужен чистый HUD **без драйверов ядра** и с **поддержкой пользовательских `.ini`-скинов**.

![RamRocket Themes Showcase](themes-preview.png)

> **Зачем нужен RamRocket**
> Тяжёлые коммерческие «ускорители ОЗУ» часто устанавливают драйверы фильтров ядра, фоновые службы и рекламные задачи (~100+ МБ commit), при этом рисуя завышенные отчёты «освобождено 1.8 ГБ» за счёт очистки Standby Cache, который Windows уже считала доступной памятью (`Available`).
>
> **RamRocket** — это чистая утилита на Win32/GDI+ в одном **портативном `.exe` размером ~465 КБ** (~5 МБ активной приватной памяти, **0 драйверов ядра**, **0 фоновых служб**) с **честной телеметрией освобождения памяти**, **плавным изменением размера** и **движком `.ini`-скинов с горячей перезагрузкой**.

---

## Основные возможности

- **Создан для кастомизации рабочего стола (Rainmeter / TaskbarX / Bento)**:
  - **3 оригинальных макета**, задаваемых в скине: `capsule` (парящая стеклянная панель с микро-индикаторами), `cards` (раздельные плитки в стиле Bento) и `compact` (ультратонкая полоса 34px для центрированной панели задач).
  - **4 векторных значка очистки**: `spark`, `bolt`, `sweep`, `ring` — с размещением слева (`left`) или справа (`right`).
  - **Произвольный размер виджета (`65%–200%`)**: меняйте масштаб на лету с помощью `Ctrl + колесо мыши` над виджетом (`±5%`), панели `− / 100% / +` внутри раскрывающейся шторки (клик по `%` сбрасывает на `100%`), подменю ПКМ **Size** или точного значения `scale_pct` в `config.ini`.
  - **Мгновенная смена и перезагрузка скинов**: переключение (`‹ Theme ›`) прямо в панели или ПКМ **Skins / Themes -> Reload Skins** без перезапуска.
  - **Удобный контроль окна**: `Lock Position`, прозрачность `Opacity` (50%–100%), прилипание к краям экрана, авто-переворот панели вверх/вниз и Per-Monitor DPI Awareness V2.
- **Честная очистка памяти Windows (без драйверов ядра)**:
  - Сжимает рабочие наборы доступных пользовательских процессов (`EmptyWorkingSet`) сразу без прав администратора.
  - По желанию в режиме администратора вызывает `NtSetSystemInformation` (`SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList` и опционально `MemoryFlushModifiedList`.
  - Показывает **реальное снижение занятой физической памяти (`In-Use`)** отдельно от сброса Standby/System Cache.
- **Раскрывающаяся панель диагностики**:
  - Физическая ОЗУ, Commit Charge, **Kernel Nonpaged / Paged Pool** и System Cache.
  - Топ-4 процесса по Working Set (опрашиваются только при раскрытой панели через `PROCESS_QUERY_LIMITED_INFORMATION` — минимальная нагрузка и дружелюбность к античитам).
  - Переключатели режимов очистки, `Always on Top`, `Auto-clean` по порогу с задержкой, перезапуск с правами администратора (`Elevate`) и `Exit`.

---

## Встроенные скины и скины сообщества

В поставку входят 5 стартовых скинов в папке [`themes/`](../themes/):

| Скин | Макет | Стиль |
|---|---|---|
| **Obsidian Glass** *(по умолчанию)* | `capsule` | Тёмное полупрозрачное обсидиановое стекло + акценты индиго |
| **Catppuccin Mocha** | `cards` | Тёплые пастельные плитки Bento |
| **Taskbar Minimal** | `compact` | Ультратонкая моноширинная полоса 34px для панели задач |
| **Nord Frost** | `capsule` | Северное стекло Polar Night + арктический бирюзовый индикатор |
| **Cyber Mono** | `cards` | Чёткий терминальный HUD + неоновый изумрудный акцент |

**Хотите опубликовать свой скин?**
1. Прочитайте краткое руководство в [`themes/README.md`](../themes/README.md).
2. Поместите ваш `.ini`-файл в `themes/` и проверьте его через **Reload Skins**.
3. Откройте **Pull Request** с файлом `themes/<your-skin>.ini` или отправьте его через шаблон Issue **Community Skin Submission**!

---

## Измеренное потребление ресурсов (Windows 10 LTSC x64)

| Метрика | RamRocket (Release x64) |
|---|---|
| Размер автономного бинарника (MinGW static UCRT) | **~465 КБ** |
| Active Private Working Set / Private Commit | **~5.2 МБ / ~6.0 МБ** |
| Драйверы ядра / Фоновые службы | **0 / 0** |
| Внешние зависимости DLL | **Нет** (только системные DLL Windows + UCRT) |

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
