# Peanuts Native — Builder (nxb)

Front end to build each game into a `.nup` + pack and play it, made for the console's Game Mode
(Gamescope/Steam) and driven only by the controller.

## Launch from Game Mode
Add it once as a non-Steam game:

1. Steam → **Biblioteca** → **Adicionar jogo** → **Adicionar jogo não-Steam** → **Procurar…**
2. Selecione o `run.sh` desta pasta (`builder/run.sh`; ou o AppImage)
3. Abra pelo card na biblioteca.

Quando o app abre um jogo, ele o executa como **processo filho** e esconde a própria janela; o Gamescope
mostra o jogo (mesma appID da Steam) em tela cheia e, quando o jogo fecha, o builder reaparece.

## Abas
- **Play** — os jogos já recompilados (um por pasta) e os que estão na fila de recompilação:
  - `na fila` = marcado para recompilar; `recompilando 37%` = o que está sendo compilado agora (com a etapa embaixo);
  `pausado` = o próximo da fila; `pronto` = pode jogar. **A** joga.
  - Quando a fila termina um jogo, ela **pausa**: a primeira linha vira **Retomar fila (N restantes)**
    (**A** continua do próximo jogo). Na aba Build a mesma opção aparece na linha de ação.
  - Abaixo do jogo selecionado aparecem a pasta e o `run.sh` daquele jogo.
- **Build** — seleção por pastas, como um instalador:
  - **Games Folder**: pasta dos dumps (procura `.nsp/.xci/.nsz/.xcz`, inclusive em subpastas).
  - **Update / DLCs Folder**: pasta dos updates e DLCs (se ficar vazia, usa a mesma pasta dos jogos).
  - **prod.keys** e **Saida (builds)**: a saída abre um menu com **Home** (`<home>/peanuts-games`), **SD card**
    (`<mount>/peanuts-games`, só aparece com cartão montado e gravável) e **Outra pasta...** para navegar.
    Ao trocar de destino os saves do formato antigo são copiados junto.
  - **Lista de jogos detectados**, com o que foi achado para cada um (`1 update`, `2 updates + 1 DLC`, `so o base`)
    e o estado (`pronto` = já recompilado, `novo`).
  - **A** nas linhas de pasta abre o seletor; **A** num jogo marca/desmarca; **X** marca/desmarca todos;
    **Y** reescaneia. A linha **Recompilar selecionados (N)** roda a fila: compila um jogo, move para a pasta
    dele e **pausa**; **Retomar fila (N)** continua do próximo.
  - Durante o build a linha vira uma **barra de progresso com % e tempo restante estimado**, a etapa atual
    (`importando base/romfs`, `shaders 620/1548 translating`, ...) e, em fila, `jogo X de Y`; **A** cancela.
    O cabeçalho mostra o mesmo % com o tempo decorrido.
- **Configurações** — pastas, controles, chaves e ferramentas, aparência do app, e *Jogos*: os valores que um jogo novo recebe
  no `game.env` e no `save/settings.ini` dele (`builder/defaults.c`). *Aplicar aos jogos* põe os mesmos valores nos jogos marcados.
- **Log** — o log do build (com **Jogar** se deu certo e **Limpar log**).

## Controles
| Ação | Botão |
|---|---|
| Navegar | D-pad / analógico esquerdo (segurar repete) |
| Abrir / selecionar / marcar | **A** |
| Voltar / subir pasta | **B** |
| Abas | **L/R** |
| Marcar/desmarcar todos (Build) | **X** |
| Reescanear pastas (Build) | **Y** |
| SD card no seletor | **LB** |
| Home no seletor | **RB** |
| ROMS no seletor | **Y** (dentro do seletor) |
| Sair do app | **START** |

Teclado (para teste): setas/WASD, Enter/Espaço = A, Esc/Backspace = B, Tab = próxima aba.

