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
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

Un monitor de escritorio flotante ligero, **personalizable y redimensionable a gusto**, escrito en **C++20 nativo / Win32 + GDI+** (`RAM % | CPU % | DISK %`), junto con un **limpiador de memoria honesto para Windows** — creado para entusiastas de la personalización y sistemas que quieren un HUD limpio, **sin controladores de kernel** y con **temas `.ini` de la comunidad**.

![RamRocket Themes Showcase](themes-preview.png)

> **Por qué existe RamRocket**
> Muchos «optimizadores de RAM» comerciales instalan múltiples controladores de filtro de kernel, servicios en segundo plano y tareas publicitarias (~100+ MB de memoria comprometida), mientras muestran avisos inflados de «1.8 GB liberados» solo por vaciar la caché Standby que Windows ya consideraba `Available`.
>
> **RamRocket** es una utilidad nativa Win32/GDI+ en un único **`.exe` portátil de ~465 KB** (~5 MB de RAM privada activa, **0 controladores de kernel**, **0 servicios en segundo plano**) con **telemetría honesta de memoria**, **escalado libre en tiempo real** y un **motor de temas `.ini` con recarga en caliente**.

---

## Características destacadas

- **Diseñado para personalizar el escritorio (Rainmeter / TaskbarX / Bento)**:
  - **3 diseños originales** configurables por tema: `capsule` (barra de cristal flotante con microbarras), `cards` (tarjetas Bento separadas) y `compact` (tira ultrafina de 34px ideal para barras de tareas centradas).
  - **4 iconos vectoriales de limpieza**: `spark`, `bolt`, `sweep`, `ring`, ubicables a la izquierda (`left`) o a la derecha (`right`).
  - **Tamaño personalizable en vivo (`65%–200%`)**: ajusta el tamaño con `Ctrl + rueda del ratón` sobre el widget (`±5%`), con la barra `− / 100% / +` dentro del panel desplegable (clic en `%` para volver a `100%`), desde el menú contextual **Size**, o con cualquier valor entero `scale_pct` en `config.ini`.
  - **Cambio y recarga de temas sin reiniciar**: alterna temas con `‹ Theme ›` en el panel o mediante clic derecho **Skins / Themes -> Reload Skins**.
  - **Controles de escritorio**: `Lock Position`, opacidad (`Opacity` 50%–100%), ajuste magnético a bordes, volteo automático arriba/abajo y Per-Monitor DPI Awareness V2.
- **Limpiador de memoria honesto para Windows (cero controladores de kernel)**:
  - Recorta los conjuntos de trabajo de procesos de usuario accesibles (`EmptyWorkingSet`) sin permisos elevados.
  - Con elevación opcional a Administrador, usa `NtSetSystemInformation` (`SystemMemoryListInformation`): `MemoryEmptyWorkingSets`, `MemoryPurgeStandbyList` y opcionalmente `MemoryFlushModifiedList`.
  - Informa la **reducción real de memoria física `In-Use`** por separado del vaciado de Standby/Caché del sistema.
- **Panel desplegable de diagnóstico en vivo**:
  - RAM física, Commit Charge, **Kernel Nonpaged / Paged Pool** y System Cache.
  - Top 4 procesos por Working Set (consultados solo cuando el panel está abierto y únicamente con `PROCESS_QUERY_LIMITED_INFORMATION`, de bajo consumo y compatible con sistemas antitrampas).
  - Interruptores individuales de limpieza, `Always on Top`, `Auto-clean` por umbral con tiempo de espera, botón `Elevate` en un clic y `Exit`.

---

## Temas incluidos y envíos de la comunidad

RamRocket incluye 5 temas iniciales en [`themes/`](../themes/):

| Tema | Diseño | Estilo |
|---|---|---|
| **Obsidian Glass** *(predeterminado)* | `capsule` | Cristal obsidiana translúcido + acentos índigo |
| **Catppuccin Mocha** | `cards` | Tarjetas Bento en tonos pastel cálidos |
| **Taskbar Minimal** | `compact` | Barra monoespaciada ultrafina de 34px para barra de tareas |
| **Nord Frost** | `capsule` | Cristal nórdico Polar Night + anillo cian ártico |
| **Cyber Mono** | `cards` | HUD terminal afilado + telemetría verde esmeralda |

**¿Quieres publicar tu propio tema?**
1. Lee la guía breve en [`themes/README.md`](../themes/README.md).
2. Coloca tu archivo `.ini` en `themes/` y pruébalo en vivo con **Reload Skins**.
3. Abre un **Pull Request** agregando `themes/<tu-tema>.ini` o envíalo mediante la plantilla de Issue **Community Skin Submission**.

---

## Consumo medido (Windows 10 LTSC x64)

| Métrica | RamRocket (Release x64) |
|---|---|
| Tamaño del binario autónomo (MinGW static UCRT) | **~465 KB** |
| Active Private Working Set / Private Commit | **~5.2 MB / ~6.0 MB** |
| Controladores de kernel / Servicios en segundo plano | **0 / 0** |
| Dependencias DLL externas | **Ninguna** (solo DLL del sistema de Windows + UCRT) |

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
