<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="docs/assets/logo.png" width="64" height="64" alt="TailRemote" />
</a>

<br />

### TailRemote

**Acesso remoto de 0,5 MB via Tailscale e LAN.**

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![Licença](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](LICENSE)

</div>

TailRemote é um host nativo que transforma qualquer navegador em cliente de acesso remoto — sem instalar apps, sem relay, sem conta. HEVC por hardware até 120fps, P2P via WebRTC.

<div align="center">

## Download

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- |
| **Instalador** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Butf8%2C%3Csvg%20xmlns%3D%22http%3A%2F%2Fwww.w3.org%2F2000%2Fsvg%22%20viewBox%3D%220%200%2088%2088%22%3E%3Crect%20x%3D%220%22%20y%3D%220%22%20width%3D%2240%22%20height%3D%2240%22%20fill%3D%22white%22%2F%3E%3Crect%20x%3D%2248%22%20y%3D%220%22%20width%3D%2240%22%20height%3D%2240%22%20fill%3D%22white%22%2F%3E%3Crect%20x%3D%220%22%20y%3D%2248%22%20width%3D%2240%22%20height%3D%2240%22%20fill%3D%22white%22%2F%3E%3Crect%20x%3D%2248%22%20y%3D%2248%22%20width%3D%2240%22%20height%3D%2240%22%20fill%3D%22white%22%2F%3E%3C%2Fsvg%3E)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **Portátil** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **Tamanho** | 500 KB | 580 KB | 280 KB |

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

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **Cliente no navegador** | ✅ | Web (conta) | Web (Pro) |
| **Tamanho do host** | 0,5 MB | 100 MB+ | 20 MB |
| **Sem relay** | ✅ | ❌ | Auto-hospedado |
| **HEVC 120fps** | ✅ | ❌ | Parcial |
| **Senha + aprovação** | ✅ (fork) | Pago | ❌ |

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
AGPL-3.0 · Fork por <a href="https://github.com/iTPr0">iTPr0</a> · Original por <a href="https://lewiso.com/about">Lewis Orton</a>
</small>

</div>