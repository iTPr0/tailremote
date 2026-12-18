<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![License](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<b>English</b> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.zh-CN.md">简体中文</a> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote is an open-source (AGPL-3.0) remote access software with an ultra-lightweight native host, built for low-latency peer-to-peer connections over Tailscale, LAN, or VPN.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote: under-0.5 MB native macOS, Windows, and Omarchy (Arch Linux · Hyprland) remote desktop host streaming 120fps hardware HEVC via P2P WebRTC to any browser over Tailscale or LAN" />
</picture>
</div>

<div align="center">

## Download

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Installer** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portable** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **Size** | 500 KB | 580 KB | 280 KB |

</div>

## Quick start

1. Install the host on the PC you want to control
2. Enable HTTPS in [Tailscale](https://login.tailscale.com/admin/dns) (or use LAN/VPN)
3. Open `https://<machine>.ts.net:7443` in any browser

## What this fork adds

- **Access password** — protect the host with `tailremote password set <password>`
- **Manual approval** — every connection asks for confirmation on the host PC's screen
- **Trusted devices** — approved peers stay whitelisted
- **9 languages** — translated UI with automatic fallback

```mermaid
flowchart LR
  V["Viewer"] --> H["Host"]
  H --> P["Waiting for approval…"]
  P --> D["Approve / Reject"]
  D -->|Yes| C["Connected"]
  D -->|No| N["Access denied"]
```

## Comparison

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **Browser client** | ✅ | Web (account) | Web (Pro) |
| **Host size** | 0.5 MB | 100 MB+ | 20 MB |
| **No relay** | ✅ | ❌ | Self-hosted |
| **HEVC 120fps** | ✅ | ❌ | Partial |
| **Password + approval** | ✅ (fork) | Paid | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <password>
tailremote approval on
tailremote approval devices
tailremote wake <peer>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>Build from source</summary>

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

[![Support](https://img.shields.io/badge/Support-Report%20an%20issue-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork by <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original by <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
