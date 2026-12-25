# Contributing to RamRocket

Contributions, bug reports, and UI/internals improvements are welcome!

## Principles
RamRocket is intentionally built to stay **tiny, honest, and dependency-free**:
- **Zero kernel drivers & zero background services** — stick strictly to documented/standard Windows user-mode APIs.
- **No heavy GUI runtimes** — keep the renderer in native Win32 + GDI+ (no Electron, WebView2, or D3D bloat) so RAM usage stays around ~5 MB.
- **Honest metrics** — never inflate reported memory release numbers; clearly distinguish real physical `In-Use` reduction from Standby/System Cache eviction.
- **Clean compilation** — code must build cleanly with `-Wall -Wextra` on MinGW-w64 (GCC) and `/W4` on MSVC in C++20 mode.

## Submitting Changes
1. Fork the repository and create a feature branch (`git checkout -b feat/your-change`).
2. For custom skins, see [themes/README.md](themes/README.md) and drop your tested `.ini` file inside `themes/`.
3. Keep changes focused and test both the build (`.\build.ps1`) and runtime behavior on Windows 10/11 x64.
4. Open a Pull Request describing what changed, why it matters, and how you tested it.
5. By contributing, you agree that your contributions will be licensed under the [GNU General Public License v2.0](LICENSE) (`GPL-2.0-only`).
