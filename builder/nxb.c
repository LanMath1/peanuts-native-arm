// NXB, the Peanuts Native builder: a controller-first front end that turns .nsp/.xci/.nsz/.xcz files into a
// .nup + pack (peanuts_build.py, the same pipeline the repo's one-command tool runs) and launches the result.
// SDL2 and SDL2_ttf are loaded with dlopen: no SDL headers are needed on the device.
//
// Tabs: Play (the built games), Build (base, updates/DLC, keys, start), Settings (the defaults) and Log (the
// last build). The picker is modal over the tabs. Everything is driven by a gamepad (D-pad / left stick, A, B,
// L/R shoulders) and by the keyboard for testing.
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define NXB_VERSION "0.1.2"

// ------------------------------------------------------------------ SDL2 (dlopen, minimal)
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Surface SDL_Surface;
typedef struct _TTF_Font TTF_Font;
typedef struct SDL_GameController SDL_GameController;
typedef struct { uint8_t r, g, b, a; } SDL_Color;
typedef struct { int x, y, w, h; } SDL_Rect;
typedef union {
    uint32_t type;
    struct { uint32_t type, timestamp, windowID; uint8_t state, repeat, p2, p3; int32_t scancode, sym, mod; uint32_t unused; } key;
    struct { uint32_t type, timestamp, windowID; uint8_t event, p1, p2, p3; int32_t data1, data2; } win;
    struct { uint32_t type, timestamp; int32_t which; } cdev;
    uint8_t _pad[56];
} SDL_Event;

#define SDL_INIT_VIDEO 0x20u
#define SDL_INIT_GAMECONTROLLER 0x2000u
#define SDL_INIT_EVENTS 0x4000u
#define SDL_WINDOW_FULLSCREEN 0x1u
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001u
#define SDL_WINDOW_SHOWN 0x4u
#define SDL_RENDERER_SOFTWARE 0x1u
#define SDL_RENDERER_ACCELERATED 0x2u
#define SDL_RENDERER_PRESENTVSYNC 0x4u
#define SDL_QUIT 0x100u
#define SDL_WINDOWEVENT 0x200u
#define SDL_WINDOWEVENT_FOCUS_GAINED 3
#define SDL_WINDOWEVENT_FOCUS_LOST 4
#define SDL_WINDOWEVENT_CLOSE 14
#define SDL_WINDOWEVENT_HIDDEN 17
#define SDL_WINDOWEVENT_SHOWN 18
#define SDL_CONTROLLERDEVICEADDED 0x653u
#define SDL_CONTROLLERDEVICEREMOVED 0x654u
#define SDL_KEYDOWN 0x300u
#define SDL_KEYUP 0x301u
#define SDL_CONTROLLER_BUTTON_A 0
#define SDL_CONTROLLER_BUTTON_B 1
#define SDL_CONTROLLER_BUTTON_X 2
#define SDL_CONTROLLER_BUTTON_Y 3
#define SDL_CONTROLLER_BUTTON_BACK 4
#define SDL_CONTROLLER_BUTTON_START 6
#define SDL_CONTROLLER_BUTTON_LEFTSHOULDER 9
#define SDL_CONTROLLER_BUTTON_RIGHTSHOULDER 10
#define SDL_CONTROLLER_BUTTON_DPAD_UP 11
#define SDL_CONTROLLER_BUTTON_DPAD_DOWN 12
#define SDL_CONTROLLER_BUTTON_DPAD_LEFT 13
#define SDL_CONTROLLER_BUTTON_DPAD_RIGHT 14
#define SDLK_UP 0x40000052u
#define SDLK_DOWN 0x40000051u
#define SDLK_LEFT 0x40000050u
#define SDLK_RIGHT 0x4000004Fu
#define SDLK_RETURN 13u
#define SDLK_ESCAPE 27u
#define SDLK_BACKSPACE 8u
#define SDLK_TAB 9u
#define SDLK_SPACE 32u

static struct {
    void *lib, *ttflib;
    int (*Init)(uint32_t); void (*Quit)(void); const char *(*GetError)(void);
    SDL_Window *(*CreateWindow)(const char *, int, int, int, int, uint32_t); void (*DestroyWindow)(SDL_Window *);
    void (*RaiseWindow)(SDL_Window *); int (*SetWindowInputFocus)(SDL_Window *);
    void (*HideWindow)(SDL_Window *); void (*ShowWindow)(SDL_Window *);
    SDL_Renderer *(*CreateRenderer)(SDL_Window *, int, uint32_t); void (*DestroyRenderer)(SDL_Renderer *);
    int (*SetRenderDrawColor)(SDL_Renderer *, uint8_t, uint8_t, uint8_t, uint8_t);
    int (*RenderClear)(SDL_Renderer *); int (*RenderFillRect)(SDL_Renderer *, const SDL_Rect *);
    int (*RenderDrawRect)(SDL_Renderer *, const SDL_Rect *); int (*RenderDrawLine)(SDL_Renderer *, int, int, int, int);
    int (*RenderCopy)(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *);
    void (*RenderPresent)(SDL_Renderer *); int (*RenderSetLogicalSize)(SDL_Renderer *, int, int);
    int (*GetRendererOutputSize)(SDL_Renderer *, int *, int *);
    int (*PollEvent)(SDL_Event *); void (*Delay)(uint32_t); uint32_t (*GetTicks)(void);
    SDL_Window *(*GetKeyboardFocus)(void); int (*GetWindowWMInfo)(SDL_Window *, void *);
    const char *(*GetCurrentVideoDriver)(void);
    int (*NumJoysticks)(void); int (*IsGameController)(int); SDL_GameController *(*GameControllerOpen)(int);
    void (*GameControllerClose)(SDL_GameController *); int (*GameControllerGetButton)(SDL_GameController *, int);
    int16_t (*GameControllerGetAxis)(SDL_GameController *, int); const char *(*GameControllerName)(SDL_GameController *);
    SDL_Texture *(*CreateTextureFromSurface)(SDL_Renderer *, SDL_Surface *); void (*FreeSurface)(SDL_Surface *);
    void (*DestroyTexture)(SDL_Texture *); int (*QueryTexture)(SDL_Texture *, uint32_t *, int *, int *, int *);
    int (*RenderReadPixels)(SDL_Renderer *, const SDL_Rect *, uint32_t, void *, int);
    int (*GameControllerGetAttached)(SDL_GameController *);
    int (*TTF_Init)(void); void (*TTF_Quit)(void); TTF_Font *(*TTF_OpenFont)(const char *, int);
    void (*TTF_CloseFont)(TTF_Font *); SDL_Surface *(*TTF_RenderUTF8_Blended)(TTF_Font *, const char *, SDL_Color);
    int (*TTF_SizeUTF8)(TTF_Font *, const char *, int *, int *);
} sdl;

