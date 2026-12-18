<div align="center">

<a href="https://github.com/iTPr0/tailremote">
  <img src="../../docs/assets/logo.png" width="90" height="90" alt="TailRemote" />
</a>

<br />

### TailRemote

[![Release](https://img.shields.io/github/v/release/iTPr0/tailremote?color=3178c6&label=&logo=github&style=flat-square)](https://github.com/iTPr0/tailremote/releases)
[![라이선스](https://img.shields.io/badge/AGPL--3.0-3fb950?style=flat-square&logo=gnu)](../../LICENSE)
</div>

<div align="center">
<sub>
<a href="../../README.md">Português</a> ·
<a href="README.en.md">English</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.zh-CN.md">简体中文</a> ·
<a href="README.zh-TW.md">繁體中文</a> ·
<a href="README.ja.md">日本語</a> ·
<b>한국어</b>
</sub>
</div>

<br/>

<div align="center">
TailRemote는 초경량 네이티브 호스트를 갖춘 오픈소스(AGPL-3.0) 원격 접속 소프트웨어로, Tailscale, LAN 또는 VPN을 통해 저지연 P2P 연결을 제공합니다.
</div>

<br/>

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../../docs/assets/hero-dark.svg" />
  <source media="(prefers-color-scheme: light)" srcset="../../docs/assets/hero-light.svg" />
  <img src="../../docs/assets/hero-dark.svg" width="900" alt="TailRemote: 0.5MB 미만의 macOS, Windows, Omarchy(Arch Linux · Hyprland) 네이티브 원격 데스크톱 호스트. P2P WebRTC를 통해 120fps 하드웨어 HEVC를 Tailscale 또는 LAN상의 모든 브라우저로 스트리밍" />
</picture>
</div>

<div align="center">

## 다운로드

| | Windows | macOS | Linux |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **설치 프로그램** | [![Windows](https://img.shields.io/badge/Windows-0078D4?style=flat-square&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA4OCA4OCI%2BPHJlY3QgeD0iMCIgeT0iMCIgd2lkdGg9IjQwIiBoZWlnaHQ9IjQwIiBmaWxsPSJ3aGl0ZSIvPjxyZWN0IHg9IjQ4IiB5PSIwIiB3aWR0aD0iNDAiIGhlaWdodD0iNDAiIGZpbGw9IndoaXRlIi8%2BPHJlY3QgeD0iMCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48cmVjdCB4PSI0OCIgeT0iNDgiIHdpZHRoPSI0MCIgaGVpZ2h0PSI0MCIgZmlsbD0id2hpdGUiLz48L3N2Zz4%3D)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64-setup.exe) | [![macOS](https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white)](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.dmg) | [![Linux](https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](https://github.com/iTPr0/tailremote/releases/latest/download/tailremote-x86_64.pkg.tar.zst) |
| **포터블** | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-windows-x64.zip) | [zip](https://github.com/iTPr0/tailremote/releases/latest/download/TailRemote-arm64.zip) | — |
| **크기** | 500 KB | 580 KB | 280 KB |

</div>

## 빠른 시작

1. 제어할 PC에 호스트 설치
2. [Tailscale](https://login.tailscale.com/admin/dns)에서 HTTPS 활성화(또는 LAN/VPN 사용)
3. 아무 브라우저에서 `https://<machine>.ts.net:7443` 열기

## 이 포크가 추가하는 기능

- **접속 비밀번호** — `tailremote password set <비밀번호>`로 호스트 보호
- **수동 승인** — 연결마다 호스트 PC 화면에서 확인 요청
- **신뢰할 수 있는 기기** — 승인된 피어는 계속 허용됨
- **9개 언어** — 자동 폴백이 있는 번역 UI

```mermaid
flowchart LR
  V["뷰어"] --> H["호스트"]
  H --> P["승인 대기 중…"]
  P --> D["승인 / 거부"]
  D -->|예| C["연결됨"]
  D -->|아니오| N["접속 거부됨"]
```

## 비교

| | TailRemote | TeamViewer | RustDesk |
| :--- | :--- | :--- | :--- |
| **브라우저 클라이언트** | ✅ | Web(계정) | Web(Pro) |
| **호스트 크기** | 0.5 MB | 100 MB+ | 20 MB |
| **릴레이 없음** | ✅ | ❌ | 셀프 호스팅 |
| **HEVC 120fps** | ✅ | ❌ | 부분적 |
| **비밀번호 + 승인** | ✅(포크) | 유료 | ❌ |

## CLI

```sh
tailremote start
tailremote status
tailremote password set <비밀번호>
tailremote approval on
tailremote approval devices
tailremote wake <피어>
tailremote display add --width 1920 --height 1080
```

<details>
<summary>소스에서 빌드</summary>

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

[![지원](https://img.shields.io/badge/지원-문제%20신고-3178c6?style=flat-square&logo=github&logoColor=white)](https://github.com/iTPr0/tailremote/issues)

</div>

<div align="center">

<small>
AGPL-3.0 · Fork by <a href="https://github.com/iTPr0/tailremote">iTPr0</a> · Original by <a href="https://github.com/LewisOrton/tailremote">Lewis Orton</a>
</small>

</div>
