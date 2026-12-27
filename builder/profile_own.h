// "Deste jogo" (This game): what a game's profile (<pack>/game.tsv) sets up for it, for the builder's game settings and the in-game menu. The same file is in both:
// builder/profile_own.h and engine/host/plat/profile_own.h, byte for byte (builder/build.sh compares them)
#ifndef PEANUTS_PROFILE_OWN_H
#define PEANUTS_PROFILE_OWN_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The names of the profiles' own options in Portuguese (the profiles are written in English). One that is not here yet is shown as the profile wrote it
static const struct { const char *en, *pt, *help; } OWN_PT[] = {
    {"Fixed docked resolution", "Resolução fixa", "O jogo nunca baixa a resolução. Serve para a imagem não ficar dobrada depois do elevador ou de trocar de sala. Usa mais a GPU."},
    {"Object flicker fix", "Corrigir objetos piscando", "Evita que personagens e inimigos sumam por um instante."},
    {"Road tiles fix", "Corrigir quadrados na rua", "As ruas aparecem sem quadrados cinza."},
    {"Road markings fix", "Corrigir manchas na rua", "As marcas da rua aparecem sem blocos escuros. Só no driver Turnip."},
    {"Decal blinking fix", "Corrigir marcas piscando", "As marcas da rua param de piscar."},
    {"Present without CPU wait", "Não esperar o processador", "Cada quadro vai para a tela sem o processador esperar por ele. Mais rápido no aparelho testado, com Adreno 650."},
    {"Arena lighting fix", "Corrigir luz da arena", "Prepara as texturas antes, para a luz da arena não sair errada."},
    {"Offline MyCAREER", "MyCAREER sem internet", "Joga o MyCAREER sem conexão: o jogador, o draft e os jogos da temporada. The City, MyTEAM e os prêmios online ficam desligados."},
    {"GPU hang fix", "Corrigir travamento da GPU", "Para o jogo não parar com o aviso de que o driver da GPU não responde. Só no driver Turnip."},
    {"Bloom and water flash fix", "Corrigir clarões", "Evita clarões brancos na água e nos efeitos. Só no driver Turnip."},
    {"Water blink fix", "Corrigir água piscando", "A água para de piscar, como nas fontes do Somniel. Usa um pouco mais a GPU. Só no driver Turnip."},
    {"GPU timing for dynamic resolution", "Resolução dinâmica", "O jogo mede a GPU e baixa a resolução quando ela não dá conta."},
    {"No occlusion queries", "Não testar objetos escondidos", "Desenha tudo sem testar antes o que está escondido. Mais rápido no aparelho testado, com Adreno 740."},
    {"No shader preambles", "Shaders mais simples", "Tira uma etapa dos shaders que custa mais do que ajuda neste jogo. Só no driver Turnip."},
    // the kits' games (builder/kits.c)
    {"Fewer memory maps", "Menos mapas de memória", "Deixa a memória do jogo em um bloco só, para sessões longas não chegarem no limite do sistema. Ninguém testou ainda. Vale no próximo início do jogo."},
    {"Steady videos", "Vídeos firmes", "Mostra cada quadro do vídeo só quando o jogo termina de desenhar, para vídeos que tremem ou rasgam. Ninguém testou ainda. Desligue se os vídeos ficarem lentos."},
    {"Black texture fix", "Corrigir texturas pretas", "Para paredes e objetos que ficam pretos: a textura ampliada guarda os detalhes que chegam depois. Ninguém testou ainda. Vale no próximo início do jogo."},
    {"Prepare shaders from gameplay", "Preparar só os shaders usados", "Prepara os shaders vistos no jogo em vez de todos, para não faltar memória ao abrir. Um efeito novo pode dar uma pausa na primeira vez. Vale no próximo início do jogo."},
    {"Screen image fix", "Corrigir tela piscando", "Para uma imagem que pisca. Já vem ligado neste jogo. Vale no próximo início do jogo."},
    {"Compressed texture fix", "Corrigir texturas borradas", "Para texturas borradas ou com chuvisco. Ninguém testou ainda. Vale no próximo início do jogo."},
    {"Meter bar fix", "Corrigir fundo das barras", "Para um fundo preto ou piscando atrás das barras de baixo. Já vem ligado neste jogo. Vale no próximo início do jogo."},
    {"Host command overflow", "Comandos do jogo na memória do host", "Guarda os comandos fixos do jogo na memória do host quando eles não cabem no espaço deles. Vale no próximo início do jogo."},
    {"Clock answer without internet", "Relógio sem internet", "Para um jogo que para em \"Updating Game Data...\": ele recebe a hora do aparelho quando pede a da internet. Já vem ligado neste jogo. Vale no próximo início do jogo."},
};
static const char *own_pt(const char *en) { for (size_t i = 0; i < sizeof OWN_PT / sizeof *OWN_PT; i++) if (!strcmp(OWN_PT[i].en, en)) return OWN_PT[i].pt; return en; }
static const char *own_pt_help(const char *en, const char *help) { for (size_t i = 0; i < sizeof OWN_PT / sizeof *OWN_PT; i++) if (!strcmp(OWN_PT[i].en, en)) return OWN_PT[i].help; return help; }