static int sdl_load(void) {
    sdl.lib = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
    if (!sdl.lib) sdl.lib = dlopen("libSDL2-2.0.so", RTLD_NOW | RTLD_GLOBAL);
    if (!sdl.lib) { fprintf(stderr, "no libSDL2: %s\n", dlerror()); return 0; }
#define L(n) do { *(void **)(&sdl.n) = dlsym(sdl.lib, "SDL_" #n); if (!sdl.n) { fprintf(stderr, "SDL_" #n " missing\n"); return 0; } } while (0)
    L(Init); L(Quit); L(GetError); L(CreateWindow); L(DestroyWindow); L(RaiseWindow); L(SetWindowInputFocus); L(CreateRenderer); L(DestroyRenderer);
    *(void **)(&sdl.HideWindow) = dlsym(sdl.lib, "SDL_HideWindow");
    *(void **)(&sdl.ShowWindow) = dlsym(sdl.lib, "SDL_ShowWindow");
    L(SetRenderDrawColor); L(RenderClear); L(RenderFillRect); L(RenderDrawRect); L(RenderDrawLine); L(RenderCopy);
    L(RenderPresent); L(RenderSetLogicalSize); L(GetRendererOutputSize); L(PollEvent); L(Delay); L(GetTicks);
    L(GetKeyboardFocus); L(GetWindowWMInfo);
    L(GetCurrentVideoDriver);
    L(NumJoysticks); L(IsGameController); L(GameControllerOpen); L(GameControllerClose); L(GameControllerGetButton);
    L(GameControllerGetAxis); L(GameControllerName); L(CreateTextureFromSurface); L(FreeSurface); L(DestroyTexture);
    L(QueryTexture); L(RenderReadPixels);
    *(void **)(&sdl.GameControllerGetAttached) = dlsym(sdl.lib, "SDL_GameControllerGetAttached");
#undef L
    sdl.ttflib = dlopen("libSDL2_ttf-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
    if (!sdl.ttflib) sdl.ttflib = dlopen("libSDL2_ttf-2.0.so", RTLD_NOW | RTLD_GLOBAL);
    if (!sdl.ttflib) { fprintf(stderr, "no libSDL2_ttf: %s\n", dlerror()); return 0; }
#define L(n) do { *(void **)(&sdl.n) = dlsym(sdl.ttflib, #n); if (!sdl.n) { fprintf(stderr, #n " missing\n"); return 0; } } while (0)
    L(TTF_Init); L(TTF_Quit); L(TTF_OpenFont); L(TTF_CloseFont); L(TTF_RenderUTF8_Blended); L(TTF_SizeUTF8);
#undef L
    return 1;
}

// ------------------------------------------------------------------ X11 focus
// gamescope moves the focus to the Steam UI for a moment when its overlay opens. SDL misses the FocusIn that
// follows (the X focus ends up on our window without a focus event), and then it drops every key event: the
// app looks frozen. Handing the focus to None and back makes X deliver the FocusIn that resyncs SDL.
typedef struct { uint8_t major, minor, patch; } sdl_version_t;
typedef struct { sdl_version_t version; int subsystem; void *display; unsigned long window; } wminfo_t;

static void *xdpy; static unsigned long xwin;
static int (*pXSetInputFocus)(void *, unsigned long, int, unsigned long);
static int (*pXSync)(void *, int);

static void x11_init(SDL_Window *w) {
    wminfo_t info;
    memset(&info, 0, sizeof info);
    info.version.major = 2; info.version.minor = 0; info.version.patch = 0;
    if (!sdl.GetWindowWMInfo || sdl.GetWindowWMInfo(w, &info) != 1) return;
    if (info.subsystem != 2 /* SDL_SYSWM_X11 */ || !info.display || !info.window) return;
    xdpy = info.display; xwin = info.window;
    void *lib = dlopen("libX11.so.6", RTLD_NOW);
    if (!lib) lib = dlopen("libX11.so", RTLD_NOW);
    if (lib) {
        *(void **)(&pXSetInputFocus) = dlsym(lib, "XSetInputFocus");
        *(void **)(&pXSync) = dlsym(lib, "XSync");
    }
    fprintf(stderr, "nxb: X11 window 0x%lx\n", xwin);
}
static void x11_refocus(void) {
    if (!xdpy || !xwin || !pXSetInputFocus || !pXSync) return;
    pXSetInputFocus(xdpy, 0 /* None */, 2 /* RevertToParent */, 0 /* CurrentTime */);
    pXSync(xdpy, 0);
    pXSetInputFocus(xdpy, xwin, 2, 0);
    pXSync(xdpy, 0);
    fprintf(stderr, "nxb: focus resynced\n");
}

// ------------------------------------------------------------------ paths and settings
// Every path comes from one root: the workspace on the device, or the folder the AppImage extracts itself to.
static int is_file(const char *p);
static int is_dir(const char *p);
static char g_app[1024]  = "/var/home/armada/Workspace/peanuts-builder";
static char g_repo[1024] = "/var/home/armada/Workspace/peanuts-native";
static char g_port[1024] = "/var/home/armada/Workspace/peanuts-port";
static char g_python[1200], g_builder[1200], g_host[1200], g_hostbuild[1200], g_config[1100], g_default_builds[1100];
static char g_keys[1024] = "/var/home/armada/ROMS/UPDATES/KEYS/prod.keys";
static char g_src[1024]  = "/var/home/armada/ROMS";

static void paths_init(void) {
    const char *root = getenv("PEANUTS_ROOT");
    if (root && *root) {
        snprintf(g_repo, sizeof g_repo, "%s/peanuts-native", root);
        snprintf(g_port, sizeof g_port, "%s/peanuts-port", root);
        snprintf(g_app, sizeof g_app, "%s", root);
        char k[1200]; snprintf(k, sizeof k, "%s/prod.keys", root);
        if (is_file(k)) snprintf(g_keys, sizeof g_keys, "%s", k);
        char s[1200]; snprintf(s, sizeof s, "%s/ROMS", root);
        if (is_dir(s)) snprintf(g_src, sizeof g_src, "%s", s);
    }
    snprintf(g_python, sizeof g_python, "%s/env/bin/python", g_port);
    snprintf(g_builder, sizeof g_builder, "%s/peanuts/scripts/peanuts_build.py", g_repo);
    snprintf(g_host, sizeof g_host, "%s/nxhost", g_port);
    snprintf(g_hostbuild, sizeof g_hostbuild, "%s/build_host.sh", g_app);
    snprintf(g_config, sizeof g_config, "%s/nxb.ini", g_app);
    snprintf(g_default_builds, sizeof g_default_builds, "%s/builds", g_app);
}

// "<root>" + "<suffix>" in a rotating buffer (a few per statement are safe)
static const char *pjoin(const char *root, const char *suffix) {
    static char buf[4][1500];
    static int i;
    char *p = buf[i++ & 3];
    snprintf(p, sizeof buf[0], "%s%s", root, suffix);
    return p;
}

// The build tools (repo + toolchain) installed under PEANUTS_ROOT, or missing (the app installs them).
static int tools_ok(void) { return is_file(g_python) && is_dir(g_repo); }

static char keys_path[1024];                    // the default (Settings) and the build's own below
static char build_keys[1024];                   // the keys of the next build
static char builds_dir[1024];
static char games_dir[1024];                    // the folder of the dumps (Games Folder)
static char addons_dir[1024];                   // updates/DLC folder ("" = the same as games_dir)
static char host_path[1024];
static char base_file[1024];
static char upd_sel[16][1024]; static int upd_n;
static char msg[256]; static uint64_t msg_until;
static char font_file[512];

static const char *WINDOWS[] = {"960x540", "1280x720", "1600x900", "1920x1080"};
#define NWINDOWS ((int)(sizeof WINDOWS / sizeof *WINDOWS))
static int def_window = 3, def_fullscreen = 1, def_volume = 80, def_hud = 1;

static const char *font_paths[] = {
    "/usr/share/fonts/adwaita-sans-fonts/AdwaitaSans-Regular.ttf",
    "/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
};

// ------------------------------------------------------------------ drawing
static SDL_Window *win; static SDL_Renderer *ren;
static int DW = 1920, DH = 1080;
static TTF_Font *fonts[5];
static const int font_sizes[5] = {50, 34, 30, 20, 16};
static const int F_TITLE = 0, F_BIG = 1, F_ROW = 2, F_SMALL = 3, F_TINY = 4;
static const SDL_Color C_BG = {13, 15, 19, 255}, C_PANEL = {22, 26, 33, 250}, C_HEAD = {28, 34, 48, 255},
    C_SEL = {43, 58, 85, 255}, C_TEXT = {230, 236, 242, 255}, C_DIM = {152, 160, 174, 255},
    C_ACCENT = {90, 160, 255, 255}, C_BAD = {224, 90, 90, 255}, C_GOOD = {76, 195, 138, 255},
    C_LINE = {60, 68, 84, 255};

typedef struct { char key[320]; SDL_Texture *t; int w, h; } tex_t;
static tex_t cache[768]; static int ncache;
static void cache_clear(void) {
    for (int i = 0; i < ncache; i++) if (cache[i].t) sdl.DestroyTexture(cache[i].t);
    ncache = 0;
}
static SDL_Texture *tex_for(int fi, const char *s, SDL_Color c) {
    if (!fonts[fi]) return NULL;
    char k[320]; snprintf(k, sizeof k, "%d:%02x%02x%02x:%s", fi, c.r, c.g, c.b, s);
    for (int i = 0; i < ncache; i++) if (!strcmp(cache[i].key, k)) return cache[i].t;
    if (ncache == (int)(sizeof cache / sizeof *cache)) cache_clear();
    SDL_Surface *surf = sdl.TTF_RenderUTF8_Blended(fonts[fi], s, c);
    if (!surf) return NULL;
    SDL_Texture *t = sdl.CreateTextureFromSurface(ren, surf);
    int w = 0, h = 0; sdl.QueryTexture(t, NULL, NULL, &w, &h);
    sdl.FreeSurface(surf);
    if (!t) return NULL;
    snprintf(cache[ncache].key, sizeof cache[ncache].key, "%s", k);
    cache[ncache].t = t; cache[ncache].w = w; cache[ncache].h = h;
    return cache[ncache++].t;
}
static int text_w(int fi, const char *s) {
    if (!fonts[fi]) return 0;
    int w = 0, h = 0; sdl.TTF_SizeUTF8(fonts[fi], s, &w, &h);
    return w;
}
static void fill(int x, int y, int w, int h, SDL_Color c) {
    SDL_Rect r = {x, y, w, h};
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    sdl.RenderFillRect(ren, &r);
}
static void frame(int x, int y, int w, int h, SDL_Color c) {
    SDL_Rect r = {x, y, w, h};
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    sdl.RenderDrawRect(ren, &r);
}
static int text(int x, int y, int fi, const char *s, SDL_Color c, int maxw) {
    if (!fonts[fi] || !s || !*s) return 0;
    char tmp[768];
    int w = text_w(fi, s);
    if (maxw > 0 && w > maxw) {
        size_t n = strlen(s);
        for (;;) {
            if (n == 0) { tmp[0] = 0; break; }
            snprintf(tmp, sizeof tmp, "%.*s", (int)n, s);
            if (text_w(fi, tmp) <= maxw) break;
            n--;
        }
        s = tmp;
        w = text_w(fi, s);
    }
    SDL_Texture *t = tex_for(fi, s, c);
    if (t) {
        int tw = 0, th = 0; sdl.QueryTexture(t, NULL, NULL, &tw, &th);
        SDL_Rect dst = {x, y, tw, th};
        sdl.RenderCopy(ren, t, NULL, &dst);
    }
    return w;
}
static int text_center(int cx, int y, int fi, const char *s, SDL_Color c) { int w = text_w(fi, s); return text(cx - w / 2, y, fi, s, c, 0); }
static void text_right(int right, int y, int fi, const char *s, SDL_Color c) { int w = text_w(fi, s); text(right - w, y, fi, s, c, 0); }

// ------------------------------------------------------------------ input
typedef struct { int up, down, left, right, a, b, x, y, lb, rb, start; } pads_t;
static pads_t cur, prev;
static uint64_t rep_up, rep_down, rep_left, rep_right;
static SDL_GameController *pad;
static uint32_t pad_retry;

static void pad_open(void) {
    if (pad) return;
    uint32_t now = sdl.GetTicks();
    if (now < pad_retry) return;
    pad_retry = now + 1000;
    int n = sdl.NumJoysticks();
    for (int i = 0; i < n; i++) {
        if (sdl.IsGameController(i)) {
            pad = sdl.GameControllerOpen(i);
            if (pad) { fprintf(stderr, "nxb: pad \"%s\"\n", sdl.GameControllerName(pad)); return; }
        }
    }
}
static int b(int which) { return pad ? sdl.GameControllerGetButton(pad, which) : 0; }
static int ax(int which) { return pad ? sdl.GameControllerGetAxis(pad, which) : 0; }
static int dir_edge(int now, int was, uint64_t *next);

static void poll_pad(void) {
    pad_open();
    prev = cur;
    memset(&cur, 0, sizeof cur);
    if (pad) {
        cur.up = b(SDL_CONTROLLER_BUTTON_DPAD_UP) || ax(1) < -12000;
        cur.down = b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ax(1) > 12000;
        cur.left = b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax(0) < -12000;
        cur.right = b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax(0) > 12000;
        cur.a = b(SDL_CONTROLLER_BUTTON_A);
        cur.b = b(SDL_CONTROLLER_BUTTON_B);
        cur.x = b(SDL_CONTROLLER_BUTTON_X);
        cur.y = b(SDL_CONTROLLER_BUTTON_Y);
        cur.lb = b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        cur.rb = b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        cur.start = b(SDL_CONTROLLER_BUTTON_START);
    }
}
static int dir_edge(int now, int was, uint64_t *next) {
    uint64_t t = sdl.GetTicks();
    if (now && !was) { *next = t + 380; return 1; }
    if (now && t >= *next) { *next = t + 95; return 1; }
    return 0;
}
static int edge_up(void) { return dir_edge(cur.up, prev.up, &rep_up); }
static int edge_down(void) { return dir_edge(cur.down, prev.down, &rep_down); }
static int edge_left(void) { return dir_edge(cur.left, prev.left, &rep_left); }
static int edge_right(void) { return dir_edge(cur.right, prev.right, &rep_right); }
static int press_a(void) { return cur.a && !prev.a; }
static int press_b(void) { return cur.b && !prev.b; }
static int press_x(void) { return cur.x && !prev.x; }
static int press_y(void) { return cur.y && !prev.y; }
static int press_lb(void) { return cur.lb && !prev.lb; }
static int press_rb(void) { return cur.rb && !prev.rb; }
static int press_start(void) { return cur.start && !prev.start; }

static int k_up, k_down, k_left, k_right, k_a, k_b, k_start, k_rb;
static void keys_merge(pads_t *p) {
    p->up |= k_up; p->down |= k_down; p->left |= k_left; p->right |= k_right;
    p->a |= k_a; p->b |= k_b; p->start |= k_start; p->rb |= k_rb;
}

// ------------------------------------------------------------------ library
// A game lives in its own folder under the builds folder:
//   <builds>/<Game Name>/<Game Name>.nup              the game data
//   <builds>/<Game Name>/<titleID>-work/android-pack  the patched code the host loads
//   <builds>/<Game Name>/save/                        the save and settings.ini
//   <builds>/<Game Name>/run.sh                       standalone launcher (a shortcut to it works on its own)
// The older flat layout (the .nup straight in the folder) is still read, so nothing built before has to move.
#define MAXG 96
typedef struct {
    char name[200];
    char dir[700];      // the folder that owns the game ("" on the old flat entries)
    char nup[760];
    char pack[780];
    char save[780];
    char tid[40];
    int playable;
    int bringup;        // the profile in dm/games/<tid> still says "In bring-up" (the port does not support it fully)
} game_t;
static game_t games[MAXG]; static int ngames;

static int is_dir(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISDIR(st.st_mode); }
static int is_file(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISREG(st.st_mode); }
static int game_ext(const char *n) {
    const char *e = strrchr(n, '.');
    return e && (!strcasecmp(e, ".nsp") || !strcasecmp(e, ".xci") || !strcasecmp(e, ".nsz") || !strcasecmp(e, ".xcz"));
}
static int keys_ext(const char *n) { const char *e = strrchr(n, '.'); return e && !strcasecmp(e, ".keys"); }
static int cmp_game(const void *a, const void *b) { return strcasecmp(((const game_t *)a)->name, ((const game_t *)b)->name); }

// the 16-hex-digit bracket of a dump name is the title id: 0100000000010000 (base), ...0800 (update), ...1xxx (DLC)
static int tid_of(const char *s, char out[17]) {
    const char *p = s;
    while ((p = strchr(p, '['))) {
        const char *q = strchr(p, ']');
        if (q && q - p - 1 == 16) {
            int hex = 1;
            for (const char *r = p + 1; r < q; r++) if (!isxdigit((unsigned char)*r)) { hex = 0; break; }
            if (hex) { memcpy(out, p + 1, 16); out[16] = 0; return 1; }
        }
        p++;
    }
    return 0;
}
static void mkdir_p(const char *path) {
    char tmp[1300]; snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    mkdir(tmp, 0755);
}

// The port's own profile says whether it supports the game yet ("In bring-up" on the first lines of game.tsv).
static int profile_bringup(const char *tid) {
    if (!tid || !tid[0]) return 0;
    char p[1400]; snprintf(p, sizeof p, "%s/dm/games/%s/game.tsv", g_repo, tid);
    FILE *f = fopen(p, "r");
    if (!f) return 0;
    char line[700]; int n = 0, hit = 0;
    while (fgets(line, sizeof line, f) && n++ < 4)
        if (strcasestr(line, "bring-up") || strcasestr(line, "bring up")) { hit = 1; break; }
    fclose(f);
    return hit;
}

// <dir>/<tid>-work/android-pack, or the first *-work/android-pack there (a dump built with another title id)
static void find_pack(const char *dir, const char *tid, char *out, size_t n) {
    snprintf(out, n, "%s/%s-work/android-pack", dir, tid);
    if (is_dir(out)) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strstr(e->d_name, "-work") || e->d_name[0] == '.') continue;
        char full[1400]; snprintf(full, sizeof full, "%s/%s/android-pack", dir, e->d_name);
        if (is_dir(full)) { snprintf(out, n, "%s", full); break; }
    }
    closedir(d);
}
static void add_game_folder(const char *dir) {
    if (ngames >= MAXG) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e; char best[760] = ""; time_t newest = 0;
    while ((e = readdir(d))) {
        size_t len = strlen(e->d_name);
        if (len < 5 || strcasecmp(e->d_name + len - 4, ".nup")) continue;
        char full[1400]; snprintf(full, sizeof full, "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(full, &st)) continue;
        if (st.st_mtime >= newest) { newest = st.st_mtime; snprintf(best, sizeof best, "%s", full); }
    }
    closedir(d);
    if (!best[0]) return;
    game_t *g = &games[ngames];
    memset(g, 0, sizeof *g);
    const char *b = strrchr(best, '/'); b = b ? b + 1 : best;
    size_t len = strlen(b);
    snprintf(g->name, sizeof g->name, "%.*s", (int)(len > 4 ? len - 4 : len), b);
    snprintf(g->nup, sizeof g->nup, "%s", best);
    snprintf(g->dir, sizeof g->dir, "%s", dir);
    if (!tid_of(b, g->tid)) { const char *sl = strrchr(dir, '/'); if (sl) tid_of(sl + 1, g->tid); }
    snprintf(g->save, sizeof g->save, "%s/save", dir);
    find_pack(dir, g->tid, g->pack, sizeof g->pack);
    g->playable = is_file(g->nup) && is_dir(g->pack);
    g->bringup = profile_bringup(g->tid);
    ngames++;
}
// the old layout: <dir>/<name>.nup beside <dir>/<tid>-work, saves in <builds>/<tid>
static void add_flat_nups(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && ngames < MAXG) {
        const char *n = e->d_name;
        size_t len = strlen(n);
        if (len < 5 || strcasecmp(n + len - 4, ".nup")) continue;
        char full[1400]; snprintf(full, sizeof full, "%s/%s", dir, n);
        if (!is_file(full)) continue;
        game_t *g = &games[ngames];
        memset(g, 0, sizeof *g);
        snprintf(g->name, sizeof g->name, "%.*s", (int)(len - 4), n);
        snprintf(g->nup, sizeof g->nup, "%s", full);
        tid_of(n, g->tid);
        snprintf(g->save, sizeof g->save, "%s/%s", builds_dir, g->tid);
        find_pack(dir, g->tid, g->pack, sizeof g->pack);
        g->playable = is_file(g->nup) && is_dir(g->pack);
        g->bringup = profile_bringup(g->tid);
        ngames++;
    }
    closedir(d);
}
static void scan_library(void) {
    ngames = 0;
    DIR *d = opendir(builds_dir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) && ngames < MAXG) {
            if (e->d_name[0] == '.') continue;   // hidden (and the .incoming build folder)
            char full[1400]; snprintf(full, sizeof full, "%s/%s", builds_dir, e->d_name);
            if (!is_dir(full)) continue;
            if (strstr(e->d_name, "-work")) continue;
            add_game_folder(full);
        }
        closedir(d);
    }
    add_flat_nups(builds_dir);
    { char pk[1200]; snprintf(pk, sizeof pk, "%s/pack", g_port); add_flat_nups(pk); }
    qsort(games, ngames, sizeof *games, cmp_game);
}

// ------------------------------------------------------------------ detection (Games Folder / Update-DLCs Folder)
// Every dump found under the two folders, classified by the type digit of its title id: 0 = game, 8 = update,
// 1..7 = DLC. A "game" is a type-0 dump; its add-ons are the files of the same application id (first 13 digits).
#define MAXROM 768
typedef struct { char path[1000]; char name[220]; char tid[17]; char app[14]; char type; } rom_t;
static rom_t roms[MAXROM]; static int nroms;

static void walk_roms(const char *dir, int depth) {
    if (depth > 4 || nroms >= MAXROM) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && nroms < MAXROM) {
        if (e->d_name[0] == '.') continue;   // incl. "." and ".." (and hidden folders)
        char full[1200]; snprintf(full, sizeof full, "%s/%s", dir, e->d_name);
        if (is_dir(full)) { walk_roms(full, depth + 1); continue; }
        if (!game_ext(e->d_name)) continue;
        char tid[17];
        if (!tid_of(e->d_name, tid)) continue;
        rom_t *r = &roms[nroms];
        snprintf(r->path, sizeof r->path, "%s", full);
        snprintf(r->tid, sizeof r->tid, "%s", tid);
        memcpy(r->app, tid, 13); r->app[13] = 0;
        r->type = tid[13];
        size_t len = strlen(e->d_name);
        snprintf(r->name, sizeof r->name, "%.*s", (int)(len > 4 ? len - 4 : len), e->d_name);
        nroms++;
    }
    closedir(d);
}

typedef struct {
    char path[1000];    // the base dump
    char name[220];
    char tid[17];
    char app[14];
    int nadd; char add[40][1000];   // updates and DLC of the same application
    int sel;            // marked for the "recompile all" queue
    int done;           // already built (a game folder with this title id exists)
    int need_host;      // built, but its folder has no nxhost yet (the game's own host binary)
} det_t;
static det_t det[MAXG]; static int ndet;
static int autohost_done;   // the automatic host build already ran in this pass
static void auto_host_queue(void);

static int cmp_det(const void *a, const void *b) { return strcasecmp(((const det_t *)a)->name, ((const det_t *)b)->name); }

static void detect_games(void) {
    static char sel_apps[MAXG][14];
    int nsel = 0;
    for (int i = 0; i < ndet && nsel < MAXG; i++)
        if (det[i].sel) snprintf(sel_apps[nsel++], sizeof sel_apps[0], "%s", det[i].app);
    nroms = 0; ndet = 0;
    if (games_dir[0]) walk_roms(games_dir, 0);
    if (addons_dir[0] && strcmp(addons_dir, games_dir)) walk_roms(addons_dir, 0);
    for (int i = 0; i < nroms && ndet < MAXG; i++) {
        if (roms[i].type != '0') continue;   // the games are the base titles
        int dup = 0;   // the same game in both folders: one entry
        for (int k = 0; k < ndet; k++) if (!strcmp(det[k].app, roms[i].app)) { dup = 1; break; }
        if (dup) continue;
        det_t *d = &det[ndet];
        memset(d, 0, sizeof *d);
        snprintf(d->path, sizeof d->path, "%s", roms[i].path);
        snprintf(d->name, sizeof d->name, "%s", roms[i].name);
        snprintf(d->tid, sizeof d->tid, "%s", roms[i].tid);
        snprintf(d->app, sizeof d->app, "%s", roms[i].app);
        for (int j = 0; j < nroms; j++) {
            if (j == i || strcmp(roms[j].app, d->app) || roms[j].type == '0') continue;
            if (d->nadd >= (int)(sizeof d->add / sizeof *d->add)) break;
            snprintf(d->add[d->nadd++], sizeof d->add[0], "%s", roms[j].path);
        }
        for (int j = 0; j < ngames; j++)   // already built?
            if (!strncmp(games[j].tid, d->app, 13) && games[j].playable) {
                d->done = 1;
                if (games[j].dir[0]) {
                    char own[1400]; snprintf(own, sizeof own, "%s/nxhost", games[j].dir);
                    if (!is_file(own)) d->need_host = 1;   // the folder needs its own host built
                }
                break;
            }
        for (int k = 0; k < nsel; k++) if (!strcmp(d->app, sel_apps[k])) { d->sel = 1; break; }
        ndet++;
    }
    qsort(det, ndet, sizeof *det, cmp_det);
}

