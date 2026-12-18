<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![Licence](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<b>Français</b> ·
<a href="README.es.md">Español</a> ·
<a href="README.zh-CN.md">简体中文</a> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a>
</sub>
</div>

<br/>

<div align="center">
TailRemote est un logiciel d'accès à distance open source (licence AGPL-3.0) avec un hôte natif ultra-léger, conçu pour des connexions pair-à-pair à faible latence via Tailscale, LAN ou VPN.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote : hôte de bureau à distance natif de moins de 0,5 Mo pour macOS, Windows et Omarchy (Arch Linux · Hyprland), diffusant 120 fps en HEVC matériel via WebRTC P2P vers n'importe quel navigateur via Tailscale ou LAN" />
</picture>
</div>

<div align="center">

## Téléchargement

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Installeur** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portable** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **Taille** | 500 Ko | 580 Ko | 280 Ko |

</div>

## Démarrage rapide

1. Installez l'hôte sur le PC que vous souhaitez contrôler
2. Activez HTTPS dans [Tailscale](https://login.tailscale.com/admin/dns) (ou utilisez LAN/VPN)
3. Ouvrez `https://<machine>.ts.net:7443` dans n'importe quel navigateur

## Ce que ce fork ajoute

- **Mot de passe d'accès** — protégez l'hôte avec `tailremote password set <mot de passe>`
- **Approbation manuelle** — chaque connexion demande confirmation sur l'écran du PC hôte
- **Appareils de confiance** — les pairs approuvés restent autorisés
- **9 langues** — interface traduite avec repli automatique

```mermaid
flowchart LR
  V["Viewer"] --> H["Hôte"]
  H --> P["En attente d'approbation…"]
  P --> D["Approuver / Rejeter"]
  D -->|Oui| C["Connecté"]
  D -->|Non| N["Accès refusé"]
```

## Comparaison

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **Client navigateur** | ✅ | Web (compte) | Web (Pro) |
| **Taille de l'hôte** | 0,5 Mo | 100 Mo+ | 20 Mo |
| **Sans relais** | ✅ | ❌ | Auto-hébergé |
| **HEVC 120 fps** | ✅ | ❌ | Partiel |
| **Mot de passe + approbation** | ✅ (fork) | Payant | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <mot de passe>
tailremote approval on
tailremote approval devices
tailremote wake <pair>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>Compiler depuis les sources</summary>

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

[![Support](https://img.shields.io/badge/Support-Signaler%20un%20probl%C3%A8me-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork par <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original par <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
