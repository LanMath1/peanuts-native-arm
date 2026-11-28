# Peanuts Native — builder para ARM/Linux (AYN Odin 3 / armadaOS)

Front end (controle apenas) para compilar e jogar ports do [peanuts-native](https://github.com/igawa6/peanuts-native)
em Linux ARM64, feito para o Game Mode (Gamescope/Steam).

O `nxb` é o app (SDL2, renderer software, tela cheia EWMH). Ele:

- **detecta** os dumps numa pasta (`.nsp/.xci/.nsz/.xcz`, inclusive em subpastas) e os updates/DLC em outra;
- **compila** com o pipeline do repo (`peanuts_build.py` → `nximport` + `pack_android.py`), em fila, com
  barra de progresso (% e tempo restante) e cancelamento;
- monta **uma pasta por jogo**: `.nup` + `<TID>-work/android-pack` + `save/` + `run.sh` + **`nxhost` do jogo**;
- **compila o host por jogo** automaticamente (o perfil é embutido no binário: `DM_GAME_ID` e as tabelas do
  `game.tsv`), inclusive para jogos já compilados quando a lista é detectada;
- **joga**: executa o host do jogo como filho (o builder esconde a própria janela e volta quando o jogo fecha),
  pausando um build em andamento com `SIGSTOP`/`SIGCONT`;
- mostra **`em bring-up`** para perfis que o port ainda não suporta por completo.

## Instalação no console (AppImage leve)

1. Baixe da *release*: `peanuts-native-lite.AppImage` (~470 KB) e `peanuts-tools.tar.zst` (~441 MB).
2. Coloque os dois no console (SD, `~/Downloads` ou o Workspace).
3. Adicione o `.AppImage` como jogo não-Steam e abra.
4. Na primeira execução ele instala as ferramentas em `~/.local/share/peanuts/` (1,9 GB) e abre o builder.
   Também aceita `PEANUTS_TOOLS_URL=<link>` para baixar o pacote.

O AppImage é **somente leitura**: ele nunca grava nada dentro de si. Ferramentas, config (`nxb.ini`) e jogos
ficam fora (o AppImage extrai/instala em `~/.local/share/peanuts`).

## Estrutura

```
builder/   o app (nxb.c) e os scripts de build/execução
host/      link7.sh (link do host Linux) e build_host.sh (um nxhost por jogo)
appimage/  geradores do AppImage (lite/complete) e do pacote de ferramentas
docs/      notas de estado e resultados de teste
```

## Requisitos do host (máquina que compila)

O `host/link7.sh` compila `nxhost` a partir do repo `peanuts-native` + `peanuts-port` (toolchain: zig, gcc,
cmake, dotnet, python env). Os caminhos saem de `PEANUTS_ROOT` quando definido (é o que o AppImage usa).

## Estado dos jogos (neste port)

| jogo | estado |
|---|---|
| Super Mario Odyssey `0100000000010000` | funciona |
| Echoes of Wisdom `01008CF01BAAC000` | funciona |
| Link's Awakening `01006BB00C6F0000` | perfil **in bring-up** (não roda ainda) |
| Tears of the Kingdom `0100F2C0115B6000` | perfil **in bring-up** (não roda ainda) |

## Créditos

O port e os perfis são do projeto upstream `igawa6/peanuts-native`. Este repositório contém apenas o front end,
os scripts de build do Linux ARM e o empacotamento.