// ------------------------------------------------------------------ config
static void load_config(void) {
    FILE *f = fopen(g_config, "r");
    if (!f) return;
    char line[1200];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *v = eq + 1; v[strcspn(v, "\r\n")] = 0;
        if (!strcmp(line, "keys")) snprintf(keys_path, sizeof keys_path, "%s", v);
        else if (!strcmp(line, "builds")) snprintf(builds_dir, sizeof builds_dir, "%s", v);
        else if (!strcmp(line, "games")) snprintf(games_dir, sizeof games_dir, "%s", v);
        else if (!strcmp(line, "addons")) snprintf(addons_dir, sizeof addons_dir, "%s", v);
        else if (!strcmp(line, "host")) snprintf(host_path, sizeof host_path, "%s", v);
        else if (!strcmp(line, "window")) { for (int i = 0; i < NWINDOWS; i++) if (!strcmp(v, WINDOWS[i])) def_window = i; }
        else if (!strcmp(line, "fullscreen")) def_fullscreen = atoi(v) != 0;
        else if (!strcmp(line, "volume")) { def_volume = atoi(v); if (def_volume < 0) def_volume = 0; if (def_volume > 100) def_volume = 100; }
        else if (!strcmp(line, "hud")) def_hud = atoi(v) != 0;
    }
    fclose(f);
    snprintf(build_keys, sizeof build_keys, "%s", keys_path);
}
static void save_config(void) {
    FILE *f = fopen(g_config, "w");
    if (!f) return;
    fprintf(f, "keys=%s\nbuilds=%s\ngames=%s\naddons=%s\nhost=%s\nwindow=%s\nfullscreen=%d\nvolume=%d\nhud=%d\n",
            keys_path, builds_dir, games_dir, addons_dir, host_path, WINDOWS[def_window], def_fullscreen, def_volume, def_hud);
    fclose(f);
}
// The default settings for a game that has none yet (the in-game menu then owns them)
static void ensure_game_settings(game_t *g) {
    mkdir_p(g->save);
    char ini[1300]; snprintf(ini, sizeof ini, "%s/settings.ini", g->save);
    if (is_file(ini)) return;
    FILE *f = fopen(ini, "w");
    if (!f) return;
    fprintf(f, "window=%s\nvolume=%d\nmute=0\nhud=%d\nfullscreen=%d\n", WINDOWS[def_window], def_volume, def_hud, def_fullscreen);
    fclose(f);
}

// ------------------------------------------------------------------ picker
typedef struct { char name[320]; int kind; } entry_t;   // 0 dir, 1 file, 2 "use this"
static entry_t ent[512]; static int nent;
enum { PICK_GAMES, PICK_ADDONS, PICK_BKEYS, PICK_SKEYS, PICK_BUILDS, PICK_HOST, PICK_N };
static const char *PICK_TITLE[] = {
    "Games Folder (jogos)", "Update / DLCs Folder", "prod.keys do build", "prod.keys padrao",
    "Pasta de builds", "Host (nxhost)"
};
static int pick_mode;
static int pick_active;
static char pick_path[1200]; static int pick_sel, pick_top;

static int pick_dir_mode(int m) { return m == PICK_GAMES || m == PICK_ADDONS || m == PICK_BUILDS; }
static int pick_file_ok(const char *name) {
    if (pick_mode == PICK_BKEYS || pick_mode == PICK_SKEYS) return keys_ext(name);
    if (pick_dir_mode(pick_mode)) return 0;   // folders only
    return 1;   // host: any regular file
}
static int cmp_ent(const void *a, const void *b) {
    const entry_t *x = a, *y = b;
    int rx = x->kind == 2 ? 0 : x->kind == 0 ? 1 : 2;
    int ry = y->kind == 2 ? 0 : y->kind == 0 ? 1 : 2;
    if (rx != ry) return rx - ry;
    return strcasecmp(x->name, y->name);
}
static void scan_pick(void) {
    nent = 0;
    if (pick_dir_mode(pick_mode)) {
        snprintf(ent[nent].name, sizeof ent[nent].name, "Usar esta pasta");
        ent[nent].kind = 2; nent++;
    }
    DIR *d = opendir(pick_path);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) && nent < (int)(sizeof ent / sizeof *ent)) {
            if (!strcmp(e->d_name, ".")) continue;
            if (!strcmp(e->d_name, "..")) {
                if (strcmp(pick_path, "/")) { snprintf(ent[nent].name, sizeof ent[nent].name, ".."); ent[nent].kind = 0; nent++; }
                continue;
            }
            if (e->d_name[0] == '.') continue;
            if (strstr(e->d_name, ".work") && strcmp(e->d_name + strlen(e->d_name) - 5, ".work") == 0) continue;   // internal save dir
            char full[1400]; snprintf(full, sizeof full, "%s/%s", pick_path, e->d_name);
            if (is_dir(full)) { snprintf(ent[nent].name, sizeof ent[nent].name, "%s", e->d_name); ent[nent].kind = 0; nent++; }
            else if (pick_file_ok(e->d_name)) { snprintf(ent[nent].name, sizeof ent[nent].name, "%s", e->d_name); ent[nent].kind = 1; nent++; }
        }
        closedir(d);
    }
    qsort(ent, nent, sizeof *ent, cmp_ent);
    pick_sel = 0; pick_top = 0;
}
static void pick_start(int mode) {
    pick_mode = mode;
    const char *start = g_src;
    int from_file = 0;
    if (mode == PICK_GAMES) start = games_dir;
    else if (mode == PICK_ADDONS) start = addons_dir[0] ? addons_dir : games_dir;
    else if (mode == PICK_BUILDS) start = builds_dir;
    else if (mode == PICK_SKEYS || mode == PICK_BKEYS) { start = keys_path; from_file = 1; }
    else if (mode == PICK_HOST) { start = host_path; from_file = 1; }
    snprintf(pick_path, sizeof pick_path, "%s", start);
    if (from_file) {   // a file was given: open its folder
        char *sl = strrchr(pick_path, '/');
        if (sl == pick_path) snprintf(pick_path, sizeof pick_path, "/"); else if (sl) *sl = 0;
    }
    if (!is_dir(pick_path)) snprintf(pick_path, sizeof pick_path, "%s", g_src);
    pick_active = 1;
    scan_pick();
}
static void pick_return(void) { pick_active = 0; cache_clear(); }

static void migrate_saves(const char *from, const char *to);
static void pick_enter(void) {
    if (pick_sel < 0 || pick_sel >= nent) return;
    entry_t *e = &ent[pick_sel];
    char full[1400]; snprintf(full, sizeof full, "%s/%s", pick_path, e->name);
    if (e->kind == 2) {
        if (pick_mode == PICK_GAMES) {
            snprintf(games_dir, sizeof games_dir, "%s", pick_path); save_config(); detect_games();
            autohost_done = 0; auto_host_queue(); pick_return();
        } else if (pick_mode == PICK_ADDONS) {
            snprintf(addons_dir, sizeof addons_dir, "%s", pick_path); save_config(); detect_games(); pick_return();
        } else if (pick_mode == PICK_BUILDS) {
            char old[1024]; snprintf(old, sizeof old, "%s", builds_dir);
            snprintf(builds_dir, sizeof builds_dir, "%s", pick_path); mkdir_p(builds_dir);
            migrate_saves(old, builds_dir);
            save_config(); scan_library(); detect_games(); pick_return();
        }
        return;
    }
    if (e->kind == 0) {
        if (!strcmp(e->name, "..")) {
            if (!strcmp(pick_path, "/")) { pick_return(); return; }
            char *sl = strrchr(pick_path, '/');
            if (sl == pick_path) snprintf(pick_path, sizeof pick_path, "/"); else if (sl) *sl = 0;
        } else {
            snprintf(pick_path, sizeof pick_path, "%s", full);
        }
        scan_pick();
        return;
    }
    // a file
    switch (pick_mode) {
        case PICK_BKEYS: snprintf(build_keys, sizeof build_keys, "%s", full); pick_return(); break;
        case PICK_SKEYS: snprintf(keys_path, sizeof keys_path, "%s", full); snprintf(build_keys, sizeof build_keys, "%s", full); save_config(); pick_return(); break;
        case PICK_HOST: snprintf(host_path, sizeof host_path, "%s", full); save_config(); pick_return(); break;
        default: break;
    }
}

// ------------------------------------------------------------------ build
enum { TAB_PLAY, TAB_BUILD, TAB_SETTINGS, TAB_LOG, TAB_N };
static int tab = TAB_PLAY;

static struct {
    pid_t pid; int fd; int active, ok, canceled;
    char tail[65536]; size_t len;
    uint64_t start, killed;
    char nup[760], err[300];
    char inc[1200];     // <builds>/.incoming/<titleID>, where the current build writes
    int phase;          // 0 = the game pipeline, 1 = building the game's own nxhost
    int host_only;      // the game is already built: only its nxhost is missing
    char final[1400];   // <builds>/<Game Name>, where the finished game goes
    char tid[17];
} bld;
static int qpaused;     // the queue stopped after a game; "Retomar fila" starts the next

static void build_append(const char *d, size_t n) {
    if (n > sizeof bld.tail) { d += n - sizeof bld.tail; n = sizeof bld.tail; }
    if (bld.len + n > sizeof bld.tail) {
        size_t drop = bld.len + n - sizeof bld.tail;
        memmove(bld.tail, bld.tail + drop, bld.len - drop);
        bld.len -= drop;
    }
    memcpy(bld.tail + bld.len, d, n); bld.len += n;
    bld.tail[bld.len] = 0;
}
// ------------------------------------------------------------------ build progress
// The tools already report progress: the importer prints "  [ 12.3s] base/romfs 2048 / 5500 MiB" (carriage
// returns, once per MiB) and the packer prints "stage: <what>" and "stage: <what>: 123 of 456 MB".
static struct {
    int pct;             // 0..100, only grows
    int eta_sec;         // -1 while unknown
    char stage[160];
    uint64_t start;      // SDL ticks of this build's start
} prog;
static int qtotal;       // games started together in the queue (0 = a single build)
static char pline[4096]; static size_t plen;   // the line being assembled from the child's output

static void prog_start(uint64_t now) {
    memset(&prog, 0, sizeof prog);
    prog.pct = 0; prog.eta_sec = -1; prog.start = now;
    snprintf(prog.stage, sizeof prog.stage, "preparando");
    plen = 0;
}
static void prog_set(int pct, const char *stage) {
    if (pct > prog.pct) prog.pct = pct > 100 ? 100 : pct;
    if (stage && *stage) snprintf(prog.stage, sizeof prog.stage, "%s", stage);
}
// returns 1 when the line is only progress (the log then keeps it out: it would flood the buffer)
static int prog_line(const char *ln) {
    char step[160]; long long a = 0, b = 0;
    if (strstr(ln, "MiB") && sscanf(ln, " [%*[^]]] %159s %lld / %lld", step, &a, &b) == 3 && b > 0) {
        char s[200]; snprintf(s, sizeof s, "importando %s", step);
        prog_set(2 + (int)(38.0 * (double)a / (double)b), s);
        return 1;
    }
    /* vk_android_build.py: "progress 1234 1548 translating" */
    if (sscanf(ln, "progress %lld %lld %159s", &a, &b, step) == 3 && b > 0) {
        char s[200]; snprintf(s, sizeof s, "shaders %lld/%lld %s", a, b, step);
        prog_set(52 + (int)(32.0 * (double)a / (double)b), s);
        return 1;
    }
    /* the host build (link7.sh): "host 12/295" */
    if (sscanf(ln, "host %lld / %lld", &a, &b) == 2 && b > 0) {
        prog_set(84 + (int)(15.0 * (double)a / (double)b), "compilando o host do jogo");
        return 1;
    }
    if (sscanf(ln, "stage: %159[^:]: %lld of %lld MB", step, &a, &b) == 3 && b > 0) {
        prog_set(40 + (int)(12.0 * (double)a / (double)b), step);
        return 0;
    }
    if (strstr(ln, "importing into")) { prog_set(2, "importando"); return 0; }
    if (strstr(ln, "translating") || strstr(ln, "shader library")) { prog_set(52, "traduzindo os shaders"); return 0; }
    if (strstr(ln, "checking the saved shaders")) { prog_set(52, "conferindo os shaders salvos"); return 0; }
    if (!strncmp(ln, "stage: ", 7)) { prog_set(prog.pct < 40 ? 40 : prog.pct, ln + 7); return 0; }
    if (strstr(ln, "pack.tsv") || strstr(ln, "[ok]") || strstr(ln, "wrote ")) { prog_set(84, "finalizando"); return 0; }
    return 0;
}
static void prog_feed(const char *d, size_t n) {   // split the child's output into lines (\n or \r)
    for (size_t i = 0; i < n; i++) {
        char c = d[i];
        if (c == '\n' || c == '\r') {
            if (plen) {
                pline[plen] = 0;
                int noise = prog_line(pline);
                if (!noise) { build_append(pline, plen); build_append("\n", 1); }
                plen = 0;
            }
        } else if (plen < sizeof pline - 1) {
            pline[plen++] = c;
        } else {
            build_append(pline, plen); build_append("\n", 1); plen = 0;
        }
    }
}
static void prog_tick(uint64_t now) {
    if (prog.pct <= 0 || prog.pct >= 100) return;
    uint32_t el = (uint32_t)((uint32_t)now - (uint32_t)prog.start) / 1000;
    if (el < 4 || prog.pct < 3) return;
    double total = (double)el * 100.0 / (double)prog.pct;
    double rest = total - (double)el;
    int eta = rest > 0 ? (int)(rest + 0.5) : 0;
    // smoothed: the phases have different speeds, a jumpy number is worse than a slightly wrong one
    prog.eta_sec = prog.eta_sec < 0 ? eta : (int)(0.7 * (double)prog.eta_sec + 0.3 * (double)eta);
}
static void fmt_eta(int sec, char *out, size_t n) {
    if (sec < 0) { snprintf(out, n, "calculando"); return; }
    if (sec < 60) snprintf(out, n, "~%d s", sec);
    else if (sec < 3600) snprintf(out, n, "~%d min", (sec + 30) / 60);
    else snprintf(out, n, "~%d h %02d min", sec / 3600, (sec % 3600) / 60);
}

static void rm_rf(const char *path) {
    DIR *d = opendir(path);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char full[1600]; snprintf(full, sizeof full, "%s/%s", path, e->d_name);
            if (is_dir(full)) rm_rf(full); else unlink(full);
        }
        closedir(d);
    }
    rmdir(path);
}

// the log and the result survive a queued build: only the state of the current one is reset
static void bld_reset(void) {
    static char keep[65536];
    static char final[1400], tid[17];
    size_t n = bld.len < sizeof keep - 1 ? bld.len : sizeof keep - 1;
    memcpy(keep, bld.tail, n);
    memcpy(final, bld.final, sizeof final);
    memcpy(tid, bld.tid, sizeof tid);
    int host_only = bld.host_only;
    memset(&bld, 0, sizeof bld);
    memcpy(bld.tail, keep, n); bld.len = n; bld.tail[n] = 0;
    memcpy(bld.final, final, sizeof final);
    memcpy(bld.tid, tid, sizeof tid);
    bld.host_only = host_only;
    bld.ok = 0; bld.err[0] = 0; bld.nup[0] = 0;
}

// A shortcut to this file runs the game on its own (its own .nup, pack, save and settings).
static void write_game_launcher(const char *dir, const char *nupname, const char *tid) {
    char path[1400]; snprintf(path, sizeof path, "%s/run.sh", dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f,
            "#!/bin/sh\n"
            "# runs this game on its own: a shortcut to this file behaves like any other game\n"
            "D=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n"
            "export DM_ROMFS=\"$D/%s\"\n"
            "export DM_SAVE=\"$D/save\"\n"
            "export DM_NX_KEYS=\"%s\"\n"
            "export LD_LIBRARY_PATH=\"%s/lib\"\n"
            "export DM_SHARED_FONT=\"%s\"\n"
            "export DM_X11_QUIT=1\n"
            "H=\"$D/nxhost\"\n"
            "[ -x \"$H\" ] || H=\"%s\"\n"
            "exec \"$H\" \"$D/%s-work/android-pack\" \"$@\"\n",
            nupname, keys_path, g_port, font_file, host_path, tid);
    fclose(f);
    chmod(path, 0755);
}

