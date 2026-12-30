# RamRocket

<p align="center">
  <a href="../README.md">English</a> |
  <a href="README.vi.md">Tiếng Việt</a> |
  <a href="README.ru.md">Русский</a> |
  <a href="README.zh-CN.md">简体中文</a> |
  <strong>日本語</strong> |
  <a href="README.es.md">Español</a>
</p>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Platform](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D6?style=flat-square&logo=windows)
![Binary Size](https://img.shields.io/badge/binary-~725%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

軽量で**スキン変更・サイズ自由調整に対応したネイティブ C++20 / Win32 + GDI+** フローティングモニター（`RAM % | CPU % | DISK %`）および**誠実な Windows メモリトリマー**です。**カーネルドライバ不要**・**コミュニティ製 `.ini` スキン対応**で、デスクトップカスタマイズ愛好家向けに設計されています。

**[21 種類のスキンをライブ試用・ダウンロード → ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev)**

![RamRocket v1.5 Overview](showcase/01-hero-overview.png)

> **RamRocket を作った理由**
> 重い商用「RAM ブースター」の多くは複数のカーネルフィルタドライバや常駐サービス、広告タスク（100MB 以上のコミット）を動かしつつ、Windows がすでに `Available` とみなしているスタンバイキャッシュを消しただけで「1.8 GB 解放」と誇張表示します。
>
> **RamRocket** は単体 **~725 KB のポータブル `.exe`**（アクティブプライベートメモリ約 5.2 MB、**カーネルドライバ 0**、**常駐サービス 0**）で動作するクリーンな Win32/GDI+ ユーティリティです。**実物理メモリの削減量を正直に表示**し、**自由なリサイズ**、**Windows 11 最適化**、**再起動不要の `.ini` スキンエンジン**を備えています。

---

## 主な特徴

- **デスクトップカスタマイズ向け設計（Rainmeter / TaskbarX / Bento 対応）**：
  - **Skin Engine v2**：3 種類のレイアウト（`capsule`、`cards`、`compact`）、**6 種類のベクターアイコン**（`spark`、`bolt`、`sweep`、`ring`、`pulse`、`hex`）、24 サンプルのライブ **sparkline**、1〜3 指標の選択表示（`164/224/284px`）、カスタムラベル、水平／垂直グラデーション、ガラス光沢。
  - **自由なサイズ変更（`65%–200%`）**：`Ctrl + マウスホイール`（`±5%`）、`Ctrl + / - / 0`、ドロワー内 `− / 100% / +`、右クリック **Size**、または `config.ini` の `scale_pct`。
  - **リアルタイム切替＆自動ホットリロード**：ドロワー内 `‹ Theme ›`、ブラウザ版 **Visual Skin Studio**、`themes/` フォルダ監視（`ReadDirectoryChangesW`）。
  - **Windows 11＆実用コントロール**：ダークモード対応メニュー、EcoQoS、マウス透過 **Click-through**（`WS_EX_TRANSPARENT`）、フルスクリーン自動非表示、Windows ライト／ダーク同期、`Lock Position`、`Opacity`（50%–100%）、**適応型 Auto-clean**（ヒステリシス＋フルスクリーン一時停止）、グローバルホットキー（`Ctrl + Alt + R`、変更可）、第 3 指標の **Disk / GPU % / Network (Down/Up)** 切替、Task Scheduler COM による UAC なし管理者自動起動、手動 `Check for Updates...`。
- **誠実な Windows メモリ解放（カーネルドライバ 0）**：
  - 通常権限のまま `EmptyWorkingSet` でワーキングセットを整理（**Skip Active Window** および **Excluded Processes** 対応）。
  - 管理者権限時は `NtSetSystemInformation`（`SystemMemoryListInformation`）による `MemoryEmptyWorkingSets`、`MemoryPurgeStandbyList`、`MemoryFlushModifiedList` を実行可能。
  - **実物理 `In-Use` 削減量**とスタンバイ／システムキャッシュ解放量を分けて表示。
- **インタラクティブ診断ドロワー**：
  - 物理 RAM、コミットチャージ、**カーネル非ページ／ページプール**（圧力ハイライト付き）、システムキャッシュ。
  - **インタラクティブ上位 4 プロセス**（Active Private Working Set、`PROCESS_QUERY_LIMITED_INFORMATION`）：左クリックで個別トリム、右クリックで **Trim Only**、**Exclude from Trim**、**End Process**（システム重要プロセス保護＋確認ダイアログ）。
  - 解放トグル、`Always on Top`、`Auto-clean`、`Elevate`、`Copy Diagnostics`、`Exit`。

---

## 同梱スキン＆コミュニティ投稿

[`themes/`](../themes/) に **21 種類の厳選スキン**を同梱しています（[ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev) でライブプレビューおよび **Visual Skin Studio** が利用可能）：

| グループ | スキン |
|---|---|
| **Engine v2 Showcase (2)** | **Telemetry Pulse**（`cards` + `sparkline` + `pulse`）、**RAM Only Mini**（`capsule` 1 指標 `MEM` + `sparkline` + `hex`） |
| **ライト＆ペーパー (4)** | **Mica Daylight**、**Catppuccin Latte**、**Paper Ink**、**Alabaster Sage** |
| **定番 dev/ricer (7)** | **Obsidian Glass** *（既定）*、**Tokyo Night**、**Catppuccin Mocha**、**Nord Frost**、**Gruvbox Warm**、**Kanagawa Wave**、**Everforest Dark** |
| **ミニマル＆端末 (8)** | **Dracula Soft**、**Rosé Pine**、**Espresso Brass**、**Amber CRT**、**Cyber Mono**、**OLED Pure**、**Graphite Strip**、**Taskbar Minimal** |

**自作スキンを公開したい場合：**
1. [`themes/README.md`](../themes/README.md) の 1 ページガイドを確認してください。
2. `.ini` ファイルを `themes/` に入れると自動でホットリロードされます。
3. **Visual Skin Studio** または `themes/<your-skin>.ini` と `themes/manifest.json` を更新する **Pull Request** で投稿できます。

---

## 実測フットプリント（Windows 10 LTSC x64）

| 指標 | RamRocket (Release x64) |
|---|---|
| スタンドアロン実行ファイルサイズ（MinGW 静的 UCRT） | **~725 KB** *（6 サイズのアイコン含む）* |
| アクティブプライベートワーキングセット / プライベートコミット | **~5.2 MB / ~6.0 MB** |
| カーネルドライバ / 常駐サービス | **0 / 0** |
| 外部ランタイム DLL 依存 | **なし**（Windows システム DLL＋UCRT のみ） |

*（未署名オープンソース実行ファイルに対する SmartScreen／ウイルス対策誤検知の説明と使用 API 一覧は [`README.md`](../README.md) の **Security, Transparency & Antivirus False Positives** をご覧ください。）*

---

## クイックスタート

### 方法 1：ビルド済みポータブル版を使う
**Releases** から `RamRocket-x64.zip` をダウンロードし、`RamRocket.exe` と `themes/` フォルダを同じ場所へ展開して実行します。設定は実行ファイル横の `config.ini` にアトミック保存されます（読み取り専用フォルダの場合は自動で `%APPDATA%\RamRocket\config.ini` へフォールバックします）。

### 方法 2：ソースからビルド

**必要環境：** Windows 10/11 (x64)、CMake 3.20 以上、**MinGW-w64 (UCRT GCC / Ninja)** または **Visual Studio 2022 (MSVC)**。

#### MinGW-w64 + Ninja（ビルド・単体テスト実行・キャッシュ自動削除）
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```
`-KeepCache` を指定すると中間ディレクトリ `build/` を残せます。

#### Visual Studio / MSVC
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
全スキンを読み込むには `themes/` を `build\Release\RamRocket.exe` の横にコピーしてください。

---

## 作者を支援する

RamRocket が役に立った場合、今後の開発を応援していただけると嬉しいです：

- **PayPal.Me：** [`paypal.me/matthewnguyen286`](https://paypal.me/matthewnguyen286)
- **PayPal 直接支援ページ：** [`paypal.com/ncp/payment/JMGYLUHQEXN4G`](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

  [![Donate via PayPal.Me](https://img.shields.io/badge/PayPal.Me-matthewnguyen286-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://paypal.me/matthewnguyen286) [![PayPal Direct Donate](https://img.shields.io/badge/PayPal-Direct%20Donate-0070BA?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/ncp/payment/JMGYLUHQEXN4G)

- **ベトナム銀行振込（Techcombank — VietQR / Napas 247）：**
  - **口座名義：** `NGUYEN HOANG PHU`
  - **口座番号：** `1907 6665 9990 14`

<p align="left">
  <img src="donate-techcombank-qr.png" width="240" alt="Techcombank VietQR - NGUYEN HOANG PHU">
</p>

---

## コントリビュート＆ライセンス

機能改善やコミュニティスキンの投稿を歓迎します — [CONTRIBUTING.md](../CONTRIBUTING.md) と [`themes/README.md`](../themes/README.md) をご覧ください。
本プロジェクトは [GNU General Public License v2.0](../LICENSE)（`GPL-2.0-only`）の下で公開されています。
