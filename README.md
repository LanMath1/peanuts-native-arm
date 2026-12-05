# Peanuts Native - Arm Linux Builder (ArmadaOS/Pocknix)

**English** · [Português](#português)

A controller-friendly app to install and play Nintendo Switch games ported by
[peanuts-native](https://github.com/igawa6/peanuts-native) on ARM Linux handhelds, right from Steam's Game Mode.

Made for and tested on:

- **AYN Odin 3** with **ArmadaOS**
- **AYN Odin 2** with **Pocknix**

> You need your own game dumps (`.nsp`, `.xci`, `.nsz`, `.xcz`) and your own `prod.keys`. Nothing is downloaded for you.

## 1. Download

Get the latest version from the **[Releases page](https://github.com/LanMath1/peanuts-native-arm-downloads/releases/latest)**. There are two files; you only need one:

| File | Size | When to use it |
|---|---|---|
| `peanuts-native-lite.AppImage` | under 1 MB | You have internet on the device. The app downloads its tools (about 450 MB) the first time it opens. |
| `peanuts-native-complete.AppImage` | about 450 MB | No internet on the device, or you want everything in one file. |

## 2. Put it in Steam

1. Copy the AppImage to the device, for example into your home folder.
2. In **Desktop Mode**: right-click the file → *Properties* → *Permissions* → tick **"Allow executing as program"**
   (or run `chmod +x peanuts-native-*.AppImage` in a terminal).
3. Open Steam → **Games** → **Add a Non-Steam Game** → pick the AppImage.
4. Go back to **Game Mode** and start **Peanuts Native** from your library.

The first start sets up the tools in `~/.local/share/peanuts` (about 2 GB) with a progress screen. If it fails,
the screen shows why; press **A** to try again or **B** to skip.

## 3. First setup (the wizard)

The app walks you through it the first time:

1. **Language**.
2. **prod.keys**: where your keys file is.
3. **Games folder**: where your dumps are (sub-folders are scanned too).
4. **Updates and DLC folder**: can be the same folder.
5. **Where to install**: internal storage or the SD card.
6. **Controller**: detects your controller and picks the button layout (**Nintendo** by default, or **Xbox**).

You can change all of this later in **Settings**. Folder pickers work with the controller: places on the left,
folders on the right, **X** uses the current folder. In Desktop Mode the system's own file window opens instead.

## 4. Install a game

1. Open the **Install** tab (**LB / RB** switch tabs).
2. Each game shows its version, its update and whether it is **supported**. Filter with **LT / RT**.
3. Press **A** to add a game to the queue. In the panel on the right you can choose to install
   **with or without the update**, or **ignore the compatibility check** (it may not work).
4. Start the queue. Building takes a while (minutes to more than an hour, depending on the game).
   Press **Select** to turn the screen off while it builds; any button turns it back on.

## 5. Play

- **Library**: pick a game and press **A** to play. **X** opens the game's page (settings, saves, copy/move, remove).
- **In game**: press **Start + Select** together for the in-game menu (graphics, controls, the game's own options).
- **Steam shortcuts**: on the library, press **Start** to add **all** your games to Steam at once (games already
  there are skipped). Restart Steam to see them. Each game can also be added from its page.

## 6. Keeping things up to date

- **Games**: when a game's profile or the tools change, the library shows **"Update"** or **"Old host"**.
  An old host is rebuilt by itself. For "Update", open the game and choose **Update the game**.
  If a game ever refuses to start, the app tells you to update it.
- **The app**: **Settings → System → App updates** checks this page for a new version, downloads it,
  keeps the old file as `.prev` and restarts. New build tools are offered there too when a release has them.

## Help

| Problem | What to do |
|---|---|
| The app does not open from Steam | Make sure the AppImage is executable (step 2.2). The footer shows `nxb <version> · <file name>`, so you can check which file Steam opens. |
| "Tools missing" | **Settings → System → Build tools**, press **A** to install again. The log is in `~/.local/share/peanuts/install.log`. |
| A game failed to install | **Settings → System → Last installation log** shows the error. |
| Buttons feel swapped | **Settings → Controls → Button mapping**: choose Nintendo or Xbox, or map each button. |

## For developers

```
builder/   the app (nxb.c, ui.c) and its build script (build.sh)
host/      build_host.sh (one nxhost per game), link7.sh, game_status.py, the Linux host patch
appimage/  make_appimage.sh, make_tools.sh, make_complete.sh, make_lite.sh
```

Build the app with `builder/build.sh`. The host is built per game from the `peanuts-native` sources plus
`host/peanuts-native-linux.patch` and the toolchain in `peanuts-port` (`PEANUTS_ROOT` points to them).
To publish a version: raise `NXB_VERSION` in `builder/nxb.c`, run the `appimage/make_*.sh` scripts and attach
`peanuts-native-lite.AppImage`, `peanuts-native-complete.AppImage` and (when the tools changed)
`peanuts-tools.tar.zst` to a new release in
[peanuts-native-arm-downloads](https://github.com/LanMath1/peanuts-native-arm-downloads/releases).

## Credits

The port, the game profiles and the host are from the upstream project
[igawa6/peanuts-native](https://github.com/igawa6/peanuts-native). This repository only adds the ARM Linux app,
the Linux host changes and the packaging.

---

# Português

[English](#peanuts-native---arm-linux-builder-armadaospocknix) · **Português**

Um app feito para o controle, que instala e roda jogos de Nintendo Switch portados pelo
[peanuts-native](https://github.com/igawa6/peanuts-native) em portáteis ARM com Linux, direto do Modo Jogo da Steam.

Feito e testado em:

- **AYN Odin 3** com **ArmadaOS**
- **AYN Odin 2** com **Pocknix**

> Você precisa dos seus próprios dumps (`.nsp`, `.xci`, `.nsz`, `.xcz`) e do seu próprio `prod.keys`. Nada disso é baixado pelo app.

## 1. Baixar

Pegue a versão mais nova na **[página de Releases](https://github.com/LanMath1/peanuts-native-arm-downloads/releases/latest)**. São dois arquivos; você só precisa de um:

| Arquivo | Tamanho | Quando usar |
|---|---|---|
| `peanuts-native-lite.AppImage` | menos de 1 MB | O aparelho tem internet. O app baixa as ferramentas (cerca de 450 MB) na primeira vez que abre. |
| `peanuts-native-complete.AppImage` | cerca de 450 MB | Sem internet no aparelho, ou para ter tudo em um arquivo só. |

## 2. Colocar na Steam

1. Copie o AppImage para o aparelho, por exemplo para a sua pasta pessoal.
2. No **Modo Desktop**: botão direito no arquivo → *Propriedades* → *Permissões* → marque
   **"Permitir executar como programa"** (ou rode `chmod +x peanuts-native-*.AppImage` num terminal).
3. Abra a Steam → **Jogos** → **Adicionar um jogo não Steam** → escolha o AppImage.
4. Volte ao **Modo Jogo** e abra o **Peanuts Native** pela biblioteca.

Na primeira vez, as ferramentas são instaladas em `~/.local/share/peanuts` (cerca de 2 GB), com tela de progresso.
Se der erro, a tela mostra o motivo; **A** tenta de novo e **B** pula.

## 3. Primeira configuração (o assistente)

O app guia você na primeira vez:

1. **Idioma**.
2. **prod.keys**: onde está o seu arquivo de chaves.
3. **Pasta dos jogos**: onde estão os dumps (as subpastas também são lidas).
4. **Pasta de updates e DLCs**: pode ser a mesma pasta.
5. **Onde instalar**: memória interna ou cartão SD.
6. **Controle**: detecta o seu controle e escolhe o layout dos botões (**Nintendo** por padrão, ou **Xbox**).

Tudo isso pode ser mudado depois em **Configurações**. A escolha de pastas funciona no controle: locais à esquerda,
pastas à direita, **X** usa a pasta atual. No Modo Desktop abre a janela de arquivos do próprio sistema.

## 4. Instalar um jogo

1. Abra a aba **Instalar** (**LB / RB** trocam de aba).
2. Cada jogo mostra a versão, o update e se é **suportado**. Filtre com **LT / RT**.
3. **A** coloca o jogo na fila. No painel da direita dá para instalar **com ou sem o update**, ou
   **ignorar a verificação de compatibilidade** (pode não funcionar).
4. Inicie a fila. A compilação demora (de minutos a mais de uma hora, conforme o jogo).
   **Select** apaga a tela durante a compilação; qualquer botão acende de novo.

## 5. Jogar

- **Biblioteca**: escolha o jogo e aperte **A**. **X** abre a página do jogo (configurações, saves, copiar/mover, remover).
- **Dentro do jogo**: **Start + Select** juntos abrem o menu do jogo (gráficos, controles, opções do próprio jogo).
- **Atalhos na Steam**: na biblioteca, **Start** adiciona **todos** os jogos à Steam de uma vez (os que já estão lá
  são pulados). Reinicie a Steam para vê-los. Também dá para adicionar um jogo pela página dele.

## 6. Mantendo tudo atualizado

- **Jogos**: quando o perfil de um jogo ou as ferramentas mudam, a biblioteca mostra **"Atualizar"** ou **"Host antigo"**.
  O host antigo é recompilado sozinho. Para "Atualizar", abra o jogo e escolha **Atualizar o jogo**.
  Se um jogo se recusar a abrir, o app avisa que ele precisa ser atualizado.
- **O app**: **Configurações → Sistema → Atualizações do app** procura uma versão nova aqui, baixa, guarda o arquivo
  antigo como `.prev` e reinicia. Quando uma versão traz ferramentas novas, elas também são oferecidas ali.

## Ajuda

| Problema | O que fazer |
|---|---|
| O app não abre pela Steam | Confira se o AppImage pode ser executado (passo 2.2). O rodapé mostra `nxb <versão> · <nome do arquivo>`, para conferir qual arquivo a Steam abre. |
| "Ferramentas ausentes" | **Configurações → Sistema → Ferramentas de build**, **A** instala de novo. O log fica em `~/.local/share/peanuts/install.log`. |
| A instalação de um jogo falhou | **Configurações → Sistema → Log da última instalação** mostra o erro. |
| Botões parecem trocados | **Configurações → Controles → Mapeamento de botões**: escolha Nintendo ou Xbox, ou mapeie botão por botão. |

## Para desenvolvedores

```
builder/   o app (nxb.c, ui.c) e o script que o compila (build.sh)
host/      build_host.sh (um nxhost por jogo), link7.sh, game_status.py, o patch do host Linux
appimage/  make_appimage.sh, make_tools.sh, make_complete.sh, make_lite.sh
```

Compile o app com `builder/build.sh`. O host é compilado por jogo a partir das fontes do `peanuts-native` com o
`host/peanuts-native-linux.patch` e a toolchain do `peanuts-port` (`PEANUTS_ROOT` aponta para eles).
Para publicar uma versão: aumente `NXB_VERSION` em `builder/nxb.c`, rode os scripts `appimage/make_*.sh` e anexe
`peanuts-native-lite.AppImage`, `peanuts-native-complete.AppImage` e (quando as ferramentas mudarem)
`peanuts-tools.tar.zst` a uma release nova em
[peanuts-native-arm-downloads](https://github.com/LanMath1/peanuts-native-arm-downloads/releases).

## Créditos

O port, os perfis dos jogos e o host são do projeto original
[igawa6/peanuts-native](https://github.com/igawa6/peanuts-native). Este repositório só acrescenta o app para ARM Linux,
as mudanças do host para Linux e o empacotamento.