// The frame rate and the console mode a start without the player's choice has. The order is plat_linux.c fps_env's: the reviewed FPSLocker rows, the present pacing,
// the modes, then the frame step's target under the profile's limit
typedef struct { char modes[64]; int target, limit, rows, owned, present, decouple, handheld; } own_t;
static void own_row(own_t *w, char *const *c, int k) {   // a row of game.tsv, cut at its tabs
    if (k < 1) return;
    if (!strcmp(c[0], "fps_owned_default")) w->owned = 1;
    else if (!strcmp(c[0], "fps_limit_present")) w->present = k < 2 || strcmp(c[1], "0");
    else if (!strcmp(c[0], "fps_decouple")) w->decouple = 1;
    else if (k >= 5 && (!strcmp(c[0], "fpslocker") || !strcmp(c[0], "fps_memory") || !strcmp(c[0], "fpslocker_plan") || !strcmp(c[0], "fps_plan") || !strcmp(c[0], "fps_plan_120"))) w->rows++;
    else if (k < 2) return;
    else if (!strcmp(c[0], "fps_target")) w->target = atoi(c[1]);
    else if (!strcmp(c[0], "fps_limit")) w->limit = atoi(c[1]);
    else if (!strcmp(c[0], "fps_modes")) snprintf(w->modes, sizeof w->modes, "%s", c[1]);
    else if (!strcmp(c[0], "op_mode")) w->handheld = !strcmp(c[1], "handheld");
}
static int own_fps(const own_t *w) {   // the profile's rate: 0 the game's own, -1 the profile says nothing the player can change
    if (w->rows || (w->present && w->limit <= 0 && !w->decouple)) return w->owned ? 0 : w->limit > 0 ? w->limit : 60;
    if (!w->modes[0] && w->target <= 0) return -1;
    return w->target > 0 ? (w->limit > 0 && w->limit < w->target ? w->limit : w->target) : w->limit > 0 ? w->limit : 0;
}
// The cap's choices with the profile's rate as the empty one ("30 fps|30 fps=;60 fps|60 fps=60"), lowest first; same: the value that means the same as the empty one.
// 0 when there is nothing to choose
static int own_fps_choices(const own_t *w, char *out, size_t n, char *same, size_t sn) {
    int p = own_fps(w), v[10], nv = 0; if (p < 0) return 0;
    char m[64]; snprintf(m, sizeof m, "%s", w->modes[0] ? w->modes : "30,60");
    for (char *sv = NULL, *t = strtok_r(m, ",", &sv); t && nv < 9; t = strtok_r(NULL, ",", &sv)) if (atoi(t) > 0) v[nv++] = atoi(t);
    int in = 0; for (int i = 0; i < nv; i++) in |= v[i] == p;
    if (!in) v[nv++] = p;
    for (int i = 1; i < nv; i++) for (int j = i; j > 0 && v[j - 1] > v[j]; j--) { int t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
    size_t o = 0; out[0] = 0;
    for (int i = 0; i < nv && o < n; i++) {
        char val[16]; snprintf(val, sizeof val, "%d", v[i]);
        if (v[i]) o += (size_t)snprintf(out + o, n - o, "%s%d fps|%d fps=%s", i ? ";" : "", v[i], v[i], v[i] == p ? "" : val);
        else o += (size_t)snprintf(out + o, n - o, "%sDo jogo|Game's own=", i ? ";" : "");
    }
    snprintf(same, sn, "%d", p);
    return nv > 1;
}
#endif
