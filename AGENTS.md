# Notas do projeto (fork iTPr0/tailremote)

## Preferências do usuário

- O usuário se comunica em **português (pt-BR)** — responder sempre em português.
- **Commits, README, releases e documentação voltada ao usuário devem ser em pt-BR** (pedido explícito do usuário em 2026-12-18: "os commits, release, tudo em pt-br"). Mensagens de commit em português.
- O usuário distribui os instaladores pelo GitHub Releases do próprio fork (`iTPr0/tailremote`), não pelo upstream.
- **O autor dos commits deve ser o usuário, não o bot/IA** (pedido explícito em 2026-12-18): usar a identidade git local `iTPr0 <66981750+iTPr0@users.noreply.github.com>` como autor. Não passar `-c user.name`/`user.email` de bot no commit e não usar o trailer `Co-Authored-By: Devin` — commitar direto com a identidade configurada no repositório.

## Estado do fork

- Base: upstream LewisOrton/tailremote **v2.2.0** + sistema próprio de senha de acesso (`tr_access`), aprovação de conexão (Allow/Deny), i18n same-origin com fallback de idioma do host.
- `dist/` é gerado localmente por scripts em `%TEMP%` (`mkpayload.py`, `mkzip.py`, `embed-setup.ps1`) — o `windows/release.ps1` quebra no PowerShell 5.1 local, mas funciona no CI (pwsh 7).
- Release multi-plataforma: `.github/workflows/release-fork.yml` (dispatch manual, sem assinatura) cuida de Windows + Linux + publish; **macOS é buildado no Codemagic** (`codemagic.yaml`, `mac_mini_m2`) porque o GitHub Actions não provisionava runners macOS (jobs `queued` → cancelados repetidamente). O Codemagic publica zip/tar.xz/dmg + aliases direto no GitHub Release; requer env var `GH_TOKEN` (PAT com `repo`, marcada Secure) na configuração do app no codemagic.io. Upstream `release.yml` exige segredos Apple/SignPath/Cloudflare que o fork não tem.
- Assets de release usam nomes com versão; aliases sem versão (`TailRemote-windows-x64-setup.exe` etc.) são necessários para links `/releases/latest/download/`.
- No Codemagic, cada `script:` roda em subshell separado: `export` não persiste entre steps. Variáveis como `PATH` e `ESBUILD_PATH` precisam ser gravadas em `$CM_ENV` para os steps seguintes.
