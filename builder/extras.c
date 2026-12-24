// Included by ui.c: a save brought from another emulator, why a game closed by itself, and the date and time a game sees.

#include <glob.h>

// ------------------------------------------------------------------ saves of other emulators (Saves › Import)
// yuzu and what came from it keep [nand/]user/save/0000000000000000/<user, 32 hex digits>/<title ID>/ (the all-zero user's is the console's own save);
// Ryujinx keeps bis/user/save/<number>/, whose ExtraData0 starts with the title ID, and the files in its folder 0. As the Android app (dev.peanuts.app.EmulatorSave)
// it takes the players' saves; the console's own goes along when the game has one of its own here (save_device, hle_fs.c h_fs_MountDeviceSave: Mario Kart 8 Deluxe)
typedef struct { char dir[1100], dev[1100], who[80]; int files; long long bytes; time_t at; } esave_t;
static esave_t es[24]; static int nes, es_picked; static char es_for[700];   // the ones found for the game es_for; es_picked: in a folder the player chose, not in the known places
enum { ES_FILES = 5000 }; static const long long ES_BYTES = 1ll << 30;   // more than this is no save: a wrong folder
static int es_junk(const char *n) { return !strncmp(n, ".yuzu_save_size", 15) || !strcmp(n, ".DS_Store") || !strcmp(n, "Thumbs.db"); }   // the emulator's or the system's, not the game's
static void es_measure(const char *dir, esave_t *s, int depth) {
    DIR *d = depth < 12 && s->files <= ES_FILES && s->bytes <= ES_BYTES ? opendir(dir) : NULL; if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && s->files <= ES_FILES) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || es_junk(e->d_name)) continue;
        char p[1400]; struct stat st; snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (lstat(p, &st)) continue;
        if (S_ISDIR(st.st_mode)) es_measure(p, s, depth + 1);
        else if (S_ISREG(st.st_mode)) { s->files++; s->bytes += st.st_size; if (st.st_mtime > s->at) s->at = st.st_mtime; }
    }
    closedir(d);
}
static void es_size(long long b, char *o, size_t n) { if (b < 1 << 20) snprintf(o, n, "%lld KB", (b + 1023) >> 10); else size_text(b, o, n); }   // most saves are small
static int hexname(const char *n, size_t len) { return strlen(n) == len && strspn(n, "0123456789abcdefABCDEF") == len; }
static int all0(const char *s) { return s[strspn(s, "0")] == 0; }
static esave_t *es_add(const char *dir, const char *who) {
    if (nes >= (int)(sizeof es / sizeof *es)) return NULL;
    char real[PATH_MAX]; if (!realpath(dir, real) || strlen(real) >= sizeof es[0].dir) return NULL;   // the same folder by two ways (EmuDeck's links) counts once
    for (int i = 0; i < nes; i++) if (!strcmp(es[i].dir, real)) return NULL;
    esave_t *s = &es[nes]; memset(s, 0, sizeof *s); snprintf(s->dir, sizeof s->dir, "%s", real); es_measure(real, s, 0);
    if (!s->files || s->files > ES_FILES || s->bytes > ES_BYTES) return NULL;
    snprintf(s->who, sizeof s->who, "%s", who); nes++; return s;
}
// this title's folders under d. others: the folders of other games on the way; dev: the console's own save of this one
static void es_walk(const char *d, const char *tid, const char *user, const char *who, int depth, int *others, char *dev, size_t dn) {
    DIR *h = depth < 6 ? opendir(d) : NULL; if (!h) return;
    struct dirent *e;
    while ((e = readdir(h))) {
        const char *n = e->d_name; char p[1300]; snprintf(p, sizeof p, "%s/%s", d, n);
        if (n[0] == '.' || !is_dir(p)) continue;
        if (!strcasecmp(n, tid)) { if (user[0] && all0(user)) snprintf(dev, dn, "%s", p); else es_add(p, who); }
        else if (hexname(n, 16) && !all0(n)) (*others)++;
        else if (hexname(n, 16) || hexname(n, 32) || !strcasecmp(n, "nand") || !strcasecmp(n, "user") || !strcasecmp(n, "save") || !strcasecmp(n, "saves"))
            es_walk(p, tid, hexname(n, 32) ? n : user, who, depth + 1, others, dev, dn);
    }
    closedir(h);
}
// Ryujinx's: d is .../user/save. ExtraData0 starts with the save's attributes: the title ID, the user (16 bytes), an ID, and at 0x20 its kind (1 a player's, 3 the console's)
static void es_ryu(const char *d, const char *tid, const char *who, int *others, char *dev, size_t dn) {
    DIR *h = opendir(d); if (!h) return;
    struct dirent *e; unsigned long long want = strtoull(tid, NULL, 16);
    while ((e = readdir(h))) {
        if (!hexname(e->d_name, 16)) continue;
        char p[1300]; unsigned char b[0x28]; FILE *f = NULL; unsigned long long id = 0;
        for (int k = 0; k < 2 && !f; k++) { snprintf(p, sizeof p, "%s/%s/ExtraData%d", d, e->d_name, k); f = fopen(p, "rb"); }
        if (!f) continue;
        int ok = fread(b, 1, sizeof b, f) == sizeof b; fclose(f); if (!ok) continue;
        for (int i = 7; i >= 0; i--) id = id << 8 | b[i];
        if (id != want) { (*others)++; continue; }
        for (int k = 0; k < 2; k++) {   // 0 holds what was committed, 1 the copy being written
            snprintf(p, sizeof p, "%s/%s/%d", d, e->d_name, k); if (!is_dir(p)) continue;
            if (b[0x20] == 3) { snprintf(dev, dn, "%s", p); break; }
            if (b[0x20] == 1 && es_add(p, who)) break;
        }
    }
    closedir(h);
}
static int es_cmp(const void *a, const void *b) { const esave_t *x = a, *y = b; return x->at < y->at ? 1 : x->at > y->at ? -1 : 0; }
static void es_done(int from, const char *dev) { for (int i = from; i < nes; i++) snprintf(es[i].dev, sizeof es[i].dev, "%s", dev); }
static void es_scan(const game_t *g) {   // the known places: ~/.local/share, Flatpak's, EmuDeck's, and the folder an emulator's settings name
    static const struct { const char *dir, *name; } Y[] = {{"eden", "Eden"}, {"citron", "Citron"}, {"torzu", "Torzu"}, {"sudachi", "Sudachi"}, {"suyu", "Suyu"}, {"yuzu", "yuzu"}};
    snprintf(es_for, sizeof es_for, "%s", g->dir); nes = 0; es_picked = 0;
    char tid[17], p[1300]; snprintf(tid, sizeof tid, "%.16s", g->tid); if (!hexname(tid, 16)) return;
    glob_t gl;
    for (size_t i = 0; i < sizeof Y / sizeof *Y; i++) {
        int others = 0, from = nes; char dev[1100] = "", root[8][1200]; int nr = 0;
        snprintf(root[nr++], 1200, "%s/.local/share/%s/nand", g_home, Y[i].dir); snprintf(root[nr++], 1200, "%s/Emulation/storage/%s/nand", g_home, Y[i].dir);
        snprintf(root[nr++], 1200, "%s/Emulation/saves/%s/saves", g_home, Y[i].dir);
        snprintf(p, sizeof p, "%s/.var/app/*/data/%s/nand", g_home, Y[i].dir);
        if (!glob(p, 0, NULL, &gl)) { for (size_t k = 0; k < gl.gl_pathc && nr < 7; k++) snprintf(root[nr++], 1200, "%s", gl.gl_pathv[k]); } globfree(&gl);
        snprintf(p, sizeof p, "%s/.config/%s/qt-config.ini", g_home, Y[i].dir); FILE *f = fopen(p, "r"); char ln[1400];
        while (f && fgets(ln, sizeof ln, f)) if (!strncmp(ln, "nand_directory=", 15)) { ln[strcspn(ln, "\r\n")] = 0; char *v = ln + 15; if (*v == '"') { v++; v[strcspn(v, "\"")] = 0; } if (*v && nr < 8) snprintf(root[nr++], 1200, "%.1190s", v); break; }
        if (f) fclose(f);
        for (int k = 0; k < nr; k++) es_walk(root[k], tid, "", Y[i].name, 0, &others, dev, sizeof dev);
        es_done(from, dev);
    }
    const char *const R[] = {"%s/.config/Ryujinx/bis/user/save", "%s/.var/app/*yujinx*/config/Ryujinx/bis/user/save", "%s/Emulation/saves/ryujinx/saves"};
    int others = 0, from = nes; char dev[1100] = "";
    for (size_t i = 0; i < sizeof R / sizeof *R; i++) { snprintf(p, sizeof p, R[i], g_home); if (!glob(p, 0, NULL, &gl)) for (size_t k = 0; k < gl.gl_pathc; k++) es_ryu(gl.gl_pathv[k], tid, "Ryujinx", &others, dev, sizeof dev); globfree(&gl); }
    es_done(from, dev);
    qsort(es, (size_t)nes, sizeof *es, es_cmp);
}
static int es_sel;   // the one asked about
static void es_yes(void) {
    game_t *g = gpage(); if (!g || !g->dir[0] || es_sel < 0 || es_sel >= nes || strcmp(es_for, g->dir)) return;
    if (job.pid > 0) { say_warn(L("Espere a tarefa atual terminar", "Wait for the current task to finish")); return; }
    static char src[1100], dev[1100]; char sd[1300]; snprintf(src, sizeof src, "%s", es[es_sel].dir);
    snprintf(sd, sizeof sd, "%s/save_device", g->dir); snprintf(dev, sizeof dev, "%s", is_dir(sd) ? es[es_sel].dev : "");
    save_keep(g, "import");   // the save of now, among the copies kept
    // copied beside the save first, with this game's settings.ini (the in-game menu's, which lives in there); only a whole copy takes the save's place
    char *argv[] = {"sh", "-c", "D=$1; S=$2; V=$3; T=\"$D/.save-restore\"; rm -rf \"$T\"; mkdir -p \"$T/save\" || exit 1\n"
        "if cp -r \"$S/.\" \"$T/save/\" && { [ -z \"$V\" ] || { mkdir \"$T/save_device\" && cp -r \"$V/.\" \"$T/save_device/\"; }; }; then\n"
        "  find \"$T\" -name '.yuzu_save_size*' -exec rm -f {} +; chmod -R u+rwX \"$T\"; rm -f \"$T/save/settings.ini\"; [ ! -f \"$D/save/settings.ini\" ] || cp -p \"$D/save/settings.ini\" \"$T/save/\"\n"
        SAVE_SWAP "else R=1; fi\nrm -rf \"$T\"; exit $R", "import", g->dir, src, dev, NULL};
    if (job_start(4, L("Importar save", "Import the save"), g->dir, g->save, argv)) fprintf(stderr, "nxb: save of %s from %s%s%s\n", g->tid, src, dev[0] ? " and " : "", dev);
}
static void es_ask(int i) {
    if (i < 0 || i >= nes) return;
    es_sel = i; static char q[300]; char w[80]; snprintf(w, sizeof w, "%s", es[i].who);
    if (w[0]) snprintf(q, sizeof q, L("Usar o save do %s neste jogo? O save de agora fica guardado em Cópias guardadas.", "Use %s's save in this game? The save of now is kept in Saved copies."), w);
    else snprintf(q, sizeof q, "%s", L("Usar esta pasta como o save deste jogo? O save de agora fica guardado em Cópias guardadas.", "Use this folder as this game's save? The save of now is kept in Saved copies."));
    ask(q, es_yes);
}
void ui_save_pick_done(const char *path) {   // the folder chosen: an emulator's (this game's save is looked for in it) or the save itself
    game_t *g = gpage(); if (!g || !g->dir[0]) return;
    char tid[17], dev[1100] = "", bn[300]; snprintf(tid, sizeof tid, "%.16s", g->tid); const char *b = strrchr(path, '/'); snprintf(bn, sizeof bn, "%s", b ? b + 1 : path);
    int others = 0; snprintf(es_for, sizeof es_for, "%s", g->dir); nes = 0; es_picked = 1;
    es_walk(path, tid, hexname(bn, 32) ? bn : "", "", 0, &others, dev, sizeof dev);
    if (!nes) { es_ryu(path, tid, "", &others, dev, sizeof dev); char p[1300]; const char *const S[] = {"bis/user/save", "user/save", "save"}; for (int i = 0; i < 3 && !nes; i++) { snprintf(p, sizeof p, "%s/%s", path, S[i]); es_ryu(p, tid, "", &others, dev, sizeof dev); } }
    es_done(0, dev); qsort(es, (size_t)nes, sizeof *es, es_cmp);
    if (nes == 1) { es_ask(0); return; }
    if (nes > 1) { char s[200]; snprintf(s, sizeof s, L("%d saves deste jogo nessa pasta: escolha um na lista", "%d saves of this game in that folder: pick one from the list"), nes); say(s); return; }
    if (others || dev[0]) { es_for[0] = 0; say_err(others ? L("Essa pasta tem saves de outros jogos, e nenhum deste", "That folder has other games' saves, and none of this one") : L("Essa pasta só tem o save do console, não o de um jogador", "That folder only has the console's own save, not a player's")); return; }
    if (!strcmp(path, g->save) || !es_add(path, "")) { es_for[0] = 0; say_err(L("Essa pasta não parece ser um save", "That folder does not look like a save")); return; }
    es_ask(0);
}
static void es_when(const esave_t *s, char *o, size_t n) { struct tm t; localtime_r(&s->at, &t); char b[40]; strftime(b, sizeof b, "%Y-%m-%d_%H-%M-%S", &t); bk_when(b, o, n); }

