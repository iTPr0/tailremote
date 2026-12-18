<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![授權條款](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.zh-CN.md">简体中文</a> ·
<b>繁體中文</b> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote 是一款開源遠端存取軟體（AGPL-3.0 授權），採用超輕量原生主機，專為透過 Tailscale、LAN 或 VPN 建立低延遲點對點連線而設計。
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote：體積低於 0.5 MB 的 macOS、Windows 和 Omarchy（Arch Linux · Hyprland）原生遠端桌面主機，透過 P2P WebRTC 以 120fps 硬體 HEVC 傳輸至任何瀏覽器（經 Tailscale 或 LAN）" />
</picture>
</div>

<div align="center">

## 下載

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **安裝程式** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **免安裝版** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **大小** | 500 KB | 580 KB | 280 KB |

</div>

## 快速開始

1. 在要控制的電腦上安裝主機
2. 在 [Tailscale](https://login.tailscale.com/admin/dns) 中啟用 HTTPS（或使用 LAN/VPN）
3. 在任意瀏覽器中開啟 `https://<機器>.ts.net:7443`

## 本 fork 新增功能

- **存取密碼** — 使用 `tailremote password set <密碼>` 保護主機
- **手動核准** — 每次連線都需在主機電腦畫面上確認
- **受信任裝置** — 已核准的對等裝置保持放行
- **9 種語言** — 介面已翻譯，自動回退

```mermaid
flowchart LR
  V["檢視器"] --> H["主機"]
  H --> P["等待核准…"]
  P --> D["核准 / 拒絕"]
  D -->|是| C["已連線"]
  D -->|否| N["存取被拒絕"]
```

## 比較

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **瀏覽器用戶端** | ✅ | Web（帳戶） | Web（Pro） |
| **主機體積** | 0.5 MB | 100 MB+ | 20 MB |
| **無中繼** | ✅ | ❌ | 自架 |
| **HEVC 120fps** | ✅ | ❌ | 部分 |
| **密碼 + 核准** | ✅（fork） | 付費 | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <密碼>
tailremote approval on
tailremote approval devices
tailremote wake <對等裝置>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>從原始碼編譯</summary>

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

[![支援](https://img.shields.io/badge/支援-回報問題-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork by <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original by <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
