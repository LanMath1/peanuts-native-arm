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
static void img_forget(const char *path) {
    for (int i = 0; i < nimgs; i++) if (!strcmp(imgs[i].path, path)) { if (imgs[i].t) sdl.DestroyTexture(imgs[i].t); imgs[i] = imgs[--nimgs]; return; }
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
enum { SCR_LIB, SCR_INSTALL, SCR_SETTINGS, SCR_TOPS, SCR_GAME, SCR_GAMESET, SCR_WIZARD, SCR_LOG, SCR_SAVES, SCR_DEST };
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
    }
}
static void status_of(const game_t *g, char *s, size_t n, SDL_Color *c) {
    if (!g->playable) { snprintf(s, n, "%s", L("Incompleto", "Incomplete")); *c = U_BAD; return; }
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    if (g->dir[0] && !is_file(own)) { snprintf(s, n, "%s", L("Falta o host", "Host missing")); *c = U_WARN; return; }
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
    if (lib_sel < ngames) { const char *h[] = {"A", L("Jogar", "Play"), "X", L("Opções do jogo", "Game options"), "Y", vy, "B", L("Sair", "Quit"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Instalar jogos", "Install games"), "Y", vy, "B", L("Sair", "Quit"), ""}; hints(h); }
}
static void lib_handle(void) {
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
static void addons_text(const det_t *d, char *s, size_t n) {
    int nu = 0, nd = 0;
    for (int k = 0; k < d->nadd; k++) { char t[17]; if (!tid_of(d->add[k], t)) continue; if (t[13] == '8') nu++; else nd++; }
    if (nu && nd) snprintf(s, n, "%s + %d DLC", L("Base + update", "Base + update"), nd);
    else if (nu) snprintf(s, n, "%s", L("Base + update", "Base + update"));
    else if (nd) snprintf(s, n, "Base + %d DLC", nd);
    else snprintf(s, n, "%s", L("Só o jogo base", "Base game only"));
}
static int inst_current(void);
static void scr_install(void) {
    fill(0, 0, DW, DH, U_BG);
    header(1);
    int x = 70, y = 140, w = DW - 140;
    // the action card: the queue's progress, or the button that starts it
    rrect(x, y, w, 150, 24, U_CARD);
    if (bld.active) {
        // the queue can change while it runs: this game is the (done + 1)th of done + the ones still marked (this one included)
        int cur = qdone + 1, total = qdone + queue_left(); if (total < cur) total = cur;
        char t[260], r[120], eta[64];
        const char *name = ""; for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) { name = det[i].name; break; }
        char pn[256]; pretty_name(name[0] ? name : bld.tid, pn, sizeof pn);
        if (total > 1) snprintf(t, sizeof t, "%s %s  (%d %s %d)", L("Instalando", "Installing"), pn, cur, L("de", "of"), total);
        else snprintf(t, sizeof t, "%s %s", L("Instalando", "Installing"), pn);
        text(x + 40, y + 24, F_ROW, t, U_TEXT, w - 500);
        fmt_eta(prog.eta_sec, eta, sizeof eta);
        if (prog.pct > 0) snprintf(r, sizeof r, "%d%%  ·  %s %s", prog.pct, L("faltam", "left"), eta); else snprintf(r, sizeof r, "%s", L("preparando…", "preparing…"));
        text_right(x + w - 40, y + 28, F_SMALL, r, U_ACC);
        rrect(x + 40, y + 78, w - 80, 14, 7, U_BG2);
        rrect(x + 40, y + 78, (int)((w - 80) * (prog.pct > 0 ? prog.pct : 0) / 100.0), 14, 7, U_ACC);
        text(x + 40, y + 104, F_TINY, prog.stage, U_DIM, w - 700);
        text_right(x + w - 40, y + 104, F_TINY, L("A na lista: pôr ou tirar da fila a qualquer momento", "A on the list: add to or remove from the queue any time"), U_FAINT);
        if (inst_sel == 0) rframe(x, y, w, 150, 24, 3, U_ACC);
    } else {
        int nsel = queue_left();
        int on = inst_sel == 0;
        rrect(x + 30, y + 30, 560, 90, 45, on ? (nsel ? U_OK : U_CARD2) : U_CARD2);
        char t[160];
        if (qpaused && nsel) snprintf(t, sizeof t, "%s (%d)", L("Continuar instalação", "Continue installing"), nsel);
        else snprintf(t, sizeof t, "%s (%d)", L("Instalar selecionados", "Install selected"), nsel);
        text_center(x + 30 + 280, y + 54, F_ROW, t, on && nsel ? (SDL_Color){10, 30, 20, 255} : U_TEXT);
        char info[1400]; snprintf(info, sizeof info, "%s %s", L("Jogos de:", "Games from:"), games_dir);
        text(x + 640, y + 36, F_SMALL, info, U_DIM, w - 700);
        char k[1300]; snprintf(k, sizeof k, "%s %s", L("Instalando em:", "Installing to:"), builds_dir);
        text(x + 640, y + 76, F_SMALL, k, U_DIM, w - 700);
    }
    // the games found
    int ly = y + 180, rh = 112, vis = 6;
    if (!ndet) {
        rrect(x, ly, w, 200, 24, U_CARD);
        text(x + 40, ly + 40, F_ROW, L("Nenhum jogo encontrado na pasta dos jogos.", "No games found in the games folder."), U_TEXT, w - 80);
        text(x + 40, ly + 96, F_SMALL, L("Os arquivos (.nsp, .xci, .nsz, .xcz) precisam ter o title id entre colchetes, como [0100000000010000].",
                                         "The files (.nsp, .xci, .nsz, .xcz) need the title id in brackets, like [0100000000010000]."), U_DIM, w - 80);
        text(x + 40, ly + 136, F_SMALL, L("Mude a pasta em Configurações.", "Change the folder in Settings."), U_DIM, w - 80);
    }
    int first = inst_sel > 0 ? inst_sel - 1 : 0, top = first - vis + 1; if (top < 0) top = 0;
    for (int i = top; i < ndet && i < top + vis; i++) {
        int ry = ly + (i - top) * rh, on = inst_sel == i + 1;
        rrect(x, ry, w, rh - 14, 18, on ? U_SEL : U_CARD);
        draw_cover(det[i].tid, NULL, det[i].name, x + 12, ry + 9, 80, 80, det[i].done && !det[i].sel ? 150 : 255);
        char t[256], a[160]; pretty_name(det[i].name, t, sizeof t); addons_text(&det[i], a, sizeof a);
        text(x + 116, ry + 14, F_ROW, t, U_TEXT, w - 600);
        text(x + 116, ry + 56, F_SMALL, a, U_DIM, w - 600);
        // the check box and the state
        int bx = x + w - 90;
        rrect(bx, ry + 26, 46, 46, 10, det[i].sel ? U_OK : U_BG2);
        if (det[i].sel) check_mark(bx + 9, ry + 30, 28);
        char stb[80]; const char *st = det[i].done ? L("Instalado", "Installed") : L("Novo", "New"); SDL_Color stc = det[i].done ? U_OK : U_ACC;
        int building = bld.active && !strcmp(det[i].app, qapp);
        if (building) st = L("Instalando…", "Installing…");
        else if (det[i].sel && (bld.active || qactive)) {   // its place after the one building
            int nth = queue_pos(i) - (inst_current() >= 0 ? 1 : 0);
            if (nth <= 1) snprintf(stb, sizeof stb, "%s", L("Próximo da fila", "Next in the queue"));
            else snprintf(stb, sizeof stb, "%s %d", L("Na fila ·", "Queued ·"), nth);
            st = stb; stc = U_WARN;
        }
        text_right(bx - 30, ry + 36, F_SMALL, st, stc);
    }
    if (bld.active) {
        int cur_row = inst_sel == 0 || (inst_sel - 1 < ndet && !strcmp(det[inst_sel - 1].app, qapp));
        const char *h[] = {"A", cur_row ? L("Cancelar este jogo", "Cancel this game") : (inst_sel - 1 < ndet && det[inst_sel - 1].sel ? L("Tirar da fila", "Remove from the queue") : L("Pôr na fila", "Add to the queue")),
                           "X", L("Todos na fila / nenhum", "Queue all / none"), "B", L("Biblioteca", "Library"), ""};
        hints(h);
    }
    else { const char *h[] = {"A", L("Marcar / instalar", "Mark / install"), "X", L("Marcar todos", "Mark all"), "Y", L("Procurar de novo", "Rescan"), "B", L("Biblioteca", "Library"), ""}; hints(h); }
}
// the row of the game building now, -1 when none
static int inst_current(void) {
    if (!bld.active) return -1;
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp) && det[i].sel) return i;
    return -1;
}
// X: every game (but the one building) into the queue, or, when they all are, out of it
static void queue_all_toggle(void) {
    int cur = inst_current(), all = 1;
    for (int i = 0; i < ndet; i++) if (i != cur && !det[i].sel) all = 0;
    for (int i = 0; i < ndet; i++) if (i != cur) queue_mark(i, !all);
    say(all ? L("Fila esvaziada", "Queue cleared") : L("Todos os jogos na fila", "All games queued"));
}
static void inst_handle(void) {
    int n = ndet + 1;
    if (edge_up() && inst_sel > 0) inst_sel--;
    if (edge_down() && inst_sel < n - 1) inst_sel++;
    if (press_b()) { go(SCR_LIB); return; }
    if (press_y()) { detect_games(); autohost_done = 0; char s[120]; snprintf(s, sizeof s, "%d %s", ndet, L("jogo(s) encontrado(s)", "game(s) found")); say(s); }
    if (press_x() && ndet) queue_all_toggle();
    if (press_a()) {
        int row = inst_sel - 1;
        if (bld.active && (row < 0 || (row < ndet && !strcmp(det[row].app, qapp)))) {   // the game building now
            const char *name = ""; for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) { name = det[i].name; break; }
            char pn[256], q[400]; pretty_name(name[0] ? name : bld.tid, pn, sizeof pn);
            if (queue_left() > 1) snprintf(q, sizeof q, "%s %s? %s", L("Cancelar a instalação de", "Cancel installing"), pn, L("A fila continua com os próximos jogos.", "The queue goes on with the next games."));
            else snprintf(q, sizeof q, "%s %s?", L("Cancelar a instalação de", "Cancel installing"), pn);
            ask(q, queue_skip);
            return;
        }
        if (row < 0) { if (qpaused) queue_resume(); else if (queue_start()) cache_clear(); return; }
        if (row < ndet) {
            int on = !det[row].sel;
            queue_mark(row, on);
            if (bld.active || qactive) { char pn[256], s[400]; pretty_name(det[row].name, pn, sizeof pn); snprintf(s, sizeof s, "%s %s", pn, on ? L("entrou na fila", "joined the queue") : L("saiu da fila", "left the queue")); say(s); }
        }
    }
}

