<div align="center">

<br />

<a href="https://github.com/iTPr0/tailremote">
  <img src="docs/assets/logo.png" width="96" height="96" alt="TailRemote" />
</a>

# TailRemote

### O acesso remoto mais rápido. Host nativo de 0,5 MB via Tailscale e LAN.

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?label=release&color=blue)](https://github.com/iTPr0/tailremote/releases)
[![CI](https://img.shields.io/github/actions/workflow/status/iTPr0/tailremote/ci-checks.yml?label=CI&color=green)](https://github.com/iTPr0/tailremote/actions)
[![Licença](https://img.shields.io/badge/licença-AGPL--3.0-green)](LICENSE)
[![Plataformas](https://img.shields.io/badge/plataformas-macOS%20·%20Windows%20·%20Linux-orange)](#download)
[![Fork](https://img.shields.io/badge/fork-de%20LewisOrton%2Ftailremote-purple)](https://github.com/LewisOrton/tailremote)
[![Idioma](https://img.shields.io/badge/idiomas-9%20idiomas%20·%20pt--BR-brightgreen)](#controle-de-acesso-recursos-do-fork)

<br />

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/hero-light.svg" />
  <img src="docs/assets/hero-dark.svg" width="860" alt="TailRemote transmitindo tela em até 120fps via WebRTC P2P para qualquer navegador" />
</picture>

</div>

<br />

> Todo navegador moderno já decodifica HEVC por hardware sobre WebRTC. Seus dispositivos já compartilham um túnel criptografado do WireGuard — mas softwares de acesso remoto continuam exigindo clientes Electron de 100 MB, contas na nuvem e relays de terceiros.
>
> **TailRemote é o host nativo de 0,5 MB que faltava.** Instale no macOS, Windows ou Linux, abra um link ou escaneie o QR code, e sua tela está ali — até 120fps, ponto a ponto.

<br />

## Por que este fork?

Este repositório é um **fork do [TailRemote](https://github.com/LewisOrton/tailremote)** com recursos extras de controle de acesso, mantendo 100% das funcionalidades originais:

| Recurso | Descrição |
| :--- | :--- |
| **Senha de acesso** | Proteja o host com uma senha — o viewer pede a credencial antes de conectar |
| **Aprovação manual** | Cada solicitação de acesso abre um diálogo **Aprovar / Rejeitar** na tela do PC hospedeiro |
| **Dispositivos confiáveis** | Peers aprovados ficam liberados; gerencie com `tailremote approval devices` |
| **i18n completo** | Interface traduzida servida pelo próprio host, com fallback para o idioma do sistema |

<br />

## Download

| Plataforma | Arquivo | Tamanho |
| :--- | :--- | :--- |
| **Windows** | [setup.exe](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) · [zip portátil](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | ~0,5 MB |
| **macOS** | [dmg](https://github.com/iTPr0/tailremote/releases/latest) · [zip](https://github.com/iTPr0/tailremote/releases/latest) · [tar.xz](https://github.com/iTPr0/tailremote/releases/latest) | ~0,5 MB |
| **Linux** | [Arch `.pkg.tar.zst`](https://github.com/iTPr0/tailremote/releases/latest) | ~0,3 MB |

<br />

## Início rápido

1. **Instale o host** na máquina que deseja controlar
   - **Windows:** execute o `setup.exe` (veja [windows/README.md](windows/README.md))
   - **macOS:** arraste `TailRemote.app` para `/Applications` e conceda **Gravação de Tela** e **Acessibilidade**
   - **Omarchy/Arch:** `sudo pacman -U tailremote-*.pkg.tar.zst` e `systemctl --user enable --now tailremote-host.service`
2. **Ative os certificados HTTPS** no [Console do Tailscale](https://login.tailscale.com/admin/dns) — ou use o modo **LAN / VPN**
3. **Conecte-se** abrindo `https://<sua-maquina>.ts.net:7443` em qualquer navegador — sem instalar nada no cliente

> **Permissões:** a interface web usa `tcp:7443` e a mídia WebRTC usa UDP efêmero (`udp:*`). Libere ambos no firewall para o ICE não ficar preso em `checking`.

<br />

## Controle de acesso (recursos do fork)

```sh
tailremote password set <senha>     # Exige senha para acesso remoto
tailremote password clear           # Remove a senha
tailremote approval on              # Exige aprovação manual no PC hospedeiro
tailremote approval off             # Desativa a aprovação
tailremote approval status          # Estado atual
tailremote approval devices         # Lista dispositivos aprovados
```

Com a aprovação ativa, quem tentar conectar vê **"Aguardando aprovação no computador host…"** até que a pessoa no PC hospedeiro clique em **Aprovar** ou **Rejeitar**.

### Como funciona a aprovação

```
┌─────────────┐         ┌──────────────────┐         ┌─────────────────┐
│   Viewer    │ ──────► │   PC hospedeiro  │ ──────► │  Pessoa no PC   │
│ (navegador) │         │  (TailRemote)    │         │  (diálogo Sim/  │
└─────────────┘         └──────────────────┘         │   Não/Cancelar) │
       ▲                        │                    └─────────────────┘
       │                        ▼                             │
       │              ┌──────────────────┐                     │
       └──────────────│  Aguardando...   │◄────────────────────┘
                      │  (poll a cada 3s)│   Aprovar → conecta
                      └──────────────────┘   Rejeitar → negado
```

- **Pedidos pendentes expiram em ~2 minutos**
- **Dispositivo aprovado** fica liberado por 20 segundos e entra na lista de confiáveis
- **Acesso negado** bloqueia o mesmo IP por 2 minutos
- Funciona **com ou sem senha** — a aprovação é o caminho "sem senha"; quem tem a senha entra direto

<br />

## Comparação

| | **TailRemote** | TeamViewer / AnyDesk | RustDesk | Parsec | Moonlight + Sunshine |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Visualizador no navegador** | **Sim** | Web (conta / nuvem) | Web (Pro / prévia) | Não | Não |
| **Tamanho do host** | **~0,5 MB** | ~100-200 MB+ | ~20-40 MB | ~25-70 MB | ~40-100+ MB |
| **Sem relay nem paywall** | **Sim** | Não | Auto-hospedado ou relay | Conta paga | **Sim** |
| **HEVC por hardware até 120fps** | **Sim** | Não | Parcial | **Sim** | **Sim** |
| **Tela virtual + resolução** | **Sim** | Limitado / pago | Manual | Pago | Manual |
| **Desbloqueio remoto** | **Sim** | **Sim** | **Sim** | Limitado | **Sim** |
| **Senha + aprovação manual** | **Sim** (fork) | Limitado / pago | Não | Não | Não |
| **CLI para agentes** | **Sim** | Não | Não | Não | Não |

<br />

## Por baixo dos panos

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/arch-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/arch-light.svg" />
  <img src="docs/assets/arch-dark.svg" width="860" alt="Arquitetura P2P sem relay do TailRemote" />
</picture>
<br /><br />
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/stack-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/stack-light.svg" />
  <img src="docs/assets/stack-dark.svg" width="860" alt="Stack nativo sem frameworks do TailRemote" />
</picture>
</div>

<br />

- **Motor WebRTC próprio em C puro (`TailRTC`)** — stack C11 enxuta com HEVC/H.264 por hardware, áudio Opus e controle de congestionamento
- **Hosts nativos sem frameworks** — AppKit/`Network.framework` no macOS, Win32/Direct2D no Windows, Wayland/C11 no Linux
- **Feito para desktop e toque** — cursor local, controles táteis, arrastar e soltar em 3 zonas
- **Telas virtuais e desbloqueio remoto** — VDD em 1 clique, serviço para tela de bloqueio e UAC

<br />

## CLI

```sh
tailremote start                                # Inicia o host e imprime a URL
tailremote status                               # URL, telas, sessões, dispositivos
tailremote password set <senha>                 # Senha de acesso (fork)
tailremote approval on                          # Aprovação manual (fork)
tailremote wake <peer|mac>                      # Acorda dispositivo suspenso
tailremote display add --width 1920 --height 1080 --hidpi  # Tela virtual HiDPI
tailremote stop                                 # Para o host
```

<details>
<summary><b>Compilar do código-fonte</b></summary>

<br />

```sh
# macOS (Swift 5.10+ / Xcode Command Line Tools)
./macos/install.sh

# Windows (CMake 3.24+ / Visual Studio 2022 Build Tools)
.\windows\build.ps1 -Architecture x64

# Linux (CMake + Ninja + Wayland + PipeWire)
./tailrtc/scripts/build_mbedtls_min.sh
cmake -S linux -B linux/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build
```

Veja **[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)** para detalhes.

</details>

<br />

## Documentação

- **[SKILL.md](SKILL.md)** — instruções para agentes de IA instalarem e operarem o TailRemote
- **[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)** — build, testes e arquitetura
- **[SECURITY.md](SECURITY.md)** — política de segurança e relato de vulnerabilidades
- **[windows/README.md](windows/README.md)** — detalhes do host Windows
- **Outros idiomas:** [English](README.md) · [docs/i18n/](docs/i18n/)

<br />

## Créditos

TailRemote é um projeto **open-source** (AGPL-3.0) criado por [Lewis Orton](https://lewiso.com/about). Este fork mantém a licença original e adiciona senha de acesso, aprovação de conexão e melhorias de i18n.

---

<div align="center">

<sub>
Licenciado sob <a href="LICENSE">AGPL-3.0</a> · <a href="SECURITY.md">Segurança</a> · <a href="THIRD_PARTY_LICENSES.md">Licenças de terceiros</a><br />
Fork por <a href="https://github.com/iTPr0">iTPr0</a> · Original por <a href="https://lewiso.com/about">Lewis Orton</a>
</sub>

</div>
