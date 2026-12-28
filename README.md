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
5. The setup wizard asks for: language, games folder, updates/DLC folder, `prod.keys`, where to install, controller layout (Nintendo or Xbox) and how the games start (resolution, upscaling, quality, frame rate cap, FPS counter, language).

## Using it

Three pages, LB/RB between them: *Library*, *Install* and *Settings*. Inside a page the icons at the top are its subjects
(LT/RT), the list is on the left and the panel on the right explains the row and shows its choices; the in-game menu looks
the same. In **Settings → App**: *Colours*, *Text size* (the rows grow with it) and *Detail on screen*: *Less* keeps the
essentials, *More* adds mods, saves, versions and other facts.

| Where | What |
|---|---|
| **Install** | *To install*, *Not supported*, *Updates* (each saying which kind: new version, new profile, new DLC, required or optional host), *Uninstall* (**A** asks first whether to back up the save) and *Queue*. **A** puts a game in the queue, **X** every one, **Start** starts it. The queue shows the game installing with its steps and time, what comes next and what ended, with *Try again* for one that failed and why in plain words. **Select** turns the screen off while installing. |
| **Library** | **A** play, **X** the game's page. |
| **Game page** | *Game* (Play and what is set), *Settings* (this game, picture, performance, controls, language, advanced), *Mods & cheats*, *Saves* (copy now, bring one back, import from another emulator), *Steam* (the shortcut, on or off: it shows at once, with Steam open) and *Files* (update or make again, copy, move, uninstall). A setting that is not the default says *this game only*, and **X** puts the default back. *This game* gathers what the game's profile sets up (its own options, the frame rate, the picture's shape): a value that is not the profile's says which one is, **X** puts it back, and *Use the profile for all* does it for every one. A game whose profile sets nothing up does not have it. **Y** plays from any of them. |
| **Mods & cheats** | Import a mod's folder (`romfs/` or `atmosphere/` inside) or an Atmosphère cheat `.txt` named after the game's build; turn each one on or off, **X** moves a mod up. A mod with code (`exefs`) asks for *Build with the mods* once. |
| **In game** | **Start + Select** opens the menu: *Home* (back to the game, screenshot to `Pictures/Peanuts`, volume, cheats live, restart, quit), *This game* (as on the game page), *Picture*, *Performance*, *Controls* and *More* (language, the menu's size, driver, memory). |
| **Settings** | *Library* (folders, space, view, order, every game to Steam, automatic save copies), *Games*, *Controls* (Xbox or Nintendo, button by button with a drawn controller, button icons, rumble, gyro and its sensitivity), *Installation* (keys, kits for new games, build tools, last log) and *App* (colours, text, detail, language, updates). |
| **Settings → Games** | How a game starts when it is installed: resolution, upscaling, quality, borders, frame rate cap, FPS counter, volume, languages and the menu's size. **X** applies one option, or all of them, to the games you mark; one you had set yourself says *your setting* and starts unmarked. |

The tools bring their own Python, so an update of the console's system does not break them.

The builder and the in-game menu use the Lexend font (SIL Open Font License, `builder/LEXEND-OFL.txt`); games keep their own.

**New versions of the app.** The app looks for one when it starts and shows what changed; the download's progress stays at the top right. A game started from its own Steam shortcut looks too, and says so for a few seconds at the bottom of the screen.

**A save from another emulator.** The game page's *Saves* lists the ones it finds from Eden, Citron, other yuzu forks and Ryujinx, and *Import from a folder* takes one from anywhere. The save in use is copied first, so it can come back. A save for the console itself (Mario Kart 8 Deluxe keeps one) comes along, and the copies hold it too.

**When a game closes by itself.** The app says why in plain words (memory, graphics, video driver, a missing file, a full disk…), offers what helps, and opens the game's log where it went wrong. The game page keeps it under *Last session*.

**Games the app does not bring yet: kits.** Besides the games it knows, the app reads the list of the [Peanuts Kits](https://github.com/davdxpx/peanuts-kits) project (over 500 games). When a game in your folder is there, its kit (some 400 KB: tables, no game data and no program) comes down by itself, its signature is checked, and the game shows under *To install* like the others. The panel says how far it was played: on your chip, on another one, only known to start, or nobody tried it yet. It needs the internet only that once; *Settings › Installation › Kits for new games* turns it off.

**Screen filter, date and time.** *Settings › Picture* has a CRT or handheld LCD look, also live in the game's menu. *Settings › Game* sets the date and time the game sees, without touching the console's clock.

**DLC and new versions.** Put the files in the updates/DLC folder and open *Install → Updates*. A new DLC, or a newer version of one, goes in by itself: the game is not made again, and only the DLC's own shaders are translated. When one file is bad, the others still go in. A new version of a game goes into the same folder, so its save, settings, DLC, mods and Steam shortcut stay; a copy of the save is kept first.

A game's host is rebuilt on its own only when it can no longer run; otherwise the game page offers the update.

## For developers

`builder/` is the app (`build.sh`), `host/` builds one `nxhost` per game (`build_host.sh`, plus the Linux host patch),
`appimage/` makes the release files (`make_python.sh` and `make_jre.sh` once, then `make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
To release: raise `NXB_VERSION` in `builder/nxb.c` and attach `peanuts-native-complete.AppImage` and
`peanuts-tools.tar.zst` to a new release here.
The patch (`host/peanuts-native-linux.patch`) applies on igawa6/peanuts-native `bea51f35` (0.2.3.1, 2026-12-25).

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
5. O assistente pede: idioma, pasta dos jogos, pasta de updates/DLC, `prod.keys`, onde instalar, o layout do controle (Nintendo ou Xbox) e como os jogos começam (resolução, ampliação, qualidade, limite de FPS, FPS na tela, idioma).

## Como usar

Três páginas, LB/RB entre elas: *Biblioteca*, *Instalar* e *Configurações*. Dentro de uma página, os ícones de cima são os
assuntos (LT/RT), a lista fica à esquerda e o painel da direita explica a linha e mostra as escolhas; o menu dentro do jogo é
igual. Em **Configurações → Aplicativo**: *Cores*, *Tamanho do texto* (as linhas crescem junto) e *Detalhes na tela*: *Menos*
mostra o principal, *Mais* mostra também mods, saves, versões e outros dados.

| Onde | O quê |
|---|---|
| **Instalar** | *Para instalar*, *Sem suporte*, *Atualizações* (cada uma dizendo o tipo: versão nova, perfil novo, DLC nova, host obrigatório ou opcional), *Desinstalar* (**A** pergunta antes se quer guardar o save) e *Fila*. **A** põe o jogo na fila, **X** põe todos, **Start** inicia. A fila mostra o jogo instalando, com as etapas e o tempo, o que vem a seguir e o que terminou, com *Tentar de novo* para o que falhou e o motivo em palavras simples. **Select** apaga a tela durante a instalação. |
| **Biblioteca** | **A** joga, **X** abre a página do jogo. |
| **Página do jogo** | *Jogo* (Jogar e o que está ajustado), *Ajustes* (deste jogo, imagem, desempenho, controles, idioma, avançado), *Mods e cheats*, *Saves* (cópia agora, trazer de volta, importar de outro emulador), *Steam* (o atalho, ligado ou desligado: aparece na hora, com a Steam aberta) e *Arquivos* (atualizar ou refazer, copiar, mover, desinstalar). Um ajuste diferente do padrão diz *só neste jogo*, e **X** volta ao padrão. *Deste jogo* reúne o que vem no perfil do jogo (opções próprias, limite de FPS, formato da imagem): um valor diferente mostra qual é o do perfil, **X** volta a ele e *Usar tudo do perfil* faz isso com todos. Um jogo cujo perfil não traz nada não tem essa aba. **Y** joga a partir de qualquer um. |
| **Mods e cheats** | Importe a pasta de um mod (com `romfs/` ou `atmosphere/` dentro) ou um `.txt` de cheats do Atmosphère com o nome do build do jogo; ligue ou desligue cada um, **X** sobe um mod na ordem. Um mod com código (`exefs`) pede *Montar com os mods* uma vez. |
| **No jogo** | **Start + Select** abre o menu: *Início* (voltar ao jogo, captura de tela em `Imagens/Peanuts`, volume, cheats na hora, reiniciar, sair), *Deste jogo* (igual ao da página do jogo), *Imagem*, *Desempenho*, *Controles* e *Mais* (idioma, tamanho do menu, driver, memória). |
| **Configurações** | *Biblioteca* (pastas, espaço, vista, ordem, todos os jogos na Steam, cópia automática do save), *Jogos*, *Controles* (Xbox ou Nintendo, botão por botão com o controle desenhado, ícones dos botões, vibração, giroscópio e a sensibilidade dele), *Instalação* (chaves, kits de jogos novos, ferramentas de build, último log) e *Aplicativo* (cores, texto, detalhes, idioma, atualizações). |
| **Configurações → Jogos** | Como um jogo começa quando é instalado: resolução, ampliação, qualidade, bordas, limite de FPS, FPS na tela, volume, idiomas e tamanho do menu. **X** aplica uma opção, ou todas, nos jogos que você marcar; o que você mudou à mão aparece como *seu ajuste* e começa desmarcado. |

As ferramentas trazem o próprio Python, então uma atualização do sistema do console não as quebra.

O builder e o menu dentro do jogo usam a fonte Lexend (SIL Open Font License, `builder/LEXEND-OFL.txt`); os jogos mantêm a deles.

**Versões novas do app.** O app procura ao abrir e mostra o que mudou; o progresso do download fica no canto superior direito. Um jogo aberto pelo próprio atalho da Steam também procura, e avisa por alguns segundos na parte de baixo da tela.

**Save de outro emulador.** Em *Saves*, na página do jogo, aparecem os que ele achar do Eden, do Citron, de outros derivados do yuzu e do Ryujinx, e *Importar de uma pasta* pega um de qualquer lugar. O save em uso é guardado antes, então dá para trazer de volta. O save do próprio console (o Mario Kart 8 Deluxe tem um) vem junto, e as cópias também passam a guardá-lo.

**Quando um jogo fecha sozinho.** O app diz o motivo em palavras simples (memória, placa de vídeo, driver, arquivo faltando, disco cheio…), oferece o que ajuda e abre o log do jogo no ponto do erro. Na página do jogo, fica em *Última partida*.

**Jogos que o app ainda não traz: os kits.** Além dos jogos que já conhece, o app lê a lista do projeto [Peanuts Kits](https://github.com/davdxpx/peanuts-kits) (mais de 500 jogos). Quando um jogo da sua pasta está lá, o kit dele (uns 400 KB: tabelas, sem dados do jogo e sem programa) é baixado sozinho, a assinatura é conferida, e o jogo aparece em *Para instalar* como os outros. O painel diz até onde ele foi jogado: neste chip, em outro chip, só se sabe que abre, ou ninguém testou ainda. Só precisa de internet nessa hora; *Configurações › Instalação › Kits de jogos novos* desliga.

**Filtro de tela, data e hora.** *Ajustes › Imagem* imita uma TV antiga ou a tela de um portátil, e também muda na hora pelo menu do jogo. *Ajustes › Jogo* escolhe a data e a hora que o jogo vê, sem mexer no relógio do console.

**DLC e versões novas.** Ponha os arquivos na pasta de updates/DLC e abra *Instalar → Atualizações*. Uma DLC nova, ou uma versão mais nova dela, entra sozinha: o jogo não é refeito, e só os shaders da DLC são traduzidos. Se um arquivo estiver ruim, os outros entram mesmo assim. A versão nova de um jogo vai para a mesma pasta, então o save, os ajustes, a DLC, os mods e o atalho da Steam continuam; antes, uma cópia do save é guardada.

O host de um jogo só é recompilado sozinho quando não roda mais; fora isso, a página do jogo oferece a atualização.

## Para desenvolvedores

`builder/` é o app (`build.sh`), `host/` compila um `nxhost` por jogo (`build_host.sh`, mais o patch do host Linux),
`appimage/` gera os arquivos da release (`make_python.sh` e `make_jre.sh` uma vez, depois `make_appimage.sh`, `make_tools.sh`, `make_complete.sh`).
Para lançar: aumente `NXB_VERSION` em `builder/nxb.c` e anexe `peanuts-native-complete.AppImage` e
`peanuts-tools.tar.zst` a uma release nova aqui.
O patch (`host/peanuts-native-linux.patch`) se aplica sobre o igawa6/peanuts-native `bea51f35` (0.2.3.1, 25/12/2026).

Créditos: o port, os perfis dos jogos e o host são do [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native).
Este repositório acrescenta o app para ARM Linux, as mudanças do host para Linux e o empacotamento.
