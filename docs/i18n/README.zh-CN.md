<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![许可证](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.es.md">Español</a> ·
<b>简体中文</b> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote 是一款开源远程访问软件（AGPL-3.0 许可），采用超轻量原生主机，专为通过 Tailscale、LAN 或 VPN 建立低延迟点对点连接而设计。
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote：体积低于 0.5 MB 的 macOS、Windows 和 Omarchy（Arch Linux · Hyprland）原生远程桌面主机，通过 P2P WebRTC 以 120fps 硬件 HEVC 传输至任何浏览器（经 Tailscale 或 LAN）" />
</picture>
</div>

<div align="center">

## 下载

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **安装程序** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **便携版** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **大小** | 500 KB | 580 KB | 280 KB |

</div>

## 快速开始

1. 在要控制的电脑上安装主机
2. 在 [Tailscale](https://login.tailscale.com/admin/dns) 中启用 HTTPS（或使用 LAN/VPN）
3. 在任意浏览器中打开 `https://<机器>.ts.net:7443`

## 本 fork 新增功能

- **访问密码** — 使用 `tailremote password set <密码>` 保护主机
- **手动批准** — 每次连接都需在主机电脑屏幕上确认
- **受信任设备** — 已批准的对等设备保持放行
- **9 种语言** — 界面已翻译，自动回退

```mermaid
flowchart LR
  V["查看器"] --> H["主机"]
  H --> P["等待批准…"]
  P --> D["批准 / 拒绝"]
  D -->|是| C["已连接"]
  D -->|否| N["访问被拒绝"]
```

## 对比

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **浏览器客户端** | ✅ | Web（账户） | Web（Pro） |
| **主机体积** | 0.5 MB | 100 MB+ | 20 MB |
| **无中继** | ✅ | ❌ | 自托管 |
| **HEVC 120fps** | ✅ | ❌ | 部分 |
| **密码 + 批准** | ✅（fork） | 付费 | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <密码>
tailremote approval on
tailremote approval devices
tailremote wake <对等设备>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>从源码编译</summary>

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

[![支持](https://img.shields.io/badge/支持-报告问题-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork by <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original by <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