// The build happens in <builds>/.incoming/<titleID>; on success the .nup, the icon and the pack move to
// <builds>/<Game Name>/, which also gets save/ and run.sh.
static void build_finish_output(void) {
    const char *inc = bld.inc;
    DIR *d = opendir(inc);
    if (!d) return;
    struct dirent *e; char nup[1500] = ""; time_t best = 0;
    while ((e = readdir(d))) {
        size_t len = strlen(e->d_name);
        if (len < 5 || strcasecmp(e->d_name + len - 4, ".nup")) continue;
        char full[1600]; snprintf(full, sizeof full, "%s/%s", inc, e->d_name);
        struct stat st;
        if (stat(full, &st)) continue;
        if (st.st_mtime >= best) { best = st.st_mtime; snprintf(nup, sizeof nup, "%s", full); }
    }
    closedir(d);
    if (!nup[0]) return;
    const char *bn = strrchr(nup, '/'); bn = bn ? bn + 1 : nup;
    char pretty[300]; snprintf(pretty, sizeof pretty, "%.*s", (int)(strlen(bn) - 4), bn);
    char final[1400]; snprintf(final, sizeof final, "%s/%s", builds_dir, pretty);
    mkdir_p(final);

    char dest[1600]; snprintf(dest, sizeof dest, "%s/%s", final, bn);
    if (strcmp(dest, nup)) { unlink(dest); if (rename(nup, dest)) fprintf(stderr, "nxb: move %s failed\n", nup); }
    char icon_src[1600], icon_dst[1600];
    snprintf(icon_src, sizeof icon_src, "%s.png", nup);
    snprintf(icon_dst, sizeof icon_dst, "%s.png", dest);
    if (is_file(icon_src)) { unlink(icon_dst); rename(icon_src, icon_dst); }

    char tid[17] = ""; tid_of(bn, tid);
    char work_src[1600], work_dst[1600];
    snprintf(work_src, sizeof work_src, "%s/%s-work", inc, tid);
    snprintf(work_dst, sizeof work_dst, "%s/%s-work", final, tid);
    if (is_dir(work_src)) { rm_rf(work_dst); if (rename(work_src, work_dst)) fprintf(stderr, "nxb: move %s failed\n", work_src); }

    char save[1500]; snprintf(save, sizeof save, "%s/save", final);
    mkdir_p(save);
    char ini[1600]; snprintf(ini, sizeof ini, "%s/settings.ini", save);
    if (!is_file(ini)) {
        FILE *f = fopen(ini, "w");
        if (f) { fprintf(f, "window=%s\nvolume=%d\nmute=0\nhud=%d\nfullscreen=%d\n", WINDOWS[def_window], def_volume, def_hud, def_fullscreen); fclose(f); }
    }
    write_game_launcher(final, bn, tid);
    snprintf(bld.nup, sizeof bld.nup, "%s", dest);
    snprintf(bld.final, sizeof bld.final, "%s", final);
    snprintf(bld.tid, sizeof bld.tid, "%s", tid);
    rm_rf(inc);
}

// The game folder's run.sh must point at the game's own host, which may be built after the launcher was written.
static void refresh_launcher(void) {
    if (!bld.final[0]) return;
    DIR *d = opendir(bld.final);
    if (!d) return;
    struct dirent *e; char bn[400] = "";
    while ((e = readdir(d))) {
        size_t n = strlen(e->d_name);
        if (n > 4 && !strcasecmp(e->d_name + n - 4, ".nup")) { snprintf(bn, sizeof bn, "%s", e->d_name); break; }
    }
    closedir(d);
    if (bn[0]) write_game_launcher(bld.final, bn, bld.tid);
}

// The host is per game (the profile is compiled in): <game folder>/nxhost. Built here, automatically, as the
// last step of the game's build. Returns 1 started, 0 already there, -1 error.
static int host_build_start(void) {
    char own[1600]; snprintf(own, sizeof own, "%s/nxhost", bld.final);
    if (is_file(own)) return 0;
    if (!is_file(g_hostbuild)) { fprintf(stderr, "nxb: sem %s\\n", g_hostbuild); return -1; }
    int pfd[2];
    if (pipe(pfd)) return -1;
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0);
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        execl("/bin/sh", "sh", g_hostbuild, bld.tid, own, (char *)NULL);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); return -1; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    bld.pid = p; bld.fd = pfd[0]; bld.active = 1; bld.phase = 1;
    prog_set(84, "compilando o host do jogo");
    fprintf(stderr, "nxb: host do jogo: %s (%s)\n", own, bld.tid);
    return 1;
}

// one dump's files (base + updates/DLC) are already in base_file/upd_sel when this is called
static int build_start(void) {
    if (!tools_ok()) { snprintf(msg, sizeof msg, "Ferramentas nao instaladas: Settings > Ferramentas de build (A)"); msg_until = sdl.GetTicks() + 7000; return 0; }
    if (bld.host_only) {   // the game is built: only its own host is missing
        if (!bld.final[0]) { snprintf(msg, sizeof msg, "Pasta do jogo nao encontrada"); msg_until = sdl.GetTicks() + 4000; return 0; }
        bld_reset();
        bld.phase = 1;
        int h = host_build_start();
        if (h != 1) {
            bld.active = 0;
            snprintf(msg, sizeof msg, h == 0 ? "Host do jogo ja existe" : "Nao consegui compilar o host do jogo");
            msg_until = sdl.GetTicks() + 5000;
            return 0;
        }
        return 1;
    }
    if (!is_file(base_file)) { snprintf(msg, sizeof msg, "Escolha o jogo base (.nsp)"); msg_until = sdl.GetTicks() + 4000; return 0; }
    if (!is_file(build_keys)) { snprintf(msg, sizeof msg, "prod.keys nao encontrado"); msg_until = sdl.GetTicks() + 4000; return 0; }
    mkdir_p(builds_dir);
    bld_reset();   // before bld.inc is set: the reset zeroes the whole struct
    char tid[17] = "";
    if (!tid_of(base_file, tid)) snprintf(tid, sizeof tid, "game");
    snprintf(bld.inc, sizeof bld.inc, "%s/.incoming/%s", builds_dir, tid);
    rm_rf(bld.inc);
    mkdir_p(bld.inc);
    int pfd[2];
    if (pipe(pfd)) { snprintf(msg, sizeof msg, "pipe falhou"); msg_until = sdl.GetTicks() + 4000; return 0; }
    uint64_t start = sdl.GetTicks();
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0);
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        chdir(g_repo);
        const char *oldpath = getenv("PATH");
        char path[4096];
        snprintf(path, sizeof path, "%s/bin:%s/cmake/bin:%s/dotnet:%s/env/bin:%s", g_port, g_port, g_port, g_port, oldpath ? oldpath : "/usr/bin:/bin");
        setenv("PATH", path, 1);
        setenv("PEANUTS_PYTHON", g_python, 1);
        setenv("DOTNET_ROOT", pjoin(g_port, "/dotnet"), 1);
        setenv("PEANUTS_DOTNET_SDK", pjoin(g_port, "/dotnet/dotnet"), 1);
        setenv("NX_KEYS", build_keys, 1);
        setenv("DM_PATCH_TARGET", "linux", 1);
        setenv("DM_SLOT_TLS_NEG", "0xca8", 1);
        setenv("CMAKE_GENERATOR", "Ninja", 1);
        setenv("CC", pjoin(g_port, "/bin/gcc"), 1);
        setenv("CXX", pjoin(g_port, "/bin/c++"), 1);
        setenv("AR", pjoin(g_port, "/bin/ar"), 1);
        setenv("RANLIB", pjoin(g_port, "/bin/ranlib"), 1);
        setenv("CMAKE_PREFIX_PATH", pjoin(g_port, "/zlib-install"), 1);
        setenv("ZLIB_ROOT", pjoin(g_port, "/zlib-install"), 1);
        char cflags[1500], ldflags[1500];
        snprintf(cflags, sizeof cflags, "-I%s/zlib-install/include", g_port);
        snprintf(ldflags, sizeof ldflags, "-L%s/zlib-install/lib", g_port);
        setenv("CFLAGS", cflags, 1);
        setenv("LDFLAGS", ldflags, 1);
        setenv("PYTHONUNBUFFERED", "1", 1);
        setenv("PYTHONUTF8", "1", 1);
        char *argv[32]; int a = 0;
        argv[a++] = g_python;
        argv[a++] = g_builder;
        argv[a++] = base_file;
        for (int i = 0; i < upd_n; i++) argv[a++] = upd_sel[i];
        argv[a++] = "--keys"; argv[a++] = build_keys;
        argv[a++] = "--nup"; argv[a++] = bld.inc;
        if (getenv("NXB_DRY")) argv[a++] = "--dry-run";
        argv[a] = NULL;
        execv(g_python, argv);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); snprintf(msg, sizeof msg, "fork falhou"); msg_until = sdl.GetTicks() + 4000; return 0; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    bld.pid = p; bld.fd = pfd[0]; bld.active = 1; bld.start = start;
    qpaused = 0;
    prog_start(start);
    return 1;
}

// ---------------------------------------------------------------- build queue (the marked games, one after the other)
static int qactive;
static char qapp[14];   // application id of the game the queue is building (so it leaves the queue when done)
static int queue_next(void) {
    for (int i = 0; i < ndet; i++) if (det[i].sel) return i;   // marked games are built again on purpose
    return -1;
}
static int queue_left(void) { int n = 0; for (int i = 0; i < ndet; i++) if (det[i].sel) n++; return n; }
static int queue_prepare(int i) {
    if (i < 0 || i >= ndet) return 0;
    snprintf(base_file, sizeof base_file, "%s", det[i].path);
    snprintf(qapp, sizeof qapp, "%s", det[i].app);
    upd_n = 0;
    for (int k = 0; k < det[i].nadd && upd_n < (int)(sizeof upd_sel / sizeof *upd_sel); k++)
        snprintf(upd_sel[upd_n++], sizeof upd_sel[0], "%s", det[i].add[k]);
    bld.host_only = det[i].done && det[i].need_host;   // only the host is missing
    if (bld.host_only) {
        for (int j = 0; j < ngames; j++)
            if (!strncmp(games[j].tid, det[i].app, 13) && games[j].dir[0]) {
                snprintf(bld.final, sizeof bld.final, "%s", games[j].dir);
                snprintf(bld.tid, sizeof bld.tid, "%s", det[i].tid);   // the 16-digit title id, as game.py takes it
                break;
            }
    }
    return 1;
}
static int queue_start(void) {
    int i = queue_next();
    if (i < 0) {
        snprintf(msg, sizeof msg, "Marque ao menos um jogo na lista (A)");
        msg_until = sdl.GetTicks() + 4000;
        return 0;
    }
    if (!queue_prepare(i)) return 0;
    qactive = 1;
    qtotal = queue_left();
    return build_start();
}
static void queue_advance(void) {
    if (!qactive) return;
    int i = queue_next();
    if (i < 0 || !queue_prepare(i)) {
        qactive = 0;
        qpaused = 0;
        qtotal = 0;
        snprintf(msg, sizeof msg, "Fila concluida");
        msg_until = sdl.GetTicks() + 5000;
        return;
    }
    build_start();
}
// The queue stops after each game; the next one only starts when the player asks (A on "Retomar fila").
static void queue_resume(void) {
    if (!qpaused && !qactive) return;
    qpaused = 0;
    int i = queue_next();
    if (i < 0 || !queue_prepare(i)) {
        qactive = 0;
        qtotal = 0;
        snprintf(msg, sizeof msg, "Fila concluida");
        msg_until = sdl.GetTicks() + 5000;
        return;
    }
    build_start();
}
// Games that are already built but still have no host of their own get it on their own: the profile is what the
// host is compiled from, so this is the per-game integration, done as soon as the list is detected.
static void auto_host_queue(void) {
    if (autohost_done || bld.active || qactive || !ndet) return;
    autohost_done = 1;
    int n = 0;
    for (int i = 0; i < ndet; i++) {
        int todo = det[i].done && det[i].need_host;
        det[i].sel = todo ? 1 : 0;
        if (todo) n++;
    }
    if (!n || !is_file(build_keys)) return;
    fprintf(stderr, "nxb: auto: host de %d jogo(s)\n", n);
    snprintf(msg, sizeof msg, "Compilando o host de %d jogo(s) automaticamente", n);
    msg_until = sdl.GetTicks() + 6000;
    queue_start();
}

static void build_cancel(void) {
    if (!bld.active) return;
    bld.canceled = 1;
    qactive = 0;
    qpaused = 0;
    qtotal = 0;
    kill(-bld.pid, SIGTERM);
    bld.killed = sdl.GetTicks() + 1500;
}
static void build_pump(void) {
    if (bld.pid > 0 && !bld.active && bld.killed && sdl.GetTicks() >= bld.killed) { kill(-bld.pid, SIGKILL); bld.killed = 0; }
    if (!bld.active) return;
    uint32_t now = sdl.GetTicks();
    prog_tick(now);
    char buf[4096];
    for (;;) {
        ssize_t n = read(bld.fd, buf, sizeof buf);
        if (n > 0) { prog_feed(buf, (size_t)n); continue; }
        break;
    }
    int st = 0;
    pid_t r = waitpid(bld.pid, &st, WNOHANG);
    if (r == bld.pid) {
        close(bld.fd); bld.fd = -1; bld.active = 0;
        bld.ok = !bld.canceled && WIFEXITED(st) && WEXITSTATUS(st) == 0;
        if (bld.ok && bld.phase == 0) {
            build_finish_output();
            int h = host_build_start();   // the game's own host, right after its pack
            if (h == 1) return;           // same pipe: keep pumping
            if (h < 0) { bld.ok = 0; snprintf(bld.err, sizeof bld.err, "Nao consegui compilar o host do jogo"); }
        }
        if (bld.ok) {
            prog_set(100, "concluido");
            if (bld.phase == 1) refresh_launcher();   // run.sh now finds $D/nxhost
        }
        else if (!bld.canceled) {
            bld.err[0] = 0;
            char *red = strstr(bld.tail, "[RED]");
            if (red) { char *nl = strchr(red, '\n'); snprintf(bld.err, sizeof bld.err, "%.*s", nl ? (int)(nl - red) : 250, red); }
            else snprintf(bld.err, sizeof bld.err, "%s", bld.phase ? "O host do jogo falhou (veja o Log)" : "O build falhou (veja o Log)");
        }
        scan_library();
        detect_games();   // refreshes "done" and keeps the marks
        for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) det[i].sel = 0;   // this one is done with
        if (qactive && !bld.canceled) {
            if (queue_left() > 0) {
                build_append("\n", 1);
                queue_advance();   // the queue goes on by itself
                return;
            }
            qactive = 0;
            qpaused = 0;
            qtotal = 0;
            snprintf(msg, sizeof msg, "Fila concluida");
            msg_until = sdl.GetTicks() + 5000;
        }
        if (!bld.canceled) tab = TAB_LOG;
    }
    if (bld.killed && sdl.GetTicks() >= bld.killed) { kill(-bld.pid, SIGKILL); bld.killed = 0; }
}

// ------------------------------------------------------------------ play
// The game runs as a child of the builder: gamescope gives the screen to the child's fullscreen window (same
// Steam app id) and back to ours when it closes, so the builder is still there after the player quits.
static int play_game(game_t *g) {
    if (!g->playable) { snprintf(msg, sizeof msg, "Pack ausente para este .nup"); msg_until = sdl.GetTicks() + 4000; return 0; }
    ensure_game_settings(g);
    setenv("DM_ROMFS", g->nup, 1);
    setenv("DM_NX_KEYS", keys_path, 1);
    setenv("DM_SAVE", g->save, 1);
    setenv("LD_LIBRARY_PATH", pjoin(g_port, "/lib"), 1);
    setenv("DM_SHARED_FONT", font_file, 1);
    setenv("DM_X11_QUIT", "1", 1);
    // the game's own host (its profile compiled in), else the shared one
    const char *host = host_path;
    char own[1500];
    if (g->dir[0]) {
        snprintf(own, sizeof own, "%s/nxhost", g->dir);
        if (is_file(own)) host = own;
    }
    fprintf(stderr, "nxb: launching %s (%s)\n", host, g->pack);
    // A build running now is frozen while the player is in the game, and resumed after it.
    int was_building = bld.active;
    if (was_building) kill(-bld.pid, SIGSTOP);
    // Step out of the way: the builder's fullscreen window would stay on top and the game would boot unfocused
    // (SMO aborts on that). Gamescope then gives the screen to the game's own window.
    if (sdl.HideWindow) sdl.HideWindow(win);
    pid_t p = fork();
    if (p == 0) {
        execl(host, host, g->pack, (char *)NULL);
        _exit(127);
    }
    if (p < 0) {
        if (sdl.ShowWindow) sdl.ShowWindow(win);
        snprintf(msg, sizeof msg, "Nao foi possivel iniciar o jogo");
        msg_until = sdl.GetTicks() + 4000;
        return 0;
    }
    int st = 0;
    while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    fprintf(stderr, "nxb: game exited (status %d)\n", WIFEXITED(st) ? WEXITSTATUS(st) : -1);
    cache_clear();
    if (sdl.ShowWindow) sdl.ShowWindow(win);
    if (sdl.RaiseWindow) sdl.RaiseWindow(win);
    if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
    memset(&cur, 0, sizeof cur);
    memset(&prev, 0, sizeof prev);
    snprintf(msg, sizeof msg, "Jogo encerrado");
    msg_until = sdl.GetTicks() + 3000;
    return 1;
}

