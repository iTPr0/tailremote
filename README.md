<div align="center">

<br />

<img src="docs/assets/logo.png" width="88" height="88" alt="TailRemote" />

# TailRemote

**O acesso remoto mais rápido. Host nativo de 0,5 MB (macOS · Windows · Omarchy) via Tailscale e LAN.**

**[Site](https://tailremote.com)** &nbsp;·&nbsp; **[Docs](https://tailremote.com/docs)** &nbsp;·&nbsp; **[SKILL.md](SKILL.md)**

<sub>
<a href="docs/i18n/README.pt.md">Português</a> ·
<a href="README.md">English</a>
</sub>

<br /><br />

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/hero-light.svg" />
  <img src="docs/assets/hero-dark.svg" width="900" alt="TailRemote: host nativo de menos de 0,5 MB para macOS, Windows e Omarchy (Arch Linux · Hyprland) transmitindo HEVC por hardware a 120fps via WebRTC P2P para qualquer navegador" />
</picture>

</div>

<br />

> Todo navegador moderno já decodifica HEVC por hardware sobre WebRTC. Seus dispositivos já compartilham um túnel criptografado do WireGuard. Ainda assim, softwares de acesso remoto continuam exigindo clientes Electron de 100 MB, contas na nuvem e servidores de relay de terceiros.
>
> **TailRemote é o host nativo de 0,5 MB que faltava.** Instale no macOS, Windows ou Omarchy (Arch Linux · Hyprland), abra um link ou escaneie o QR code em qualquer computador, iPad ou celular, e sua tela está ali - até 120fps, ponto a ponto.

<br />

> **Este é um fork** ([iTPr0/tailremote](https://github.com/iTPr0/tailremote)) do [TailRemote original](https://github.com/LewisOrton/tailremote) com recursos adicionais de segurança:
>
> - **Senha de acesso** opcional para conexões remotas (`tailremote password set/clear`)
> - **Aprovação manual de conexão** — o PC hospedeiro exibe um diálogo Sim/Não para cada solicitação de acesso (`tailremote approval on`)
> - **Interface 100% traduzida** servida pelo próprio host, com fallback para o idioma do sistema

## Início rápido

| Plataforma | Requisitos | Download direto |
| :--- | :--- | :--- |
| **macOS** | macOS 13.0+ (Apple Silicon) | [Releases](https://github.com/iTPr0/tailremote/releases) (em breve) |
| **Windows** | Windows 10 / 11 (x64) | [TailRemote-windows-x64-setup.exe](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) · [Portátil .zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) |
| **Omarchy** | Arch Linux · Hyprland (x86_64) | [Arch `.pkg.tar.zst`](https://github.com/iTPr0/tailremote/releases/latest) · `pacman -U tailremote-*.pkg.tar.zst` |

1. **Instale o host** na máquina que deseja controlar - no macOS, arraste **TailRemote.app** para `/Applications` e conceda **Gravação de Tela** e **Acessibilidade**; no Windows, execute o instalador de arquivo único (veja [windows/README.md](windows/README.md)); no Omarchy (Arch Linux · Hyprland), instale o pacote `.pkg.tar.zst` com `sudo pacman -U tailremote-*.pkg.tar.zst` e ative o serviço de usuário com `systemctl --user enable --now tailremote-host.service`.
2. **Ative os certificados HTTPS** (*HTTPS Certificates*) no [Console do Tailscale](https://login.tailscale.com/admin/dns) - ou alterne o TailRemote para o modo **LAN / VPN** para redes locais, Headscale, NetBird, ZeroTier ou WireGuard próprio.
3. **Conecte-se** abrindo `https://<your-machine>.ts.net:7443` em qualquer navegador ou escaneando o QR code no TailRemote - sem instalar visualizador TailRemote (no modo Tailscale, o dispositivo precisa estar na tailnet; no modo LAN / VPN, abra diretamente).

> **Permissões Tailscale / firewalls restritivos:** a interface web usa `tcp:7443`, enquanto a mídia WebRTC usa UDP efêmero ponto a ponto (`udp:*`). Libere ambos do cliente para o host para que o ICE não fique preso em `checking`.

<br />

## Acesso remoto com aprovação (destaques do fork)

```sh
tailremote password set <senha>     # Exige senha para acessar remotamente
tailremote password clear           # Remove a senha
tailremote approval on              # Exige aprovação manual (diálogo Sim/Não no PC hospedeiro)
tailremote approval off             # Desativa a aprovação
tailremote approval status          # Mostra se a aprovação está ativa
tailremote approval devices         # Lista dispositivos já aprovados
```

Quando a aprovação está ativa, quem tentar conectar pelo link `https://...ts.net:7443` vê **"Aguardando aprovação no computador host…"** até que a pessoa no PC hospedeiro clique em **Aprovar** ou **Rejeitar** no diálogo que aparece na tela.

## Comparação

| | **TailRemote** | TeamViewer / AnyDesk | RustDesk | Parsec | Moonlight + Sunshine |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Visualizador no navegador (sem app)** | **Sim (qualquer navegador)** | Web (conta / nuvem) | Web (Pro / prévia) | Não | Não |
| **Tamanho do pacote host** | **0,52 MB** macOS / **0,49 MB** Win / **262 KB** Omarchy | ~100-200 MB+ | ~20-40 MB | ~25-70 MB | ~40-100+ MB |
| **Sem relay nem paywall** | **Sim** (AGPL-3.0, Tailscale / LAN) | Não (pago / popups) | Auto-hospedado ou relay | Conta / Warp pago | **Sim** (LAN / VPN) |
| **HEVC por hardware até 120fps** | **Sim** | Não (FPS baixo, para escritório) | Parcial | **Sim** | **Sim** |
| **Tela virtual + ajuste de resolução** | **Sim** (nativo / VDD 1 clique) | Limitado / pago | Manual | Pago (Warp) | Manual |
| **Desbloqueio remoto (bloqueio / UAC)** | **Sim** (serviço nativo) | **Sim** | **Sim** | Limitado | **Sim** |
| **Senha de acesso + aprovação manual** | **Sim** (este fork) | Limitado / pago | Não | Não | Não |
| **CLI para agentes + `SKILL.md`** | **Sim** | Não | Não | Não | Não |
| **Suporte ad-hoc para usuários leigos** | Não (requer Tailscale ou LAN/VPN) | **Sim** | **Sim** | Requer conta | Não (LAN / VPN) |
| **Host Linux** | **Sim** (Omarchy · Arch / Hyprland) | **Sim** | **Sim** | Apenas cliente | **Sim** |
| **HDR / 4:4:4 / controle de jogos** | Não (foco desktop 4:2:0 SDR) | Não | Não | **Sim** (4:4:4 pago) | **Sim** |

<br />

## Por baixo dos panos

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/arch-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/arch-light.svg" />
  <img src="docs/assets/arch-dark.svg" width="900" alt="Arquitetura P2P sem relay do TailRemote: qualquer navegador conecta-se diretamente ao host macOS, Windows ou Omarchy via WebRTC DTLS/SRTP sobre Tailscale WireGuard ou LAN sem servidor na nuvem" />
</picture>
<br /><br />
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/stack-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/stack-light.svg" />
  <img src="docs/assets/stack-dark.svg" width="900" alt="Stack nativo sem frameworks do TailRemote: captura via ScreenCaptureKit, DXGI e Hyprland; codificação HEVC por hardware com VideoToolbox, NVENC/AMF/QSV e VA-API; e TailRTC próprio sem Electron ou Qt" />
</picture>
</div>

<br />

- **Motor WebRTC próprio em C puro (`TailRTC`)** - Substitui o pesado `libwebrtc` do Google por uma stack C11 enxuta ([`tailrtc/`](tailrtc/README.md)) com vídeo HEVC/H.264 por hardware (`VideoToolbox`, NVENC, AMF, QuickSync, VA-API), áudio Opus (`AudioToolbox` da Apple no macOS, `TailOpus` integrado no Windows e Linux), controle de congestionamento e canais de dados. Reduz o `.dmg` assinado do macOS para **`0,52 MB`**.
- **Hosts nativos sem frameworks** - Escritos diretamente sobre APIs do sistema: AppKit puro e `Network.framework` no macOS, Win32/Direct2D puro e Winsock2 no Windows (instalador de `0,49 MB`), e no Omarchy (`Arch Linux · Hyprland`, pacote `.pkg.tar.zst` de `262 KB`) interface Hub nativa em Wayland em C11 puro, áudio PipeWire, entrada e área de transferência Wayland, despertar automático de tela com inibição de suspensão e Wake-on-LAN. Sem WebView, FFmpeg nem DLLs externas.
- **Feito para desktop e toque** - Abre janelas independentes sem bordas no macOS e Windows, ou a interface Hub nativa do Wayland no Omarchy; em celulares e tablets oferece cursor local fluido, controles táteis flutuantes com arraste com uma mão, modificadores por sistema (`⌘ ⌃ ⌥ ⇧` / `Ctrl Win Alt`), modos de transmissão **`Maxxing`** / **`Economia de dados`** e arrastar e soltar em 3 zonas (**Downloads**, **Área de Trabalho**, **Área de Transferência**).
- **Telas virtuais e desbloqueio remoto** - Telas virtuais Retina HiDPI nativas em Macs headless, driver VDD open source em 1 clique com verificação SHA-256 no Windows, telas virtuais headless no Hyprland (`--headless`) no Omarchy e um serviço local minúsculo `SMAppService` LaunchDaemon / Windows Service para tela de bloqueio e UAC.

<br />

## CLI e agentes de IA

macOS, Windows e Omarchy incluem a CLI `tailremote` com saída em texto simples para pessoas e agentes de IA (veja [SKILL.md](SKILL.md)):

```sh
tailremote start                                           # Inicia o host em silêncio e imprime a URL (Omarchy: tailremote up)
tailremote status                                          # URL, telas, permissões, sessões e dispositivos online
tailremote password set <senha>                            # Define senha de acesso remoto (fork)
tailremote approval on                                     # Exige aprovação manual de conexões (fork)
tailremote wake <peer|mac>                                 # Acorda um dispositivo suspenso via LAN ou relay da tailnet (macOS / Windows)
tailremote display add --width 1920 --height 1080 --hidpi  # Cria tela virtual 2x HiDPI (macOS)
tailremote stop                                            # Para o host (Omarchy: systemctl --user stop tailremote-host.service)
```

<details>
<summary><b>Compilar do código-fonte e desenvolvimento</b></summary>

<br />

```sh
# macOS (Swift 5.10+ / Xcode Command Line Tools)
./macos/install.sh
open ~/Applications/TailRemote.app

# Windows (CMake 3.24+ / Visual Studio 2022 Build Tools)
.\windows\build.ps1 -Architecture x64

# Omarchy / Arch Linux (CMake + Ninja + Wayland + PipeWire)
./tailrtc/scripts/build_mbedtls_min.sh
cmake -S linux -B linux/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build
```

Veja **[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)** para detalhes de build e testes.

</details>

<br />

## Créditos

TailRemote é um projeto **open-source** (AGPL-3.0) criado por [Lewis Orton](https://lewiso.com/about). Este fork mantém a licença original e adiciona os recursos de senha de acesso e aprovação de conexão descritos acima.

---

<div align="center">

<sub>
Licenciado sob <a href="LICENSE">AGPL-3.0</a> · <a href="SECURITY.md">Segurança</a> · <a href="THIRD_PARTY_LICENSES.md">Licenças de terceiros</a><br />
Fork por <a href="https://github.com/iTPr0">iTPr0</a> · Original por <a href="https://lewiso.com/about">Lewis Orton</a>
</sub>

</div>
