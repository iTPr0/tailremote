# Notas do projeto (fork iTPr0/tailremote)

## Preferências do usuário

- O usuário se comunica em **português (pt-BR)** — responder sempre em português.
- **Commits, README, releases e documentação voltada ao usuário devem ser em pt-BR** (pedido explícito do usuário em 2026-12-18: "os commits, release, tudo em pt-br"). Mensagens de commit em português.
- O usuário distribui os instaladores pelo GitHub Releases do próprio fork (`iTPr0/tailremote`), não pelo upstream.

## Estado do fork

- Base: upstream LewisOrton/tailremote **v2.2.0** + sistema próprio de senha de acesso (`tr_access`), aprovação de conexão (Allow/Deny), i18n same-origin com fallback de idioma do host.
- `dist/` é gerado localmente por scripts em `%TEMP%` (`mkpayload.py`, `mkzip.py`, `embed-setup.ps1`) — o `windows/release.ps1` quebra no PowerShell 5.1 local, mas funciona no CI (pwsh 7).
- Release multi-plataforma: `.github/workflows/release-fork.yml` (dispatch manual, sem assinatura) cuida de Windows + Linux + publish; **macOS é buildado no Cirrus CI** (`.cirrus.yml`) porque o GitHub Actions não provisionava runners macOS (jobs `queued` → cancelados repetidamente, 4 tentativas em pools macos-26/13/15). O Cirrus publica zip/tar.xz/dmg + aliases direto no GitHub Release; requer secret `GH_TOKEN` (PAT com `repo`) nas configurações do projeto no cirrus-ci.com. Upstream `release.yml` exige segredos Apple/SignPath/Cloudflare que o fork não tem.
- Assets de release usam nomes com versão; aliases sem versão (`TailRemote-windows-x64-setup.exe` etc.) são necessários para links `/releases/latest/download/`.