// ------------------------------------------------------------------ tabs
static const char *TAB_NAME[TAB_N] = {"Play", "Build", "Settings", "Log"};
static int sel[TAB_N];

// The Play list: the games waiting in the recompile queue first, then the built ones.
typedef struct { int det_i, game_i; char name[220]; } prow_t;
static prow_t prows[MAXG + MAXG]; static int nprows;
static void build_play_rows(void) {
    nprows = 0;
    for (int i = 0; i < ndet && nprows < (int)(sizeof prows / sizeof *prows); i++) {
        if (!det[i].sel || det[i].done) continue;   // queued, not built yet
        prows[nprows].det_i = i; prows[nprows].game_i = -1;
        snprintf(prows[nprows].name, sizeof prows[nprows].name, "%s", det[i].name);
        nprows++;
    }
    for (int i = 0; i < ngames && nprows < (int)(sizeof prows / sizeof *prows); i++) {
        prows[nprows].det_i = -1; prows[nprows].game_i = i;
        snprintf(prows[nprows].name, sizeof prows[nprows].name, "%s", games[i].name);
        nprows++;
    }
}

static void run_installer_ui(void);   // defined with the installer (needs the window)

static int tab_rows(int t) {
    if (t == TAB_PLAY) { build_play_rows(); return (qpaused ? 1 : 0) + (nprows ? nprows : 1); }
    if (t == TAB_BUILD) return 5 + (ndet ? ndet : 1);   // folder x3, action, then the detected games
    if (t == TAB_SETTINGS) return 8;
    return 2;   // Log: Jogar, Limpar
}
static void clamp_sel(void) { int n = tab_rows(tab); if (sel[tab] >= n) sel[tab] = n - 1; if (sel[tab] < 0) sel[tab] = 0; }

static void draw_tabs(void) {
    fill(0, 0, DW, 150, C_BG);
    fill(0, 148, DW, 2, C_LINE);
    text(70, 18, F_BIG, "PEANUTS NATIVE", C_TEXT, 0);
    int tw = text_w(F_BIG, "PEANUTS NATIVE");
    text(70 + tw + 14, 26, F_ROW, "builder", C_ACCENT, 0);
    int x = 70;
    for (int i = 0; i < TAB_N; i++) {
        int w = text_w(F_BIG, TAB_NAME[i]);
        if (i == tab) { fill(x - 14, 78, w + 28, 54, C_SEL); text(x, 86, F_BIG, TAB_NAME[i], C_TEXT, 0); fill(x - 14, 132, w + 28, 4, C_ACCENT); }
        else text(x, 86, F_BIG, TAB_NAME[i], C_DIM, 0);
        x += w + 60;
    }
    if (bld.active) {
        uint64_t el = (sdl.GetTicks() - (uint32_t)bld.start) / 1000;
        char s[80];
        if (prog.pct > 0) snprintf(s, sizeof s, "build %d%%  %02llu:%02llu", prog.pct, (unsigned long long)(el / 60), (unsigned long long)(el % 60));
        else snprintf(s, sizeof s, "build %02llu:%02llu", (unsigned long long)(el / 60), (unsigned long long)(el % 60));
        text_right(DW - 70, 86, F_SMALL, s, C_ACCENT);
    }
}
static void draw_footer(const char *hint) {
    int y = DH - 64;
    fill(0, y - 12, DW, 2, C_LINE);
    text(70, y, F_SMALL, hint, C_DIM, DW - 560);
    const char *ai = getenv("APPIMAGE");
    const char *nm = ai ? strrchr(ai, '/') : NULL;
    nm = nm ? nm + 1 : (ai && *ai ? ai : "dev");
    char v[320];
    snprintf(v, sizeof v, "nxb %s · %s", NXB_VERSION, nm);
    text_right(DW - 70, y, F_TINY, v, C_DIM);
}
static void draw_msg(void) {
    if (sdl.GetTicks() < msg_until && msg[0]) {
        int w = text_w(F_SMALL, msg) + 60;
        fill((DW - w) / 2, DH - 150, w, 50, C_HEAD);
        text_center(DW / 2, DH - 140, F_SMALL, msg, C_TEXT);
    }
}
static void draw_log_box(int x, int y, int w, int h, int maxlines) {
    fill(x, y, w, h, C_PANEL);
    frame(x, y, w, h, C_LINE);
    static char copy[65536];
    size_t n = bld.len < sizeof copy - 1 ? bld.len : sizeof copy - 1;
    memcpy(copy, bld.tail, n); copy[n] = 0;
    char *lines[400]; int nl = 0;
    char *p = copy;
    while (p && *p && nl < 400) { char *e = strchr(p, '\n'); if (e) *e = 0; lines[nl++] = p; if (!e) break; p = e + 1; }
    int show = maxlines; int start = nl > show ? nl - show : 0;
    for (int i = start; i < nl; i++) {
        SDL_Color c = C_DIM;
        if (strstr(lines[i], "[RED]")) c = C_BAD;
        else if (strstr(lines[i], "[ok]")) c = C_GOOD;
        text(x + 26, y + 18 + (i - start) * 32, F_SMALL, lines[i], c, w - 52);
    }
    if (!nl) text(x + 26, y + 18, F_SMALL, "(sem log ainda)", C_DIM, w - 52);
}

static void tab_play(void) {
    int x = 90, y = 175, w = DW - 180, rh = 64;
    build_play_rows();
    int n = tab_rows(TAB_PLAY);
    clamp_sel();
    int row0 = qpaused ? 1 : 0;
    int top = sel[TAB_PLAY] - 8; if (top < 0) top = 0;
    for (int r = top; r < n && r < top + 9; r++) {
        int ry = y + (r - top) * rh;
        if (r == sel[TAB_PLAY]) fill(x, ry - 6, w, rh - 4, C_SEL);
        if (r == 0 && qpaused) {
            int left = queue_left();
            char t[160];
            snprintf(t, sizeof t, "Retomar fila  (%d jogo%s restante%s)", left, left > 1 ? "s" : "", left > 1 ? "s" : "");
            text(x + 34, ry + 8, F_ROW, t, C_GOOD, w - 260);
            text_right(x + w - 40, ry + 14, F_SMALL, "A retomar", C_GOOD);
            continue;
        }
        int i = r - row0;
        if (i < 0 || i >= nprows) {
            if (nprows == 0) { text(x + 34, ry + 8, F_ROW, "Nenhum jogo recompilado ainda. Use a aba Build.", C_DIM, w - 80); break; }
            continue;
        }
        prow_t *pr = &prows[i];
        char st[64] = ""; SDL_Color sc = C_DIM;
        if (pr->game_i >= 0) {
            game_t *g = &games[pr->game_i];
            if (g->bringup) { snprintf(st, sizeof st, "em bring-up"); sc = C_BAD; }
            else { snprintf(st, sizeof st, "%s", g->playable ? "pronto" : "pack ausente"); sc = g->playable ? C_GOOD : C_BAD; }
        } else {
            det_t *d = &det[pr->det_i];
            if (bld.active && qapp[0] && !strcmp(d->app, qapp)) { snprintf(st, sizeof st, "recompilando %d%%", prog.pct); sc = C_ACCENT; }
            else if (qpaused && qapp[0] && !strcmp(d->app, qapp)) { snprintf(st, sizeof st, "pausado"); sc = C_ACCENT; }
            else { snprintf(st, sizeof st, "na fila"); sc = C_DIM; }
        }
        text(x + 34, ry + 8, F_ROW, pr->name, pr->game_i >= 0 ? C_TEXT : C_DIM, w - 320);
        text_right(x + w - 40, ry + 14, F_SMALL, st, sc);
    }
    int dy = y + 9 * rh + 12;
    if (sel[TAB_PLAY] == 0 && qpaused) {
        text(x + 10, dy, F_SMALL, "A fila continua de onde parou, a partir do proximo jogo marcado.", C_DIM, w - 20);
    } else {
        int i = sel[TAB_PLAY] - row0;
        if (i >= 0 && i < nprows) {
            prow_t *pr = &prows[i];
            if (pr->game_i >= 0) {
                game_t *g = &games[pr->game_i];
                text(x + 10, dy, F_SMALL, g->dir[0] ? g->dir : g->nup, C_DIM, w - 20);
                char line[900];
                if (g->dir[0]) snprintf(line, sizeof line, "atalho: %s/run.sh", g->dir);
                else snprintf(line, sizeof line, "pack: %s", g->pack);
                text(x + 10, dy + 28, F_SMALL, line, C_DIM, w - 20);
                text(x + 10, dy + 56, F_SMALL, g->playable ? "A: Jogar" : "Sem pack: recompile este jogo na aba Build", g->playable ? C_GOOD : C_BAD, w - 20);
                if (g->bringup) text(x + 10, dy + 84, F_SMALL, "Perfil em bring-up: o port ainda nao suporta este jogo por completo (pode travar)", C_BAD, w - 20);
            } else {
                det_t *d = &det[pr->det_i];
                text(x + 10, dy, F_SMALL, d->path, C_DIM, w - 20);
                if (bld.active && qapp[0] && !strcmp(d->app, qapp)) {
                    char line[260]; snprintf(line, sizeof line, "recompilando: %d%%  %s", prog.pct, prog.stage);
                    text(x + 10, dy + 28, F_SMALL, line, C_ACCENT, w - 20);
                } else {
                    text(x + 10, dy + 28, F_SMALL, "na fila de recompilacao (aba Build)", C_DIM, w - 20);
                }
            }
        }
    }
    draw_footer(qpaused ? "D-pad navegar    A retomar fila / jogar    L/R abas    START sair"
                        : "D-pad navegar    A jogar    L/R abas    START sair");
}
static void tab_build(void) {
    int x = 90, y = 168, w = DW - 180, rh = 70;
    clamp_sel();
    for (int i = 0; i < 4; i++) {
        int ry = y + i * rh;
        if (i == sel[TAB_BUILD]) fill(x, ry - 6, w, rh - 4, C_SEL);
        const char *label = i == 0 ? "Games Folder" : i == 1 ? "Update / DLCs Folder" : i == 2 ? "prod.keys" : "Saida (builds)";
        const char *val = i == 0 ? games_dir
                        : i == 1 ? (addons_dir[0] ? addons_dir : "(mesma pasta dos jogos)")
                        : i == 2 ? build_keys : builds_dir;
        text(x + 34, ry + 12, F_ROW, label, C_TEXT, 0);
        text_right(x + w - 40, ry + 18, F_SMALL, val, i == 2 && !is_file(build_keys) ? C_BAD : C_DIM);
    }
    int ry = y + 4 * rh, nsel = queue_left();
    if (sel[TAB_BUILD] == 4) fill(x, ry - 6, w, rh - 4, C_SEL);
    char s[240];
    if (bld.active) {
        if (qtotal > 1) {
            int cur = qtotal - queue_left() + 1;
            if (cur > qtotal) cur = qtotal;
            snprintf(s, sizeof s, "Recompilando  jogo %d de %d", cur, qtotal);
        } else snprintf(s, sizeof s, "Recompilando");
        text(x + 34, ry + 2, F_ROW, s, C_TEXT, w - 420);
        char eta[64], right[240];
        fmt_eta(prog.eta_sec, eta, sizeof eta);
        if (prog.pct > 0) snprintf(right, sizeof right, "%d%%   restam %s", prog.pct, eta);
        else snprintf(right, sizeof right, "preparando...");
        text_right(x + w - 40, ry + 6, F_ROW, right, C_ACCENT);
        int bx = x + 34, bw = w - 68, by = ry + 34, bh = 10;
        fill(bx, by, bw, bh, C_HEAD);
        int fw = (int)((double)bw * (prog.pct > 0 ? prog.pct : 0) / 100.0);
        if (fw > 0) fill(bx, by, fw, bh, C_ACCENT);
        frame(bx, by, bw, bh, C_LINE);
        text(bx, by + 13, F_TINY, prog.stage, C_DIM, bw - 140);
        text_right(x + w - 40, by + 13, F_TINY, "A cancela", C_DIM);
    } else if (qpaused && queue_left() > 0) {
        int left = queue_left();
        snprintf(s, sizeof s, "Retomar fila (%d jogo%s)", left, left > 1 ? "s" : "");
        text(x + 34, ry + 12, F_ROW, s, C_GOOD, w - 400);
        text_right(x + w - 40, ry + 18, F_SMALL, "A continua do proximo jogo", C_DIM);
    } else {
        snprintf(s, sizeof s, "Recompilar selecionados (%d)", nsel);
        text(x + 34, ry + 12, F_ROW, s, nsel ? C_GOOD : C_DIM, w - 400);
        if (!ndet) text_right(x + w - 40, ry + 18, F_SMALL, "escolha a Games Folder", C_DIM);
        else if (!nsel) text_right(x + w - 40, ry + 18, F_SMALL, "A marca os jogos na lista", C_DIM);
    }

    // the games found in the folders
    int ly = y + 5 * rh + 4;
    int lh = 54, panel_h = DH - ly - 92;
    fill(x, ly, w, panel_h, C_PANEL);
    frame(x, ly, w, panel_h, C_LINE);
    int maxrows = (panel_h - 16) / lh;
    if (maxrows < 1) maxrows = 1;
    if (!ndet) {
        text(x + 26, ly + 16, F_SMALL, "Nenhum jogo detectado nesta pasta (os arquivos precisam ter o title id entre [ ]).", C_DIM, w - 52);
        draw_footer("A pasta / marcar    X todos    Y reescanear    L/R abas");
        return;
    }
    int first = sel[TAB_BUILD] >= 5 ? sel[TAB_BUILD] - 5 : 0;
    int top = first - maxrows + 1; if (top < 0) top = 0;
    for (int i = top; i < ndet && i < top + maxrows; i++) {
        int yy = ly + 10 + (i - top) * lh;
        if (sel[TAB_BUILD] == 5 + i) fill(x + 8, yy - 4, w - 16, lh - 6, C_SEL);
        text(x + 26, yy + 2, F_SMALL, det[i].sel ? "[x]" : "[ ]", det[i].sel ? C_GOOD : C_DIM, 0);
        text(x + 84, yy - 2, F_ROW, det[i].name, det[i].done ? C_DIM : C_TEXT, w - 520);
        char sub[160];
        int nu = 0, nd = 0;
        for (int k = 0; k < det[i].nadd; k++) {
            char t[17]; if (!tid_of(det[i].add[k], t)) continue;
            if (t[13] == '8') nu++; else nd++;
        }
        if (nu && nd) snprintf(sub, sizeof sub, "%d update%s + %d DLC", nu, nu > 1 ? "s" : "", nd);
        else if (nu) { if (nu > 1) snprintf(sub, sizeof sub, "%d updates", nu); else snprintf(sub, sizeof sub, "1 update"); }
        else if (nd) { if (nd > 1) snprintf(sub, sizeof sub, "%d DLCs", nd); else snprintf(sub, sizeof sub, "1 DLC"); }
        else snprintf(sub, sizeof sub, "so o base");
        text_right(x + w - 240, yy + 2, F_SMALL, sub, C_DIM);
        text_right(x + w - 30, yy + 2, F_SMALL, det[i].done ? "pronto" : "novo", det[i].done ? C_GOOD : C_ACCENT);
    }
    draw_footer("A pasta / marcar jogo    X marcar todos    Y reescanear    L/R abas");
}
static void tab_settings(void) {
    int x = 90, y = 175, w = DW - 180, rh = 84;
    clamp_sel();
    char v[1300];
    for (int i = 0; i < 8; i++) {
        int ry = y + i * rh;
        if (i == sel[TAB_SETTINGS]) fill(x, ry - 8, w, rh - 6, C_SEL);
        const char *label = i == 0 ? "prod.keys padrao" : i == 1 ? "Pasta de builds" : i == 2 ? "Host (nxhost)" : i == 3 ? "Janela padrao" :
                            i == 4 ? "Fullscreen padrao" : i == 5 ? "Volume padrao" : i == 6 ? "FPS counter padrao" : "Ferramentas de build";
        text(x + 34, ry + 14, F_ROW, label, C_TEXT, 0);
        switch (i) {
            case 0: snprintf(v, sizeof v, "%s", keys_path); break;
            case 1: snprintf(v, sizeof v, "%s", builds_dir); break;
            case 2: snprintf(v, sizeof v, "%s", host_path); break;
            case 3: snprintf(v, sizeof v, "%s", WINDOWS[def_window]); break;
            case 4: snprintf(v, sizeof v, "%s", def_fullscreen ? "On" : "Off"); break;
            case 5: snprintf(v, sizeof v, "%d%%", def_volume); break;
            case 6: snprintf(v, sizeof v, "%s", def_hud ? "On" : "Off"); break;
            case 7: snprintf(v, sizeof v, "%s", tools_ok() ? "OK" : "ausentes - A instala"); break;
        }
        text_right(x + w - 40, ry + 20, F_SMALL, v, i == 7 ? (tools_ok() ? C_GOOD : C_BAD) : C_DIM);
    }
    text(x + 10, y + 8 * rh + 20, F_SMALL, "Estes padroes sao gravados no settings.ini de cada jogo no primeiro Play.", C_DIM, w - 20);
    draw_footer("A editar / alternar / instalar ferramentas    Esq/Dir ajustar    L/R abas");
}
static void tab_log(void) {
    int x = 90, y = 175, w = DW - 180;
    int lh = DH - y - 260;
    draw_log_box(x, y, w, lh, 18);
    int ry = y + lh + 20;
    clamp_sel();
    if (bld.ok && bld.nup[0]) {
        const char *n = strrchr(bld.nup, '/'); n = n ? n + 1 : bld.nup;
        text(x + 10, ry, F_SMALL, n, C_GOOD, w - 20);
        ry += 34;
    } else if (!bld.active && !bld.ok) {
        text(x + 10, ry, F_SMALL, bld.err[0] ? bld.err : "Nenhum build ainda.", bld.err[0] ? C_BAD : C_DIM, w - 20);
        ry += 34;
    }
    const char *rows[2] = {"Jogar", "Limpar log"};
    for (int i = 0; i < 2; i++) {
        int yy = ry + i * 58;
        if (i == sel[TAB_LOG]) fill(x, yy - 8, w, 50, C_SEL);
        text(x + 34, yy, F_ROW, rows[i], i == 0 ? (bld.ok ? C_GOOD : C_DIM) : C_TEXT, 0);
    }
    draw_footer("A escolher    L/R abas");
}

