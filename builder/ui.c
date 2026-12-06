// The builder's interface (included by nxb.c, one compilation unit): the library (carousel, grid, list), the installer,
// a page for each game, the settings, and the first-run wizard. Portuguese and English (Settings > Language).
//   Library    the built games, by their covers; A plays, X opens the game's page, Y changes the view
//   Install    the dumps found in the games folder, with their covers and add-ons; marked games are built in a queue
//   Game page  play, the game's settings (the host's settings.ini and the per-game options of the Android app's
//              Game settings, kept in the folder's game.env), Steam shortcut, rebuild, copy / move, saves, remove
//   Settings   language, folders, keys, defaults for new games, build tools, the wizard again
// Covers: the game's own icon, read from its dump with nximport_cli (the user's keys), kept in
// ~/.cache/peanuts/covers/<title id>.png and copied into the game folder (cover.png) when it is built.

#define L(pt, en) (ui_lang ? (en) : (pt))

// ------------------------------------------------------------------ drawing kit
static const SDL_Color U_BG = {11, 13, 18, 255}, U_BG2 = {18, 22, 30, 255}, U_CARD = {24, 29, 39, 255}, U_CARD2 = {32, 39, 52, 255},
    U_SEL = {52, 92, 170, 255}, U_TEXT = {236, 240, 246, 255}, U_DIM = {150, 158, 172, 255}, U_FAINT = {98, 106, 122, 255},
    U_ACC = {98, 166, 255, 255}, U_OK = {82, 200, 140, 255}, U_WARN = {240, 186, 80, 255}, U_BAD = {232, 96, 96, 255},
    U_LINE = {44, 52, 68, 255};
static void ui_blend(int on) { if (sdl.SetRenderDrawBlendMode) sdl.SetRenderDrawBlendMode(ren, on ? 1 : 0); }
static void rrect(int x, int y, int w, int h, int r, SDL_Color c) {   // a rounded rectangle, filled
    if (w <= 0 || h <= 0) return;
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    SDL_Rect mid = {x, y + r, w, h - 2 * r}; sdl.RenderFillRect(ren, &mid);
    for (int i = 0; i < r; i++) {
        double dy = r - i - 0.5; int dx = (int)(r - sqrt((double)r * r - dy * dy) + 0.5);
        SDL_Rect a = {x + dx, y + i, w - 2 * dx, 1}, b = {x + dx, y + h - 1 - i, w - 2 * dx, 1};
        sdl.RenderFillRect(ren, &a); sdl.RenderFillRect(ren, &b);
    }
}
static void rframe(int x, int y, int w, int h, int r, int t, SDL_Color c) {   // a rounded outline, t pixels wide
    for (int i = 0; i < t; i++) {
        sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        int xx = x + i, yy = y + i, ww = w - 2 * i, hh = h - 2 * i, rr = r > i ? r - i : 0;
        sdl.RenderDrawLine(ren, xx + rr, yy, xx + ww - 1 - rr, yy);
        sdl.RenderDrawLine(ren, xx + rr, yy + hh - 1, xx + ww - 1 - rr, yy + hh - 1);
        sdl.RenderDrawLine(ren, xx, yy + rr, xx, yy + hh - 1 - rr);
        sdl.RenderDrawLine(ren, xx + ww - 1, yy + rr, xx + ww - 1, yy + hh - 1 - rr);
        for (int k = 0; k < rr; k++) {   // the four corners, point by point
            double dy = rr - k - 0.5; int dx = (int)(rr - sqrt((double)rr * rr - dy * dy) + 0.5);
            sdl.RenderDrawLine(ren, xx + dx, yy + k, xx + dx, yy + k); sdl.RenderDrawLine(ren, xx + ww - 1 - dx, yy + k, xx + ww - 1 - dx, yy + k);
            sdl.RenderDrawLine(ren, xx + dx, yy + hh - 1 - k, xx + dx, yy + hh - 1 - k); sdl.RenderDrawLine(ren, xx + ww - 1 - dx, yy + hh - 1 - k, xx + ww - 1 - dx, yy + hh - 1 - k);
        }
    }
}
static void circle(int cx, int cy, int r, SDL_Color c) { rrect(cx - r, cy - r, 2 * r, 2 * r, r, c); }
static void check_mark(int x, int y, int s) {   // a tick in an s x s box, 4 pixels thick
    sdl.SetRenderDrawColor(ren, U_TEXT.r, U_TEXT.g, U_TEXT.b, 255);
    for (int t = -2; t <= 2; t++) {
        sdl.RenderDrawLine(ren, x + s / 8, y + s / 2 + t, x + s * 3 / 8, y + s * 3 / 4 + t);
        sdl.RenderDrawLine(ren, x + s * 3 / 8, y + s * 3 / 4 + t, x + s * 7 / 8, y + s / 4 + t);
    }
}
static void vgrad(int x, int y, int w, int h, SDL_Color a, SDL_Color b) {   // a vertical gradient, in bands
    for (int i = 0; i < h; i += 4) {
        double t = (double)i / (h > 1 ? h - 1 : 1);
        SDL_Color c = {(uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t), (uint8_t)(a.b + (b.b - a.b) * t), (uint8_t)(a.a + (b.a - a.a) * t)};
        fill(x, y + i, w, h - i < 4 ? h - i : 4, c);
    }
}
// a controller button: the letter in its colour (A green, B red, X blue, Y yellow, the others grey)
static int glyph(int x, int cy, const char *b) {
    SDL_Color c = !strcmp(b, "A") ? (SDL_Color){70, 180, 110, 255} : !strcmp(b, "B") ? (SDL_Color){214, 84, 84, 255}
                : !strcmp(b, "X") ? (SDL_Color){70, 130, 230, 255} : !strcmp(b, "Y") ? (SDL_Color){230, 180, 60, 255} : (SDL_Color){90, 98, 114, 255};
    int len = (int)strlen(b), w = len > 1 ? text_w(F_TINY, b) + 26 : 34;
    rrect(x, cy - 17, w, 34, 17, c);
    text_center(x + w / 2, cy - 11, F_TINY, b, U_TEXT);
    return w;
}
// the hint bar: pairs of (button, label), "" ends
static void hints(const char *const *p) {
    int y = DH - 46;
    fill(0, DH - 84, DW, 84, (SDL_Color){9, 11, 15, 255});
    fill(0, DH - 84, DW, 1, U_LINE);
    int x = 70;
    for (int i = 0; p[i] && p[i][0]; i += 2) {
        x += glyph(x, y, p[i]) + 12;
        x += text(x, y - 13, F_SMALL, p[i + 1], U_DIM, 0) + 44;
    }
    char v[200]; snprintf(v, sizeof v, "Peanuts Native · nxb %s", NXB_VERSION);
    text_right(DW - 70, y - 11, F_TINY, v, U_FAINT);
}
static void toast(void) {
    if (sdl.GetTicks() >= msg_until || !msg[0]) return;
    int w = text_w(F_SMALL, msg) + 80;
    rrect((DW - w) / 2, DH - 180, w, 62, 31, (SDL_Color){36, 44, 60, 245});
    text_center(DW / 2, DH - 166, F_SMALL, msg, U_TEXT);
}
static void say(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_until = sdl.GetTicks() + 3500; }

// ------------------------------------------------------------------ images (stb_image)
typedef struct { char path[600]; SDL_Texture *t; int w, h, bad; } img_t;
static img_t imgs[160]; static int nimgs;
static SDL_Texture *img_get(const char *path, int *w, int *h) {
    if (!path || !path[0]) return NULL;
    for (int i = 0; i < nimgs; i++) if (!strcmp(imgs[i].path, path)) { if (w) *w = imgs[i].w; if (h) *h = imgs[i].h; return imgs[i].bad ? NULL : imgs[i].t; }
    if (nimgs == (int)(sizeof imgs / sizeof *imgs)) {   // full: start again (the textures are cheap to make again)
        for (int i = 0; i < nimgs; i++) if (imgs[i].t) sdl.DestroyTexture(imgs[i].t);
        nimgs = 0;
    }
    img_t *m = &imgs[nimgs++]; memset(m, 0, sizeof *m); snprintf(m->path, sizeof m->path, "%s", path);
    int iw = 0, ih = 0, ch = 0;
    unsigned char *px = is_file(path) ? stbi_load(path, &iw, &ih, &ch, 4) : NULL;
    if (!px || !sdl.CreateRGBSurfaceWithFormatFrom) { m->bad = 1; if (px) stbi_image_free(px); return NULL; }
    SDL_Surface *s = sdl.CreateRGBSurfaceWithFormatFrom(px, iw, ih, 32, iw * 4, 0x16762004u /* SDL_PIXELFORMAT_RGBA32 */);
    if (s) { m->t = sdl.CreateTextureFromSurface(ren, s); sdl.FreeSurface(s); }
    stbi_image_free(px);
    if (!m->t) { m->bad = 1; return NULL; }
    if (sdl.SetTextureBlendMode) sdl.SetTextureBlendMode(m->t, 1);
    m->w = iw; m->h = ih; if (w) *w = iw; if (h) *h = ih;
    return m->t;
}

// ------------------------------------------------------------------ covers
static char cover_dir[1100];
static char cover_tried[256][17]; static int ncover_tried;
static const char *nximport_bin(void) {
    static char p[1300]; snprintf(p, sizeof p, "%s/peanuts/.build/nximport/nximport_cli", g_repo);
    return is_exec(p) ? p : NULL;
}
// the base game's dump for a title id (its first 13 digits: the application), "" when none is in the folders
static const char *dump_of(const char *tid) {
    for (int i = 0; i < ndet; i++) if (!strncmp(det[i].app, tid, 13)) return det[i].path;
    return "";
}
// cover path for a title id; made once from the dump (about 20 ms) when it is not there yet
static const char *cover_of(const char *tid, const char *folder) {
    static char p[1400];
    if (folder && folder[0]) { snprintf(p, sizeof p, "%s/cover.png", folder); if (is_file(p)) return p; }
    if (!tid || strlen(tid) < 13) return NULL;
    if (!cover_dir[0]) snprintf(cover_dir, sizeof cover_dir, "%s/.cache/peanuts/covers", g_home);
    char base[17]; snprintf(base, sizeof base, "%.13s000", tid);
    snprintf(p, sizeof p, "%s/%s.png", cover_dir, base);
    if (is_file(p)) return p;
    for (int i = 0; i < ncover_tried; i++) if (!strcmp(cover_tried[i], base)) return NULL;
    if (ncover_tried < 256) snprintf(cover_tried[ncover_tried++], 17, "%s", base);
    const char *x = nximport_bin(), *dump = dump_of(base);
    if (!x || !dump[0] || !is_file(keys_path)) return NULL;
    mkdir_p(cover_dir);
    pid_t c = fork();
    if (c == 0) {
        int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
        execl(x, x, "--keys", keys_path, "icon", dump, "-", p, (char *)NULL); _exit(127);
    }
    int st = 0; if (c > 0) while (waitpid(c, &st, 0) < 0 && errno == EINTR) {}
    return is_file(p) ? p : NULL;
}
// a cover, or a placeholder with the game's initials
static void draw_cover(const char *tid, const char *folder, const char *name, int x, int y, int w, int h, int alpha) {
    const char *p = cover_of(tid, folder);
    SDL_Texture *t = img_get(p, NULL, NULL);
    if (t) {
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, (uint8_t)alpha);
        SDL_Rect d = {x, y, w, h}; sdl.RenderCopy(ren, t, NULL, &d);
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, 255);
        return;
    }
    rrect(x, y, w, h, w / 16, (SDL_Color){40, 52, 78, (uint8_t)alpha});
    char ini[8] = ""; int n = 0;
    for (const char *s = name; *s && n < 2; s++) if ((s == name || s[-1] == ' ') && isalnum((unsigned char)*s)) ini[n++] = (char)toupper((unsigned char)*s);
    ini[n] = 0;
    text_center(x + w / 2, y + h / 2 - 20, w > 300 ? F_TITLE : F_BIG, ini, U_TEXT);
}

// ------------------------------------------------------------------ names and versions
// "SUPER MARIO ODYSSEY [0100000000010000][v393216]" -> "Super Mario Odyssey" style title, and the update it has
static void pretty_name(const char *raw, char *out, size_t n) {
    size_t k = 0; int up = 1, all_upper = 1;
    for (const char *s = raw; *s && *s != '['; s++) if (islower((unsigned char)*s)) { all_upper = 0; break; }
    for (const char *s = raw; *s && *s != '[' && k + 1 < n; s++) {
        char c = *s;
        if (all_upper) { c = up ? c : (char)tolower((unsigned char)c); up = c == ' ' || c == '-' || c == ':'; }
        out[k++] = c;
    }
    while (k && out[k - 1] == ' ') k--;
    out[k] = 0;
}
static int version_of(const char *raw) {   // the [vN] field, 0 when none
    const char *v = strstr(raw, "[v"); return v ? atoi(v + 2) : 0;
}
static void version_text(int v, char *out, size_t n) {
    if (!v) snprintf(out, n, "%s", L("Versão base", "Base version"));
    else snprintf(out, n, "%s %d", L("Atualização", "Update"), v >> 16);
}
static long long dir_bytes(const char *path, int depth) {
    struct stat st; if (lstat(path, &st)) return 0;
    if (!S_ISDIR(st.st_mode)) return (long long)st.st_size;
    if (depth > 12) return 0;
    long long sum = 0; DIR *d = opendir(path); if (!d) return 0;
    struct dirent *e; char p[1600];
    while ((e = readdir(d))) { if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue; snprintf(p, sizeof p, "%s/%s", path, e->d_name); sum += dir_bytes(p, depth + 1); }
    closedir(d); return sum;
}
static void size_text(long long b, char *out, size_t n) {
    if (b >= (1ll << 30)) snprintf(out, n, "%.1f GB", b / 1073741824.0); else snprintf(out, n, "%.0f MB", b / 1048576.0);
}

// ------------------------------------------------------------------ screens
enum { SCR_LIB, SCR_INSTALL, SCR_SETTINGS, SCR_TOPS, SCR_GAME, SCR_GAMESET, SCR_WIZARD, SCR_LOG, SCR_SAVES, SCR_DEST, SCR_PADMAP };
static int scr = SCR_LIB;
static int lib_sel, inst_sel, set_sel, game_sel, gs_sel, wiz_step, wiz_sel, saves_sel, dest_ui_sel;
static int cur_game = -1;   // the game of the game page (index in games[])
static int confirm_on, confirm_sel; static char confirm_text[300]; static void (*confirm_yes)(void);
static void ask(const char *t, void (*yes)(void)) { snprintf(confirm_text, sizeof confirm_text, "%s", t); confirm_yes = yes; confirm_on = 1; confirm_sel = 1; }

// quitting: always asked first; an installation in progress is cancelled (its process group stopped) before the app exits
static void build_cancel(void);
static void do_quit(void) {
    if (bld.active) { build_cancel(); for (int i = 0; i < 20 && bld.active; i++) { build_pump(); usleep(100000); } }
    sdl.Quit(); exit(0);
}
static void ask_quit(void) {
    if (bld.active) ask(L("Sair do Peanuts Native? A instalação em andamento será cancelada.", "Quit Peanuts Native? The installation in progress will be cancelled."), do_quit);
    else ask(L("Sair do Peanuts Native?", "Quit Peanuts Native?"), do_quit);
}

// the library's entries: the built games with a folder, then "Install games"
static int lib_n(void) { return ngames + 1; }
static void go(int s) { scr = s; cache_clear(); }

// header: the name, the three sections (L / R), the build's progress
static int ui_blank;   // the screen is blanked while installing (Select; nxb.c's loop: any input lights it again)
static void header(int section) {
    vgrad(0, 0, DW, 120, (SDL_Color){20, 26, 38, 255}, (SDL_Color){11, 13, 18, 0});
    text(70, 30, F_BIG, "PEANUTS NATIVE", U_TEXT, 0);
    const char *tabs[3] = {L("Biblioteca", "Library"), L("Instalar", "Install"), L("Configurações", "Settings")};
    int x = 520;
    glyph(x - 60, 52, "LB");
    for (int i = 0; i < 3; i++) {
        int w = text_w(F_ROW, tabs[i]) + 48;
        if (i == section) { rrect(x, 30, w, 46, 23, U_SEL); text(x + 24, 36, F_ROW, tabs[i], U_TEXT, 0); }
        else text(x + 24, 36, F_ROW, tabs[i], U_DIM, 0);
        x += w + 14;
    }
    glyph(x + 6, 52, "RB");
    if (bld.active) {
        char s[120]; snprintf(s, sizeof s, "%s %d%%", L("Instalando", "Installing"), prog.pct > 0 ? prog.pct : 0);
        int w = text_w(F_SMALL, s) + 60;
        rrect(DW - 70 - w, 32, w, 42, 21, (SDL_Color){30, 60, 110, 255});
        circle(DW - 70 - w + 22, 53, 6, U_ACC);
        text(DW - 70 - w + 38, 40, F_SMALL, s, U_TEXT, 0);
        fill(DW - 70 - w + 18, 70, (int)((w - 36) * (prog.pct > 0 ? prog.pct : 0) / 100.0), 3, U_ACC);
        // beside it: blank the screen while it installs (Select)
        const char *bl = L("Apagar tela", "Screen off");
        int bw = text_w(F_SMALL, bl) + text_w(F_TINY, "Select") + 26 + 46, bx = DW - 70 - w - 14 - bw;
        rrect(bx, 32, bw, 42, 21, U_CARD2);
        int gx = bx + 12; gx += glyph(gx, 53, "Select") + 10;
        text(gx, 40, F_SMALL, bl, U_TEXT, 0);
    }
}
static void status_of(const game_t *g, char *s, size_t n, SDL_Color *c) {
    if (!g->playable) { snprintf(s, n, "%s", L("Incompleto", "Incomplete")); *c = U_BAD; return; }
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    if (g->dir[0] && !is_file(own)) { snprintf(s, n, "%s", L("Falta o host", "Host missing")); *c = U_WARN; return; }
    int sb = stale_bits(g->dir);
    if (sb & (ST_CODE | ST_SHADERS)) { snprintf(s, n, "%s", L("Atualizar", "Update")); *c = U_WARN; return; }
    if (sb & ST_HOST) {   // a host that cannot run is rebuilt on its own; an only older one plays as it is (its update is on the game's page)
        int now = bld.active && bld.host_only && !strcmp(base_name(bld.final), base_name(g->dir));
        if (now) { snprintf(s, n, "%s", L("Atualizando", "Updating")); *c = U_WARN; return; }
        if (sb & ST_HOST_MUST) { snprintf(s, n, "%s", L("Atualizar host", "Update host")); *c = U_WARN; return; }
    }
    if (g->bringup) { snprintf(s, n, "%s", L("Experimental", "Experimental")); *c = U_WARN; return; }
    snprintf(s, n, "%s", L("Pronto", "Ready")); *c = U_OK;
}