## Formato de cada jogo (uma pasta por jogo)
```
builds/<Nome> [<titleID>][v<versão>]/
  <Nome> [<titleID>][v<versão>].nup     dados do jogo (~5 GB)
  <Nome> [<titleID>][v<versão>].png     ícone
  <titleID>-work/android-pack/          código patchado + metadados (~200 MB)
  save/                                 save do jogo + settings.ini
  defaults.txt                          quais ajustes vieram de Configurações → Jogos
  run.sh                                atalho standalone deste jogo
```
- `run.sh` sobe o `nxhost` com o pack, o `.nup` e o `save/` **daquela pasta**: adicionar esse arquivo como
  jogo não-Steam (ou um `.desktop`) faz o jogo rodar sozinho, sem passar pelo builder.
- O builder continua lendo o formato antigo (`.nup` solto na pasta, saves em `builds/<titleID>/`) e o pack
  antigo em `peanuts-port/pack`, então nada do que já foi buildado precisa ser movido.

## AppImage (duas versões)

O app é **somente leitura**: ele nunca grava nada dentro do AppImage. As ferramentas (repo com os perfis,
python env, dotnet, cmake, zig, gcc, zlib e o `nxhost`) vão para `~/.local/share/peanuts/` (1,9 GB) na
primeira execução, com **tela de progresso**. Os jogos ficam fora, em Home/SD.

| versão | tamanho | primeira execução | precisa de internet |
|---|---|---|---|
| `peanuts-native-lite.AppImage` | ~470 KB | baixa `peanuts-tools.tar.zst` (~441 MB) e instala | sim (ou o pacote ao lado / no SD) |
| `peanuts-native-complete.AppImage` | ~450 MB | extrai as ferramentas que vêm dentro dele | não (100% offline) |

O **lite** procura o pacote, nesta ordem: `NXB_TOOLS_PKG`, ao lado do AppImage, `~/peanuts-tools.tar.zst`,
`~/Downloads/peanuts-tools.tar.zst`, o Workspace, qualquer SD montado; se não achar, baixa de
`PEANUTS_TOOLS_URL` (ou do endereço padrão do projeto). Para apontar outro servidor:

```sh
PEANUTS_TOOLS_URL=https://.../peanuts-tools.tar.zst ./peanuts-native-lite.AppImage
```

Se a instalação falhar, o app **não abre o builder em silêncio**: mostra o motivo, grava o log em
`~/.local/share/peanuts/install.log` e deixa **A** tentar de novo (depois de colocar o
`peanuts-tools.tar.zst` ao lado do AppImage ou num SD) ou **B** continuar sem as ferramentas. O download
tenta `curl`, depois `wget`, depois `python3`.

O rodapé mostra **`nxb 0.1.2 · <nome do AppImage>`**, e **Configurações → Instalação** mostra as ferramentas de build
(`OK` ou `Faltam`), com **A** para instalar de novo.

O **completo** é o mesmo app com o pacote embutido (`NXB_TOOLS_PKG` aponta para dentro do AppImage), então
funciona sem rede e sem nenhum arquivo ao lado — é a versão portátil para levar no SD.

Gerar de novo:

```sh
sh appimage/make_appimage.sh   # AppDir com as ferramentas (base do pacote)
sh appimage/make_tools.sh      # peanuts-tools.tar.zst
sh appimage/make_lite.sh       # lite
sh appimage/make_complete.sh   # completo (usa peanuts-tools.tar.zst)
```

Os arquivos saem na raiz (`OUTDIR` muda o destino).

## Caminhos (detectados sozinhos)

Nada é fixo para um usuário ou distribuição: o mesmo `nxb` roda no armadaOS (Fedora) e no Pocknix (Arch).

| o que | de onde vem |
|---|---|
| raiz (`peanuts-native/`, `peanuts-port/`) | `PEANUTS_ROOT`; senão a primeira pasta acima do `nxb` que tem `peanuts-native/`; senão `~/.local/share/peanuts` |
| `nxb.ini` e a saída padrão `builds/` | a raiz (AppImage) ou a pasta do `nxb` |
| ferramentas | as de `peanuts-port/` quando existem; senão as do sistema (`python3.14`, `~/.dotnet`, `cmake`, `ninja`) |
| jogos e `prod.keys` | `ROMS` da raiz ou do home, `~/Games`, o home; o primeiro `prod.keys` nessas pastas |
| fonte | Adwaita, Liberation, DejaVu ou Noto, no caminho de cada distribuição |
| SD card | o primeiro meio removível montado (`/run/media`, `/media`, `/mnt`) |