// ------------------------------------------------------------------ input
static int dest_active;
static void dest_open(void);
static void dest_handle(void);
static void screen_dest(void);

static void go_tab(int t) {
    tab = (t + TAB_N) % TAB_N;
    fprintf(stderr, "nxb: tab -> %s\n", TAB_NAME[tab]);
    clamp_sel(); cache_clear();
}

static void handle(void) {
    if (press_start()) { sdl.Quit(); exit(0); }
    if (press_lb()) go_tab(tab - 1);
    else if (press_rb()) go_tab(tab + 1);
    switch (tab) {
        case TAB_PLAY: {
            int n = tab_rows(TAB_PLAY);
            if (edge_up()) sel[TAB_PLAY] = (sel[TAB_PLAY] + n - 1) % n;
            if (edge_down()) sel[TAB_PLAY] = (sel[TAB_PLAY] + 1) % n;
            if (press_a()) {
                int r = sel[TAB_PLAY];
                if (r == 0 && qpaused) { cache_clear(); queue_resume(); break; }
                int i = r - (qpaused ? 1 : 0);
                if (i >= 0 && i < nprows) {
                    if (prows[i].game_i >= 0) { cache_clear(); play_game(&games[prows[i].game_i]); }
                    else {
                        snprintf(msg, sizeof msg, "Ainda na fila de recompilacao");
                        msg_until = sdl.GetTicks() + 3000;
                    }
                }
            }
            break;
        }
        case TAB_BUILD: {
            int n = tab_rows(TAB_BUILD);
            if (edge_up()) sel[TAB_BUILD] = (sel[TAB_BUILD] + n - 1) % n;
            if (edge_down()) sel[TAB_BUILD] = (sel[TAB_BUILD] + 1) % n;
            if (press_x() && ndet) {   // mark / unmark every detected game
                int all = 1;
                for (int i = 0; i < ndet; i++) if (!det[i].sel) { all = 0; break; }
                for (int i = 0; i < ndet; i++) det[i].sel = all ? 0 : 1;
            }
            if (press_y()) { detect_games(); autohost_done = 0; auto_host_queue(); snprintf(msg, sizeof msg, "%d jogo(s) detectado(s)", ndet); msg_until = sdl.GetTicks() + 3000; }
            if (press_a()) {
                int s = sel[TAB_BUILD];
                if (s == 0) pick_start(PICK_GAMES);
                else if (s == 1) pick_start(PICK_ADDONS);
                else if (s == 2) pick_start(PICK_BKEYS);
                else if (s == 3) dest_open();
                else if (s == 4) { if (bld.active) build_cancel(); else if (qpaused) queue_resume(); else if (queue_start()) cache_clear(); }
                else if (s >= 5 && s - 5 < ndet) det[s - 5].sel = !det[s - 5].sel;
            }
            break;
        }
        case TAB_SETTINGS: {
            if (edge_up()) sel[TAB_SETTINGS] = (sel[TAB_SETTINGS] + 7) % 8;
            if (edge_down()) sel[TAB_SETTINGS] = (sel[TAB_SETTINGS] + 1) % 8;
            int s = sel[TAB_SETTINGS];
            if (s == 3) { if (edge_left()) { def_window = (def_window + NWINDOWS - 1) % NWINDOWS; save_config(); } if (edge_right()) { def_window = (def_window + 1) % NWINDOWS; save_config(); } }
            else if (s == 4) { if (edge_left() || edge_right() || press_a()) { def_fullscreen = !def_fullscreen; save_config(); } }
            else if (s == 5) { if (edge_left()) { def_volume -= 5; if (def_volume < 0) def_volume = 0; save_config(); } if (edge_right()) { def_volume += 5; if (def_volume > 100) def_volume = 100; save_config(); } }
            else if (s == 6) { if (edge_left() || edge_right() || press_a()) { def_hud = !def_hud; save_config(); } }
            else if (s == 7) { if (press_a()) { cache_clear(); run_installer_ui(); cache_clear(); } }
            else if (press_a()) {
                if (s == 0) pick_start(PICK_SKEYS);
                else if (s == 1) pick_start(PICK_BUILDS);
                else if (s == 2) pick_start(PICK_HOST);
            }
            break;
        }
        case TAB_LOG: {
            if (edge_up() || edge_down()) sel[TAB_LOG] = (sel[TAB_LOG] + 1) % 2;
            if (press_a()) {
                if (sel[TAB_LOG] == 0 && bld.ok) {
                    for (int i = 0; i < ngames; i++) if (!strcmp(games[i].nup, bld.nup)) { cache_clear(); play_game(&games[i]); break; }
                } else if (sel[TAB_LOG] == 1) { bld.len = 0; bld.tail[0] = 0; bld.ok = 0; bld.err[0] = 0; cache_clear(); }
            }
            break;
        }
    }
}

// ------------------------------------------------------------------ destination menu
// "Onde salvar os jogos": the two places that matter (the user's home, a mounted SD card), plus the browser.
static int dest_active, dest_sel, dest_n;
static char dest_path[6][1024];
static char dest_label[6][200];

static void migrate_saves(const char *from, const char *to);
static int copy_file(const char *src, const char *dst);

static void dest_add(const char *path, const char *label) {
    if (dest_n >= (int)(sizeof dest_path / sizeof *dest_path)) return;
    snprintf(dest_path[dest_n], sizeof dest_path[0], "%s", path);
    snprintf(dest_label[dest_n], sizeof dest_label[0], "%s", label);
    dest_n++;
}
static void dest_open(void) {
    dest_n = 0; dest_sel = 0;
    const char *home = getenv("HOME");
    if (!home || !*home) home = "/var/home/armada";
    char p[1024], l[200];
    snprintf(p, sizeof p, "%s/peanuts-games", home);
    snprintf(l, sizeof l, "Home  (%s)", home);
    dest_add(p, l);
    // mounted SD cards and other removable media, from /proc/mounts (read-only ones are skipped)
    FILE *f = fopen("/proc/mounts", "r");
    if (f) {
        char line[1400];
        while (fgets(line, sizeof line, f)) {
            char dev[300], mnt[1000], type[80], opts[400];
            if (sscanf(line, "%299s %999s %79s %399s", dev, mnt, type, opts) != 4) continue;
            if (strncmp(mnt, "/run/media/", 11) && strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5)) continue;
            if (!strcmp(mnt, "/run/media") || !strcmp(mnt, "/media") || !strcmp(mnt, "/mnt")) continue;
            if (!strcmp(opts, "ro") || !strncmp(opts, "ro,", 3)) continue;
            snprintf(p, sizeof p, "%s/peanuts-games", mnt);
            snprintf(l, sizeof l, "SD card  (%s)", mnt);
            dest_add(p, l);
        }
        fclose(f);
    }
    dest_add("", "Outra pasta...");
    dest_active = 1;
    cache_clear();
}
static void dest_choose(void) {
    if (dest_sel < 0 || dest_sel >= dest_n) return;
    if (!dest_path[dest_sel][0]) { dest_active = 0; pick_start(PICK_BUILDS); return; }
    char old[1024]; snprintf(old, sizeof old, "%s", builds_dir);
    snprintf(builds_dir, sizeof builds_dir, "%s", dest_path[dest_sel]);
    mkdir_p(builds_dir);
    migrate_saves(old, builds_dir);   // the games built in the old layout keep their progress
    save_config();
    scan_library();
    detect_games();
    dest_active = 0;
    snprintf(msg, sizeof msg, "Jogos em %s", builds_dir);
    msg_until = sdl.GetTicks() + 5000;
    fprintf(stderr, "nxb: destino %s\n", builds_dir);
    cache_clear();
}
static void dest_handle(void) {
    if (press_b() || press_start()) { dest_active = 0; cache_clear(); return; }
    if (edge_up()) dest_sel = (dest_sel + dest_n - 1) % dest_n;
    if (edge_down()) dest_sel = (dest_sel + 1) % dest_n;
    if (press_a()) dest_choose();
}

static int copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) return 0;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return 0; }
    char buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { fclose(in); fclose(out); return 0; }
    fclose(in); fclose(out);
    return 1;
}
// The old layout keeps the save in <builds>/<titleID>; when the destination changes, the save follows.
static void migrate_saves(const char *from, const char *to) {
    if (!from[0] || !to[0] || !strcmp(from, to)) return;
    DIR *d = opendir(from);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (strlen(e->d_name) != 16) continue;
        int hex = 1;
        for (const char *q = e->d_name; *q; q++) if (!isxdigit((unsigned char)*q)) { hex = 0; break; }
        if (!hex) continue;
        char a[1500], b[1500];
        snprintf(a, sizeof a, "%s/%s", from, e->d_name);
        snprintf(b, sizeof b, "%s/%s", to, e->d_name);
        if (!is_dir(a) || is_dir(b)) continue;
        mkdir_p(b);
        DIR *s = opendir(a);
        if (!s) continue;
        struct dirent *f;
        while ((f = readdir(s))) {
            if (f->d_name[0] == '.') continue;
            char fa[1600], fb[1600];
            snprintf(fa, sizeof fa, "%s/%s", a, f->d_name);
            snprintf(fb, sizeof fb, "%s/%s", b, f->d_name);
            if (is_file(fa) && !is_file(fb)) copy_file(fa, fb);
        }
        closedir(s);
    }
    closedir(d);
    fprintf(stderr, "nxb: saves migrados de %s\n", from);
}

static void screen_dest(void) {
    fill(0, 0, DW, DH, C_BG);
    text(70, 40, F_TITLE, "Onde salvar os jogos", C_TEXT, 0);
    char cur[1200]; snprintf(cur, sizeof cur, "agora: %s", builds_dir);
    text(70, 118, F_SMALL, cur, C_DIM, DW - 140);
    int x = 90, y = 190, w = DW - 180, rh = 96;
    for (int i = 0; i < dest_n; i++) {
        int ry = y + i * rh;
        if (i == dest_sel) fill(x, ry - 6, w, rh - 4, C_SEL);
        text(x + 34, ry + 4, F_ROW, dest_label[i], dest_path[i][0] ? C_TEXT : C_DIM, w - 80);
        if (dest_path[i][0]) text(x + 34, ry + 44, F_SMALL, dest_path[i], C_DIM, w - 80);
    }
    draw_footer("A escolher    B / START cancelar");
    draw_msg();
}


static void picker_handle(void) {
    if (press_start()) { pick_active = 0; cache_clear(); return; }   // START cancels the picker
    if (edge_up()) { pick_sel--; if (pick_sel < 0) pick_sel = nent ? nent - 1 : 0; }
    if (edge_down()) { pick_sel++; if (pick_sel >= nent) pick_sel = 0; }
    if (press_a()) { pick_enter(); cache_clear(); }
    if (press_b()) {
        if (!strcmp(pick_path, "/")) { pick_active = 0; cache_clear(); return; }
        char *sl = strrchr(pick_path, '/');
        if (sl == pick_path) snprintf(pick_path, sizeof pick_path, "/"); else if (sl) *sl = 0;
        scan_pick(); cache_clear();
    }
    if (press_y()) { snprintf(pick_path, sizeof pick_path, "%s", g_src); scan_pick(); cache_clear(); }
    if (press_lb()) { snprintf(pick_path, sizeof pick_path, "/run/media/armada/SDCARD"); if (!is_dir(pick_path)) snprintf(pick_path, sizeof pick_path, "/run/media/armada"); scan_pick(); cache_clear(); }
    if (press_rb()) { snprintf(pick_path, sizeof pick_path, "/var/home/armada"); scan_pick(); cache_clear(); }
}
static void screen_pick(void) {
    fill(0, 0, DW, DH, C_BG);
    text(70, 40, F_TITLE, PICK_TITLE[pick_mode], C_TEXT, 0);
    text(70, 118, F_SMALL, pick_path, C_DIM, DW - 140);
    int x = 90, y = 165, w = DW - 180, rh = 58;
    if (pick_sel >= nent) pick_sel = nent ? nent - 1 : 0;
    if (pick_sel < pick_top) pick_top = pick_sel;
    if (pick_sel >= pick_top + 13) pick_top = pick_sel - 12;
    for (int i = pick_top; i < nent && i < pick_top + 13; i++) {
        int ry = y + (i - pick_top) * rh;
        if (i == pick_sel) fill(x, ry - 4, w, rh - 2, C_SEL);
        const char *icon = ent[i].kind == 0 ? "> " : ent[i].kind == 2 ? "* " : "  ";
        text(x + 30, ry + 6, F_ROW, icon, ent[i].kind == 2 ? C_GOOD : C_ACCENT, 0);
        int iw = text_w(F_ROW, icon);
        text(x + 30 + iw + 10, ry + 6, F_ROW, ent[i].name, ent[i].kind == 2 ? C_GOOD : C_TEXT, w - 80 - iw);
    }
    draw_footer(pick_dir_mode(pick_mode) ? "A escolher esta pasta    B subir    START cancelar    LB SD    RB Home    Y ROMS"
                                         : "A abrir / selecionar    B subir / voltar    START cancelar    LB SD    RB Home    Y ROMS");
    draw_msg();
}

static void render(void) {
    fill(0, 0, DW, DH, C_BG);
    if (dest_active) {
        screen_dest();
    } else if (pick_active) {
        screen_pick();
    } else {
        draw_tabs();
        switch (tab) {
            case TAB_PLAY: tab_play(); break;
            case TAB_BUILD: tab_build(); break;
            case TAB_SETTINGS: tab_settings(); break;
            case TAB_LOG: tab_log(); break;
        }
        draw_msg();
    }
    sdl.RenderPresent(ren);
}