// ------------------------------------------------------------------ per-game files: settings.ini (the host) and game.env (the options)
typedef struct { char k[64], v[256]; } kv_t;
static int kv_load(const char *path, kv_t *kv, int max) {
    FILE *f = fopen(path, "r"); if (!f) return 0;
    char line[512]; int n = 0;
    while (n < max && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#') continue;
        char *eq = strchr(line, '='); if (!eq) continue; *eq = 0;
        char *v = eq + 1; size_t vl = strlen(v);
        if (vl >= 2 && v[0] == '\'' && v[vl - 1] == '\'') { v[vl - 1] = 0; v++; }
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
    for (int i = 0; i < n; i++) fprintf(f, quote ? "%s='%s'\n" : "%s=%s\n", kv[i].k, kv[i].v);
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
static void gs_load(const game_t *g) {
    ensure_game_settings((game_t *)g);
    snprintf(gp_ini, sizeof gp_ini, "%s/settings.ini", g->save);
    snprintf(gp_env, sizeof gp_env, "%s/game.env", g->dir);
    n_ini = kv_load(gp_ini, g_ini, 40); n_env = kv_load(gp_env, g_env, 60);
}
static const char *opt_value(const opt_t *o) {
    if (o->ini) return kv_get(g_ini, n_ini, o->key);
    if (!strcmp(o->key, "VKDRIVER")) return kv_get(g_env, n_env, "VK_DRIVER_FILES");
    return kv_get(g_env, n_env, o->key);
}
static void opt_set(const opt_t *o, const char *v) {
    if (o->ini) { n_ini = kv_set(g_ini, n_ini, 40, o->key, v); kv_save(gp_ini, g_ini, n_ini, 0, NULL); return; }
    const char *val = v && v[0] ? v : NULL;
    if (!strcmp(o->key, "VKDRIVER")) { n_env = kv_set(g_env, n_env, 60, "VK_DRIVER_FILES", val); n_env = kv_set(g_env, n_env, 60, "VK_ICD_FILENAMES", val); }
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
    text(cx, cy + cs + 180, F_TINY, g->tid, U_FAINT, cs + 200);
    // the actions
    int ax = 760, ay = 150, aw = DW - ax - 90, ah = 86;
    for (int i = 0; i < NGACT; i++) {
        int y = ay + i * (ah + 12), on = i == game_sel;
        rrect(ax, y, aw, ah, 20, on ? U_SEL : (SDL_Color){24, 29, 39, 235});
        SDL_Color c = i == 0 ? U_OK : i == NGACT - 1 ? U_BAD : U_TEXT;
        const char *lab = ui_lang ? GACT_EN[i] : GACT_PT[i];
        char tmp[200];
        if (i == 2 && steam_has(g)) { snprintf(tmp, sizeof tmp, "%s", L("Atualizar atalho na Steam", "Update the Steam shortcut")); lab = tmp; }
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
        case 3: ask(L("Recompilar este jogo agora?", "Rebuild this game now?"), do_rebuild); break;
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
    int x = 70, y = 140, w = DW - 140, rh = 72, vis = 10, top = gs_sel - vis + 1; if (top < 0) top = 0;
    for (int i = top; i < NOPTS && i < top + vis; i++) {
        const opt_t *o = &OPTS[i]; int ry = y + (i - top) * rh, on = i == gs_sel;
        if (i == 0 || OPTS[i - 1].ini != o->ini || !strcmp(o->key, "DM_VK_PSO_ASYNC") || !strcmp(o->key, "VKDRIVER")) fill(x, ry - 4, w, 1, U_LINE);
        rrect(x, ry + 2, w, rh - 10, 16, on ? U_SEL : U_CARD);
        text(x + 30, ry + 16, F_ROW, ui_lang ? o->en : o->pt, U_TEXT, w / 2);
        int ci = opt_index(o); char lb[200] = "", v[600];
        if (ci < 0) snprintf(lb, sizeof lb, "%s", opt_value(o)); else opt_choice(o, ci, lb, sizeof lb, v, sizeof v);
        int lw = text_w(F_ROW, lb);
        text(x + w - 80 - lw, ry + 16, F_ROW, lb, ci > 0 ? U_ACC : U_DIM, 0);
        if (on) { text(x + w - 120 - lw, ry + 16, F_ROW, "‹", U_DIM, 0); text(x + w - 56, ry + 16, F_ROW, "›", U_DIM, 0); }
    }
    const opt_t *o = &OPTS[gs_sel];
    rrect(x, DH - 190, w, 84, 18, U_BG2);
    text(x + 30, DH - 172, F_SMALL, ui_lang ? o->help_en : o->help_pt, U_DIM, w - 60);
    const char *h[] = {"‹ ›", L("Mudar", "Change"), "X", L("Restaurar padrão", "Reset to default"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void gameset_handle(void) {
    if (edge_up() && gs_sel > 0) gs_sel--;
    if (edge_down() && gs_sel < NOPTS - 1) gs_sel++;
    if (press_b()) { go(SCR_GAME); return; }
    const opt_t *o = &OPTS[gs_sel];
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
       S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, S_N };
enum { SC_GENERAL, SC_FOLDERS, SC_DISPLAY, SC_AUDIO, SC_CONTROLS, SC_SYSTEM, SC_N };
static const int SC_ITEMS[SC_N][8] = {
    {S_LANG, S_VIEW, S_WIZ, S_QUIT, -1},
    {S_GAMES, S_ADDONS, S_KEYS, S_DEST, -1},
    {S_WIN, S_FULL, S_HUD, -1},
    {S_VOL, -1},
    {S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, -1},
    {S_TOOLS, S_LOG, -1},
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
        case S_TOOLS: if (a) { cache_clear(); run_installer_ui(); cache_clear(); } break;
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
    for (int i = 0; i < 6; i++) circle(DW - 70 - (5 - i) * 34, 70, i == wiz_step ? 9 : 6, i <= wiz_step ? U_ACC : U_FAINT);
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
static int wiz_count_dumps(const char *dir) { char save[1024]; snprintf(save, sizeof save, "%s", games_dir); snprintf(games_dir, sizeof games_dir, "%s", dir); detect_games(); int n = ndet; snprintf(games_dir, sizeof games_dir, "%s", save); detect_games(); return n; }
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
        case 5: {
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
    int n = wiz_step == 0 || wiz_step == 1 || wiz_step == 2 || wiz_step == 3 ? 2 : wiz_step == 4 ? (ndu ? (ndu < 4 ? ndu : 4) : 1) : 1;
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
        case 5: wizard_done = 1; save_config(); go(ngames ? SCR_LIB : SCR_INSTALL); return;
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
static void ui_render(void) {
    ui_blend(1);
    if (dest_active) screen_dest();
    else if (pick_active) screen_pick();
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
    }
}
static void ui_start(void) { scr = wizard_done ? (ngames ? SCR_LIB : SCR_INSTALL) : SCR_WIZARD; write_lang(); }