// ---------- library: carousel
static void lib_backdrop(const game_t *g) {
    const char *p = cover_of(g->tid, g->dir);
    SDL_Texture *t = img_get(p, NULL, NULL);
    if (t) {
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, 46);
        SDL_Rect d = {0, -(DW - DH) / 2, DW, DW}; sdl.RenderCopy(ren, t, NULL, &d);
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, 255);
    }
    vgrad(0, 0, DW, DH, (SDL_Color){11, 13, 18, 150}, (SDL_Color){11, 13, 18, 250});
}
static void add_tile(int x, int y, int w, int h, int selected) {
    rrect(x, y, w, h, w / 14, selected ? (SDL_Color){38, 52, 78, 255} : U_CARD);
    rframe(x, y, w, h, w / 14, 2, selected ? U_ACC : U_LINE);
    int cx = x + w / 2, cy = y + h / 2 - 30;
    circle(cx, cy, w / 8, selected ? U_ACC : U_CARD2);
    fill(cx - w / 16, cy - 3, w / 8, 6, U_TEXT); fill(cx - 3, cy - w / 16, 6, w / 8, U_TEXT);
    text_center(cx, cy + w / 8 + 16, w > 300 ? F_ROW : F_SMALL, L("Instalar jogos", "Install games"), U_TEXT);
}
static void lib_carousel(void) {
    int n = lib_n(), s = lib_sel;
    if (s < ngames) lib_backdrop(&games[s]);
    header(0);
    int cy = 470, big = 440, small = 260, gap = 40;
    for (int d = -3; d <= 3; d++) {
        int i = s + d; if (i < 0 || i >= n) continue;
        int sz = d ? small : big;
        int cx = DW / 2 + (d == 0 ? 0 : (d > 0 ? 1 : -1) * (big / 2 + gap + small / 2 + (abs(d) - 1) * (small + gap)));
        int x = cx - sz / 2, y = cy - sz / 2;
        if (i == ngames) { add_tile(x, y, sz, sz, d == 0); continue; }
        if (d == 0) { rrect(x - 10, y - 10, sz + 20, sz + 20, 26, U_ACC); }
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, d ? 150 : 255);
    }
    if (s < ngames) {
        game_t *g = &games[s];
        char t[256], v[120], st[80]; SDL_Color sc;
        pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v); status_of(g, st, sizeof st, &sc);
        text_center(DW / 2, cy + big / 2 + 40, F_TITLE, t, U_TEXT);
        char line[300]; snprintf(line, sizeof line, "%s  ·  %s", v, g->tid);
        int lw = text_w(F_SMALL, line), sw = text_w(F_SMALL, st) + 40;
        int lx = DW / 2 - (lw + 24 + sw) / 2;
        text(lx, cy + big / 2 + 112, F_SMALL, line, U_DIM, 0);
        rrect(lx + lw + 24, cy + big / 2 + 106, sw, 38, 19, (SDL_Color){sc.r / 4, sc.g / 4, sc.b / 4, 255});
        text(lx + lw + 44, cy + big / 2 + 112, F_SMALL, st, sc, 0);
    } else {
        text_center(DW / 2, cy + big / 2 + 40, F_TITLE, ngames ? L("Instalar mais jogos", "Install more games") : L("Nenhum jogo instalado ainda", "No games installed yet"), U_TEXT);
        text_center(DW / 2, cy + big / 2 + 112, F_SMALL, L("Escolha os jogos da sua pasta e o Peanuts prepara cada um", "Pick games from your folder and Peanuts prepares each one"), U_DIM);
    }
    // the position: one dot a game
    int dots = n > 24 ? 24 : n, dx = DW / 2 - dots * 11;
    for (int i = 0; i < dots; i++) circle(dx + i * 22 + 11, cy + big / 2 + 182, i == (s * dots / (n ? n : 1)) ? 6 : 4, i == (s * dots / (n ? n : 1)) ? U_ACC : U_FAINT);
}
// ---------- library: grid
static void lib_grid(void) {
    header(0);
    int cols = 6, sz = 250, gx = 34, gy = 96, x0 = (DW - (cols * sz + (cols - 1) * gx)) / 2, y0 = 150;
    int n = lib_n(), rows_vis = 3, row = lib_sel / cols, top = row - rows_vis + 1; if (top < 0) top = 0;
    for (int i = top * cols; i < n && i < (top + rows_vis) * cols; i++) {
        int c = i % cols, r = i / cols - top, x = x0 + c * (sz + gx), y = y0 + r * (sz + gy);
        int on = i == lib_sel;
        if (i == ngames) { add_tile(x, y, sz, sz, on); continue; }
        if (on) rrect(x - 8, y - 8, sz + 16, sz + 16, 22, U_ACC);
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, 255);
        char t[256]; pretty_name(games[i].name, t, sizeof t);
        text(x, y + sz + 14, F_SMALL, t, on ? U_TEXT : U_DIM, sz);
        char st[80]; SDL_Color sc; status_of(&games[i], st, sizeof st, &sc);
        circle(x + 6, y + sz + 62, 5, sc); text(x + 20, y + sz + 50, F_TINY, st, U_FAINT, sz - 20);
    }
}
// ---------- library: list with details
static void lib_list(void) {
    header(0);
    int x = 70, y = 140, w = 1080, rh = 118, n = lib_n(), vis = 7, top = lib_sel - vis + 1; if (top < 0) top = 0;
    for (int i = top; i < n && i < top + vis; i++) {
        int ry = y + (i - top) * rh, on = i == lib_sel;
        rrect(x, ry, w, rh - 14, 18, on ? U_SEL : U_CARD);
        if (i == ngames) {
            circle(x + 56, ry + 52, 30, U_CARD2); fill(x + 42, ry + 49, 28, 6, U_TEXT); fill(x + 53, ry + 38, 6, 28, U_TEXT);
            text(x + 120, ry + 32, F_ROW, L("Instalar jogos", "Install games"), U_TEXT, 0); continue;
        }
        draw_cover(games[i].tid, games[i].dir, games[i].name, x + 12, ry + 10, 84, 84, 255);
        char t[256], v[120], st[80]; SDL_Color sc;
        pretty_name(games[i].name, t, sizeof t); version_text(version_of(games[i].name), v, sizeof v); status_of(&games[i], st, sizeof st, &sc);
        text(x + 120, ry + 14, F_ROW, t, U_TEXT, w - 360);
        text(x + 120, ry + 58, F_SMALL, v, U_DIM, w - 360);
        circle(x + w - 200, ry + 52, 6, sc); text(x + w - 184, ry + 38, F_SMALL, st, sc, 170);
    }
    // the details of the selected game
    int px = x + w + 40, pw = DW - px - 70;
    rrect(px, y, pw, DH - y - 120, 24, U_CARD);
    if (lib_sel < ngames) {
        game_t *g = &games[lib_sel];
        int cs = pw - 120; if (cs > 420) cs = 420;
        draw_cover(g->tid, g->dir, g->name, px + (pw - cs) / 2, y + 40, cs, cs, 255);
        char t[256], v[120]; pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v);
        int ty = y + 60 + cs;
        text(px + 40, ty, F_BIG, t, U_TEXT, pw - 80);
        text(px + 40, ty + 56, F_SMALL, v, U_DIM, pw - 80);
        text(px + 40, ty + 92, F_SMALL, g->tid, U_FAINT, pw - 80);
        text(px + 40, ty + 128, F_TINY, g->dir, U_FAINT, pw - 80);
    } else {
        text(px + 40, y + 60, F_BIG, L("Instalar jogos", "Install games"), U_TEXT, pw - 80);
        text(px + 40, y + 120, F_SMALL, L("Os jogos da sua pasta, com capa,", "The games in your folder, with covers,"), U_DIM, pw - 80);
        text(px + 40, y + 156, F_SMALL, L("updates e DLCs encontrados.", "updates and DLC found."), U_DIM, pw - 80);
    }
}
static void scr_lib(void) {
    fill(0, 0, DW, DH, U_BG);
    if (lib_sel >= lib_n()) lib_sel = lib_n() - 1;
    if (lib_sel < 0) lib_sel = 0;
    if (lib_view == 0) lib_carousel(); else if (lib_view == 1) lib_grid(); else lib_list();
    char vy[80]; snprintf(vy, sizeof vy, "%s", L("Mudar vista", "Change view"));
    if (lib_sel < ngames) { const char *h[] = {"A", L("Jogar", "Play"), "X", L("Opções do jogo", "Game options"), "Y", vy, "Start", L("Todos na Steam", "All to Steam"), "B", L("Sair", "Quit"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Instalar jogos", "Install games"), "Y", vy, "B", L("Sair", "Quit"), ""}; hints(h); }
}
// Start on the library: every game with a folder of its own goes into Steam as a shortcut, the ones already there are left as they are
static int steam_has(const game_t *g); static int steam_add(const game_t *g, char *err, size_t en);   // steam.c, further down
static int steam_todo(int *have) {
    int n = 0; *have = 0;
    for (int i = 0; i < ngames; i++) {
        char run[1300]; snprintf(run, sizeof run, "%s/run.sh", games[i].dir);
        if (!games[i].dir[0] || !games[i].playable || !is_file(run)) continue;
        if (steam_has(&games[i])) (*have)++; else n++;
    }
    return n;
}
static void steam_all_yes(void) {
    int added = 0, fail = 0; char err[300] = "";
    for (int i = 0; i < ngames; i++) {
        char run[1300]; snprintf(run, sizeof run, "%s/run.sh", games[i].dir);
        if (!games[i].dir[0] || !games[i].playable || !is_file(run) || steam_has(&games[i])) continue;
        if (steam_add(&games[i], err, sizeof err)) added++; else { fail++; fprintf(stderr, "nxb: steam: %s: %s\n", games[i].name, err); }
    }
    char s[400];
    if (fail && !added) snprintf(s, sizeof s, "%s", err);
    else if (fail) snprintf(s, sizeof s, "%d %s, %d %s", added, L("adicionado(s)", "added"), fail, L("com erro", "failed"));
    else snprintf(s, sizeof s, "%d %s", added, L("jogo(s) na Steam: reinicie a Steam para ver", "game(s) in Steam: restart Steam to see them"));
    say(s);
}
static void steam_all(void) {
    int have = 0, n = steam_todo(&have);
    if (!n) { say(have ? L("Todos os jogos já estão na Steam", "Every game is in Steam already") : L("Nenhum jogo para adicionar", "No game to add")); return; }
    static char q[300];
    if (have) snprintf(q, sizeof q, "%s %d %s (%d %s)", L("Adicionar", "Add"), n, L("jogo(s) à Steam?", "game(s) to Steam?"), have, L("já estão lá e ficam como estão", "are there already and stay as they are"));
    else snprintf(q, sizeof q, "%s %d %s", L("Adicionar", "Add"), n, L("jogo(s) à Steam?", "game(s) to Steam?"));
    ask(q, steam_all_yes);
}
static void lib_handle(void) {
    if (press_start() && ngames) { steam_all(); return; }
    int n = lib_n();
    if (lib_view == 1) {
        if (edge_left() && lib_sel > 0) lib_sel--;
        if (edge_right() && lib_sel < n - 1) lib_sel++;
        if (edge_up() && lib_sel >= 6) lib_sel -= 6;
        if (edge_down()) { lib_sel += 6; if (lib_sel > n - 1) lib_sel = n - 1; }
    } else if (lib_view == 0) {
        if (edge_left() && lib_sel > 0) lib_sel--;
        if (edge_right() && lib_sel < n - 1) lib_sel++;
    } else {
        if (edge_up() && lib_sel > 0) lib_sel--;
        if (edge_down() && lib_sel < n - 1) lib_sel++;
    }
    if (press_y()) { lib_view = (lib_view + 1) % 3; save_config(); cache_clear(); }
    if (press_b()) { ask_quit(); return; }
    if (press_a()) {
        if (lib_sel >= ngames) { go(SCR_INSTALL); return; }
        cache_clear(); play_game(&games[lib_sel]); scan_library();
    }
    if (press_x() && lib_sel < ngames) { cur_game = lib_sel; game_sel = 0; go(SCR_GAME); }
}

// ---------- install
// Two columns. Left: the games found, filtered (all / supported / not supported: LT / RT), A puts one in the queue or takes it out.
// Right: the selected game's details (its versions and the update's, what its profile builds, whether it is supported, with or
// without the update, and whether to ignore the compatibility check), the queue below, and its buttons (start; pause / continue; finish).
// ← → moves between the columns.
static int inst_filter, inst_focus, inst_panel, inst_cur;   // the filter; 0 the list, 1 the panel; the panel's row; the game shown (det index, -1 none)
enum { IP_UPD, IP_FORCE, IP_GO, IP_STOP, IP_N };
static const char *inst_filter_name(int f) { return f == 0 ? L("Todos", "All") : f == 1 ? L("Suportados", "Supported") : L("Não suportados", "Not supported"); }
static int inst_pass(const det_t *d, int f) { return f == 0 || (f == 1 ? det_any(d) : !det_any(d)); }
static int inst_rows(int *rows) { int n = 0; for (int i = 0; i < ndet; i++) if (inst_pass(&det[i], inst_filter)) rows[n++] = i; return n; }
static int inst_current(void);
static void ver_text(const det_t *d, int v, char *out, size_t n) {   // "v458752 (1.1.2)" when the profile names it
    for (int k = 0; k < d->nbuild; k++) if (d->bver[k] == v) { snprintf(out, n, "v%d (%s)", v, d->bdisp[k]); return; }
    snprintf(out, n, "v%d", v);
}
// the support line: its text and colour
static void sup_text(const det_t *d, char *out, size_t n, SDL_Color *c) {
    int up = d->use_upd && d->upd_ver >= 0;
    if (!d->prof) { snprintf(out, n, "%s", L("Não suportado: este jogo não tem perfil", "Not supported: this game has no profile")); *c = U_BAD; return; }
    if (det_ok(d)) {
        snprintf(out, n, "%s", up ? L("Suportado, com o update", "Supported, with the update") : d->upd_ver >= 0 ? L("Suportado, sem o update", "Supported, without the update") : L("Suportado", "Supported"));
        *c = d->bringup ? U_WARN : U_OK; return;
    }
    if (up && det_sup(d, 0)) snprintf(out, n, "%s", L("O update não é suportado: instale sem ele", "The update is not supported: install without it"));
    else if (!up && d->upd_ver >= 0 && det_sup(d, 1)) snprintf(out, n, "%s", L("Só é suportado com o update", "Only supported with the update"));
    else snprintf(out, n, "%s", L("Não suportado: o perfil não tem esta versão", "Not supported: the profile has no build for this version"));
    *c = d->force ? U_WARN : U_BAD;
}
static const char *badge_of(const det_t *d, SDL_Color *c) {
    if (!d->prof) { *c = U_BAD; return L("Sem perfil", "No profile"); }
    if (det_ok(d)) { *c = d->bringup ? U_WARN : U_OK; return d->bringup ? L("Em testes", "Bring-up") : L("Suportado", "Supported"); }
    if (det_any(d)) { *c = U_WARN; return d->use_upd ? L("Sem o update", "Without the update") : L("Com o update", "With the update"); }
    *c = U_BAD; return d->force ? L("Forçado", "Forced") : L("Não suportado", "Not supported");
}
// words wrapped into lines of maxw; returns the height used
static int text_wrap(int x, int y, int fi, const char *s, SDL_Color c, int maxw, int lh, int maxl) {
    char line[600] = "", word[300]; int nl = 0; const char *p = s;
    while (*p && nl < maxl) {
        size_t k = strcspn(p, " "); snprintf(word, sizeof word, "%.*s", (int)k, p); p += k; while (*p == ' ') p++;
        char t[900]; snprintf(t, sizeof t, "%s%s%s", line, line[0] ? " " : "", word);
        if (line[0] && text_w(fi, t) > maxw) { text(x, y + nl * lh, fi, line, c, maxw); nl++; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", t);
    }
    if (line[0] && nl < maxl) { text(x, y + nl * lh, fi, line, c, maxw); nl++; }
    return nl * lh;
}
static int inst_panel_ok(int r) {   // which panel rows exist now
    const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL;
    if (r == IP_UPD) return d && d->upd_ver >= 0;
    if (r == IP_FORCE) return d && d->prof && !det_ok(d);
    if (r == IP_STOP) return bld.active || qactive;
    return r == IP_GO;
}
static void scr_install(void) {
    fill(0, 0, DW, DH, U_BG);
    header(1);
    static int rows[MAXG]; int n = inst_rows(rows);
    if (inst_sel >= n) inst_sel = n - 1; if (inst_sel < 0) inst_sel = 0;
    inst_cur = n ? rows[inst_sel] : -1;
    // the filters
    int tx = 70, ty = 124;
    glyph(tx, ty + 14, "LT"); tx += 60;
    for (int f = 0; f < 3; f++) {
        int cnt = 0; for (int i = 0; i < ndet; i++) if (inst_pass(&det[i], f)) cnt++;
        char nm[80]; snprintf(nm, sizeof nm, "%s (%d)", inst_filter_name(f), cnt);
        int tw = text_w(F_SMALL, nm) + 36;
        if (f == inst_filter) { rrect(tx, ty, tw, 40, 20, U_SEL); text(tx + 18, ty + 6, F_SMALL, nm, U_TEXT, 0); }
        else text(tx + 18, ty + 6, F_SMALL, nm, U_DIM, 0);
        tx += tw + 8;
    }
    glyph(tx + 6, ty + 14, "RT");
    // left: the games
    int x = 70, y = 184, w = 1060, rh = 104, vis = 7;
    if (!n) {
        rrect(x, y, w, 220, 24, U_CARD);
        if (!ndet) {
            text(x + 40, y + 40, F_ROW, L("Nenhum jogo encontrado na pasta dos jogos.", "No games found in the games folder."), U_TEXT, w - 80);
            text_wrap(x + 40, y + 96, F_SMALL, L("Os arquivos (.nsp, .xci, .nsz, .xcz) precisam ter o title id entre colchetes, como [0100000000010000]. Mude a pasta em Configurações.",
                                                 "The files (.nsp, .xci, .nsz, .xcz) need the title id in brackets, like [0100000000010000]. Change the folder in Settings."), U_DIM, w - 80, 38, 3);
        } else text(x + 40, y + 40, F_ROW, L("Nenhum jogo neste filtro.", "No games in this filter."), U_TEXT, w - 80);
    }
    int top = inst_sel - vis + 1; if (top < 0) top = 0;
    for (int r = top; r < n && r < top + vis; r++) {
        const det_t *d = &det[rows[r]];
        int ry = y + (r - top) * rh, on = r == inst_sel;
        rrect(x, ry, w, rh - 12, 18, on ? (inst_focus == 0 ? U_SEL : U_CARD2) : U_CARD);
        draw_cover(d->tid, NULL, d->name, x + 10, ry + 8, 76, 76, d->done && !d->sel ? 150 : 255);
        char t[256], l2[300], b0[40], b1[40];
        pretty_name(d->name, t, sizeof t);
        text(x + 104, ry + 10, F_ROW, t, U_TEXT, w - 430);
        snprintf(b0, sizeof b0, "v%d", d->base_ver);
        if (d->upd_ver >= 0) snprintf(b1, sizeof b1, " · %s v%d%s", L("update", "update"), d->upd_ver, d->use_upd ? "" : L(" (sem)", " (off)")); else b1[0] = 0;
        snprintf(l2, sizeof l2, "%s %s%s%s%s", L("Base", "Base"), b0, b1, d->ndlc ? " · DLC" : "", d->done ? L(" · instalado", " · installed") : "");
        text(x + 104, ry + 54, F_SMALL, l2, U_DIM, w - 430);
        SDL_Color bc; const char *bd = badge_of(d, &bc);
        int bx = x + w - 70;
        rrect(bx, ry + 23, 46, 46, 10, d->sel ? U_OK : U_BG2);
        if (d->sel) check_mark(bx + 9, ry + 27, 28);
        char st[80]; snprintf(st, sizeof st, "%s", bd);
        if (bld.active && !strcmp(d->app, qapp)) { snprintf(st, sizeof st, "%s", qstopped ? L("Pausado", "Paused") : L("Instalando…", "Installing…")); bc = U_ACC; }
        text_right(bx - 24, ry + 32, F_SMALL, st, bc);
    }
    if (n > vis) {
        int th = vis * rh - 12, bh = th * vis / n, by = y + (th - bh) * top / (n - vis);
        rrect(x + w + 12, y, 6, th, 3, U_CARD); rrect(x + w + 12, by, 6, bh, 3, U_DIM);
    }
    // right: the details
    int px = x + w + 40, pw = DW - 70 - px, py = 124, ph = 520;
    rrect(px, py, pw, ph, 24, U_CARD);
    if (inst_cur >= 0) {
        const det_t *d = &det[inst_cur];
        char t[600], v[120];
        pretty_name(d->name, t, sizeof t);
        text(px + 30, py + 22, F_ROW, t, U_TEXT, pw - 60);
        text(px + 30, py + 64, F_TINY, d->tid, U_FAINT, 0);
        ver_text(d, d->base_ver, v, sizeof v);
        snprintf(t, sizeof t, "%s  %s", L("Jogo base:", "Base game:"), v); text(px + 30, py + 100, F_SMALL, t, U_TEXT, pw - 60);
        if (d->upd_ver >= 0) { ver_text(d, d->upd_ver, v, sizeof v); snprintf(t, sizeof t, "%s  %s  %s", L("Update:", "Update:"), v, det_sup(d, 1) ? L("· suportado", "· supported") : L("· não suportado", "· not supported")); }
        else snprintf(t, sizeof t, "%s  %s", L("Update:", "Update:"), L("nenhum encontrado", "none found"));
        text(px + 30, py + 136, F_SMALL, t, d->upd_ver >= 0 && !det_sup(d, 1) ? U_WARN : U_TEXT, pw - 60);
        if (d->ndlc) { snprintf(t, sizeof t, "DLC:  %d", d->ndlc); text(px + 30, py + 172, F_SMALL, t, U_TEXT, pw - 60); }
        // what the profile builds
        if (!d->prof) snprintf(t, sizeof t, "%s", L("Perfil: nenhum no repositório (o jogo não tem port)", "Profile: none in the repository (the game has no port)"));
        else if (!d->nbuild) snprintf(t, sizeof t, "%s", L("Perfil: sem versões declaradas", "Profile: no versions declared"));
        else {
            size_t o = (size_t)snprintf(t, sizeof t, "%s", L("O perfil suporta:", "The profile supports:"));
            for (int k = 0; k < d->nbuild && o < sizeof t; k++) o += (size_t)snprintf(t + o, sizeof t - o, "%s %s (v%d)", k ? "," : "", d->bdisp[k], d->bver[k]);
        }
        text_wrap(px + 30, py + 212, F_SMALL, t, U_DIM, pw - 60, 34, 2);
        SDL_Color sc; sup_text(d, t, sizeof t, &sc);
        text_wrap(px + 30, py + 286, F_SMALL, t, sc, pw - 60, 34, 2);
        if (d->bringup && det_ok(d)) text(px + 30, py + 322, F_TINY, L("Perfil em testes (bring-up): pode ainda não jogar até o fim.", "Bring-up profile: it may not play through yet."), U_WARN, pw - 60);
        // the options
        int oy = py + 360;
        for (int r = IP_UPD; r <= IP_FORCE; r++) {
            int ok = inst_panel_ok(r), on = inst_focus == 1 && inst_panel == r;
            rrect(px + 20, oy, pw - 40, 60, 14, on ? U_SEL : U_CARD2);
            const char *lab = r == IP_UPD ? L("Instalar com o update", "Install with the update") : L("Ignorar o aviso de compatibilidade", "Ignore the compatibility warning");
            int val = r == IP_UPD ? d->use_upd : d->force;
            text(px + 44, oy + 12, F_SMALL, lab, ok ? U_TEXT : U_FAINT, pw - 220);
            text_right(px + pw - 44, oy + 12, F_SMALL, !ok ? "—" : val ? L("Sim", "Yes") : L("Não", "No"), !ok ? U_FAINT : val ? (r == IP_FORCE ? U_WARN : U_ACC) : U_DIM);
            oy += 72;
        }
    } else text(px + 30, py + 30, F_SMALL, L("Escolha um jogo na lista.", "Pick a game on the list."), U_DIM, pw - 60);
    // the queue
    int qy = py + ph + 16, qh = 230;
    rrect(px, qy, pw, qh, 24, U_CARD);
    int nq = queue_left();
    char t[400]; snprintf(t, sizeof t, "%s (%d)", L("Fila de instalação", "Install queue"), nq);
    text(px + 30, qy + 18, F_SMALL, t, U_TEXT, 0);
    if (bld.active) {
        char r[120], eta[64]; fmt_eta(prog.eta_sec, eta, sizeof eta);
        if (qstopped) snprintf(r, sizeof r, "%s", L("pausada", "paused"));
        else if (prog.pct > 0) snprintf(r, sizeof r, "%d%%  ·  %s %s", prog.pct, L("faltam", "left"), eta); else snprintf(r, sizeof r, "%s", L("preparando…", "preparing…"));
        text_right(px + pw - 30, qy + 20, F_TINY, r, qstopped ? U_WARN : U_ACC);
        rrect(px + 30, qy + 58, pw - 60, 8, 4, U_BG2);
        rrect(px + 30, qy + 58, (int)((pw - 60) * (prog.pct > 0 ? prog.pct : 0) / 100.0), 8, 4, qstopped ? U_WARN : U_ACC);
    }
    if (!nq) text(px + 30, qy + 80, F_SMALL, L("Vazia: A num jogo da lista o põe na fila.", "Empty: A on a game puts it in the queue."), U_FAINT, pw - 60);
    else {
        int shown = 0;
        for (int pos = 1; pos <= nq && shown < 4; pos++)
            for (int i = 0; i < ndet; i++) {
                if (queue_pos(i) != pos) continue;
                char pn[256], line[400]; pretty_name(det[i].name, pn, sizeof pn);
                int building = bld.active && !strcmp(det[i].app, qapp);
                snprintf(line, sizeof line, "%d.  %s%s", pos, pn, det[i].force ? L("  (forçado)", "  (forced)") : "");
                int ly = qy + 80 + shown * 36;
                text(px + 30, ly, F_SMALL, line, building ? U_ACC : U_TEXT, pw - 220);
                if (building) text_right(px + pw - 30, ly, F_TINY, qstopped ? L("pausado", "paused") : L("instalando", "installing"), qstopped ? U_WARN : U_ACC);
                shown++; break;
            }
        if (nq > 4) { snprintf(t, sizeof t, L("e mais %d", "and %d more"), nq - 4); text(px + 30, qy + 80 + 4 * 36, F_TINY, t, U_FAINT, 0); }
    }
    // the buttons: start, or pause / continue and finish
    int by = qy + qh + 14, bh = 72;
    int running = bld.active || qactive;
    if (!running) {
        int on = inst_focus == 1 && inst_panel == IP_GO;
        rrect(px, by, pw, bh, 36, on ? (nq ? U_OK : U_SEL) : U_CARD2);
        snprintf(t, sizeof t, "%s (%d)", L("Iniciar fila", "Start the queue"), nq);
        text_center(px + pw / 2, by + 18, F_ROW, t, on && nq ? (SDL_Color){10, 30, 20, 255} : U_TEXT);
    } else {
        int bw = (pw - 16) / 2;
        int on0 = inst_focus == 1 && inst_panel == IP_GO, on1 = inst_focus == 1 && inst_panel == IP_STOP;
        rrect(px, by, bw, bh, 36, on0 ? U_SEL : U_CARD2);
        text_center(px + bw / 2, by + 18, F_ROW, qstopped || qpaused ? L("Continuar", "Continue") : L("Pausar", "Pause"), U_TEXT);
        rrect(px + bw + 16, by, bw, bh, 36, on1 ? U_BAD : U_CARD2);
        text_center(px + bw + 16 + bw / 2, by + 18, F_ROW, L("Finalizar fila", "Finish the queue"), U_TEXT);
    }
    if (inst_focus == 0) {
        const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL;
        const char *h[] = {"A", d && d->sel ? L("Tirar da fila", "Remove from the queue") : L("Pôr na fila", "Add to the queue"), "X", L("Fila: todos os suportados", "Queue every supported game"),
                           "Y", L("Procurar de novo", "Rescan"), "LT RT", L("Filtro", "Filter"), "›", L("Detalhes e fila", "Details and queue"), "B", L("Biblioteca", "Library"), ""};
        hints(h);
    } else { const char *h[] = {"A", L("Escolher", "Choose"), "‹", L("Lista", "List"), "B", L("Biblioteca", "Library"), ""}; hints(h); }
}
// the row of the game building now, -1 when none
static int inst_current(void) {
    if (!bld.active) return -1;
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp) && det[i].sel) return i;
    return -1;
}
// X: every supported game (but the one building) into the queue, or, when they all are, out of it
static void queue_all_toggle(void) {
    int cur = inst_current(), all = 1, any = 0;
    for (int i = 0; i < ndet; i++) if (i != cur && (det_ok(&det[i]) || det[i].force)) { any = 1; if (!det[i].sel) all = 0; }
    if (!any) { say(L("Nenhum jogo suportado para pôr na fila", "No supported game to queue")); return; }
    for (int i = 0; i < ndet; i++) if (i != cur && (det_ok(&det[i]) || det[i].force)) queue_mark(i, !all);
    say(all ? L("Fila esvaziada", "Queue cleared") : L("Todos os jogos suportados na fila", "Every supported game queued"));
}
static int inst_ask_i = -1;   // the game the compatibility question is about
static void inst_force_yes(void) {
    if (inst_ask_i < 0 || inst_ask_i >= ndet) return;
    det[inst_ask_i].force = 1; queue_mark(inst_ask_i, 1);
    char pn[256], s[400]; pretty_name(det[inst_ask_i].name, pn, sizeof pn); snprintf(s, sizeof s, "%s %s", pn, L("entrou na fila (aviso ignorado)", "joined the queue (warning ignored)")); say(s);
}
// A on a game: in or out of the queue; an unsupported one asks first (yes ignores the compatibility check)
static void inst_toggle(int i) {
    det_t *d = &det[i];
    if (bld.active && !strcmp(d->app, qapp)) {   // the game building now: cancel it
        char pn[256], q[400]; pretty_name(d->name, pn, sizeof pn);
        if (queue_left() > 1) snprintf(q, sizeof q, "%s %s? %s", L("Cancelar a instalação de", "Cancel installing"), pn, L("A fila continua com os próximos jogos.", "The queue goes on with the next games."));
        else snprintf(q, sizeof q, "%s %s?", L("Cancelar a instalação de", "Cancel installing"), pn);
        ask(q, queue_skip);
        return;
    }
    if (d->sel) { queue_mark(i, 0); char pn[256], s[400]; pretty_name(d->name, pn, sizeof pn); snprintf(s, sizeof s, "%s %s", pn, L("saiu da fila", "left the queue")); say(s); return; }
    if (!d->prof) { say(L("Este jogo não tem perfil: não há como instalá-lo", "This game has no profile: it cannot be installed")); return; }
    if (!det_ok(d) && !d->force) {
        if (d->upd_ver >= 0 && det_sup(d, !d->use_upd)) {
            say(d->use_upd ? L("O update não é suportado: desligue \"Instalar com o update\" (›)", "The update is not supported: turn \"Install with the update\" off (›)")
                           : L("Só é suportado com o update: ligue \"Instalar com o update\" (›)", "Only supported with the update: turn \"Install with the update\" on (›)"));
            return;
        }
        char pn[256], q[600], v[60]; pretty_name(d->name, pn, sizeof pn); ver_text(d, det_want(d, d->use_upd), v, sizeof v);
        snprintf(q, sizeof q, L("%s %s não é suportado (o perfil não tem esta versão). Tentar instalar mesmo assim?", "%s %s is not supported (the profile has no build for it). Try installing it anyway?"), pn, v);
        inst_ask_i = i; ask(q, inst_force_yes);
        return;
    }
    queue_mark(i, 1);
    if (bld.active || qactive) { char pn[256], s[400]; pretty_name(d->name, pn, sizeof pn); snprintf(s, sizeof s, "%s %s", pn, L("entrou na fila", "joined the queue")); say(s); }
}
static void inst_go(void) {
    if (bld.active) { queue_pause(!qstopped); say(qstopped ? L("Fila pausada", "Queue paused") : L("Fila continuando", "Queue continuing")); return; }
    if (qpaused) { queue_resume(); return; }
    if (queue_start()) cache_clear();
}
static void inst_stop_yes(void) { build_cancel(); say(L("Fila finalizada", "Queue finished")); }
static void inst_handle(void) {
    static int rows[MAXG]; int n = inst_rows(rows);
    if (press_lt()) { inst_filter = (inst_filter + 2) % 3; inst_sel = 0; return; }
    if (press_rt()) { inst_filter = (inst_filter + 1) % 3; inst_sel = 0; return; }
    if (press_b()) { go(SCR_LIB); return; }
    if (press_y()) { detect_games(); autohost_done = 0; char s[120]; snprintf(s, sizeof s, "%d %s", ndet, L("jogo(s) encontrado(s)", "game(s) found")); say(s); return; }
    if (inst_focus == 0) {
        if (edge_up() && inst_sel > 0) inst_sel--;
        if (edge_down() && inst_sel < n - 1) inst_sel++;
        if (edge_right()) { inst_focus = 1; inst_panel = IP_GO; for (int r = IP_UPD; r < IP_N; r++) if (inst_panel_ok(r)) { inst_panel = r; break; } return; }
        if (press_x() && ndet) queue_all_toggle();
        if (press_a() && n) inst_toggle(rows[inst_sel]);
        return;
    }
    if (edge_left()) { inst_focus = 0; return; }
    if (!inst_panel_ok(inst_panel)) inst_panel = IP_GO;
    if (edge_up()) for (int r = inst_panel - 1; r >= 0; r--) if (inst_panel_ok(r)) { inst_panel = r; break; }
    if (edge_down()) for (int r = inst_panel + 1; r < IP_N; r++) if (inst_panel_ok(r)) { inst_panel = r; break; }
    if (!press_a()) return;
    det_t *d = inst_cur >= 0 && inst_cur < ndet ? &det[inst_cur] : NULL;
    switch (inst_panel) {
        case IP_UPD: if (d && !(bld.active && !strcmp(d->app, qapp))) { d->use_upd = !d->use_upd; if (det_ok(d)) d->force = 0; } break;
        case IP_FORCE: if (d) { d->force = !d->force; if (!d->force && d->sel && !det_ok(d) && !(bld.active && !strcmp(d->app, qapp))) { queue_mark(inst_cur, 0); say(L("Saiu da fila: não é suportado", "Left the queue: not supported")); } } break;
        case IP_GO: inst_go(); break;
        case IP_STOP: ask(L("Finalizar a fila? A instalação em andamento é cancelada e a fila esvaziada.", "Finish the queue? The install running now is cancelled and the queue emptied."), inst_stop_yes); break;
    }
}

// ------------------------------------------------------------------ per-game files: settings.ini (the host) and game.env (the options)
typedef struct { char k[64], v[256]; } kv_t;
// a value with an apostrophe is written as '...'\''...' (the shell's way inside single quotes) and read back here; the in-game menu does the same
static void kv_unquote(char *v) { for (char *r = v, *w = v; ; ) { if (!strncmp(r, "'\\''", 4)) { *w++ = '\''; r += 4; continue; } if (!(*w++ = *r++)) break; } }
static int kv_load(const char *path, kv_t *kv, int max) {
    FILE *f = fopen(path, "r"); if (!f) return 0;
    char line[512]; int n = 0;
    while (n < max && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#') continue;
        char *eq = strchr(line, '='); if (!eq) continue; *eq = 0;
        char *v = eq + 1; size_t vl = strlen(v);
        if (vl >= 2 && v[0] == '\'' && v[vl - 1] == '\'') { v[vl - 1] = 0; v++; kv_unquote(v); }
        snprintf(kv[n].k, sizeof kv[n].k, "%s", line); snprintf(kv[n].v, sizeof kv[n].v, "%s", v); n++;
    }
    fclose(f); return n;
}
static const char *kv_get(kv_t *kv, int n, const char *k) { for (int i = 0; i < n; i++) if (!strcmp(kv[i].k, k)) return kv[i].v; return NULL; }
static int kv_set(kv_t *kv, int n, int max, const char *k, const char *v) {   // v NULL removes
    for (int i = 0; i < n; i++) if (!strcmp(kv[i].k, k)) { if (!v) { kv[i] = kv[--n]; return n; } snprintf(kv[i].v, sizeof kv[i].v, "%s", v); return n; }
    if (v && n < max) { snprintf(kv[n].k, sizeof kv[n].k, "%s", k); snprintf(kv[n].v, sizeof kv[n].v, "%s", v); n++; }
    return n;
}
static void kv_save(const char *path, kv_t *kv, int n, int quote, const char *head) {
    char tmp[1400]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w"); if (!f) return;
    if (head) fprintf(f, "%s", head);
    for (int i = 0; i < n; i++) {
        if (!quote) { fprintf(f, "%s=%s\n", kv[i].k, kv[i].v); continue; }
        fprintf(f, "%s='", kv[i].k);
        for (const char *c = kv[i].v; *c; c++) { if (*c == '\'') fputs("'\\''", f); else fputc(*c, f); }
        fputs("'\n", f);
    }
    fclose(f); rename(tmp, path);
}

// The game page's options. "" = the default (unset). The host's own (settings.ini) first, then the Android app's per-game Game settings
// (docs/advanced_settings.tsv, tiers friendly and advanced) as environment switches, then the Linux ones
typedef struct { const char *key, *pt, *en, *choices, *help_pt, *help_en; int ini; } opt_t;
// choices: "label_pt|label_en=value;..." ("" value = the default)
static const opt_t OPTS[] = {
    {"window", "Janela", "Window", "960x540|960x540=960x540;1280x720|1280x720=1280x720;1600x900|1600x900=1600x900;1920x1080|1920x1080=1920x1080",
     "O tamanho da janela do jogo (vale no próximo início).", "The game window's size (from the next start).", 1},
    {"fullscreen", "Tela cheia", "Fullscreen", "Não|Off=0;Sim|On=1", "Tela cheia no Modo Jogo.", "Fullscreen in Game Mode.", 1},
    {"volume", "Volume", "Volume", "0%|0%=0;10%|10%=10;20%|20%=20;30%|30%=30;40%|40%=40;50%|50%=50;60%|60%=60;70%|70%=70;80%|80%=80;90%|90%=90;100%|100%=100",
     "O volume do jogo (o menu dentro do jogo muda de 10 em 10%).", "The game's volume (the in-game menu steps by 10%).", 1},
    {"mute", "Sem som", "Mute", "Não|Off=0;Sim|On=1", "Silencia o jogo.", "Mutes the game.", 1},
    {"hud", "Contador de FPS", "FPS counter", "Não|Off=0;Sim|On=1", "Mostra FPS e tempo de quadro no canto.", "Shows fps and frame time in the corner.", 1},
    {"DM_FPS_TARGET", "Limite de FPS", "Frame rate cap", "Padrão|Default=;Do jogo|Game's own=0;60 fps|60 fps=60;30 fps|30 fps=30",
     "O limite de quadros por segundo (o perfil do jogo decide no padrão).", "The frame rate cap (the game's profile decides by default).", 0},
    {"DM_VK_STRETCH", "Esticar a imagem", "Stretch picture", "Padrão|Default=;Não|Off=0;Sim|On=1", "Estica a imagem na tela inteira em vez de manter a proporção.", "Stretches the picture over the whole screen instead of keeping its shape.", 0},
    {"DM_VK_PICTURE_SIZE", "Tamanho da imagem", "Picture size", "Padrão|Default=;100%|100%=100;90%|90%=90;80%|80%=80;70%|70%=70;60%|60%=60;50%|50%=50",
     "A imagem menor, com bordas pretas.", "A smaller picture, with black borders.", 0},
    {"DM_LANG", "Idioma do jogo", "Game language", "Padrão|Default=;Português (BR)|Portuguese (BR)=pt-BR;Português|Portuguese=pt;English (US)|English (US)=en-US;English (UK)|English (UK)=en-GB;Español (LA)|Spanish (LA)=es-419;Español|Spanish=es;Français|French=fr;Deutsch|German=de;Italiano|Italian=it;日本語|Japanese=ja",
     "O idioma que o jogo vê (se o jogo tiver esse idioma).", "The language the game sees (when the game has it).", 0},
    {"DM_RUMBLE", "Vibração", "Rumble", "Padrão|Default=;Não|Off=0;Sim|On=1", "A vibração do controle neste jogo (Padrão: a de Configurações › Controles).", "The controller's rumble in this game (Default: Settings › Controls).", 0},
    {"DM_RUMBLE_GAIN", "Intensidade da vibração", "Rumble strength", "Padrão|Default=;25%|25%=0.25;50%|50%=0.50;75%|75%=0.75;100%|100%=1.00;125%|125%=1.25;150%|150%=1.50;200%|200%=2.00",
     "A força da vibração neste jogo.", "How strong the rumble is in this game.", 0},
    {"DM_MOTION", "Movimento (giroscópio)", "Motion (gyro)", "Padrão|Default=;Não|Off=0;Quando houver|When there is one=1", "O giroscópio do controle neste jogo, quando ele tem um.", "The controller's gyro in this game, when it has one.", 0},
    {"DM_MOTION_INVERT", "Inverter giroscópio", "Invert gyro", "Padrão|Default=;Não|Off=none;Horizontal|Horizontal=h;Vertical|Vertical=v;Os dois|Both=hv",
     "Inverte o giro para os lados, para cima e para baixo, ou os dois, neste jogo.", "Inverts turning sideways, up and down, or both, in this game.", 0},
    {"DM_PAD_MAP", "Mapeamento de botões", "Button mapping",
     "Padrão|Default=;Xbox|Xbox=BUTTON_A=A,BUTTON_B=B,BUTTON_X=X,BUTTON_Y=Y;Nintendo|Nintendo=BUTTON_A=B",
     "Os botões neste jogo (Padrão: o de Configurações › Controles, onde há o editor botão a botão).", "The buttons in this game (Default: Settings › Controls, which has the button-by-button editor).", 0},
    {"DM_XBOX_LABELS", "Rótulos de botões do Xbox", "Xbox button labels", "Padrão|Default=;Não|Off=0;Sim|On=1", "Os ícones de botões do jogo com as letras do Xbox.", "The game's button prompts with Xbox letters.", 0},
    {"DM_VK_PSO_ASYNC", "Pipelines em segundo plano", "Background pipelines", "Padrão|Default=;Não|Off=0;1|1=1;2|2=2;4|4=4",
     "Compila pipelines novos fora do quadro: menos travadas, alguns desenhos atrasam.", "Builds new pipelines off the frame: fewer hitches, some draws come late.", 0},
    {"DM_VK_INSTANCE", "Desenhos instanciados", "Instanced draws", "Padrão|Default=;Não|Off=0;Sim|On=1", "Junta desenhos repetidos (menos CPU).", "Joins repeated draws (less CPU).", 0},
    {"DM_VK_CLASSIC_RP", "Render passes clássicos", "Classic render passes", "Padrão|Default=;Não|Off=0;Sim|On=1", "Outro caminho de passes de render (teste se houver problemas).", "Another render pass path (try it on trouble).", 0},
    {"DM_VK_VEGETATION", "Vegetação completa", "Full vegetation", "Padrão|Default=;Não|Off=0;Sim|On=1", "Desligar omite parte da vegetação (mais desempenho).", "Off leaves part of the vegetation out (faster).", 0},
    {"DM_VK_TEX_SOFT", "Texturas leves", "Soft textures", "Padrão|Default=;Não|Off=0;Sim|On=1", "Texturas grandes sem o nível mais fino (menos memória).", "Large textures without their finest level (less memory).", 0},
    {"DM_VK_TEX_SOFT_LEVELS", "Níveis das texturas leves", "Soft texture levels", "Padrão|Default=;1|1=1;2|2=2;3|3=3", "Quantos níveis as texturas leves deixam de fora.", "How many levels soft textures leave out.", 0},
    {"DM_VK_IMG_LIMIT_MB", "Limite do cache de texturas", "Texture cache limit", "Padrão|Default=;1 GB|1 GB=1024;2 GB|2 GB=2048;3 GB|3 GB=3072;4 GB|4 GB=4096",
     "Quanto de memória as texturas podem usar.", "How much memory the textures may use.", 0},
    {"DM_VK_IMG_PSI", "Proteção de memória", "Memory pressure guard", "Padrão|Default=;Não|Off=0;Sim|On=1", "Libera texturas quando a memória aperta.", "Frees textures when memory runs short.", 0},
    {"DM_MEM_FILEBACK", "Economia de RAM", "RAM saver", "Padrão|Default=;Não|Off=0;Sim|On=1", "Usa o armazenamento para poupar RAM.", "Uses storage to save RAM.", 0},
    {"DM_NVN_GPU_TS", "Tempo da GPU", "GPU timing", "Padrão|Default=;Por segmento|Per segment=segment;Por envio|Per submission=submission", "Como o jogo mede o tempo da GPU.", "How the game measures GPU time.", 0},
    {"DM_VK_MESH_PREPASS_SKIP", "Contorno do mesh prepass", "Mesh prepass workaround", "Padrão|Default=;Não|Off=0;Sim|On=1", "Contorno de um problema de alguns drivers.", "A workaround for some drivers.", 0},
    {"VKDRIVER", "Driver Vulkan", "Vulkan driver", "", "O driver da GPU para este jogo (os que o sistema tem).", "The GPU driver for this game (the ones the system has).", 0},
    {"DISABLE_GAMESCOPE_WSI", "Camada do Gamescope (Steam)", "Gamescope layer (Steam)", "Padrão|Default=;Desligada|Off=1",
     "Pela Steam a imagem passa pela camada do Gamescope; desligada, pelo XWayland.", "From Steam the picture goes through Gamescope's layer; off, through XWayland.", 0},
};
#define NOPTS ((int)(sizeof OPTS / sizeof *OPTS))
// the Vulkan drivers this system has: the Pocknix Turnip builds (and any icd.json under ~/.local/share/peanuts/drivers)
static char drv_label[8][160], drv_icd[8][600]; static int ndrv = -1;
static void drivers_scan(void) {
    ndrv = 0;
    const char *roots[] = {"/usr/share/pocknix/vk-arm", NULL, NULL};
    char user[1100]; snprintf(user, sizeof user, "%s/.local/share/peanuts/drivers", g_home); roots[1] = user;
    for (int r = 0; roots[r] && ndrv < 8; r++) {
        DIR *d = opendir(roots[r]); if (!d) continue;
        struct dirent *e;
        while ((e = readdir(d)) && ndrv < 8) {
            if (e->d_name[0] == '.') continue;
            char p[1400]; snprintf(p, sizeof p, "%s/%s/icd.json", roots[r], e->d_name);
            if (!is_file(p)) continue;
            snprintf(drv_label[ndrv], sizeof drv_label[0], "Turnip %s", e->d_name); snprintf(drv_icd[ndrv], sizeof drv_icd[0], "%s", p); ndrv++;
        }
        closedir(d);
    }
}
// choice i of an option: its label and value; -1 past the end
static int opt_choice(const opt_t *o, int i, char *label, size_t ln, char *val, size_t vn) {
    if (!strcmp(o->key, "VKDRIVER")) {
        if (ndrv < 0) drivers_scan();
        if (i == 0) { snprintf(label, ln, "%s", L("Do sistema", "System's")); val[0] = 0; return 0; }
        if (i - 1 < ndrv) { snprintf(label, ln, "%s", drv_label[i - 1]); snprintf(val, vn, "%s", drv_icd[i - 1]); return 0; }
        return -1;
    }
    const char *p = o->choices;
    for (int k = 0; *p; k++) {
        const char *end = strchr(p, ';'); size_t len = end ? (size_t)(end - p) : strlen(p);
        if (k == i) {
            char item[300]; snprintf(item, sizeof item, "%.*s", (int)len, p);
            char *eq = strchr(item, '='), *bar = strchr(item, '|');
            if (!eq) return -1;
            *eq = 0; snprintf(val, vn, "%s", eq + 1);
            if (bar && bar < eq) { *bar = 0; snprintf(label, ln, "%s", ui_lang ? bar + 1 : item); } else snprintf(label, ln, "%s", item);
            return 0;
        }
        if (!end) break;
        p = end + 1;
    }
    return -1;
}
static kv_t g_ini[40], g_env[60]; static int n_ini, n_env;
static char gp_ini[1300], gp_env[1300];
// The page's rows: OPTS, then this game's own options from its profile (<pack>/game.tsv, the rows the in-game menu's Game tab and the Android app
// show): option rows (a switch each), option_group rows (one choice among their members: key "@<group>"), the aspect ratio (aspect_plan rows);
// the vegetation only for a profile with mesh_vegetation_cut rows, and the frame rate cap with the profile's fps_modes
#define NDYN 40
static opt_t gs_dyn[NDYN]; static char gs_str[NDYN][4][360]; static int gs_ndyn;
static const opt_t *gs_rows[sizeof OPTS / sizeof *OPTS + NDYN]; static int gs_n;   // the rows of the tab shown
static const opt_t *gs_all[sizeof OPTS / sizeof *OPTS + NDYN]; static int gs_nall;   // every row of this game
// The page's tabs, as the in-game menu's (LT / RT): Performance, Display, Controls, Game (the profile's own), General
enum { GC_PERF, GC_DISPLAY, GC_CONTROLS, GC_GAME, GC_GENERAL, GC_N };
static int gs_cat = GC_PERF;
static const char *gc_name(int c) {
    static const char *pt[GC_N] = {"Desempenho", "Tela", "Controles", "Jogo", "Geral"}, *en[GC_N] = {"Performance", "Display", "Controls", "Game", "General"};
    return ui_lang ? en[c] : pt[c];
}
static int gs_is_dyn(const opt_t *o);
static int gc_of(const opt_t *o) {
    static const char *const perf[] = {"hud", "DM_FPS_TARGET", "DM_VK_PSO_ASYNC", "DM_VK_INSTANCE", "DM_VK_CLASSIC_RP", "DM_VK_MESH_PREPASS_SKIP", "DM_NVN_GPU_TS",
        "DM_VK_TEX_SOFT", "DM_VK_TEX_SOFT_LEVELS", "DM_VK_IMG_LIMIT_MB", "DM_VK_IMG_PSI", "DM_MEM_FILEBACK", NULL};
    static const char *const disp[] = {"window", "fullscreen", "DM_VK_STRETCH", "DM_VK_PICTURE_SIZE", "VKDRIVER", "DISABLE_GAMESCOPE_WSI", NULL};
    static const char *const ctl[] = {"DM_RUMBLE", "DM_RUMBLE_GAIN", "DM_MOTION", "DM_MOTION_INVERT", "DM_PAD_MAP", "DM_XBOX_LABELS", NULL};
    static const char *const game[] = {"DM_VK_VEGETATION", "DM_VK_PICTURE_ASPECT", NULL};
    if (gs_is_dyn(o) && strcmp(o->key, "DM_FPS_TARGET")) return GC_GAME;
    for (int i = 0; perf[i]; i++) if (!strcmp(o->key, perf[i])) return GC_PERF;
    for (int i = 0; disp[i]; i++) if (!strcmp(o->key, disp[i])) return GC_DISPLAY;
    for (int i = 0; ctl[i]; i++) if (!strcmp(o->key, ctl[i])) return GC_CONTROLS;
    for (int i = 0; game[i]; i++) if (!strcmp(o->key, game[i])) return GC_GAME;
    return GC_GENERAL;   // volume, mute, the game's language
}
static void gs_filter(void) {   // the shown tab's rows, in page order
    gs_n = 0;
    for (int c = 0; c < GC_N; c++) if (c == gs_cat) for (int i = 0; i < gs_nall; i++) if (gc_of(gs_all[i]) == c) gs_rows[gs_n++] = gs_all[i];
}
static int gc_count(int c) { int n = 0; for (int i = 0; i < gs_nall; i++) if (gc_of(gs_all[i]) == c) n++; return n; }
static struct { char name[64], members[600]; } gs_grp[8]; static int gs_ngrp;
static const opt_t *gs_add(const char *key, const char *label, const char *choices, const char *help) {
    if (gs_ndyn >= NDYN) return NULL;
    int k = gs_ndyn++;
    snprintf(gs_str[k][0], sizeof gs_str[0][0], "%s", key); snprintf(gs_str[k][1], sizeof gs_str[0][1], "%s", label);
    snprintf(gs_str[k][2], sizeof gs_str[0][2], "%s", choices); snprintf(gs_str[k][3], sizeof gs_str[0][3], "%s", help);
    gs_dyn[k] = (opt_t){gs_str[k][0], gs_str[k][1], gs_str[k][1], gs_str[k][2], gs_str[k][3], gs_str[k][3], 0};
    return &gs_dyn[k];
}
static int gs_is_dyn(const opt_t *o) { return o >= gs_dyn && o < gs_dyn + NDYN; }
static void gs_build(const game_t *g) {
    gs_ndyn = 0; gs_nall = 0; gs_ngrp = 0;
    char path[1400]; snprintf(path, sizeof path, "%s/game.tsv", g->pack);
    FILE *f = g->pack[0] ? fopen(path, "r") : NULL;
    static struct { char env[96], label[200], desc[360], group[64]; } op[32]; int nop = 0;
    static struct { char name[64], label[200], desc[360]; } gr[8]; int ngr = 0;
    int aspect = 0, veg = 0; char modes[64] = "", line[2048];
    while (f && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *c[12]; int k = 0; for (char *sv = NULL, *t = strtok_r(line, "\t", &sv); t && k < 12; t = strtok_r(NULL, "\t", &sv)) c[k++] = t;
        if (!k) continue;
        if (!strcmp(c[0], "option") && k >= 3 && nop < 32) {
            snprintf(op[nop].env, sizeof op[0].env, "%s", c[1]); snprintf(op[nop].label, sizeof op[0].label, "%s", c[2]);
            snprintf(op[nop].desc, sizeof op[0].desc, "%s", k > 3 ? c[3] : ""); op[nop].group[0] = 0;
            for (int j = 4; j < k; j++) for (char *sv = NULL, *t = strtok_r(c[j], " ", &sv); t; t = strtok_r(NULL, " ", &sv))
                if (!strncmp(t, "group=", 6)) snprintf(op[nop].group, sizeof op[0].group, "%s", t + 6);
            nop++;
        } else if (!strcmp(c[0], "option_group") && k >= 3 && ngr < 8) {
            snprintf(gr[ngr].name, sizeof gr[0].name, "%s", c[1]); snprintf(gr[ngr].label, sizeof gr[0].label, "%s", c[2]); snprintf(gr[ngr].desc, sizeof gr[0].desc, "%s", k > 3 ? c[3] : ""); ngr++;
        } else if (!strcmp(c[0], "aspect_plan")) aspect = 1;
        else if (!strcmp(c[0], "mesh_vegetation_cut")) veg = 1;
        else if (!strcmp(c[0], "fps_modes") && k >= 2) snprintf(modes, sizeof modes, "%s", c[1]);
    }
    if (f) fclose(f);
    for (int i = 0; i < NOPTS; i++) {
        const opt_t *o = &OPTS[i];
        if (!strcmp(o->key, "DM_VK_VEGETATION") && !veg) continue;   // only a game whose profile cuts vegetation
        if (!strcmp(o->key, "DM_FPS_TARGET") && modes[0]) {   // the game's own frame rate modes
            char ch[360]; size_t n = (size_t)snprintf(ch, sizeof ch, "Padrão|Default=;Do jogo|Game's own=0");
            int v[8], nv = 0; char m[64]; snprintf(m, sizeof m, "%s", modes);
            for (char *sv = NULL, *t = strtok_r(m, ",", &sv); t && nv < 8; t = strtok_r(NULL, ",", &sv)) v[nv++] = atoi(t);
            for (int j = nv - 1; j >= 0; j--) if (v[j] > 0) n += (size_t)snprintf(ch + n, n < sizeof ch ? sizeof ch - n : 0, ";%d fps|%d fps=%d", v[j], v[j], v[j]);
            const opt_t *d = gs_add(o->key, o->pt, ch, o->help_pt);
            if (d) { gs_dyn[d - gs_dyn].en = o->en; gs_dyn[d - gs_dyn].help_en = o->help_en; gs_all[gs_nall++] = d; }
            continue;
        }
        gs_all[gs_nall++] = o;
    }
    int first_dyn = gs_ndyn;
    for (int i = 0; i < ngr && gs_ngrp < 8; i++) {   // a group: one choice among its members
        char ch[360] = "Nenhum|None=", key[80]; size_t n = strlen(ch), mo = 0;
        snprintf(gs_grp[gs_ngrp].name, sizeof gs_grp[0].name, "%s", gr[i].name); gs_grp[gs_ngrp].members[0] = 0;
        for (int j = 0; j < nop; j++) if (!strcmp(op[j].group, gr[i].name)) {
            n += (size_t)snprintf(ch + n, n < sizeof ch ? sizeof ch - n : 0, ";%s|%s=%s", op[j].label, op[j].label, op[j].env);
            mo += (size_t)snprintf(gs_grp[gs_ngrp].members + mo, mo < sizeof gs_grp[0].members ? sizeof gs_grp[0].members - mo : 0, "%s%s", mo ? "," : "", op[j].env);
        }
        gs_ngrp++;
        snprintf(key, sizeof key, "@%s", gr[i].name);
        const opt_t *d = gs_add(key, gr[i].label, ch, gr[i].desc); if (d) gs_all[gs_nall++] = d;
    }
    for (int j = 0; j < nop; j++) if (!op[j].group[0]) { const opt_t *d = gs_add(op[j].env, op[j].label, "Não|Off=;Sim|On=1", op[j].desc); if (d) gs_all[gs_nall++] = d; }
    if (aspect) {
        const opt_t *d = gs_add("DM_VK_PICTURE_ASPECT", "Proporção da imagem", "Original (16:9)|As shipped (16:9)=;16:10|16:10=16:10;21:9|21:9=21:9;4:3|4:3=4:3",
                                "O jogo desenha na proporção escolhida (o perfil tem esse ajuste). Numa tela 16:9 as outras ficam com bordas.");
        if (d) { gs_dyn[d - gs_dyn].en = "Aspect ratio"; gs_dyn[d - gs_dyn].help_en = "The game draws at the chosen shape (its profile has the patch). On a 16:9 screen the others get borders."; gs_all[gs_nall++] = d; }
    }
    (void)first_dyn;
    gs_filter();
}
static void gs_load(const game_t *g) {
    ensure_game_settings((game_t *)g);
    gs_build(g);
    snprintf(gp_ini, sizeof gp_ini, "%s/settings.ini", g->save);
    snprintf(gp_env, sizeof gp_env, "%s/game.env", g->dir);
    n_ini = kv_load(gp_ini, g_ini, 40); n_env = kv_load(gp_env, g_env, 60);
}
static const char *opt_value(const opt_t *o) {
    if (o->ini) return kv_get(g_ini, n_ini, o->key);
    if (o->key[0] == '@') {   // a group: the member that is on
        for (int g = 0; g < gs_ngrp; g++) if (!strcmp(gs_grp[g].name, o->key + 1)) {
            static char m[600]; char tmp[600]; snprintf(tmp, sizeof tmp, "%s", gs_grp[g].members);
            for (char *sv = NULL, *t = strtok_r(tmp, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) { const char *v = kv_get(g_env, n_env, t); if (v && *v && strcmp(v, "0")) { snprintf(m, sizeof m, "%s", t); return m; } }
        }
        return NULL;
    }
    if (!strcmp(o->key, "VKDRIVER")) return kv_get(g_env, n_env, "VK_DRIVER_FILES");
    return kv_get(g_env, n_env, o->key);
}
static void opt_set(const opt_t *o, const char *v) {
    if (o->ini) { n_ini = kv_set(g_ini, n_ini, 40, o->key, v); kv_save(gp_ini, g_ini, n_ini, 0, NULL); return; }
    const char *val = v && v[0] ? v : NULL;
    if (o->key[0] == '@') {   // a group: its members off, the one chosen on
        for (int g = 0; g < gs_ngrp; g++) if (!strcmp(gs_grp[g].name, o->key + 1)) {
            char tmp[600]; snprintf(tmp, sizeof tmp, "%s", gs_grp[g].members);
            for (char *sv = NULL, *t = strtok_r(tmp, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) n_env = kv_set(g_env, n_env, 60, t, NULL);
        }
        if (val) n_env = kv_set(g_env, n_env, 60, val, "1");
    }
    else if (!strcmp(o->key, "VKDRIVER")) { n_env = kv_set(g_env, n_env, 60, "VK_DRIVER_FILES", val); n_env = kv_set(g_env, n_env, 60, "VK_ICD_FILENAMES", val); }
    else n_env = kv_set(g_env, n_env, 60, o->key, val);
    kv_save(gp_env, g_env, n_env, 1, "# Peanuts Native: this game's options (the builder's game page writes them; run.sh exports them)\n");
}
static int opt_index(const opt_t *o) {   // the current choice
    const char *cur = opt_value(o); char lb[200], v[600];
    for (int i = 0; opt_choice(o, i, lb, sizeof lb, v, sizeof v) == 0; i++) if ((!cur && !v[0]) || (cur && !strcmp(cur, v))) return i;
    return cur ? -1 : 0;
}

// ------------------------------------------------------------------ jobs: copy / move a game folder, back up / restore saves
static struct { pid_t pid; int kind; char src[1100], dst[1200], label[200]; long long total; uint32_t t0; } job;   // kind 1 copy, 2 move, 3 backup, 4 restore
static int job_start(int kind, const char *label, const char *src, const char *dst, char *const argv[]) {
    if (job.pid > 0) { say(L("Espere a tarefa atual terminar", "Wait for the current task to finish")); return 0; }
    memset(&job, 0, sizeof job); job.kind = kind;
    snprintf(job.label, sizeof job.label, "%s", label); snprintf(job.src, sizeof job.src, "%s", src); snprintf(job.dst, sizeof job.dst, "%s", dst);
    job.total = kind <= 2 ? dir_bytes(src, 0) : 0; job.t0 = sdl.GetTicks();
    pid_t p = fork();
    if (p == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execvp(argv[0], argv); _exit(127); }
    if (p < 0) return 0;
    job.pid = p; return 1;
}
static void job_pump(void) {
    if (job.pid <= 0) return;
    int st = 0; pid_t r = waitpid(job.pid, &st, WNOHANG);
    if (r != job.pid) return;
    int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
    job.pid = 0;
    if (ok && job.kind == 2) rm_rf(job.src);   // a move between file systems: the copy is complete, the original goes
    char s[300];
    snprintf(s, sizeof s, "%s: %s", job.label, ok ? L("concluído", "done") : L("falhou", "failed"));
    say(s);
    scan_library(); detect_games(); cache_clear();
}
static void job_card(void) {
    if (job.pid <= 0) return;
    int w = 900, h = 150, x = (DW - w) / 2, y = DH - 300;
    rrect(x, y, w, h, 24, (SDL_Color){30, 38, 54, 250});
    text(x + 40, y + 26, F_ROW, job.label, U_TEXT, w - 80);
    int pct = -1;
    if (job.total > 0) { long long done = dir_bytes(job.dst, 0); pct = (int)(done * 100 / job.total); if (pct > 99) pct = 99; }
    rrect(x + 40, y + 88, w - 80, 14, 7, U_BG2);
    if (pct >= 0) rrect(x + 40, y + 88, (w - 80) * pct / 100, 14, 7, U_ACC);
    else { int t = (int)((sdl.GetTicks() - job.t0) / 6 % (w - 200)); rrect(x + 40 + t, y + 88, 120, 14, 7, U_ACC); }
}

// ------------------------------------------------------------------ Steam shortcut
#include "steam.c"

// ------------------------------------------------------------------ game page
static game_t *gpage(void) { return cur_game >= 0 && cur_game < ngames ? &games[cur_game] : NULL; }
static const char *GACT_PT[] = {"Jogar", "Configurações do jogo", "Adicionar à Steam", "Recompilar", "Copiar para…", "Mover para…", "Saves", "Remover jogo"};
static const char *GACT_EN[] = {"Play", "Game settings", "Add to Steam", "Rebuild", "Copy to…", "Move to…", "Saves", "Remove game"};
#define NGACT 8
static int dest_for;   // 1 copy, 2 move
static void do_remove(void) {
    game_t *g = gpage(); if (!g || !g->dir[0]) return;
    rm_rf(g->dir); say(L("Jogo removido", "Game removed"));
    scan_library(); detect_games(); cur_game = -1; lib_sel = 0; go(SCR_LIB);
}
static void do_rebuild(void) {
    game_t *g = gpage(); if (!g) return;
    int found = -1;
    for (int i = 0; i < ndet; i++) if (!strncmp(det[i].app, g->tid, 13)) found = i;
    if (found < 0) { say(L("O arquivo do jogo não está na pasta dos jogos", "The game's dump is not in the games folder")); return; }
    if (bld.active && !strcmp(det[found].app, qapp)) { say(L("Este jogo já está sendo instalado", "This game is installing already")); go(SCR_INSTALL); return; }
    int busy = bld.active || qactive;
    if (!busy) for (int i = 0; i < ndet; i++) det[i].sel = 0;   // idle: marks left over are not a queue; busy: this one joins its end
    if (queue_add(found)) { if (busy) say(L("Entrou na fila de instalação", "Joined the install queue")); go(SCR_INSTALL); }
}
static void scr_game(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    lib_backdrop(g);
    int cs = 460, cx = 110, cy = 150;
    rrect(cx - 10, cy - 10, cs + 20, cs + 20, 28, (SDL_Color){255, 255, 255, 30});
    draw_cover(g->tid, g->dir, g->name, cx, cy, cs, cs, 255);
    char t[256], v[120], st[80], sz[40]; SDL_Color sc;
    pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v); status_of(g, st, sizeof st, &sc);
    static char sz_for[700]; static long long sz_b;
    if (strcmp(sz_for, g->dir)) { snprintf(sz_for, sizeof sz_for, "%s", g->dir); sz_b = dir_bytes(g->dir, 0); }
    size_text(sz_b, sz, sizeof sz);
    text(cx, cy + cs + 36, F_BIG, t, U_TEXT, cs + 200);
    char line[300]; snprintf(line, sizeof line, "%s  ·  %s", v, sz);
    text(cx, cy + cs + 90, F_SMALL, line, U_DIM, cs + 200);
    circle(cx + 8, cy + cs + 148, 7, sc); text(cx + 26, cy + cs + 134, F_SMALL, st, sc, 400);
    {   // what is behind (game_status.py), in words, beside the title id
        int sb = stale_bits(g->dir); char why[300] = "";
        const char *nm[] = {L("host", "host"), L("código", "code"), L("shaders", "shaders"), "game.tsv", "pairs.bin"};
        for (int b = 0; b < 5; b++) if (sb & (1 << b)) { size_t l = strlen(why); snprintf(why + l, sizeof why - l, "%s%s", l ? ", " : "", nm[b]); }
        char tl[400]; int soft = (sb & (ST_HOST | ST_HOST_MUST | ST_CODE | ST_SHADERS)) == ST_HOST;   // only host improvements: offered, not needed
        if (soft) snprintf(tl, sizeof tl, "%s   ·   %s", g->tid, L("Melhorias do host disponíveis (opcional)", "Host improvements available (optional)"));
        else if (why[0]) snprintf(tl, sizeof tl, "%s   ·   %s %s", g->tid, L("Desatualizado:", "Out of date:"), why);
        else snprintf(tl, sizeof tl, "%s", g->tid);
        text(cx, cy + cs + 180, F_TINY, tl, soft ? U_DIM : why[0] ? U_WARN : U_FAINT, cs + 260);
    }
    // the actions
    int ax = 760, ay = 150, aw = DW - ax - 90, ah = 86;
    for (int i = 0; i < NGACT; i++) {
        int y = ay + i * (ah + 12), on = i == game_sel;
        rrect(ax, y, aw, ah, 20, on ? U_SEL : (SDL_Color){24, 29, 39, 235});
        SDL_Color c = i == 0 ? U_OK : i == NGACT - 1 ? U_BAD : U_TEXT;
        const char *lab = ui_lang ? GACT_EN[i] : GACT_PT[i];
        char tmp[200];
        if (i == 2 && steam_has(g)) { snprintf(tmp, sizeof tmp, "%s", L("Atualizar atalho na Steam", "Update the Steam shortcut")); lab = tmp; }
        if (i == 3) {   // rebuild becomes the update when something is behind: only what is needed is redone
            int sb = stale_bits(g->dir);
            if (sb & (ST_CODE | ST_SHADERS)) { snprintf(tmp, sizeof tmp, "%s", L("Atualizar o jogo (perfil novo)", "Update the game (new profile)")); lab = tmp; c = U_WARN; }
            else if (sb & ST_HOST) { snprintf(tmp, sizeof tmp, "%s", L("Atualizar o host do jogo", "Update the game's host")); lab = tmp; if (sb & ST_HOST_MUST) c = U_WARN; }
        }
        text(ax + 40, y + 24, F_ROW, lab, on ? U_TEXT : c, aw - 80);
    }
    const char *h[] = {"A", L("Escolher", "Select"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void game_handle(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    if (edge_up() && game_sel > 0) game_sel--;
    if (edge_down() && game_sel < NGACT - 1) game_sel++;
    if (press_b()) { go(SCR_LIB); return; }
    if (!press_a()) return;
    switch (game_sel) {
        case 0: cache_clear(); play_game(g); break;
        case 1: gs_load(g); gs_sel = 0; go(SCR_GAMESET); break;
        case 2: { char err[300] = ""; int r = steam_add(g, err, sizeof err); say(r ? (r == 2 ? L("Atalho adicionado: reinicie a Steam para ver", "Shortcut added: restart Steam to see it") : L("Atalho atualizado", "Shortcut updated")) : err); break; }
        case 3: {
            int sb = stale_bits(g->dir);
            ask(sb & (ST_CODE | ST_SHADERS) ? L("Atualizar este jogo agora? Ele é recompilado com o perfil novo.", "Update this game now? It is rebuilt with the new profile.")
                : sb & ST_HOST ? L("Compilar o host deste jogo de novo? Leva alguns minutos.", "Build this game's host again? It takes a few minutes.")
                : L("Recompilar este jogo agora?", "Rebuild this game now?"), do_rebuild);
            break;
        }
        case 4: case 5: dest_for = game_sel == 4 ? 1 : 2; dest_ui_sel = 0; go(SCR_DEST); break;
        case 6: saves_sel = 0; go(SCR_SAVES); break;
        case 7: { char q[400]; pretty_name(g->name, q, sizeof q); char t2[500]; snprintf(t2, sizeof t2, "%s \"%s\"? %s", L("Remover", "Remove"), q, L("A pasta e o save dele serão apagados.", "Its folder and save will be deleted.")); ask(t2, do_remove); break; }
    }
}
// ---------- game settings
static void scr_gameset(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, (SDL_Color){20, 26, 38, 255}, (SDL_Color){11, 13, 18, 255});
    draw_cover(g->tid, g->dir, g->name, 70, 26, 70, 70, 255);
    char t[256]; pretty_name(g->name, t, sizeof t);
    text(166, 26, F_BIG, t, U_TEXT, DW - 400);
    text(166, 72, F_SMALL, L("Configurações deste jogo", "This game's settings"), U_DIM, 0);
    {   // the tabs (LT / RT); the Game tab counts the profile's own options
        int tx = 70, ty = 124;
        glyph(tx, ty + 14, "LT"); tx += 60;
        for (int c = 0; c < GC_N; c++) {
            char nm[80]; int k = gc_count(c);
            if (c == GC_GAME) snprintf(nm, sizeof nm, "%s (%d)", gc_name(c), k); else snprintf(nm, sizeof nm, "%s", gc_name(c));
            int tw = text_w(F_SMALL, nm) + 36;
            if (c == gs_cat) { rrect(tx, ty, tw, 40, 20, U_SEL); text(tx + 18, ty + 6, F_SMALL, nm, U_TEXT, 0); }
            else text(tx + 18, ty + 6, F_SMALL, nm, c == GC_GAME && k ? U_WARN : U_DIM, 0);
            tx += tw + 8;
        }
        glyph(tx + 6, ty + 14, "RT");
    }
    if (gs_sel >= gs_n) gs_sel = gs_n - 1; if (gs_sel < 0) gs_sel = 0;
    int x = 70, y = 190, w = DW - 140, rh = 72, vis = 9, top = gs_sel - vis + 1; if (top < 0) top = 0;
    if (!gs_n) {   // the Game tab of a game whose profile brings nothing
        rrect(x, y, w, 160, 20, U_CARD);
        text(x + 30, y + 30, F_ROW, L("Este jogo não tem opções próprias", "This game has no options of its own"), U_TEXT, w - 60);
        text(x + 30, y + 86, F_SMALL, L("O perfil dele não traz opções, proporção da imagem nem vegetação.", "Its profile brings no options, aspect ratio or vegetation."), U_DIM, w - 60);
    }
    for (int i = top; i < gs_n && i < top + vis; i++) {
        const opt_t *o = gs_rows[i]; int ry = y + (i - top) * rh, on = i == gs_sel;
        if (i > 0 && (!strcmp(o->key, "DM_VK_PSO_ASYNC") || !strcmp(o->key, "DM_VK_TEX_SOFT") || !strcmp(o->key, "VKDRIVER") || !strcmp(o->key, "DM_PAD_MAP") || !strcmp(o->key, "DM_MOTION")
                      || (gs_is_dyn(o) && !gs_is_dyn(gs_rows[i - 1])))) fill(x, ry - 4, w, 1, U_LINE);   // the tab's groups: frame rate / graphics / memory, picture / system, rumble / motion / buttons
        rrect(x, ry + 2, w, rh - 10, 16, on ? U_SEL : U_CARD);
        if (gs_is_dyn(o) && strcmp(o->key, "DM_FPS_TARGET")) rrect(x + 10, ry + 20, 6, rh - 46, 3, U_WARN);   // this game's own option (its profile)
        text(x + 30, ry + 16, F_ROW, ui_lang ? o->en : o->pt, U_TEXT, w / 2);
        int ci = opt_index(o); char lb[200] = "", v[600];
        if (ci < 0) snprintf(lb, sizeof lb, "%s", opt_value(o)); else opt_choice(o, ci, lb, sizeof lb, v, sizeof v);
        int lw = text_w(F_ROW, lb);
        text(x + w - 80 - lw, ry + 16, F_ROW, lb, ci > 0 ? U_ACC : U_DIM, 0);
        if (on) { text(x + w - 120 - lw, ry + 16, F_ROW, "‹", U_DIM, 0); text(x + w - 56, ry + 16, F_ROW, "›", U_DIM, 0); }
    }
    if (gs_n > vis) { int th = vis * rh - 10, bh = th * vis / gs_n, by = y + (th - bh) * top / (gs_n - vis); rrect(x + w + 12, y, 6, th, 3, U_CARD); rrect(x + w + 12, by, 6, bh, 3, U_DIM); }
    if (gs_n) {
        const opt_t *o = gs_rows[gs_sel];
        rrect(x, DH - 190, w, 84, 18, U_BG2);
        text(x + 30, DH - 172, F_SMALL, ui_lang ? o->help_en : o->help_pt, U_DIM, w - 60);
    }
    const char *h[] = {"‹ ›", L("Mudar", "Change"), "X", L("Restaurar padrão", "Reset to default"), "LT RT", L("Categoria", "Category"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void gameset_handle(void) {
    if (edge_up() && gs_sel > 0) gs_sel--;
    if (edge_down() && gs_sel < gs_n - 1) gs_sel++;
    if (press_b()) { go(SCR_GAME); return; }
    if (press_lt()) { gs_cat = (gs_cat + GC_N - 1) % GC_N; gs_filter(); gs_sel = 0; cache_clear(); return; }
    if (press_rt()) { gs_cat = (gs_cat + 1) % GC_N; gs_filter(); gs_sel = 0; cache_clear(); return; }
    if (gs_sel >= gs_n) return;
    const opt_t *o = gs_rows[gs_sel];
    int dir = edge_right() || press_a() ? 1 : edge_left() ? -1 : 0;
    if (press_x()) {
        if (o->ini) { const char *def = !strcmp(o->key, "window") ? WINDOWS[def_window] : !strcmp(o->key, "fullscreen") ? (def_fullscreen ? "1" : "0")
                                       : !strcmp(o->key, "volume") ? "80" : !strcmp(o->key, "hud") ? (def_hud ? "1" : "0") : "0"; opt_set(o, def); }
        else opt_set(o, NULL);
        cache_clear(); return;
    }
    if (!dir) return;
    int n = 0; char lb[200], v[600];
    while (opt_choice(o, n, lb, sizeof lb, v, sizeof v) == 0) n++;
    if (!n) return;
    int i = opt_index(o); if (i < 0) i = 0;
    i = (i + dir + n) % n;
    opt_choice(o, i, lb, sizeof lb, v, sizeof v);
    opt_set(o, v[0] ? v : (o->ini ? "0" : NULL));
    cache_clear();
}
// ---------- saves
static char bk_dir[1300]; static char bk_name[64][80]; static int nbk;
static void saves_scan(const game_t *g) {
    char tid[17]; snprintf(tid, sizeof tid, "%.16s", g->tid);
    snprintf(bk_dir, sizeof bk_dir, "%s/peanuts-saves/%s", g_home, tid);
    nbk = 0; DIR *d = opendir(bk_dir); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && nbk < 64) { size_t l = strlen(e->d_name); if (l > 7 && !strcmp(e->d_name + l - 7, ".tar.gz")) snprintf(bk_name[nbk++], 80, "%s", e->d_name); }
    closedir(d);
    for (int i = 0; i < nbk; i++) for (int j = i + 1; j < nbk; j++) if (strcmp(bk_name[i], bk_name[j]) < 0) { char t[80]; memcpy(t, bk_name[i], 80); memcpy(bk_name[i], bk_name[j], 80); memcpy(bk_name[j], t, 80); }
}
static void save_backup(void) {
    game_t *g = gpage(); if (!g) return;
    saves_scan(g); mkdir_p(bk_dir);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d.tar.gz", bk_dir, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    char *argv[] = {"tar", "-czf", out, "-C", g->dir, "save", NULL};
    job_start(3, L("Backup do save", "Save backup"), g->save, out, argv);
}
static char restore_pick[80];
static void save_restore(void) {
    game_t *g = gpage(); if (!g) return;
    char in[1500]; snprintf(in, sizeof in, "%s/%s", bk_dir, restore_pick);
    char old[1300]; snprintf(old, sizeof old, "%s.before-restore", g->save); rm_rf(old); rename(g->save, old);   // the current save stays beside it until the restore is done
    char *argv[] = {"tar", "-xzf", in, "-C", g->dir, NULL};
    job_start(4, L("Restaurar save", "Restore save"), in, g->save, argv);
}
static void scr_saves(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, (SDL_Color){20, 26, 38, 255}, (SDL_Color){11, 13, 18, 255});
    char t[256]; pretty_name(g->name, t, sizeof t);
    text(70, 26, F_BIG, L("Saves", "Saves"), U_TEXT, 0); text(70, 72, F_SMALL, t, U_DIM, DW - 200);
    static uint32_t last; if (sdl.GetTicks() - last > 1500) { last = sdl.GetTicks(); saves_scan(g); }
    int x = 70, y = 150, w = DW - 140, rh = 84;
    rrect(x, y, w, rh - 12, 18, saves_sel == 0 ? U_SEL : U_CARD);
    text(x + 30, y + 18, F_ROW, L("Fazer backup agora", "Back up now"), U_OK, 0);
    char where[1400]; snprintf(where, sizeof where, "%s", bk_dir); text_right(x + w - 30, y + 24, F_SMALL, where, U_FAINT);
    if (!nbk) text(x + 30, y + rh + 30, F_SMALL, L("Nenhum backup ainda.", "No backups yet."), U_DIM, 0);
    for (int i = 0; i < nbk && i < 8; i++) {
        int ry = y + (i + 1) * rh, on = saves_sel == i + 1;
        rrect(x, ry, w, rh - 12, 18, on ? U_SEL : U_CARD);
        char d[80]; snprintf(d, sizeof d, "%.19s", bk_name[i]); for (char *p = d; *p; p++) if (*p == '_') *p = ' ';
        text(x + 30, ry + 18, F_ROW, d, U_TEXT, 0);
        text_right(x + w - 30, ry + 24, F_SMALL, L("A restaura", "A restores"), U_DIM);
    }
    job_card();
    const char *h[] = {"A", L("Escolher", "Select"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void saves_handle(void) {
    int n = 1 + (nbk < 8 ? nbk : 8);
    if (edge_up() && saves_sel > 0) saves_sel--;
    if (edge_down() && saves_sel < n - 1) saves_sel++;
    if (press_b()) { go(SCR_GAME); return; }
    if (!press_a()) return;
    if (saves_sel == 0) save_backup();
    else { snprintf(restore_pick, sizeof restore_pick, "%s", bk_name[saves_sel - 1]); ask(L("Restaurar este backup? O save atual fica guardado ao lado (save.before-restore).", "Restore this backup? The current save is kept beside it (save.before-restore)."), save_restore); }
}
// ---------- copy / move destination
static char du_path[6][1024], du_label[6][200]; static int ndu;
static void du_build(void) {
    ndu = 0;
    snprintf(du_path[ndu], 1024, "%s/peanuts-games", g_home); snprintf(du_label[ndu++], 200, "Home");
    FILE *f = fopen("/proc/mounts", "r");
    if (f) {
        char line[1400];
        while (ndu < 5 && fgets(line, sizeof line, f)) {
            char dev[300], mnt[1000], type[80], opts[400];
            if (sscanf(line, "%299s %999s %79s %399s", dev, mnt, type, opts) != 4) continue;
            if (strncmp(mnt, "/run/media/", 11) && strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5)) continue;
            if (!strcmp(opts, "ro") || !strncmp(opts, "ro,", 3)) continue;
            snprintf(du_path[ndu], 1024, "%s/peanuts-games", mnt); snprintf(du_label[ndu++], 200, "%s  (%s)", L("Cartão SD", "SD card"), mnt);
        }
        fclose(f);
    }
    du_path[ndu][0] = 0; snprintf(du_label[ndu++], 200, "%s", L("Outra pasta…", "Another folder…"));
}
static void copy_to(const char *parent) {
    game_t *g = gpage(); if (!g || !g->dir[0]) return;
    const char *bn = strrchr(g->dir, '/'); bn = bn ? bn + 1 : g->dir;
    char dst[1300]; snprintf(dst, sizeof dst, "%s/%s", parent, bn);
    if (!strcmp(dst, g->dir)) { say(L("O jogo já está aí", "The game is already there")); return; }
    if (is_dir(dst)) { say(L("Já existe um jogo com esse nome no destino", "A game with that name is already there")); return; }
    mkdir_p(parent);
    if (dest_for == 2 && !rename(g->dir, dst)) { say(L("Jogo movido", "Game moved")); scan_library(); go(SCR_LIB); return; }   // the same file system: instant
    char *argv[] = {"cp", "-a", g->dir, (char *)parent, NULL};
    char lab[300]; char pn[256]; pretty_name(g->name, pn, sizeof pn);
    snprintf(lab, sizeof lab, "%s %s", dest_for == 2 ? L("Movendo", "Moving") : L("Copiando", "Copying"), pn);
    if (job_start(dest_for, lab, g->dir, dst, argv)) go(SCR_GAME);
}
void ui_copy_pick_done(const char *path) { copy_to(path); }
static void scr_dest(void) {
    if (!ndu) du_build();
    fill(0, 0, DW, DH, U_BG);
    text(70, 40, F_TITLE, dest_for == 2 ? L("Mover para…", "Move to…") : L("Copiar para…", "Copy to…"), U_TEXT, 0);
    text(70, 112, F_SMALL, L("A pasta do jogo funciona sozinha em qualquer lugar (e em outro console).", "The game folder works on its own anywhere (and on another console)."), U_DIM, DW - 140);
    int x = 70, y = 190, w = DW - 140, rh = 104;
    for (int i = 0; i < ndu; i++) {
        int ry = y + i * rh, on = i == dest_ui_sel;
        rrect(x, ry, w, rh - 14, 20, on ? U_SEL : U_CARD);
        text(x + 34, ry + 12, F_ROW, du_label[i], U_TEXT, w - 80);
        if (du_path[i][0]) text(x + 34, ry + 52, F_SMALL, du_path[i], U_DIM, w - 80);
    }
    const char *h[] = {"A", L("Escolher", "Select"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void dest_ui_handle(void) {
    if (!ndu) du_build();
    if (edge_up() && dest_ui_sel > 0) dest_ui_sel--;
    if (edge_down() && dest_ui_sel < ndu - 1) dest_ui_sel++;
    if (press_b()) { ndu = 0; go(SCR_GAME); return; }
    if (!press_a()) return;
    if (!du_path[dest_ui_sel][0]) { ndu = 0; go(SCR_GAME); pick_start(PICK_COPYDEST); return; }
    char p[1024]; snprintf(p, sizeof p, "%s", du_path[dest_ui_sel]); ndu = 0; go(SCR_GAME); copy_to(p);
}

// ------------------------------------------------------------------ settings
// Sub-tabs (L2 / R2; L1 / R1 stay the app's sections): General, Folders, Display, Audio, Controls, System
enum { S_LANG, S_VIEW, S_GAMES, S_ADDONS, S_KEYS, S_DEST, S_WIN, S_FULL, S_VOL, S_HUD, S_TOOLS, S_LOG, S_WIZ, S_QUIT,
       S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, S_PADMAP, S_UPDATE, S_N };

// ---------- Button mapping (Settings › Controls): which physical button presses which Switch button, the host's DM_PAD_MAP (input_linux.c map_load).
// The physical buttons by position, with an Xbox pad's labels (as Android names them); the default puts the Switch's buttons on the same positions
#define PM_N 16
static const char *const PM_SRC[PM_N] = {"BUTTON_A", "BUTTON_B", "BUTTON_X", "BUTTON_Y", "BUTTON_L1", "BUTTON_R1", "BUTTON_L2", "BUTTON_R2",
    "BUTTON_SELECT", "BUTTON_START", "BUTTON_THUMBL", "BUTTON_THUMBR", "DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT"};
static const char *pm_src_label(int i) {
    static const char *const pt[PM_N] = {"A (embaixo)", "B (direita)", "X (esquerda)", "Y (em cima)", "LB / L1", "RB / R1", "LT / L2", "RT / R2",
        "View / Select", "Menu / Start", "Analógico esquerdo (clique)", "Analógico direito (clique)", "Direcional: cima", "Direcional: baixo", "Direcional: esquerda", "Direcional: direita"};
    static const char *const en[PM_N] = {"A (bottom)", "B (right)", "X (left)", "Y (top)", "LB / L1", "RB / R1", "LT / L2", "RT / R2",
        "View / Select", "Menu / Start", "Left stick (click)", "Right stick (click)", "D-pad: up", "D-pad: down", "D-pad: left", "D-pad: right"};
    return ui_lang ? en[i] : pt[i];
}
#define PM_SW_N 17
static const char *const PM_SW[PM_SW_N] = {"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "LS", "RS", "PLUS", "MINUS", "UP", "DOWN", "LEFT", "RIGHT", "NONE"};
static const char *pm_sw_label(int k) {
    static const char *const pt[PM_SW_N] = {"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "Clique do analógico L", "Clique do analógico R", "+ (Plus)", "- (Minus)",
        "Direcional cima", "Direcional baixo", "Direcional esquerda", "Direcional direita", "Nada"};
    static const char *const en[PM_SW_N] = {"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "L stick click", "R stick click", "+ (Plus)", "- (Minus)",
        "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Nothing"};
    return ui_lang ? en[k] : pt[k];
}
static const int PM_POS[PM_N] = {1, 0, 3, 2, 4, 5, 6, 7, 11, 10, 8, 9, 12, 13, 14, 15};   // by position (the host's default): A→B, B→A, X→Y, Y→X
static const int PM_LAB[PM_N] = {0, 1, 2, 3, 4, 5, 6, 7, 11, 10, 8, 9, 12, 13, 14, 15};   // by label: an Xbox pad's A is the Switch's A
// The presets, two ways to confirm: Xbox (the letters as written: the bottom button confirms) and Nintendo (the Switch's own positions: the right
// button confirms; the host's default)
enum { PRE_XBOX, PRE_NIN, PRE_N };
static const int *const PM_PRESET[PRE_N] = {PM_LAB, PM_POS};
static const char *pm_preset_desc(int k) {
    return k == PRE_XBOX ? L("Confirma com o botão de baixo: o A do Xbox é o A", "Confirm with the bottom button: the Xbox A is A")
         : L("Confirma com o botão da direita, como no Switch", "Confirm with the right button, as on a Switch");
}
static int pm_cur[PM_N], pm_sel;
static void pm_parse(const char *spec, int *m) {   // a DM_PAD_MAP spec over the default
    memcpy(m, PM_POS, sizeof PM_POS);
    char s[600]; snprintf(s, sizeof s, "%s", spec ? spec : "");
    for (char *save = NULL, *t = strtok_r(s, ", ", &save); t; t = strtok_r(NULL, ", ", &save)) {
        char *eq = strchr(t, '='); if (!eq) continue; *eq = 0;
        for (int i = 0; i < PM_N; i++) if (!strcasecmp(t, PM_SRC[i])) for (int k = 0; k < PM_SW_N; k++) if (!strcasecmp(eq + 1, PM_SW[k])) m[i] = k;
    }
}
static void pm_spec(const int *m, char *out, size_t n) {   // only what differs from the default
    out[0] = 0; size_t o = 0;
    for (int i = 0; i < PM_N; i++) if (m[i] != PM_POS[i]) o += (size_t)snprintf(out + o, o < n ? n - o : 0, "%s%s=%s", o ? "," : "", PM_SRC[i], PM_SW[m[i]]);
}
static int pm_kind_m(const int *m) { for (int k = 0; k < PRE_N; k++) if (!memcmp(m, PM_PRESET[k], sizeof(int) * PM_N)) return k; return PRE_N; }   // a preset, or PRE_N: custom
static int pm_kind(const char *spec) { int m[PM_N]; pm_parse(spec, m); return pm_kind_m(m); }
static const char *pm_kind_label(int k) { return k == PRE_XBOX ? "Xbox" : k == PRE_NIN ? "Nintendo" : L("Personalizado", "Custom"); }
static void pm_store(const int *m) { pm_spec(m, ctl_padmap, sizeof ctl_padmap); save_config(); }
// The editor lists the Switch's buttons; each row shows the controller button(s) that press it. Above them: detect the controller
// (and map it so the labels line up), and map in sequence (a small window asks for each Switch button in turn). A on a button opens
// a small window that takes the next controller button pressed; a button that already pressed something else swaps with it.
// The controller is read here through SDL, by position like the host (input_linux.c src_of): the builder and the game see the same
// pad (in Game Mode, Steam's virtual pad with the player's Steam Input layout).
static const int PM_ROWS[PM_N] = {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 8, 9, 12, 13, 14, 15};   // the Switch buttons (PM_SW) in list order
enum { PM_ACT_AUTO, PM_ACT_SEQ, PM_ACT_N };   // the rows above the buttons
#define PM_LIST (PM_ACT_N + PM_N)
#define PM_NONE 16                            // PM_SW's NONE
#define PM_HOLD_MS 2000                       // holding a button this long cancels the small window
#define PM_WAIT_MS 8000                       // no button this long: sequence skips the button (it stays without one), single closes
enum { PMP_NONE, PMP_AUTO, PMP_SEQ, PMP_ONE };
static int pm_pop, pm_step, pm_held = -1, pm_wait_up, pm_old[PM_N];
static uint32_t pm_t0, pm_hold0;
static char pm_note[200];

static int pm_type(void) { return pad && sdl.GameControllerGetType ? sdl.GameControllerGetType(pad) : 0; }   // SDL_GameControllerType
static int pm_is_nintendo(void) { int t = pm_type(); return t == 5 || t == 11 || t == 12 || t == 13; }
// a controller button (PM_SRC order) down, by position. SDL names a Nintendo controller's face buttons by their labels
// (SDL_GAMECONTROLLER_USE_BUTTON_LABELS, on unless set to 0), every other controller's by position.
static int pm_phys_down(int s) {
    static const int SB[PM_N] = {0, 1, 2, 3, 9, 10, -1, -1, 4, 6, 7, 8, 11, 12, 13, 14};   // SDL_CONTROLLER_BUTTON_*
    if (!pad) return 0;
    if (s == 6) return ax(4) > 16000;   // the triggers are axes
    if (s == 7) return ax(5) > 16000;
    int k = SB[s];
    if (s < 4 && pm_is_nintendo()) { const char *h = getenv("SDL_GAMECONTROLLER_USE_BUTTON_LABELS"); if (!h || strcmp(h, "0")) { static const int NL[4] = {1, 0, 3, 2}; k = NL[s]; } }
    return b(k);
}
// the controller's family and the map that suits it (*lab 1: by label, 0: by position): the labels line up with the Switch's
static const char *pm_family(int *pre) {   // the controller's family and the preset whose labels line up with it
    int v = pad && sdl.GameControllerGetVendor ? sdl.GameControllerGetVendor(pad) : 0, t = pm_type();
    if (v == 0x28de) { *pre = PRE_XBOX; return L("Steam (letras do Xbox)", "Steam (Xbox letters)"); }
    switch (t) {
        case 1: case 2: *pre = PRE_XBOX; return "Xbox";
        case 3: case 4: case 7: *pre = PRE_XBOX; return L("PlayStation (confirma embaixo)", "PlayStation (confirms at the bottom)");
        case 5: case 11: case 12: case 13: *pre = PRE_NIN; return "Nintendo";
        default: *pre = PRE_XBOX; return L("Genérico (letras do Xbox)", "Generic (Xbox letters)");
    }
}
// physical p presses Switch button k; whatever pressed k before takes p's old button (a swap, no Switch button is left without one)
static void pm_assign(int *m, int p, int k) {
    int old = m[p]; if (old == k) return;
    for (int q = 0; q < PM_N; q++) if (q != p && m[q] == k) m[q] = old;
    m[p] = k;
}
// the controller buttons that press Switch button k, "A (embaixo) + LB / L1", or "Nada"
static void pm_who(const int *m, int k, char *out, size_t n) {
    out[0] = 0; size_t o = 0;
    for (int p = 0; p < PM_N; p++) if (m[p] == k) o += (size_t)snprintf(out + o, o < n ? n - o : 0, "%s%s", o ? " + " : "", pm_src_label(p));
    if (!out[0]) snprintf(out, n, "%s", pm_sw_label(PM_NONE));
}
static int pm_row_default(const int *m, int k) { for (int p = 0; p < PM_N; p++) if ((m[p] == k) != (PM_POS[p] == k)) return 0; return 1; }

static void pm_open(int kind) {
    if (kind != PMP_AUTO && !pad) { say(L("Nenhum controle encontrado: conecte um e tente de novo.", "No controller found: connect one and try again.")); return; }
    pm_pop = kind; pm_held = -1; pm_wait_up = 1; pm_t0 = sdl.GetTicks(); pm_note[0] = 0; pm_step = 0;
    memcpy(pm_old, pm_cur, sizeof pm_old);
    if (kind == PMP_SEQ) for (int p = 0; p < PM_N; p++) pm_cur[p] = PM_NONE;
}
// the next controller button: >= 0 released (taken), -1 nothing yet, -2 cancelled (held, or Esc), -3 no button in time
static int pm_capture(void) {
    uint32_t now = sdl.GetTicks();
    if (k_b) return -2;
    int any = -1; for (int s = 0; s < PM_N; s++) if (pm_phys_down(s)) { any = s; break; }
    if (pm_wait_up) { if (any < 0) { pm_wait_up = 0; pm_t0 = now; } return -1; }   // the press that opened the window, or the last one
    if (pm_held >= 0) {
        if (pm_phys_down(pm_held)) { if (now - pm_hold0 >= PM_HOLD_MS) { pm_held = -1; return -2; } return -1; }
        int s = pm_held; pm_held = -1; pm_t0 = now; pm_wait_up = any >= 0; return s;
    }
    if (any >= 0) { pm_held = any; pm_hold0 = now; return -1; }
    if (now - pm_t0 >= PM_WAIT_MS) { pm_t0 = now; return -3; }
    return -1;
}
static void pm_pop_handle(void) {
    if (pm_pop == PMP_AUTO) {
        int lab; pm_family(&lab);
        if (press_b()) { pm_pop = PMP_NONE; return; }
        if (press_a() && pad) { memcpy(pm_cur, PM_PRESET[lab], sizeof pm_cur); pm_store(pm_cur); pm_pop = PMP_NONE; say(L("Mapeamento automático aplicado.", "Automatic mapping applied.")); }
        return;
    }
    int r = pm_capture();
    if (r == -1) return;
    if (r == -2) { memcpy(pm_cur, pm_old, sizeof pm_cur); pm_pop = PMP_NONE; say(L("Mapeamento cancelado: nada mudou.", "Mapping cancelled: nothing changed.")); return; }
    if (pm_pop == PMP_ONE) {
        if (r >= 0) { pm_assign(pm_cur, r, PM_ROWS[pm_sel - PM_ACT_N]); pm_store(pm_cur); }
        pm_pop = PMP_NONE; return;
    }
    // sequence
    if (r >= 0) {
        if (pm_cur[r] != PM_NONE) {
            snprintf(pm_note, sizeof pm_note, L("%s já faz %s: aperte outro botão.", "%s already presses %s: press another button."), pm_src_label(r), pm_sw_label(pm_cur[r]));
            return;
        }
        pm_cur[r] = PM_ROWS[pm_step];
    }
    pm_note[0] = 0;
    if (++pm_step >= PM_N) { pm_store(pm_cur); pm_pop = PMP_NONE; say(L("Mapeamento em sequência salvo.", "Sequence mapping saved.")); }
}
static void pm_pop_draw(void) {
    ui_blend(1);
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    int w = 1060, h = pm_pop == PMP_AUTO ? 440 : 460, x = (DW - w) / 2, y = (DH - h) / 2;
    rrect(x, y, w, h, 30, U_CARD);
    char t[300];
    if (pm_pop == PMP_AUTO) {
        text(x + 50, y + 40, F_BIG, L("Detectar controle", "Detect controller"), U_TEXT, w - 100);
        if (!pad) {
            text(x + 50, y + 130, F_ROW, L("Nenhum controle encontrado.", "No controller found."), U_BAD, w - 100);
            text(x + 50, y + 190, F_SMALL, L("Conecte um controle (ou abra pelo modo de jogo da Steam) e tente de novo.", "Connect a controller (or open from Steam's Game Mode) and try again."), U_DIM, w - 100);
        } else {
            int lab; const char *fam = pm_family(&lab);
            int v = sdl.GameControllerGetVendor ? sdl.GameControllerGetVendor(pad) : 0, p = sdl.GameControllerGetProduct ? sdl.GameControllerGetProduct(pad) : 0;
            const char *nm = sdl.GameControllerName(pad);
            text(x + 50, y + 120, F_ROW, nm ? nm : "?", U_TEXT, w - 100);
            snprintf(t, sizeof t, "%s  ·  %04x:%04x", fam, v, p);
            text(x + 50, y + 172, F_SMALL, t, U_DIM, w - 100);
            text(x + 50, y + 240, F_SMALL, L("Mapeamento sugerido:", "Suggested mapping:"), U_DIM, 0);
            text(x + 50, y + 280, F_ROW, pm_kind_label(lab), U_ACC, w - 100);
        }
        int gy = y + h - 60, gx = x + 50;
        if (pad) { gx += glyph(gx, gy, "A") + 12; gx += text(gx, gy - 13, F_SMALL, L("Aplicar", "Apply"), U_DIM, 0) + 44; }
        gx += glyph(gx, gy, "B") + 12; text(gx, gy - 13, F_SMALL, L("Voltar", "Back"), U_DIM, 0);
        return;
    }
    uint32_t now = sdl.GetTicks();
    int k = pm_pop == PMP_SEQ ? PM_ROWS[pm_step < PM_N ? pm_step : PM_N - 1] : PM_ROWS[pm_sel - PM_ACT_N];
    if (pm_pop == PMP_SEQ) snprintf(t, sizeof t, L("Mapeamento em sequência  ·  %d de %d", "Sequence mapping  ·  %d of %d"), pm_step + 1, PM_N);
    else snprintf(t, sizeof t, "%s", L("Mapear um botão", "Map one button"));
    text(x + 50, y + 40, F_SMALL, t, U_DIM, w - 100);
    if (pm_pop == PMP_SEQ) { fill(x + 50, y + 84, w - 100, 6, U_CARD2); fill(x + 50, y + 84, (w - 100) * pm_step / PM_N, 6, U_ACC); }
    text_center(x + w / 2, y + 120, F_ROW, L("Aperte no controle o botão para", "Press the controller button for"), U_TEXT);
    snprintf(t, sizeof t, L("%s do Switch", "the Switch's %s"), pm_sw_label(k));
    text_center(x + w / 2, y + 176, F_TITLE, t, U_ACC);
    if (pm_held >= 0) {
        uint32_t d = now - pm_hold0; if (d > PM_HOLD_MS) d = PM_HOLD_MS;
        snprintf(t, sizeof t, L("%s  ·  solte para confirmar, continue segurando para cancelar", "%s  ·  release to confirm, keep holding to cancel"), pm_src_label(pm_held));
        text_center(x + w / 2, y + 286, F_SMALL, t, U_TEXT);
        fill(x + 50, y + 330, w - 100, 6, U_CARD2); fill(x + 50, y + 330, (int)((w - 100) * d / PM_HOLD_MS), 6, U_WARN);
    } else if (pm_note[0]) text_center(x + w / 2, y + 286, F_SMALL, pm_note, U_WARN);
    int left = pm_wait_up ? PM_WAIT_MS / 1000 : (int)((PM_WAIT_MS - (now - pm_t0 < PM_WAIT_MS ? now - pm_t0 : PM_WAIT_MS) + 999) / 1000);
    if (pm_pop == PMP_SEQ) snprintf(t, sizeof t, L("Segure um botão 2 s para cancelar tudo  ·  sem apertar nada, pula em %d s (fica sem tecla)", "Hold a button 2 s to cancel it all  ·  pressing nothing skips in %d s (left without a button)"), left);
    else snprintf(t, sizeof t, L("Segure um botão 2 s para cancelar  ·  sem apertar nada, fecha em %d s", "Hold a button 2 s to cancel  ·  pressing nothing closes in %d s"), left);
    text_center(x + w / 2, y + h - 70, F_TINY, t, U_FAINT);
}

static void scr_padmap(void) {
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, (SDL_Color){20, 26, 38, 255}, (SDL_Color){11, 13, 18, 255});
    text(70, 26, F_BIG, L("Mapeamento de botões", "Button mapping"), U_TEXT, 0);
    text(70, 76, F_SMALL, L("Botão do Switch ← botão do controle. Vale para todos os jogos (a página do jogo pode escolher outro).", "Switch button ← controller button. For every game (a game's page can pick another)."), U_DIM, DW - 140);
    int x = 70, y = 140, w = DW - 140, rh = 62, vis = 12, top = pm_sel - vis + 1; if (top < 0) top = 0;
    char v[300];
    for (int i = top; i < PM_LIST && i < top + vis; i++) {
        int ry = y + (i - top) * rh, on = i == pm_sel;
        rrect(x, ry, w, rh - 8, 14, on ? U_SEL : i < PM_ACT_N ? U_CARD2 : U_CARD);
        SDL_Color vc = U_DIM;
        if (i == PM_ACT_AUTO) {
            text(x + 30, ry + 10, F_ROW, L("Detectar controle e mapear automaticamente", "Detect the controller and map automatically"), U_TEXT, w * 2 / 3);
            const char *nm = pad ? sdl.GameControllerName(pad) : NULL;
            snprintf(v, sizeof v, "%s", nm ? nm : L("nenhum controle", "no controller")); if (!pad) vc = U_BAD;
        } else if (i == PM_ACT_SEQ) {
            text(x + 30, ry + 10, F_ROW, L("Mapear em sequência", "Map in sequence"), U_TEXT, w * 2 / 3);
            snprintf(v, sizeof v, "%s", L("um botão por vez", "one button at a time"));
        } else {
            int k = PM_ROWS[i - PM_ACT_N];
            text(x + 30, ry + 10, F_ROW, pm_sw_label(k), U_TEXT, w / 2);
            pm_who(pm_cur, k, v, sizeof v);
            vc = pm_row_default(pm_cur, k) ? U_DIM : U_ACC;
            int none = 1; for (int p = 0; p < PM_N; p++) if (pm_cur[p] == k) none = 0;
            if (none) vc = U_WARN;
        }
        int vw = text_w(F_ROW, v); if (vw > w / 2 - 60) vw = w / 2 - 60;
        text(x + w - 40 - vw, ry + 10, F_ROW, v, vc, w / 2 - 60);
    }
    if (PM_LIST > vis) {   // the list scrolls: a bar beside it says where we are and that there is more
        int th = vis * rh - 8, bh = th * vis / PM_LIST, by = y + (th - bh) * top / (PM_LIST - vis);
        rrect(x + w + 22, y, 8, th, 4, U_CARD);
        rrect(x + w + 22, by, 8, bh, 4, U_DIM);
    }
    if (pm_sel < PM_ACT_N) { const char *h[] = {"A", L("Abrir", "Open"), "Y", L("Padrão: Xbox / Nintendo", "Preset: Xbox / Nintendo"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Mapear este botão", "Map this button"), "X", L("Padrão deste botão", "This button's default"), "Y", L("Padrão: Xbox / Nintendo", "Preset: Xbox / Nintendo"), "B", L("Voltar", "Back"), ""}; hints(h); }
    if (pm_pop) pm_pop_draw();
}
static void padmap_handle(void) {
    if (pm_pop) { pm_pop_handle(); return; }
    if (edge_up() && pm_sel > 0) pm_sel--;
    if (edge_down() && pm_sel < PM_LIST - 1) pm_sel++;
    if (press_b()) { go(SCR_SETTINGS); return; }
    if (press_a()) {
        if (pm_sel == PM_ACT_AUTO) pm_open(PMP_AUTO);
        else if (pm_sel == PM_ACT_SEQ) pm_open(PMP_SEQ);
        else pm_open(PMP_ONE);
        return;
    }
    if (press_x() && pm_sel >= PM_ACT_N) {
        int k = PM_ROWS[pm_sel - PM_ACT_N];
        for (int p = 0; p < PM_N; p++) if (PM_POS[p] == k) pm_assign(pm_cur, p, k);
        pm_store(pm_cur);
    }
    if (press_y()) { int k = pm_kind_m(pm_cur); k = k >= PRE_N ? 0 : (k + 1) % PRE_N; memcpy(pm_cur, PM_PRESET[k], sizeof pm_cur); pm_store(pm_cur); say(pm_kind_label(k)); }   // the next preset
}
// ---------- app updates (Settings › System): the latest release of LanMath1/peanuts-native-arm. Publishing a release there
// (the complete AppImage, and peanuts-tools.tar.zst when the tools change) is what reaches the players.
// From an AppImage the new one replaces the running file (the old one stays as .prev) and the app restarts; a checkout
// (a development install) is only told which version is out: it updates through git.
#define UPD_API "https://api.github.com/repos/LanMath1/peanuts-native-arm/releases/latest"
enum { UP_IDLE, UP_CHECK, UP_LATEST, UP_AVAIL, UP_TOOLS, UP_DL, UP_READY, UP_ERR };
static struct {
    int st, quiet; pid_t pid; int fd; char buf[131072]; size_t len;
    char tag[40], app_url[500], tools_url[500], part[1400], err[200];
    long long app_size, tools_size, got;
} upd = {.fd = -1};
static char **g_argv;
static int ver_num(const char *v) { int a = 0, b = 0, c = 0; if (*v == 'v' || *v == 'V') v++; sscanf(v, "%d.%d.%d", &a, &b, &c); return a * 1000000 + b * 1000 + c; }
static int upd_spawn(const char *sh, const char *a1, const char *a2) {
    int pfd[2]; if (pipe(pfd)) return 0;
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0);
        dup2(pfd[1], 1); close(pfd[0]); close(pfd[1]);
        int dn = open("/dev/null", O_WRONLY); if (dn >= 0) { dup2(dn, 2); close(dn); }
        execlp("sh", "sh", "-c", sh, "sh", a1, a2 ? a2 : "", (char *)NULL);
        _exit(127);
    }
    close(pfd[1]);
    if (p < 0) { close(pfd[0]); return 0; }
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    upd.pid = p; upd.fd = pfd[0]; upd.len = 0;
    return 1;
}
static void upd_check(int quiet) {
    if (upd.st == UP_CHECK || upd.st == UP_DL) return;
    upd.err[0] = 0; upd.quiet = quiet;
    if (!upd_spawn("if command -v curl >/dev/null 2>&1; then exec curl -sSL --fail --max-time 25 -H 'Accept: application/vnd.github+json' \"$1\"; fi; "
                   "exec wget -q -T 25 -O - \"$1\"", UPD_API, NULL)) { upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "fork"); return; }
    upd.st = UP_CHECK;
}
// "key":"value" (or a number) after p, before end
static int js_str(const char *p, const char *end, const char *key, char *out, size_t n) {
    char k[64]; snprintf(k, sizeof k, "\"%s\"", key);
    const char *q = strstr(p, k); if (!q || (end && q > end)) return 0;
    q += strlen(k); while (*q == ' ' || *q == ':') q++;
    if (*q == '"') { q++; size_t i = 0; while (*q && *q != '"' && i + 1 < n) out[i++] = *q++; out[i] = 0; return 1; }
    size_t i = 0; while ((isdigit((unsigned char)*q)) && i + 1 < n) out[i++] = *q++; out[i] = 0; return i > 0;
}
static void tools_tag(char *t, size_t n) {
    t[0] = 0; char p[1300]; snprintf(p, sizeof p, "%s/tools.tag", g_app);
    FILE *f = fopen(p, "r"); if (!f) return;
    if (!fgets(t, (int)n, f)) t[0] = 0; fclose(f); t[strcspn(t, "\r\n ")] = 0;
}
static void upd_parse(void) {
    upd.buf[upd.len] = 0;
    upd.app_url[0] = upd.tools_url[0] = 0; upd.app_size = upd.tools_size = 0;
    if (!js_str(upd.buf, NULL, "tag_name", upd.tag, sizeof upd.tag)) { upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "%s", L("resposta inesperada do GitHub", "unexpected answer from GitHub")); return; }
    // the assets: each one's "size" comes before its "browser_download_url"
    const char *a = strstr(upd.buf, "\"assets\""), *prev = a;
    for (const char *u = a ? strstr(a, "\"browser_download_url\"") : NULL; u; prev = u, u = strstr(u + 1, "\"browser_download_url\"")) {
        char url[500], sz[24] = "0";
        if (!js_str(u, NULL, "browser_download_url", url, sizeof url)) continue;
        const char *sp = NULL; for (const char *q = prev; (q = strstr(q, "\"size\"")) && q < u; q++) sp = q;
        if (sp) js_str(sp, u, "size", sz, sizeof sz);
        const char *nm = strrchr(url, '/'); nm = nm ? nm + 1 : url;
        if (strstr(nm, ".AppImage") && (strstr(nm, "complete") || !upd.app_url[0])) { snprintf(upd.app_url, sizeof upd.app_url, "%s", url); upd.app_size = atoll(sz); }   // the complete AppImage (the only one published)
        else if (!strcmp(nm, "peanuts-tools.tar.zst")) { snprintf(upd.tools_url, sizeof upd.tools_url, "%s", url); upd.tools_size = atoll(sz); }
    }
    char tt[40]; tools_tag(tt, sizeof tt);
    fprintf(stderr, "nxb: release %s: app %s (%lld), tools %s (%lld), installed tools %s\n", upd.tag, upd.app_url, upd.app_size, upd.tools_url[0] ? upd.tools_url : "-", upd.tools_size, tt[0] ? tt : "-");
    if (ver_num(upd.tag) > ver_num(NXB_VERSION)) upd.st = UP_AVAIL;
    else if (upd.tools_url[0] && strcmp(tt, upd.tag) && getenv("APPIMAGE")) upd.st = UP_TOOLS;   // a checkout keeps its own tools (git)
    else upd.st = UP_LATEST;
    if (upd.st == UP_AVAIL && upd.quiet) { char s[160]; snprintf(s, sizeof s, "%s %s %s", L("Nova versão", "New version"), upd.tag, L("em Configurações › Sistema", "in Settings › System")); say(s); }
}
static void upd_restart(void);
static void upd_pump(void) {
    if (upd.pid <= 0) return;
    for (;;) {
        ssize_t r = read(upd.fd, upd.buf + upd.len, sizeof upd.buf - 1 - upd.len);
        if (r > 0) { upd.len += (size_t)r; if (upd.len >= sizeof upd.buf - 1) upd.len = sizeof upd.buf - 2; continue; }
        if (r < 0 && (errno == EAGAIN || errno == EINTR)) break;
        r = 0; break;
    }
    if (upd.st == UP_DL && upd.part[0]) { struct stat sb; if (stat(upd.part, &sb) == 0) upd.got = sb.st_size; }
    int ws = 0;
    if (waitpid(upd.pid, &ws, WNOHANG) != upd.pid) return;
    close(upd.fd); upd.fd = -1; upd.pid = 0;
    int ok = WIFEXITED(ws) && !WEXITSTATUS(ws);
    if (upd.st == UP_CHECK) {
        if (ok) upd_parse();
        else { upd.st = upd.quiet ? UP_IDLE : UP_ERR; snprintf(upd.err, sizeof upd.err, "%s", L("sem conexão com o GitHub", "no connection to GitHub")); }
        return;
    }
    if (upd.st == UP_DL) {   // the new AppImage: executable, the running one kept as .prev, the new one in its place
        const char *ai = getenv("APPIMAGE");
        char prevp[1400]; snprintf(prevp, sizeof prevp, "%s.prev", ai ? ai : "");
        struct stat sb;
        if (!ok || !ai || stat(upd.part, &sb) || sb.st_size < 100000 || (upd.app_size && sb.st_size != upd.app_size)) {
            unlink(upd.part); upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "%s", L("o download falhou", "the download failed")); return;
        }
        chmod(upd.part, 0755);
        unlink(prevp);
        if (rename(ai, prevp) || rename(upd.part, ai)) {
            rename(prevp, ai); unlink(upd.part);
            upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "%s", L("não consegui substituir o AppImage", "could not replace the AppImage")); return;
        }
        fprintf(stderr, "nxb: updated to %s (%s, the old one is %s)\n", upd.tag, ai, prevp);
        upd.st = UP_READY;
        ask(L("Atualizado. Reiniciar o Peanuts agora?", "Updated. Restart Peanuts now?"), upd_restart);
    }
}
static void upd_restart(void) {
    const char *ai = getenv("APPIMAGE");
    if (!ai || bld.active) { say(L("Feche e abra o Peanuts para usar a versão nova", "Close and open Peanuts to use the new version")); return; }
    fprintf(stderr, "nxb: restarting %s\n", ai);
    sdl.Quit();
    char *const fb[] = {(char *)ai, NULL};
    execv(ai, g_argv ? g_argv : fb);
    _exit(1);
}
static void upd_download(void) {
    const char *ai = getenv("APPIMAGE");
    if (!ai || !upd.app_url[0]) return;
    snprintf(upd.part, sizeof upd.part, "%s.new", ai);
    unlink(upd.part); upd.got = 0;
    if (!upd_spawn("if command -v curl >/dev/null 2>&1; then exec curl -L --fail --retry 3 -sS -o \"$2\" \"$1\"; fi; exec wget -q --tries=3 -O \"$2\" \"$1\"",
                   upd.app_url, upd.part)) { upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "fork"); return; }
    upd.st = UP_DL;
}
static int upd_tools_inside(void) {   // the complete AppImage of this same release carries that package: no download
    const char *pk = getenv("NXB_TOOLS_PKG");
    return pk && is_file(pk) && ver_num(upd.tag) == ver_num(NXB_VERSION);
}
static void upd_tools(void) {
    if (bld.active || qactive) { say(L("Espere a instalação terminar", "Wait for the installation to finish")); return; }
    if (upd_tools_inside()) {
        cache_clear(); run_installer_ui(); if (tools_ok()) tools_heal(); cache_clear();
        if (tools_ok()) { char p[1300]; snprintf(p, sizeof p, "%s/tools.tag", g_app); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", upd.tag); fclose(f); } upd.st = UP_LATEST; }
        return;
    }
    setenv("PEANUTS_TOOLS_URL", upd.tools_url, 1); setenv("NXB_FORCE_DOWNLOAD", "1", 1);
    cache_clear(); run_installer_ui(); if (tools_ok()) tools_heal(); cache_clear();
    unsetenv("NXB_FORCE_DOWNLOAD");
    if (tools_ok()) {
        char p[1300]; snprintf(p, sizeof p, "%s/tools.tag", g_app);
        FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", upd.tag); fclose(f); }
        upd.st = UP_LATEST;
    }
}
static void upd_value(char *v, size_t n, SDL_Color *c) {
    *c = U_DIM;
    switch (upd.st) {
        case UP_IDLE: snprintf(v, n, "nxb %s · %s", NXB_VERSION, L("A verifica", "A checks")); break;
        case UP_CHECK: snprintf(v, n, "%s", L("verificando...", "checking...")); break;
        case UP_LATEST: snprintf(v, n, "nxb %s · %s", NXB_VERSION, L("em dia", "up to date")); *c = U_OK; break;
        case UP_AVAIL: snprintf(v, n, "%s %s · %s", L("nova", "new"), upd.tag, getenv("APPIMAGE") ? L("A baixa", "A downloads") : L("instalação de desenvolvimento", "development install")); *c = U_WARN; break;
        case UP_TOOLS: if (upd_tools_inside()) snprintf(v, n, "%s %s · %s", L("ferramentas novas", "new tools"), upd.tag, L("A instala", "A installs"));
                       else snprintf(v, n, "%s %s · %lld MB", L("ferramentas novas", "new tools"), upd.tag, upd.tools_size >> 20);
                       *c = U_WARN; break;
        case UP_DL: if (upd.app_size > 0) snprintf(v, n, "%s %d%%", L("baixando", "downloading"), (int)(100 * upd.got / upd.app_size)); else snprintf(v, n, "%s", L("baixando...", "downloading...")); *c = U_ACC; break;
        case UP_READY: snprintf(v, n, "%s %s · %s", L("instalada", "installed"), upd.tag, L("A reinicia", "A restarts")); *c = U_OK; break;
        default: snprintf(v, n, "%s", upd.err[0] ? upd.err : L("erro", "error")); *c = U_BAD; break;
    }
}
static void upd_action(void) {
    switch (upd.st) {
        case UP_CHECK: case UP_DL: break;
        case UP_AVAIL:
            if (!getenv("APPIMAGE")) { char s[200]; snprintf(s, sizeof s, "%s %s %s", L("Instalação de desenvolvimento: atualize pelo git (", "Development install: update with git ("), upd.tag, ")"); say(s); break; }
            if (!upd.app_url[0]) { say(L("A versão nova não tem o AppImage", "The new version has no AppImage")); break; }
            { static char q[200]; snprintf(q, sizeof q, "%s %s (%lld MB)?", L("Baixar o Peanuts", "Download Peanuts"), upd.tag, (upd.app_size + (1 << 20) - 1) >> 20); ask(q, upd_download); }
            break;
        case UP_TOOLS: { static char q[200];
            if (upd_tools_inside()) snprintf(q, sizeof q, "%s %s?", L("Instalar as ferramentas de build", "Install the build tools"), upd.tag);
            else snprintf(q, sizeof q, "%s %s (%lld MB)?", L("Baixar as ferramentas de build", "Download the build tools"), upd.tag, upd.tools_size >> 20);
            ask(q, upd_tools); break; }
        case UP_READY: ask(L("Reiniciar o Peanuts agora?", "Restart Peanuts now?"), upd_restart); break;
        default: upd_check(0); break;
    }
}
enum { SC_GENERAL, SC_FOLDERS, SC_DISPLAY, SC_AUDIO, SC_CONTROLS, SC_SYSTEM, SC_N };
static const int SC_ITEMS[SC_N][8] = {
    {S_LANG, S_VIEW, S_WIZ, S_QUIT, -1},
    {S_GAMES, S_ADDONS, S_KEYS, S_DEST, -1},
    {S_WIN, S_FULL, S_HUD, -1},
    {S_VOL, -1},
    {S_PADMAP, S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, -1},
    {S_UPDATE, S_TOOLS, S_LOG, -1},
};
static int set_cat;
static int sc_n(int c) { int n = 0; while (n < 8 && SC_ITEMS[c][n] >= 0) n++; return n; }
static const char *sc_name(int c) {
    switch (c) {
        case SC_GENERAL: return L("Geral", "General");
        case SC_FOLDERS: return L("Pastas", "Folders");
        case SC_DISPLAY: return L("Tela", "Display");
        case SC_AUDIO: return L("Áudio", "Audio");
        case SC_CONTROLS: return L("Controles", "Controls");
        default: return L("Sistema", "System");
    }
}
// what a row does, under the list
static const char *set_help(int i) {
    switch (i) {
        case S_WIN: case S_FULL: case S_HUD: case S_VOL: return L("Padrão para jogos novos. Cada jogo tem o seu na página do jogo e no menu dentro do jogo.", "The default for new games. Each game has its own on its page and in the in-game menu.");
        case S_RUMBLE: return L("A vibração do jogo no controle. Vale para todos os jogos; a página do jogo pode mudar só nele.", "The game's rumble on the controller. For every game; a game's page can change it for that game.");
        case S_RGAIN: return L("A força da vibração (no próximo início do jogo).", "How strong the rumble is (from the game's next start).");
        case S_MOTION: return L("O giroscópio do controle, quando ele tem um (DualSense, Switch Pro, o modo DualSense do console). Sem sensor, o jogo segue sem.", "The controller's gyro, when it has one (DualSense, Switch Pro, the handheld's DualSense mode). Without a sensor the game goes on without.");
        case S_INVH: return L("Inverte o giro para os lados (mirar para a esquerda vira direita).", "Inverts turning sideways (aiming left becomes right).");
        case S_INVV: return L("Inverte o giro para cima e para baixo.", "Inverts turning up and down.");
        case S_PADMAP: return L("‹ › escolhe o padrão: Xbox ou Nintendo; A abre o editor: detectar o controle, mapear em sequência ou um botão por vez.", "‹ › picks the preset: Xbox or Nintendo; A opens the editor: detect the controller, map in sequence or one button at a time.");
        case S_UPDATE: return L("Procura a versão nova do Peanuts no GitHub (releases de peanuts-native-arm). No AppImage ela é baixada e o app reinicia; o arquivo antigo fica como .prev.", "Looks for a new Peanuts on GitHub (the peanuts-native-arm releases). In the AppImage it is downloaded and the app restarts; the old file stays as .prev.");
        case S_XBOX: return L("Desenha os botões do jogo com as letras do Xbox (A/B e X/Y trocados nos ícones).", "Draws the game's button prompts with Xbox letters (A/B and X/Y swapped in the icons).");
        default: return "";
    }
}
static void scr_settings(void) {
    fill(0, 0, DW, DH, U_BG);
    header(2);
    // the sub-tabs
    int tx = 70, ty = 124;
    glyph(tx, ty + 14, "LT"); tx += 60;
    for (int c = 0; c < SC_N; c++) {
        const char *nm = sc_name(c); int tw = text_w(F_SMALL, nm) + 36;
        if (c == set_cat) { rrect(tx, ty, tw, 40, 20, U_SEL); text(tx + 18, ty + 6, F_SMALL, nm, U_TEXT, 0); }
        else text(tx + 18, ty + 6, F_SMALL, nm, U_DIM, 0);
        tx += tw + 8;
    }
    glyph(tx + 6, ty + 14, "RT");
    int n = sc_n(set_cat); if (set_sel >= n) set_sel = n - 1; if (set_sel < 0) set_sel = 0;
    int x = 70, y = 196, w = DW - 140, rh = 72, vis = 9, top = set_sel - vis + 1; if (top < 0) top = 0;
    for (int k = top; k < n && k < top + vis; k++) {
        int i = SC_ITEMS[set_cat][k];
        int ry = y + (k - top) * rh, on = k == set_sel;
        rrect(x, ry, w, rh - 10, 16, on ? U_SEL : U_CARD);
        const char *lab = "", *val = ""; char v[1300] = ""; SDL_Color vc = U_DIM;
        switch (i) {
            case S_LANG: lab = L("Idioma", "Language"); val = ui_lang ? "English" : "Português"; break;
            case S_VIEW: lab = L("Vista da biblioteca", "Library view"); val = lib_view == 0 ? L("Carrossel", "Carousel") : lib_view == 1 ? L("Grade", "Grid") : L("Lista", "List"); break;
            case S_GAMES: lab = L("Pasta dos jogos", "Games folder"); val = games_dir; break;
            case S_ADDONS: lab = L("Pasta de updates e DLCs", "Updates and DLC folder"); val = addons_dir[0] ? addons_dir : L("(a mesma dos jogos)", "(the games folder)"); break;
            case S_KEYS: lab = "prod.keys"; val = keys_path; if (!is_file(keys_path)) vc = U_BAD; break;
            case S_DEST: lab = L("Onde instalar os jogos", "Where games are installed"); val = builds_dir; break;
            case S_WIN: lab = L("Janela (jogos novos)", "Window (new games)"); val = WINDOWS[def_window]; break;
            case S_FULL: lab = L("Tela cheia (jogos novos)", "Fullscreen (new games)"); val = def_fullscreen ? L("Sim", "On") : L("Não", "Off"); break;
            case S_VOL: lab = L("Volume (jogos novos)", "Volume (new games)"); snprintf(v, sizeof v, "%d%%", def_volume); val = v; break;
            case S_HUD: lab = L("Contador de FPS (jogos novos)", "FPS counter (new games)"); val = def_hud ? L("Sim", "On") : L("Não", "Off"); break;
            case S_UPDATE: lab = L("Atualizações do app", "App updates"); upd_value(v, sizeof v, &vc); val = v; break;
            case S_TOOLS: lab = L("Ferramentas de build", "Build tools"); val = tools_ok() ? "OK" : L("ausentes: A instala", "missing: A installs"); vc = tools_ok() ? U_OK : U_BAD; break;
            case S_LOG: lab = L("Log da última instalação", "Last installation log"); val = bld.err[0] ? L("com erro", "with an error") : ""; if (bld.err[0]) vc = U_BAD; break;
            case S_WIZ: lab = L("Assistente inicial", "First-run wizard"); val = L("refazer", "run again"); break;
            case S_QUIT: lab = L("Sair do Peanuts", "Quit Peanuts"); break;
            case S_RUMBLE: lab = L("Vibração", "Rumble"); val = ctl_rumble ? L("Sim", "On") : L("Não", "Off"); break;
            case S_RGAIN: lab = L("Intensidade da vibração", "Rumble strength"); snprintf(v, sizeof v, "%d%%", ctl_rumble_gain); val = v; if (!ctl_rumble) vc = U_FAINT; break;
            case S_MOTION: lab = L("Movimento (giroscópio)", "Motion (gyro)"); val = ctl_motion ? L("Quando houver", "When there is one") : L("Não", "Off"); break;
            case S_INVH: lab = L("Inverter giroscópio: horizontal", "Invert gyro: horizontal"); val = ctl_inv_h ? L("Sim", "On") : L("Não", "Off"); if (ctl_inv_h) vc = U_ACC; break;
            case S_INVV: lab = L("Inverter giroscópio: vertical", "Invert gyro: vertical"); val = ctl_inv_v ? L("Sim", "On") : L("Não", "Off"); if (ctl_inv_v) vc = U_ACC; break;
            case S_XBOX: lab = L("Rótulos de botões do Xbox", "Xbox button labels"); val = ctl_xbox ? L("Sim", "On") : L("Não", "Off"); break;
            case S_PADMAP: lab = L("Mapeamento de botões", "Button mapping"); val = pm_kind_label(pm_kind(ctl_padmap)); if (ctl_padmap[0]) vc = U_ACC; break;
        }
        text(x + 30, ry + 14, F_ROW, lab, i == S_QUIT ? U_BAD : U_TEXT, w / 2 - 40);
        text_right(x + w - 30, ry + 20, F_SMALL, val, vc);
    }
    const char *hp = set_help(SC_ITEMS[set_cat][set_sel]);
    if (hp[0]) { rrect(x, DH - 190, w, 84, 18, U_BG2); text(x + 30, DH - 172, F_SMALL, hp, U_DIM, w - 60); }
    const char *h[] = {"A", L("Escolher", "Select"), "‹ ›", L("Mudar", "Change"), "LT RT", L("Categoria", "Category"), "B", L("Biblioteca", "Library"), ""}; hints(h);
}
static void settings_handle(void) {
    if (press_lt()) { set_cat = (set_cat + SC_N - 1) % SC_N; set_sel = 0; cache_clear(); return; }
    if (press_rt()) { set_cat = (set_cat + 1) % SC_N; set_sel = 0; cache_clear(); return; }
    int n = sc_n(set_cat);
    if (edge_up() && set_sel > 0) set_sel--;
    if (edge_down() && set_sel < n - 1) set_sel++;
    if (press_b()) { go(SCR_LIB); return; }
    int d = edge_right() ? 1 : edge_left() ? -1 : 0, a = press_a();
    switch (SC_ITEMS[set_cat][set_sel]) {
        case S_RUMBLE: if (d || a) { ctl_rumble = !ctl_rumble; save_config(); } break;
        case S_RGAIN: if (d) { ctl_rumble_gain += 25 * d; if (ctl_rumble_gain < 25) ctl_rumble_gain = 25; if (ctl_rumble_gain > 200) ctl_rumble_gain = 200; save_config(); } break;
        case S_MOTION: if (d || a) { ctl_motion = !ctl_motion; save_config(); } break;
        case S_INVH: if (d || a) { ctl_inv_h = !ctl_inv_h; save_config(); } break;
        case S_INVV: if (d || a) { ctl_inv_v = !ctl_inv_v; save_config(); } break;
        case S_XBOX: if (d || a) { ctl_xbox = !ctl_xbox; save_config(); } break;
        case S_PADMAP:
            if (a) { pm_parse(ctl_padmap, pm_cur); pm_sel = 0; go(SCR_PADMAP); }
            else if (d) { int k = pm_kind(ctl_padmap); k = k >= PRE_N ? (d > 0 ? 0 : PRE_N - 1) : (k + d + PRE_N) % PRE_N; memcpy(pm_cur, PM_PRESET[k], sizeof pm_cur); pm_store(pm_cur); }
            break;
        case S_LANG: if (d || a) { ui_lang = !ui_lang; save_config(); cache_clear(); } break;
        case S_VIEW: if (d || a) { lib_view = (lib_view + (d < 0 ? 2 : 1)) % 3; save_config(); cache_clear(); } break;
        case S_WIN: if (d || a) { def_window = (def_window + (d < 0 ? NWINDOWS - 1 : 1)) % NWINDOWS; save_config(); } break;
        case S_FULL: if (d || a) { def_fullscreen = !def_fullscreen; save_config(); } break;
        case S_VOL: if (d) { def_volume += 10 * d; if (def_volume < 0) def_volume = 0; if (def_volume > 100) def_volume = 100; save_config(); } break;
        case S_HUD: if (d || a) { def_hud = !def_hud; save_config(); } break;
        case S_GAMES: if (a) pick_start(PICK_GAMES); break;
        case S_ADDONS: if (a) pick_start(PICK_ADDONS); break;
        case S_KEYS: if (a) pick_start(PICK_SKEYS); break;
        case S_DEST: if (a) dest_open(); break;
        case S_UPDATE: if (a) upd_action(); break;
        case S_TOOLS: if (a) { cache_clear(); run_installer_ui(); if (tools_ok()) tools_heal(); cache_clear(); } break;
        case S_LOG: if (a) go(SCR_LOG); break;
        case S_WIZ: if (a) { wiz_step = 0; wiz_sel = 0; go(SCR_WIZARD); } break;
        case S_QUIT: if (a) ask_quit(); break;
    }
}
static void scr_log(void) {
    fill(0, 0, DW, DH, U_BG);
    text(70, 36, F_TITLE, L("Log da instalação", "Installation log"), U_TEXT, 0);
    if (bld.err[0]) text(70, 104, F_SMALL, bld.err, U_BAD, DW - 140);
    draw_log_box(70, 150, DW - 140, DH - 260, 24);
    const char *h[] = {"X", L("Limpar", "Clear"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void log_handle(void) {
    if (press_b()) go(SCR_SETTINGS);
    if (press_x()) { bld.len = 0; bld.tail[0] = 0; bld.err[0] = 0; cache_clear(); }
}

// ------------------------------------------------------------------ first-run wizard
// 0 language, 1 games folder, 2 updates / DLC folder, 3 keys, 4 where games go, 5 summary
static void wiz_card(const char *title, const char *sub) {
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, DH, (SDL_Color){22, 30, 48, 255}, (SDL_Color){11, 13, 18, 255});
    text(70, 46, F_BIG, "PEANUTS NATIVE", U_TEXT, 0);
    text(70, 96, F_SMALL, L("Configuração inicial", "First-time setup"), U_DIM, 0);
    for (int i = 0; i < 7; i++) circle(DW - 70 - (6 - i) * 34, 70, i == wiz_step ? 9 : 6, i <= wiz_step ? U_ACC : U_FAINT);
    rrect(240, 180, DW - 480, DH - 330, 30, U_CARD);
    text(300, 220, F_TITLE, title, U_TEXT, DW - 600);
    text(300, 300, F_SMALL, sub, U_DIM, DW - 600);
}
static void wiz_option(int i, const char *label, const char *detail, int good) {
    int x = 300, y = 380 + i * 110, w = DW - 600, on = i == wiz_sel;
    rrect(x, y, w, 96, 22, on ? U_SEL : U_CARD2);
    text(x + 34, y + 14, F_ROW, label, U_TEXT, w - 140);
    if (detail && detail[0]) text(x + 34, y + 56, F_SMALL, detail, good ? U_OK : U_DIM, w - 140);
}
static void scr_wizard(void) {
    char d[1400];
    switch (wiz_step) {
        case 0: wiz_card(L("Bem-vindo", "Welcome"), L("Escolha o idioma da interface.", "Pick the interface language."));
            wiz_option(0, "Português", "", 0); wiz_option(1, "English", "", 0); break;
        case 1: wiz_card(L("Pasta dos jogos", "Games folder"), L("Onde estão os seus arquivos .nsp / .xci (subpastas incluídas).", "Where your .nsp / .xci files are (subfolders too)."));
            snprintf(d, sizeof d, "%s  ·  %d %s", games_dir, ndet, L("jogo(s) encontrado(s)", "game(s) found"));
            wiz_option(0, L("Usar esta pasta", "Use this folder"), d, ndet > 0); wiz_option(1, L("Escolher outra pasta…", "Pick another folder…"), "", 0); break;
        case 2: { wiz_card(L("Updates e DLCs", "Updates and DLC"), L("Os updates e DLCs podem estar na mesma pasta ou em outra.", "Updates and DLC can be in the same folder or another one."));
            char up[1200]; snprintf(up, sizeof up, "%s/UPDATES", games_dir);
            wiz_option(0, L("Na mesma pasta dos jogos", "In the games folder"), games_dir, 0);
            wiz_option(1, L("Escolher outra pasta…", "Pick another folder…"), addons_dir[0] ? addons_dir : (is_dir(up) ? up : ""), addons_dir[0] != 0); break; }
        case 3: wiz_card(L("Chaves (prod.keys)", "Keys (prod.keys)"), L("As suas chaves, tiradas do seu console. Ficam só neste aparelho e servem só para instalar.",
                                                                       "Your keys, dumped from your console. They stay on this device and are used only to install."));
            wiz_option(0, is_file(keys_path) ? L("Usar estas chaves", "Use these keys") : L("Nenhum prod.keys encontrado", "No prod.keys found"), keys_path, is_file(keys_path));
            wiz_option(1, L("Escolher o arquivo…", "Pick the file…"), "", 0); break;
        case 4: wiz_card(L("Onde instalar os jogos", "Where to install games"), L("Cada jogo vira uma pasta que roda sozinha (uns 6 GB por jogo).", "Each game becomes a folder that runs on its own (about 6 GB a game)."));
            if (!ndu) du_build();
            for (int i = 0; i < ndu && i < 4; i++) wiz_option(i, du_label[i], du_path[i], 0); break;
        case 5: {   // the controller: the default is Nintendo; picking Xbox makes Xbox the default (Settings › Controls › Button mapping has the full editor)
            wiz_card(L("Controle", "Controller"), "");
            char fd[400], dl[200];
            const char *nm = pad ? sdl.GameControllerName(pad) : NULL;
            if (pad) snprintf(fd, sizeof fd, "%s", nm ? nm : "?"); else snprintf(fd, sizeof fd, "%s", L("Nenhum controle encontrado: conecte um, ou continue e configure depois.", "No controller found: connect one, or go on and set it later."));
            text(300, 300, F_SMALL, fd, pad ? U_ACC : U_WARN, DW - 600);
            int k = pm_kind(ctl_padmap);
            snprintf(dl, sizeof dl, "%s: %s", L("Padrão", "Default"), pm_kind_label(k));
            wiz_option(0, dl, k < PRE_N ? pm_preset_desc(k) : L("Mapeado botão a botão", "Mapped button by button"), 1);
            wiz_option(1, "Xbox", pm_preset_desc(PRE_XBOX), 0);
            wiz_option(2, "Nintendo", pm_preset_desc(PRE_NIN), 0);
            wiz_option(3, L("Mapear em sequência agora", "Map in sequence now"), L("Um botão por vez", "One button at a time"), 0);
            if (pm_pop) pm_pop_draw();
            break;
        }
        case 6: {
            wiz_card(L("Tudo pronto?", "All set?"), L("O que o Peanuts encontrou:", "What Peanuts found:"));
            struct statvfs fs; long long fr = 0; mkdir_p(builds_dir); if (!statvfs(builds_dir, &fs)) fr = (long long)fs.f_bavail * fs.f_frsize;
            char sz[40]; size_text(fr, sz, sizeof sz);
            const char *rows[4] = {L("Ferramentas de build", "Build tools"), "prod.keys", L("Jogos encontrados", "Games found"), L("Espaço livre no destino", "Free space at the destination")};
            char vals[4][120]; int ok[4];
            snprintf(vals[0], 120, "%s", tools_ok() ? "OK" : L("faltam (instala em Configurações)", "missing (install in Settings)")); ok[0] = tools_ok();
            snprintf(vals[1], 120, "%s", is_file(keys_path) ? "OK" : L("não encontrado", "not found")); ok[1] = is_file(keys_path);
            snprintf(vals[2], 120, "%d", ndet); ok[2] = ndet > 0;
            snprintf(vals[3], 120, "%s", sz); ok[3] = fr > (8ll << 30);
            for (int i = 0; i < 4; i++) {
                int y = 380 + i * 76;
                circle(330, y + 24, 12, ok[i] ? U_OK : U_WARN);
                text(364, y + 6, F_ROW, rows[i], U_TEXT, 700);
                text_right(DW - 300, y + 10, F_SMALL, vals[i], ok[i] ? U_OK : U_WARN);
            }
            int y = 380 + 4 * 76 + 20; rrect(300, y, DW - 600, 90, 22, U_SEL);
            text_center(DW / 2, y + 26, F_ROW, L("Começar", "Start"), U_TEXT);
            break;
        }
    }
    const char *h[] = {"A", L("Continuar", "Continue"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void wizard_handle(void) {
    if (wiz_step == 5 && pm_pop) {   // the controller step's small window (the sequence) has the pad
        pm_pop_handle();
        if (!pm_pop && pm_step >= PM_N) { wiz_step++; wiz_sel = 0; cache_clear(); }   // mapped: on to the end
        return;
    }
    int n = wiz_step == 0 || wiz_step == 1 || wiz_step == 2 || wiz_step == 3 ? 2 : wiz_step == 4 ? (ndu ? (ndu < 4 ? ndu : 4) : 1) : wiz_step == 5 ? 4 : 1;
    if (edge_up() && wiz_sel > 0) wiz_sel--;
    if (edge_down() && wiz_sel < n - 1) wiz_sel++;
    if (press_b()) { if (wiz_step > 0) { wiz_step--; wiz_sel = 0; cache_clear(); } return; }
    if (!press_a()) return;
    cache_clear();
    switch (wiz_step) {
        case 0: ui_lang = wiz_sel; save_config(); break;
        case 1: if (wiz_sel == 1) { pick_start(PICK_GAMES); return; } break;
        case 2: if (wiz_sel == 0) { addons_dir[0] = 0; save_config(); detect_games(); } else { pick_start(PICK_ADDONS); return; } break;
        case 3: if (wiz_sel == 1 || !is_file(keys_path)) { pick_start(PICK_SKEYS); return; } break;
        case 4: if (!du_path[wiz_sel][0]) { pick_start(PICK_BUILDS); ndu = 0; wiz_step++; wiz_sel = 0; return; }
                { char old[1024]; snprintf(old, sizeof old, "%s", builds_dir); snprintf(builds_dir, sizeof builds_dir, "%s", du_path[wiz_sel]); mkdir_p(builds_dir); migrate_saves(old, builds_dir); save_config(); scan_library(); detect_games(); ndu = 0; } break;
        case 5:
            if (wiz_sel == 3) { pm_parse(ctl_padmap, pm_cur); pm_open(PMP_SEQ); return; }   // no controller: pm_open says so and stays
            if (wiz_sel == 1 || wiz_sel == 2) { memcpy(pm_cur, PM_PRESET[wiz_sel == 1 ? PRE_XBOX : PRE_NIN], sizeof pm_cur); pm_store(pm_cur); }   // the new default
            break;   // 0: the default as it is (Nintendo on a first run)
        case 6: wizard_done = 1; save_config(); go(ngames ? SCR_LIB : SCR_INSTALL); return;
    }
    wiz_step++; wiz_sel = 0;
}

// ------------------------------------------------------------------ the frame and the input
static void confirm_draw(void) {
    ui_blend(1);
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    int w = 1100, h = 330, x = (DW - w) / 2, y = (DH - h) / 2;
    rrect(x, y, w, h, 30, U_CARD);
    text(x + 50, y + 50, F_ROW, confirm_text, U_TEXT, w - 100);
    const char *o[2] = {L("Sim", "Yes"), L("Não", "No")};
    for (int i = 0; i < 2; i++) {
        int bx = x + 50 + i * 520, by = y + h - 130;
        rrect(bx, by, 480, 84, 42, i == confirm_sel ? (i ? U_SEL : U_BAD) : U_CARD2);
        text_center(bx + 240, by + 22, F_ROW, o[i], U_TEXT);
    }
}
static void confirm_handle(void) {
    if (edge_left()) confirm_sel = 0;
    if (edge_right()) confirm_sel = 1;
    if (press_b()) { confirm_on = 0; cache_clear(); return; }
    if (press_a()) { confirm_on = 0; cache_clear(); if (confirm_sel == 0 && confirm_yes) confirm_yes(); }
}
// ---------- folder / file picker, laid out like Steam's file browser: the places on the left (Home, the SD card, Downloads,
// ROMS, the installed games, the whole system), the path on top, the folder's contents on the right; ‹ › moves between
// the two. In Desktop Mode (no gamescope) the system's own dialog (kdialog / zenity) opens instead, when there is one.
static int pk_focus = 1, pk_place;   // 0 the places, 1 the list
typedef struct { char label[80]; char path[1200]; } place_t;
static place_t pk_pl[8]; static int pk_npl;
static void pk_places(void) {
    pk_npl = 0;
    char sd[1000];
    struct { const char *pt, *en; const char *p; } c[] = {
        {"Início", "Home", g_home},
        {"Cartão SD", "SD card", first_removable(sd, sizeof sd) ? sd : ""},
        {"Downloads", "Downloads", pjoin(g_home, "/Downloads")},
        {"ROMS", "ROMS", g_src},
        {"Jogos instalados", "Installed games", builds_dir},
        {"Sistema de arquivos", "File system", "/"},
    };
    for (size_t i = 0; i < sizeof c / sizeof *c && pk_npl < 8; i++) {
        if (!c[i].p[0] || !is_dir(c[i].p)) continue;
        int dup = 0; for (int k = 0; k < pk_npl; k++) if (!strcmp(pk_pl[k].path, c[i].p)) dup = 1;
        if (dup) continue;
        snprintf(pk_pl[pk_npl].label, sizeof pk_pl[0].label, "%s", ui_lang ? c[i].en : c[i].pt);
        snprintf(pk_pl[pk_npl].path, sizeof pk_pl[0].path, "%s", c[i].p);
        pk_npl++;
    }
}
static const char *pk_title(void) {   // PICK_TITLE holds "Português  ·  English"
    static char t[200]; snprintf(t, sizeof t, "%s", PICK_TITLE[pick_mode]);
    char *dot = strstr(t, "  ·  ");
    if (dot) { if (ui_lang) memmove(t, dot + 5, strlen(dot + 5) + 1); else *dot = 0; }
    return t;
}
static void pk_folder_icon(int x, int y, SDL_Color c) { rrect(x, y + 6, 34, 24, 4, c); rrect(x, y, 16, 10, 3, c); }
static void pk_file_icon(int x, int y, SDL_Color c) { rrect(x + 4, y, 26, 32, 4, c); fill(x + 10, y + 10, 14, 2, U_BG); fill(x + 10, y + 17, 14, 2, U_BG); }
static void pk_up(void) {
    if (!strcmp(pick_path, "/")) return;
    char *sl = strrchr(pick_path, '/');
    char was[300]; snprintf(was, sizeof was, "%s", sl ? sl + 1 : "");
    if (sl == pick_path) snprintf(pick_path, sizeof pick_path, "/"); else if (sl) *sl = 0;
    scan_pick();
    for (int i = 0; i < nent; i++) if (!strcmp(ent[i].name, was)) pick_sel = i;   // back on the folder we came from
}
static void scr_pick(void) {
    if (!pk_npl) pk_places();
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, (SDL_Color){20, 26, 38, 255}, U_BG);
    text(70, 34, F_BIG, pk_title(), U_TEXT, DW - 140);
    // the places
    int sx = 70, sy = 150, sw = 420;
    rrect(sx, sy, sw, DH - sy - 120, 22, U_BG2);
    text(sx + 30, sy + 22, F_TINY, L("LOCAIS", "PLACES"), U_FAINT, 0);
    for (int i = 0; i < pk_npl; i++) {
        int y = sy + 60 + i * 74, on = pk_focus == 0 && i == pk_place;
        int here = !strncmp(pick_path, pk_pl[i].path, strlen(pk_pl[i].path)) && strcmp(pk_pl[i].path, "/");
        if (on) rrect(sx + 14, y, sw - 28, 64, 16, U_SEL);
        else if (here) rrect(sx + 14, y, sw - 28, 64, 16, U_CARD);
        pk_folder_icon(sx + 34, y + 16, on ? U_TEXT : U_ACC);
        text(sx + 88, y + 14, F_ROW, pk_pl[i].label, on || here ? U_TEXT : U_DIM, sw - 110);
    }
    // the path and the list
    int lx = sx + sw + 30, lw = DW - lx - 70, ly = sy;
    rrect(lx, ly, lw, 64, 16, U_CARD);
    text(lx + 26, ly + 16, F_SMALL, pick_path, U_DIM, lw - 52);
    int rh = 70, top_y = ly + 84, vis = (DH - 120 - top_y) / rh;
    if (pick_sel >= nent) pick_sel = nent ? nent - 1 : 0;
    if (pick_sel < pick_top) pick_top = pick_sel;
    if (pick_sel >= pick_top + vis) pick_top = pick_sel - vis + 1;
    if (!nent) text(lx + 26, top_y + 20, F_SMALL, L("Pasta vazia", "Empty folder"), U_FAINT, 0);
    for (int i = pick_top; i < nent && i < pick_top + vis; i++) {
        int y = top_y + (i - pick_top) * rh, on = pk_focus == 1 && i == pick_sel;
        entry_t *e = &ent[i];
        if (e->kind == 2) {   // "use this folder": a button
            rrect(lx, y, lw, rh - 10, 16, on ? U_OK : (SDL_Color){28, 60, 44, 255});
            text(lx + 26, y + 14, F_ROW, L("Usar esta pasta", "Use this folder"), U_TEXT, lw - 52);
            continue;
        }
        rrect(lx, y, lw, rh - 10, 16, on ? U_SEL : U_CARD);
        if (e->kind == 0) pk_folder_icon(lx + 24, y + 13, on ? U_TEXT : U_ACC); else pk_file_icon(lx + 24, y + 13, on ? U_TEXT : U_OK);
        text(lx + 78, y + 14, F_ROW, !strcmp(e->name, "..") ? L(".. (voltar)", ".. (up)") : e->name, U_TEXT, lw - 110);
    }
    if (nent > vis) {   // the scroll bar
        int bh = (DH - 120 - top_y), th = bh * vis / nent; if (th < 40) th = 40;
        int ty = top_y + (bh - th) * pick_top / (nent - vis);
        rrect(DW - 60, top_y, 6, bh, 3, U_CARD); rrect(DW - 60, ty, 6, th, 3, U_DIM);
    }
    if (pick_dir_mode(pick_mode)) { const char *h[] = {"A", L("Abrir", "Open"), "X", L("Usar esta pasta", "Use this folder"), "B", L("Voltar uma pasta", "Up a folder"), "‹ ›", L("Locais / lista", "Places / list"), "Start", L("Cancelar", "Cancel"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Abrir / escolher", "Open / choose"), "B", L("Voltar uma pasta", "Up a folder"), "‹ ›", L("Locais / lista", "Places / list"), "Start", L("Cancelar", "Cancel"), ""}; hints(h); }
}
static void pick_ui_handle(void) {
    if (!pk_npl) pk_places();
    if (press_start()) { pick_active = 0; pk_npl = 0; cache_clear(); return; }
    if (edge_left()) pk_focus = 0;
    if (edge_right()) pk_focus = 1;
    if (pk_focus == 0) {
        if (edge_up() && pk_place > 0) pk_place--;
        if (edge_down() && pk_place < pk_npl - 1) pk_place++;
        if (press_a() && pk_place < pk_npl) { snprintf(pick_path, sizeof pick_path, "%s", pk_pl[pk_place].path); scan_pick(); pk_focus = 1; }
        if (press_b()) { pick_active = 0; pk_npl = 0; cache_clear(); }
        return;
    }
    if (edge_up() && pick_sel > 0) pick_sel--;
    if (edge_down() && pick_sel < nent - 1) pick_sel++;
    if (press_a()) { pick_enter(); if (!pick_active) pk_npl = 0; cache_clear(); return; }
    if (press_x() && pick_dir_mode(pick_mode)) {
        for (int i = 0; i < nent; i++) if (ent[i].kind == 2) { pick_sel = i; pick_enter(); break; }
        if (!pick_active) pk_npl = 0;
        cache_clear(); return;
    }
    if (press_b()) {
        if (!strcmp(pick_path, "/")) { pick_active = 0; pk_npl = 0; cache_clear(); return; }
        pk_up(); cache_clear();
    }
}
static void ui_render(void) {
    if (ui_blank) { sdl.SetRenderDrawColor(ren, 0, 0, 0, 255); sdl.RenderClear(ren); sdl.RenderPresent(ren); return; }   // blanked while installing
    ui_blend(1);
    if (dest_active) screen_dest();
    else if (pick_active) scr_pick();
    else {
        switch (scr) {
            case SCR_LIB: scr_lib(); break;
            case SCR_INSTALL: scr_install(); break;
            case SCR_SETTINGS: scr_settings(); break;
            case SCR_GAME: scr_game(); job_card(); break;
            case SCR_GAMESET: scr_gameset(); break;
            case SCR_WIZARD: scr_wizard(); break;
            case SCR_LOG: scr_log(); break;
            case SCR_SAVES: scr_saves(); break;
            case SCR_DEST: scr_dest(); break;
            case SCR_PADMAP: scr_padmap(); break;
        }
        if (job.pid > 0 && scr != SCR_GAME && scr != SCR_SAVES) job_card();
        if (confirm_on) confirm_draw();
        toast();
    }
    sdl.RenderPresent(ren);
}
static void ui_handle(void) {
    job_pump();
    if (confirm_on) { confirm_handle(); return; }
    if (scr < SCR_TOPS) {   // the three sections: L / R
        if (press_lb()) { go((scr + SCR_TOPS - 1) % SCR_TOPS); return; }
        if (press_rb()) { go((scr + 1) % SCR_TOPS); return; }
        // START no longer quits (it was easy to hit by mistake); B on the library asks first (ask_quit)
    }
    switch (scr) {
        case SCR_LIB: lib_handle(); break;
        case SCR_INSTALL: inst_handle(); break;
        case SCR_SETTINGS: settings_handle(); break;
        case SCR_GAME: game_handle(); break;
        case SCR_GAMESET: gameset_handle(); break;
        case SCR_WIZARD: wizard_handle(); break;
        case SCR_LOG: log_handle(); break;
        case SCR_SAVES: saves_handle(); break;
        case SCR_DEST: dest_ui_handle(); break;
        case SCR_PADMAP: padmap_handle(); break;
    }
}
static void ui_start(void) { scr = wizard_done ? (ngames ? SCR_LIB : SCR_INSTALL) : SCR_WIZARD; write_lang(); }
