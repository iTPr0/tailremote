<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![Lizenz](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<b>Deutsch</b> ·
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
TailRemote ist eine Open-Source-Remotezugriffssoftware (AGPL-3.0) mit nativem Ultra-Lightweight-Host für latenzarme Peer-to-Peer-Verbindungen über Tailscale, LAN oder VPN.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote: unter 0,5 MB nativer Remote-Desktop-Host für macOS, Windows und Omarchy (Arch Linux · Hyprland), streamt 120fps Hardware-HEVC über P2P WebRTC an jeden Browser über Tailscale oder LAN" />
</picture>
</div>

<div align="center">

## Download

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Installer** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portabel** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **Größe** | 500 KB | 580 KB | 280 KB |

</div>

## Schnellstart

1. Installiere den Host auf dem PC, den du steuern möchtest
2. Aktiviere HTTPS in [Tailscale](https://login.tailscale.com/admin/dns) (oder nutze LAN/VPN)
3. Öffne `https://<machine>.ts.net:7443` in einem beliebigen Browser

## Was dieser Fork hinzufügt

- **Zugriffspasswort** — schütze den Host mit `tailremote password set <Passwort>`
- **Manuelle Freigabe** — jede Verbindung fragt auf dem Bildschirm des Host-PCs nach
- **Vertrauenswürdige Geräte** — freigegebene Peers bleiben auf der Whitelist
- **9 Sprachen** — übersetzte Oberfläche mit automatischem Fallback

```mermaid
flowchart LR
  V["Viewer"] --> H["Host"]
  H --> P["Warte auf Freigabe…"]
  P --> D["Zulassen / Ablehnen"]
  D -->|Ja| C["Verbunden"]
  D -->|Nein| N["Zugriff verweigert"]
```

## Vergleich

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **Browser-Client** | ✅ | Web (Konto) | Web (Pro) |
| **Host-Größe** | 0,5 MB | 100 MB+ | 20 MB |
| **Kein Relay** | ✅ | ❌ | Self-hosted |
| **HEVC 120fps** | ✅ | ❌ | Teilweise |
| **Passwort + Freigabe** | ✅ (Fork) | Bezahlt | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <Passwort>
tailremote approval on
tailremote approval devices
tailremote wake <peer>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>Aus dem Quellcode bauen</summary>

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

[![Support](https://img.shields.io/badge/Support-Problem%20melden-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork von <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original von <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>