// ------------------------------------------------------------------ screenshot mode
static int write_bmp(const char *path, const uint32_t *px, int w, int h, int pitch) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int row = (w * 3 + 3) & ~3;
    unsigned char *line = calloc((size_t)row, 1);
    if (!line) { fclose(f); return 0; }
    unsigned char hdr[54] = {0};
    int size = 54 + row * h;
    hdr[0] = 'B'; hdr[1] = 'M';
    memcpy(hdr + 2, &size, 4);
    int off = 54; memcpy(hdr + 10, &off, 4);
    int ih = 40; memcpy(hdr + 14, &ih, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    uint16_t planes = 1, bpp = 24;
    memcpy(hdr + 26, &planes, 2); memcpy(hdr + 28, &bpp, 2);
    int imgsz = row * h; memcpy(hdr + 34, &imgsz, 4);
    fwrite(hdr, 1, 54, f);
    for (int y = h - 1; y >= 0; y--) {
        const uint8_t *src = (const uint8_t *)px + (size_t)y * pitch;
        for (int x = 0; x < w; x++) { line[x * 3 + 0] = src[x * 4 + 0]; line[x * 3 + 1] = src[x * 4 + 1]; line[x * 3 + 2] = src[x * 4 + 2]; }
        fwrite(line, 1, (size_t)row, f);
    }
    free(line); fclose(f);
    return 1;
}
static int shot_save(const char *path) {
    render();
    int w = 0, h = 0;
    sdl.GetRendererOutputSize(ren, &w, &h);
    if (w <= 0 || h <= 0) return 0;
    uint32_t *px = malloc((size_t)w * h * 4);
    if (!px) return 0;
    int ok = sdl.RenderReadPixels(ren, NULL, 0x16362004u, px, w * 4) == 0;
    if (ok) ok = write_bmp(path, px, w, h, w * 4);
    free(px);
    return ok;
}
static void shot_setup(const char *name) {
    if (!strcmp(name, "play")) { tab = TAB_PLAY; sel[TAB_PLAY] = 0; }
    else if (!strcmp(name, "build")) {
        tab = TAB_BUILD; sel[TAB_BUILD] = 5;
        snprintf(games_dir, sizeof games_dir, "%s", g_src);
        snprintf(addons_dir, sizeof addons_dir, "%s", pjoin(g_port, "/game-smo"));
        detect_games();
        for (int i = 0; i < ndet; i++) det[i].sel = 1;
        if (ndet > 0) sel[TAB_BUILD] = 5;
    }
    else if (!strcmp(name, "settings")) { tab = TAB_SETTINGS; sel[TAB_SETTINGS] = 0; }
    else if (!strcmp(name, "log") || !strcmp(name, "log_fail")) {
        tab = TAB_LOG; sel[TAB_LOG] = 0;
        const char *demo =
            "[12:31:02] importing base + update\n"
            "[12:31:09]   base 0100000000010000 \"SUPER MARIO ODYSSEY\"\n"
            "[12:31:09]   update v393216: Update v1.4.1.nsp\n"
            "[12:31:20] .nup written: SUPER MARIO ODYSSEY [0100000000010000][v393216].nup\n"
            "[12:31:21] packing: android-pack\n"
            "[12:31:24] shaders: 1548 keys, translating\n"
            "[12:32:02]   shader 1548/1548\n"
            "[12:32:02] [ok] android-pack ready\n";
        build_append(demo, strlen(demo));
        bld.ok = strcmp(name, "log_fail") != 0;
        if (bld.ok) snprintf(bld.nup, sizeof bld.nup, "%s/SUPER MARIO ODYSSEY [0100000000010000][v393216].nup", builds_dir);
        else snprintf(bld.err, sizeof bld.err, "[RED] no base game among the inputs");
    }
    else if (!strcmp(name, "picker")) { pick_start(PICK_GAMES); }
    else if (!strcmp(name, "dest")) { tab = TAB_BUILD; sel[TAB_BUILD] = 3; dest_open(); }
    else if (!strcmp(name, "play_queue") || !strcmp(name, "play_paused")) {
        tab = TAB_PLAY; sel[TAB_PLAY] = 0;
        snprintf(games_dir, sizeof games_dir, "%s", g_src);
        detect_games();
        for (int i = 0; i < ndet && i < 2; i++) { det[i].sel = 1; det[i].done = 0; }
        qtotal = 2; qactive = 1;
        if (ndet > 0) snprintf(qapp, sizeof qapp, "%s", det[0].app);
        if (!strcmp(name, "play_paused")) { qpaused = 1; bld.active = 0; }
        else {
            bld.active = 1; bld.start = sdl.GetTicks() - 45000;
            prog_start(bld.start); prog_set(23, "importando base/romfs"); prog.eta_sec = 300;
        }
    }
    else if (!strcmp(name, "build_run")) {   // the Build tab while a queue is running (for the screenshots)
        tab = TAB_BUILD; sel[TAB_BUILD] = 4;
        snprintf(games_dir, sizeof games_dir, "%s", g_src);
        detect_games();
        for (int i = 0; i < ndet; i++) det[i].sel = 1;
        bld.active = 1; bld.start = sdl.GetTicks() - 95000;
        prog_start(bld.start); prog_set(37, "importando base/romfs"); prog.eta_sec = 408;
        qtotal = ndet > 1 ? ndet : 2;
        bld.tail[0] = 0; bld.len = 0;
        const char *demo =
            "probing 2 file(s)\n"
            "  base 0100000000010000 \"SUPER MARIO ODYSSEY\"\n"
            "  update v393216: Update v1.4.1.nsp  (chosen)\n"
            "importing into .../SUPER MARIO ODYSSEY [0100000000010000][v393216].nup\n"
            "stage: reading the game's code\n";
        build_append(demo, strlen(demo));
    }
}

// ------------------------------------------------------------------ tools installer
// The AppImage is read-only: the tools live under PEANUTS_ROOT. The first run finds the package (next to the
// AppImage, on an SD card, in ~/Downloads) or downloads it, then extracts it — with a progress screen.
#ifndef TOOLS_URL_DEFAULT
#define TOOLS_URL_DEFAULT "https://github.com/LanMath1/peanuts-native-arm-downloads/releases/download/v0.1.0/peanuts-tools.tar.zst"
#endif

static struct {
    int active, extracting, downloaded, failed;
    pid_t pid; int fd;
    uint64_t total, done;
    char msg[300];
    char pkg[1400];
    char logpath[1400];
    FILE *logf;
    char err[700];
} inst;

static void inst_find_pkg(void) {
    inst.pkg[0] = 0;
    if (getenv("NXB_FORCE_DOWNLOAD")) return;   // test the download path even with a package nearby
    const char *env = getenv("NXB_TOOLS_PKG");
    if (env && is_file(env)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", env); return; }
    char c[1500];
    snprintf(c, sizeof c, "%s/tools.tar.zst", g_app);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    const char *ai = getenv("APPIMAGE");
    if (ai) {
        char d[1300]; snprintf(d, sizeof d, "%s", ai);
        char *sl = strrchr(d, '/');
        if (sl) { *sl = 0; snprintf(d, sizeof d, "%s/peanuts-tools.tar.zst", d); if (is_file(d)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", d); return; } }
    }
    const char *home = getenv("HOME"); if (!home) home = "/var/home/armada";
    snprintf(c, sizeof c, "%s/peanuts-tools.tar.zst", home);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    snprintf(c, sizeof c, "%s/Downloads/peanuts-tools.tar.zst", home);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    snprintf(c, sizeof c, "/var/home/armada/Workspace/peanuts-tools.tar.zst");
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    DIR *u = opendir("/run/media");
    if (!u) return;
    struct dirent *eu;
    while ((eu = readdir(u))) {
        if (eu->d_name[0] == '.') continue;
        char base[1200]; snprintf(base, sizeof base, "/run/media/%s", eu->d_name);
        DIR *m = opendir(base);
        if (!m) continue;
        struct dirent *em;
        while ((em = readdir(m))) {
            if (em->d_name[0] == '.') continue;
            snprintf(c, sizeof c, "%s/%s/peanuts-tools.tar.zst", base, em->d_name);
            if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); closedir(m); closedir(u); return; }
        }
        closedir(m);
    }
    closedir(u);
}

static int inst_extract(void) {
    mkdir_p(g_app);
    int pfd[2];
    if (pipe(pfd)) return 0;
    pid_t p = fork();
    if (p == 0) {
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        execlp("sh", "sh", "-c",
               "tar --zstd -xf \"$1\" -C \"$2\" || zstd -dc \"$1\" | tar -xf - -C \"$2\"",
               "sh", inst.pkg, g_app, (char *)NULL);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); return 0; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    inst.pid = p; inst.fd = pfd[0]; inst.active = 1; inst.extracting = 1;
    snprintf(inst.msg, sizeof inst.msg, "extraindo as ferramentas (1,9 GB)");
    fprintf(stderr, "nxb: extraindo %s em %s\n", inst.pkg, g_app);
    return 1;
}

static void inst_read_err(void) {
    inst.err[0] = 0;
    FILE *f = fopen(inst.logpath, "r");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    long start = sz > 600 ? sz - 600 : 0;
    fseek(f, start, SEEK_SET);
    size_t n = fread(inst.err, 1, sizeof inst.err - 1, f);
    inst.err[n] = 0;
    fclose(f);
    for (char *p = inst.err; *p; p++) if (*p == '\r' || *p == '\n') *p = ' ';
}

static int inst_start(void) {
    memset(&inst, 0, sizeof inst);
    mkdir_p(g_app);
    if (!is_dir(g_app) || access(g_app, W_OK) != 0) {
        inst.failed = 1;
        snprintf(inst.msg, sizeof inst.msg, "sem permissao para gravar em %s", g_app);
        snprintf(inst.err, sizeof inst.err,
                 "a pasta existe mas nao aceita escrita; remova-a (ou rode o AppImage como o dono) e tente de novo");
        inst.logpath[0] = 0;
        return 1;
    }
    snprintf(inst.logpath, sizeof inst.logpath, "%s/install.log", g_app);
    inst.logf = fopen(inst.logpath, "w");
    if (inst.logf) { fprintf(inst.logf, "nxb: instalando as ferramentas em %s\n", g_app); fflush(inst.logf); }
    inst_find_pkg();
    if (inst.pkg[0]) {
        if (!strncmp(inst.pkg, g_app, strlen(g_app))) inst.downloaded = 1;   // remove it after extracting
        return inst_extract();
    }
    const char *url = getenv("PEANUTS_TOOLS_URL");
    if (!url || !*url) url = TOOLS_URL_DEFAULT;
    snprintf(inst.pkg, sizeof inst.pkg, "%s/tools.tar.zst", g_app);
    char cmd[2600];
    snprintf(cmd, sizeof cmd,
             "curl -sIL '%s' 2>/dev/null | tr -d '\\r' | awk 'tolower($1)==\"content-length:\"{v=$2} END{print v}'", url);
    FILE *pp = popen(cmd, "r");
    if (pp) { char line[64] = ""; if (fgets(line, sizeof line, pp)) inst.total = strtoull(line, NULL, 10); pclose(pp); }
    char part[1500]; snprintf(part, sizeof part, "%s.part", inst.pkg);
    unlink(part);
    int pfd[2];
    if (pipe(pfd)) return 0;
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0);
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        execlp("sh", "sh", "-c",
               "u=\"$1\"; o=\"$2\"; "
               "if command -v curl >/dev/null 2>&1; then curl -L --fail --retry 3 --retry-delay 3 -sS -o \"$o\" \"$u\" && exit 0; fi; "
               "if command -v wget >/dev/null 2>&1; then wget -q --tries=3 --timeout=30 -O \"$o\" \"$u\" && exit 0; fi; "
               "if command -v python3 >/dev/null 2>&1; then python3 -c \"import sys,urllib.request; urllib.request.urlretrieve(sys.argv[1],sys.argv[2])\" \"$u\" \"$o\" && exit 0; fi; "
               "echo 'sem curl, wget ou python3 para baixar as ferramentas'; exit 127",
               "sh", url, part, (char *)NULL);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); return 0; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    inst.pid = p; inst.fd = pfd[0]; inst.active = 1; inst.extracting = 0; inst.downloaded = 1;
    snprintf(inst.msg, sizeof inst.msg, "baixando as ferramentas");
    fprintf(stderr, "nxb: baixando %s\n", url);
    return 1;
}

static void inst_pump(void) {
    if (!inst.active) return;
    char buf[4096];
    ssize_t n;
    while ((n = read(inst.fd, buf, sizeof buf - 1)) > 0) {
        buf[n] = 0;
        if (inst.logf) { fwrite(buf, 1, (size_t)n, inst.logf); fflush(inst.logf); }
    }
    int st = 0;
    if (waitpid(inst.pid, &st, WNOHANG) == inst.pid) {
        close(inst.fd); inst.fd = -1;
        int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
        if (inst.extracting) {
            if (inst.logf) { fclose(inst.logf); inst.logf = NULL; }
            inst.active = 0;
            if (ok) {
                if (inst.downloaded) unlink(inst.pkg);   // the 441 MB package is not needed after extracting
                snprintf(inst.msg, sizeof inst.msg, "ferramentas instaladas");
            } else {
                inst.failed = 1;
                inst_read_err();
                snprintf(inst.msg, sizeof inst.msg, "falhou ao extrair as ferramentas");
            }
            return;
        }
        if (ok) {
            char part[1500]; snprintf(part, sizeof part, "%s.part", inst.pkg);
            rename(part, inst.pkg);
            if (!inst_extract()) {
                if (inst.logf) { fclose(inst.logf); inst.logf = NULL; }
                inst.active = 0;
                inst.failed = 1;
                snprintf(inst.msg, sizeof inst.msg, "falhou ao extrair as ferramentas");
            }
        } else {
            if (inst.logf) { fclose(inst.logf); inst.logf = NULL; }
            inst.active = 0;
            inst.failed = 1;
            inst_read_err();
            snprintf(inst.msg, sizeof inst.msg, "falhou o download das ferramentas");
        }
        return;
    }
    if (!inst.extracting) {
        char part[1500]; snprintf(part, sizeof part, "%s.part", inst.pkg);
        struct stat stt;
        if (stat(part, &stt) == 0 && stt.st_size > 0) inst.done = (uint64_t)stt.st_size;
    }
}
static int inst_pct(void) {
    if (inst.extracting || inst.total == 0) return -1;
    int p = (int)(100.0 * (double)inst.done / (double)inst.total);
    return p > 99 ? 99 : (p < 0 ? 0 : p);
}
static void screen_install(void) {
    fill(0, 0, DW, DH, C_BG);
    text(90, 150, F_TITLE, "Preparando o app", C_TEXT, 0);
    text(90, 240, F_ROW, inst.msg, C_TEXT, DW - 180);
    int p = inst_pct();
    int bx = 90, bw = DW - 180, by = 330, bh = 20;
    fill(bx, by, bw, bh, C_HEAD);
    if (p >= 0) fill(bx, by, (int)((double)bw * p / 100.0), bh, C_ACCENT);
    else if (inst.active) {                     // extracting: a segment moving across the bar
        int seg = bw / 4;
        int pos = (int)((sdl.GetTicks() / 8) % (uint32_t)(bw + seg)) - seg;
        int x0 = bx + pos; if (x0 < bx) x0 = bx;
        int w0 = seg; if (x0 + w0 > bx + bw) w0 = bx + bw - x0;
        if (w0 > 0) fill(x0, by, w0, bh, C_ACCENT);
    }
    frame(bx, by, bw, bh, C_LINE);
    char s[200];
    if (p >= 0) snprintf(s, sizeof s, "%d%%   %llu / %llu MB", p,
                         (unsigned long long)(inst.done >> 20), (unsigned long long)(inst.total >> 20));
    else snprintf(s, sizeof s, "isto pode levar alguns minutos...");
    text(bx, by + 34, F_SMALL, s, C_DIM, bw);
    char foot[400];
    snprintf(foot, sizeof foot, "as ferramentas ficam em %s (nxb %s)", g_app, NXB_VERSION);
    text(bx, by + 66, F_TINY, foot, C_DIM, bw);
    fill(0, DH - 3, DW, 3, C_ACCENT);
}

