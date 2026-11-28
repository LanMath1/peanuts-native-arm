# Estado do desenvolvimento

## Validado
- AppImage leve (469 KB) instala as ferramentas (441 MB) e abre o builder.
- Compilação real pelo AppImage: Link's Awakening base+update → `.nup` 6,26 GB + pack 514 MB em ~6 min (`ok=1`).
- Host do jogo compilado ao final (`LINK OK`, 0 símbolos indefinidos, 19,5 MB).
- Play executa o jogo com o `nxhost` da pasta, volta ao builder ao sair e pausa builds em andamento.
- Fila com progresso real (import em MiB, `stage:` do packer, `progress` dos shaders, `host n/m`).

## Pendências conhecidas
- Perfis "in bring-up" (Link's Awakening, TotK) não rodam.
- Atalhos automáticos de cada jogo na Steam (`shortcuts.vdf`) ainda não.
- AppImage depende do runtime oficial (squashfs gzip/xz; zstd não é lido pelo runtime antigo).
