// The kits: games the app does not bring itself (https://github.com/davdxpx/peanuts-kits; host/pn_kits.py downloads, checks and places them). Included by nxb.c.
// Nothing to do for the player: a game in the games folder that the tools cannot build and the list of kits has gets its kit (some 400 KB) in the background,
// and is a supported game from then on, like the others: a placed kit is a profile in peanuts-native/games. Settings › Installation › Kits for new games turns it off.
typedef struct { char tid[17], ver[20], any[14], here[14], vers[90]; int size, ok; } gkit_t;   // a row of <root>/kits/index.tsv
static gkit_t *gks; static int ngks; static long gk_when;   // the list, and when it was made
static pid_t gk_pid; static int gk_fd = -1; static char gk_buf[8192]; static size_t gk_len; static unsigned gk_seen; static uint64_t gk_next;
static enum { GK_NONE, GK_RUN, GK_OK, GK_OFFLINE, GK_REFUSED } gk_state;

// a script beside build_host.sh (the AppImage's tools), else host/ of the checkout (builder/build_host.sh only hands over to it)
static int tool_script(const char *name, char *out, size_t n) {
    char hd[1250]; snprintf(hd, sizeof hd, "%s", g_hostbuild); char *sl = strrchr(hd, '/'); if (sl) *sl = 0;
    const char *fmt[] = {"%s/%s", "%s/../host/%s", "%s/host/%s"}, *base[] = {hd, g_exe_dir, g_root};
    for (int k = 0; k < 3; k++) { snprintf(out, n, fmt[k], base[k], name); if (is_file(out)) return 1; }
    out[0] = 0; return 0;
}
static void gk_load(void) {
    char p[1300]; snprintf(p, sizeof p, "%s/kits/index.tsv", g_root);
    FILE *f = fopen(p, "r"); free(gks); gks = NULL; ngks = 0; gk_when = 0;
    if (!f) return;
    char l[700]; int cap = 0;
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = 0;
        if (l[0] == '#') { long when; if (sscanf(l, "# kits\t1\t%*[0-9]\t%ld", &when) == 1) gk_when = when; continue; }
        char *c[9]; int n = 0; for (char *q = l; q && n < 9; ) { c[n++] = q; q = strchr(q, '\t'); if (q) *q++ = 0; }
        if (n < 8 || strlen(c[0]) != 16) continue;
        if (ngks == cap) { gkit_t *m = realloc(gks, (size_t)(cap = cap ? cap * 2 : 1024) * sizeof *gks); if (!m) break; gks = m; }
        gkit_t *k = &gks[ngks++]; memset(k, 0, sizeof *k);
        snprintf(k->tid, sizeof k->tid, "%s", c[0]); snprintf(k->ver, sizeof k->ver, "%s", c[1]); k->size = atoi(c[2]); k->ok = !strcmp(c[3], "ok");
        snprintf(k->any, sizeof k->any, "%s", c[4]); snprintf(k->here, sizeof k->here, "%s", c[5]); snprintf(k->vers, sizeof k->vers, "%s", c[6]);
    }
    fclose(f);
}
static const gkit_t *gk_of(const char *tid) { for (int i = 0; i < ngks; i++) if (!strcasecmp(gks[i].tid, tid)) return &gks[i]; return NULL; }
static int gk_placed(const char *tid) { char p[1400]; snprintf(p, sizeof p, "%s/games/%s.pnk", g_repo, tid); return is_file(p); }   // its profile is a kit's
static int gk_good(const char *s) { return !strcmp(s, "verified") || !strcmp(s, "supported"); }
static int gk_risky(const char *tid) {   // a kit's game nobody played through yet, or that does badly on this console's chip: marked as a profile in bring-up is
    const gkit_t *k = gk_placed(tid) ? gk_of(tid) : NULL;
    return k && !gk_good(k->here[0] ? k->here : k->any);
}
static int gk_wanted(const det_t *d) { return !d->done && !d->from_nup && !det_any(d); }
// a game that is not supported here but may be with its kit: the list has it, or was not read yet
static int gk_waits(const det_t *d) {
    if (!gk_on || !gk_wanted(d) || !tools_ok()) return 0;
    const gkit_t *k = gk_of(d->tid);
    if (k) return !gk_placed(d->tid) && (gk_state != GK_OK || !k->ok);
    return !d->prof && !ngks && gk_state != GK_OK;
}
static int gk_looking(void) { if (gk_state == GK_RUN || !gk_seen) for (int i = 0; i < ndet; i++) if (gk_waits(&det[i])) return 1; return 0; }
// the games to ask for, and whether that is another question than the last one
static unsigned gk_hash(void) {
    unsigned h = 2166136261u ^ (unsigned)gk_on;
    for (int i = 0; i < ndet; i++) if (gk_wanted(&det[i])) for (const char *p = det[i].tid; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    return h ? h : 1;
}
static void gk_start(void) {
    char sc[1300]; gk_seen = gk_hash(); gk_next = 0;
    if (gk_pid > 0 || !tools_ok() || !is_file(g_python) || !tool_script("pn_kits.py", sc, sizeof sc)) return;
    int pfd[2]; if (pipe(pfd)) return;
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0); build_low_priority(); dup2(pfd[1], 1); close(pfd[0]); close(pfd[1]); build_env();
        static char *argv[MAXG + 6]; int a = 0; argv[a++] = g_python; argv[a++] = sc; argv[a++] = "sync"; if (!gk_on) argv[a++] = "--offline";
        for (int i = 0; i < ndet; i++) if (gk_on && gk_wanted(&det[i])) argv[a++] = det[i].tid;
        argv[a] = NULL; execv(g_python, argv); _exit(127);
    }
    close(pfd[1]);
    if (p < 0) { close(pfd[0]); return; }
    fcntl(pfd[0], F_SETFL, O_NONBLOCK); gk_pid = p; gk_fd = pfd[0]; gk_len = 0; gk_state = GK_RUN;
}
// a build reads the profiles: what runs stops (between two files, pn_kits.py holds the signal off while it swaps a folder) and starts over after it
static void gk_stop(void) {
    gk_seen = 0;
    if (gk_pid <= 0) return;
    if (kill(-gk_pid, SIGTERM)) kill(gk_pid, SIGTERM); int ws; while (waitpid(gk_pid, &ws, 0) < 0 && errno == EINTR) {}
    close(gk_fd); gk_fd = -1; gk_pid = 0; gk_state = GK_NONE;
}
static void gk_pump(void) {
    if (gk_pid <= 0) {   // at the start, and when the games folder has other games to ask for; not while a build reads the profiles
        if (g_noauto || bld.active || qactive) return;
        uint64_t now = sdl.GetTicks(); static uint64_t at; if (now < at) return; at = now + 700;
        if (gk_seen != gk_hash() || (gk_next && now >= gk_next)) gk_start();
        return;
    }
    for (;;) {
        ssize_t r = read(gk_fd, gk_buf + gk_len, sizeof gk_buf - 1 - gk_len);
        if (r > 0) { gk_len += (size_t)r; if (gk_len > sizeof gk_buf - 600) { memmove(gk_buf, gk_buf + gk_len - 300, 300); gk_len = 300; } continue; }
        if (r < 0 && (errno == EAGAIN || errno == EINTR)) {   // kits placed since the last look: their games show now, without waiting for the others
            static uint64_t at; uint64_t now = sdl.GetTicks(); int n = 0; gk_buf[gk_len] = 0;
            for (const char *q = gk_buf; (q = strstr(q, "kits: placed ")); q++) if (strchr(q, '\n')) n++;
            // the lines counted are only marked: cutting them away took the last line ("kits: done 1") with them when it had come in the same read, and the run looked unanswered
            if (n && now >= at) { at = now + 1000; for (char *q = gk_buf; (q = strstr(q, "kits: placed ")); q++) if (strchr(q, '\n')) q[6] = 'P'; gk_load(); detect_games(); }
            return;
        }
        break;
    }
    close(gk_fd); gk_fd = -1; int ws = 0; waitpid(gk_pid, &ws, 0); gk_pid = 0; gk_buf[gk_len] = 0;
    char w[20] = ""; int n = 0; const char *l = NULL; for (const char *q = gk_buf; (q = strstr(q, "kits: ")); q++) { char t[20]; int k; if (sscanf(q, "kits: %19s %d", t, &k) == 2 && (!strcmp(t, "done") || !strcmp(t, "offline") || !strcmp(t, "refused"))) { l = q; snprintf(w, sizeof w, "%s", t); n = k; } }
    gk_state = !l ? GK_REFUSED : !strcmp(w, "done") ? GK_OK : !strcmp(w, "offline") ? GK_OFFLINE : GK_REFUSED;
    if (gk_state == GK_OFFLINE && gk_on) gk_next = sdl.GetTicks() + 5 * 60000;   // no network now: again in five minutes
    fprintf(stderr, "nxb: kits: %s, %d changed\n", l ? w : "no answer", n);
    gk_load();
    if (n) { detect_games(); st_again = 1; if (gk_state == GK_OK) gk_seen = gk_hash(); }   // the games are supported now; and an installed one's profile may be another
}
