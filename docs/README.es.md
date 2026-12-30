# RamRocket

<p align="center">
  <a href="../README.md">English</a> |
  <a href="README.vi.md">Tiếng Việt</a> |
  <a href="README.ru.md">Русский</a> |
  <a href="README.zh-CN.md">简体中文</a> |
  <a href="README.ja.md">日本語</a> |
  <strong>Español</strong>
</p>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~725%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

Un monitor de escritorio flotante ligero, **personalizable y redimensionable a gusto**, escrito en **C++20 nativo / Win32 + GDI+** (`RAM % | CPU % | DISK %`), junto con un **limpiador de memoria honesto para Windows** — creado para entusiastas de la personalización y sistemas que quieren un HUD limpio, **sin controladores de kernel** y con **temas `.ini` de la comunidad**.

**[Descarga interactiva y vista previa de 21 temas → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](showcase/01-hero-overview.png)

> **Por qué existe RamRocket**
> Muchos «optimizadores de RAM» comerciales instalan múltiples controladores de filtro de kernel, servicios en segundo plano y tareas publicitarias (~100+ MB de memoria comprometida), mientras muestran avisos inflados de «1.8 GB liberados» solo por vaciar la caché Standby que Windows ya consideraba `Available`.
>
> **RamRocket** es una utilidad nativa Win32/GDI+ en un único **`.exe` portátil de ~725 KB** (~5.2 MB de RAM privada activa, **0 controladores de kernel**, **0 servicios en segundo plano**) con **telemetría honesta de memoria**, **escalado libre en tiempo real**, **optimizaciones para Windows 11** y un **motor de temas `.ini` con recarga en caliente**.

---

## Características destacadas

- **Diseñado para personalizar el escritorio (Rainmeter / TaskbarX / Bento)**:
  - **Skin Engine v2**: 3 diseños (`capsule`, `cards`, `compact`), **6 iconos vectoriales** (`spark`, `bolt`, `sweep`, `ring`, `pulse`, `hex`), gráficas **sparkline** de 24 muestras, selección de 1–3 métricas (`164/224/284px`), etiquetas personalizadas, degradados horizontales/verticales y brillo de cristal.
  - **Tamaño personalizable en vivo (`65%–200%`)**: `Ctrl + rueda del ratón` (`±5%`), `Ctrl + / - / 0`, barra `− / 100% / +` en el panel, menú **Size** o `scale_pct` en `config.ini`.
  - **Cambio y recarga automática**: alterna con `‹ Theme ›`, diseña en **Visual Skin Studio** en el navegador o edita archivos `.ini` en `themes/` (`ReadDirectoryChangesW`).
  - **Windows 11 y controles diarios**: menús oscuros nativos, EcoQoS, modo **Click-through** (`WS_EX_TRANSPARENT`), ocultación en pantalla completa, sincronización con tema Claro/Oscuro de Windows, `Lock Position`, `Opacity` (50%–100%), **Auto-clean adaptativo** (histéresis y pausa en juegos a pantalla completa), atajo global configurable (`Ctrl + Alt + R`), 3.ª métrica intercambiable (**Disk / GPU % / Network Down/Up**), inicio elevado sin UAC mediante Task Scheduler COM y comprobación manual `Check for Updates...`.
