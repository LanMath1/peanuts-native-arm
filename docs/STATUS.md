# Estado do desenvolvimento

## Validado

- AppImage **leve**: na primeira execução baixa `peanuts-tools.tar.zst` (~441 MB) do release público e
  instala 1,9 GB em `~/.local/share/peanuts/`, com tela de progresso; depois abre o builder.
- Download com fallback (`curl` → `wget` → `python3`) e falha **visível**: mostra o motivo, grava
  `install.log` e deixa tentar de novo (A) ou continuar sem ferramentas (B).
- Rodapé mostra a versão e o **nome do AppImage em execução**; **Settings → Ferramentas de build** mostra
  `OK`/`ausentes` e permite instalar/reinstalar.
- AppImage **completo**: traz o pacote de ferramentas dentro; instala offline na primeira execução.
- Compilação real usando só as ferramentas instaladas pelo AppImage:
  Link's Awakening base+update → `.nup` 6,26 GB + pack 514 MB em ~6 min (`ok=1`).
- Host do jogo compilado ao final (`LINK OK`, 0 símbolos indefinidos, 19,5 MB).
- Play executa o jogo com o `nxhost` da pasta, volta ao builder ao sair e pausa builds em andamento.
- Fila com progresso real (import em MiB, `stage:` do packer, `progress` dos shaders, `host n/m`).

## Pendências conhecidas

- Perfis "in bring-up" (Link's Awakening, TotK) não rodam.
- Atalhos automáticos de cada jogo na Steam (`shortcuts.vdf`) ainda não.
- AppImage depende do runtime oficial (squashfs gzip/xz; zstd não é lido pelo runtime antigo).
