# Peanuts Native - Arm Linux Builder (ArmadaOS/Pocknix)

**English** · [Português](#português)

Install and play Nintendo Switch games ported by [peanuts-native](https://github.com/igawa6/peanuts-native)
on ARM Linux handhelds, from Steam's Game Mode, with the controller only.
Tested on **AYN Odin 3 (ArmadaOS)** and **AYN Odin 2 (Pocknix)**.

You need your own game dumps (`.nsp` `.xci` `.nsz` `.xcz`) and your own `prod.keys`.

## Quick start

1. Download `peanuts-native-complete.AppImage` from the **[latest release](https://github.com/LanMath1/peanuts-native-arm/releases/latest)**.
2. In Desktop Mode, make it executable (*Properties → Permissions → Allow executing as program*, or `chmod +x`).
3. Steam → **Add a Non-Steam Game** → pick the AppImage. Start it from Game Mode.
4. The first start unpacks the build tools to `~/.local/share/peanuts` (about 2 GB, no internet needed).
5. The setup wizard asks for: language, games folder, updates/DLC folder, `prod.keys`, where to install, controller layout (Nintendo or Xbox).

## Using it

| Where | What |
|---|---|
| **Install** tab | Pick games with **A** (filter with **LT/RT**), choose with or without the update, start the queue. **Select** turns the screen off while building. |
| **Library** | **A** play, **X** game page (settings, saves, update, remove), **Start** adds all games to Steam (skips the ones already there). |
| **In game** | **Start + Select** opens the menu (graphics, controls, the game's own options). |
| **Settings → System** | **App updates**: downloads the new version and restarts. **Build tools**: reinstall. **Last installation log**: errors. |

When a game falls behind the tools, the library shows **Update** or **Old host**. An old host is rebuilt on its own;
for **Update**, open the game and choose *Update the game*.

## For developers

`builder/` is the app (`build.sh`), `host/` builds one `nxhost` per game (`build_host.sh`, plus the Linux host patch),
`appimage/` makes the release files (`make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
To release: raise `NXB_VERSION` in `builder/nxb.c` and attach `peanuts-native-complete.AppImage` and
`peanuts-tools.tar.zst` to a new release here.

Credits: the port, the game profiles and the host are from [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native).
This repository adds the ARM Linux app, the Linux host changes and the packaging.

---

# Português

[English](#peanuts-native---arm-linux-builder-armadaospocknix) · **Português**

Instale e jogue jogos de Nintendo Switch portados pelo [peanuts-native](https://github.com/igawa6/peanuts-native)
em portáteis ARM com Linux, pelo Modo Jogo da Steam, só com o controle.
Testado no **AYN Odin 3 (ArmadaOS)** e no **AYN Odin 2 (Pocknix)**.

Você precisa dos seus próprios dumps (`.nsp` `.xci` `.nsz` `.xcz`) e do seu próprio `prod.keys`.

## Começo rápido

1. Baixe o `peanuts-native-complete.AppImage` na **[versão mais recente](https://github.com/LanMath1/peanuts-native-arm/releases/latest)**.
2. No Modo Desktop, deixe o arquivo executável (*Propriedades → Permissões → Permitir executar como programa*, ou `chmod +x`).
3. Steam → **Adicionar um jogo não Steam** → escolha o AppImage. Abra pelo Modo Jogo.
4. Na primeira vez, as ferramentas de build são extraídas para `~/.local/share/peanuts` (cerca de 2 GB, sem precisar de internet).
5. O assistente pede: idioma, pasta dos jogos, pasta de updates/DLC, `prod.keys`, onde instalar e o layout do controle (Nintendo ou Xbox).

## Como usar

| Onde | O quê |
|---|---|
| Aba **Instalar** | Escolha os jogos com **A** (filtro em **LT/RT**), com ou sem o update, e inicie a fila. **Select** apaga a tela durante a compilação. |
| **Biblioteca** | **A** joga, **X** abre a página do jogo (configurações, saves, atualizar, remover), **Start** coloca todos os jogos na Steam (pula os que já estão lá). |
| **No jogo** | **Start + Select** abre o menu (gráficos, controles, opções do próprio jogo). |
| **Configurações → Sistema** | **Atualizações do app**: baixa a versão nova e reinicia. **Ferramentas de build**: reinstala. **Log da última instalação**: erros. |

Quando um jogo fica para trás das ferramentas, a biblioteca mostra **Atualizar** ou **Host antigo**. O host antigo é
recompilado sozinho; para **Atualizar**, abra o jogo e escolha *Atualizar o jogo*.

## Para desenvolvedores

`builder/` é o app (`build.sh`), `host/` compila um `nxhost` por jogo (`build_host.sh`, mais o patch do host Linux),
`appimage/` gera os arquivos da release (`make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
Para lançar: aumente `NXB_VERSION` em `builder/nxb.c` e anexe `peanuts-native-complete.AppImage` e
`peanuts-tools.tar.zst` a uma release nova aqui.

Créditos: o port, os perfis dos jogos e o host são do [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native).
Este repositório acrescenta o app para ARM Linux, as mudanças do host para Linux e o empacotamento.
