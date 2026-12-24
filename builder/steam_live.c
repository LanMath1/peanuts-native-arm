// The running Steam (included by steam.c): a shortcut added, removed or given its art while Steam is open, with no restart.
// Pocknix and ArmadaOS start Steam with its browser's debugging port open (127.0.0.1:8080; ~/.steam/steam/.cef-enable-remote-debugging)
// and add their own shortcuts through it (pocknix-tiles, Armada Store): JavaScript run in the page "SharedJSContext", where the client's
// own functions are (SteamClient.Apps.AddShortcut and the like). Steam then writes shortcuts.vdf itself, a tenth of a second later.
// One WebSocket for each change: slive_open, some slive_eval, close. Without the port the file is written, as before (steam.c).
// NXB_STEAM_PORT: another port, or 0 for none (tests: a copy of the app must not touch the real Steam)
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static int sock_all(int fd, void *p, size_t n, int out) {
    for (size_t i = 0; i < n;) {
        ssize_t r = out ? send(fd, (char *)p + i, n - i, MSG_NOSIGNAL) : recv(fd, (char *)p + i, n - i, 0);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return 0;
        i += (size_t)r;
    }
    return 1;
}
static void sock_wait(int fd, int ms) { struct timeval tv = {ms / 1000, ms % 1000 * 1000}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); }
static int slive_port(void) { const char *e = getenv("NXB_STEAM_PORT"); return e ? atoi(e) : 8080; }
static int slive_sock(void) {
    int port = slive_port(), fd; if (port <= 0 || port > 65535 || (fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0)) < 0) return -1;
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)port)}; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sock_wait(fd, 2000);
    if (connect(fd, (struct sockaddr *)&a, sizeof a)) { close(fd); return -1; }
    return fd;
}
// the answer's head, up to its empty line
static int slive_head(int fd, char *b, size_t n) {
    size_t k = 0;
    while (k + 1 < n && sock_all(fd, b + k, 1, 0)) { b[++k] = 0; if (k >= 4 && !memcmp(b + k - 4, "\r\n\r\n", 4)) return 1; }
    return 0;
}
// the page's address on the port ("/devtools/page/<id>"): the program there is Steam only when it has a "SharedJSContext"
static int slive_page(char *path, size_t n) {
    int fd = slive_sock(); if (fd < 0) return 0;
    char q[200], h[2048]; snprintf(q, sizeof q, "GET /json/list HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nConnection: close\r\n\r\n", slive_port());
    int ok = 0; const char *cl;
    if (sock_all(fd, q, strlen(q), 1) && slive_head(fd, h, sizeof h) && strstr(h, " 200 ") && (cl = strcasestr(h, "\ncontent-length:"))) {
        long len = atol(cl + 16); char *b = len > 0 && len < 4000000 ? malloc((size_t)len + 1) : NULL;
        if (b && sock_all(fd, b, (size_t)len, 0)) {
            b[len] = 0;   // the page's "webSocketDebuggerUrl" comes after its title
            char *t = strstr(b, "\"title\": \"SharedJSContext\""), *u = t ? strstr(t, "\"webSocketDebuggerUrl\": \"ws://") : NULL, *nx = t ? strstr(t + 1, "\"title\": ") : NULL;
            if (nx && u > nx) u = NULL;
            char *s = u ? strchr(u + 30, '/') : NULL, *e = s ? strchr(s, '"') : NULL;
            if (e && (size_t)(e - s) < n && !memcmp(s, "/devtools/page/", 15)) { snprintf(path, n, "%.*s", (int)(e - s), s); ok = 1; }
        }
        free(b);
    }
    close(fd); return ok;
}
static int slive_send(int fd, const char *d, size_t n) {   // one text message, masked as a client's must be
    unsigned char h[14] = {0x81}; size_t k = 2;
    if (n < 126) h[1] = 0x80 | (unsigned char)n;
    else if (n < 65536) { h[1] = 0x80 | 126; h[2] = (unsigned char)(n >> 8); h[3] = (unsigned char)n; k = 4; }
    else { h[1] = 0x80 | 127; for (int i = 0; i < 8; i++) h[2 + i] = (unsigned char)((uint64_t)n >> (56 - 8 * i)); k = 10; }
    unsigned char m[4] = {0x5a, 0x13, 0xc7, 0x2e}; memcpy(h + k, m, 4); k += 4;
    unsigned char *b = malloc(n ? n : 1); if (!b) return 0;
    for (size_t i = 0; i < n; i++) b[i] = (unsigned char)d[i] ^ m[i & 3];
    int ok = sock_all(fd, h, k, 1) && sock_all(fd, b, n, 1);
    free(b); return ok;
}
static char *slive_recv(int fd) {   // the next message, NULL when the connection went (or nothing came in time)
    char *b = NULL; size_t n = 0;
    for (;;) {
        unsigned char h[2], x[8]; if (!sock_all(fd, h, 2, 0)) break;
        uint64_t len = h[1] & 127; int op = h[0] & 15;
        if (len == 126) { if (!sock_all(fd, x, 2, 0)) break; len = (uint64_t)x[0] << 8 | x[1]; }
        else if (len == 127) { if (!sock_all(fd, x, 8, 0)) break; len = 0; for (int i = 0; i < 8; i++) len = len << 8 | x[i]; }
        if (op == 8 || (h[1] & 128) || len > 16000000 || n + len > 16000000) break;
        char *g = realloc(b, n + (size_t)len + 1); if (!g) break;
        b = g; if (len && !sock_all(fd, b + n, (size_t)len, 0)) break;
        if (op == 9 || op == 10) continue;   // a ping: not part of the message
        n += (size_t)len; b[n] = 0;
        if (h[0] & 128) return b;
    }
    free(b); return NULL;
}
static void js_put(buf_t *b, const char *s) {   // s inside a JSON (and JavaScript) string
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s; char e[8];
        if (c == '"' || c == '\\') { e[0] = '\\'; e[1] = (char)c; bput(b, e, 2); } else if (c < 32) { snprintf(e, sizeof e, "\\u%04x", c); bput(b, e, 6); } else bput(b, s, 1);
    }
}
static void js_arg(buf_t *b, const char *s) { bput(b, "\"", 1); js_put(b, s); bput(b, "\"", 1); }
// runs js, a promise of a string; 1 with the string in out
static int slive_eval(int fd, const char *js, char *out, size_t n, int ms) {
    out[0] = 0; buf_t b = {0};
    static const char Q[] = "{\"id\":1,\"method\":\"Runtime.evaluate\",\"params\":{\"awaitPromise\":true,\"returnByValue\":true,\"expression\":\"";
    bput(&b, Q, sizeof Q - 1); js_put(&b, js); bput(&b, "\"}}", 3);
    sock_wait(fd, ms); int ok = slive_send(fd, (char *)b.p, b.n); free(b.p);
    char *r = NULL; for (int i = 0; ok && i < 50; i++) { free(r); r = slive_recv(fd); if (!r || !strncmp(r, "{\"id\":1,", 8)) break; }
    char *v = r ? strstr(r, "\"type\":\"string\",\"value\":\"") : NULL;
    if (v && !strstr(r, "\"exceptionDetails\"")) { v += 25; size_t k = 0; while (*v && *v != '"' && k + 1 < n) out[k++] = *v++; out[k] = 0; }
    else if (ok) fprintf(stderr, "nxb: steam: %.300s\n", r ? r : "no answer");
    free(r); return out[0] != 0;
}
static int steam_open(void) {   // whether Steam runs now, as this user
    DIR *d = opendir("/proc"); if (!d) return 0;
    struct dirent *e; int on = 0;
    while (!on && (e = readdir(d))) {
        if (!isdigit((unsigned char)e->d_name[0])) continue;
        char p[300], c[32] = ""; struct stat st; snprintf(p, sizeof p, "/proc/%s/comm", e->d_name);
        FILE *f = fopen(p, "r"); if (!f) continue;
        if (fgets(c, sizeof c, f) && !strcmp(c, "steam\n") && !fstat(fileno(f), &st) && st.st_uid == getuid()) on = 1;
        fclose(f);
    }
    closedir(d); return on;
}
// the connection, when this Steam can take a change: its functions are there, cfg is its user's folder, and it has read its own shortcuts
// (saved: how many the file has; one added before that would be added again). -1: the file it is
static int slive_open(const char *cfg, int saved) {
    char path[300], h[2048], js[1200], r[100], id[32]; int fd;
    const char *u = strstr(cfg, "/userdata/"); if (!u || sscanf(u, "/userdata/%31[0-9]/", id) != 1) return -1;
    static time_t bad; if (bad && time(NULL) - bad < 20) return -1;   // it was not a moment ago: not asked again for each game
    if (!slive_page(path, sizeof path) || (fd = slive_sock()) < 0) return -1;
    snprintf(h, sizeof h, "GET %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: cGVhbnV0cy1uYXRpdmUxNg==\r\nSec-WebSocket-Version: 13\r\n\r\n", path, slive_port());
    if (sock_all(fd, h, strlen(h), 1) && slive_head(fd, h, sizeof h) && strstr(h, " 101 ")) {
        snprintf(js, sizeof js,
            "(async()=>{for(let i=0;i<15;i++){const A=typeof SteamClient!=='undefined'&&SteamClient.Apps,u=typeof App!=='undefined'&&App.m_CurrentUser;"
            "if(A&&A.AddShortcut&&A.RemoveShortcut&&typeof appStore!=='undefined'&&u&&u.strSteamID&&"
            "[...appStore.m_mapApps.values()].filter(o=>o.app_type==1073741824).length>=%d)return 'user '+(BigInt(u.strSteamID)-76561197960265728n);"
            "await new Promise(r=>setTimeout(r,200))}return 'busy'})()", saved);
        if (slive_eval(fd, js, r, sizeof r, 6000) && !strncmp(r, "user ", 5) && !strcmp(r + 5, id)) return fd;
        fprintf(stderr, "nxb: steam: open but not ready (%s)\n", r[0] ? r : "-");
    }
    bad = time(NULL);
    close(fd); return -1;
}
// adds a shortcut (or finds the one with the id had, 0 none): its id, 0 when Steam refused
static uint32_t slive_add(int fd, const char *name, const char *exe, const char *dir, const char *opts, const char *icon, uint32_t had, int *added) {
    static const char F[] = "(async(n,e,d,o,i,had)=>{const A=SteamClient.Apps,has=x=>appStore.m_mapApps.has(x);if(had&&has(had))return 'had '+had;"
        "const id=Number(await A.AddShortcut(n,e,d,o))>>>0;if(!id)return 'none';"
        "A.SetShortcutName(id,n);A.SetShortcutExe(id,'\"'+e+'\"');A.SetShortcutStartDir(id,'\"'+d+'\"');A.SetShortcutLaunchOptions(id,o);if(i&&A.SetShortcutIcon)A.SetShortcutIcon(id,i);"
        "for(let k=0;k<40&&!has(id);k++)await new Promise(r=>setTimeout(r,50));return 'new '+id})(";
    buf_t b = {0}; char r[100], t[40]; const char *a[] = {name, exe, dir, opts, icon ? icon : ""};
    bput(&b, F, sizeof F - 1); for (int i = 0; i < 5; i++) { js_arg(&b, a[i]); bput(&b, ",", 1); }
    snprintf(t, sizeof t, "%u)", had); bput(&b, t, strlen(t) + 1);
    int ok = slive_eval(fd, (char *)b.p, r, sizeof r, 15000); free(b.p);
    unsigned id = 0; if (!ok || sscanf(r + 4, "%u", &id) != 1) return 0;
    *added = r[0] == 'n'; return id;
}
// one image: 0 the capsule, 1 the hero, 3 the header (Steam writes it to its grid folder itself)
static int slive_art(int fd, uint32_t id, int kind, const char *png) {
    static const char B[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t n; unsigned char *p = read_all(png, &n); if (!p) return 0;
    buf_t b = {0}; char t[120], r[60]; snprintf(t, sizeof t, "(async()=>{await SteamClient.Apps.SetCustomArtworkForApp(%u,'", id); bput(&b, t, strlen(t));
    for (size_t i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)p[i] << 16 | (i + 1 < n ? (uint32_t)p[i + 1] << 8 : 0) | (i + 2 < n ? p[i + 2] : 0);
        char q[4] = {B[v >> 18], B[v >> 12 & 63], i + 1 < n ? B[v >> 6 & 63] : '=', i + 2 < n ? B[v & 63] : '='}; bput(&b, q, 4);
    }
    free(p); snprintf(t, sizeof t, "','png',%d);return 'ok'})()", kind); bput(&b, t, strlen(t) + 1);
    int ok = slive_eval(fd, (char *)b.p, r, sizeof r, 15000); free(b.p); return ok;
}
static int slive_remove(int fd, const uint32_t *id, int n) {
    buf_t b = {0}; char t[40], r[60];
    static const char F[] = "(async(l)=>{const A=SteamClient.Apps,has=x=>appStore.m_mapApps.has(x);l=l.filter(has);"
        "for(const x of l){for(const k of [0,1,2,3])try{await A.ClearCustomArtworkForApp(x,k)}catch(e){}A.RemoveShortcut(x)}"
        "for(let k=0;k<60&&l.some(has);k++)await new Promise(r=>setTimeout(r,50));return 'gone '+l.length})([";
    bput(&b, F, sizeof F - 1); for (int i = 0; i < n; i++) { snprintf(t, sizeof t, "%u,", id[i]); bput(&b, t, strlen(t)); } bput(&b, "])", 3);
    int ok = slive_eval(fd, (char *)b.p, r, sizeof r, 20000); free(b.p); return ok;
}
