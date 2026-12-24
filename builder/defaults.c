// Settings › Games: the values a game gets when it is installed, and "Apply to games", which puts them in the ones the player marks. A value lives in the game's own
// files (game.env, save/settings.ini), as if chosen on its page. defaults.txt in the game's folder says which value of each option came from here: one that is another
// now is the player's own choice, and stays unless it is marked. Included by ui.c (the per-game files' reading and writing: kv_*)

static const opt_t *def_opt(int k) { for (int i = 0; i < NOPTS; i++) if (!strcmp(OPTS[i].key, DEF_KEY[k])) return &OPTS[i]; return &OPTS[0]; }
static int def_is_ini(int k) { return k == D_HUD || k == D_VOL || k == D_MENU; }
static int fps_takes(const char *pack, const char *v) {   // a game with frame rate modes in its profile takes those alone (gs_build)
    static char lp[1200], lv[40]; static int lr;   // the last answer: a page asks at every frame
    if (!v[0] || !strcmp(v, "0") || !pack[0]) return 1;
    if (!strcmp(lp, pack) && !strcmp(lv, v)) return lr;
    char p[1400], line[2048]; snprintf(p, sizeof p, "%s/game.tsv", pack);
    FILE *f = fopen(p, "r"); if (!f) return 1;
    int ok = 1;
    while (fgets(line, sizeof line, f)) if (!strncmp(line, "fps_modes\t", 10)) {
        ok = 0; line[strcspn(line, "\r\n")] = 0; char *e = strchr(line + 10, '\t'); if (e) *e = 0;
        for (char *sv = NULL, *t = strtok_r(line + 10, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) if (atoi(t) == atoi(v)) ok = 1;
    }
    fclose(f); snprintf(lp, sizeof lp, "%s", pack); snprintf(lv, sizeof lv, "%s", v); return lr = ok;
}
static const char *def_for(const char *pack, int k) { return k == D_FPS && !fps_takes(pack, def_val[k]) ? "" : def_val[k]; }   // the default as this game takes it
static void def_label(int k, const char *v, char *o, size_t n) {   // a value's words
    const opt_t *q = def_opt(k); char lb[200], c[600];
    for (int i = 0; opt_choice(q, i, lb, sizeof lb, c, sizeof c) == 0; i++) if (!strcmp(c, v)) { snprintf(o, n, "%s", lb); return; }
    if (k == D_FPS && atoi(v) > 0) snprintf(o, n, "%d fps", atoi(v)); else if (k == D_VOL) snprintf(o, n, "%d%%", atoi(v)); else snprintf(o, n, "%s", v);
}

// one game's files, apart from the ones of the game page that may be open (g_ini, g_env)
static struct { kv_t ini[40], env[60], rec[NDEF + 4]; int ni, ne, nr, has_ini; char dir[700], pini[1000], penv[1000], prec[1000]; } gf;
static void gf_load(const char *dir, const char *save) {
    snprintf(gf.dir, sizeof gf.dir, "%s", dir); snprintf(gf.pini, sizeof gf.pini, "%s/settings.ini", save);
    snprintf(gf.penv, sizeof gf.penv, "%s/game.env", dir); snprintf(gf.prec, sizeof gf.prec, "%s/defaults.txt", dir);
    gf.has_ini = is_file(gf.pini); gf.ni = kv_load(gf.pini, gf.ini, 40); gf.ne = kv_load(gf.penv, gf.env, 60); gf.nr = kv_load(gf.prec, gf.rec, NDEF + 4);
}
static const char *const UP_KEYS[3] = {"DM_VK_PRESENT_NEAREST", "DM_VK_FSR", "DM_VK_PRESENT_SGSR"};
static const char *gf_val(int k) {   // the game's value of a default's option
    if (def_is_ini(k)) { const char *v = kv_get(gf.ini, gf.ni, DEF_KEY[k]); return v ? v : gf.has_ini ? DEF_FACT[k] : def_val[k]; }   // no settings.ini yet: it gets the defaults on the first start
    if (k == D_UP) { for (int i = 0; i < 3; i++) { const char *v = kv_get(gf.env, gf.ne, UP_KEYS[i]); if (v && *v && strcmp(v, "0")) return UP_KEYS[i]; } return ""; }
    const char *v = kv_get(gf.env, gf.ne, DEF_KEY[k]); if (!v) return "";
    return k == D_LANG2 && !strcmp(v, "en-US") ? "" : v;
}
static int gf_own(int k) {   // the player chose it: it is not what the defaults put there, nor what every game had before there were any
    const char *v = gf_val(k), *r = kv_get(gf.rec, gf.nr, DEF_KEY[k]);
    if (r) return strcmp(v, r) != 0;
    return strcmp(v, DEF_FACT[k]) && !(k == D_HUD && !strcmp(v, def_old_hud)) && !(k == D_VOL && !strcmp(v, def_old_vol));
}
static void gf_put(int k, const char *v) {
    if (def_is_ini(k)) gf.ni = kv_set(gf.ini, gf.ni, 40, DEF_KEY[k], v[0] ? v : DEF_FACT[k]);
    else if (k == D_UP) for (int i = 0; i < 3; i++) gf.ne = kv_set(gf.env, gf.ne, 60, UP_KEYS[i], !strcmp(v, UP_KEYS[i]) ? "1" : NULL);
    else gf.ne = kv_set(gf.env, gf.ne, 60, DEF_KEY[k], v[0] ? v : NULL);
}
static void gf_note(int k, const char *v) { gf.nr = kv_set(gf.rec, gf.nr, NDEF + 4, DEF_KEY[k], v); }
#define GF_INI 1
#define GF_ENV 2
#define GF_REC 4
static void gf_save(int what) {
    if (what & GF_INI) kv_save(gf.pini, gf.ini, gf.ni, 0, NULL);
    if (what & GF_ENV) kv_save(gf.penv, gf.env, gf.ne, 1, ENV_HEAD);
    if (what & GF_REC) kv_save(gf.prec, gf.rec, gf.nr, 0, "# Peanuts Native: the values Settings > Games gave this game (the builder writes it; a setting that is another now was chosen for this game)\n");
}

static void defs_note(const game_t *g, int k) { gf_load(g->dir, g->save); gf_note(k, gf_val(k)); gf_save(GF_REC); }   // back to the default on its page: it follows the defaults again
static void defs_note_ini(const char *dir) {   // a settings.ini made just now with the defaults (nxb.c ensure_game_settings)
    char sv[900]; snprintf(sv, sizeof sv, "%s/save", dir); gf_load(dir, sv);
    for (int k = 0; k < NDEF; k++) if (def_is_ini(k)) gf_note(k, def_val[k]);
    gf_save(GF_REC);
}
static void defs_new_game(const char *dir, const char *tid) {   // at the end of an installation: a game that was not here starts with the defaults; one made again keeps its own
    char sv[900], env[900], pack[1200]; snprintf(sv, sizeof sv, "%s/save", dir); snprintf(env, sizeof env, "%s/game.env", dir);
    game_t t; memset(&t, 0, sizeof t); snprintf(t.save, sizeof t.save, "%s", sv);   // no folder in it: the note is written below, once
    snprintf(env, sizeof env, "%s/settings.ini", sv); int had = is_file(env); snprintf(env, sizeof env, "%s/game.env", dir); had |= is_file(env);
    ensure_game_settings(&t);
    if (had) return;
    find_pack(dir, tid, pack, sizeof pack); gf_load(dir, sv);
    int e = 0;
    for (int k = 0; k < NDEF; k++) { const char *v = def_for(pack, k); if (!def_is_ini(k) && strcmp(v, DEF_FACT[k])) { gf_put(k, v); e = GF_ENV; } gf_note(k, v); }
    gf_save(e | GF_REC);
}
// once, with the nxb.ini of a version whose games' language was one setting for all: the games with none of their own keep it
static void defs_migrate(void) {
    if (def_ver) return;
    if (!strcmp(def_val[D_LANG], ui_lang ? "en-US" : "pt-BR")) def_val[D_LANG][0] = 0;   // Peanuts' own language: what a game with none follows anyway
    if (def_val[D_LANG][0] || def_val[D_LANG2][0]) for (int i = 0; i < ngames; i++) if (games[i].dir[0]) {
        gf_load(games[i].dir, games[i].save); int e = 0;
        for (int k = D_LANG; k <= D_LANG2; k++) if (def_val[k][0] && !kv_get(gf.env, gf.ne, DEF_KEY[k])) { gf_put(k, def_val[k]); gf_note(k, def_val[k]); e = GF_ENV | GF_REC; }
        if (e) gf_save(e);
    }
    def_ver = 1; save_config();
}

// ---------- Apply to games: what each game has now, what it would get, and which ones are marked
typedef struct { int gi, n, own, mark, takes; char from[40]; } apg_t;   // the game; how many values would change; one of those is the player's own; one option: whether the game takes the new value, and the value it has
static apg_t apg[MAXG]; static int napg, ap_k, ap_all;   // the option asked for, or all of them
static int ap_keys(int k) { return ap_all || k == ap_k; }
static void ap_read(const game_t *g, apg_t *a) {
    gf_load(g->dir, g->save); a->n = a->own = 0; a->takes = 1; snprintf(a->from, sizeof a->from, "%s", gf_val(ap_k));
    for (int k = 0; k < NDEF; k++) if (ap_keys(k)) {
        if (k == D_FPS && !fps_takes(g->pack, def_val[k])) { if (!ap_all) a->takes = 0; continue; }
        if (!strcmp(gf_val(k), def_val[k])) continue;
        a->n++; if (gf_own(k)) a->own = 1;
    }
}
static void ap_scan(void) {   // the marks as they start: every game that would change, but the ones with a choice of the player's
    static apg_t same[MAXG]; int ns = 0; napg = 0;   // the ones with something to change first
    for (int i = 0; i < ngames && napg + ns < MAXG; i++) if (games[i].dir[0]) { apg_t a; a.gi = i; ap_read(&games[i], &a); a.mark = a.n && !a.own; if (a.n) apg[napg++] = a; else same[ns++] = a; }
    memcpy(apg + napg, same, sizeof *same * (size_t)ns); napg += ns;
}
static int ap_n(void) { return napg; }
static int *ap_gi(int i) { return &apg[i].gi; }
static void ap_drop(void) { int n = 0; for (int i = 0; i < napg; i++) if (apg[i].gi >= 0) apg[n++] = apg[i]; napg = n; }   // a game that is not there any more
static int ap_marked(int *own) { int n = 0; *own = 0; for (int i = 0; i < napg; i++) if (apg[i].mark) { n++; *own += apg[i].own; } return n; }
static int ap_run(void) {   // the marked games get the values; returns how many
    int done = 0;
    for (int i = 0; i < napg; i++) {
        apg_t *a = &apg[i]; game_t *g = &games[a->gi];
        if (a->n && !a->mark) continue;
        if (a->mark) ensure_game_settings(g);
        gf_load(g->dir, g->save); int e = 0;
        for (int k = 0; k < NDEF; k++) if (ap_keys(k)) {
            if (k == D_FPS && !fps_takes(g->pack, def_val[k])) continue;
            if (strcmp(gf_val(k), def_val[k])) { if (!a->mark) continue; gf_put(k, def_val[k]); e |= def_is_ini(k) ? GF_INI : GF_ENV; }
            const char *r = kv_get(gf.rec, gf.nr, DEF_KEY[k]); if (!r || strcmp(r, def_val[k])) { gf_note(k, def_val[k]); e |= GF_REC; }   // also where it was already so: it follows the defaults from here
        }
        if (e) gf_save(e);
        done += a->mark;
        if (gp_env[0] && !strcmp(gp_env, gf.penv)) { n_ini = kv_load(gp_ini, g_ini, 40); n_env = kv_load(gp_env, g_env, 60); }   // the game page's copy of the same files
    }
    return done;
}
