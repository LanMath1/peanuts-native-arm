# Estado do desenvolvimento

Versão 0.2.10 (em teste), sobre o igawa6/peanuts-native 0.2.3.1 (`bea51f35`, 25/12/2026). Vindo da 0.2.9, os jogos instalados só
trocam o host (o app faz sozinho); nenhum precisa ser refeito. Testados no Odin 2, dentro da partida: Tears of the Kingdom, Breath of the Wild, Mario Kart 8 Deluxe,
Luigi's Mansion 3, Kirby and the Forgotten Land (também a primeira abertura) e Super Mario Odyssey; Bayonetta 3 até as cenas do começo.

## Validado

- 20 jogos instalados abrem no AYN Odin 2 (Pocknix), entre eles Tears of the Kingdom, Breath of the Wild, Link's Awakening,
  Mario Kart 8 Deluxe, Bayonetta 3 e Luigi's Mansion 3.
- AppImage completo: traz as ferramentas de build dentro e instala sem internet na primeira execução. O AppImage leve não é mais publicado.
- Troca de versão pelo próprio app: baixa o AppImage novo, instala as ferramentas novas e atualiza o host dos jogos.
- DLC e versões novas de um jogo entram na pasta que já existe, com save, ajustes, mods e atalho da Steam.
- Atalhos de cada jogo na Steam, sem reiniciar (0.2.9): o app pede à Steam aberta pela porta que o Pocknix e o ArmadaOS já deixam aberta.
- Reiniciar pelo menu do jogo passa pelo `run.sh`.
- 0.2.9, testado no Odin 2 e no Odin 3 em cópias dos jogos: filtro de tela (cinco tipos, na hora), data e hora que o jogo vê (Breath of the
  Wild salva com a data escolhida), sensibilidade do giroscópio, save importado de pastas no formato do Eden (Breath of the Wild, Mario Kart 8 Deluxe com o
  save do console) e do Ryujinx (Luigi's Mansion 3), e o motivo de um jogo ter fechado sozinho (queda, arquivo estragado, driver que não abre).
- 0.2.9: kits de jogos novos (`.pnk`, do projeto Peanuts Kits). Conferido no Odin 2: a lista e os 231 kits de jogos que o app não tinha (o do Spyro
  Reignited Trilogy pede um conserto dos vídeos, que está no host) baixam, passam na assinatura e geram o perfil do host. O Mario Kart 8 Deluxe, com o
  perfil do app retirado, foi instalado só com o kit (4 min 35 s) e jogado em corrida, 45 a 57 fps.
  Jogos novos conferidos no Odin 2, só com o kit: GRIS, Salt and Sanctuary e Minecraft Dungeons (60 fps, personagem anda e responde; Minecraft Dungeons
  também no inventário, 57 fps). O Spyro Reignited Trilogy roda a 30 fps, com os vídeos
  certos; jogado até soltar o primeiro dragão. Princess Peach: Showtime! a 30 fps, andando pelo teatro. Bravely Default II, 50 a 60 fps, até o prólogo. HOT WHEELS UNLEASHED 2 (update 1.0.9), 60 fps até a tela de título.
  No Odin 3 (ArmadaOS com Python 3.15), numa instalação do zero: Salt and Sanctuary e Minecraft Dungeons a 60 fps. Vindo da 0.2.8: Mario Kart 8 Deluxe e Luigi's
  Mansion 3 a 60 fps.
- 0.2.9: uma instalação que falha diz qual arquivo está danificado ou incompleto, e cada jogo da fila mostra o seu próprio motivo; o tempo previsto conta os shaders do perfil (Hot Wheels: 6 min previstos, 7 min 21 s).
- 0.2.10, conferido no Odin 2 com toques simulados: toque dentro dos jogos (Bayonetta 2, da abertura ao menu), no menu do
  jogo, na tela de preparar shaders e na caixa de texto. O jogo só lê toque em 720p (modo portátil), como no Switch. Falta conferir com o dedo, no Modo Jogo.
- 0.2.10: as ferramentas da versão nova entram sozinhas na abertura, sem pergunta; e o app avisa quando a DLC da pasta é de outra edição do jogo.
- 0.2.10 no Odin 3, com toques simulados: vindo da 0.2.9, as ferramentas e os hosts de cinco jogos entraram sozinhos, e Luigi's Mansion 3 e Mario Kart 8 Deluxe
  abriram a 58 a 60 fps; do zero, o Mario Kart 8 Deluxe foi instalado em 2 min 15 s e abriu. A tela da primeira abertura, que saía preta, aparece.

## Pendências conhecidas

- Mais de ~35 mods ligados juntos em um jogo (limite do host).
- Fontes e dados do firmware do Switch (opcional).
- Kirby and the Forgotten Land pode fechar logo depois de "Continue" (aberto também no projeto original).
- O AppImage depende do runtime oficial (squashfs gzip/xz; o runtime antigo não lê zstd).
