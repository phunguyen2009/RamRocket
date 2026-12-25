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
![Binary Size](https://img.shields.io/badge/binary-~465%20KB-2EA44F?style=flat-square)
![Kernel Drivers](https://img.shields.io/badge/kernel%20drivers-0-brightgreen?style=flat-square)
![Skin Engine](https://img.shields.io/badge/skins-INI%20hot--reload-8A7BFF?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square)

軽量で**スキン変更・サイズ自由調整に対応したネイティブ C++20 / Win32 + GDI+** フローティングモニター（`RAM % | CPU % | DISK %`）および**誠実な Windows メモリトリマー**です。**カーネルドライバ不要**・**コミュニティ製 `.ini` スキン対応**で、デスクトップカスタマイズ愛好家向けに設計されています。

![RamRocket Themes Showcase](themes-preview.png)

> **RamRocket を作った理由**
> 重い商用「RAM ブースター」の多くは複数のカーネルフィルタドライバや常駐サービス、広告タスク（100MB 以上のコミット）を動かしつつ、Windows がすでに `Available` とみなしているスタンバイキャッシュを消しただけで「1.8 GB 解放」と誇張表示します。
>
> **RamRocket** は単体 **~465 KB のポータブル `.exe`**（プライベートメモリ約 5 MB、**カーネルドライバ 0**、**常駐サービス 0**）で動作するクリーンな Win32/GDI+ ユーティリティです。**実物理メモリの削減量を正直に表示**し、**自由なリサイズ**と**再起動不要の `.ini` スキンエンジン**を備えています。

---

## 主な特徴

- **デスクトップカスタマイズ向け設計（Rainmeter / TaskbarX / Bento 対応）**：
  - スキンごとに選べる **3 種類のオリジナルレイアウト**：`capsule`（マイクロバー付きガラスバー）、`cards`（Bento 分割タイル）、`compact`（中央揃えタスクバー向け 34px 極薄バー）。
  - **4 種類のベクターアイコン**：`spark`、`bolt`、`sweep`、`ring` を左右（`left` / `right`）どちらにも配置可能。
  - **自由なサイズ変更（`65%–200%`）**：ウィジェット上で `Ctrl + マウスホイール`（`±5%` 刻み）、展開ドロワー内の `− / 100% / +` バー（`%` クリックで `100%` にリセット）、右クリックの **Size** メニュー、または `config.ini` の `scale_pct` で任意の数値に調整可能。
  - **リアルタイムスキン切替＆ホットリロード**：ドロワー内の `‹ Theme ›` や右クリック **Skins / Themes -> Reload Skins** で再起動なしに即反映。
  - **細かな配置機能**：位置固定（`Lock Position`）、不透明度（`Opacity` 50%–100%）、画面端スナップ、画面上下での自動反転、Per-Monitor DPI Awareness V2 対応。
- **誠実な Windows メモリ解放（カーネルドライバ 0）**：
  - 通常権限のままユーザープロセスのワーキングセットを整理（`EmptyWorkingSet`）。
  - 管理者権限時は `NtSetSystemInformation`（`SystemMemoryListInformation`）による `MemoryEmptyWorkingSets`、`MemoryPurgeStandbyList`、オプションの `MemoryFlushModifiedList` を実行可能。
  - **実物理 `In-Use` 削減量**とスタンバイ／システムキャッシュ解放量を分けて表示。
- **展開可能なライブ診断ドロワー**：
  - 物理 RAM、コミットチャージ、**カーネル非ページ／ページプール**、システムキャッシュを表示。
  - ワーキングセット上位 4 プロセスを表示（展開中のみ最小権限 `PROCESS_QUERY_LIMITED_INFORMATION` で取得するため低負荷かつアンチチートにも配慮）。
  - 解放項目の個別トグル、`Always on Top`、クールダウン付き自動クリーン（`Auto-clean`）、ワンクリック昇格（`Elevate`）、終了（`Exit`）。

---

## 同梱スキン＆コミュニティ投稿

[`themes/`](../themes/) に 5 種類のオリジナルスキンを標準同梱しています：

| スキン | レイアウト | スタイル |
|---|---|---|
| **Obsidian Glass** *（既定）* | `capsule` | 深みのある黒曜石グラス＋インディゴアクセント |
| **Catppuccin Mocha** | `cards` | 温かみのあるパステル調 Bento タイル |
| **Taskbar Minimal** | `compact` | 中央揃えタスクバー向け 34px 等幅極薄バー |
| **Nord Frost** | `capsule` | 北欧 Polar Night グラス＋シアンリング |
| **Cyber Mono** | `cards` | シャープな端末風 HUD＋エメラルド配色 |

**自作スキンを公開したい場合：**
1. [`themes/README.md`](../themes/README.md) の 1 ページガイドを確認してください。
2. `.ini` ファイルを `themes/` に入れ、**Reload Skins** で実機確認します。
3. `themes/<your-skin>.ini` を追加する **Pull Request**、または **Community Skin Submission** Issue テンプレートから投稿できます。

---

## 実測フットプリント（Windows 10 LTSC x64）

| 指標 | RamRocket (Release x64) |
|---|---|
| スタンドアロン実行ファイルサイズ（MinGW 静的 UCRT） | **~465 KB** |
| アクティブプライベートワーキングセット / プライベートコミット | **~5.2 MB / ~6.0 MB** |
| カーネルドライバ / 常駐サービス | **0 / 0** |
| 外部ランタイム DLL 依存 | **なし**（Windows システム DLL＋UCRT のみ） |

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