`./nxb --paths` mostra o que foi detectado. Um `nxb.ini` copiado de outro console tem os caminhos que não existem
aqui trocados pelos detectados.

Ferramentas numa máquina nova (sem root; zig, venv Python 3.14 com capstone/lz4/zbic, zlib e, se faltar, .NET 10):

```sh
sh host/setup_tools.sh
sh builder/build.sh
```

## Pasta de cada jogo (portátil)

Cada jogo é uma pasta que roda sozinha e pode ser copiada para outro console: o `run.sh` só usa caminhos de dentro
dela (`.nup`, pack, `nxhost`, `save/`, a fonte em `fonts/` e `cache/`, que é o `DM_TEMP` do jogo: cache de pipelines
Vulkan e dados do runtime). O jogo não lê o `prod.keys` (ele lê o `.nup`); as chaves só são usadas no build.
Pastas feitas por um nxb antigo são convertidas no primeiro Play, ou com `./nxb --make-portable <pasta do jogo>`.


## Observações
- O build usa o pipeline do repo (`peanuts_build.py` → `nximport`/`pack_android.py`) com
  `DM_PATCH_TARGET=linux` e `DM_SLOT_TLS_NEG=0xca8`, no ambiente já montado em `peanuts-port/`.
- O build acontece em `builds/.incoming/<titleID>` e só no fim vai para a pasta do jogo (o `.nup` de 5 GB
  é movido, não copiado).
- O primeiro build de um jogo traduz e valida os shaders (demora); os seguintes reaproveitam a biblioteca.
- Updates: se houver mais de um update do mesmo jogo, o pipeline usa o mais recente; as DLCs entram todas.
- Kits de jogos novos (`kits.c`): `host/pn_kits.py sync` em segundo plano, ao abrir e quando a pasta dos jogos muda; um kit colocado é um perfil em `peanuts-native/games`. `PN_KITS_URL` (testes) troca o endereço da lista.
- DLC de um jogo já instalado: `host/pn_dlc.py add` importa cada arquivo para `dlc/addon-<título>-<hash>.nup` (links `dlc/<n>.nup`, lista
  com versões em `addons.txt`), depois traduz os shaders que só a DLC tem (`dlc/pn-shaders/<v>/dmsh_vk.lib`). O que cada arquivo contém
  é perguntado ao importador (`nximport_cli probe`), não tirado do nome. O pacote leva o importador; se faltar, ele é compilado na hora.
- Versão nova de um jogo instalado: entra na pasta que já existe (`installed_in`), depois de uma cópia do save (`…_update.tar.gz`, que não é apagada).
- Testes sem interface:
  - `NXB_DRY=1 ./nxb --build-test <base.nsp> [update.nsp ...]` — um build em dry-run.
  - `./nxb --queue-test <pasta dos jogos> [pasta de updates]` — detecção + fila inteira em dry-run.
  - `./nxb --finish-test <pasta .incoming>` — exercita a montagem da pasta final.
  - `SDL_RENDER_DRIVER=software ./nxb --shot <tela> /tmp/x.bmp`: `lib0` a `lib2` (carrossel, grade, lista), `install`,
    `install_busy`, `game`, `gameset`, `settings`, `apply`, `padmap`, `picker`, `wizard0` a `wizard6`, `confirm`, `fail`, `notes`. As
    variáveis `NXB_GAME`, `NXB_SUB`, `NXB_ROW`, `NXB_IFILTER`, `NXB_CAT`, `NXB_SSEL`, `NXB_DETAIL`, `NXB_SCALE`, `NXB_THEME` e
    `NXB_LANG` escolhem o que aparece (`shot_setup` em `nxb.c`).
  - `NXB_KEYS="x wait=200 rt a shot=/tmp/x.bmp quit" ./nxb` aperta os botões sozinho, um por vez, e grava a tela quando pedido.
    Com `SDL_VIDEODRIVER=dummy NXB_WINDOWED=1` roda até sem monitor.