static void screen_install_failed(void) {
    fill(0, 0, DW, DH, C_BG);
    text(90, 120, F_TITLE, "Nao consegui instalar as ferramentas", C_BAD, 0);
    text(90, 210, F_ROW, inst.msg, C_TEXT, DW - 180);
    text(90, 270, F_SMALL, "Motivo:", C_DIM, 0);
    size_t len = strlen(inst.err);
    const char *tail = len > 150 ? inst.err + (len - 150) : inst.err;
    text(90, 305, F_SMALL, tail[0] ? tail : "(sem detalhes)", C_TEXT, DW - 180);
    text(90, 390, F_SMALL, "Se o console nao tem internet, coloque peanuts-tools.tar.zst", C_DIM, DW - 180);
    text(90, 425, F_SMALL, "ao lado do AppImage (ou num SD) e tente de novo.", C_DIM, DW - 180);
    text(90, 540, F_ROW, "A: tentar de novo        B: continuar sem as ferramentas", C_TEXT, 0);
    if (inst.logpath[0]) {
        char l[1500];
        snprintf(l, sizeof l, "log completo: %s", inst.logpath);
        text(90, 600, F_TINY, l, C_DIM, DW - 180);
    }
    fill(0, DH - 3, DW, 3, C_BAD);
}

// The installer screen loop: progress, then the error screen with retry (A) or skip (B). Shared by the first
// launch and the "Ferramentas de build" row in Settings.
static void run_installer_ui(void) {
    if (!inst_start()) {
        inst.failed = 1;
        snprintf(inst.msg, sizeof inst.msg, "nao consegui iniciar a instalacao");
    }
    int skip = 0;
    while (!skip) {
        if (inst.active) {
            inst_pump();
            screen_install();
            SDL_Event ev;
            while (sdl.PollEvent(&ev)) if (ev.type == SDL_QUIT) { sdl.Quit(); exit(0); }
        } else if (inst.failed) {
            screen_install_failed();
            int retry = 0;
            SDL_Event ev;
            while (sdl.PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) { sdl.Quit(); exit(0); }
                if (ev.type == SDL_KEYDOWN) {
                    if (ev.key.sym == SDLK_RETURN || ev.key.sym == SDLK_SPACE) retry = 1;
                    else if (ev.key.sym == SDLK_ESCAPE) skip = 1;
                }
            }
            poll_pad();
            if (cur.a && !prev.a) retry = 1;
            if (cur.b && !prev.b) skip = 1;
            if (retry) {
                fprintf(stderr, "nxb: tentando instalar de novo\n");
                if (!inst_start()) {
                    inst.failed = 1;
                    snprintf(inst.msg, sizeof inst.msg, "nao consegui iniciar a instalacao");
                }
                continue;
            }
        } else break;
        sdl.RenderPresent(ren);
        sdl.Delay(50);
    }
    if (tools_ok()) {
        snprintf(msg, sizeof msg, "Ferramentas instaladas em %s", g_app);
        msg_until = sdl.GetTicks() + 6000;
        fprintf(stderr, "nxb: ferramentas instaladas em %s\n", g_app);
    } else {
        snprintf(msg, sizeof msg, "Ferramentas nao instaladas (log em %s)", inst.logpath[0] ? inst.logpath : g_app);
        msg_until = sdl.GetTicks() + 8000;
        fprintf(stderr, "nxb: ferramentas nao instaladas (log %s)\n", inst.logpath[0] ? inst.logpath : g_app);
    }
}

// ------------------------------------------------------------------ main
int main(int argc, char **argv) {
    paths_init();
    snprintf(keys_path, sizeof keys_path, "%s", g_keys);
    snprintf(build_keys, sizeof build_keys, "%s", g_keys);
    snprintf(builds_dir, sizeof builds_dir, "%s", g_default_builds);
    snprintf(host_path, sizeof host_path, "%s", g_host);
    snprintf(games_dir, sizeof games_dir, "%s", g_src);
    // --install-test [root]: download/extract the tools with no window (CI / SSH test)
    if (argc >= 2 && !strcmp(argv[1], "--install-test")) {
        if (argc >= 3) { setenv("PEANUTS_ROOT", argv[2], 1); paths_init(); }
        if (tools_ok()) { fprintf(stderr, "nxb: ferramentas ja instaladas em %s\n", g_app); return 0; }
        if (!inst_start()) { fprintf(stderr, "nxb: nao conseguiu iniciar a instalacao\n"); return 1; }
        int last = -2;
        while (inst.active) {
            inst_pump();
            int p = inst_pct();
            if (p != last) {
                if (p >= 0)
                    fprintf(stderr, "nxb: %s %d%% (%llu/%llu MB)\n", inst.msg, p,
                            (unsigned long long)(inst.done >> 20), (unsigned long long)(inst.total >> 20));
                else
                    fprintf(stderr, "nxb: %s\n", inst.msg);
                last = p;
            }
            usleep(200000);
        }
        int ok = tools_ok();
        if (!ok) fprintf(stderr, "nxb: motivo: %s\n", inst.err[0] ? inst.err : "(sem detalhes)");
        fprintf(stderr, "nxb: instalacao %s em %s\n", ok ? "ok" : "FALHOU", g_app);
        return ok ? 0 : 1;
    }
    if (!sdl_load()) return 1;
    // --prog-test: the progress parser on sample lines (no window needed)
    if (argc >= 2 && !strcmp(argv[1], "--prog-test")) {
        prog_start(0);
        const char *lines[] = {
            "  [   0.1s] probe                         0 / 0 MiB",
            "  [   5.2s] base/romfs                 1024 / 5500 MiB",
            "  [  40.1s] base/romfs                 5500 / 5500 MiB",
            "importing into /x/game.nup",
            "stage: reading the game's code",
            "stage: making the game data: 123 of 456 MB",
            "progress 620 1548 translating",
            "stage: translating the shaders",
            NULL };
        for (int i = 0; lines[i]; i++) { int noise = prog_line(lines[i]); printf("%3d%%  %-38s  %s\n", prog.pct, prog.stage, noise ? "(progress)" : ""); }
        prog.start = sdl.GetTicks() - 60000;
        prog_tick(sdl.GetTicks());
        char eta[64]; fmt_eta(prog.eta_sec, eta, sizeof eta);
        printf("60s de build em %d%% -> restam %s\n", prog.pct, eta);
        return 0;
    }
    if (sdl.Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", sdl.GetError());
        return 1;
    }
    // A real fullscreen window (EWMH _NET_WM_STATE_FULLSCREEN): that is what makes gamescope/Steam hand the
    // screen over to the app in Game Mode, exactly like the game's own window. The plain window is the fallback.
    win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_SHOWN);
    if (!win) win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN);
    if (!win) win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_SHOWN);
    if (!win) { fprintf(stderr, "CreateWindow: %s\n", sdl.GetError()); return 1; }
    if (sdl.RaiseWindow) sdl.RaiseWindow(win);
    if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
    x11_init(win);
    ren = sdl.CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = sdl.CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "CreateRenderer: %s\n", sdl.GetError()); return 1; }
    sdl.RenderSetLogicalSize(ren, 1920, 1080);
    DW = 1920; DH = 1080;
    {
        int ow = 0, oh = 0; sdl.GetRendererOutputSize(ren, &ow, &oh);
        fprintf(stderr, "nxb: video=%s renderer=%p window=%p output %dx%d DISPLAY=%s WAYLAND=%s\n",
                sdl.GetCurrentVideoDriver ? sdl.GetCurrentVideoDriver() : "?",
                (void *)ren, (void *)win, ow, oh,
                getenv("DISPLAY") ? getenv("DISPLAY") : "-", getenv("WAYLAND_DISPLAY") ? getenv("WAYLAND_DISPLAY") : "-");
    }
    if (sdl.TTF_Init() != 0) { fprintf(stderr, "TTF_Init: %s\n", sdl.GetError()); return 1; }
    font_file[0] = 0;
    const char *envf = getenv("DM_SHARED_FONT");
    if (envf && is_file(envf)) snprintf(font_file, sizeof font_file, "%s", envf);
    for (size_t i = 0; !font_file[0] && i < sizeof font_paths / sizeof *font_paths; i++) if (is_file(font_paths[i])) snprintf(font_file, sizeof font_file, "%s", font_paths[i]);
    if (!font_file[0]) { fprintf(stderr, "no TTF font\n"); return 1; }
    for (int i = 0; i < 5; i++) fonts[i] = sdl.TTF_OpenFont(font_file, font_sizes[i]);
    // First run (or a machine without the Workspace): install the tools, with a progress screen.
    const char *proot = getenv("PEANUTS_ROOT");
    if ((!proot || !*proot) && getenv("APPIMAGE")) {
        const char *home = getenv("HOME");
        if (home && *home) {
            char d[1200];
            snprintf(d, sizeof d, "%s/.local/share/peanuts", home);
            setenv("PEANUTS_ROOT", d, 1);
            paths_init();
            proot = getenv("PEANUTS_ROOT");
            fprintf(stderr, "nxb: PEANUTS_ROOT padrao %s\n", d);
        }
    }
    fprintf(stderr, "nxb: %s root=%s repo=%s python=%s tools_ok=%d pkg=%s\n",
            NXB_VERSION, proot ? proot : "-", g_repo, g_python, tools_ok(),
            getenv("NXB_TOOLS_PKG") ? getenv("NXB_TOOLS_PKG") : "-");
    if (proot && *proot && !tools_ok() && !getenv("NXB_NO_TOOLS")) {
        fprintf(stderr, "nxb: ferramentas ausentes, instalando\n");
        run_installer_ui();
    }
    load_config();
    mkdir_p(builds_dir);
    scan_library();
    detect_games();
    auto_host_queue();
    fprintf(stderr, "nxb: font %s, %d build(s), %d jogo(s) na pasta\n", font_file, ngames, ndet);
    if (argc >= 4 && !strcmp(argv[1], "--shot")) {
        shot_setup(argv[2]);
        int ok = shot_save(argv[3]);
        fprintf(stderr, "nxb: shot %s: %s\n", argv[3], ok ? "ok" : "failed");
        return ok ? 0 : 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "--build-test")) {
        snprintf(base_file, sizeof base_file, "%s", argv[2]);
        for (int i = 3; i < argc && upd_n < (int)(sizeof upd_sel / sizeof *upd_sel); i++) snprintf(upd_sel[upd_n++], sizeof upd_sel[0], "%s", argv[i]);
        setenv("NXB_DRY", "1", 1);
        if (!build_start()) { fprintf(stderr, "nxb: build not started\n"); return 1; }
        while (bld.active) { build_pump(); sdl.Delay(50); }
        fprintf(stderr, "%s\n", bld.tail);
        fprintf(stderr, "nxb: build-test ok=%d err=%s\n", bld.ok, bld.err);
        return bld.ok ? 0 : 1;
    }
    // --build-real <base.nsp> [updates...]: a real build, no UI (CI / the AppImage test)
    if (argc >= 3 && !strcmp(argv[1], "--build-real")) {
        snprintf(base_file, sizeof base_file, "%s", argv[2]);
        for (int i = 3; i < argc && upd_n < (int)(sizeof upd_sel / sizeof *upd_sel); i++) snprintf(upd_sel[upd_n++], sizeof upd_sel[0], "%s", argv[i]);
        if (!build_start()) { fprintf(stderr, "nxb: build not started: %s\n", msg); return 1; }
        while (bld.active) { build_pump(); sdl.Delay(50); }
        fprintf(stderr, "nxb: build-real ok=%d err=%s nup=%s\n", bld.ok, bld.err, bld.nup);
        return bld.ok ? 0 : 1;
    }
    // --queue-test <games folder> [addons folder]: dry-run the whole detected queue
    if (argc >= 3 && !strcmp(argv[1], "--queue-test")) {
        snprintf(games_dir, sizeof games_dir, "%s", argv[2]);
        if (argc >= 4) snprintf(addons_dir, sizeof addons_dir, "%s", argv[3]);
        detect_games();
        fprintf(stderr, "nxb: %d jogo(s) detectado(s)\n", ndet);
        for (int i = 0; i < ndet; i++) { det[i].sel = 1; fprintf(stderr, "  %s  %s  (%d addon)\n", det[i].tid, det[i].name, det[i].nadd); }
        setenv("NXB_DRY", "1", 1);
        if (!queue_start()) { fprintf(stderr, "nxb: queue not started: %s\n", msg); return 1; }
        while (bld.active || qactive) { build_pump(); sdl.Delay(50); }
        fprintf(stderr, "nxb: fila ok=%d err=%s\n", bld.ok, bld.err);
        return bld.ok ? 0 : 1;
    }
    // --finish-test <incoming dir>: exercise the move into <builds>/<Game Name>/ (used to check the layout)
    if (argc >= 3 && !strcmp(argv[1], "--finish-test")) {
        snprintf(bld.inc, sizeof bld.inc, "%s", argv[2]);
        build_finish_output();
        fprintf(stderr, "nxb: finish-test -> %s\n", bld.nup);
        return bld.nup[0] ? 0 : 1;
    }

    int running = 1;
    uint32_t last_build_render = 0, last_focus_check = 0, last_pad_check = 0;
    while (running) {
        SDL_Event e;
        while (sdl.PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_WINDOWEVENT) {
                if (e.win.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    fprintf(stderr, "nxb: window focus lost\n");
                    k_up = k_down = k_left = k_right = k_a = k_b = k_start = k_rb = 0;
                } else if (e.win.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                    fprintf(stderr, "nxb: window focus gained\n");
                } else if (e.win.event == SDL_WINDOWEVENT_CLOSE) {
                    running = 0;
                }
            }
            else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                fprintf(stderr, "nxb: controller removed\n");
                if (pad) { sdl.GameControllerClose(pad); pad = NULL; }
            }
            else if (e.type == SDL_CONTROLLERDEVICEADDED) {
                fprintf(stderr, "nxb: controller added\n");
                pad_open();
            }
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                int down = e.type == SDL_KEYDOWN, s = (int)e.key.sym;
                if (s == SDLK_UP || s == 'w' || s == 'W') k_up = down;
                else if (s == SDLK_DOWN || s == 's' || s == 'S') k_down = down;
                else if (s == SDLK_LEFT || s == 'a' || s == 'A') k_left = down;
                else if (s == SDLK_RIGHT || s == 'd' || s == 'D') k_right = down;
                else if (s == SDLK_RETURN || s == SDLK_SPACE) k_a = down;
                else if (s == SDLK_ESCAPE || s == SDLK_BACKSPACE) k_b = down;
                else if (s == SDLK_TAB) k_rb = down;
                else if (s == 'q' || s == 'Q') k_start = down;   // keyboard stand-in for START
                if (down) fprintf(stderr, "nxb: key %d\n", s);
            }
        }
        // A pad that was unplugged/re-created (InputPlumber does that) must be reopened, not used half-dead.
        uint32_t now = sdl.GetTicks();
        if (now - last_pad_check > 2000) {
            last_pad_check = now;
            if (pad && sdl.GameControllerGetAttached && !sdl.GameControllerGetAttached(pad)) {
                fprintf(stderr, "nxb: pad detached, reopening\n");
                sdl.GameControllerClose(pad); pad = NULL; pad_retry = 0;
            }
        }
        // Nobody has the keyboard inside SDL: the focus flip gamescope does for the Steam overlay. Resync.
        if (now - last_focus_check > 2500) {
            last_focus_check = now;
            if (sdl.GetKeyboardFocus && !sdl.GetKeyboardFocus()) {
                fprintf(stderr, "nxb: no keyboard focus, resyncing\n");
                if (sdl.RaiseWindow) sdl.RaiseWindow(win);
                if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
                x11_refocus();
            }
        }
        poll_pad();
        if (bld.active) build_pump();
        keys_merge(&cur);   // the keyboard works in the tabs and in the picker alike
        if (dest_active) { dest_handle(); }
        else if (pick_active) { picker_handle(); }
        else handle();
        now = sdl.GetTicks();
        if (tab != TAB_BUILD || now - last_build_render > 180) {
            last_build_render = now; render();
            static int first;
            if (!first) {
                first = 1;
                if (sdl.RaiseWindow) sdl.RaiseWindow(win);
                if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
                fprintf(stderr, "nxb: first frame drawn\n");
            }
        }
        sdl.Delay(8);
    }
    cache_clear();
    for (int i = 0; i < 5; i++) if (fonts[i]) sdl.TTF_CloseFont(fonts[i]);
    sdl.TTF_Quit();
    sdl.DestroyRenderer(ren);
    sdl.DestroyWindow(win);
    sdl.Quit();
    return 0;
}
