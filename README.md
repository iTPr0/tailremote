<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![Licença](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](LICENSE)

</div>

<div align="center">
O TailRemote é um software de acesso remoto de código aberto (licença AGPL-3.0) com host nativo ultraleve, feito para conexões ponto a ponto de baixa latência via Tailscale, LAN ou VPN.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/hero-light.svg" />
  <img src="docs/assets/hero-dark.svg" width="900" alt="TailRemote: under-0.5 MB native macOS, Windows, and Omarchy (Arch Linux · Hyprland) remote desktop host streaming 120fps hardware HEVC via P2P WebRTC to any browser over Tailscale or LAN" />
</picture>
</div>

<div align="center">

## Download

|                | Windows                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        | macOS                                                                                                                                                                                 | Linux                                                                                                                                                                                          |
| :------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | :--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Instalador** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portátil**   | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip)                                                                                              | —                                                                                                                                                                                              |
| **Tamanho**    | 500 KB                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         | 580 KB                                                                                                                                                                                | 280 KB                                                                                                                                                                                         |

</div>

## Início rápido

1. Instale o host no PC que deseja controlar
2. Ative HTTPS no [Tailscale](https://login.tailscale.com/admin/dns) (ou use LAN/VPN)
3. Abra `https://<maquina>.ts.net:7443` em qualquer navegador

## O que este fork adiciona

- **Senha de acesso** — proteja o host com `tailremote password set <senha>`
- **Aprovação manual** — cada conexão pede confirmação na tela do PC hospedeiro
- **Dispositivos confiáveis** — peers aprovados ficam liberados
- **9 idiomas** — interface traduzida com fallback automático

```mermaid
flowchart LR
  V["Viewer"] --> H["Host"]
  H --> P["Aguardando aprovação…"]
  P --> D["Aprovar / Rejeitar"]
  D -->|Sim| C["Conectado"]
  D -->|Não| N["Acesso negado"]
```

## Comparação

|                          | TailRemote | TeamViewer  | RustDesk       |
| :----------------------- | :--------- | :---------- | :------------- |
| **Cliente no navegador** | ✅         | Web (conta) | Web (Pro)      |
| **Tamanho do host**      | 0,5 MB     | 100 MB+     | 20 MB          |
| **Sem relay**            | ✅         | ❌          | Auto-hospedado |
| **HEVC 120fps**          | ✅         | ❌          | Parcial        |
| **Senha + aprovação**    | ✅ (fork)  | Pago        | ❌             |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <senha>
tailremote approval on
tailremote approval devices
tailremote wake <peer>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>Compilar do código-fonte</summary>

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

### Suporte

[Reportar problema](https://github.com/iTPr0/tailremote/issues)

<div align="center">

<small>
AGPL-3.0 · Fork por <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original por <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
