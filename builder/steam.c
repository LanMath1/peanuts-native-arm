// Steam shortcuts (included by ui.c): a game folder's run.sh as a non-Steam game, with its art, in Steam's binary shortcuts.vdf.
// The file: 0x00 "shortcuts" 0x00, then one map a shortcut (0x00 "<index>" 0x00, its fields, 0x08), then 0x08 0x08. A field is
// 0x01 key 0x00 string 0x00, or 0x02 key 0x00 int32, or 0x00 key 0x00 (a map, as "tags") ... 0x08. The shortcut's app id is
// crc32(exe + name) | 0x80000000, as Steam makes it; its art goes to config/grid/<app id>p.png (capsule), <app id>.png (header),
// <app id>_hero.png and <app id>_icon.png. Steam reads the file when it starts: while it runs the change goes through Steam itself
// (steam_live.c) and shows at once; when that is not possible the file is written all the same, and it shows after a restart.

static uint32_t crc32_of(const unsigned char *p, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) { c ^= p[i]; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); }
    return c ^ 0xFFFFFFFFu;
}
// the Steam user whose files are newest (userdata/<id>/config), "" when Steam has none
static int steam_user_dir(char *out, size_t n) {
    char base[1100]; snprintf(base, sizeof base, "%s/.local/share/Steam/userdata", g_home);
    if (!is_dir(base)) snprintf(base, sizeof base, "%s/.steam/steam/userdata", g_home);
    DIR *d = opendir(base); if (!d) return 0;
    struct dirent *e; time_t best = 0; out[0] = 0;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.' || !strcmp(e->d_name, "0") || !isdigit((unsigned char)e->d_name[0])) continue;
        char cfg[1400]; snprintf(cfg, sizeof cfg, "%s/%s/config", base, e->d_name);
        struct stat st; char lc[1500]; snprintf(lc, sizeof lc, "%s/localconfig.vdf", cfg);
        time_t t = !stat(lc, &st) ? st.st_mtime : (!stat(cfg, &st) ? st.st_mtime : 0);
        if (is_dir(cfg) && t >= best) { best = t; snprintf(out, n, "%s", cfg); }
    }
    closedir(d);
    return out[0] != 0;
}
typedef struct { unsigned char *p; size_t n, cap; } buf_t;
static void bput(buf_t *b, const void *d, size_t n) {
    if (b->n + n > b->cap) { b->cap = (b->n + n) * 2 + 256; b->p = realloc(b->p, b->cap); }
    memcpy(b->p + b->n, d, n); b->n += n;
}
static void bstr(buf_t *b, const char *k, const char *v) { unsigned char t = 1; bput(b, &t, 1); bput(b, k, strlen(k) + 1); bput(b, v, strlen(v) + 1); }
static void bint(buf_t *b, const char *k, uint32_t v) { unsigned char t = 2; bput(b, &t, 1); bput(b, k, strlen(k) + 1); unsigned char le[4] = {v, v >> 8, v >> 16, v >> 24}; bput(b, le, 4); }
// one level of a map from pos; returns the position after its 0x08, or 0 on a malformed file. At depth 1 (the shortcuts) each entry's
// index, start, end and Exe are reported
typedef struct { int index; size_t start, end; uint32_t id; char exe[1200]; } vdf_ent;
typedef struct { vdf_ent *v; int n, cap; } vdf_list;   // as many as the file has (EmuDeck and the like write hundreds); vdf_free
static void vdf_free(vdf_list *l) { free(l->v); memset(l, 0, sizeof *l); }
static size_t vdf_map(const unsigned char *p, size_t n, size_t pos, int depth, vdf_list *l) {
    if (depth > 8) return 0;
    while (pos < n) {
        unsigned char t = p[pos++];
        if (t == 0x08) return pos;
        const char *key = (const char *)p + pos; size_t kl = strnlen(key, n - pos); if (pos + kl >= n) return 0; pos += kl + 1;
        if (t == 0x00) {
            size_t s = pos - kl - 2, e;
            int me = -1;
            if (depth == 1) {
                if (l->n == l->cap) { int c = l->cap ? l->cap * 2 : 64; vdf_ent *v = realloc(l->v, (size_t)c * sizeof *v); if (!v) return 0; l->v = v; l->cap = c; }
                me = l->n++; l->v[me].index = atoi(key); l->v[me].start = s; l->v[me].end = s; l->v[me].id = 0; l->v[me].exe[0] = 0;
            }
            if (!(e = vdf_map(p, n, pos, depth + 1, l))) return 0;
            if (me >= 0) l->v[me].end = e;
            pos = e;
        } else if (t == 0x01) {
            const char *v = (const char *)p + pos; size_t vl = strnlen(v, n - pos); if (pos + vl >= n) return 0;
            if (depth == 2 && l->n > 0 && !strcasecmp(key, "exe")) snprintf(l->v[l->n - 1].exe, sizeof l->v[0].exe, "%s", v);
            pos += vl + 1;
        } else if (t == 0x02) {
            if (depth == 2 && l->n > 0 && pos + 4 <= n && !strcasecmp(key, "appid")) l->v[l->n - 1].id = p[pos] | (uint32_t)p[pos + 1] << 8 | (uint32_t)p[pos + 2] << 16 | (uint32_t)p[pos + 3] << 24;
            pos += 4;
        }
        else if (t == 0x07) pos += 8;
        else return 0;
    }
    return 0;
}
static unsigned char *read_all(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *p = sz > 0 ? malloc((size_t)sz) : NULL;
    if (p && fread(p, 1, (size_t)sz, f) != (size_t)sz) { free(p); p = NULL; }
    fclose(f); *n = p ? (size_t)sz : 0; return p;
}
static void steam_exe_of(const game_t *g, char *out, size_t n) { snprintf(out, n, "\"%s/run.sh\"", g->dir); }
// whether Steam has the game's shortcut: the list of its shortcuts' programs is read again every three seconds, or after a change here (steam_dirty)
static int steam_dirty;
static int steam_has(const game_t *g) {
    static vdf_list l; static uint32_t at;
    if (!at || steam_dirty || sdl.GetTicks() - at > 3000) {
        at = sdl.GetTicks() | 1; steam_dirty = 0; l.n = 0;
        char cfg[1400], path[1500]; size_t n = 0; unsigned char *p = NULL;
        if (steam_user_dir(cfg, sizeof cfg)) { snprintf(path, sizeof path, "%s/shortcuts.vdf", cfg); p = read_all(path, &n); }
        if (!(p && n > 11 && p[0] == 0 && !memcmp(p + 1, "shortcuts", 10) && vdf_map(p, n, 11, 1, &l))) l.n = 0;
        free(p);
    }
    char exe[1300]; steam_exe_of(g, exe, sizeof exe);
    for (int i = 0; i < l.n; i++) if (!strncmp(l.v[i].exe, exe, sizeof l.v[i].exe - 1)) return 1;
    return 0;
}
// art: the cover over a darkened, enlarged copy of itself, W x H, written as PNG
static int art_compose(const char *cover, int W, int H, int icon_pct, const char *out) {
    int w, h, ch; unsigned char *src = stbi_load(cover, &w, &h, &ch, 4); if (!src) return 0;
    unsigned char *dst = malloc((size_t)W * H * 4); if (!dst) { stbi_image_free(src); return 0; }
    int bs = W > H ? W : H;   // the background: the cover scaled to cover the image, darkened
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int sx = (x + (bs - W) / 2) * w / bs, sy = (y + (bs - H) / 2) * h / bs;
        const unsigned char *s = src + ((size_t)sy * w + sx) * 4; unsigned char *d = dst + ((size_t)y * W + x) * 4;
        d[0] = s[0] * 40 / 100; d[1] = s[1] * 40 / 100; d[2] = s[2] * 45 / 100; d[3] = 255;
    }
    int is = (W < H ? W : H) * icon_pct / 100, ox = (W - is) / 2, oy = (H - is) / 2;
    for (int y = 0; y < is; y++) for (int x = 0; x < is; x++) {
        const unsigned char *s = src + ((size_t)(y * h / is) * w + x * w / is) * 4; unsigned char *d = dst + ((size_t)(y + oy) * W + x + ox) * 4;
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255;
    }
    int ok = stbi_write_png(out, W, H, 4, dst, W * 4);
    free(dst); stbi_image_free(src); return ok;
}
// the shortcuts.vdf of the newest Steam user, read and checked: p NULL with ok when the file does not exist yet
static int vdf_load(char *path, size_t pn, unsigned char **p, size_t *n, vdf_list *l, char *err, size_t en) {
    memset(l, 0, sizeof *l);
    char cfg[1400];
    if (!steam_user_dir(cfg, sizeof cfg)) { snprintf(err, en, "%s", L("Steam não encontrada neste aparelho", "Steam was not found on this device")); return 0; }
    snprintf(path, pn, "%s/shortcuts.vdf", cfg);
    *p = read_all(path, n);
    if (*p && !(*n > 11 && (*p)[0] == 0 && !memcmp(*p + 1, "shortcuts", 10) && vdf_map(*p, *n, 11, 1, l))) {
        free(*p); *p = NULL; vdf_free(l); snprintf(err, en, "%s", L("shortcuts.vdf da Steam em formato desconhecido: nada mudado", "Steam's shortcuts.vdf has an unknown format: nothing changed")); return 0;
    }
    return 1;
}
static int vdf_write(const char *path, const unsigned char *d, size_t n, char *err, size_t en) {
    char bak[1600]; snprintf(bak, sizeof bak, "%s.peanuts-bak", path);
    if (is_file(path)) copy_file(path, bak);   // the file as it was, once per change
    steam_dirty = 1;
    char tmp[1600]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb"); int ok = f && fwrite(d, 1, n, f) == n; if (f && fclose(f)) ok = 0;
    if (!ok || rename(tmp, path)) { unlink(tmp); snprintf(err, en, "%s", L("Não consegui gravar o shortcuts.vdf da Steam", "Could not write Steam's shortcuts.vdf")); return 0; }
    return 1;
}
#include "steam_live.c"
// how the last change was made, for what the player is told: 1 Steam has it now, 0 it needs a restart of Steam, 2 Steam was closed (it reads it when it opens)
static int steam_how;
static const char *steam_when(void) { return steam_how == 1 ? "" : steam_how == 2 ? L(": a Steam mostra quando abrir", ": shown when Steam opens") : L(": reinicie a Steam para ver", ": restart Steam to see the change"); }
// Steam writes its file a moment after a change of its own: waits (3 s at most) until it has, or no longer has, exe
static int vdf_wait(const char *path, const char *exe, size_t cmp, int want) {
    for (int i = 0; i < 60; i++) {
        size_t n; unsigned char *p = read_all(path, &n); vdf_list l = {0}; int has = 0;
        if (p && n > 11 && vdf_map(p, n, 11, 1, &l)) { for (int k = 0; k < l.n; k++) if (!strncmp(l.v[k].exe, exe, cmp)) has = 1; } else has = !want;
        free(p); vdf_free(&l); steam_dirty = 1;
        if (has == want) return 1;
        usleep(50000);
    }
    return 0;
}
// the system's own wrapper for a game's command: its per-game fan, cores and driver settings then apply to it too
static const char *steam_opts(void) {
    return is_exec("/usr/bin/pocknix-game-launch") ? "pocknix-game-launch %command%" : is_exec("/usr/libexec/armada/armada-game-launch") ? "/usr/libexec/armada/armada-game-launch %command%" : "";
}
// a shortcut for any program: 0 failed, 1 there already, 2 added (appid_out: its id, for the art). live: Steam's connection when it can take
// changes (-1 no), for the art; the caller closes it
static int steam_add_entry(const char *name, const char *exe_path, const char *start_dir, const char *icon, uint32_t *appid_out, int *live, char *err, size_t en) {
    char path[1500]; unsigned char *p; size_t n; vdf_list l; *live = -1; steam_how = 0;
    if (!vdf_load(path, sizeof path, &p, &n, &l, err, en)) return 0;
    char exe[1300], start[1300], key[1600]; const char *opts = steam_opts();
    snprintf(exe, sizeof exe, "\"%s\"", exe_path); snprintf(start, sizeof start, "\"%s\"", start_dir);
    snprintf(key, sizeof key, "%s%s", exe, name);
    uint32_t appid = crc32_of((const unsigned char *)key, strlen(key)) | 0x80000000u;
    int there = -1; for (int i = 0; i < l.n; i++) if (!strncmp(l.v[i].exe, exe, sizeof l.v[i].exe - 1)) { there = i; if (l.v[i].id) appid = l.v[i].id; break; }
    if (appid_out) *appid_out = appid;
    if ((*live = slive_open(path, l.n)) >= 0) {
        int added = 0; uint32_t id = slive_add(*live, name, exe_path, start_dir, opts, icon && is_file(icon) ? icon : "", there >= 0 ? appid : 0, &added);
        if (id) {
            steam_how = 1; if (appid_out) *appid_out = id;
            if (added) { vdf_wait(path, exe, sizeof l.v[0].exe - 1, 1); fprintf(stderr, "nxb: steam shortcut %u \"%s\" -> %s (Steam open)\n", id, name, exe); }
            free(p); vdf_free(&l); return added ? 2 : 1;
        }
        close(*live); *live = -1;   // Steam did not take it: the file
    }
    if (!steam_open()) steam_how = 2;
    if (there >= 0) { free(p); vdf_free(&l); return 1; }
    int idx = 0; for (int i = 0; i < l.n; i++) if (l.v[i].index >= idx) idx = l.v[i].index + 1;
    vdf_free(&l);
    buf_t b = {0};
    if (p && n >= 2) bput(&b, p, n - 2); else { unsigned char h0 = 0; bput(&b, &h0, 1); bput(&b, "shortcuts", 10); }
    unsigned char z = 0, e8 = 8; char is[16]; snprintf(is, sizeof is, "%d", idx);
    bput(&b, &z, 1); bput(&b, is, strlen(is) + 1);
    // the field names and order Steam writes itself (lower-case appname / exe, sortas)
    bint(&b, "appid", appid); bstr(&b, "appname", name); bstr(&b, "exe", exe); bstr(&b, "StartDir", start);
    bstr(&b, "icon", icon && is_file(icon) ? icon : ""); bstr(&b, "ShortcutPath", ""); bstr(&b, "LaunchOptions", opts);
    bint(&b, "IsHidden", 0); bint(&b, "AllowDesktopConfig", 1); bint(&b, "AllowOverlay", 1); bint(&b, "OpenVR", 0); bint(&b, "Devkit", 0);
    bstr(&b, "DevkitGameID", ""); bint(&b, "DevkitOverrideAppID", 0); bint(&b, "LastPlayTime", 0); bstr(&b, "FlatpakAppID", ""); bstr(&b, "sortas", "");
    bput(&b, &z, 1); bput(&b, "tags", 5); bput(&b, &e8, 1);   // tags: an empty map
    bput(&b, &e8, 1);                                        // the entry's end
    bput(&b, &e8, 1); bput(&b, &e8, 1);                      // the shortcuts' and the file's end
    free(p);
    int ok = vdf_write(path, b.p, b.n, err, en);
    free(b.p);
    if (ok) fprintf(stderr, "nxb: steam shortcut %u \"%s\" -> %s\n", appid, name, exe);
    return ok ? 2 : 0;
}
// the shortcuts whose program is inside dir go (games deleted by hand); returns how many, -1 on an error
static int steam_remove_under(const char *dir, char *err, size_t en) {
    char path[1500]; unsigned char *p; size_t n; vdf_list l;
    steam_how = 0;
    if (!vdf_load(path, sizeof path, &p, &n, &l, err, en)) return -1;
    if (!p) return 0;
    char pre[1200]; snprintf(pre, sizeof pre, "\"%s/", dir);
    uint32_t id[64]; int nid = 0, all = 0; for (int i = 0; i < l.n; i++) if (!strncmp(l.v[i].exe, pre, strlen(pre))) { all++; if (l.v[i].id && nid < 64) id[nid++] = l.v[i].id; }
    if (!all) { free(p); vdf_free(&l); return 0; }
    int fd = slive_open(path, l.n);
    if (fd >= 0) {
        int ok = slive_remove(fd, id, nid) && vdf_wait(path, pre, strlen(pre), 0); close(fd);
        if (ok) {
            char *cf = strrchr(path, '/'); if (cf) *cf = 0;   // Steam deletes the art it was given, not the icon beside it
            for (int i = 0; i < nid; i++) { char o[1700]; snprintf(o, sizeof o, "%s/grid/%u_icon.png", path, id[i]); unlink(o); }
            steam_how = 1; free(p); vdf_free(&l); fprintf(stderr, "nxb: steam shortcuts removed (Steam open): %d under %s\n", all, dir); return all;
        }
        free(p); vdf_free(&l); if (!vdf_load(path, sizeof path, &p, &n, &l, err, en)) return -1;   // what Steam left there goes from the file
        if (!p) return all;
    } else if (!steam_open()) steam_how = 2;
    const vdf_ent *ents = l.v; int ne = l.n;
    buf_t b = {0}; size_t at = 11; int gone = 0, idx = 0;
    bput(&b, p, 11);
    for (int i = 0; i < ne; i++) {
        if (!strncmp(ents[i].exe, pre, strlen(pre))) { fprintf(stderr, "nxb: steam shortcut removed: %s\n", ents[i].exe); gone++; at = ents[i].end; continue; }
        // the entry, renumbered so the indices stay 0..n-1
        size_t keylen = strlen((const char *)p + ents[i].start + 1) + 2;
        unsigned char z = 0; char is[16]; snprintf(is, sizeof is, "%d", idx++);
        bput(&b, &z, 1); bput(&b, is, strlen(is) + 1);
        bput(&b, p + ents[i].start + keylen, ents[i].end - ents[i].start - keylen);
        at = ents[i].end;
    }
    bput(&b, p + at, n - at);   // the closing 0x08 0x08
    int ok = !gone || vdf_write(path, b.p, b.n, err, en);
    free(b.p); free(p); vdf_free(&l);
    return ok ? gone : -1;
}
// a game's shortcut, with its art from the game's cover: 0 failed (err says why), 1 the shortcut was there (art refreshed), 2 added
static int steam_add(const game_t *g, char *err, size_t en) {
    if (!g->dir[0]) { snprintf(err, en, "%s", L("Este jogo não tem pasta própria", "This game has no folder of its own")); return 0; }
    char cfg[1400], run[1300], name[256], icon[1300];
    if (!steam_user_dir(cfg, sizeof cfg)) { snprintf(err, en, "%s", L("Steam não encontrada neste aparelho", "Steam was not found on this device")); return 0; }
    snprintf(run, sizeof run, "%s/run.sh", g->dir); pretty_name(g->name, name, sizeof name);
    const char *cov = cover_of(g->tid, g->dir);
    snprintf(icon, sizeof icon, "%s/cover.png", g->dir);
    if (cov && strcmp(cov, icon)) copy_file(cov, icon);
    uint32_t appid = 0; int live;
    int r = steam_add_entry(name, run, g->dir, icon, &appid, &live, err, en);
    if (!r) return 0;
    char grid[1500]; snprintf(grid, sizeof grid, "%s/grid", cfg); mkdir_p(grid);
    if (is_file(icon)) {   // the capsule, the header, the hero and the icon
        char o[1700];
        // an open Steam is given each one too: it shows the new image then, not after a restart
        snprintf(o, sizeof o, "%s/%up.png", grid, appid); if (art_compose(icon, 600, 900, 86, o) && live >= 0) slive_art(live, appid, 0, o);
        snprintf(o, sizeof o, "%s/%u.png", grid, appid); if (art_compose(icon, 920, 430, 86, o) && live >= 0) slive_art(live, appid, 3, o);
        snprintf(o, sizeof o, "%s/%u_hero.png", grid, appid); if (art_compose(icon, 1920, 620, 70, o) && live >= 0) slive_art(live, appid, 1, o);
        snprintf(o, sizeof o, "%s/%u_icon.png", grid, appid); copy_file(icon, o);
    }
    if (live >= 0) close(live);
    return r;
}