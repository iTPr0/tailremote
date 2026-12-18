<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![Licencia](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<b>Español</b> ·
<a href="README.zh-CN.md">简体中文</a> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote es un software de acceso remoto de código abierto (licencia AGPL-3.0) con host nativo ultraligero, diseñado para conexiones punto a punto de baja latencia a través de Tailscale, LAN o VPN.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote: host de escritorio remoto nativo de menos de 0,5 MB para macOS, Windows y Omarchy (Arch Linux · Hyprland), transmitiendo 120fps de HEVC por hardware vía WebRTC P2P a cualquier navegador a través de Tailscale o LAN" />
</picture>
</div>

<div align="center">

## Descarga

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Instalador** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portable** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **Tamaño** | 500 KB | 580 KB | 280 KB |

</div>

## Inicio rápido

1. Instala el host en el PC que deseas controlar
2. Activa HTTPS en [Tailscale](https://login.tailscale.com/admin/dns) (o usa LAN/VPN)
3. Abre `https://<maquina>.ts.net:7443` en cualquier navegador

## Lo que este fork añade

- **Contraseña de acceso** — protege el host con `tailremote password set <contraseña>`
- **Aprobación manual** — cada conexión pide confirmación en la pantalla del PC host
- **Dispositivos de confianza** — los peers aprobados quedan permitidos
- **9 idiomas** — interfaz traducida con fallback automático

```mermaid
flowchart LR
  V["Viewer"] --> H["Host"]
  H --> P["Esperando aprobación…"]
  P --> D["Aprobar / Rechazar"]
  D -->|Sí| C["Conectado"]
  D -->|No| N["Acceso denegado"]
```

## Comparación

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **Cliente en el navegador** | ✅ | Web (cuenta) | Web (Pro) |
| **Tamaño del host** | 0,5 MB | 100 MB+ | 20 MB |
| **Sin relay** | ✅ | ❌ | Autoalojado |
| **HEVC 120fps** | ✅ | ❌ | Parcial |
| **Contraseña + aprobación** | ✅ (fork) | De pago | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <contraseña>
tailremote approval on
tailremote approval devices
tailremote wake <peer>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>Compilar desde el código fuente</summary>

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

[![Soporte](https://img.shields.io/badge/Soporte-Reportar%20un%20problema-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork por <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original por <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
