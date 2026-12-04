# Peanuts Native — builder para ARM/Linux (AYN Odin 3 / armadaOS, AYN Odin 2 / Pocknix)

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

## Duas versões (na release)

O AppImage é **somente leitura**: ele nunca grava nada dentro de si. As ferramentas vão para
`~/.local/share/peanuts/` (1,9 GB) na primeira execução, com tela de progresso. Os jogos ficam fora,
em Home ou no SD card.

| versão | tamanho | primeira execução | internet |
|---|---|---|---|
| `peanuts-native-lite.AppImage` | ~470 KB | baixa `peanuts-tools.tar.zst` (~441 MB) e instala | precisa (ou pacote ao lado / no SD) |
| `peanuts-native-complete.AppImage` | ~450 MB | extrai as ferramentas que vêm dentro dele | não (offline/portátil) |

O **lite** procura o pacote nesta ordem: `NXB_TOOLS_PKG`, ao lado do AppImage, `~/peanuts-tools.tar.zst`,
`~/Downloads/peanuts-tools.tar.zst`, o Workspace, qualquer SD montado; se não achar, baixa de
`PEANUTS_TOOLS_URL` (ou do endereço padrão do projeto). O download tenta `curl`, depois `wget`, depois
`python3`.

Se a instalação falhar, o app **não abre o builder em silêncio**: mostra o motivo, grava o log em
`~/.local/share/peanuts/install.log` e deixa **A** tentar de novo (útil depois de colocar o
`peanuts-tools.tar.zst` ao lado do AppImage ou num SD) ou **B** continuar sem as ferramentas.

No rodapé aparece **`nxb 0.1.2 · <nome do AppImage>`** — serve para confirmar qual arquivo a Steam está
abrindo. Em **Settings → Ferramentas de build** aparece `OK` ou `ausentes`; **A** instala/reinstala a
qualquer momento.

```sh
PEANUTS_TOOLS_URL=https://.../peanuts-tools.tar.zst ./peanuts-native-lite.AppImage
```

O **completo** é o mesmo app com o pacote embutido (`NXB_TOOLS_PKG` aponta para dentro do AppImage):
funciona sem rede e sem nenhum arquivo ao lado.

Para testar só o instalador, sem abrir a janela:

```sh
./peanuts-native-lite.AppImage --install-test /caminho/da/raiz
NXB_FORCE_DOWNLOAD=1 ./peanuts-native-lite.AppImage --install-test /tmp/peanuts-teste
```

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