- **Limpiador de memoria honesto para Windows (cero controladores de kernel)**:
  - Recorta los conjuntos de trabajo de procesos de usuario accesibles (`EmptyWorkingSet`) con **Skip Active Window** y lista de exclusiones **Excluded Processes** (`exclude_processes`).
  - Con elevación opcional a Administrador, usa `NtSetSystemInformation` (`SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList` y `MemoryFlushModifiedList`.
  - Informa la **reducción real de memoria física `In-Use`** por separado del vaciado de Standby/Caché del sistema.
- **Panel desplegable interactivo de diagnóstico**:
  - RAM física, Commit Charge, **Kernel Nonpaged / Paged Pool** (con alertas de presión) y System Cache.
  - **Top 4 procesos interactivos** por Active Private Working Set (`PROCESS_QUERY_LIMITED_INFORMATION`): clic izquierdo para recortar ese grupo, clic derecho para **Trim Only**, **Exclude from Trim** o **End Process** (procesos críticos protegidos + confirmación).
  - Interruptores de limpieza, `Always on Top`, `Auto-clean`, `Elevate`, `Copy Diagnostics` y `Exit`.

---

## Temas incluidos y envíos de la comunidad

RamRocket incluye **21 temas iniciales** en [`themes/`](../themes/) (vista previa y **Visual Skin Studio** en [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)):

| Grupo | Temas |
|---|---|
| **Engine v2 Showcase (2)** | **Telemetry Pulse** (`cards` + `sparkline` + `pulse`), **RAM Only Mini** (`capsule` 1 métrica `MEM` + `sparkline` + `hex`) |
| **Claros y papel (4)** | **Mica Daylight**, **Catppuccin Latte**, **Paper Ink**, **Alabaster Sage** |
| **Clásicos dev/ricer (7)** | **Obsidian Glass** *(predeterminado)*, **Tokyo Night**, **Catppuccin Mocha**, **Nord Frost**, **Gruvbox Warm**, **Kanagawa Wave**, **Everforest Dark** |
| **Minimalistas y terminal (8)** | **Dracula Soft**, **Rosé Pine**, **Espresso Brass**, **Amber CRT**, **Cyber Mono**, **OLED Pure**, **Graphite Strip**, **Taskbar Minimal** |

**¿Quieres publicar tu propio tema?**
1. Lee la guía en [`themes/README.md`](../themes/README.md).
2. Coloca tu archivo `.ini` en `themes/` — RamRocket lo recarga en vivo automáticamente.
3. Envíalo mediante **Visual Skin Studio** o abre un **Pull Request** añadiendo `themes/<tu-tema>.ini` y actualizando `themes/manifest.json`.

---

## Consumo medido (Windows 10 LTSC x64)

| Métrica | RamRocket (Release x64) |
|---|---|
| Tamaño del binario autónomo (MinGW static UCRT) | **~725 KB** *(incluye icono de 6 tamaños)* |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Controladores de kernel / Servicios en segundo plano | **0 / 0** |
| Dependencias DLL externas | **Ninguna** (solo DLL del sistema de Windows + UCRT) |

*(Para avisos de SmartScreen/antivirus en binarios open-source sin firma digital y la lista completa de APIs utilizadas, consulta **Security, Transparency & Antivirus False Positives** en [`README.md`](../README.md).)*

---

## Inicio rápido

### Opción 1: Descargar el paquete portátil precompilado
Descarga `RamRocket-x64.zip` desde **Releases**, extrae `RamRocket.exe` junto con la carpeta `themes/` y ejecuta `RamRocket.exe`. La configuración se guarda de forma atómica en `config.ini` junto al ejecutable, con respaldo automático en `%APPDATA%\RamRocket\config.ini` si está en una carpeta de solo lectura.

### Opción 2: Compilar desde el código fuente

**Requisitos:** Windows 10/11 (x64), CMake 3.20+ y **MinGW-w64 (UCRT GCC / Ninja)** o **Visual Studio 2022 (MSVC)**.

#### MinGW-w64 + Ninja (compila, ejecuta pruebas unitarias y limpia la caché)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
Usa `-KeepCache` para conservar el directorio intermedio `build/`.

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Copia `themes/` junto a `build\Release\RamRocket.exe` para cargar los temas incluidos.

---

## Apoyar al autor

Si RamRocket te resulta útil y quieres apoyar su desarrollo continuo, cualquier donación es muy agradecida:

- **PayPal.Me:** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **Pago directo de PayPal:** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **Transferencia bancaria en Vietnam (Techcombank — VietQR / Napas 247):**
  - **Titular:** `NGUYEN HOANG PHU`
  - **Número de cuenta:** `1907 6665 9990 14`

<p align="left">
  <img src="donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## Contribuciones y licencia

Las contribuciones de código y temas de la comunidad son bienvenidas — consulta [CONTRIBUTING.md](../CONTRIBUTING.md) y [`themes/README.md`](../themes/README.md).
Publicado bajo la licencia [GNU General Public License v2.0](../LICENSE) (`GPL-2.0-only`).
