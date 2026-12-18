<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![ライセンス](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.zh-CN.md">简体中文</a> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<b>日本語</b> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote は、超軽量なネイティブホストを備えたオープンソース（AGPL-3.0）のリモートアクセスソフトウェアです。Tailscale、LAN、VPN 経由で低遅延の P2P 接続を実現します。
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote：0.5MB 未満の macOS、Windows、Omarchy（Arch Linux · Hyprland）向けネイティブリモートデスクトップホスト。P2P WebRTC 経由で 120fps ハードウェア HEVC を Tailscale または LAN 上の任意のブラウザへストリーミング" />
</picture>
</div>

<div align="center">

## ダウンロード

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **インストーラー** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **ポータブル** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **サイズ** | 500 KB | 580 KB | 280 KB |

</div>

## クイックスタート

1. 制御したい PC にホストをインストール
2. [Tailscale](https://login.tailscale.com/admin/dns) で HTTPS を有効化（または LAN/VPN を使用）
3. 任意のブラウザで `https://<machine>.ts.net:7443` を開く

## このフォークで追加された機能

- **アクセスパスワード** — `tailremote password set <パスワード>` でホストを保護
- **手動承認** — 接続ごとにホスト PC の画面で確認を要求
- **信頼済みデバイス** — 承認済みのピアは許可リストに残る
- **9 言語対応** — 自動フォールバック付きの翻訳 UI

```mermaid
flowchart LR
  V["ビューア"] --> H["ホスト"]
  H --> P["承認待ち…"]
  P --> D["承認 / 拒否"]
  D -->|はい| C["接続済み"]
  D -->|いいえ| N["アクセス拒否"]
```

## 比較

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **ブラウザクライアント** | ✅ | Web（アカウント） | Web（Pro） |
| **ホストサイズ** | 0.5 MB | 100 MB+ | 20 MB |
| **リレーなし** | ✅ | ❌ | セルフホスト |
| **HEVC 120fps** | ✅ | ❌ | 一部 |
| **パスワード + 承認** | ✅（フォーク） | 有料 | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <パスワード>
tailremote approval on
tailremote approval devices
tailremote wake <ピア>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>ソースからビルド</summary>

```sh
# macOS
./macos/install.sh

# Windows
.\windows\build.ps1 -Architecture x64

# Linux
./tailrtc/scripts/build_mbedtls_min.sh
cmake -S linux -B linux/build -G Ninja
cmake --build linux/build
```

</details>

<div align="center">

[![サポート](https://img.shields.io/badge/サポート-問題を報告-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork by <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original by <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