// ------------------------------------------------------------------ why a game closed by itself
// The end of a run: its exit code (run.sh writes it in playtime.tsv too, for a game started from Steam) and the last lines of logs/last-run.log, read as the Android app does
// (packer/log_rules.tsv, dev.peanuts.app.ExitNotice): a plain sentence, what helps, and what A does about it
enum { EN_NONE, EN_GPU, EN_MEM, EN_KILL, EN_HANG, EN_FILE, EN_PACK, EN_DISK, EN_TODO, EN_CRASH, EN_OTHER, EN_DRV };
enum { EA_PLAY, EA_SOFT, EA_RAM, EA_MODS, EA_FILES, EA_DRIVER };
static struct { int on, kind, act, rc; char dir[700], name[256]; const char *what, *help, *lab; } rend;
static int log_tail(const char *dir, char *b, size_t n) {   // the last n - 1 bytes
    char p[1300]; snprintf(p, sizeof p, "%s/logs/last-run.log", dir); b[0] = 0;
    FILE *f = fopen(p, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); long sz = ftell(f), at = sz > (long)n - 1 ? sz - (long)n + 1 : 0; fseek(f, at, SEEK_SET);
    size_t r = fread(b, 1, n - 1, f); fclose(f); for (size_t i = 0; i < r; i++) if (!b[i]) b[i] = ' ';
    b[r] = 0; return 1;
}
static int run_bad(int rc) { return rc > 0 && rc != 78 && rc != 129 && rc != 130 && rc != 143; }   // 78: it has to be updated (said elsewhere); the others: ended from outside (Steam's Exit, the menu's Quit)
static int run_kind(const char *dir, int rc) {
    if (!run_bad(rc)) return EN_NONE;
    static char b[400000]; log_tail(dir, b, sizeof b);
    #define HAS(s_) (strstr(b, s_) != NULL)
    if (HAS("[RED] vk: vkCreateInstance ") || HAS("[RED] vk: vkCreateDevice ") || HAS("[RED] vk: no Vulkan physical device") || HAS("[RED] vk: no libvulkan.so")) return EN_DRV;   // vka_dev.c; the game goes on without a picture and crashes a little later
    if (HAS("GPU hang: ") || HAS("VK_ERROR_DEVICE_LOST") || HAS("device is lost") || HAS("evice lost") || HAS("] vk: GPU: fence ")) return EN_GPU;
    if (strcasestr(b, "out of memory") || HAS("bad_alloc") || HAS("VK_ERROR_OUT_OF_")) return EN_MEM;
    if (rc == 137) return EN_KILL;   // the kernel's or systemd-oomd's, almost always: the log ends with no reason
    if (HAS("No space left") || HAS("ENOSPC")) return EN_DISK;
    if (HAS("watchdog: no progress") || HAS("CRASH sig=14")) return EN_HANG;
    if (HAS("FATAL the game files ")) return EN_FILE;
    if (rc == 126 || rc == 127 || HAS("FATAL open ") || HAS("FATAL missing symbol") || HAS("its rewrite did not finish") || HAS("no shader library at")) return EN_PACK;
    if (HAS("CRASH sig=")) return HAS("FATAL ") && !HAS("FATAL game aborted") ? EN_TODO : EN_CRASH;
    if (HAS("] FATAL ")) return HAS("FATAL game aborted") ? EN_CRASH : EN_TODO;
    return rc > 128 ? EN_CRASH : EN_OTHER;
    #undef HAS
}
static int run_last(const char *dir) {   // the last run's exit code (playtime.tsv: start, seconds, code), -1 none
    char p[1300], b[300]; snprintf(p, sizeof p, "%s/playtime.tsv", dir); FILE *f = fopen(p, "rb"); if (!f) return -1;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, sz > 299 ? sz - 299 : 0, SEEK_SET); size_t r = fread(b, 1, sizeof b - 1, f); fclose(f); b[r] = 0;
    while (r && (b[r - 1] == '\n' || b[r - 1] == '\r')) b[--r] = 0;
    char *l = strrchr(b, '\n'); long at, secs; int rc; return sscanf(l ? l + 1 : b, "%ld\t%ld\t%d", &at, &secs, &rc) == 3 ? rc : -1;
}
static int env_on(const char *dir, const char *k) { char v[700]; env_peek(dir, k, v, sizeof v); return v[0] && strcmp(v, "0"); }
static void rend_fill(const game_t *g, int rc) {
    memset(&rend, 0, sizeof rend); rend.rc = rc; rend.kind = run_kind(g->dir, rc); snprintf(rend.dir, sizeof rend.dir, "%s", g->dir); pretty_name(g->name, rend.name, sizeof rend.name);
    int mods_on = env_on(g->dir, "DM_ROMFS_OVERLAY") || env_on(g->dir, "NXB_MOD_PACK") || env_on(g->dir, "DM_CHEATS");
    rend.act = EA_PLAY; rend.lab = L("Abrir de novo", "Open it again");
    switch (rend.kind) {
        case EN_GPU: rend.what = L("A placa de vídeo parou de responder.", "The graphics chip stopped answering.");
            if (ndrv < 0) drivers_scan();
            if (ndrv > 0) { rend.act = EA_DRIVER; rend.lab = L("Ver os drivers", "See the drivers"); rend.help = L("Se acontecer de novo, troque o driver de vídeo deste jogo em Ajustes › Avançado.", "If it happens again, change this game's video driver in Settings › Advanced."); }
            else rend.help = L("Abra o jogo de novo. Se continuar, reinicie o console.", "Open the game again. If it goes on, restart the console.");
            break;
        case EN_DRV: rend.what = L("O driver de vídeo não abriu.", "The video driver did not start.");
            if (env_on(g->dir, "VK_DRIVER_FILES") || env_on(g->dir, "VK_ICD_FILENAMES")) { rend.act = EA_DRIVER; rend.lab = L("Ver os drivers", "See the drivers"); rend.help = L("O driver escolhido para este jogo pode ter saído do console. Escolha outro em Ajustes › Avançado.", "The driver chosen for this game may be gone from the console. Pick another in Settings › Advanced."); }
            else rend.help = L("Reinicie o console. Se continuar, atualize o sistema.", "Restart the console. If it goes on, update the system.");
            break;
        case EN_MEM: case EN_KILL:
            rend.what = rend.kind == EN_MEM ? L("Faltou memória no console.", "The console ran out of memory.") : L("O sistema fechou o jogo. Quase sempre é falta de memória.", "The system closed the game. It is almost always short of memory.");
            if (!env_on(g->dir, "DM_VK_TEX_SOFT")) { rend.act = EA_SOFT; rend.lab = L("Ligar e abrir", "Turn on and open"); rend.help = L("Ligar as texturas leves costuma ajudar. A imagem fica um pouco menos nítida, só neste jogo.", "Light textures usually help. The picture gets a little softer, in this game only."); }
            else if (!env_on(g->dir, "DM_MEM_FILEBACK")) { rend.act = EA_RAM; rend.lab = L("Ligar e abrir", "Turn on and open"); rend.help = L("As texturas leves já estão ligadas. A economia de RAM guarda os shaders em disco, só neste jogo.", "Light textures are on already. The RAM saver keeps the shaders on disk, in this game only."); }
            else rend.help = L("Feche outros programas e tente a resolução 720p em Ajustes › Imagem.", "Close other programs, and try 720p in Settings › Picture.");
            break;
        case EN_HANG: rend.what = L("O jogo travou e foi fechado.", "The game froze and was closed."); rend.help = L("Abra de novo. Se travar sempre no mesmo lugar, guarde o log para relatar.", "Open it again. If it always freezes in the same place, keep the log to report it."); break;
        case EN_FILE: rend.what = L("O arquivo do jogo não foi encontrado ou está estragado.", "The game's file was not found, or it is damaged."); rend.help = L("Confira se o cartão está no lugar. Se estiver, refaça o jogo em Arquivos.", "Check that the card is in. If it is, make the game again in Files."); rend.act = EA_FILES; rend.lab = L("Arquivos", "Files"); break;
        case EN_PACK: rend.what = L("Falta uma parte do jogo instalado.", "A part of the installed game is missing."); rend.help = L("Refaça o jogo em Arquivos. O save continua.", "Make the game again in Files. The save stays."); rend.act = EA_FILES; rend.lab = L("Arquivos", "Files"); break;
        case EN_DISK: rend.what = L("Acabou o espaço livre.", "There is no free space left."); rend.help = L("Libere espaço e abra o jogo de novo.", "Free some space and open the game again."); break;
        case EN_TODO: rend.what = L("O jogo pediu algo que o Peanuts ainda não faz.", "The game asked for something Peanuts does not do yet."); rend.help = L("Veja se há uma versão nova do Peanuts. O log ajuda a relatar o problema.", "See whether there is a new Peanuts. The log helps to report the problem."); break;
        case EN_CRASH: rend.what = L("O jogo deu erro e fechou.", "The game had an error and closed."); rend.help = L("Abra de novo. Se fechar sempre no mesmo lugar, guarde o log para relatar.", "Open it again. If it always closes in the same place, keep the log to report it."); break;
        default: rend.what = L("O jogo fechou sem dizer por quê.", "The game closed without saying why."); rend.help = L("Abra de novo. Se continuar, o log pode mostrar o motivo.", "Open it again. If it goes on, the log may show the reason."); break;
    }
    if (mods_on && (rend.kind == EN_CRASH || rend.kind == EN_TODO || rend.kind == EN_HANG || rend.kind == EN_OTHER)) {
        rend.act = EA_MODS; rend.lab = L("Ver os mods", "See the mods"); rend.help = L("Há mods ou cheats ligados neste jogo. Desligue e teste sem eles.", "This game has mods or cheats on. Turn them off and try without them.");
    }
    if (rend.kind) fprintf(stderr, "nxb: %s closed by itself: code %d, kind %d\n", g->tid, rc, rend.kind);
}
static void run_ended(const game_t *g, int rc) { if (g->dir[0] && run_bad(rc)) { rend_fill(g, rc); rend.on = rend.kind != EN_NONE; msg_until = 0; } }
static void rend_draw(void) {
    const char *lab[3] = {rend.lab, L("Ver o log", "See the log"), L("Fechar", "Close")};
    int bw = 0; for (int i = 0; i < 3; i++) { int n = text_w(F_ROW, lab[i]) + 40 + 50; if (n > bw) bw = n; }   // the widest button's words: with large text the window grows with them
    int cw = 20, w = 3 * bw + 2 * cw + 100; if (w < 1240) w = 1240; if (w > DW - 120) w = DW - 120; bw = (w - 100 - 2 * cw) / 3;
    int tw = w - 210; char t[340]; snprintf(t, sizeof t, L("%s fechou sozinho", "%s closed by itself"), rend.name);
    int n1 = wrap_count(F_ROW, t, tw, 2), n2 = wrap_count(F_SMALL, rend.what, tw, 2), n3 = wrap_count(F_SMALL, rend.help, tw, 3);
    int h = 46 + n1 * lh(F_ROW) + 14 + (n2 + n3) * lh(F_SMALL) + 10 + 34 + kit_bh() + 46, x = (DW - w) / 2, y = (DH - h) / 2;
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0);
    rrect(x, y, w, h, 30, U_CARD);
    circle(x + 92, y + 86, 34, U_WARN); text_center(x + 92, y + 62, F_BIG, "!", U_BG);
    int tx = x + 160, cy = y + 46;
    cy += text_wrap(tx, cy + font_shift[F_ROW], F_ROW, t, U_TEXT, tw, lh(F_ROW), 2) + 14;
    cy += text_wrap(tx, cy + font_shift[F_SMALL], F_SMALL, rend.what, U_TEXT, tw, lh(F_SMALL), 2) + 10;
    text_wrap(tx, cy + font_shift[F_SMALL], F_SMALL, rend.help, U_DIM, tw, lh(F_SMALL), 3);
    int by = y + h - 46 - kit_bh(); static const char *const key[3] = {"A", "X", "B"}; static const int hp[3] = {HP_A, HP_X, HP_B};
    for (int i = 0; i < 3; i++) { int bx = x + 50 + i * (bw + cw); hit_pad(bx, by, bw, kit_bh(), hp[i]); kit_button(bx, by, bw, i ? KB_PLAIN : KB_MAIN, 0, key[i], lab[i]); }
    const char *hh[] = {"A", rend.lab, "X", L("Ver o log", "See the log"), "B", L("Fechar", "Close"), ""}; hints(hh);
}
static void rend_handle(void) {
    if (press_b()) { rend.on = 0; cache_clear(); return; }
    int gi = game_at(rend.dir);
    if (press_x()) { rend.on = 0; glog_open(rend.dir); return; }
    if (!press_a()) return;
    rend.on = 0; cache_clear(); if (gi < 0) return;
    game_t *g = &games[gi];
    switch (rend.act) {
        case EA_SOFT: case EA_RAM: {
            const char *k = rend.act == EA_SOFT ? "DM_VK_TEX_SOFT" : "DM_MEM_FILEBACK"; static kv_t kv[60]; char p[1300]; snprintf(p, sizeof p, "%s/game.env", g->dir);
            int n = kv_load(p, kv, 60); n = kv_set(kv, n, 60, k, "1"); kv_save(p, kv, n, 1, ENV_HEAD); fprintf(stderr, "nxb: %s: %s=1 (it closed by itself)\n", g->tid, k); }   // fall through
        case EA_PLAY: play_game(g); if (scr == SCR_GAME || scr == SCR_GAMESET) { g = gpage(); if (g) gs_load(g); } gsum_reset(); break;
        case EA_MODS: game_open(gi, GP_MODS); break;
        case EA_FILES: game_open(gi, GP_FILES); break;
        case EA_DRIVER: game_open(gi, GP_SET); gs_sel = 0; gs_pane = 0; gs_cat = GC_ADV; gs_filter(); go(SCR_GAMESET); break;
    }
}
// the game's log, on the log's screen: opened where it went wrong, up / down through the rest
static char glog_b[262144]; static int glog_top, glog_n, glog_from;
static void glog_open(const char *dir) {
    snprintf(glog_dir, sizeof glog_dir, "%s", dir); log_tail(dir, glog_b, sizeof glog_b); glog_from = scr; glog_n = 0; glog_top = -1; int at = -1;
    for (char *p = glog_b; *p;) { char *e = strchr(p, '\n'); size_t l = e ? (size_t)(e - p) : strlen(p); if (at < 0 && (memmem(p, l, "CRASH sig=", 10) || memmem(p, l, "FATAL ", 6) || memmem(p, l, "GPU hang", 8))) at = glog_n; glog_n++; if (!e) break; p = e + 1; }
    glog_top = at >= 0 ? at - 6 : glog_n; go(SCR_LOG);
}
static void glog_draw(void) {
    fill(0, 0, DW, DH, U_BG); int fh = lh(F_TINY) + 6, y0 = 150, bh = DH - 290, vis = (bh - 36) / fh;
    text(70, 36, F_TITLE, L("Log do jogo", "The game's log"), U_TEXT, 0); fill(70, y0, DW - 140, bh, C_PANEL); frame(70, y0, DW - 140, bh, C_LINE);
    if (glog_top > glog_n - vis) glog_top = glog_n - vis; if (glog_top < 0) glog_top = 0;
    int i = 0; for (const char *p = glog_b; *p && i < glog_top + vis; i++) {
        const char *e = strchr(p, '\n'); size_t l = e ? (size_t)(e - p) : strlen(p);
        if (i >= glog_top) { char s[300]; snprintf(s, sizeof s, "%.*s", (int)(l < 290 ? l : 290), p); size_t k = strlen(s); while (k && ((unsigned char)s[k - 1] & 0xC0) == 0x80) k--; if (k && ((unsigned char)s[k - 1] & 0x80)) s[k - 1] = 0;
            int bad = strstr(s, "CRASH") || strstr(s, "FATAL") || strstr(s, "[RED]"); text(96, y0 + 18 + (i - glog_top) * fh, F_TINY, s, bad ? C_BAD : C_DIM, DW - 192); }
        if (!e) break; p = e + 1;
    }
    if (!glog_n) text(96, y0 + 18, F_SMALL, L("Este jogo ainda não tem log", "This game has no log yet"), C_DIM, 0);
    char p[1400]; snprintf(p, sizeof p, "%s %s/logs/last-run.log", L("Log completo:", "Full log:"), glog_dir); text(70, DH - 132, F_TINY, p, U_DIM, DW - 140);
    const char *h[] = {"^v", L("Rolar", "Scroll"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void glog_handle(void) { if (press_b()) { glog_dir[0] = 0; go(glog_from == SCR_LOG ? SCR_LIB : glog_from); } if (edge_up()) glog_top -= 8; if (edge_down()) glog_top += 8; if (glog_top < 0) glog_top = 0; }

// ------------------------------------------------------------------ the date and time a game sees (DM_TIME_OFFSET: seconds from the console's clock, so it goes on with it)
static struct { int on, f, v[5]; } clk;   // day, month, year, hour, minute
static int clk_days(int m, int y) { static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; return m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0) ? 29 : d[m - 1]; }
static void clk_open(void) {
    const char *o = gs_env("DM_TIME_OFFSET"); time_t t = time(NULL) + (o ? (time_t)atoll(o) : 0); struct tm m; localtime_r(&t, &m);
    clk.on = 1; clk.f = 0; clk.v[0] = m.tm_mday; clk.v[1] = m.tm_mon + 1; clk.v[2] = m.tm_year + 1900; clk.v[3] = m.tm_hour; clk.v[4] = m.tm_min; cache_clear();
}
static void clk_label(const char *off, char *o, size_t n) {   // the date and time of now in the game
    time_t t = time(NULL) + (time_t)atoll(off); struct tm m; localtime_r(&t, &m);
    snprintf(o, n, "%02d/%02d/%04d, %02d:%02d", ui_lang ? m.tm_mon + 1 : m.tm_mday, ui_lang ? m.tm_mday : m.tm_mon + 1, m.tm_year + 1900, m.tm_hour, m.tm_min);
}
static const int CLK_ORD[2][5] = {{0, 1, 2, 3, 4}, {1, 0, 2, 3, 4}};   // the fields on the screen: day first, month first in English
static void clk_save(void) {
    struct tm m; memset(&m, 0, sizeof m); m.tm_mday = clk.v[0]; m.tm_mon = clk.v[1] - 1; m.tm_year = clk.v[2] - 1900; m.tm_hour = clk.v[3]; m.tm_min = clk.v[4]; m.tm_isdst = -1;
    time_t now = time(NULL), t = mktime(&m); struct tm c; localtime_r(&now, &c); char v[40]; long long d = (long long)(t - now) + c.tm_sec;   // on the console's own second
    snprintf(v, sizeof v, "%lld", d); n_env = kv_set(g_env, n_env, 60, "DM_TIME_OFFSET", d ? v : NULL); kv_save(gp_env, g_env, n_env, 1, ENV_HEAD);
}
static void clk_tap(int i) { clk.f = i; }
static void clk_draw(void) {
    static const char *const pt[5] = {"Dia", "Mês", "Ano", "Hora", "Minuto"}, *const en[5] = {"Day", "Month", "Year", "Hour", "Minute"};
    int w = 1180, bh = lh(F_TITLE) + lh(F_SMALL) + 44, h = 46 + lh(F_BIG) + 26 + bh + 30 + 2 * lh(F_SMALL) + 26 + kit_bh() + 46, x = (DW - w) / 2, y = (DH - h) / 2;
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170}); hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0); rrect(x, y, w, h, 30, U_CARD);
    textt(x + 50, y + 42, F_BIG, L("Data e hora do jogo", "The game's date and time"), U_TEXT, 0);
    int fw = (w - 100 - 4 * 14 - 30) / 5, by = y + 46 + lh(F_BIG) + 26, bx = x + 50;
    for (int i = 0; i < 5; i++) {
        int k = CLK_ORD[ui_lang][i], on = i == clk.f; char s[12]; snprintf(s, sizeof s, k == 2 ? "%04d" : "%02d", clk.v[k]); if (i == 3) bx += 30;
        rrect(bx, by, fw, bh, 18, on ? U_SELFILL : U_CARD2); hit_fn(bx, by, fw, bh, clk_tap, i, 0);
        text_center(bx + fw / 2, by + 14 + font_shift[F_SMALL], F_SMALL, ui_lang ? en[k] : pt[k], on ? U_TEXT : U_DIM); textt(bx + (fw - text_w(F_TITLE, s)) / 2, by + 20 + lh(F_SMALL), F_TITLE, s, U_TEXT, 0);
        bx += fw + 14;
    }
    int ty = by + bh + 30; text_wrap(x + 50, ty + font_shift[F_SMALL], F_SMALL, L("O relógio do jogo anda a partir daí. O do console não muda.", "The game's clock goes on from there. The console's does not change."), U_DIM, w - 100, lh(F_SMALL), 2);
    int bw = (w - 100 - 24) / 2, yy = y + h - 46 - kit_bh(); hit_pad(x + 50, yy, bw, kit_bh(), HP_A); hit_pad(x + 50 + bw + 24, yy, bw, kit_bh(), HP_X);
    kit_button(x + 50, yy, bw, KB_MAIN, 0, "A", L("Salvar", "Save")); kit_button(x + 50 + bw + 24, yy, bw, KB_PLAIN, 0, "X", L("Usar a do console", "Use the console's"));
    const char *hh[] = {"‹ ›", L("Campo", "Field"), "^v", L("Mudar", "Change"), "A", L("Salvar", "Save"), "X", L("Usar a do console", "Use the console's"), "B", L("Cancelar", "Cancel"), ""}; hints(hh);
}
static void clk_handle(void) {
    if (press_b()) { clk.on = 0; cache_clear(); return; }
    if (press_x()) { clk.on = 0; n_env = kv_set(g_env, n_env, 60, "DM_TIME_OFFSET", NULL); kv_save(gp_env, g_env, n_env, 1, ENV_HEAD); cache_clear(); return; }
    if (press_a()) { clk_save(); clk.on = 0; cache_clear(); return; }
    if (edge_left() && clk.f > 0) clk.f--; if (edge_right() && clk.f < 4) clk.f++;
    int d = edge_up() ? 1 : edge_down() ? -1 : 0; if (!d) return;
    int k = CLK_ORD[ui_lang][clk.f], *v = clk.v, lo[5] = {1, 1, 2000, 0, 0}, hi[5] = {clk_days(v[1], v[2]), 12, 2060, 23, 59};   // the years the console's own clock takes
    v[k] += d; if (v[k] > hi[k]) v[k] = lo[k]; if (v[k] < lo[k]) v[k] = hi[k];
    int m = clk_days(v[1], v[2]); if (v[0] > m) v[0] = m;
}
