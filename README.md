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

Two looks, in **Settings → App → Interface**: *Peanuts Linux* (Library / Install / Settings, LB/RB between them) or
*Peanuts Android* (one Home with every game in your folders, pages by areas, as the Android app). **Colours** change
either one; **Text size** makes the letters larger.

| Where | What |
|---|---|
| **Install** / **Builds** | Four filters: *Supported* and *Not supported* (games not installed yet), *Updates* (installed games that can be updated, each saying which kind: new version, new profile, required or optional host) and *Uninstall* (every installed game; **A** asks first whether to back up the save). Pick games with **A**, with or without the update, and start the queue. While it runs, the side shows the game installing, its steps and counts, what comes next with estimates and what finished; *Skip this game* moves on. A failed build says why in plain words, with *Try again*. **Select** turns the screen off while building. |
| **Library** / **Home** | **A** play, **X** / **Y** the game's page. The list shows play time and last played. |
| **Game page** | Settings with presets (Balanced, Performance, Battery), **Mods & cheats**, saves (copy now, automatic copies, restore), Steam shortcut, copy / move, update or remove. |
| **Mods & cheats** | Import an Atmosphère cheat `.txt` (named after the game's build) or a mod folder with `romfs/`; turn each one on or off. Mod code (`exefs`) does not run. |
| **In game** | **Start + Select** opens the menu: *Quick* (back to the game, screenshot to `Pictures/Peanuts`, FPS counter, cheats on/off live, restart, quit), then the graphics, display, controls and game options. *General → Menu* has the menu size and the text size. |
| **Settings** | A list with the option picked beside it (its whole explanation and control). Folders, keys, *New games* (window, fullscreen, FPS counter, volume), button mapping (with a drawn controller), every game to Steam, app updates, build tools, last log. *Settings layout* and *Install panel* bring back the classic ones. |

The builder and the in-game menu use the Lexend font (SIL Open Font License, `builder/LEXEND-OFL.txt`); games keep their own.

A game's host is rebuilt on its own only when it can no longer run; otherwise the game page offers the update.

## For developers

`builder/` is the app (`build.sh`), `host/` builds one `nxhost` per game (`build_host.sh`, plus the Linux host patch),
`appimage/` makes the release files (`make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
To release: raise `NXB_VERSION` in `builder/nxb.c` and attach `peanuts-native-complete.AppImage` and
`peanuts-tools.tar.zst` to a new release here.
The patch (`host/peanuts-native-linux.patch`) applies on igawa6/peanuts-native `29e2dba5` (its `dev` branch, 2026-12-23, after 0.2.2.1).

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

Duas aparências, em **Configurações → Aplicativo → Interface**: *Peanuts Linux* (Biblioteca / Instalar / Configurações,
LB/RB entre elas) ou *Peanuts Android* (um Início com todos os jogos das suas pastas, páginas por áreas, como o app
Android). **Cores** mudam as duas; **Tamanho do texto** aumenta as letras.

| Onde | O quê |
|---|---|
| **Instalar** / **Builds** | Quatro filtros: *Suportados* e *Não suportados* (jogos ainda não instalados), *Atualizações* (jogos instalados que podem ser atualizados, cada um dizendo o tipo: versão nova, perfil novo, host obrigatório ou opcional) e *Desinstalar* (todos os jogos instalados; **A** pergunta antes se quer fazer backup do save). Escolha os jogos com **A**, com ou sem o update, e inicie a fila. Durante a fila, a lateral mostra o jogo instalando, as etapas e contagens, o que vem a seguir com estimativas e o que terminou; *Pular este jogo* passa ao próximo. Um build que falha diz o motivo em palavras simples, com *Tentar de novo*. **Select** apaga a tela durante a compilação. |
| **Biblioteca** / **Início** | **A** joga, **X** / **Y** abre a página do jogo. A lista mostra o tempo jogado e a última vez. |
| **Página do jogo** | Ajustes com perfis (Equilíbrio, Desempenho, Bateria), **Mods e cheats**, saves (cópia agora, cópias automáticas, restaurar), atalho na Steam, copiar / mover, atualizar ou remover. |
| **Mods e cheats** | Importe um `.txt` de cheats do Atmosphère (com o nome do build do jogo) ou a pasta de um mod com `romfs/`; ligue ou desligue cada um. Código de mod (`exefs`) não roda. |
| **No jogo** | **Start + Select** abre o menu: *Rápido* (voltar ao jogo, captura de tela em `Imagens/Peanuts`, contador de FPS, cheats na hora, reiniciar, sair), depois gráficos, tela, controles e opções do jogo. *Geral → Menu* tem o tamanho do menu e o tamanho da letra. |
| **Configurações** | Uma lista com a opção escolhida ao lado (a explicação inteira e o controle dela). Pastas, chaves, *Jogos novos* (janela, tela cheia, contador de FPS, volume), mapeamento de botões (com o controle desenhado), todos os jogos na Steam, atualizações do app, ferramentas de build, último log. *Layout das configurações* e *Painel de instalação* trazem de volta os clássicos. |

O builder e o menu dentro do jogo usam a fonte Lexend (SIL Open Font License, `builder/LEXEND-OFL.txt`); os jogos mantêm a deles.

O host de um jogo só é recompilado sozinho quando não roda mais; fora isso, a página do jogo oferece a atualização.

## Para desenvolvedores

`builder/` é o app (`build.sh`), `host/` compila um `nxhost` por jogo (`build_host.sh`, mais o patch do host Linux),
`appimage/` gera os arquivos da release (`make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
Para lançar: aumente `NXB_VERSION` em `builder/nxb.c` e anexe `peanuts-native-complete.AppImage` e
`peanuts-tools.tar.zst` a uma release nova aqui.
O patch (`host/peanuts-native-linux.patch`) se aplica sobre o igawa6/peanuts-native `29e2dba5` (a branch `dev` dele, 23/12/2026, depois da 0.2.2.1).

Créditos: o port, os perfis dos jogos e o host são do [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native).
Este repositório acrescenta o app para ARM Linux, as mudanças do host para Linux e o empacotamento.
