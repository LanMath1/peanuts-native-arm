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
#include <math.h>
#include <pwd.h>
#include <sys/statvfs.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define NXB_VERSION "0.2.10"
#define UPD_API "https://api.github.com/repos/LanMath1/peanuts-native-arm/releases/latest"   // the app's releases: ui.c (upd_check), and run.sh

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
    struct { uint32_t type, timestamp, windowID, which, state; int32_t x, y, xrel, yrel; } motion;
    struct { uint32_t type, timestamp, windowID, which; uint8_t button, state, clicks, p1; int32_t x, y; } button;
    struct { uint32_t type, timestamp, windowID, which; int32_t x, y; uint32_t direction; } wheel;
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
#define SDL_MOUSEMOTION 0x400u       // the touchscreen too: SDL makes mouse events of touches (in the renderer's 1920x1080, RenderSetLogicalSize)
#define SDL_MOUSEBUTTONDOWN 0x401u
#define SDL_MOUSEBUTTONUP 0x402u
#define SDL_MOUSEWHEEL 0x403u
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
    int (*GameControllerGetType)(SDL_GameController *); uint16_t (*GameControllerGetVendor)(SDL_GameController *), (*GameControllerGetProduct)(SDL_GameController *);   // optional (SDL 2.0.12 / 2.0.6)
    int (*TTF_Init)(void); void (*TTF_Quit)(void); TTF_Font *(*TTF_OpenFont)(const char *, int);
    void (*TTF_CloseFont)(TTF_Font *); SDL_Surface *(*TTF_RenderUTF8_Blended)(TTF_Font *, const char *, SDL_Color);
    int (*TTF_SizeUTF8)(TTF_Font *, const char *, int *, int *);
    // the interface's extras (ui.c), each optional: blending and images
    int (*SetRenderDrawBlendMode)(SDL_Renderer *, int); int (*SetTextureBlendMode)(SDL_Texture *, int);
    int (*SetTextureAlphaMod)(SDL_Texture *, uint8_t);
    SDL_Surface *(*CreateRGBSurfaceWithFormatFrom)(void *, int, int, int, int, uint32_t);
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
    *(void **)(&sdl.GameControllerGetType) = dlsym(sdl.lib, "SDL_GameControllerGetType");
    *(void **)(&sdl.GameControllerGetVendor) = dlsym(sdl.lib, "SDL_GameControllerGetVendor");
    *(void **)(&sdl.GameControllerGetProduct) = dlsym(sdl.lib, "SDL_GameControllerGetProduct");
    *(void **)(&sdl.SetRenderDrawBlendMode) = dlsym(sdl.lib, "SDL_SetRenderDrawBlendMode");
    *(void **)(&sdl.SetTextureBlendMode) = dlsym(sdl.lib, "SDL_SetTextureBlendMode");
    *(void **)(&sdl.SetTextureAlphaMod) = dlsym(sdl.lib, "SDL_SetTextureAlphaMod");
    *(void **)(&sdl.CreateRGBSurfaceWithFormatFrom) = dlsym(sdl.lib, "SDL_CreateRGBSurfaceWithFormatFrom");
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

// The display going away (Steam closes the app: gamescope drops its X connection) ends nxb here, at once and cleanly. Without a handler of our own
// Xlib's default one went through Steam's overlay (gameoverlayrenderer.so hooks it), which called a null pointer: a core dump at every exit
static int x11_io_gone(void *dpy) { (void)dpy; fprintf(stderr, "nxb: the display closed: exiting\n"); _exit(0); return 0; }
static void x11_io_gone_exit(void *dpy, void *data) { (void)dpy; (void)data; _exit(0); }
// A request X refuses (the focus asked for a window that is not on the screen yet): Xlib's default handler ends the program, for a thing that is tried again 2.5 s later
static int x11_refused(void *dpy, void *ev) { (void)dpy; (void)ev; fprintf(stderr, "nxb: X11 refused a request\n"); return 0; }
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
        void *(*seth)(int (*)(void *)) = (void *(*)(int (*)(void *)))dlsym(lib, "XSetIOErrorHandler");
        if (seth) seth(x11_io_gone);
        void (*setx)(void *, void (*)(void *, void *), void *) = (void (*)(void *, void (*)(void *, void *), void *))dlsym(lib, "XSetIOErrorExitHandler");
        if (setx) setx(xdpy, x11_io_gone_exit, NULL);   // libX11 1.7 and later: called instead of exit() after the handler
        void *(*sete)(int (*)(void *, void *)) = (void *(*)(int (*)(void *, void *)))dlsym(lib, "XSetErrorHandler");
        if (sete) sete(x11_refused);
    }
    fprintf(stderr, "nxb: X11 window 0x%lx\n", xwin);
}
static void x11_refocus(SDL_Window *w) {
    if (!xdpy || !xwin || !pXSetInputFocus || !pXSync) return;
    wminfo_t info; memset(&info, 0, sizeof info); info.version.major = 2;   // SDL can make the window again (a new renderer): its number now
    if (sdl.GetWindowWMInfo(w, &info) == 1 && info.window) xwin = info.window;
    pXSetInputFocus(xdpy, 0 /* None */, 2 /* RevertToParent */, 0 /* CurrentTime */);
    pXSync(xdpy, 0);
    pXSetInputFocus(xdpy, xwin, 2, 0);
    pXSync(xdpy, 0);
    fprintf(stderr, "nxb: focus resynced\n");
}

// ------------------------------------------------------------------ paths and settings
// Every path is found at run time, so the same binary works on any distribution and any user:
//   root  = $PEANUTS_ROOT, else the first folder above this executable that holds peanuts-native/,
//           else $XDG_DATA_HOME/peanuts (~/.local/share/peanuts, where the AppImage installs the tools)
//   app   = the folder of nxb.ini and the default builds: the root under PEANUTS_ROOT (AppImage), else the
//           executable's own folder
//   tools = <root>/peanuts-port when it has them (the bundled toolchain), else the system's (PATH, ~/.dotnet)
static int is_file(const char *p);
static int is_dir(const char *p);
static char g_root[1024], g_exe_dir[1024], g_home[1024];
static char g_app[1024], g_repo[1100], g_port[1100];
static char g_pysite[1300];   // the toolchain env's site-packages, used with the system's python when the env's own link does not run (see the python lookup)
static char g_python[1200], g_builder[1200], g_host[1200], g_hostbuild[1200], g_config[1100], g_default_builds[1100];
static char g_dotnet[1200];   // the dotnet executable ("" = none found)
static char g_keys[1200], g_src[1100];

static int is_exec(const char *p) { return is_file(p) && access(p, X_OK) == 0; }
// the first PATH entry that holds an executable <name>
static int which(const char *name, char *out, size_t n) {
    const char *path = getenv("PATH");
    if (!path || !*path) path = "/usr/local/bin:/usr/bin:/bin";
    char buf[4096]; snprintf(buf, sizeof buf, "%s", path);
    for (char *save = NULL, *d = strtok_r(buf, ":", &save); d; d = strtok_r(NULL, ":", &save)) {
        snprintf(out, n, "%s/%s", *d ? d : ".", name);
        if (is_exec(out)) return 1;
    }
    out[0] = 0;
    return 0;
}
static int root_ok(const char *r) {
    char p[1300]; snprintf(p, sizeof p, "%s/peanuts-native/scripts/peanuts_build.py", r);
    return is_file(p);
}
// a prod.keys the user keeps somewhere usual (they pick another one in Settings / Build)
static int find_keys_in(const char *dir, int depth, char *out, size_t n) {
    if (!dir[0] || depth > 3) return 0;
    char p[1400]; snprintf(p, sizeof p, "%s/prod.keys", dir);
    if (is_file(p)) { snprintf(out, n, "%s", p); return 1; }
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e; int hit = 0;
    while (!hit && (e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (is_dir(p)) hit = find_keys_in(p, depth + 1, out, n);
    }
    closedir(d);
    return hit;
}

static void paths_init(void) {
    const char *home = getenv("HOME");
    if (!home || !*home) { struct passwd *pw = getpwuid(getuid()); home = pw && pw->pw_dir ? pw->pw_dir : "/tmp"; }
    snprintf(g_home, sizeof g_home, "%s", home);
    char self[1024]; ssize_t sn = readlink("/proc/self/exe", self, sizeof self - 1);
    if (sn > 0) { self[sn] = 0; char *sl = strrchr(self, '/'); if (sl) *sl = 0; snprintf(g_exe_dir, sizeof g_exe_dir, "%s", self); }
    else if (!getcwd(g_exe_dir, sizeof g_exe_dir)) snprintf(g_exe_dir, sizeof g_exe_dir, ".");

    const char *root = getenv("PEANUTS_ROOT");
    g_root[0] = 0;
    if (root && *root) snprintf(g_root, sizeof g_root, "%s", root);
    else {
        char d[1024]; snprintf(d, sizeof d, "%s", g_exe_dir);
        for (int up = 0; up < 4 && d[0]; up++) {
            if (root_ok(d)) { snprintf(g_root, sizeof g_root, "%s", d); break; }
            char *sl = strrchr(d, '/');
            if (!sl || sl == d) break;
            *sl = 0;
        }
        if (!g_root[0]) {
            const char *xdg = getenv("XDG_DATA_HOME");
            if (xdg && *xdg) snprintf(g_root, sizeof g_root, "%s/peanuts", xdg);
            else snprintf(g_root, sizeof g_root, "%s/.local/share/peanuts", g_home);
        }
    }
    snprintf(g_repo, sizeof g_repo, "%s/peanuts-native", g_root);
    snprintf(g_port, sizeof g_port, "%s/peanuts-port", g_root);
    snprintf(g_app, sizeof g_app, "%s", (root && *root) ? g_root : g_exe_dir);

    // python: the toolchain's env, else PEANUTS_PYTHON, else the system's python3
    g_pysite[0] = 0;
    snprintf(g_python, sizeof g_python, "%s/env/bin/python", g_port);
    if (!is_exec(g_python)) {
        const char *pp = getenv("PEANUTS_PYTHON");
        if (pp && is_exec(pp)) snprintf(g_python, sizeof g_python, "%s", pp);
        else if (!which("python3.14", g_python, sizeof g_python)) which("python3", g_python, sizeof g_python);
        // the env is there but its python does not run: its bin/python3 links to /usr/bin/python3, absent on some systems (only python3.14), or the
        // tools were unpacked in part. Its modules (capstone, lz4, zbic) are still in lib/python3.*/site-packages: the system's python reads them
        // through PYTHONPATH (build_env). Before, the build ran with the system's python alone and stopped at "capstone is missing" (Kirby, armadaOS)
        char lib[1300]; snprintf(lib, sizeof lib, "%s/env/lib", g_port);
        DIR *ld = opendir(lib); struct dirent *le;
        while (ld && (le = readdir(ld)) && !g_pysite[0]) {
            if (strncmp(le->d_name, "python3.", 8)) continue;
            char sp[1600]; snprintf(sp, sizeof sp, "%s/%s/site-packages", lib, le->d_name);
            if (is_dir(sp)) snprintf(g_pysite, sizeof g_pysite, "%s", sp);
        }
        if (ld) closedir(ld);
        if (g_pysite[0]) fprintf(stderr, "nxb: the tools' python (%s/env/bin/python) does not run: %s with %s\n", g_port, g_python, g_pysite);
    }
    // dotnet: the toolchain's, else DOTNET_ROOT, else ~/.dotnet (dotnet-install.sh), else PATH
    snprintf(g_dotnet, sizeof g_dotnet, "%s/dotnet/dotnet", g_port);
    if (!is_exec(g_dotnet)) {
        const char *dr = getenv("DOTNET_ROOT");
        if (dr && *dr) snprintf(g_dotnet, sizeof g_dotnet, "%s/dotnet", dr);
        if (!is_exec(g_dotnet)) snprintf(g_dotnet, sizeof g_dotnet, "%s/.dotnet/dotnet", g_home);
        if (!is_exec(g_dotnet)) which("dotnet", g_dotnet, sizeof g_dotnet);
    }
    snprintf(g_builder, sizeof g_builder, "%s/scripts/peanuts_build.py", g_repo);
    snprintf(g_host, sizeof g_host, "%s/nxhost", g_port);
    // host build script: beside nxb.ini (AppImage root), else host/ of this checkout
    snprintf(g_hostbuild, sizeof g_hostbuild, "%s/build_host.sh", g_app);
    if (!is_file(g_hostbuild)) snprintf(g_hostbuild, sizeof g_hostbuild, "%s/../host/build_host.sh", g_exe_dir);
    if (!is_file(g_hostbuild)) snprintf(g_hostbuild, sizeof g_hostbuild, "%s/build_host.sh", g_root);
    snprintf(g_config, sizeof g_config, "%s/nxb.ini", g_app);
    snprintf(g_default_builds, sizeof g_default_builds, "%s/builds", g_app);

    // the dumps: <root>/ROMS, ~/ROMS, ~/Games, else home
    const char *src_c[] = {"%s/ROMS", "%s/ROMS", "%s/Games", "%s"};
    const char *src_b[] = {g_root, g_home, g_home, g_home};
    g_src[0] = 0;
    for (int i = 0; i < 4 && !g_src[0]; i++) {
        char s[1100]; snprintf(s, sizeof s, src_c[i], src_b[i]);
        if (is_dir(s)) snprintf(g_src, sizeof g_src, "%s", s);
    }
    // the keys: <root>/prod.keys, then the first prod.keys under the dumps folder, then ~/
    snprintf(g_keys, sizeof g_keys, "%s/prod.keys", g_root);
    if (!is_file(g_keys) && !find_keys_in(g_src, 0, g_keys, sizeof g_keys)) {
        snprintf(g_keys, sizeof g_keys, "%s/prod.keys", g_home);
        if (!is_file(g_keys)) snprintf(g_keys, sizeof g_keys, "%s/prod.keys", g_src);
    }
}

// /proc/mounts writes a space, a tab, a line break and a backslash of a name as \040, \011, \012 and \134 (a card called "My Card")
static void mnt_unescape(char *s) {
    char *w = s;
    for (const char *r = s; *r; ) {
        if (r[0] == '\\' && r[1] >= '0' && r[1] <= '3' && r[2] >= '0' && r[2] <= '7' && r[3] >= '0' && r[3] <= '7') { *w++ = (char)((r[1] - '0') * 64 + (r[2] - '0') * 8 + (r[3] - '0')); r += 4; }
        else *w++ = *r++;
    }
    *w = 0;
}
// the first mounted removable medium (SD card, USB): /run/media/<user>/<label>, /media/..., /mnt/...
static int first_removable(char *out, size_t n) {
    FILE *f = fopen("/proc/mounts", "r");
    if (!f) return 0;
    char line[1400]; int hit = 0;
    while (!hit && fgets(line, sizeof line, f)) {
        char dev[300], mnt[1000], type[80], opts[400];
        if (sscanf(line, "%299s %999s %79s %399s", dev, mnt, type, opts) != 4) continue;
        mnt_unescape(mnt);
        if (strncmp(mnt, "/run/media/", 11) && strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5)) continue;
        snprintf(out, n, "%s", mnt);
        hit = 1;
    }
    fclose(f);
    return hit;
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
// the tools are there, in this version's layout: up to 0.2.7 the repo had its scripts in peanuts/scripts and its sources in dm/, which nothing here finds any more
// (an app updated before its tools): they count as missing, so the app installs its own
static int tools_ok(void) { return is_file(g_python) && is_file(g_builder); }
// The compiler wrappers in <port>/bin must find zig next to themselves and pass the generic ARMv8 target (setup_tools.sh writes
// them so). Packages up to 0.1.3 carried wrappers with the absolute path of the machine they were made on: on any other console
// every build stopped at "the importer build failed". They are rewritten here, and the importer they built is built again.
static void rm_rf(const char *path);
static void tools_heal(void) {
    char bin[1300], tc[1300], zv[200] = "";
    snprintf(tc, sizeof tc, "%s/toolchain", g_port);
    DIR *d = opendir(tc); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) if (!strncmp(e->d_name, "zig-aarch64-linux-", 18)) { snprintf(zv, sizeof zv, "%s", e->d_name); break; }
    closedir(d);
    if (!zv[0]) return;
    snprintf(bin, sizeof bin, "%s/bin", g_port);
    if (!is_dir(bin)) return;
    static const char *names[] = {"cc", "gcc", "clang", "c++", "g++", "clang++", "ar", "ranlib"};
    static const char *sub[] = {"cc -target aarch64-linux-gnu", "cc -target aarch64-linux-gnu", "cc -target aarch64-linux-gnu",
                                "c++ -target aarch64-linux-gnu", "c++ -target aarch64-linux-gnu", "c++ -target aarch64-linux-gnu", "ar", "ranlib"};
    int fixed = 0;
    for (int i = 0; i < 8; i++) {
        char f[1400], want[600], have[600] = "";
        snprintf(f, sizeof f, "%s/%s", bin, names[i]);
        snprintf(want, sizeof want, "#!/bin/sh\nexec \"$(dirname \"$0\")/../toolchain/%s/zig\" %s \"$@\"\n", zv, sub[i]);
        FILE *r = fopen(f, "r"); if (r) { size_t n = fread(have, 1, sizeof have - 1, r); have[n] = 0; fclose(r); }
        if (!strcmp(have, want)) continue;
        if (r && strncmp(have, "#!", 2)) continue;   // a real binary there: left alone
        char tmp[1500]; snprintf(tmp, sizeof tmp, "%s.new", f);
        FILE *w = fopen(tmp, "w"); if (!w) continue;
        fputs(want, w); fclose(w); chmod(tmp, 0755);
        if (rename(tmp, f) == 0) fixed++;
    }
    if (fixed) {
        char imp[1400]; snprintf(imp, sizeof imp, "%s/.build/nximport", g_repo);
        if (is_dir(imp)) rm_rf(imp);
        fprintf(stderr, "nxb: tools: %d compiler wrapper(s) rewritten (relative to %s); the importer is built again\n", fixed, g_port);
    }
}

static char keys_path[1024];                    // the default (Settings) and the build's own below
static char build_keys[1024];                   // the keys of the next build
static char builds_dir[1024];
static char games_dir[1024];                    // the folder of the dumps (Games Folder)
static char addons_dir[1024];                   // updates/DLC folder ("" = the same as games_dir)
static char host_path[1024];
static char base_file[1024];
#define MAXADD 512   // the update and the DLC files of one game (Monster Hunter Rise has some 250)
static char upd_sel[MAXADD][1024]; static int upd_n;
static int g_dlc_job;   // the queued game gets its DLC only (pn_dlc.py), its folder in bld.final: 1 the new files (upd_sel), 2 the shaders of those it has
static int build_anyver;   // the game being built ignores the compatibility check (--any-version)
static char msg[256]; static uint64_t msg_until;
static char font_file[512];

static const char *WINDOWS[] = {"960x540", "1280x720", "1600x900", "1920x1080"};
#define NWINDOWS ((int)(sizeof WINDOWS / sizeof *WINDOWS))
static int def_window = 3, def_fullscreen = 1;
// Settings › Controls, for every game (~/.config/peanuts/controls.env, which run.sh reads before the game's own game.env): rumble on,
// its strength in percent, motion on, the gyro inverted horizontally / vertically (DM_MOTION_INVERT), its sensitivity in percent (DM_MOTION_SENS), Xbox button labels (DM_XBOX_LABELS)
static int ctl_rumble = 1, ctl_rumble_gain = 100, ctl_motion = 1, ctl_inv_h, ctl_inv_v, ctl_sens = 100, ctl_xbox;
static char ctl_icons[12];     // the buttons' drawing in the games (DM_BUTTON_ICONS: "xbox", "ps"; "" = Nintendo's, with Xbox letters when ctl_xbox)
// Settings › Games: what a game gets when it is installed (written in its game.env and settings.ini), and what "Apply to games" puts in the ones chosen.
// From then on the game's own page and in-game menu rule. The keys are the options' (ui.c OPTS; hud, volume and menu_size are settings.ini's)
enum { D_RES, D_UP, D_SHARP, D_CRT, D_QUAL, D_BORDERS, D_FPS, D_HUD, D_VOL, D_LANG, D_LANG2, D_MENU, NDEF };
static const char *const DEF_KEY[NDEF] = {"DM_OPMODE", "@up", "DM_VK_FSR_SHARP", "DM_VK_CRT", "DM_RES_SCALE", "DM_VK_STRETCH", "DM_FPS_TARGET", "hud", "volume", "DM_LANG", "DM_LANG_FALLBACK", "menu_size"};
static const char *const DEF_FACT[NDEF] = {"", "", "", "", "", "", "", "1", "80", "", "", "100"};   // as Peanuts comes: "" = automatic (a game's language: Peanuts' own; the other one: en-US)
static char def_val[NDEF][40] = {"", "", "", "", "", "", "", "1", "80", "", "", "100"};
static char def_old_hud[8] = "1", def_old_vol[8] = "80";   // what the games installed before these defaults were kept per game got: not a choice of the player's
static int def_ver;   // 0: the nxb.ini is of a version whose games' language was one setting for every game (defs_migrate)
static char ctl_padmap[600];   // Button mapping (DM_PAD_MAP: "BUTTON_A=A,..."; "" = the host's default, by position)
static int lib_view_r;   // the library's view: 0 carousel, 1 grid, 2 list
static int gk_on = 1;     // Settings › Installation › Kits for new games (kits.c)
static int ui_detail;    // Settings › App › Detail on screen: 0 less (the essentials), 1 more (mods, saves, versions...)
static int ui_theme, lib_order, auto_saves = 1;   // Settings: the theme (ui.c THEMES); the library order (0 name, 1 last played, 2 most played, 3 last installed); a copy of the save after each run
static int ui_lang, wizard_done;   // ui.c: 0 Portuguese / 1 English; the first-run wizard finished
#define L(pt, en) (ui_lang ? (en) : (pt))

// Fedora / armadaOS, Debian / Ubuntu, then Arch / Pocknix layouts
#include "ui_font.h"
// The builder's text and the in-game menu's: Lexend (ui_font.h), written out beside the app. NXB_FONT (a .ttf) tries another one.
// font_file (below) stays the system font that games get as the console's standard shared font.
static char ui_font_file[1200];
static const char *font_paths[] = {
    "/usr/share/fonts/adwaita-sans-fonts/AdwaitaSans-Regular.ttf",
    "/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
    "/usr/share/fonts/Adwaita/AdwaitaSans-Regular.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/noto/NotoSans-Regular.ttf",
    "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
    "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
};

// ------------------------------------------------------------------ drawing
static SDL_Window *win; static SDL_Renderer *ren;
static int DW = 1920, DH = 1080;
static TTF_Font *fonts[5];
static const int font_sizes[5] = {50, 34, 30, 20, 16};
static int ui_scale = 100;   // Settings > Interface scale, in percent (80..150): the text grows; titles grow half as much
static int font_shift[5];   // larger text is drawn this much higher, so it stays centred on the line the layout gave it
static void fonts_open(void) {
    if (ui_scale < 80 || ui_scale > 150) ui_scale = 100;
    for (int i = 0; i < 5; i++) {
        int pc = i <= 1 ? 100 + (ui_scale - 100) / 2 : ui_scale;   // F_TITLE, F_BIG: half
        if (fonts[i]) sdl.TTF_CloseFont(fonts[i]);
        fonts[i] = sdl.TTF_OpenFont(ui_font_file[0] ? ui_font_file : font_file, font_sizes[i] * pc / 100);
        font_shift[i] = font_sizes[i] * (pc - 100) * 55 / 10000;
    }
}
static const int F_TITLE = 0, F_BIG = 1, F_ROW = 2, F_SMALL = 3, F_TINY = 4;
static const SDL_Color C_PANEL = {22, 26, 33, 250},
    C_DIM = {152, 160, 174, 255},
    C_BAD = {224, 90, 90, 255}, C_GOOD = {76, 195, 138, 255},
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
// a text's width. A page measures the same texts every frame, and measuring shapes each one again: the last ones' widths are kept (font, size and text hashed)
static int text_w(int fi, const char *s) {
    if (!fonts[fi]) return 0;
    static struct { uint64_t k; int w; } memo[2048];
    uint64_t k = 14695981039346656037ull ^ (uint64_t)(fi * 1000 + ui_scale);
    for (const unsigned char *c = (const unsigned char *)s; *c; c++) k = (k ^ *c) * 1099511628211ull;
    k |= 1; int i = (int)((k >> 20) & 2047);
    if (memo[i].k == k) return memo[i].w;
    int w = 0, h = 0; sdl.TTF_SizeUTF8(fonts[fi], s, &w, &h);
    memo[i].k = k; memo[i].w = w;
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
    if (maxw > 0 && w > maxw) {   // too wide: cut, on a whole character, and end in "…"
        size_t n = strlen(s);
        for (;;) {
            while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
            while (n > 0 && s[n - 1] == ' ') n--;
            if (n == 0) { snprintf(tmp, sizeof tmp, "…"); break; }
            snprintf(tmp, sizeof tmp, "%.*s…", (int)n, s);
            if (text_w(fi, tmp) <= maxw) break;
            n--;
        }
        s = tmp;
        w = text_w(fi, s);
    }
    SDL_Texture *t = tex_for(fi, s, c);
    if (t) {
        int tw = 0, th = 0; sdl.QueryTexture(t, NULL, NULL, &tw, &th);
        SDL_Rect dst = {x, y - font_shift[fi], tw, th};
        sdl.RenderCopy(ren, t, NULL, &dst);
    }
    return w;
}
static int text_center(int cx, int y, int fi, const char *s, SDL_Color c) { int w = text_w(fi, s); return text(cx - w / 2, y, fi, s, c, 0); }
static void text_right(int right, int y, int fi, const char *s, SDL_Color c) { int w = text_w(fi, s); text(right - w, y, fi, s, c, 0); }
// Measured layouts: a font's pixel size at the text size chosen, the height of one of its lines, and text placed by the top of its line
// (text() takes the line of 100% text and draws larger text higher by font_shift, so it stays centred on fixed rows)
static int font_px(int fi) { int pc = fi <= 1 ? 100 + (ui_scale - 100) / 2 : ui_scale; return font_sizes[fi] * pc / 100; }
static int lh(int fi) { return font_px(fi) * 13 / 10; }
static int textt(int x, int top, int fi, const char *s, SDL_Color c, int maxw) { return text(x, top + font_shift[fi], fi, s, c, maxw); }
static int text_mid(int top, int h, int fi) { return top + (h - lh(fi)) / 2; }   // the top that centres one line in a box

// ------------------------------------------------------------------ input
typedef struct { int up, down, left, right, a, b, x, y, lb, rb, lt, rt, start, sel, other; } pads_t;   // sel: Select (View / Back); other: any other button or the right stick (they wake a blanked screen)   // lt / rt: the triggers (L2 / R2) pressed past half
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
        cur.sel = b(SDL_CONTROLLER_BUTTON_BACK);
        cur.other = b(7) || b(8) || b(5) || ax(2) < -12000 || ax(2) > 12000 || ax(3) < -12000 || ax(3) > 12000;   // the stick clicks, Guide, the right stick
        cur.lt = ax(4) > 16000;   // SDL_CONTROLLER_AXIS_TRIGGERLEFT
        cur.rt = ax(5) > 16000;   // SDL_CONTROLLER_AXIS_TRIGGERRIGHT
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
static int press_lt(void) { return cur.lt && !prev.lt; }
static int press_rt(void) { return cur.rt && !prev.rt; }
static int press_sel(void) { return cur.sel && !prev.sel; }
static int any_input(void) { pads_t z; memset(&z, 0, sizeof z); return memcmp(&cur, &z, sizeof z) != 0; }   // anything held on the pad (or the keyboard, merged in)

static int k_up, k_down, k_left, k_right, k_a, k_b, k_start, k_rb, k_lt, k_rt, k_sel, k_any;   // k_any: a key went down this turn
static void keys_merge(pads_t *p) {
    p->up |= k_up; p->down |= k_down; p->left |= k_left; p->right |= k_right;
    p->a |= k_a; p->b |= k_b; p->start |= k_start; p->rb |= k_rb; p->lt |= k_lt; p->rt |= k_rt; p->sel |= k_sel; p->other |= k_any;
    k_any = 0;
}

// ------------------------------------------------------------------ library
// A game lives in its own folder under the builds folder:
//   <builds>/<Game Name>/<Game Name>.nup              the game data
//   <builds>/<Game Name>/<titleID>-work/android-pack  the patched code the host loads
//   <builds>/<Game Name>/save/                        the save and settings.ini
//   <builds>/<Game Name>/defaults.txt                 which of its settings came from Settings › Games
//   <builds>/<Game Name>/run.sh                       standalone launcher (a shortcut to it works on its own)
// The older flat layout (the .nup straight in the folder) is still read, so nothing built before has to move.
#define MAXG 512   // the games of a list (installed, or found among the dumps)
typedef struct {
    char name[200];
    char dir[700];      // the folder that owns the game ("" on the old flat entries)
    char nup[760];
    char pack[780];
    char save[780];
    char tid[40];
    int playable;
    int bringup;        // the profile in games/<tid> still says "In bring-up" (the port does not support it fully)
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
            if (hex) { for (int k = 0; k < 16; k++) out[k] = (char)toupper((unsigned char)p[1 + k]); out[16] = 0; return 1; }   // "[0100a250097f0000]" too: the profiles and the updates use upper case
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
    char p[1400]; snprintf(p, sizeof p, "%s/games/%s/game.tsv", g_repo, tid);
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
// Every game's mods live in one folder the user can reach (and share over the network): <builds>/Peanuts Mods/<game name [titleID]>/,
// one folder per installed game (the name without the version, so the mods stay through an update), linked as <game>/mods.
// The mods of a game folder from before (a real mods/ folder) move in once. Removing a game keeps its mods (rm_rf does not follow links).
#define MODS_ROOT "Peanuts Mods"
static void game_mods_link(const char *dir) {
    const char *b = strrchr(dir, '/'); b = b ? b + 1 : dir;
    char name[400]; snprintf(name, sizeof name, "%s", b);
    char *v = strstr(name, "][v"); if (v) v[1] = 0;   // "Game [titleID][v393216]" -> "Game [titleID]"
    char root[1200], tgt[1700], link[1400];
    snprintf(root, sizeof root, "%s/" MODS_ROOT, builds_dir); mkdir_p(root);
    snprintf(tgt, sizeof tgt, "%s/%s", root, name); mkdir_p(tgt);
    snprintf(link, sizeof link, "%s/mods", dir);
    struct stat ls;
    if (lstat(link, &ls) == 0 && S_ISLNK(ls.st_mode)) {
        char cur[1700]; ssize_t n = readlink(link, cur, sizeof cur - 1); if (n < 0) n = 0; cur[n] = 0;
        if (!strcmp(cur, tgt) || is_dir(link)) return;   // in place (or still reaching the mods of a builds folder from before)
        unlink(link);
    } else if (lstat(link, &ls) == 0 && S_ISDIR(ls.st_mode)) {
        DIR *d = opendir(link); struct dirent *e; int left = 0;
        // one name in both (a game folder brought from another console): nothing moves, and the folder keeps the mods it came with. Moving only the others hid them, and
        // enabled.txt with them: the game's page reads this folder while it is not the link
        while (d && (e = readdir(d))) {
            char z[1900]; snprintf(z, sizeof z, "%s/%s", tgt, e->d_name);
            if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && lstat(z, &ls) == 0) { closedir(d); return; }
        }
        if (d) rewinddir(d);
        while (d && (e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char a[1600], z[1900]; snprintf(a, sizeof a, "%s/%s", link, e->d_name); snprintf(z, sizeof z, "%s/%s", tgt, e->d_name);
            if (lstat(z, &ls) == 0 || rename(a, z)) { left++; fprintf(stderr, "nxb: mods: %s stays in %s (%s has one of that name, or it did not move)\n", e->d_name, link, tgt); }
        }
        if (d) closedir(d);
        if (left || rmdir(link)) return;
        printf("nxb: mods: the mods of %s moved to %s\n", b, tgt);
    } else if (lstat(link, &ls) == 0) return;   // a file named mods: left alone
    if (symlink(tgt, link)) fprintf(stderr, "nxb: mods: link %s -> %s failed: %s\n", link, tgt, strerror(errno));
}
static void lib_sort(void);   // ui.c: Settings > Library order
static void sel_hold(void); static void sel_back(void);   // ui.c: what points into games[] follows its game to its new place
static void scan_library(void) {
    sel_hold();
    ngames = 0;
    DIR *d = opendir(builds_dir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) && ngames < MAXG) {
            if (e->d_name[0] == '.') continue;   // hidden (and the .incoming build folder)
            char full[1400]; snprintf(full, sizeof full, "%s/%s", builds_dir, e->d_name);
            if (!is_dir(full)) continue;
            if (strstr(e->d_name, "-work") || !strcmp(e->d_name, MODS_ROOT)) continue;
            int had = ngames; add_game_folder(full);
            if (ngames > had) game_mods_link(full);   // a game: its folder in Peanuts Mods
        }
        closedir(d);
    }
    add_flat_nups(builds_dir);
    { char pk[1200]; snprintf(pk, sizeof pk, "%s/pack", g_port); add_flat_nups(pk); }
    qsort(games, ngames, sizeof *games, cmp_game);
    lib_sort();
    sel_back();
}

// ------------------------------------------------------------------ detection (Games Folder / Update-DLCs Folder)
// Every dump found under the two folders, classified by its title id as Horizon numbers them: a game xxxxxxxxxxxxx000, its update the game + 0x800, its
// add-ons (DLC) the game + 0x1000 + n. A "game" is a base dump; its add-ons are the files whose owner is that game (tid_kind: the owner's first 13 digits).
// Before, a DLC was read by its 14th digit (0: a game of its own) and grouped by its own first 13 digits (the game's + 1): it never went in with its game
#define MAXROM 2048
typedef struct { char path[1000]; char name[220]; char tid[17]; char app[14]; char type; } rom_t;   // type: '0' a game, '8' an update, 'D' an add-on (DLC)
// tid's kind ('0', '8', 'D') and its owner, the game's application id (its first 13 hex digits) in app
static char tid_kind(const char *tid, char app[14]) {
    unsigned long long v = strtoull(tid, NULL, 16), lo = v & 0xFFF, own; char k;
    if (!lo) { own = v; k = '0'; }
    else if (lo == 0x800) { own = v - 0x800; k = '8'; }
    else { own = (v & ~0xFFFull) - 0x1000; k = 'D'; }
    char b[17]; snprintf(b, sizeof b, "%016llX", own); memcpy(app, b, 13); app[13] = 0;
    return k;
}
static rom_t roms[MAXROM]; static int nroms;

// What a file holds, asked of the importer (probe): every title in it with its version. For a dump whose name has no title id ("[010015200002300x]": a pack of several
// DLC, named by hand), and for the DLC of installed games: a pack is named by its first add-on alone, and only the file says which ones it brings. Asked once a file (its
// path and date), many files in one start; with no importer or no keys yet nothing is kept, and it is asked again when they are there
typedef struct { char tid[17]; char app[17]; char kind; unsigned ver; } title_t;   // kind: 'b' base, 'u' update, 'd' DLC
typedef struct { char path[1000]; time_t mt; int first, n; } held_t;
static held_t held[MAXROM]; static int nheld; static title_t htitle[8192]; static int nhtitle;
static const held_t *held_of(const char *path) {
    struct stat st; if (stat(path, &st)) return NULL;
    for (int i = 0; i < nheld; i++) if (!strcmp(held[i].path, path)) return held[i].mt == st.st_mtime ? &held[i] : NULL;
    return NULL;
}
static void hold_files(const char *const *paths, int n) {   // asks for the ones not known yet
    static const char *ask[MAXROM]; int na = 0;
    for (int i = 0; i < n && na < MAXROM; i++) if (!held_of(paths[i])) ask[na++] = paths[i];
    char xb[1300]; snprintf(xb, sizeof xb, "%s/.build/nximport/nximport_cli", g_repo);
    if (!na || !is_exec(xb) || !keys_path[0] || !is_file(keys_path)) return;
    for (int at = 0; at < na; at += 64) {
        int m = na - at < 64 ? na - at : 64, pfd[2]; if (pipe(pfd)) return;
        pid_t p = fork();
        if (p == 0) {
            char *argv[70]; int a = 0; argv[a++] = xb; argv[a++] = "--keys"; argv[a++] = keys_path; argv[a++] = "probe";
            for (int i = 0; i < m; i++) argv[a++] = (char *)ask[at + i];
            argv[a] = NULL; dup2(pfd[1], 1); int nul = open("/dev/null", O_WRONLY); if (nul >= 0) dup2(nul, 2); close(pfd[0]); close(pfd[1]); execv(xb, argv); _exit(127);
        }
        close(pfd[1]);
        held_t *h[64];   // the entry of each file asked: its old one (a file that changed) or a new one; one the importer cannot read keeps no title
        for (int i = 0; i < m; i++) {
            h[i] = NULL; struct stat st; if (stat(ask[at + i], &st)) continue;
            for (int k = 0; k < nheld; k++) if (!strcmp(held[k].path, ask[at + i])) h[i] = &held[k];
            if (!h[i] && nheld < MAXROM) { h[i] = &held[nheld++]; snprintf(h[i]->path, sizeof h[i]->path, "%s", ask[at + i]); }
            if (h[i]) { h[i]->mt = st.st_mtime; h[i]->first = nhtitle; h[i]->n = 0; }
        }
        FILE *f = p > 0 ? fdopen(pfd[0], "r") : NULL; char ln[2400]; held_t *cur = NULL;
        while (f && fgets(ln, sizeof ln, f)) {
            if (ln[0] != ' ') {   // "<path>  (2 titles, 0.01s)"
                cur = NULL; for (int i = 0; i < m && !cur; i++) { size_t l = strlen(ask[at + i]); if (h[i] && !strncmp(ln, ask[at + i], l) && !strncmp(ln + l, "  (", 3)) cur = h[i]; }
                if (cur) cur->first = nhtitle;
                continue;
            }
            char t[17], ap[17], kd[16]; unsigned v = 0;
            if (!cur || nhtitle >= (int)(sizeof htitle / sizeof *htitle) || sscanf(ln, "  title %16[0-9A-Fa-f]  app %16[0-9A-Fa-f]  kind %15s  version %u", t, ap, kd, &v) < 3 || strlen(t) != 16) continue;
            title_t *x = &htitle[nhtitle++]; cur->n++; x->ver = v; x->kind = kd[0];
            for (int k = 0; k < 17; k++) { x->tid[k] = (char)toupper((unsigned char)t[k]); x->app[k] = (char)toupper((unsigned char)ap[k]); }
        }
        if (f) fclose(f); else close(pfd[0]);
        int ws = 0; if (p > 0) while (waitpid(p, &ws, 0) < 0 && errno == EINTR) {}
        if (ws) for (int i = 0; i < m; i++) if (h[i] && !h[i]->n) h[i]->mt = 0;   // it stopped (keys it cannot use): asked again
    }
}
static int tid_probe(const char *path, char out[17]) {
    hold_files(&path, 1); const held_t *h = held_of(path); out[0] = 0;
    if (!h || !h->n) return 0;
    snprintf(out, 17, "%s", htitle[h->first].tid); return 1;
}
static int upd_ver_probe(const char *path) {   // an update's version as the file has it, for a name that does not say it ("[589824]", "[Update v1.0.9]"); -1 unknown
    hold_files(&path, 1); const held_t *h = held_of(path);
    for (int k = 0; h && k < h->n; k++) if (htitle[h->first + k].kind == 'u') return (int)htitle[h->first + k].ver;
    return -1;
}
// a dump's title id: from its name, else from the file (tid_probe)
static int file_tid(const char *path, char out[17]) { return tid_of(path, out) || tid_probe(path, out); }
// the installed game's add-ons (its folder's addons.txt, "<title ID> v<version>": those its .nup was made with and those pn_dlc.py added in dlc/; none before 0.2.7, when no
// DLC went in, and no version before 0.3.0): whether it has this one, at this version or a newer one
static int dlc_have(const char *gamedir, const char *tid, int ver) {
    char af[1400], ln[64]; int have = 0; snprintf(af, sizeof af, "%s/addons.txt", gamedir);
    FILE *f = fopen(af, "r");
    while (f && fgets(ln, sizeof ln, f)) if (!strncasecmp(ln, tid, 16)) { int v = -1; have = sscanf(ln + 16, " v%d", &v) != 1 || ver < 0 || ver <= v; break; }
    if (f) fclose(f);
    return have;
}
static int ver_of(const char *name);
// whether file brings the installed game an add-on it lacks, or a newer version of one: by what the file holds, else by its name
static int dlc_wanted(const char *file, const char *gamedir) {
    char t[17], ow[14]; const held_t *h = held_of(file);
    if (h && h->n) { for (int k = 0; k < h->n; k++) { const title_t *x = &htitle[h->first + k]; if (x->kind == 'd' && !dlc_have(gamedir, x->tid, (int)x->ver)) return 1; } return 0; }
    const char *b = strrchr(file, '/'); return tid_of(file, t) && tid_kind(t, ow) == 'D' && !dlc_have(gamedir, t, ver_of(b ? b + 1 : file));
}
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
        if (!tid_of(e->d_name, tid) && !tid_probe(full, tid)) continue;
        rom_t *r = &roms[nroms];
        snprintf(r->path, sizeof r->path, "%s", full);
        snprintf(r->tid, sizeof r->tid, "%s", tid);
        r->type = tid_kind(tid, r->app);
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
    int nadd; const char *add[MAXADD];   // updates and DLC of the same application (their paths, in roms[])
    int sel;            // in the install queue: 0 no, else its place (the order it was added in: queue_mark)
    int done;           // already built (a game folder with this title id exists)
    int need_host;      // built, but its folder has no nxhost yet (the game's own host binary), or one that cannot run its pack: built on its own
    int host_old;       // the host runs, but newer host sources are there (ST_HOST): built again only when the player asks (the game's page)
    // the versions (the [vNNN] in the file names) and what the game's profile (games/<titleID>/game.tsv, its "build vNNN" rows) can build
    int base_ver;       // the base dump's version (0 for a plain base)
    int upd_ver;        // the newest update among the add-ons, -1 without one
    int ndlc;           // DLC files
    int nother;         // DLC in the folders that is another edition's of this game (its owner has another title id: det_other_dlc): it cannot go in, and the player is told
    int dlc_new;        // installed, and 1: the folders have a DLC it has not got (the game folder's addons.txt), 2: only the shaders of the DLC it has are to do. On its own (pn_dlc.py, g_dlc_job)
    int prof;           // a profile exists in the repo
    int nbuild; int bver[12]; char bdisp[12][24];   // the versions the profile builds, and their display names ("1.1.2")
    int bringup;        // the profile is marked bring-up (it may not play yet)
    int use_upd;        // install with the update (else the base and the DLC only)
    int force;          // ignore the compatibility check (peanuts_build.py --any-version)
    // The installed game's .nup (its folder's: the base, the update and the DLC it was made with, already imported). An installed game is updated from it by
    // default: no original files are needed (they may be gone, as on a console that got the game folder only) and the import step is skipped. The dumps are
    // used when they bring a newer version than the installed one. from_nup: an installed game with no dump in the games folder (path is its .nup)
    char nup[1000]; int from_nup;
} det_t;
static det_t det[MAXG]; static int ndet;
// the shaders of an installed game's DLC (pn_dlc.py shaders): to do when it has add-ons and nothing is there for the shader library it runs with
static int dlc_shaders_todo(const char *gamedir, const char *pack) {
    char p[1700], ch[64] = ""; int n = 0; struct dirent *e;
    snprintf(p, sizeof p, "%s/dlc", gamedir); DIR *d = opendir(p);
    while (d && (e = readdir(d))) { char *end; if (strtoul(e->d_name, &end, 10) && end != e->d_name && !strcmp(end, ".nup")) n = 1; }
    if (d) closedir(d);
    if (!n || !pack[0]) return 0;   // those in the game's own .nup went through its installation (queue: dlc_after)
    snprintf(p, sizeof p, "%s/shaders", pack); d = opendir(p);
    while (d && (e = readdir(d))) if (!strncmp(e->d_name, "v-", 2)) snprintf(ch, sizeof ch, "%.60s", e->d_name);
    if (d) closedir(d);
    if (!ch[0]) return 0;
    snprintf(p, sizeof p, "%s/dlc/pn-shaders/%s/for.tsv", gamedir, ch); return !is_file(p);
}
// an installed game with a DLC in the folders it has not got: dlc_new (the Install list's Updates: "New DLC", added by pn_dlc.py, the game is not imported again)
static void det_dlc_mark(det_t *d, const game_t *g) {
    if (!g->dir[0]) return;
    static const char *f[MAXADD]; int n = 0; char t[17], ow[14];
    for (int k = 0; k < d->nadd; k++) if (!tid_of(d->add[k], t) || tid_kind(t, ow) == 'D') f[n++] = d->add[k];
    hold_files(f, n);
    for (int k = 0; k < n; k++) if (dlc_wanted(f[k], g->dir)) { d->dlc_new = 1; return; }
    if (dlc_shaders_todo(g->dir, g->pack)) d->dlc_new = 2;
}
// DLC whose game is not here, but has the name of one that is: the same game sold under another title id (another region or edition: the DLC of HOT WHEELS UNLEASHED 2's
// 010095301AAEE000 beside the game 01001BE01908C000). A game takes its own title id's DLC alone, so it never shows; nother says how many there are. Told by the file's name
// or its folder's, up to the first bracket: the game's whole name, alone or before " - ", ":" or "DLC" ("Bayonetta 2 DLC" is not Bayonetta's)
static size_t name_key(const char *s, size_t len, char *o, size_t n) {   // letters and digits, in lower case; no signs, no trademark
    size_t k = 0;
    for (size_t i = 0; i < len && s[i] && k + 1 < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == 0xE2 && i + 2 < len) { i += 2; continue; }                                        // quotes, dashes, the trademark sign
        if (c == 0xC2 && i + 1 < len) { i++; continue; }                                           // (R), (C)
        if (isalnum(c) || c >= 0x80) o[k++] = (char)tolower(c);
    }
    o[k] = 0; return k;
}
static int name_is(const char *raw, const char *key) {
    char k[256]; size_t end = strcspn(raw, "[(");
    name_key(raw, end, k, sizeof k); if (!strcmp(k, key)) return 1;
    for (size_t i = 1; i < end; i++) {
        if (!(raw[i] == ':' || !strncmp(raw + i, " - ", 3) || !strncasecmp(raw + i, " DLC", 4))) continue;
        name_key(raw, i, k, sizeof k); if (!strcmp(k, key)) return 1;
    }
    return 0;
}
static void det_other_dlc(void) {
    static int seen[MAXROM]; int ns = 0;
    for (int j = 0; j < nroms; j++) {
        if (roms[j].type != 'D') continue;
        int own = 0; for (int i = 0; i < ndet && !own; i++) own = !strcmp(det[i].app, roms[j].app);
        for (int k = 0; k < ns && !own; k++) own = !strcmp(roms[seen[k]].tid, roms[j].tid);   // the same DLC twice in the folders: once
        if (own) continue;
        seen[ns++] = j;
        char dir[1000]; snprintf(dir, sizeof dir, "%s", roms[j].path); char *sl = strrchr(dir, '/'); if (sl) *sl = 0; sl = strrchr(dir, '/');
        for (int i = 0; i < ndet; i++) {
            char key[256]; if (name_key(det[i].name, strcspn(det[i].name, "[("), key, sizeof key) < 3) continue;
            if (name_is(roms[j].name, key) || (sl && name_is(sl + 1, key))) { det[i].nother++; break; }
        }
    }
}
static int autohost_done;   // the automatic host build already ran in this pass
static void auto_host_queue(void);
static int qactive;   // the install queue is running (below)

// ------------------------------------------------------------------ what is out of date
// host/game_status.py compares each built game with the tools as they are now (a new profile, a new rewriter, a new
// host source) and says which part is behind: host, code, shaders (and the profile copies game.tsv / pairs.bin,
// which "--fix" updates in place when the code is current). It runs in the background at start and after each build.
// ST_HOST: the host's sources changed since it was built (an app update brought host fixes): offered on the game's page, never rebuilt on its own.
// ST_HOST_MUST: this host cannot run this pack (its thread slot offset differs: the start would stop with 78): rebuilt on its own, like a missing host.
// A game's whole update (a new pack) builds its host again anyway.
// ST_HOST_AUTO: an older host the generic host can stand in for (its offset is the pack's): a copy and the game's profile, so it is updated on its own too.
enum { ST_HOST = 1, ST_CODE = 2, ST_SHADERS = 4, ST_TSV = 8, ST_PAIRS = 16, ST_NOPROF = 32, ST_HOST_MUST = 64, ST_HOST_AUTO = 128 };
typedef struct { char folder[220]; int bits; char why[240]; } stale_t;
static stale_t stale[MAXG]; static int nstale;
static int g_noauto;   // --shot: the status is read, nothing is built
static pid_t st_pid; static int st_fd = -1; static char st_buf[256 * 1024]; static size_t st_len; static int st_again;
static const char *base_name(const char *p) { const char *s = strrchr(p, '/'); return s ? s + 1 : p; }
static const stale_t *stale_of_dir(const char *dir) {
    if (!dir || !dir[0]) return NULL;
    const char *b = base_name(dir);
    for (int i = 0; i < nstale; i++) if (!strcmp(stale[i].folder, b)) return &stale[i];
    return NULL;
}
static int stale_bits(const char *dir) { const stale_t *t = stale_of_dir(dir); return t ? t->bits : 0; }

static int cmp_det(const void *a, const void *b) { return strcasecmp(((const det_t *)a)->name, ((const det_t *)b)->name); }
// the version in a dump's name: "[v720896]" -> 720896; -1 without one
static int ver_of(const char *name) {
    for (const char *p = strstr(name, "[v"); p; p = strstr(p + 1, "[v")) {
        char *e; long v = strtol(p + 2, &e, 10);
        if (e > p + 2 && (*e == ']' || !*e || (*e == '.' && isalpha((unsigned char)e[1])))) return (int)v;   // "[v327680.nsp": the bracket forgotten
    }
    return -1;
}
static int gk_risky(const char *tid);   // kits.c
// the profile's build rows (peanuts_build.py check_profile: "build<TAB>vNNN<TAB><display>...")
static void det_profile(det_t *d) {
    d->prof = 0; d->nbuild = 0;
    char p[1400]; snprintf(p, sizeof p, "%s/games/%s/game.tsv", g_repo, d->tid);
    FILE *f = fopen(p, "r");
    if (!f) return;
    d->prof = 1;
    char line[1024];
    while (fgets(line, sizeof line, f) && d->nbuild < 12) {
        if (strncmp(line, "build\tv", 7)) continue;
        char *e; long v = strtol(line + 7, &e, 10);
        if (e == line + 7 || *e != '\t') continue;
        char *disp = e + 1; disp[strcspn(disp, "\t\r\n")] = 0;
        d->bver[d->nbuild] = (int)v; snprintf(d->bdisp[d->nbuild], sizeof d->bdisp[0], "%s", disp); d->nbuild++;
    }
    fclose(f);
    d->bringup = profile_bringup(d->tid) || gk_risky(d->tid);
}
// the version the build checks: the newest update's with it, else 0 (peanuts_build.py: version or 0)
static int det_want(const det_t *d, int with_upd) { if (d->from_nup) return d->base_ver; return with_upd && d->upd_ver >= 0 ? d->upd_ver : 0; }   // a .nup holds its version
static int det_builds(const det_t *d, int v) { for (int k = 0; k < d->nbuild; k++) if (d->bver[k] == v) return 1; return 0; }
// supported with (1) or without (0) the update
static int det_sup(const det_t *d, int with_upd) { return d->prof && det_builds(d, det_want(d, with_upd)); }
// the install as chosen is supported
static int det_ok(const det_t *d) { return det_sup(d, d->use_upd && d->upd_ver >= 0); }
// some way of installing it is supported (the filter)
static int det_any(const det_t *d) { return det_sup(d, 0) || (d->upd_ver >= 0 && det_sup(d, 1)); }

static void detect_games(void) {
    static char sel_apps[MAXG][14]; static int sel_val[MAXG], sel_upd[MAXG], sel_force[MAXG];   // kept over a rescan: the queue and each game's choices
    int nsel = 0;
    for (int i = 0; i < ndet && nsel < MAXG; i++)
        if (det[i].sel || det[i].force || det[i].use_upd != det_sup(&det[i], 1) * (det[i].upd_ver >= 0)) {
            sel_val[nsel] = det[i].sel; sel_upd[nsel] = det[i].use_upd; sel_force[nsel] = det[i].force;
            snprintf(sel_apps[nsel++], sizeof sel_apps[0], "%s", det[i].app);
        }
    nroms = 0; ndet = 0;
    if (games_dir[0]) walk_roms(games_dir, 0);
    if (addons_dir[0] && strcmp(addons_dir, games_dir)) walk_roms(addons_dir, 0);
    for (int i = 0; i < nroms && ndet < MAXG; i++) {
        if (roms[i].type != '0') continue;   // the games are the base titles
        int dup = 0;   // the same game in both folders: one entry
        for (int k = 0; k < ndet; k++) if (!strcmp(det[k].app, roms[i].app)) { dup = 1; break; }
        if (dup) continue;
        // two "base" dumps of one game: an update saved with the base title id ("[01007300020FA000][v65536][Up v1.0.1]").
        // The lowest version is the base; the others go in as updates (the importer tells them apart by their content)
        int base = i;
        for (int j = 0; j < nroms; j++)
            if (j != base && roms[j].type == '0' && !strcmp(roms[j].app, roms[i].app) && ver_of(roms[j].name) >= 0 && ver_of(roms[j].name) < (ver_of(roms[base].name) < 0 ? 0 : ver_of(roms[base].name))) base = j;
        det_t *d = &det[ndet];
        memset(d, 0, sizeof *d);
        snprintf(d->path, sizeof d->path, "%s", roms[base].path);
        snprintf(d->name, sizeof d->name, "%s", roms[base].name);
        snprintf(d->tid, sizeof d->tid, "%s", roms[base].tid);
        snprintf(d->app, sizeof d->app, "%s", roms[base].app);
        for (int j = 0; j < nroms; j++) {
            if (j == base || strcmp(roms[j].app, d->app)) continue;
            if (d->nadd >= (int)(sizeof d->add / sizeof *d->add)) break;
            d->add[d->nadd++] = roms[j].path;
        }
        int gdone = -1;
        for (int j = 0; j < ngames; j++)   // already built?
            if (!strncmp(games[j].tid, d->app, 13) && games[j].playable) {
                d->done = 1; gdone = j;
                if (is_file(games[j].nup)) snprintf(d->nup, sizeof d->nup, "%s", games[j].nup);
                if (games[j].dir[0]) {
                    char own[1400]; snprintf(own, sizeof own, "%s/nxhost", games[j].dir);
                    int sb = stale_bits(games[j].dir);
                    if (!is_file(own) || (sb & (ST_HOST_MUST | ST_HOST_AUTO))) d->need_host = 1;   // the folder needs its own host built (or rebuilt, or the generic one copied in: game_status.py)
                    else if (sb & ST_HOST) d->host_old = 1;
                }
                break;
            }
        d->base_ver = ver_of(d->name); if (d->base_ver < 0) d->base_ver = 0;
        d->upd_ver = -1; d->ndlc = 0;
        for (int k = 0; k < d->nadd; k++) {
            char t[17]; if (!file_tid(d->add[k], t)) continue;
            const char *bn = strrchr(d->add[k], '/'); bn = bn ? bn + 1 : d->add[k];
            char ow[14];
            if (tid_kind(t, ow) != 'D') { int v = ver_of(bn); if (v < 0) v = upd_ver_probe(d->add[k]); if (v > d->upd_ver) d->upd_ver = v; if (v < 0 && d->upd_ver < 0) d->upd_ver = 0; }
            else d->ndlc++;
        }
        if (gdone >= 0) det_dlc_mark(d, &games[gdone]);
        det_profile(d);
        // with the update when that is supported, or when neither way is (the newest is the best guess); without it when only that is
        d->use_upd = d->upd_ver >= 0 && (det_sup(d, 1) || !det_sup(d, 0));
        for (int k = 0; k < nsel; k++) if (!strcmp(d->app, sel_apps[k])) { d->sel = sel_val[k]; d->use_upd = sel_upd[k] && d->upd_ver >= 0; d->force = sel_force[k]; break; }   // its place in the queue too
        ndet++;
    }
    // the installed games whose dumps are not in the games folder: an entry each, made from its .nup (it updates from it; the Install list shows it)
    for (int j = 0; j < ngames && ndet < MAXG; j++) {
        if (!games[j].playable || !games[j].dir[0] || !is_file(games[j].nup) || strlen(games[j].tid) < 13) continue;
        int dup = 0; for (int k = 0; k < ndet; k++) if (!strncmp(det[k].app, games[j].tid, 13)) { dup = 1; break; }
        if (dup) continue;
        det_t *d = &det[ndet];
        memset(d, 0, sizeof *d);
        const char *bn = strrchr(games[j].nup, '/'); bn = bn ? bn + 1 : games[j].nup;
        snprintf(d->path, sizeof d->path, "%s", games[j].nup); snprintf(d->nup, sizeof d->nup, "%s", games[j].nup);
        snprintf(d->name, sizeof d->name, "%s", bn);
        snprintf(d->tid, sizeof d->tid, "%.16s", games[j].tid); snprintf(d->app, sizeof d->app, "%.13s", games[j].tid);
        d->from_nup = 1; d->done = 1;
        char own[1400]; snprintf(own, sizeof own, "%s/nxhost", games[j].dir);
        int sb = stale_bits(games[j].dir);
        if (!is_file(own) || (sb & (ST_HOST_MUST | ST_HOST_AUTO))) d->need_host = 1; else if (sb & ST_HOST) d->host_old = 1;
        d->base_ver = ver_of(bn); if (d->base_ver < 0) d->base_ver = 0;
        d->upd_ver = -1;
        for (int k = 0; k < nroms && d->nadd < (int)(sizeof d->add / sizeof *d->add); k++)   // its DLC in the folders (the game's own dumps are gone)
            if (roms[k].type == 'D' && !strcmp(roms[k].app, d->app)) { d->add[d->nadd++] = roms[k].path; d->ndlc++; }
        det_dlc_mark(d, &games[j]);
        det_profile(d);
        for (int k = 0; k < nsel; k++) if (!strcmp(d->app, sel_apps[k])) { d->sel = sel_val[k]; d->force = sel_force[k]; break; }
        ndet++;
    }
    det_other_dlc();
    qsort(det, ndet, sizeof *det, cmp_det);
}

// ------------------------------------------------------------------ config
// A folder of nxb.ini that is not there now (a card that is out, or not mounted yet): the detected one stands in for it, and nxb.ini keeps the chosen one, which is
// taken back as soon as it is there again (cfg_back). Before, the next save wrote the stand-in over it
static struct { char want[1024], got[1024]; } cfg_lost[3];   // 0 games, 1 builds, 2 addons
static const char *cfg_path(int k, const char *now) { return cfg_lost[k].want[0] && !strcmp(cfg_lost[k].got, now) ? cfg_lost[k].want : now; }
static int removable_path(const char *p) { return !strncmp(p, "/run/media/", 11) || !strncmp(p, "/media/", 7) || !strncmp(p, "/mnt/", 5); }
static void cfg_stand_in(int k, char *cur, size_t n, const char *with) {   // (a folder of another console's nxb.ini, not on a card, is not waited for)
    if (cur[0] && strcmp(cur, with) && removable_path(cur)) { snprintf(cfg_lost[k].want, sizeof cfg_lost[k].want, "%s", cur); snprintf(cfg_lost[k].got, sizeof cfg_lost[k].got, "%s", with); fprintf(stderr, "nxb: %s is not there: %s for now\n", cur, with[0] ? with : "(none)"); }
    snprintf(cur, n, "%s", with);
}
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
        else if (!strcmp(line, "volume")) { int n = atoi(v); snprintf(def_val[D_VOL], sizeof def_val[0], "%d", n < 0 ? 0 : n > 100 ? 100 : n / 10 * 10); }
        else if (!strcmp(line, "hud")) { int n = atoi(v); snprintf(def_val[D_HUD], sizeof def_val[0], "%d", n < 0 || n > 3 ? 1 : n); }
        else if (!strncmp(line, "def.", 4)) { for (int k = 0; k < NDEF; k++) if (!strcmp(line + 4, DEF_KEY[k])) snprintf(def_val[k], sizeof def_val[0], "%s", v); }
        else if (!strcmp(line, "defs")) def_ver = atoi(v);
        else if (!strcmp(line, "old_hud")) snprintf(def_old_hud, sizeof def_old_hud, "%.3s", v);
        else if (!strcmp(line, "old_volume")) snprintf(def_old_vol, sizeof def_old_vol, "%.3s", v);
        else if (!strcmp(line, "lang")) ui_lang = !strcmp(v, "en");
        else if (!strcmp(line, "game_lang")) snprintf(def_val[D_LANG], sizeof def_val[0], "%s", v);
        else if (!strcmp(line, "game_lang2")) snprintf(def_val[D_LANG2], sizeof def_val[0], "%s", strcmp(v, "en-US") ? v : "");
        else if (!strcmp(line, "wizard")) wizard_done = atoi(v) != 0;
        else if (!strcmp(line, "theme")) ui_theme = atoi(v);
        else if (!strcmp(line, "rview")) { lib_view_r = atoi(v); if (lib_view_r < 0 || lib_view_r > 2) lib_view_r = 0; }
        else if (!strcmp(line, "order")) { lib_order = atoi(v); if (lib_order < 0 || lib_order > 3) lib_order = 0; }
        else if (!strcmp(line, "scale")) { ui_scale = atoi(v); if (ui_scale >= 0 && ui_scale <= 2) ui_scale = ui_scale == 0 ? 90 : ui_scale == 2 ? 115 : 100; if (ui_scale < 80 || ui_scale > 150) ui_scale = 100; }
        else if (!strcmp(line, "auto_saves")) auto_saves = atoi(v) != 0;
        else if (!strcmp(line, "detail")) ui_detail = atoi(v) != 0;
        else if (!strcmp(line, "kits")) gk_on = atoi(v) != 0;
        else if (!strcmp(line, "rumble")) ctl_rumble = atoi(v) != 0;
        else if (!strcmp(line, "rumble_gain")) { ctl_rumble_gain = atoi(v); if (ctl_rumble_gain < 25) ctl_rumble_gain = 25; if (ctl_rumble_gain > 200) ctl_rumble_gain = 200; }
        else if (!strcmp(line, "motion")) ctl_motion = atoi(v) != 0;
        else if (!strcmp(line, "gyro_invert_h")) ctl_inv_h = atoi(v) != 0;
        else if (!strcmp(line, "gyro_invert_v")) ctl_inv_v = atoi(v) != 0;
        else if (!strcmp(line, "gyro_sens")) { ctl_sens = atoi(v); if (ctl_sens < 25) ctl_sens = 25; if (ctl_sens > 300) ctl_sens = 300; }
        else if (!strcmp(line, "xbox_labels")) ctl_xbox = atoi(v) != 0;
        else if (!strcmp(line, "button_icons")) snprintf(ctl_icons, sizeof ctl_icons, "%s", !strcmp(v, "xbox") || !strcmp(v, "ps") ? v : "");
        else if (!strcmp(line, "pad_map")) snprintf(ctl_padmap, sizeof ctl_padmap, "%s", v);
    }
    fclose(f);
    if (!def_ver) { snprintf(def_old_hud, sizeof def_old_hud, "%.3s", def_val[D_HUD]); snprintf(def_old_vol, sizeof def_old_vol, "%.3s", def_val[D_VOL]); }
    // an nxb.ini from another console (or user) names paths this one does not have: the detected ones replace them
    if (!is_file(keys_path)) snprintf(keys_path, sizeof keys_path, "%s", g_keys);
    if (!is_dir(games_dir)) cfg_stand_in(0, games_dir, sizeof games_dir, g_src);
    if (addons_dir[0] && !is_dir(addons_dir)) cfg_stand_in(2, addons_dir, sizeof addons_dir, "");
    if (!is_file(host_path)) snprintf(host_path, sizeof host_path, "%s", g_host);
    if (!is_dir(builds_dir)) {
        char parent[1024]; snprintf(parent, sizeof parent, "%s", builds_dir);
        char *sl = strrchr(parent, '/'); if (sl && sl != parent) *sl = 0;
        if (!is_dir(parent)) cfg_stand_in(1, builds_dir, sizeof builds_dir, g_default_builds);
    }
    snprintf(build_keys, sizeof build_keys, "%s", keys_path);
}
// the language for the games' in-game menu too (the host reads ~/.config/peanuts/lang: menu_linux.c lang_init)
static void write_lang(void) {
    char d[1100], p[1200]; snprintf(d, sizeof d, "%s/.config/peanuts", g_home); mkdir_p(d);
    snprintf(p, sizeof p, "%s/lang", d);
    FILE *l = fopen(p, "w"); if (l) { fprintf(l, "%s\n", ui_lang ? "en" : "pt"); fclose(l); }
}
// the installed app's version, for the games started from a shortcut (run.sh looks for a newer one). A checkout is not it: it updates through git
static void write_app_version(void) {
    if (!getenv("APPIMAGE")) return;
    char d[1100], p[1200]; snprintf(d, sizeof d, "%s/.config/peanuts", g_home); mkdir_p(d);
    snprintf(p, sizeof p, "%s/app", d);
    FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", NXB_VERSION); fclose(f); }
}
// Settings › Controls as the host's switches, for every game: run.sh reads ~/.config/peanuts/controls.env, then the game's game.env
// (the game page's own choice wins). Only what differs from the host's defaults is written
static void write_controls(void) {
    char d[1100], p[1200], t[1300]; snprintf(d, sizeof d, "%s/.config/peanuts", g_home); mkdir_p(d);
    snprintf(p, sizeof p, "%s/controls.env", d); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w"); if (!f) return;
    fprintf(f, "# Peanuts Native: Settings > Controls and Peanuts' language, for every game (the builder writes it; each game's run.sh reads it before game.env)\n");
    if (!ctl_rumble) fprintf(f, "DM_RUMBLE=0\n");
    if (ctl_rumble_gain != 100) fprintf(f, "DM_RUMBLE_GAIN=%d.%02d\n", ctl_rumble_gain / 100, ctl_rumble_gain % 100);
    if (!ctl_motion) fprintf(f, "DM_MOTION=0\n");
    if (ctl_inv_h || ctl_inv_v) fprintf(f, "DM_MOTION_INVERT=%s%s\n", ctl_inv_h ? "h" : "", ctl_inv_v ? "v" : "");
    if (ctl_sens != 100) fprintf(f, "DM_MOTION_SENS=%d.%02d\n", ctl_sens / 100, ctl_sens % 100);
    if (ctl_icons[0]) fprintf(f, "DM_BUTTON_ICONS=%s\n", ctl_icons); else if (ctl_xbox) fprintf(f, "DM_XBOX_LABELS=1\n");
    if (ctl_padmap[0]) fprintf(f, "DM_PAD_MAP='%s'\n", ctl_padmap);
    fprintf(f, "DM_LANG=%s\nDM_LANG_FALLBACK=en-US\n", ui_lang ? "en-US" : "pt-BR");   // a game with no language of its own: Peanuts'
    fclose(f); rename(t, p);
}
static int g_shot;   // --shot: nothing is written back
static void save_config(void) {
    if (g_shot) return;
    char tmp[1200]; snprintf(tmp, sizeof tmp, "%s.new", g_config);   // written whole, then renamed: a full disk or a power cut keeps the settings as they were
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "keys=%s\nbuilds=%s\ngames=%s\naddons=%s\nhost=%s\nwindow=%s\nfullscreen=%d\nvolume=%s\nhud=%s\nlang=%s\nwizard=%d\n",
            keys_path, cfg_path(1, builds_dir), cfg_path(0, games_dir), cfg_path(2, addons_dir), host_path, WINDOWS[def_window], def_fullscreen, def_val[D_VOL], def_val[D_HUD],
            ui_lang ? "en" : "pt", wizard_done);
    fprintf(f, "order=%d\nscale=%d\nauto_saves=%d\ntheme=%d\nrview=%d\ndetail=%d\nkits=%d\n", lib_order, ui_scale, auto_saves, ui_theme, lib_view_r, ui_detail, gk_on);
    fprintf(f, "rumble=%d\nrumble_gain=%d\nmotion=%d\ngyro_invert_h=%d\ngyro_invert_v=%d\ngyro_sens=%d\nxbox_labels=%d\nbutton_icons=%s\npad_map=%s\n",
            ctl_rumble, ctl_rumble_gain, ctl_motion, ctl_inv_h, ctl_inv_v, ctl_sens, ctl_xbox, ctl_icons, ctl_padmap);
    fprintf(f, "game_lang=%s\ngame_lang2=%s\ndefs=1\nold_hud=%s\nold_volume=%s\n", def_val[D_LANG], def_val[D_LANG2][0] ? def_val[D_LANG2] : "en-US", def_old_hud, def_old_vol);
    for (int k = 0; k < NDEF; k++) if (k != D_HUD && k != D_VOL && k != D_LANG && k != D_LANG2 && strcmp(def_val[k], DEF_FACT[k])) fprintf(f, "def.%s=%s\n", DEF_KEY[k], def_val[k]);   // those four keep the names they had
    int bad = ferror(f); if (fclose(f) || bad || rename(tmp, g_config)) { unlink(tmp); fprintf(stderr, "nxb: could not write %s\n", g_config); }
    write_lang();
    write_controls();
}
// The settings.ini of a game that has none yet, with Settings › Games' defaults (the game's page and its in-game menu then own it)
static void defs_note_ini(const char *dir);   // ui.c: which of them came from the defaults
static void ensure_game_settings(game_t *g) {
    mkdir_p(g->save);
    char ini[1300]; snprintf(ini, sizeof ini, "%s/settings.ini", g->save);
    if (is_file(ini)) return;
    FILE *f = fopen(ini, "w");
    if (!f) return;
    fprintf(f, "window=%s\nvolume=%s\nmute=0\nhud=%s\nfullscreen=%d\nmenu_size=%s\n", WINDOWS[def_window], def_val[D_VOL], def_val[D_HUD], def_fullscreen, def_val[D_MENU]);
    fclose(f);
    if (g->dir[0]) defs_note_ini(g->dir);
}

// ------------------------------------------------------------------ picker
typedef struct { char name[320]; int kind; } entry_t;   // 0 dir, 1 file, 2 "use this"
static entry_t ent[4096]; static int nent;
enum { PICK_GAMES, PICK_ADDONS, PICK_BKEYS, PICK_SKEYS, PICK_BUILDS, PICK_HOST, PICK_COPYDEST, PICK_CHEAT, PICK_MOD, PICK_SAVE, PICK_N };
static const char *PICK_TITLE[] = {
    "Pasta dos jogos  ·  Games folder", "Updates e DLCs  ·  Updates and DLC", "prod.keys", "prod.keys",
    "Onde instalar os jogos  ·  Where games go", "Host (nxhost)", "Copiar / mover para  ·  Copy / move to",
    "Arquivo de cheats (.txt)  ·  Cheat file (.txt)", "Pasta do mod  ·  Mod folder", "Pasta do save  ·  Save folder"
};
void ui_copy_pick_done(const char *path);   // ui.c
void ui_cheat_pick_done(const char *path);  // ui.c: a cheat file to import
void ui_mod_pick_done(const char *path);    // ui.c: a mod folder to import
void ui_save_pick_done(const char *path);   // extras.c: a folder with a save to import
static int pick_mode;
static int pick_active;
static char pick_path[1200]; static int pick_sel, pick_top;

static int pick_dir_mode(int m) { return m == PICK_GAMES || m == PICK_ADDONS || m == PICK_BUILDS || m == PICK_COPYDEST || m == PICK_MOD || m == PICK_SAVE; }
static int pick_file_ok(const char *name) {
    if (pick_mode == PICK_BKEYS || pick_mode == PICK_SKEYS) return keys_ext(name);
    if (pick_mode == PICK_CHEAT) { const char *e = strrchr(name, '.'); return e && !strcasecmp(e, ".txt"); }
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
            if (e->d_name[0] == '.' && pick_mode != PICK_SAVE) continue;   // the emulators keep their saves in ~/.local/share and the like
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
static void pick_enter(void);
// Desktop Mode (no gamescope, a real desktop session): the system's own file dialog, kdialog (KDE, SteamOS) or zenity. Game Mode, or no
// dialog installed, uses the in-app picker (ui.c, laid out like Steam's). 1: handled (chosen or cancelled), 0: use the in-app one.
static int pick_system(void) {
    const char *xd = getenv("XDG_CURRENT_DESKTOP"), *vd = getenv("SDL_VIDEODRIVER");
    if (getenv("NXB_NO_SYSDIALOG") || getenv("GAMESCOPE_WAYLAND_DISPLAY") || (xd && strcasestr(xd, "gamescope"))) return 0;
    if ((vd && !strcmp(vd, "offscreen")) || (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY"))) return 0;
    int dir = pick_dir_mode(pick_mode);
    int pfd[2]; if (pipe(pfd)) return 0;
    pid_t p = fork();
    if (p == 0) {
        dup2(pfd[1], 1); close(pfd[0]); close(pfd[1]);
        int dn = open("/dev/null", O_WRONLY); if (dn >= 0) { dup2(dn, 2); close(dn); }
        execlp("sh", "sh", "-c",
               "if command -v kdialog >/dev/null 2>&1; then "
               "  if [ \"$1\" = d ]; then exec kdialog --title \"$2\" --getexistingdirectory \"$3\"; else exec kdialog --title \"$2\" --getopenfilename \"$3\"; fi; "
               "elif command -v zenity >/dev/null 2>&1; then "
               "  if [ \"$1\" = d ]; then exec zenity --file-selection --directory --title=\"$2\" --filename=\"$3/\"; else exec zenity --file-selection --title=\"$2\" --filename=\"$3/\"; fi; "
               "else exit 99; fi",
               "sh", dir ? "d" : "f", PICK_TITLE[pick_mode], pick_path, (char *)NULL);
        _exit(99);
    }
    close(pfd[1]);
    if (p < 0) { close(pfd[0]); return 0; }
    char out[1300] = ""; size_t n = 0; ssize_t r;
    while ((r = read(pfd[0], out + n, sizeof out - 1 - n)) > 0 || (r < 0 && errno == EINTR)) if (r > 0) n += (size_t)r;
    out[n] = 0; close(pfd[0]);
    int ws = 0; while (waitpid(p, &ws, 0) < 0 && errno == EINTR) {}
    int rc = WIFEXITED(ws) ? WEXITSTATUS(ws) : -1;
    if (rc == 99) return 0;   // no dialog on this system
    out[strcspn(out, "\r\n")] = 0;
    fprintf(stderr, "nxb: system dialog: %d \"%s\"\n", rc, out);
    if (rc || !out[0]) { pick_active = 0; return 1; }   // cancelled
    if (dir) {
        if (!is_dir(out)) return 0;
        snprintf(pick_path, sizeof pick_path, "%s", out); scan_pick();
        for (int i = 0; i < nent; i++) if (ent[i].kind == 2) { pick_sel = i; pick_enter(); break; }
        return 1;
    }
    char *sl = strrchr(out, '/'); if (!sl) return 0;
    *sl = 0; snprintf(pick_path, sizeof pick_path, "%s", out[0] ? out : "/"); scan_pick();
    for (int i = 0; i < nent; i++) if (ent[i].kind == 1 && !strcmp(ent[i].name, sl + 1)) { pick_sel = i; pick_enter(); return 1; }
    snprintf(msg, sizeof msg, "%s", ui_lang ? "That file can't be used here" : "Esse arquivo não serve aqui"); msg_until = sdl.GetTicks() + 4000;
    return 1;   // stays open in the in-app picker, in that folder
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
    else if (mode == PICK_SAVE) start = g_home;
    else if (mode == PICK_CHEAT || mode == PICK_MOD) { static char dl[1100]; snprintf(dl, sizeof dl, "%s/Downloads", g_home); start = is_dir(dl) ? dl : g_home; }
    snprintf(pick_path, sizeof pick_path, "%s", start);
    if (from_file) {   // a file was given: open its folder
        char *sl = strrchr(pick_path, '/');
        if (sl == pick_path) snprintf(pick_path, sizeof pick_path, "/"); else if (sl) *sl = 0;
    }
    if (!is_dir(pick_path)) snprintf(pick_path, sizeof pick_path, "%s", g_src);
    pick_active = 1;
    scan_pick();
    pick_system();
}
static void pick_return(void) { pick_active = 0; cache_clear(); }

static void migrate_saves(const char *from, const char *to);
static void pick_enter(void) {
    if (pick_sel < 0 || pick_sel >= nent) return;
    entry_t *e = &ent[pick_sel];
    char full[1400]; snprintf(full, sizeof full, "%s/%s", pick_path, e->name);
    if (e->kind == 2) {
        if (pick_mode == PICK_GAMES) {
            cfg_lost[0].want[0] = 0; snprintf(games_dir, sizeof games_dir, "%s", pick_path); save_config(); detect_games();
            autohost_done = 0; auto_host_queue(); pick_return();
        } else if (pick_mode == PICK_ADDONS) {
            cfg_lost[2].want[0] = 0; snprintf(addons_dir, sizeof addons_dir, "%s", pick_path); save_config(); detect_games(); pick_return();
        } else if (pick_mode == PICK_BUILDS) {
            char old[1024]; snprintf(old, sizeof old, "%s", builds_dir);
            cfg_lost[1].want[0] = 0; snprintf(builds_dir, sizeof builds_dir, "%s", pick_path); mkdir_p(builds_dir);
            migrate_saves(old, builds_dir);
            save_config(); scan_library(); detect_games(); pick_return();
        } else if (pick_mode == PICK_COPYDEST) {
            char p[1200]; snprintf(p, sizeof p, "%s", pick_path); pick_return(); ui_copy_pick_done(p);
        } else if (pick_mode == PICK_MOD) {
            char p[1200]; snprintf(p, sizeof p, "%s", pick_path); pick_return(); ui_mod_pick_done(p);
        } else if (pick_mode == PICK_SAVE) {
            char p[1200]; snprintf(p, sizeof p, "%s", pick_path); pick_return(); ui_save_pick_done(p);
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
        case PICK_CHEAT: pick_return(); ui_cheat_pick_done(full); break;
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
    int phase;          // 0 = the game pipeline, 1 = building the game's own nxhost, 2 = a new DLC on its own (pn_dlc.py)
    int host_only;      // the game is already built: only its nxhost is missing
    char final[1400];   // <builds>/<Game Name>, where the finished game goes
    char tid[17];
} bld;
static int qpaused;     // the queue stopped after a game; "Retomar fila" starts the next

// Each installation's whole output, beside the games: <builds>/.logs/<titleID>.log (the one before it as <titleID>.prev.log). The screen keeps only the
// last 64 KB, and nothing after the builder closed: a failed installation could not be looked at afterwards
static FILE *g_blog;
static char g_blog_path[1300];
static size_t log_from;   // where this job begins in bld.tail, which keeps the ones before it: the reason of a failure is looked for from here
static void blog_open(const char *tid, int append) {
    if (!append) log_from = bld.len;
    if (g_blog) { fclose(g_blog); g_blog = NULL; }
    if (!builds_dir[0] || !tid || !tid[0]) return;
    char d[1250], prev[1350]; snprintf(d, sizeof d, "%s/.logs", builds_dir); mkdir_p(d);
    snprintf(g_blog_path, sizeof g_blog_path, "%s/%s.log", d, tid);
    if (!append) { snprintf(prev, sizeof prev, "%s/%s.prev.log", d, tid); rename(g_blog_path, prev); }
    g_blog = fopen(g_blog_path, append ? "a" : "w");
    if (g_blog) { time_t t = time(NULL); char ts[40]; strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", localtime(&t)); fprintf(g_blog, "# nxb %s: %s\n", NXB_VERSION, ts); fflush(g_blog); }
}
static void blog_close(void) { if (g_blog) { fclose(g_blog); g_blog = NULL; } }
static void build_append(const char *d, size_t n) {
    if (g_blog) { fwrite(d, 1, n, g_blog); if (memchr(d, '\n', n)) fflush(g_blog); }
    if (n > sizeof bld.tail) { d += n - sizeof bld.tail; n = sizeof bld.tail; }
    if (bld.len + n > sizeof bld.tail) {
        size_t drop = bld.len + n - sizeof bld.tail;
        memmove(bld.tail, bld.tail + drop, bld.len - drop);
        bld.len -= drop; log_from = log_from > drop ? log_from - drop : 0;
    }
    memcpy(bld.tail + bld.len, d, n); bld.len += n;
    bld.tail[bld.len] = 0;
}
// ------------------------------------------------------------------ build progress
// The tools already report progress: the importer prints "  [ 12.3s] base/romfs 2048 / 5500 MiB" (carriage
// returns, once per MiB) and the packer prints "stage: <what>" and "stage: <what>: 123 of 456 MB".
// The build's steps, in the order they run, and their share of the bar (about their share of a first build's time, shader
// caches empty): the game's own host first (nxb), the import to .nup, the pack's steps, the shader translation, the end.
enum { SEG_HOST, SEG_IMPORT, SEG_PACK, SEG_SHADERS, SEG_END, SEG_N };
static const int SEG_LO[SEG_N + 1] = {0, 8, 30, 42, 96, 100};
static struct {
    int pct;             // 0..100, only grows
    int eta_sec;         // -1 while unknown
    char stage[160];
    uint64_t start;      // SDL ticks of this build's start
    int seg;             // the step now (SEG_*), -1 before the first
    uint64_t seg_start;  // SDL ticks of its start
    double seg_frac;     // how far into it, 0..1 (-1: the step tells no counts)
    int est;             // the whole build's estimate (ui.c job_estimate), 0 not asked yet, -1 none
} prog;
static int job_estimate(void);   // ui.c: seconds, -1 without one
static int qtotal;       // games started together in the queue (0 = a single build)
static char pline[4096]; static size_t plen;   // the line being assembled from the child's output

static void prog_start(uint64_t now) {
    memset(&prog, 0, sizeof prog);
    prog.pct = 0; prog.eta_sec = -1; prog.start = now;
    prog.seg = -1; prog.seg_frac = -1;
    snprintf(prog.stage, sizeof prog.stage, "%s", ui_lang ? "preparing" : "preparando");
    plen = 0;
}
static void prog_set(int pct, const char *stage) {
    if (pct > prog.pct) prog.pct = pct > 100 ? 100 : pct;
    if (stage && *stage) snprintf(prog.stage, sizeof prog.stage, "%s", stage);
}
// step seg, frac of the way through it (-1: no count), its text. A step never goes back: a later line of an earlier step
// (the packer's own "wrote" lines, say) leaves the bar where it is
static void prog_seg(int seg, double frac, const char *stage) {
    if (seg < prog.seg) { if (stage && *stage) snprintf(prog.stage, sizeof prog.stage, "%s", stage); return; }
    if (seg != prog.seg) { prog.seg = seg; prog.seg_start = sdl.GetTicks ? sdl.GetTicks() : 0; prog.seg_frac = -1; }
    if (frac >= 0) prog.seg_frac = frac > 1 ? 1 : frac;
    double f = prog.seg_frac < 0 ? 0 : prog.seg_frac;
    prog_set(SEG_LO[seg] + (int)((SEG_LO[seg + 1] - SEG_LO[seg]) * f), stage);
}
// returns 1 when the line is only progress (the log then keeps it out: it would flood the buffer)
static int prog_line(const char *ln) {
    char step[160], s[220]; long long a = 0, b = 0;
#define T(pt, en) (ui_lang ? (en) : (pt))
    // nxb: the game's own host, first (link7.sh compiles, then "LINK OK")
    if (!strncmp(ln, "host: building", 14)) { prog_seg(SEG_HOST, 0, T("compilando o host do jogo", "building the game's host")); return 0; }
    if (!strncmp(ln, "LINK OK", 7) || !strncmp(ln, "host: DM_SLOT_TLS_NEG", 21)) { prog_seg(SEG_HOST, 1, T("host do jogo pronto", "the game's host is ready")); return 0; }
    // nximport_cli: "  [ 12.3s] base/romfs 2048 / 5500 MiB" (carriage returns, once per MiB), then "wrote <x>.nup in 95.2s"
    static int dl_at, dl_of;   // a DLC job (pn_dlc.py): the file it imports now, of how many
    if (strstr(ln, "MiB") && sscanf(ln, " [%*[^]]] %159s %lld / %lld", step, &a, &b) == 3 && b > 0) {
        if (g_dlc_job && dl_of) snprintf(s, sizeof s, T("importando a DLC %d de %d  ·  %lld / %lld MiB", "importing DLC %d of %d  ·  %lld / %lld MiB"), dl_at, dl_of, a, b);
        else snprintf(s, sizeof s, "%s %s  ·  %lld / %lld MiB", T("importando", "importing"), step, a, b);
        prog_seg(SEG_IMPORT, g_dlc_job && dl_of ? (dl_at - 1 + (double)a / (double)b) / dl_of : (double)a / (double)b, s);
        return 1;
    }
    if (g_dlc_job && !strncmp(ln, "importing into", 14)) {
        const char *q = strrchr(ln, '('); dl_at = dl_of = 0; if (!q || sscanf(q, "(%d of %d", &dl_at, &dl_of) != 2 || dl_of < 1) dl_at = dl_of = 1;
        snprintf(s, sizeof s, T("importando a DLC %d de %d", "importing DLC %d of %d"), dl_at, dl_of); prog_seg(SEG_IMPORT, (double)(dl_at - 1) / dl_of, s); return 0;
    }
    if (strstr(ln, "importing into")) { prog_seg(SEG_IMPORT, 0, T("importando", "importing")); return 0; }
    if (!g_dlc_job && !strncmp(ln, "wrote ", 6) && strstr(ln, ".nup")) { prog_seg(SEG_IMPORT, 1, T("importação concluída", "import done")); return 0; }
    if (strstr(ln, "looking for shaders in the DLC")) { prog_seg(g_dlc_job ? SEG_PACK : SEG_END, -1, T("procurando os shaders da DLC", "looking for the DLC's shaders")); return 0; }
    // vk_android_build.py: "progress 1234 1548 translating"
    if (sscanf(ln, "progress %lld %lld %159s", &a, &b, step) == 3 && b > 0) {
        snprintf(s, sizeof s, "%s  ·  %lld / %lld", T("traduzindo os shaders", "translating the shaders"), a, b);
        prog_seg(SEG_SHADERS, (double)a / (double)b, s);
        return 1;
    }
    if (strstr(ln, "translating") || strstr(ln, "shader library")) { prog_seg(SEG_SHADERS, -1, T("traduzindo os shaders", "translating the shaders")); return 0; }
    if (strstr(ln, "checking the saved shaders")) { prog_seg(SEG_SHADERS, -1, T("conferindo os shaders salvos", "checking the saved shaders")); return 0; }
    // pack_android.py: "stage: <what>" and "stage: <what>: 123 of 456 MB"
    if (sscanf(ln, "stage: %159[^:]: %lld of %lld MB", step, &a, &b) == 3 && b > 0) {
        prog_seg(SEG_PACK, (double)a / (double)b, step);
        return 0;
    }
    if (!strncmp(ln, "stage: ", 7)) { prog_seg(SEG_PACK, -1, ln + 7); return 0; }
    // the end of the pack (only after the shaders: the earlier steps write files too)
    if (prog.seg >= SEG_SHADERS && (strstr(ln, "pack.tsv") || strstr(ln, "[ok]"))) { prog_seg(SEG_END, 0.5, T("finalizando", "finishing")); return 0; }
#undef T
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
    double rest;
    double seg_el = prog.seg >= 0 ? (double)((uint32_t)now - (uint32_t)prog.seg_start) / 1000.0 : 0;
    if (!prog.est) prog.est = job_estimate();
    // until the shaders are being counted, the estimate made from their number: the import's pace says nothing of them (15 s of 8 minutes for Bravely Default II)
    if (prog.est > 0 && prog.est > (int)el && (prog.seg < SEG_SHADERS || (prog.seg == SEG_SHADERS && prog.seg_frac <= 0.03))) rest = prog.est - (double)el;
    else if (prog.seg >= 0 && prog.seg_frac > 0.03 && seg_el >= 5) {
        // the rest of this step at its own pace, then the steps after it at the pace of the build so far
        double here = seg_el * (1.0 - prog.seg_frac) / prog.seg_frac;
        double after = (double)(100 - SEG_LO[prog.seg + 1]) * (double)el / (double)prog.pct;
        rest = here + after;
    } else {
        rest = (double)el * 100.0 / (double)prog.pct - (double)el;
    }
    int eta = rest > 0 ? (int)(rest + 0.5) : 0;
    // smoothed: the phases have different speeds, a jumpy number is worse than a slightly wrong one
    prog.eta_sec = prog.eta_sec < 0 ? eta : (int)(0.7 * (double)prog.eta_sec + 0.3 * (double)eta);
}
static void fmt_eta(int sec, char *out, size_t n) {
    if (sec < 0) { snprintf(out, n, "%s", ui_lang ? "working it out" : "calculando"); return; }
    if (sec < 60) snprintf(out, n, "~%d s", sec);
    else if (sec < 3600) snprintf(out, n, "~%d min", (sec + 30) / 60);
    else snprintf(out, n, "~%d h %02d min", sec / 3600, (sec % 3600) / 60);
}

static void rm_rf(const char *path) {
    { struct stat ls; if (lstat(path, &ls) == 0 && S_ISLNK(ls.st_mode)) { unlink(path); return; } }
    DIR *d = opendir(path);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char full[1600]; snprintf(full, sizeof full, "%s/%s", path, e->d_name);
            struct stat ls;   // a symlink (a game's mods/ link into Peanuts Mods, android-pack-mods/shaders) goes, never what it points to
            if (lstat(full, &ls) == 0 && S_ISDIR(ls.st_mode)) rm_rf(full); else unlink(full);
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

static int copy_file(const char *src, const char *dst);
static void build_env(void);
// A game folder runs on its own, on this console or copied to another one: everything run.sh names is inside the
// folder (the .nup, the pack, nxhost, save/, the font, cache/), so the folder needs no builder, no tools and no keys
// (the host reads the .nup; only the DM_NSP_ROMFS diagnostic opens dumps with keys).
//   fonts/<name>.ttf  the TrueType font the builder found, served as the console's standard shared font
//   lib/              extra libraries the toolchain ships (copied when there are any)
//   cache/            DM_TEMP: the Vulkan pipeline cache and the runtime's data, per game (the GPU driver checks
//                     the cache's header, so a cache from the other console is dropped and made again)
//   game.env          this game's options (the builder's game page): environment switches, exported before the host starts
//   logs/             the host's output of the last run (last-run.log) and the one before (previous-run.log): a run started from
//                     Steam has no other log (Steam drops a non-Steam shortcut's output)
#include "ext_font.h"
#define LAUNCHER_TAG "# nxb-launcher 20"   // 20: started from a shortcut, it looks for a new version of the app (DM_NEWVER); 19: the in-game menu's Restart is a new run of this file (DM_RESTART_FILE); 18: the DLC's own shaders (dlc/pn-shaders), and the DLC on a card without links; 16: the DLC (DM_AOC_DIR from the pack's aoc rows); 17: and dlc/<index>.nup (pn_dlc.py); 15: the SD card (DM_SDCARD, DM_SDCARD_OVERLAY: Skyline's log, Cobalt's mods); 11: TMPDIR = cache/ (the RAM saver); 12: the generic host's profile (DM_PROFILE_PATH); 13: the build with mods (NXB_MOD_PACK) and the mods' shaders (DM_VK_SHLIB_MODS); 14: the build with mods' own profile.bin
static int font_out(const char *path, const unsigned char *data, size_t n) {   // ui_font.h / ext_font.h onto the disk, when not there already
    struct stat st;
    if (!stat(path, &st) && st.st_size == (off_t)n) return 1;
    char d[1900]; snprintf(d, sizeof d, "%s", path); char *sl = strrchr(d, '/'); if (sl) { *sl = 0; mkdir_p(d); }
    char tmp[1900]; snprintf(tmp, sizeof tmp, "%s.part", path);
    FILE *f = fopen(tmp, "wb"); if (!f) return 0;
    int ok = fwrite(data, 1, n, f) == n; ok &= fclose(f) == 0;
    if (ok && !rename(tmp, path)) return 1;
    unlink(tmp); return 0;
}
static void game_folder_portable(const char *dir) {
    char p[1600];
    snprintf(p, sizeof p, "%s/fonts", dir);
    const char *fb = strrchr(font_file, '/');
    if (font_file[0] && fb) {
        char dst[1800]; snprintf(dst, sizeof dst, "%s%s", p, fb);
        if (!is_file(dst)) { mkdir_p(p); if (!copy_file(font_file, dst)) fprintf(stderr, "nxb: copy %s failed\n", font_file); }
    }
    {   // the in-game menu's font (ui_font.h, Lexend): its own folder, so the fonts/*.ttf that run.sh hands the game as the standard font never picks it
        char mf[1800]; snprintf(mf, sizeof mf, "%s/menu/Lexend-Regular.ttf", p);
        if (!font_out(mf, NX_UI_FONT, sizeof NX_UI_FONT)) fprintf(stderr, "nxb: %s: could not write the menu font\n", dir);
    }
    {   // the button icons' font (ext_font.h): games draw their button prompts with it
        char ef[1800]; snprintf(ef, sizeof ef, "%s/nintendo_ext.ttf", p);
        struct stat st;
        if (stat(ef, &st) || st.st_size != (off_t)sizeof NX_EXT_FONT) {
            mkdir_p(p);
            char tmp[1900]; snprintf(tmp, sizeof tmp, "%s.part", ef);
            FILE *f = fopen(tmp, "wb");
            if (f) { int ok = fwrite(NX_EXT_FONT, 1, sizeof NX_EXT_FONT, f) == sizeof NX_EXT_FONT; ok &= fclose(f) == 0; if (ok) rename(tmp, ef); else unlink(tmp); }
        }
    }
    char lib[1200]; snprintf(lib, sizeof lib, "%s/lib", g_port);
    DIR *d = opendir(lib);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d))) {
            if (e->d_name[0] == '.') continue;
            char s[1500], t[1800]; snprintf(s, sizeof s, "%s/%s", lib, e->d_name);
            snprintf(t, sizeof t, "%s/lib/%s", dir, e->d_name);
            if (!is_file(s) || is_file(t)) continue;
            snprintf(p, sizeof p, "%s/lib", dir); mkdir_p(p);
            if (copy_file(s, t)) chmod(t, 0755);
        }
        closedir(d);
    }
    snprintf(p, sizeof p, "%s/cache", dir); mkdir_p(p);
}
static void write_game_launcher(const char *dir, const char *nupname, const char *tid) {
    game_folder_portable(dir);
    char path[1400], tmp[1420]; snprintf(path, sizeof path, "%s/run.sh", dir); snprintf(tmp, sizeof tmp, "%s.new", path);
    FILE *f = fopen(tmp, "w");   // a file of its own, then renamed: a game started from Steam may be running this one now, and a shell reads its script as it goes
    if (!f) return;
    fprintf(f,
            "#!/bin/sh\n"
            LAUNCHER_TAG "\n"
            "# Runs this game on its own: a shortcut to this file behaves like any other game. The folder can be\n"
            "# copied to another console as it is: every path below is inside it.\n"
            "D=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n"
            "cd \"$D\" || exit 1\n"
            "# the in-game menu's Restart: the host leaves that file and ends, and this file runs again from the start, with the environment it was started with\n"
            "if [ -z \"$PN_RUN\" ]; then\n"
            "  R=\"$D/cache/.restart\"; mkdir -p \"$D/cache\"; rm -f \"$R\"\n"
            "  trap 'kill -TERM $C 2>/dev/null' TERM INT HUP\n"
            "  while :; do\n"
            "    PN_RUN=1 DM_RESTART_FILE=\"$R\" sh \"$D/run.sh\" \"$@\" &\n"
            "    C=$!; wait $C; RC=$?; while kill -0 $C 2>/dev/null; do wait $C; RC=$?; done\n"
            "    [ -f \"$R\" ] || exit $RC\n"
            "    rm -f \"$R\"; export PN_NOVER=1\n"
            "  done\n"
            "fi\n"
            "export DM_ROMFS=\"$D/%s\"\n"
            "export DM_SAVE=\"$D/save\"\n"
            "export DM_TEMP=\"$D/cache\"\n"
            "mkdir -p \"$DM_SAVE\" \"$DM_TEMP\"\n"
            "# the RAM saver's files (DM_MEM_FILEBACK: unlinked, gone when the game ends) on this folder's disk, not in /tmp, which is often RAM itself\n"
            "export TMPDIR=\"$DM_TEMP\"\n"
            "# only this folder's own libraries: a start from Steam brings Steam's runtime folders, whose FFmpeg (another build of the\n"
            "# same version) crashed the movies\n"
            "unset LD_LIBRARY_PATH\n"
            "[ -d \"$D/lib\" ] && export LD_LIBRARY_PATH=\"$D/lib\"\n"
            "# the host's mod libraries (build_host.sh: engine/mods/<name>), opened only when the game's code names one of their gates\n"
            "M=\"\"; for F in \"$D\"/lib/libpn_mod_*.so; do [ -f \"$F\" ] && M=\"${M:+$M:}$F\"; done; [ -n \"$M\" ] && export DM_MOD_LIBS=\"$M\"\n"
            "for F in \"$D\"/fonts/*.ttf; do [ -f \"$F\" ] && [ \"${F##*/}\" != nintendo_ext.ttf ] && export DM_SHARED_FONT=\"$F\" && break; done\n"
            "# the button icons (A, B, X, Y, +, -, ...) that games draw their prompts with\n"
            "[ -f \"$D/fonts/nintendo_ext.ttf\" ] && export DM_SHARED_FONT_EXT=\"$D/fonts/nintendo_ext.ttf\"\n"
            "# the in-game menu's own font (the builder's), not the game's\n"
            "for F in \"$D\"/fonts/menu/*.ttf; do [ -f \"$F\" ] && export DM_MENU_FONT=\"$F\" && break; done\n"
            "export DM_X11_QUIT=1\n"
            "# the controls for every game (the builder's Settings > Controls), then this game's options (its game page), which win\n"
            "[ -f \"$HOME/.config/peanuts/controls.env\" ] && { set -a; . \"$HOME/.config/peanuts/controls.env\"; set +a; }\n"
            "[ -f \"$D/game.env\" ] && { set -a; . \"$D/game.env\"; set +a; }\n"
            "# the game's cheats and mods (its page's Mods & cheats) are named from the game folder: made whole here\n"
            "case \"$DM_CHEATS\" in \"\"|/*) ;; *) export DM_CHEATS=\"$D/$DM_CHEATS\" ;; esac\n"
            "if [ -n \"$DM_ROMFS_OVERLAY\" ]; then O=\"\"; IFS=:; for P in $DM_ROMFS_OVERLAY; do case \"$P\" in /*) ;; *) P=\"$D/$P\" ;; esac; O=\"${O:+$O:}$P\"; done; unset IFS; export DM_ROMFS_OVERLAY=\"$O\"; fi\n"
            "if [ -n \"$DM_VK_SHLIB_MODS\" ]; then O=\"\"; IFS=:; for P in $DM_VK_SHLIB_MODS; do case \"$P\" in /*) ;; *) P=\"$D/$P\" ;; esac; O=\"${O:+$O:}$P\"; done; unset IFS; export DM_VK_SHLIB_MODS=\"$O\"; fi\n"
            "if [ -n \"$DM_SDCARD_OVERLAY\" ]; then O=\"\"; IFS=:; for P in $DM_SDCARD_OVERLAY; do case \"$P\" in /*) ;; *) P=\"$D/$P\" ;; esac; O=\"${O:+$O:}$P\"; done; unset IFS; export DM_SDCARD_OVERLAY=\"$O\"; fi\n"
            "# the game's SD card (mods with code use it: Skyline's log, Cobalt's mods and config): its own folder, which takes the writes\n"
            "[ -n \"$DM_SDCARD\" ] || export DM_SDCARD=\"$D/sdcard\"\n"
            "# the game built with the code of its mods (Mods & cheats > Build with the mods' code), when its mods with code are on; else the game's own\n"
            "PK=\"$D/%s-work/android-pack\"\n"
            "[ \"$NXB_MOD_PACK\" = 1 ] && [ -f \"$D/%s-work/android-pack-mods/pack.tsv\" ] && PK=\"$D/%s-work/android-pack-mods\"\n"
            "# the game's DLC: the pack's aoc rows (index, its addon package in the .nup) as DM_AOC_DIR/<index>.nup links to the game's .nup (hle_fs.c aoc_dir, as the Android launcher\n"
            "# makes them); a .nup without that add-on is one [RED] line and the game runs without it (dm_aoc_usable)\n"
            "A=\"$D/cache/aoc\"; rm -rf \"$A\"; mkdir -p \"$A\"\n"
            "# (a card that takes no links, exFAT: they go in this session's own folder)\n"
            "ln -s x \"$A/.l\" 2>/dev/null && rm -f \"$A/.l\" || { rm -rf \"$A\"; A=\"${XDG_RUNTIME_DIR:-/tmp}/peanuts-aoc-%s\"; rm -rf \"$A\"; mkdir -p \"$A\"; }\n"
            "if [ -f \"$PK/pack.tsv\" ] && grep -q \"^aoc\t\" \"$PK/pack.tsv\"; then\n"
            "  grep \"^aoc\t\" \"$PK/pack.tsv\" | while IFS=\"$(printf \"\\t\")\" read -r _ I _; do ln -sf \"$DM_ROMFS\" \"$A/$I.nup\"; done\n"
            "  export DM_AOC_DIR=\"$A\"\n"
            "fi\n"
            "# DLC added after the installation (Install > Updates > New DLC: pn_dlc.py): dlc/<index>.nup, each a link to the .nup it was imported into\n"
            "if [ -d \"$D/dlc\" ]; then for F in \"$D\"/dlc/*.nup; do B=$(basename \"$F\" .nup); case \"$B\" in \"\"|*[!0-9]*) continue ;; esac\n"
            "  [ -e \"$F\" ] || continue; ln -sf \"$(readlink -f \"$F\")\" \"$A/$B.nup\"; export DM_AOC_DIR=\"$A\"; done; fi\n"
            "# the shaders the DLC brings and the game's library lacks (pn_dlc.py shaders), of the same version as that library\n"
            "for V in \"$PK\"/shaders/v-*; do F=\"$D/dlc/pn-shaders/${V##*/}/dmsh_vk.lib\"; [ -f \"$F\" ] && export DM_VK_SHLIB_MODS=\"$F${DM_VK_SHLIB_MODS:+:$DM_VK_SHLIB_MODS}\"; done\n"
            "# the host's output: this run's and the one before (a run from Steam has no other log)\n"
            "mkdir -p \"$D/logs\"\n"
            "[ -f \"$D/logs/last-run.log\" ] && mv -f \"$D/logs/last-run.log\" \"$D/logs/previous-run.log\"\n"
            "# started from a shortcut (from the app, PN_NOVER: the app looks for itself): whether the app has a newer version than the one installed here. Beside the\n"
            "# start, never before it; the number goes into a file, and the host shows it for a few seconds (DM_NEWVER). Without the app, or without a connection: nothing\n"
            "V=$(cat \"$HOME/.config/peanuts/app\" 2>/dev/null); rm -f \"$D/cache/.newver\"\n"
            "if [ -n \"$V\" ] && [ -z \"$PN_NOVER\" ]; then\n"
            "  export DM_NEWVER=\"$D/cache/.newver\"\n"
            "  (\n"
            "    unset LD_PRELOAD LD_LIBRARY_PATH; U=\"${PN_UPD_API:-" UPD_API "}\"\n"
            "    T=$( { curl -sSL --fail --max-time 12 \"$U\" || wget -q -T 12 -O - \"$U\"; } | tr ',' '\\n' | sed -n 's/.*\"tag_name\": *\"v*\\([0-9][0-9.]*\\)\".*/\\1/p' | head -n 1)\n"
            "    [ -n \"$T\" ] && awk -v a=\"$V\" -v b=\"$T\" 'BEGIN { split(a, x, \".\"); split(b, y, \".\"); for (i = 1; i <= 3; i++) { if (y[i] + 0 > x[i] + 0) exit 0; if (y[i] + 0 < x[i] + 0) exit 1 } exit 1 }' \\\n"
            "      && echo \"$T\" > \"$DM_NEWVER.part\" && mv -f \"$DM_NEWVER.part\" \"$DM_NEWVER\"\n"
            "  ) > /dev/null 2>&1 < /dev/null &\n"
            "fi\n"
            "# the play time: one line per run in playtime.tsv (start, seconds, exit code), read by the builder's library\n"
            "S=$(date +%%s)\n"
            "# the generic host (one binary for every game) reads the game's profile from these files (build_host.sh writes them beside it)\n"
            "# (the build with mods brings its own when a mod adds a part of the game's code: its module list is not the game's)\n"
            "if [ -f \"$PK/profile.bin\" ]; then export DM_PROFILE_PATH=\"$PK/profile.bin\" DM_PROFILE_SEED=\"$D/nxhost.seed\"\n"
            "elif [ -f \"$D/nxhost.profile\" ]; then export DM_PROFILE_PATH=\"$D/nxhost.profile\" DM_PROFILE_SEED=\"$D/nxhost.seed\"; fi\n"
            "\"$D/nxhost\" \"$PK\" \"$@\" > \"$D/logs/last-run.log\" 2>&1 &\n"
            "P=$!\n"
            "trap 'kill -TERM $P 2>/dev/null' TERM INT HUP\n"
            "wait $P; RC=$?\n"
            "while kill -0 $P 2>/dev/null; do wait $P; RC=$?; done\n"
            "printf '%%s\\t%%s\\t%%s\\n' \"$S\" \"$(( $(date +%%s) - S ))\" \"$RC\" >> \"$D/playtime.tsv\"\n"
            "exit $RC\n",
            nupname, tid, tid, tid, tid);
    int bad = ferror(f);
    if (fclose(f) || bad || chmod(tmp, 0755) || rename(tmp, path)) { unlink(tmp); fprintf(stderr, "nxb: could not write %s\n", path); }
}
// game.env lines an older nxb copied from its own run.sh as if a person had put them there: TMPDIR='"$DM_TEMP"', a folder of that very name, so the RAM saver found no place
static void env_heal(const char *dir) {
    char p[1400], t[1420], ln[4400]; snprintf(p, sizeof p, "%s/game.env", dir); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(p, "r"); if (!f) return;
    int bad = 0; while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, "TMPDIR=", 7) && strstr(ln, "$DM_TEMP")) bad++;
    if (!bad) { fclose(f); return; }
    rewind(f); FILE *o = fopen(t, "w"); if (!o) { fclose(f); return; }
    while (fgets(ln, sizeof ln, f)) if (strncmp(ln, "TMPDIR=", 7) || !strstr(ln, "$DM_TEMP")) fputs(ln, o);
    fclose(f); int err = ferror(o); if (fclose(o) || err || rename(t, p)) { unlink(t); return; }
    fprintf(stderr, "nxb: %s: %d stray TMPDIR line(s) taken out of game.env\n", dir, bad);
}
// run.sh of a folder built by an older nxb (absolute paths, keys outside the folder): rewritten once
static void launcher_write(const game_t *g, int force) {
    if (!g->dir[0] || !g->tid[0]) return;
    char path[1400]; snprintf(path, sizeof path, "%s/run.sh", g->dir);
    FILE *f = force ? NULL : fopen(path, "r");
    if (f) {
        char l1[200] = "", l2[200] = "";
        if (!fgets(l1, sizeof l1, f) || !fgets(l2, sizeof l2, f)) l2[0] = 0;
        fclose(f);
        if (!strncmp(l2, LAUNCHER_TAG, strlen(LAUNCHER_TAG))) return;
    }
    // the pack's own folder name (<id>-work) can differ from the .nup's title id (find_pack)
    char tid[64]; snprintf(tid, sizeof tid, "%s", g->tid);
    size_t dl = strlen(g->dir);
    if (!strncmp(g->pack, g->dir, dl) && g->pack[dl] == '/') {
        const char *w = g->pack + dl + 1, *end = strstr(w, "-work/");
        if (end && end - w < (int)sizeof tid) snprintf(tid, sizeof tid, "%.*s", (int)(end - w), w);
    }
    // switches a person added to the old run.sh by hand (export K=V lines) go on in game.env, which the new one reads
    {
        FILE *o = fopen(path, "r"); char ln[600], env[1400]; snprintf(env, sizeof env, "%s/game.env", g->dir);
        if (o) {
            FILE *e = NULL;
            while (fgets(ln, sizeof ln, o)) {
                char k[128], v[400];
                if (sscanf(ln, "export %127[A-Z0-9_]=%399s", k, v) != 2) continue;
                if (!strncmp(k, "DM_ROMFS", 8) || !strcmp(k, "DM_SAVE") || !strcmp(k, "DM_TEMP") || !strcmp(k, "DM_NX_KEYS") || !strcmp(k, "LD_LIBRARY_PATH")
                    || !strcmp(k, "DM_SHARED_FONT") || !strcmp(k, "DM_MENU_FONT") || !strcmp(k, "DM_X11_QUIT") || !strcmp(k, "TMPDIR")) continue;   // the launcher's own (TMPDIR: launcher 11)
                if (!e) e = fopen(env, "a");
                if (e) { fprintf(e, "%s=%s\n", k, v); fprintf(stderr, "nxb: %s: %s kept in game.env\n", g->dir, k); }
            }
            if (e) fclose(e);
            fclose(o);
        }
    }
    env_heal(g->dir);
    const char *bn = strrchr(g->nup, '/');
    write_game_launcher(g->dir, bn ? bn + 1 : g->nup, tid);
    fprintf(stderr, "nxb: %s: run.sh made portable\n", g->dir);
}
static void launcher_upgrade(const game_t *g) { launcher_write(g, 0); }

// the TrueType font of the menus and of the game folders: DM_SHARED_FONT, else the first of font_paths
static int font_pick(void) {
    font_file[0] = 0;
    const char *envf = getenv("DM_SHARED_FONT");
    if (envf && is_file(envf)) snprintf(font_file, sizeof font_file, "%s", envf);
    for (size_t i = 0; !font_file[0] && i < sizeof font_paths / sizeof *font_paths; i++)
        if (is_file(font_paths[i])) snprintf(font_file, sizeof font_file, "%s", font_paths[i]);
    ui_font_file[0] = 0;
    const char *nf = getenv("NXB_FONT");
    if (nf && is_file(nf)) snprintf(ui_font_file, sizeof ui_font_file, "%s", nf);
    else {
        char d[1150]; snprintf(d, sizeof d, "%s/fonts/Lexend-Regular.ttf", g_app);
        if (font_out(d, NX_UI_FONT, sizeof NX_UI_FONT)) snprintf(ui_font_file, sizeof ui_font_file, "%s", d);
        else fprintf(stderr, "nxb: could not write %s: the system font draws the builder\n", d);
    }
    if (ui_font_file[0] && !font_file[0]) snprintf(font_file, sizeof font_file, "%s", ui_font_file);   // no system font at all: games get Lexend too
    return font_file[0] != 0;
}

// The build happens in <builds>/.incoming/<titleID>; on success the .nup, the icon and the pack move to
// <builds>/<Game Name>/, which also gets save/ and run.sh.
static void defs_new_game(const char *dir, const char *tid);   // ui.c
static void save_keep(const game_t *g, const char *tag);       // ui.c
// the folder this game is installed in already, made by another version of it ("Game [titleID][v1179648]"): a new version goes into it, so its save, its settings, its
// DLC, its mods and a Steam shortcut to its run.sh go on. Before 0.3.0 each version got a folder of its own, with an empty save, and the old one stayed beside it
static int installed_in(const char *tid, char *out, size_t n) {
    DIR *d = opendir(builds_dir); struct dirent *e; time_t best = 0; char t[17]; int have = 0;
    while (d && (e = readdir(d))) {
        if (e->d_name[0] == '.' || !strcmp(e->d_name, MODS_ROOT) || !tid_of(e->d_name, t) || strncasecmp(t, tid, 13)) continue;
        char full[1400]; snprintf(full, sizeof full, "%s/%s", builds_dir, e->d_name);
        DIR *g = is_dir(full) ? opendir(full) : NULL; struct dirent *f;
        while (g && (f = readdir(g))) {   // the one with the newest .nup, when an earlier version left two
            size_t l = strlen(f->d_name); struct stat st; char p[1700]; snprintf(p, sizeof p, "%s/%s", full, f->d_name);
            if (l > 4 && !strcasecmp(f->d_name + l - 4, ".nup") && !stat(p, &st) && (!have || st.st_mtime > best)) { best = st.st_mtime; have = 1; snprintf(out, n, "%s", full); }
        }
        if (g) closedir(g);
    }
    if (d) closedir(d);
    return have;
}
// <game>/addons.txt after an installation: the add-ons of the files it was made with (each with its version), those its pack names (a game made again from its own .nup),
// and those in dlc/. One that came in the game's own .nup now, no older than the copy in dlc/, takes its place there
static void addons_write(const char *final, const char *app, const char *pack) {
    static struct { char tid[17]; int ver, now; } ad[1024]; int n = 0; char af[1500], p[1700], ln[600];
    #define ADD(t_, v_, now_) do { int k_ = 0; while (k_ < n && strcasecmp(ad[k_].tid, t_)) k_++; \
        if (k_ == n && n < 1024) { snprintf(ad[n].tid, 17, "%s", t_); ad[n].ver = v_; ad[n++].now = now_; } else if (k_ < n) { if (now_ && (v_) >= ad[k_].ver) ad[k_].ver = v_; if (now_) ad[k_].now = 1; } } while (0)
    static struct { char tid[17]; int ver; } old[1024]; int no = 0;   // what it had: the versions of the add-ons not imported again
    snprintf(af, sizeof af, "%s/addons.txt", final);
    FILE *f = fopen(af, "r");
    while (f && no < 1024 && fgets(ln, sizeof ln, f)) if (strlen(ln) > 16) { int v = -1; if (sscanf(ln + 16, " v%d", &v) != 1) v = -1; snprintf(old[no].tid, 17, "%.16s", ln); old[no++].ver = v; }
    if (f) fclose(f);
    #define OLD(t_) ({ int v_ = -1; for (int k_ = 0; k_ < no; k_++) if (!strcasecmp(old[k_].tid, t_)) v_ = old[k_].ver; v_; })
    unsigned long long base = strtoull(app, NULL, 16) & ~0xFFFull; char t[17], ow[14], ap[14]; snprintf(ap, sizeof ap, "%.13s", app);
    for (int i = 0; i < upd_n; i++) {
        const held_t *h = held_of(upd_sel[i]); const char *b = strrchr(upd_sel[i], '/');
        if (h && h->n) { for (int k = 0; k < h->n; k++) { const title_t *x = &htitle[h->first + k]; if (x->kind == 'd' && !strncasecmp(x->app, ap, 13)) ADD(x->tid, (int)x->ver, 1); } }
        else if (tid_of(upd_sel[i], t) && tid_kind(t, ow) == 'D') ADD(t, ver_of(b ? b + 1 : upd_sel[i]), 1);
    }
    snprintf(p, sizeof p, "%s/pack.tsv", pack); f = fopen(p, "r");
    while (f && fgets(ln, sizeof ln, f)) { unsigned long idx; if (sscanf(ln, "aoc\t%lu\t", &idx) == 1 && idx && idx < 0x10000) { snprintf(t, sizeof t, "%016llX", base + 0x1000 + idx); int v = OLD(t); ADD(t, v, 0); } }
    if (f) fclose(f);
    char dd[1500]; snprintf(dd, sizeof dd, "%s/dlc", final);
    DIR *dl = opendir(dd); struct dirent *de; int gone = 0;
    while (dl && (de = readdir(dl))) {
        char *end; unsigned long idx = strtoul(de->d_name, &end, 10);
        if (end == de->d_name || strcmp(end, ".nup") || !idx || idx > 0xFFFF) continue;
        snprintf(t, sizeof t, "%016llX", base + 0x1000 + idx); int v = OLD(t), now = 0;
        for (int k = 0; k < n; k++) if (!strcasecmp(ad[k].tid, t) && ad[k].now && ad[k].ver >= v) now = 1;
        if (now) { snprintf(p, sizeof p, "%s/%s", dd, de->d_name); unlink(p); gone = 1; } else { ADD(t, v, 0); for (int k = 0; k < n; k++) if (!strcasecmp(ad[k].tid, t)) ad[k].ver = v; }
    }
    if (dl) closedir(dl);
    for (dl = gone ? opendir(dd) : NULL; dl && (de = readdir(dl)); ) {   // a file no add-on is taken from any more
        if (strncmp(de->d_name, "addon-", 6)) continue;
        DIR *d2 = opendir(dd); struct dirent *e2; int used = 0;
        while (d2 && (e2 = readdir(d2))) { char l[400]; snprintf(p, sizeof p, "%s/%s", dd, e2->d_name); ssize_t m = readlink(p, l, sizeof l - 1); if (m > 0) { l[m] = 0; if (!strcmp(l, de->d_name)) used = 1; } }
        if (d2) closedir(d2);
        if (!used) { snprintf(p, sizeof p, "%s/%s", dd, de->d_name); unlink(p); }
    }
    if (dl) closedir(dl);
    f = fopen(af, "w");
    for (int k = 0; f && k < n; k++) { if (ad[k].ver >= 0) fprintf(f, "%s v%d\n", ad[k].tid, ad[k].ver); else fprintf(f, "%s\n", ad[k].tid); }
    if (f) fclose(f);
    #undef ADD
    #undef OLD
}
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
    char final[1400], was[1400], gt[17]; snprintf(final, sizeof final, "%s/%s", builds_dir, pretty);
    if (!is_dir(final) && tid_of(bn, gt) && installed_in(gt, was, sizeof was)) {   // another version of it is here: this one takes its place
        fprintf(stderr, "nxb: %s goes into %s (its save, settings and DLC stay)\n", bn, was); snprintf(final, sizeof final, "%s", was);
        for (int j = 0; j < ngames; j++) if (!strcmp(games[j].dir, was)) { save_keep(&games[j], "update"); break; }   // a copy of the save first: the new version may write it another way
    }
    mkdir_p(final);
    char dest[1600]; snprintf(dest, sizeof dest, "%s/%s", final, bn);
    if (strcmp(dest, nup)) { unlink(dest); if (rename(nup, dest)) fprintf(stderr, "nxb: move %s failed\n", nup); }
    if (is_file(dest)) {   // the .nup of the version before (and its icon) goes: the new one is in
        DIR *od = opendir(final); struct dirent *oe;
        while (od && (oe = readdir(od))) {
            size_t l = strlen(oe->d_name); char op[1700];
            int nupx = l > 4 && !strcasecmp(oe->d_name + l - 4, ".nup"), pngx = l > 8 && !strcasecmp(oe->d_name + l - 8, ".nup.png");
            if ((!nupx && !pngx) || !strncmp(oe->d_name, bn, strlen(bn))) continue;
            snprintf(op, sizeof op, "%s/%s", final, oe->d_name); if (unlink(op) == 0) fprintf(stderr, "nxb: %s: the version before, removed\n", oe->d_name);
        }
        if (od) closedir(od);
    }
    char icon_src[1600], icon_dst[1600];
    snprintf(icon_src, sizeof icon_src, "%s.png", nup);
    snprintf(icon_dst, sizeof icon_dst, "%s.png", dest);
    if (is_file(icon_src)) { unlink(icon_dst); rename(icon_src, icon_dst); }

    char tid[17] = ""; tid_of(bn, tid);
    char work_src[1600], work_dst[1600];
    snprintf(work_src, sizeof work_src, "%s/%s-work", inc, tid);
    snprintf(work_dst, sizeof work_dst, "%s/%s-work", final, tid);
    if (is_dir(work_src)) { rm_rf(work_dst); if (rename(work_src, work_dst)) fprintf(stderr, "nxb: move %s failed\n", work_src); }
    // the host built before the rewrite (build_start), and the slot offset the pack was rewritten for, beside the pack's files
    {
        char hs[1600], hd[1600], ks[1600], kd[1700];
        snprintf(hs, sizeof hs, "%s/nxhost", inc); snprintf(hd, sizeof hd, "%s/nxhost", final);
        if (is_file(hs)) { unlink(hd); if (rename(hs, hd)) fprintf(stderr, "nxb: move %s failed\n", hs); }
        snprintf(hs, sizeof hs, "%s/nxhost.stamp", inc); snprintf(hd, sizeof hd, "%s/nxhost.stamp", final);   // what it was built from (game_status.py)
        if (is_file(hs)) { unlink(hd); if (rename(hs, hd)) fprintf(stderr, "nxb: move %s failed\n", hs); }
        // the generic host's game profile (build_host.sh); a per-game host has none, and one left from before would be read by nothing
        static const char *const prof[2] = {"nxhost.profile", "nxhost.seed"};
        for (int i = 0; i < 2; i++) {
            snprintf(hs, sizeof hs, "%s/%s", inc, prof[i]); snprintf(hd, sizeof hd, "%s/%s", final, prof[i]);
            unlink(hd); if (is_file(hs) && rename(hs, hd)) fprintf(stderr, "nxb: move %s failed\n", hs);
        }
        {   // the host's mod libraries (build_host.sh puts them in lib/ beside the host)
            char ls[1600], ld[1700]; snprintf(ls, sizeof ls, "%s/lib", inc); snprintf(ld, sizeof ld, "%s/lib", final);
            DIR *ldir = opendir(ls); struct dirent *le;
            while (ldir && (le = readdir(ldir))) {
                if (strncmp(le->d_name, "libpn_mod_", 10)) continue;
                mkdir_p(ld); char a[1900], b[1900]; snprintf(a, sizeof a, "%s/%s", ls, le->d_name); snprintf(b, sizeof b, "%s/%s", ld, le->d_name);
                unlink(b); if (rename(a, b)) fprintf(stderr, "nxb: move %s failed\n", a);
            }
            if (ldir) closedir(ldir);
        }
        snprintf(ks, sizeof ks, "%s/slot_tls_neg", inc); snprintf(kd, sizeof kd, "%s/android-pack/slot_tls_neg", work_dst);
        if (is_file(ks) && is_dir(work_dst)) { unlink(kd); if (rename(ks, kd)) fprintf(stderr, "nxb: move %s failed\n", ks); }
    }
    // the cover (the game's own icon, from its dump), in the folder: the library, the game page and a Steam shortcut use it,
    // also after the folder is copied to another console
    {
        char base_tid[17] = "", cache[1300], cdst[1600], xb[1300];
        if (tid_of(base_file, base_tid)) {
            snprintf(cache, sizeof cache, "%s/.cache/peanuts/covers/%.13s000.png", g_home, base_tid);
            snprintf(xb, sizeof xb, "%s/.build/nximport/nximport_cli", g_repo);
            if (!is_file(cache) && is_exec(xb) && is_file(build_keys)) {
                char cd[1300]; snprintf(cd, sizeof cd, "%s/.cache/peanuts/covers", g_home); mkdir_p(cd);
                pid_t c = fork();
                if (c == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execl(xb, xb, "--keys", build_keys, "icon", base_file, "-", cache, (char *)NULL); _exit(127); }
                int st = 0; if (c > 0) while (waitpid(c, &st, 0) < 0 && errno == EINTR) {}
            }
            snprintf(cdst, sizeof cdst, "%s/cover.png", final);
            if (is_file(cache) && !is_file(cdst)) copy_file(cache, cdst);
        }
    }

    char save[1500]; snprintf(save, sizeof save, "%s/save", final);
    mkdir_p(save);
    { char pk[1700]; find_pack(final, tid, pk, sizeof pk); addons_write(final, tid, pk); }
    defs_new_game(final, tid);   // a game new here starts as Settings › Games says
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
// An installation in the background without slowing the rest (the Steam interface, a game being played): the build's process group (Python, the
// compilers, the shader tools; all inherit it) runs at the lowest CPU priority and the lowest best-effort disk priority. The kernel shares the CPU between sessions
// first (autogroup, on in SteamOS-like systems), so a plain nice did nothing against Steam: the build gets a session of its own and that session's
// own nice is lowered too. The process group stays the same as setpgid's (the session leader's pid), which the stop / resume / cancel use
static void build_low_priority(void) {
    if (setsid() < 0) setpgid(0, 0);
    FILE *ag = fopen("/proc/self/autogroup", "w"); if (ag) { fputs("19\n", ag); fclose(ag); }
    setpriority(PRIO_PROCESS, 0, 19);
#ifdef __NR_ioprio_set
    // the disk: best effort at its lowest level, not the idle class. The idle class gets the disk only when nothing else asks, and BFQ (an SD card on the AYN
    // Odin 3) then served the build 5 MB/s with the CPU waiting on it half the time; at best effort 7 it read 28 MB/s (mq-deadline, the Odin 2: no difference)
    syscall(__NR_ioprio_set, 1 /* IOPRIO_WHO_PROCESS */, 0, 2 << 13 | 7 /* IOPRIO_CLASS_BE, level 7 */);
#endif
}
// The generic host compiled at the start when the tools changed (build_host.sh --generic-only), in the background: an app update's host fixes then reach the
// installed games on their own, a copy each, instead of waiting on each game's page. Its end runs the games' check again
static pid_t g_gen_pid;
static void generic_warm_start(void) {
    if (g_gen_pid > 0 || getenv("NXB_PER_GAME_HOST") || !is_file(g_hostbuild) || !tools_ok()) return;
    pid_t p = fork();
    if (p == 0) {
        build_low_priority();
        int dn = open("/dev/null", O_WRONLY); if (dn >= 0) { dup2(dn, 1); dup2(dn, 2); close(dn); }
        build_env();
        execl("/bin/sh", "sh", g_hostbuild, "--generic-only", (char *)NULL);
        _exit(127);
    }
    if (p > 0) { g_gen_pid = p; fprintf(stderr, "nxb: generic host: checking it is current (pid %d)\n", (int)p); }
}
static void status_start(void);
static void generic_warm_pump(void) {
    if (g_gen_pid <= 0) return;
    int st = 0; if (waitpid(g_gen_pid, &st, WNOHANG) != g_gen_pid) return;
    g_gen_pid = 0;
    fprintf(stderr, "nxb: generic host: %s\n", WIFEXITED(st) && !WEXITSTATUS(st) ? "current" : "failed to build (the games' pages still offer it)");
    if (!bld.active) status_start(); else st_again = 1;
}
static int host_build_start(void) {
    char own[1600]; snprintf(own, sizeof own, "%s/nxhost", bld.final);
    if (is_file(own) && !bld.host_only) return 0;   // host_only: missing or out of date (build_host.sh replaces it by rename)
    if (!is_file(g_hostbuild)) { fprintf(stderr, "nxb: sem %s\\n", g_hostbuild); return -1; }
    int pfd[2];
    if (pipe(pfd)) return -1;
    pid_t p = fork();
    if (p == 0) {
        build_low_priority();
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        build_env();
        execl("/bin/sh", "sh", g_hostbuild, bld.tid, own, (char *)NULL);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); return -1; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    if (!g_blog) blog_open(bld.tid, 0);   // a host on its own; after a pack the same file goes on
    bld.pid = p; bld.fd = pfd[0]; bld.active = 1; bld.phase = 1;
    // after a pack it is the last step; on its own (a folder made before hosts were per game) it is the first
    prog_seg(prog.seg >= SEG_SHADERS ? SEG_END : SEG_HOST, 0, ui_lang ? "building the game's host" : "compilando o host do jogo");
    fprintf(stderr, "nxb: host do jogo: %s (%s)\n", own, bld.tid);
    return 1;
}

// The environment of the tools a build starts (in the child, before exec). Each piece of the bundled toolchain
// (<root>/peanuts-port, the AppImage's) is used when it is there; what is missing comes from the system.
// The Steam overlay (gameoverlayrenderer.so, which Steam puts in LD_PRELOAD for the builder as for any game) out of the tools' environment: it went into every
// program an installation starts, dozens a second (spirv-val for each shader module, the translator, Python), each one joining Steam's IPC. spirv-val then waited
// on a lock for seconds instead of 7 ms (once for minutes), the shaders went at ~10 a second instead of ~80-100, and Steam's own interface slowed down; a status
// check was left hung on it after the builder closed. A game the builder starts keeps it (that is not this environment)
static void env_no_overlay(void) {
    const char *e = getenv("LD_PRELOAD"); if (!e || !strstr(e, "gameoverlayrenderer")) return;
    char in[4096], out[4096] = ""; snprintf(in, sizeof in, "%s", e);
    for (char *sv = NULL, *t = strtok_r(in, ": ", &sv); t; t = strtok_r(NULL, ": ", &sv))
        if (!strstr(t, "gameoverlayrenderer")) { if (out[0]) strncat(out, ":", sizeof out - strlen(out) - 1); strncat(out, t, sizeof out - strlen(out) - 1); }
    if (out[0]) setenv("LD_PRELOAD", out, 1); else unsetenv("LD_PRELOAD");
}
static void build_env(void) {
    env_no_overlay();
    // the shader validator in the build's own process (vk_android_build.py SPIRV_VAL naming SPIRV-Tools' shared library, ctypes): no program and no temporary file
    // per module, half the time each. Its version string is spirv-val's, so the shader results already made stay valid. A SPIRV_VAL set outside wins
    if (!getenv("SPIRV_VAL")) {
        static const char *const lib[] = {"/usr/lib/libSPIRV-Tools-shared.so", "/usr/lib64/libSPIRV-Tools-shared.so", "/usr/lib/aarch64-linux-gnu/libSPIRV-Tools-shared.so", "/usr/local/lib/libSPIRV-Tools-shared.so"};
        for (size_t i = 0; i < sizeof lib / sizeof *lib; i++) if (is_file(lib[i])) { setenv("SPIRV_VAL", lib[i], 1); break; }
    }
    setenv("PEANUTS_ROOT", g_root, 1);   // build_host.sh / link7.sh find the same root as nxb
    setenv("PN_OOZ_ANY", "1", 1);   // peanuts_build.py pc_decode: the ooz worker for an Oodle game pc_build.tsv says nothing of (Bayonetta 3: PKZ archives)
    if (g_pysite[0]) {   // the system's python with the toolchain env's modules (see the python lookup)
        const char *pp = getenv("PYTHONPATH"); char v[3000];
        if (!pp || !strstr(pp, g_pysite)) { snprintf(v, sizeof v, "%s%s%s", g_pysite, pp && *pp ? ":" : "", pp && *pp ? pp : ""); setenv("PYTHONPATH", v, 1); }
    }
    const char *oldpath = getenv("PATH");
    char path[4096] = "";
    const char *sub[] = {"/bin", "/cmake/bin", "/dotnet", "/env/bin"};
    for (size_t i = 0; i < sizeof sub / sizeof *sub; i++) {
        char d[1300]; snprintf(d, sizeof d, "%s%s", g_port, sub[i]);
        if (!is_dir(d)) continue;
        size_t l = strlen(path); snprintf(path + l, sizeof path - l, "%s:", d);
    }
    if (g_dotnet[0]) {   // the dotnet found outside the toolchain (~/.dotnet, DOTNET_ROOT) goes on PATH too
        char d[1200]; snprintf(d, sizeof d, "%s", g_dotnet);
        char *sl = strrchr(d, '/'); if (sl) *sl = 0;
        size_t l = strlen(path); snprintf(path + l, sizeof path - l, "%s:", d);
        setenv("DOTNET_ROOT", d, 1);
        setenv("PEANUTS_DOTNET_SDK", g_dotnet, 1);
    }
    { size_t l = strlen(path); snprintf(path + l, sizeof path - l, "%s", oldpath && *oldpath ? oldpath : "/usr/local/bin:/usr/bin:/bin"); }
    setenv("PATH", path, 1);
    setenv("PEANUTS_PYTHON", g_python, 1);
    char t[1400];
    snprintf(t, sizeof t, "%s/bin/ninja", g_port);
    if (is_exec(t) || which("ninja", t, sizeof t)) setenv("CMAKE_GENERATOR", "Ninja", 1);
    // the toolchain's compiler wrappers (zig cc), else the system's compilers (cmake finds them itself)
    snprintf(t, sizeof t, "%s/bin/gcc", g_port);
    if (is_exec(t)) {
        setenv("CC", t, 1);
        setenv("CXX", pjoin(g_port, "/bin/c++"), 1);
        setenv("AR", pjoin(g_port, "/bin/ar"), 1);
        setenv("RANLIB", pjoin(g_port, "/bin/ranlib"), 1);
    }
    // zlib built for the toolchain's compiler, else the system's headers and library
    snprintf(t, sizeof t, "%s/zlib-install", g_port);
    if (is_dir(t)) {
        setenv("CMAKE_PREFIX_PATH", t, 1);
        setenv("ZLIB_ROOT", t, 1);
        char cflags[1500], ldflags[1500];
        snprintf(cflags, sizeof cflags, "-I%s/include", t);
        snprintf(ldflags, sizeof ldflags, "-L%s/lib", t);
        setenv("CFLAGS", cflags, 1);
        setenv("LDFLAGS", ldflags, 1);
    }
    setenv("PYTHONUNBUFFERED", "1", 1);
    setenv("PYTHONUTF8", "1", 1);
}

// game_status.py in the background (see stale[] above). Not while a build writes into a pack: it runs after it.
static void status_start(void) {
    if (st_pid > 0 || bld.active) { st_again = 1; return; }
    st_again = 0;
    // beside build_host.sh (the AppImage's tools), else host/ of the checkout (builder/build_host.sh only hands over to it)
    char sc[1300] = "";
    const char *cand[] = {"%s/game_status.py", "%s/../host/game_status.py", "%s/host/game_status.py"};
    char hd[1250]; snprintf(hd, sizeof hd, "%s", g_hostbuild); char *sl = strrchr(hd, '/'); if (sl) *sl = 0;
    const char *base[] = {hd, g_exe_dir, g_root};
    for (int k = 0; k < 3 && !sc[0]; k++) { snprintf(sc, sizeof sc, cand[k], base[k]); if (!is_file(sc)) sc[0] = 0; }
    if (!sc[0] || !is_file(g_python) || !builds_dir[0] || !is_dir(builds_dir)) return;
    int pfd[2]; if (pipe(pfd)) return;
    pid_t p = fork();
    if (p == 0) {
        setpgid(0, 0); env_no_overlay();
        dup2(pfd[1], 1); close(pfd[0]); close(pfd[1]);
        int dn = open("/dev/null", O_WRONLY); if (dn >= 0) { dup2(dn, 2); close(dn); }
        build_env();
        execl(g_python, g_python, sc, "check", builds_dir, "--fix", (char *)NULL);
        _exit(127);
    }
    close(pfd[1]);
    if (p < 0) { close(pfd[0]); return; }
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    st_pid = p; st_fd = pfd[0]; st_len = 0;
}
static void status_parse(void) {
    nstale = 0;
    st_buf[st_len] = 0;
    for (char *line = st_buf, *nx; line && *line; line = nx) {
        nx = strchr(line, '\n'); if (nx) *nx++ = 0;
        char *f[4] = {line, NULL, NULL, NULL};
        for (int k = 1; k < 4 && f[k - 1]; k++) { char *t = strchr(f[k - 1], '\t'); if (t) { *t = 0; f[k] = t + 1; } }
        if (!f[2] || nstale >= MAXG) continue;
        stale_t *e = &stale[nstale]; memset(e, 0, sizeof *e);
        snprintf(e->folder, sizeof e->folder, "%s", f[0]);
        snprintf(e->why, sizeof e->why, "%s", f[3] ? f[3] : "");
        char parts[200]; snprintf(parts, sizeof parts, "%s", f[2]);
        for (char *t = strtok(parts, ","); t; t = strtok(NULL, ",")) {
            if (!strcmp(t, "host")) e->bits |= ST_HOST | (strstr(e->why, "slot differs") ? ST_HOST_MUST : 0) | (strstr(e->why, "updates on its own") ? ST_HOST_AUTO : 0);
            else if (!strcmp(t, "code")) e->bits |= ST_CODE;
            else if (!strcmp(t, "shaders")) e->bits |= ST_SHADERS;
            else if (!strcmp(t, "tsv")) e->bits |= ST_TSV;
            else if (!strcmp(t, "pairs")) e->bits |= ST_PAIRS;
            else if (!strcmp(t, "noprofile")) e->bits |= ST_NOPROF;
        }
        nstale++;
        if (e->bits) fprintf(stderr, "nxb: status %s: %s (%s)\n", e->folder, f[2], e->why);
    }
}
static void status_pump(void) {
    if (st_pid <= 0) { if (st_again && !bld.active) status_start(); return; }
    for (;;) {
        ssize_t r = read(st_fd, st_buf + st_len, sizeof st_buf - 1 - st_len);
        if (r > 0) { st_len += (size_t)r; if (st_len >= sizeof st_buf - 1) st_len = sizeof st_buf - 2; continue; }
        if (r < 0 && (errno == EAGAIN || errno == EINTR)) return;
        break;   // the end of its output
    }
    close(st_fd); st_fd = -1;
    int ws = 0; waitpid(st_pid, &ws, 0); st_pid = 0;
    if (!WIFEXITED(ws) || WEXITSTATUS(ws)) { fprintf(stderr, "nxb: game_status.py failed\n"); return; }
    status_parse();
    detect_games();   // need_host now counts a host that cannot run its pack (an only older one waits for the player)
    int any = 0;
    for (int i = 0; i < ndet; i++) if (det[i].done && det[i].need_host) any = 1;
    if (any && !g_noauto && !bld.active && !qactive) { autohost_done = 0; auto_host_queue(); }
}

#include "kits.c"

// one dump's files (base + updates/DLC) are already in base_file/upd_sel when this is called
// The build's python has the modules the rewrite needs (capstone, lz4), checked once a run in the build's own environment: without them an installation
// imported the whole game first (minutes, gigabytes) and then stopped at "capstone is missing in /usr/bin/python3.14"
static int py_ok = -1;   // asked once; again after the tools went in
static int py_modules_ok(void) {
#define ok py_ok
    if (ok >= 0) return ok;
    pid_t p = fork();
    if (p == 0) { build_env(); int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execl(g_python, g_python, "-c", "import capstone, lz4", (char *)NULL); _exit(127); }
    int st = 0; ok = p > 0 && waitpid(p, &st, 0) == p && WIFEXITED(st) && WEXITSTATUS(st) == 0;
    if (!ok) fprintf(stderr, "nxb: %s cannot import capstone / lz4 (tools env %s): the build tools are incomplete\n", g_python, g_pysite[0] ? g_pysite : "missing");
    return ok;
#undef ok
}
// pn_dlc.py beside build_host.sh (the AppImage's usr/share/peanuts, or host/): an installed game's DLC on its own. shaders: only what the add-ons it has draw with
static int dlc_build_start(int shaders) {
    if (!bld.final[0] || (!shaders && (!upd_n || !build_keys[0]))) return -1;
    char sc[1300]; snprintf(sc, sizeof sc, "%s", g_hostbuild); char *sl = strrchr(sc, '/'); if (!sl) return -1;
    snprintf(sl + 1, sizeof sc - (size_t)(sl + 1 - sc), "pn_dlc.py");
    if (!is_file(sc)) { fprintf(stderr, "nxb: sem %s\n", sc); return -1; }
    int pfd[2]; if (pipe(pfd)) return -1;
    pid_t p = fork();
    if (p == 0) {
        build_low_priority(); dup2(pfd[1], 1); dup2(pfd[1], 2); close(pfd[0]); close(pfd[1]);
        build_env(); setenv("PYTHONUNBUFFERED", "1", 1);
        static char *argv[MAXADD + 16]; int a = 0;
        argv[a++] = g_python; argv[a++] = sc; argv[a++] = shaders ? "shaders" : "add"; argv[a++] = bld.final;
        if (!shaders) { argv[a++] = "--keys"; argv[a++] = build_keys; for (int i = 0; i < upd_n; i++) argv[a++] = upd_sel[i]; }
        argv[a] = NULL;
        execv(g_python, argv); _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); return -1; }
    close(pfd[1]); fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    if (!g_blog) blog_open(bld.tid, 0);   // after a game's own installation the same file goes on
    bld.pid = p; bld.fd = pfd[0]; bld.active = 1; bld.phase = 2;
    prog_seg(g_dlc_job ? SEG_HOST : SEG_END, 0, shaders ? L("procurando os shaders da DLC", "looking for the DLC's shaders") : L("importando a DLC", "importing the DLC"));
    fprintf(stderr, "nxb: DLC: %d arquivo(s) para %s%s\n", shaders ? 0 : upd_n, bld.final, shaders ? " (shaders)" : "");
    return 1;
}
// a game just installed that has add-ons: their shaders, which the game's own step does not always make (the profile's tables rarely name a DLC's files)
static int dlc_after(void) {
    char p[1500]; struct stat st; snprintf(p, sizeof p, "%s/addons.txt", bld.final);
    return !getenv("NXB_DRY") && !stat(p, &st) && st.st_size > 0 && dlc_build_start(1) == 1;
}
static int job_on(const char *dir);   // ui.c
static int build_start(void) {
    if (job_on(NULL)) { snprintf(msg, sizeof msg, "%s", L("Espere a tarefa atual terminar", "Wait for the current task to finish")); msg_until = sdl.GetTicks() + 4000; return 0; }   // a game being moved: its first folder goes at the end
    gk_stop();
    if (!tools_ok()) { snprintf(msg, sizeof msg, "%s", L("Faltam as ferramentas de build: Configurações › Instalação", "The build tools are missing: Settings › Installation")); msg_until = sdl.GetTicks() + 7000; return 0; }
    if (g_dlc_job) {   // a new DLC only (queue_prepare)
        if (g_dlc_job == 1 && !is_file(build_keys)) { snprintf(msg, sizeof msg, "%s", L("O arquivo prod.keys não foi encontrado", "The prod.keys file was not found")); msg_until = sdl.GetTicks() + 4000; return 0; }
        bld_reset(); prog_start(sdl.GetTicks());
        if (dlc_build_start(g_dlc_job == 2) != 1) { bld.active = 0; snprintf(msg, sizeof msg, "%s", L("Não consegui importar a DLC", "The DLC could not be imported")); msg_until = sdl.GetTicks() + 5000; return 0; }
        return 1;
    }
    if (!py_modules_ok()) { snprintf(msg, sizeof msg, "%s", L("Ferramentas incompletas: instale de novo em Configurações › Instalação", "The tools are incomplete: install them again in Settings › Installation")); msg_until = sdl.GetTicks() + 9000; return 0; }
    if (bld.host_only) {   // the game is built: only its own host is missing
        if (!bld.final[0]) { snprintf(msg, sizeof msg, "%s", L("A pasta do jogo não foi encontrada", "The game's folder was not found")); msg_until = sdl.GetTicks() + 4000; return 0; }
        bld_reset();
        bld.phase = 1;
        prog_start(sdl.GetTicks());
        int h = host_build_start();
        if (h != 1) {
            bld.active = 0;
            snprintf(msg, sizeof msg, h == 0 ? L("O host deste jogo já existe", "This game's host is already there") : L("Não consegui compilar o host do jogo", "The game's host could not be built"));
            msg_until = sdl.GetTicks() + 5000;
            return 0;
        }
        return 1;
    }
    if (!is_file(base_file)) { snprintf(msg, sizeof msg, "%s", L("O arquivo do jogo base não foi encontrado", "The base game's file was not found")); msg_until = sdl.GetTicks() + 4000; return 0; }
    if (!is_file(build_keys)) { snprintf(msg, sizeof msg, "%s", L("prod.keys não encontrado", "prod.keys was not found")); msg_until = sdl.GetTicks() + 4000; return 0; }
    mkdir_p(builds_dir);
    bld_reset();   // before bld.inc is set: the reset zeroes the whole struct
    char tid[17] = "";
    if (!tid_of(base_file, tid)) snprintf(tid, sizeof tid, "game");
    snprintf(bld.inc, sizeof bld.inc, "%s/.incoming/%s", builds_dir, tid);
    rm_rf(bld.inc);
    {   // a .nup (an installed game's, rebuilt from it): peanuts_build.py packs beside it, so it goes into the build folder, linked (no copy of gigabytes)
        size_t bl = strlen(base_file);
        if (bl > 4 && !strcasecmp(base_file + bl - 4, ".nup") && strncmp(base_file, bld.inc, strlen(bld.inc))) {
            mkdir_p(bld.inc);
            const char *bn = strrchr(base_file, '/'); bn = bn ? bn + 1 : base_file;
            char ln[1400]; snprintf(ln, sizeof ln, "%s/%s", bld.inc, bn);
            if (link(base_file, ln) != 0 && !copy_file(base_file, ln)) { snprintf(msg, sizeof msg, "%s", ui_lang ? "Could not prepare the game's .nup" : "Nao consegui preparar o .nup do jogo"); msg_until = sdl.GetTicks() + 5000; return 0; }
            snprintf(base_file, sizeof base_file, "%s", ln);
        }
    }
    blog_open(tid, 0);
    mkdir_p(bld.inc);
    int pfd[2];
    if (pipe(pfd)) { snprintf(msg, sizeof msg, "%s", L("Não consegui iniciar a instalação", "The installation could not be started")); msg_until = sdl.GetTicks() + 4000; return 0; }
    uint64_t start = sdl.GetTicks();
    pid_t p = fork();
    if (p == 0) {
        build_low_priority();
        dup2(pfd[1], 1); dup2(pfd[1], 2);
        close(pfd[0]); close(pfd[1]);
        chdir(g_repo);
        build_env();
        setenv("NX_KEYS", build_keys, 1);
        setenv("DM_PATCH_TARGET", "linux", 1);
        // The rewritten code reads the host's thread slots at tpidr_el0 + K (patch_nso.py --target linux), and K is where the linker put
        // g_slots_tls in that nxhost's TLS block: it moves whenever the host's thread variables change (0xca8 before Peanuts Native
        // 0.1.10, 0xe48 after; a stale K crashed Mario at its first guest call). So the game's own host is built first, here, and asked:
        // the pack and the nxhost of one game folder always agree. The value goes into the pack (slot_tls_neg), which the host checks
        {
            char hb[1500], kf[1500], cmd[1800], k[64] = "";
            snprintf(hb, sizeof hb, "%s/nxhost", bld.inc);
            snprintf(kf, sizeof kf, "%s/slot_tls_neg", bld.inc);
            printf("host: building the game's nxhost first (its thread slot offset goes into the rewrite)\n"); fflush(stdout);
            pid_t hp = fork();
            if (hp == 0) { execl("/bin/sh", "sh", g_hostbuild, tid, hb, (char *)NULL); _exit(127); }
            int hs = 0; while (hp > 0 && waitpid(hp, &hs, 0) < 0 && errno == EINTR) {}
            if (hp < 0 || !WIFEXITED(hs) || WEXITSTATUS(hs) || !is_exec(hb)) { printf("[RED] the game's nxhost did not build (see above)\n"); fflush(stdout); _exit(3); }
            snprintf(cmd, sizeof cmd, "'%s' --slot-tls-neg", hb);
            FILE *q = popen(cmd, "r");
            if (q) { if (!fgets(k, sizeof k, q)) k[0] = 0; pclose(q); }
            k[strcspn(k, "\r\n ")] = 0;
            if (strncmp(k, "0x", 2)) { printf("[RED] the game's nxhost did not tell its thread slot offset (--slot-tls-neg): \"%s\"\n", k); fflush(stdout); _exit(3); }
            setenv("DM_SLOT_TLS_NEG", k, 1);
            FILE *w = fopen(kf, "w"); if (w) { fprintf(w, "%s\n", k); fclose(w); }
            printf("host: DM_SLOT_TLS_NEG=%s (from the game's own nxhost)\n", k); fflush(stdout);
        }
        setenv("PYTHONUNBUFFERED", "1", 1);
        setenv("PYTHONUTF8", "1", 1);
        static char *argv[MAXADD + 40]; int a = 0;
        argv[a++] = g_python;
        argv[a++] = g_builder;
        argv[a++] = base_file;
        for (int i = 0; i < upd_n; i++) argv[a++] = upd_sel[i];
        argv[a++] = "--keys"; argv[a++] = build_keys;
        argv[a++] = "--nup"; argv[a++] = bld.inc;
        if (getenv("NXB_DRY")) argv[a++] = "--dry-run";
        if (build_anyver) argv[a++] = "--any-version";
        // The shaders' work on this console's own storage, not beside the game: ~/.cache/peanuts/shaders/<titleID>, lib (the libraries and each shader's
        // result, kept: a rebuild translates only what changed) and pkg (the shaders split out of the game, made again each build). Thousands of small
        // files: on the internal storage, not on a microSD card (the Odin 3's took 3 to 48 s for what the internal one wrote in 1 to 5 s), and 650 MB to
        // 1 GB a game less on the card. The pack keeps its own copy of the library: the game folder still runs on its own; without this cache only the
        // next rebuild starts its shaders over. NXB_SHADER_CACHE=0: beside the game, as before
        static char sc_lib[1300], sc_pkg[1300];
        if (!getenv("NXB_SHADER_CACHE") || strcmp(getenv("NXB_SHADER_CACHE"), "0")) {
            const char *xc = getenv("XDG_CACHE_HOME"); char base[1200];
            if (xc && *xc) snprintf(base, sizeof base, "%s/peanuts/shaders/%s", xc, tid); else snprintf(base, sizeof base, "%s/.cache/peanuts/shaders/%s", g_home, tid);
            snprintf(sc_lib, sizeof sc_lib, "%s/lib", base); snprintf(sc_pkg, sizeof sc_pkg, "%s/pkg", base);
            rm_rf(sc_pkg); mkdir_p(base);
            // Moving in: a game built before this keeps its shaders' work beside it (<builds>/<Game>/<titleID>-work/android-shaders, the tools' default). Its
            // library and results become this cache, so the first build after the update translates only what changed: renamed on the same disk (instant), else
            // copied (a microSD card: still much faster than translating) and the old folder removed (the install replaces that -work folder anyway)
            if (!is_dir(sc_lib)) {
                DIR *bd = opendir(builds_dir); struct dirent *be;
                while (bd && (be = readdir(bd))) {
                    if (be->d_name[0] == '.') continue;
                    char old_sh[1600], old_lib[1700];
                    snprintf(old_sh, sizeof old_sh, "%s/%s/%s-work/android-shaders", builds_dir, be->d_name, tid);
                    snprintf(old_lib, sizeof old_lib, "%s/lib", old_sh);
                    if (!is_dir(old_lib)) continue;
                    int moved = rename(old_lib, sc_lib) == 0;
                    if (!moved && errno == EXDEV) {
                        char tmp[1400]; snprintf(tmp, sizeof tmp, "%s.tmp", sc_lib); rm_rf(tmp);
                        printf("shaders: copying the earlier build's shader work into %s\n", base); fflush(stdout);
                        pid_t c = fork();
                        if (c == 0) { execlp("cp", "cp", "-a", old_lib, tmp, (char *)NULL); _exit(127); }
                        int st = 1; if (c > 0) while (waitpid(c, &st, 0) < 0 && errno == EINTR) {}
                        moved = c > 0 && WIFEXITED(st) && WEXITSTATUS(st) == 0 && rename(tmp, sc_lib) == 0;
                        if (!moved) rm_rf(tmp);
                    }
                    if (moved) { rm_rf(old_sh); printf("shaders: the earlier build's shader work moved in from %s\n", old_sh); }
                    else printf("shaders: could not move in %s (%s): translated again\n", old_lib, strerror(errno));
                    fflush(stdout);
                    break;
                }
                if (bd) closedir(bd);
            }
            printf("shaders: their work in %s (this console's storage; the game folder gets the finished library)\n", base); fflush(stdout);
            argv[a++] = "--"; argv[a++] = "--shader-cache"; argv[a++] = sc_lib; argv[a++] = "--shader-pkg"; argv[a++] = sc_pkg;
        }
        // The phone app's kept copies (issue #120), in the same place: PN_REUSE_DIR=<cache>/peanuts/reuse/<titleID>. pack_android.py then keeps each rewritten module
        // (main, sdk, subsdk*) with its record, and a later build whose module and rules for it are the same gets them back instead of rewriting them (TotK's main:
        // about 80 s on the Odin 3), and shader_split.py keeps the scan results of the game files that did not change. All of them together at most 4 GB
        // (PN_REUSE_KEEP_MB), never leaving less than 2 GB free; any doubt rewrites as before. NXB_REUSE=0, or a PN_REUSE_DIR already set: as it is
        if ((!getenv("NXB_REUSE") || strcmp(getenv("NXB_REUSE"), "0")) && !getenv("PN_REUSE_DIR")) {
            const char *xc = getenv("XDG_CACHE_HOME"); char rd[1200];
            if (xc && *xc) snprintf(rd, sizeof rd, "%s/peanuts/reuse/%s", xc, tid); else snprintf(rd, sizeof rd, "%s/.cache/peanuts/reuse/%s", g_home, tid);
            mkdir_p(rd); setenv("PN_REUSE_DIR", rd, 1);
            printf("reuse: kept rewrites and scan results in %s\n", rd); fflush(stdout);
        }
        argv[a] = NULL;
        execv(g_python, argv);
        _exit(127);
    }
    if (p < 0) { close(pfd[0]); close(pfd[1]); snprintf(msg, sizeof msg, "%s", L("Não consegui iniciar a instalação", "The installation could not be started")); msg_until = sdl.GetTicks() + 4000; return 0; }
    close(pfd[1]);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    bld.pid = p; bld.fd = pfd[0]; bld.active = 1; bld.start = start;
    qpaused = 0;
    prog_start(start);
    return 1;
}

// ---------------------------------------------------------------- build queue (the marked games, one after the other)
static char qapp[14];   // application id of the game the queue is building (so it leaves the queue when done)
// The queue is the marked games, built in the order they were added. It can change while a game builds: a game marked
// then joins the end, an unmarked one leaves (the one building now stays until it ends or is cancelled: queue_skip).
static int qseq;        // the last place handed out
static int qdone;       // games this queue has finished (or skipped): "game 2 of 4" is qdone + 1 of qdone + queue_left()
static int queue_next(void) {   // the marked game added first (marked games are built again on purpose)
    int best = -1;
    for (int i = 0; i < ndet; i++) if (det[i].sel && (best < 0 || det[i].sel < det[best].sel)) best = i;
    return best;
}
static int queue_left(void) { int n = 0; for (int i = 0; i < ndet; i++) if (det[i].sel) n++; return n; }
static void queue_mark(int i, int on) { if (i >= 0 && i < ndet) det[i].sel = on ? (det[i].sel ? det[i].sel : ++qseq) : 0; }
static int queue_pos(int i) {   // 1 for the next (or the one building), 2 after it...; 0 not queued
    if (i < 0 || i >= ndet || !det[i].sel) return 0;
    int n = 1; for (int k = 0; k < ndet; k++) if (det[k].sel && det[k].sel < det[i].sel) n++;
    return n;
}
// The version the dumps would install (the update's when chosen, else the base's) is newer than the installed one: a new version, from the dumps
static int det_newer(const det_t *d) {
    if (d->from_nup || !d->done || (!det_ok(d) && !d->force)) return 0;   // one the profile cannot build is no update: a DLC or a new profile then took the whole game with it
    int have = ver_of(d->nup[0] ? (strrchr(d->nup, '/') ? strrchr(d->nup, '/') + 1 : d->nup) : "");
    int avail = d->use_upd && d->upd_ver >= 0 ? d->upd_ver : d->base_ver;
    return have >= 0 && avail > have;
}
// what a queued game does, as queue_prepare decides: 0 the whole game, 1 only its host, 2 only its DLC (a host the game cannot start with, or that the app replaces on its
// own, first: the DLC is still on the list after it)
static int det_work(const det_t *d) {
    if (d->done && d->dlc_new && !d->need_host && !det_newer(d)) return 2;
    if (!d->done || !(d->need_host || d->host_old)) return 0;
    for (int j = 0; j < ngames; j++) if (!strncmp(games[j].tid, d->app, 13) && (stale_bits(games[j].dir) & (ST_CODE | ST_SHADERS))) return 0;
    return 1;
}
// what a queued game would do can be done: its host or its DLC alone, or again from its own .nup (the installed version), whatever the dumps in the folder are; else as they are
static int det_ready(const det_t *d) {
    if (d->force || det_work(d)) return 1;
    if (d->done && d->nup[0] && !det_newer(d)) { const char *b = strrchr(d->nup, '/'); int v = ver_of(b ? b + 1 : d->nup); return d->prof && det_builds(d, v < 0 ? 0 : v); }
    return det_ok(d);
}
// a DLC file whose every add-on another file brings in a newer version (or in the same one, and comes first): the importer keeps the first of two, whatever its version
static int dlc_covered(const det_t *d, int k) {
    const held_t *h = held_of(d->add[k]); if (!h || !h->n) return 0;
    for (int x = 0; x < h->n; x++) {
        const title_t *t = &htitle[h->first + x]; int other = 0;
        for (int j = 0; j < d->nadd && !other; j++) {
            const held_t *o = j == k ? NULL : held_of(d->add[j]);
            for (int y = 0; o && y < o->n; y++) { const title_t *u = &htitle[o->first + y]; if (!strcmp(u->tid, t->tid) && (u->ver > t->ver || (u->ver == t->ver && j < k))) other = 1; }
        }
        if (!other) return 0;
    }
    return 1;
}
static int queue_prepare(int i) {
    if (i < 0 || i >= ndet) return 0;
    g_dlc_job = 0;
    snprintf(base_file, sizeof base_file, "%s", det[i].path);
    snprintf(qapp, sizeof qapp, "%s", det[i].app);
    upd_n = 0;
    int work = det_work(&det[i]);
    if (det[i].done && det[i].nup[0] && is_file(det[i].nup) && !det_newer(&det[i])) {   // an update of the installed version: from its own .nup
        snprintf(base_file, sizeof base_file, "%s", det[i].nup);
        fprintf(stderr, "nxb: %s: rebuilt from its installed .nup (%s)\n", det[i].app, det[i].nup);
    } else
    { hold_files(det[i].add, det[i].nadd);
    for (int up = 1; up >= 0; up--) for (int k = 0; k < det[i].nadd && upd_n < MAXADD; k++) {   // the updates (when it goes in with them), then the DLC
        char t[17], ow[14]; int dlc = !file_tid(det[i].add[k], t) || tid_kind(t, ow) == 'D';
        if (dlc == up || (!dlc && !det[i].use_upd)) continue;
        if (dlc && dlc_covered(&det[i], k)) continue;
        snprintf(upd_sel[upd_n++], sizeof upd_sel[0], "%s", det[i].add[k]);
    } }
    build_anyver = det[i].force;
    bld.host_only = det[i].done && (det[i].need_host || det[i].host_old);   // only the host is missing, unusable or (the player asked) older than the tools
    for (int j = 0; bld.host_only && j < ngames; j++)    // unless the code or the shaders are behind too: then the whole game is redone
        if (!strncmp(games[j].tid, det[i].app, 13) && (stale_bits(games[j].dir) & (ST_CODE | ST_SHADERS))) bld.host_only = 0;
    if (work == 2) {   // a new DLC and nothing newer to install: the DLC on its own
        upd_n = 0; g_dlc_job = det[i].dlc_new; bld.host_only = 0;
        for (int j = 0; j < ngames; j++)
            if (!strncmp(games[j].tid, det[i].app, 13) && games[j].dir[0]) {
                snprintf(bld.final, sizeof bld.final, "%s", games[j].dir); snprintf(bld.tid, sizeof bld.tid, "%s", det[i].tid);
                for (int k = 0; det[i].dlc_new == 1 && k < det[i].nadd && upd_n < MAXADD; k++)
                    if (dlc_wanted(det[i].add[k], games[j].dir) && !dlc_covered(&det[i], k)) snprintf(upd_sel[upd_n++], sizeof upd_sel[0], "%s", det[i].add[k]);
                break;
            }
        if (g_dlc_job == 1 && !upd_n) g_dlc_job = 0;
        return g_dlc_job != 0;
    }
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
        snprintf(msg, sizeof msg, "%s", L("Escolha ao menos um jogo", "Pick at least one game"));
        msg_until = sdl.GetTicks() + 4000;
        return 0;
    }
    if (!queue_prepare(i)) return 0;
    qactive = 1; qdone = 0;
    qtotal = queue_left();
    if (build_start()) return 1;
    qactive = 0; qtotal = 0; return 0;   // it did not start (msg says why): no queue runs
}
static void queue_advance(void) {
    if (!qactive) return;
    int i = queue_next();
    if (i < 0 || !queue_prepare(i)) {
        qactive = 0;
        qpaused = 0;
        qtotal = 0;
        snprintf(msg, sizeof msg, "%s", L("Fila concluída", "Queue finished"));
        msg_until = sdl.GetTicks() + 5000;
        return;
    }
    if (!build_start()) { qactive = 0; qpaused = 0; qtotal = 0; }
}
// The queue stops after each game; the next one only starts when the player asks (A on "Retomar fila").
static void queue_resume(void) {
    if (!qpaused && !qactive) return;
    qpaused = 0;
    int i = queue_next();
    if (i < 0 || !queue_prepare(i)) {
        qactive = 0;
        qtotal = 0;
        snprintf(msg, sizeof msg, "%s", L("Fila concluída", "Queue finished"));
        msg_until = sdl.GetTicks() + 5000;
        return;
    }
    if (!build_start()) { qactive = 0; qtotal = 0; }
}
// Games that are already built but still have no host of their own get it on their own: the profile is what the
// host is compiled from, so this is the per-game integration, done as soon as the list is detected.
static char tried[MAXG][14]; static int ntried;   // a host that failed is not retried on its own in the same session (unless the tools were installed again: main)
static void auto_host_queue(void) {
    if (autohost_done || bld.active || qactive || !ndet || job_on(NULL)) return;
    for (int i = 0; i < ndet; i++) if (det[i].sel && !(det[i].done && det[i].need_host)) return;   // games the player is marking now: they stay as they are (tried again at the next scan)
    autohost_done = 1;
    int n = 0;
    for (int i = 0; i < ndet; i++) {
        int todo = det[i].done && det[i].need_host;
        for (int k = 0; todo && k < ntried; k++) if (!strcmp(tried[k], det[i].app)) todo = 0;
        if (todo && ntried < MAXG) snprintf(tried[ntried++], sizeof tried[0], "%s", det[i].app);
        det[i].sel = todo ? 1 : 0;
        if (todo) n++;
    }
    if (!n) return;   // (a host needs no keys)
    fprintf(stderr, "nxb: auto: host de %d jogo(s)\n", n);
    snprintf(msg, sizeof msg, L("Atualizando o host de %d jogo(s)", "Updating the host of %d game(s)"), n);
    msg_until = sdl.GetTicks() + 6000;
    queue_start();
}

static int qskip;       // the build was cancelled on its own: the queue goes on with the next game
static int qstopped;    // the queue is paused: the build's process group is stopped (SIGSTOP) until it is continued
static void queue_pause(int on) {
    if (!bld.active || bld.pid <= 0 || on == qstopped) return;
    kill(-bld.pid, on ? SIGSTOP : SIGCONT);
    qstopped = on;
}
static void build_cancel(void) {
    qstopped = 0;
    if (!bld.active) { qactive = 0; qpaused = 0; qtotal = 0; for (int i = 0; i < ndet; i++) det[i].sel = 0; return; }
    bld.canceled = 1;
    qactive = 0;
    qpaused = 0;
    qtotal = 0;
    qskip = 0;
    for (int i = 0; i < ndet; i++) det[i].sel = 0;   // the whole queue goes
    kill(-bld.pid, SIGTERM); kill(-bld.pid, SIGCONT);   // a stopped group only takes the TERM once it runs
    bld.killed = sdl.GetTicks() + 1500;
}
// cancel only the game building now; the rest of the queue goes on
static void queue_skip(void) {
    if (!bld.active) return;
    qstopped = 0;
    bld.canceled = 1; qskip = 1;
    kill(-bld.pid, SIGTERM); kill(-bld.pid, SIGCONT);
    bld.killed = sdl.GetTicks() + 1500;
}
// a game added from anywhere (the install list, a game page's Rebuild): it joins the queue, which starts when idle
static int queue_add(int i) {
    if (i < 0 || i >= ndet) return 0;
    queue_mark(i, 1);
    if (bld.active || qactive) return 1;
    return queue_start();
}
void hist_record(int ok, int canceled, uint64_t start_ms);   // ui.c
static void build_pump(void) {
    if (bld.pid > 0 && !bld.active && bld.killed && sdl.GetTicks() >= bld.killed) { kill(-bld.pid, SIGKILL); bld.killed = 0; }
    if (!bld.active) return;
    uint32_t now = sdl.GetTicks();
    if (!qstopped) prog_tick(now);   // paused: the estimate waits too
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
        if (bld.ok && bld.phase == 1) refresh_launcher();   // run.sh now finds $D/nxhost
        if (bld.ok && bld.phase < 2 && !bld.host_only && dlc_after()) return;   // the same pipe again
        if (bld.phase == 2 && !g_dlc_job && !bld.canceled) bld.ok = 1;   // the game itself is in: what its DLC's shaders lack is in the log
        if (bld.ok) prog_set(100, L("concluído", "done"));
        else if (!bld.canceled) {
            bld.err[0] = 0;
            char *job = bld.tail + (log_from < bld.len ? log_from : 0), *red = strstr(job, "[RED]");
            if (red) {
                char *nl = strchr(red, '\n'); int rl = nl ? (int)(nl - red) : 250;
                // "[RED] nup failed (exit code 1)" says only which step stopped: the reason is the tool's own last line before it (the importer's
                // "nup: the update v131072 patches program 1's RomFS: ..."), not a progress line ("  [ 0.0s] probe ...") nor a blank one
                char why[220] = "";
                const char *ab = strstr(red, "(its message is above)"); int above = ab && ab < red + rl;   // "[RED] the importer found no title in <file> (its message is above)": "<path>: <file>: <why>"
                if (above || (strstr(red, "failed (exit code") && strstr(red, "failed (exit code") < red + rl)) {
                    char *e = red;
                    while (e > job && !why[0]) {
                        char *b = e - 1; while (b > job && b[-1] != '\n') b--;
                        int ll = (int)(e - 1 - b);
                        if (ll > 0 && b[0] != ' ' && b[0] != '[' && b[0] != '\r' && strncmp(b, "progress", 8) && strncmp(b, "stage:", 6)) {
                            if (above && b[0] == '/') { char *c = memmem(b, (size_t)ll, ": ", 2); if (c) { ll -= (int)(c + 2 - b); b = c + 2; } }
                            snprintf(why, sizeof why, "%.*s", ll, b); break;
                        }
                        e = b;
                        if (red - e > 4000) break;
                    }
                }
                if (above && why[0]) snprintf(bld.err, sizeof bld.err, "[RED] %s", why);
                else snprintf(bld.err, sizeof bld.err, "%.*s%s%s", rl, red, why[0] ? ": " : "", why);
            }
            else snprintf(bld.err, sizeof bld.err, "%s", bld.phase == 2 ? L("A DLC falhou (veja o Log)", "The DLC failed (see the Log)") : bld.phase ? L("O host do jogo falhou (veja o Log)", "The game's host failed (see the Log)") : L("A instalação falhou (veja o Log)", "The installation failed (see the Log)"));
            if (g_blog) fprintf(g_blog, "# falhou: %s\n", bld.err);
        }
        if (g_blog) fprintf(g_blog, "# %s\n", bld.ok ? "ok" : bld.canceled ? "cancelado" : "falhou");
        blog_close();
        if (bld.canceled && bld.inc[0]) rm_rf(bld.inc);   // a cancelled game's half-made files go (they can take many GB), whether it was skipped or the whole queue ended
        hist_record(bld.ok, bld.canceled, bld.start);   // ui.c: the Builds page's history and the time estimates
        if (bld.ok && bld.final[0] && bld.phase != 2) {   // what was just built is current now (a DLC job changes nothing of that): the lists do not wait for game_status.py, which runs only once the queue is over
            stale_t *t = (stale_t *)stale_of_dir(bld.final);
            if (t) t->bits &= bld.host_only ? ~(ST_HOST | ST_HOST_MUST | ST_HOST_AUTO) : 0;
        }
        scan_library();
        detect_games();   // refreshes "done" and keeps the marks
        st_again = 1;     // and what is out of date (game_status.py, once no build runs)
        for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) det[i].sel = 0;   // this one is done with
        if (qactive) qdone++;
        int skipped = bld.canceled && qskip; qskip = 0;
        if (qactive && (!bld.canceled || skipped)) {
            if (queue_left() > 0) {
                build_append("\n", 1);
                queue_advance();   // the queue goes on by itself
                return;
            }
            qactive = 0;
            qpaused = 0;
            qtotal = 0;
            snprintf(msg, sizeof msg, "%s", L("Fila concluída", "Queue finished"));
            msg_until = sdl.GetTicks() + 5000;
        }
        if (!bld.canceled) tab = TAB_LOG;
    }
    if (bld.killed && sdl.GetTicks() >= bld.killed) { kill(-bld.pid, SIGKILL); bld.killed = 0; }
}

// ------------------------------------------------------------------ play
// The game runs as a child of the builder: gamescope gives the screen to the child's fullscreen window (same
// Steam app id) and back to ours when it closes, so the builder is still there after the player quits.
static void save_auto(const game_t *g);   // ui.c: the save copy after a run (Settings › Library)
static void run_ended(const game_t *g, int rc);   // extras.c
static int play_game(game_t *g) {
    if (g->dir[0] && job_on(g->dir)) { snprintf(msg, sizeof msg, "%s", L("Este jogo está sendo copiado agora: espere terminar", "This game is being copied now: wait for it to finish")); msg_until = sdl.GetTicks() + 4000; return 0; }   // a move deletes the first folder at its end, with what was played meanwhile
    if (!g->playable) { snprintf(msg, sizeof msg, "%s", L("Este jogo está incompleto: instale de novo", "This game is incomplete: install it again")); msg_until = sdl.GetTicks() + 4000; return 0; }
    ensure_game_settings(g);
    // A game folder with its own host starts through its run.sh: the same start as a Steam shortcut to it, or as
    // the folder copied to another console. The old layouts (no folder, or no host of its own yet) start as before.
    const char *host = host_path;
    char own[1500], launcher[1500] = "";
    if (g->dir[0]) {
        snprintf(own, sizeof own, "%s/nxhost", g->dir);
        if (is_file(own)) {
            host = own;
            launcher_upgrade(g);
            snprintf(launcher, sizeof launcher, "%s/run.sh", g->dir);
            if (!is_file(launcher)) launcher[0] = 0;
        }
    }
    if (!launcher[0]) {
        setenv("DM_ROMFS", g->nup, 1);
        setenv("DM_NX_KEYS", keys_path, 1);
        setenv("DM_SAVE", g->save, 1);
        setenv("LD_LIBRARY_PATH", pjoin(g_port, "/lib"), 1);
        setenv("DM_SHARED_FONT", font_file, 1);
        setenv("DM_X11_QUIT", "1", 1);
        char pf[1400]; snprintf(pf, sizeof pf, "%s/nxhost.profile", g->dir);   // the generic host's game profile (build_host.sh)
        if (is_file(pf)) { setenv("DM_PROFILE_PATH", pf, 1); snprintf(pf, sizeof pf, "%s/nxhost.seed", g->dir); setenv("DM_PROFILE_SEED", pf, 1); }
    }
    fprintf(stderr, "nxb: launching %s (%s)\n", launcher[0] ? launcher : host, g->pack);
    // A build running now is frozen while the player is in the game, and resumed after it.
    int was_building = bld.active;
    if (was_building) kill(-bld.pid, SIGSTOP);
    // Step out of the way: the builder's fullscreen window would stay on top and the game would boot unfocused
    // (SMO aborts on that). Gamescope then gives the screen to the game's own window.
    if (sdl.HideWindow) sdl.HideWindow(win);
    setenv("PN_NOVER", "1", 1);   // the app looks for its new version itself: run.sh does not
    pid_t p = fork();
    if (p == 0) {
        if (launcher[0]) execl("/bin/sh", "sh", launcher, (char *)NULL);
        else execl(host, host, g->pack, (char *)NULL);
        _exit(127);
    }
    if (p < 0) {
        if (sdl.ShowWindow) sdl.ShowWindow(win);
        snprintf(msg, sizeof msg, "%s", L("Não foi possível abrir o jogo", "The game could not be started"));
        msg_until = sdl.GetTicks() + 4000;
        return 0;
    }
    int st = 0;
    while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    int rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    fprintf(stderr, "nxb: game exited (status %d)\n", rc);
    // the build frozen above goes on (its whole process group: the host build, the importer, the packer, the translators)
    if (was_building && bld.active && bld.pid > 0 && !qstopped) { kill(-bld.pid, SIGCONT); fprintf(stderr, "nxb: build resumed\n"); }
    cache_clear();
    if (sdl.ShowWindow) sdl.ShowWindow(win);
    if (sdl.RaiseWindow) sdl.RaiseWindow(win);
    if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
    memset(&cur, 0, sizeof cur);
    memset(&prev, 0, sizeof prev);
    if (auto_saves && rc != 78) save_auto(g);
    if (rc == 78) {   // the host and the pack disagree (slot_tls_neg): the game has to be brought up to date in the builder
        snprintf(msg, sizeof msg, "%s", ui_lang ? "This game needs an update: open it and choose Update" : "Este jogo precisa ser atualizado: abra-o e escolha Atualizar");
        msg_until = sdl.GetTicks() + 8000;
        status_start();
        return 1;
    }
    snprintf(msg, sizeof msg, "%s", L("Jogo encerrado", "Game closed"));
    msg_until = sdl.GetTicks() + 3000;
    run_ended(g, rc);   // by itself: why, and what helps
    return 1;
}

// ------------------------------------------------------------------ the old tabbed screen's state (only --shot still sets it)
static int sel[TAB_N];

static void run_installer_ui(void);   // defined with the installer (needs the window)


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


// ------------------------------------------------------------------ input




// ------------------------------------------------------------------ where the games are installed
// The places Settings lists (ui.c S_DEST): the user's home, a mounted SD card, the folder in use when it is neither, and the file browser
static int dest_n;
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
static void dest_scan(void) {
    dest_n = 0;
    char p[1024], l[200];
    snprintf(p, sizeof p, "%s/peanuts-games", g_home);
    dest_add(p, "Home");
    // mounted SD cards and other removable media, from /proc/mounts (read-only ones are skipped)
    FILE *f = fopen("/proc/mounts", "r");
    if (f) {
        char line[1400];
        while (fgets(line, sizeof line, f)) {
            char dev[300], mnt[1000], type[80], opts[400];
            if (sscanf(line, "%299s %999s %79s %399s", dev, mnt, type, opts) != 4) continue;
            mnt_unescape(mnt);
            if (strncmp(mnt, "/run/media/", 11) && strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5)) continue;
            if (!strcmp(mnt, "/run/media") || !strcmp(mnt, "/media") || !strcmp(mnt, "/mnt")) continue;
            if (!strcmp(opts, "ro") || !strncmp(opts, "ro,", 3)) continue;
            snprintf(p, sizeof p, "%s/peanuts-games", mnt);
            snprintf(l, sizeof l, "%s", ui_lang ? "SD card" : "Cartão SD");
            if (dest_n < 4) dest_add(p, l);
        }
        fclose(f);
    }
    int in = 0; for (int i = 0; i < dest_n; i++) if (!strcmp(dest_path[i], builds_dir)) in = 1;
    if (!in) dest_add(builds_dir, ui_lang ? "The folder in use" : "Pasta em uso");
    dest_add("", ui_lang ? "Another folder…" : "Outra pasta…");
}
static void dest_choose(int k) {
    if (k < 0 || k >= dest_n) return;
    if (!dest_path[k][0]) { dest_n = 0; pick_start(PICK_BUILDS); return; }
    if (!strcmp(dest_path[k], builds_dir)) { if (cfg_lost[1].want[0]) { cfg_lost[1].want[0] = 0; save_config(); } return; }   // the stand-in chosen: it is the player's now
    cfg_lost[1].want[0] = 0;
    char old[1024]; snprintf(old, sizeof old, "%s", builds_dir);
    snprintf(builds_dir, sizeof builds_dir, "%s", dest_path[k]);
    mkdir_p(builds_dir);
    migrate_saves(old, builds_dir);   // the games built in the old layout keep their progress
    save_config();
    scan_library();
    detect_games();
    snprintf(msg, sizeof msg, ui_lang ? "Games in %s" : "Jogos em %s", builds_dir);
    msg_until = sdl.GetTicks() + 5000;
    fprintf(stderr, "nxb: destino %s\n", builds_dir);
    dest_n = 0; cache_clear();
}

static int copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) return 0;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return 0; }
    char buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { fclose(in); fclose(out); unlink(dst); return 0; }
    int bad = ferror(in);
    fclose(in);
    if (fclose(out) != 0 || bad) { unlink(dst); return 0; }   // a full disk shows here (the last buffer is written at the close)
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

// ------------------------------------------------------------------ the interface (ui.c) and its images (stb, from the repo: build.sh)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
static int shot_hold;   // ui_render leaves the frame unpresented: what a presented one holds is up to the driver (an older frame, or black)
#include "ui.c"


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
static int shot_special;   // --shot prep / prep_fail: the first start's screens
static void screen_install(void); static void screen_install_failed(void); static void shot_prep(int k);
static int shot_save(const char *path) {
    shot_hold = 1;
    if (shot_special == 1) screen_install(); else if (shot_special == 2) screen_install_failed(); else
    ui_render();
    int w = 0, h = 0;
    sdl.GetRendererOutputSize(ren, &w, &h);
    if (w <= 0 || h <= 0) { shot_hold = 0; return 0; }
    uint32_t *px = malloc((size_t)w * h * 4);
    if (!px) { shot_hold = 0; return 0; }
    int ok = sdl.RenderReadPixels(ren, NULL, 0x16362004u, px, w * 4) == 0;
    if (ok) ok = write_bmp(path, px, w, h, w * 4);
    free(px);
    shot_hold = 0; sdl.RenderPresent(ren);
    return ok;
}
// NXB_KEYS (tests): the pad's buttons pressed by itself, one after another ("down a lt start"), "wait=<ms>", "shot=<file.bmp>" for the screen as it is, "pick=<folder>" in the picker, and "quit"
static int keys_script(pads_t *p) {   // 1 when it asks to quit
    static char b[4000]; static char *sv; static uint32_t next; static int on;
    if (!on) { const char *k = getenv("NXB_KEYS"); if (!k) { on = -1; return 0; } snprintf(b, sizeof b, "%s", k); sv = b; on = 1; next = sdl.GetTicks() + 400; }
    if (on < 0 || sdl.GetTicks() < next) return 0;
    char *t = strsep(&sv, " \n"); if (!t) { on = -1; return 0; }
    next = sdl.GetTicks() + 90;   // the turns between two leave every button up
    if (!strncmp(t, "wait=", 5)) next = sdl.GetTicks() + (uint32_t)atoi(t + 5);
    else if (!strncmp(t, "shot=", 5)) { fprintf(stderr, "nxb: shot %s: %s\n", t + 5, shot_save(t + 5) ? "ok" : "failed"); }
    else if (!strncmp(t, "pick=", 5) && pick_active) { snprintf(pick_path, sizeof pick_path, "%s", t + 5); scan_pick(); pick_sel = 0; pick_enter(); }   // the open picker, with that folder
    else if (!strcmp(t, "quit")) return 1;
    else {
        struct { const char *n; int *v; } m[] = {{"up", &p->up}, {"down", &p->down}, {"left", &p->left}, {"right", &p->right}, {"a", &p->a}, {"b", &p->b}, {"x", &p->x}, {"y", &p->y},
            {"lb", &p->lb}, {"rb", &p->rb}, {"lt", &p->lt}, {"rt", &p->rt}, {"start", &p->start}, {"sel", &p->sel}};
        for (size_t i = 0; i < sizeof m / sizeof *m; i++) if (!strcmp(t, m[i].n)) *m[i].v = 1;
    }
    return 0;
}
static void shot_setup(const char *name) {
    // the new screens: lib0 / lib1 / lib2 (carousel, grid, list), install, install_busy, game, gameset, settings, wizard0..7, confirm
    if (getenv("NXB_LANG")) ui_lang = !strcmp(getenv("NXB_LANG"), "en");
    if (getenv("NXB_SCALE")) { ui_scale = atoi(getenv("NXB_SCALE")); fonts_open(); cache_clear(); }
    if (getenv("NXB_THEME")) { ui_theme = atoi(getenv("NXB_THEME")); theme_apply(); }
    if (getenv("NXB_TOAST")) { const char *t = getenv("NXB_TOAST"); say_k(t[0] - '0', t + 2); }   // "kind:text"
    if (getenv("NXB_SEL")) { lib_sel = atoi(getenv("NXB_SEL")); inst_sel = lib_sel; gs_sel = lib_sel; set_sel = lib_sel; }
    if (getenv("NXB_DETAIL")) ui_detail = atoi(getenv("NXB_DETAIL")) != 0;
    if (getenv("NXB_UPD")) { upd.st = atoi(getenv("NXB_UPD")); snprintf(upd.tag, sizeof upd.tag, "v0.2.9"); upd.app_size = 486330752; upd.got = getenv("NXB_UPDGOT") ? atoll(getenv("NXB_UPDGOT")) : 209000000; upd.tools_size = 461943515; }   // the update: Settings' row, the header's box (5 downloading, 6 ready)'s states
    if (getenv("NXB_CAT")) set_cat = atoi(getenv("NXB_CAT")) % SC_N;   // --shot settings: the sub-tab
    if (!strncmp(name, "lib", 3) && isdigit((unsigned char)name[3])) { scr = SCR_LIB; lib_view_r = (name[3] - '0') % 3; return; }   // NXB_SEL: the game
    if (!strcmp(name, "install")) {   // NXB_IFILTER 0..4 (to install, not supported, updates, uninstall, the queue), NXB_IFOCUS 0 list / 1 panel, NXB_IPANEL: the panel's row, NXB_IQ: games to queue ("0,3")
        scr = SCR_INSTALL;
        if (getenv("NXB_IFILTER")) inst_filter = atoi(getenv("NXB_IFILTER")) % INST_NF;
        if (getenv("NXB_IFOCUS")) inst_focus = atoi(getenv("NXB_IFOCUS"));
        if (getenv("NXB_IPANEL")) inst_panel = atoi(getenv("NXB_IPANEL"));
        if (getenv("NXB_ISEL")) inst_sel = atoi(getenv("NXB_ISEL"));
        if (getenv("NXB_UNASK")) { static int r[MAXG]; int n = un_rows(r); if (n) un_ask(r[inst_sel < n ? inst_sel : 0]); if (getenv("NXB_CSEL")) confirm_sel = atoi(getenv("NXB_CSEL")); }   // Uninstall: the question
        if (getenv("NXB_IQ")) { char q[200]; snprintf(q, sizeof q, "%s", getenv("NXB_IQ")); for (char *sv = NULL, *t = strtok_r(q, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) queue_mark(atoi(t), 1); }
        return;
    }
    if (!strcmp(name, "install_busy") && ndet >= 4) {   // a queue that changed while it ran: game 2 builds, 4 then 3 were added
        scr = SCR_INSTALL; qactive = 1; qdone = 1; bld.active = 1;
        queue_mark(1, 1); queue_mark(3, 1); queue_mark(2, 1);
        snprintf(qapp, sizeof qapp, "%s", det[1].app);
        prog_start(sdl.GetTicks()); prog_seg(SEG_SHADERS, 0.4, "traduzindo os shaders  ·  11200 / 27984"); prog.eta_sec = 1500;
        if (getenv("NXB_ISEL")) inst_sel = atoi(getenv("NXB_ISEL"));
        inst_filter = getenv("NXB_IFILTER") ? atoi(getenv("NXB_IFILTER")) % INST_NF : IF_QUEUE;
        return;
    }
    if (!strcmp(name, "game") && ngames) {   // NXB_GAME: the game; NXB_SUB 0..5: the subject (the game, settings, mods, saves, Steam, files); NXB_ROW: its row; NXB_PANE: the focus on the panel's choices
        game_open(getenv("NXB_GAME") ? atoi(getenv("NXB_GAME")) : 0, getenv("NXB_SUB") ? atoi(getenv("NXB_SUB")) % GP_N : 0);
        if (getenv("NXB_ROW")) gp_row = atoi(getenv("NXB_ROW")); gp_pane = getenv("NXB_PANE") != NULL; return;
    }
    if (!strcmp(name, "fail") && ndet) { scr = SCR_INSTALL; fail_open = 1; snprintf(fail_app, sizeof fail_app, "%s", det[0].app); pretty_name(det[0].name, fail_name, sizeof fail_name);
                                         snprintf(fail_err, sizeof fail_err, "%s", getenv("NXB_ERR") ? getenv("NXB_ERR") : "[RED] main build 0123456789abcdef is none of the profile's builds"); return; }
    if (!strcmp(name, "gameset") && ngames) { cur_game = getenv("NXB_GAME") ? atoi(getenv("NXB_GAME")) : 0; gs_pane = getenv("NXB_GSPANE") != NULL; if (getenv("NXB_GSCAT")) gs_cat = atoi(getenv("NXB_GSCAT")) % GC_N; gs_load(&games[cur_game]); scr = SCR_GAMESET; return; }
    if (!strcmp(name, "apply")) { ap_open(getenv("NXB_APK") ? atoi(getenv("NXB_APK")) % NDEF : 0); if (getenv("NXB_APALL")) ap_scope(1); if (getenv("NXB_SSEL")) ap_sel = atoi(getenv("NXB_SSEL")); ap_pane = getenv("NXB_SPANE") != NULL; return; }   // NXB_APK: the option (D_*)
    if (!strcmp(name, "settings")) { scr = SCR_SETTINGS; if (getenv("NXB_SSEL")) set_sel = atoi(getenv("NXB_SSEL")); set_pane = getenv("NXB_SPANE") != NULL; return; }
    if (!strcmp(name, "padmap")) {   // NXB_PADMAP: a spec to show; NXB_PMSEL: the row; NXB_PMPOP=auto|seq|one, NXB_PMSTEP: the small window and its step
        pm_parse(getenv("NXB_PADMAP") ? getenv("NXB_PADMAP") : ctl_padmap, pm_cur); pm_sel = getenv("NXB_PMSEL") ? atoi(getenv("NXB_PMSEL")) : 0; scr = SCR_PADMAP;
        const char *pp = getenv("NXB_PMPOP");
        if (pp) { pm_pop = !strcmp(pp, "auto") ? PMP_AUTO : !strcmp(pp, "seq") ? PMP_SEQ : PMP_ONE; pm_t0 = sdl.GetTicks(); pm_step = getenv("NXB_PMSTEP") ? atoi(getenv("NXB_PMSTEP")) : 0; }
        return;
    }
    if (!strcmp(name, "prep")) { shot_prep(0); return; }
    if (!strcmp(name, "prep_x")) { shot_prep(1); return; }
    if (!strcmp(name, "prep_fail")) { shot_prep(2); return; }
    if (!strncmp(name, "wizard", 6)) { scr = SCR_WIZARD; wiz_step = atoi(name + 6); wiz_at(); return; }
    if (!strcmp(name, "notes")) {   // what's new, with a made-up release
        scr = SCR_LIB; snprintf(upd.tag, sizeof upd.tag, "v0.2.1"); upd.app_size = 490996096; upd.st = UP_AVAIL;
        notes_body("{\"tag_name\":\"v0.2.1\",\"body\":\"## Novidades\\r\\n- **Menu do jogo** novo, com \\u00edcones de Xbox e PlayStation\\r\\n- Contador de FPS com 3 modos\\r\\n- Idioma geral dos jogos, com alternativa\\r\\n\\r\\n## Mais r\\u00e1pido\\r\\n- Instala\\u00e7\\u00e3o sem deixar a Steam lenta\\r\\n- Shaders e host compilados bem mais r\\u00e1pido ([detalhes](https://example.com))\\r\\n- Toque na tela no builder e nos menus\"}");
        if (getenv("NXB_NOTES_JSON")) { static char b[60000]; FILE *f = fopen(getenv("NXB_NOTES_JSON"), "r"); if (f) { size_t n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f); notes_body(b); } }   // a release as GitHub answers it
        notes_open(); return;
    }
    if (!strcmp(name, "confirm")) { scr = SCR_LIB; ask(ui_lang ? "Remove \"Super Mario Odyssey\"? Its folder and save will be deleted." : "Remover \"Super Mario Odyssey\"? A pasta e o save dele serão apagados.", NULL); return; }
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
    else if (!strcmp(name, "picker")) { pick_start(getenv("NXB_PKMODE") ? atoi(getenv("NXB_PKMODE")) : PICK_GAMES); if (getenv("NXB_PKF")) { pk_focus = atoi(getenv("NXB_PKF")); pk_places(); pk_place = 1; } if (getenv("NXB_PKSEL")) pick_sel = atoi(getenv("NXB_PKSEL")); }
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
#define TOOLS_URL_DEFAULT "https://github.com/LanMath1/peanuts-native-arm/releases/download/" TOOLS_TAG "/peanuts-tools.tar.zst"   // the tools of this version: older ones do not fit it
#endif
#define TOOLS_TAG "v0.2.10"   // the release those tools come from (and the ones inside the complete AppImage): <root>/tools.tag, read by the update check
// The complete AppImage carries the build tools of its release (NXB_TOOLS_PKG). After the app updated itself the installed tools are still the old ones
// (<root>/tools.tag), and the games were checked against those: no host or game showed as out of date. So they go in by themselves at the start, before the games
// are looked at, with the "Preparing" screen's progress (up to 0.2.9 a question asked for it). One that fails is tried again at the next start, or in Settings
static int inst_upd;   // the Preparing screen is for that: tools newer than the installed ones, not a first start
static int tools_inside_newer(void) {
    const char *pk = getenv("NXB_TOOLS_PKG"); char tt[40]; tools_tag(tt, sizeof tt);
    return getenv("APPIMAGE") && pk && is_file(pk) && strcmp(tt, TOOLS_TAG);
}
static void tools_update_start(void) {
    if (!tools_ok() || !tools_inside_newer()) return;   // (none installed yet: the first start's own way, before this)
    fprintf(stderr, "nxb: the installed tools are another version's: installing %s\n", TOOLS_TAG);
    inst_upd = 1; run_installer_ui(); inst_upd = 0;
    if (tools_ok()) tools_heal();
}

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
static void shot_prep(int k) {   // --shot prep / prep_x / prep_fail
    if (k == 0) { shot_special = 1; inst.active = 1; inst.total = 1940ull << 20; inst.done = 803ull << 20; }
    else if (k == 1) { shot_special = 1; inst.active = 1; inst.extracting = 1; }
    else { shot_special = 2; inst.failed = 1; snprintf(inst.msg, sizeof inst.msg, "falhou o download das ferramentas"); snprintf(inst.err, sizeof inst.err, "curl: (6) Could not resolve host: github.com"); snprintf(inst.logpath, sizeof inst.logpath, "~/.local/share/peanuts/install.log"); }
}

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
    const char *home = g_home;
    snprintf(c, sizeof c, "%s/peanuts-tools.tar.zst", home);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    snprintf(c, sizeof c, "%s/Downloads/peanuts-tools.tar.zst", home);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    // beside nxb, or one folder up (the workspace a checkout lives in)
    snprintf(c, sizeof c, "%s/peanuts-tools.tar.zst", g_exe_dir);
    if (is_file(c)) { snprintf(inst.pkg, sizeof inst.pkg, "%s", c); return; }
    snprintf(c, sizeof c, "%s/../peanuts-tools.tar.zst", g_exe_dir);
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
        // the repo of the tools before goes first (its built importer and modules, .build, kept): extracted over it, the files a newer version no
        // longer has stayed (an Odin 3 from 0.1.x kept hle_mk8_*.c, which then failed to compile and made the generic host look out of date).
        // peanuts-port/env goes too: up to 0.2.8 it was a venv, whose pyvenv.cfg, left there, sends the package's own Python to the system's modules.
        // Tools up to 0.2.7 kept it in peanuts/.build: that one goes with them (its CMake cache names sources at the old places), and is built again
        execlp("sh", "sh", "-c",
               "if [ -d \"$2/peanuts-native\" ]; then rm -rf \"$2/.build-keep\"; mv \"$2/peanuts-native/.build\" \"$2/.build-keep\" 2>/dev/null; "
               "rm -rf \"$2/peanuts-native\" \"$2/peanuts-port/env\"; mkdir -p \"$2/peanuts-native\"; mv \"$2/.build-keep\" \"$2/peanuts-native/.build\" 2>/dev/null; fi; "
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
                snprintf(inst.msg, sizeof inst.msg, "ferramentas instaladas"); py_ok = -1; ntried = 0; autohost_done = 0;   // what the old tools could not do is asked again
                const char *cu = getenv("PEANUTS_TOOLS_URL");
                if (!cu || !*cu || strstr(cu, "/" TOOLS_TAG "/")) {   // the default package: say which release it is (a custom URL: the caller knows)
                    char tp[1300]; snprintf(tp, sizeof tp, "%s/tools.tag", g_app);
                    FILE *tf = fopen(tp, "w"); if (tf) { fprintf(tf, "%s\n", TOOLS_TAG); fclose(tf); }
                }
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
static int inst_inside(void) { const char *pk = getenv("NXB_TOOLS_PKG"); return pk && *pk && !strcmp(pk, inst.pkg); }   // the package comes from the AppImage itself
static int inst_pct(void) {
    if (inst.extracting || inst.total == 0) return -1;
    int p = (int)(100.0 * (double)inst.done / (double)inst.total);
    return p > 99 ? 99 : (p < 0 ? 0 : p);
}
// The first start's "Preparing" screen: the steps (get the tools, unpack them, ready), the bar, the size; and its error screen
static void prep_frame(void) {
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, DH, U_HEAD, U_BG);
    text(70, 46, F_BIG, "PEANUTS NATIVE", U_TEXT, 0);
    text(70, 96, F_SMALL, inst_upd ? L("Versão nova", "New version") : L("Primeira vez neste aparelho", "First time on this device"), U_DIM, 0);
}
static void screen_install(void) {
    prep_frame();
    int cw = 1100, cx = (DW - cw) / 2, cy = 230, chh = 560;
    rrect(cx, cy, cw, chh, 30, U_CARD);
    int in = inst_inside();   // nothing to download: the first step is not there
    text(cx + 60, cy + 50, F_TITLE, inst_upd ? L("Atualizando o Peanuts", "Updating Peanuts") : L("Preparando o Peanuts", "Getting Peanuts ready"), U_TEXT, cw - 120);
    text(cx + 60, cy + 124, F_SMALL, inst_upd ? L("Nada é baixado. Seus jogos e saves não mudam.", "Nothing is downloaded. Your games and saves stay as they are.") : L("As ferramentas que instalam os jogos vêm uma vez só.", "The tools that install games come only once."), U_DIM, cw - 120);
    // the steps
    const char *st[3] = {L("Baixar as ferramentas", "Download the tools"), L("Descompactar", "Unpack"), L("Pronto", "Ready")};
    int now = inst.extracting ? 1 : 0;
    for (int i = in; i < 3; i++) {
        int y = cy + 190 + (i - in) * 58;
        SDL_Color c = i < now ? U_OK : i == now ? U_ACC : U_FAINT;
        circle(cx + 76, y + 18, 15, c);
        if (i < now) check_mark(cx + 63, y + 5, 26);
        else { char n[4]; snprintf(n, sizeof n, "%d", i + 1 - in); text_center(cx + 76, y + 6, F_TINY, n, (SDL_Color){12, 14, 20, 255}); }
        text(cx + 110, y + 2, F_ROW, st[i], i == now ? U_TEXT : U_DIM, 600);
    }
    // the bar
    int p = inst_pct();
    int bx = cx + 60, bw = cw - 120, by = cy + 390, bh = 18;
    rrect(bx, by, bw, bh, 9, U_BG2);
    if (p >= 0) rrect(bx, by, bw * p / 100 > bh ? bw * p / 100 : bh, bh, 9, U_ACC);
    else if (inst.active) { int seg = bw / 4, pos = (int)((sdl.GetTicks() / 6) % (uint32_t)(bw - seg)); rrect(bx + pos, by, seg, bh, 9, U_ACC); }
    char sline[200];
    if (p >= 0) snprintf(sline, sizeof sline, "%d%%   ·   %llu / %llu MB", p, (unsigned long long)(inst.done >> 20), (unsigned long long)(inst.total >> 20));
    else snprintf(sline, sizeof sline, "%s", inst.extracting ? L("Descompactando: pode levar alguns minutos", "Unpacking: it can take a few minutes") : L("Começando…", "Starting…"));
    text(bx, by + 36, F_SMALL, sline, U_TEXT, bw);
    char foot[600]; snprintf(foot, sizeof foot, "%s %s", L("Guardadas em", "Kept in"), g_app);
    text(bx, by + 80, F_TINY, foot, U_FAINT, bw);
    text_center(DW / 2, DH - 90, F_SMALL, L("Pode deixar o console de lado: o Peanuts segue sozinho.", "You can put the console down: Peanuts carries on by itself."), U_FAINT);
}

static void screen_install_failed(void) {
    prep_frame();
    int cw = 1200, cx = (DW - cw) / 2, cy = 200, chh = 640;
    rrect(cx, cy, cw, chh, 30, U_CARD);
    circle(cx + 96, cy + 96, 36, U_BAD);
    text_center(cx + 96, cy + 70, F_BIG, "!", (SDL_Color){12, 14, 20, 255});
    text(cx + 160, cy + 56, F_BIG, L("Não deu para preparar as ferramentas", "The tools could not be set up"), U_TEXT, cw - 220);
    const char *why = strstr(inst.msg, "permiss") ? L("Sem permissão para gravar na pasta do app.", "No permission to write into the app's folder.")
                    : strstr(inst.msg, "download") ? L("O download falhou: confira a conexão com a internet.", "The download failed: check the internet connection.")
                    : strstr(inst.msg, "extrair") && inst_inside() ? L("O pacote não pôde ser descompactado.", "The package could not be unpacked.")
                    : strstr(inst.msg, "extrair") ? L("O pacote não pôde ser descompactado: falta espaço ou o arquivo veio incompleto.", "The package could not be unpacked: there is no room or the file is incomplete.")
                    : L("A instalação não começou.", "The install did not start.");
    text(cx + 160, cy + 116, F_ROW, why, U_TEXT, cw - 220);
    rrect(cx + 60, cy + 196, cw - 120, 150, 20, U_BG2);
    text(cx + 90, cy + 214, F_SMALL, inst_inside() ? L("Falta espaço?", "No room?") : L("Sem internet?", "No internet?"), U_TEXT, 0);
    wrap_text(cx + 90, cy + 254, F_SMALL, inst_inside() ? L("As ferramentas ocupam cerca de 2 GB. Libere espaço e tente de novo: seus jogos e saves não mudam.", "The tools take about 2 GB. Free some room and try again: your games and saves stay as they are.") : L("Copie peanuts-tools.tar.zst para a mesma pasta do AppImage (ou para o cartão SD) e tente de novo.",
                                              "Copy peanuts-tools.tar.zst next to the AppImage (or onto the SD card) and try again."), U_DIM, cw - 180, 2, 36);
    size_t len = strlen(inst.err);
    const char *tail = len > 150 ? inst.err + (len - 150) : inst.err;
    text(cx + 60, cy + 380, F_TINY, L("Detalhe técnico:", "Technical detail:"), U_FAINT, 0);
    text(cx + 60, cy + 410, F_TINY, tail[0] ? tail : "—", U_DIM, cw - 120);
    if (inst.logpath[0]) { char l[1500]; snprintf(l, sizeof l, "log: %s", inst.logpath); text(cx + 60, cy + 444, F_TINY, l, U_FAINT, cw - 120); }
    // the two ways on
    int by = cy + chh - 130, bw = (cw - 120 - 30) / 2;
    rrect(cx + 60, by, bw, 84, 22, U_SEL);
    int gx = cx + 60 + bw / 2 - (text_w(F_ROW, L("Tentar de novo", "Try again")) + 50) / 2;
    gx += glyph(gx, by + 42, "A") + 14; text(gx, by + 24, F_ROW, L("Tentar de novo", "Try again"), U_TEXT, 0);
    rrect(cx + 60 + bw + 30, by, bw, 84, 22, U_CARD2);
    gx = cx + 60 + bw + 30 + bw / 2 - (text_w(F_ROW, L("Continuar sem elas", "Go on without them")) + 50) / 2;
    gx += glyph(gx, by + 42, "B") + 14; text(gx, by + 24, F_ROW, L("Continuar sem elas", "Go on without them"), U_DIM, 0);
}

// The installer screen loop: progress, then the error screen with retry (A) or skip (B). Shared by the first
// launch and the "Ferramentas de build" row in Settings.
static void run_installer_ui(void) {
    gk_stop();   // the tools' folder is replaced: the kits are placed again after it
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
    paths_init();   // what was looked for before the tools were there (on a console's very first start: python was the system's until the app was opened again)
    if (tools_ok()) {
        snprintf(msg, sizeof msg, "%s", L("Ferramentas instaladas", "Tools installed"));
        msg_until = sdl.GetTicks() + 6000;
        fprintf(stderr, "nxb: ferramentas instaladas em %s\n", g_app);
    } else {
        snprintf(msg, sizeof msg, L("As ferramentas não foram instaladas (log em %s)", "The tools were not installed (log in %s)"), inst.logpath[0] ? inst.logpath : g_app);
        msg_until = sdl.GetTicks() + 8000;
        fprintf(stderr, "nxb: ferramentas nao instaladas (log %s)\n", inst.logpath[0] ? inst.logpath : g_app);
    }
}

// ------------------------------------------------------------------ main
int main(int argc, char **argv) {
    g_argv = argv;
    paths_init();
    snprintf(keys_path, sizeof keys_path, "%s", g_keys);
    snprintf(build_keys, sizeof build_keys, "%s", g_keys);
    snprintf(builds_dir, sizeof builds_dir, "%s", g_default_builds);
    snprintf(host_path, sizeof host_path, "%s", g_host);
    snprintf(games_dir, sizeof games_dir, "%s", g_src);
    // --paths: what this console detected (no window)
    if (argc >= 2 && !strcmp(argv[1], "--paths")) {
        load_config();
        font_pick();
        printf("nxb %s\n", NXB_VERSION);
        printf("exe dir   %s\nroot      %s%s\nrepo      %s%s\nport      %s%s\napp       %s\n", g_exe_dir,
               g_root, getenv("PEANUTS_ROOT") ? "  (PEANUTS_ROOT)" : "",
               g_repo, is_dir(g_repo) ? "" : "  (missing)", g_port, is_dir(g_port) ? "" : "  (missing)", g_app);
        printf("config    %s%s\nbuilds    %s\ngames     %s\nkeys      %s%s\n", g_config, is_file(g_config) ? "" : "  (none yet)",
               builds_dir, games_dir, keys_path, is_file(keys_path) ? "" : "  (not found)");
        printf("python    %s%s\ndotnet    %s%s\nhost bld  %s%s\nfont      %s\ntools_ok  %d\n",
               g_python, is_exec(g_python) ? "" : "  (missing)", g_dotnet[0] ? g_dotnet : "-", g_dotnet[0] && is_exec(g_dotnet) ? "" : "  (missing)",
               g_hostbuild, is_file(g_hostbuild) ? "" : "  (missing)", font_file[0] ? font_file : "(none)", tools_ok());
        char sd[1024]; printf("sd card   %s\n", first_removable(sd, sizeof sd) ? sd : "-");
        return 0;
    }
    // --make-portable <game folder>...: rewrite run.sh and copy the font into folders built by an older nxb
    if (argc >= 3 && !strcmp(argv[1], "--make-portable")) {
        font_pick();
        int rc = 0;
        for (int i = 2; i < argc; i++) {
            char dir[1024]; snprintf(dir, sizeof dir, "%s", argv[i]);
            size_t dl = strlen(dir); while (dl > 1 && dir[dl - 1] == '/') dir[--dl] = 0;
            ngames = 0; add_game_folder(dir);
            if (!ngames || !games[0].playable) { fprintf(stderr, "nxb: %s: no .nup with its pack here\n", dir); rc = 1; continue; }
            launcher_write(&games[0], 1);
            char own[1200]; snprintf(own, sizeof own, "%s/nxhost", dir);
            if (!is_file(own)) { fprintf(stderr, "nxb: %s: no nxhost of its own yet (the builder makes it)\n", dir); rc = 1; }
        }
        return rc;
    }
    // --steam-self: a Steam shortcut "Peanuts Native" to this builder's run.sh
    if (argc >= 2 && !strcmp(argv[1], "--steam-self")) {
        char err[300] = "", run[1200]; uint32_t id = 0; int live;
        snprintf(run, sizeof run, "%s/run.sh", g_exe_dir);
        int r = steam_add_entry("Peanuts Native", run, g_exe_dir, NULL, &id, &live, err, sizeof err); if (live >= 0) close(live);
        fprintf(stderr, "nxb: steam-self: %s (appid %u%s)\n", r == 2 ? "added" : r == 1 ? "already there" : err, id, steam_how == 1 ? ", Steam open" : "");
        return r ? 0 : 1;
    }
    // --steam-remove-under <dir>: the Steam shortcuts whose program is inside dir go (games deleted by hand)
    if (argc >= 3 && !strcmp(argv[1], "--steam-remove-under")) {
        char err[300] = ""; int r = steam_remove_under(argv[2], err, sizeof err);
        fprintf(stderr, "nxb: steam-remove-under %s: %d removed%s%s\n", argv[2], r < 0 ? 0 : r, r < 0 ? ", " : "", r < 0 ? err : "");
        return r < 0;
    }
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
        const char *lines[] = {   // a first build's lines, in their order
            "host: building the game's nxhost first (its thread slot offset goes into the rewrite)",
            "LINK OK",
            "host: DM_SLOT_TLS_NEG=0xe48 (from the game's own nxhost)",
            "importing into /x/game.nup",
            "  [   0.1s] probe                         0 / 0 MiB",
            "  [   5.2s] base/romfs                 1024 / 5500 MiB",
            "  [  40.1s] base/romfs                 5500 / 5500 MiB",
            "wrote /x/game.nup in 95.2s",
            "stage: reading the game's code",
            "stage: making the game data: 123 of 456 MB",
            "stage: translating the shaders",
            "progress 620 1548 translating",
            "wrote /x/shaders/lib.bin",
            "progress 18880 27984 translate",
            "progress 27984 27984 translate",
            "[ok] pack.tsv",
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
    int windowed = getenv("NXB_WINDOWED") != NULL;   // screenshots without a display (--shot): a plain 1920x1080 window
    if (!windowed) win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_SHOWN);
    if (!win && !windowed) win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN);
    if (!win) win = sdl.CreateWindow("Peanuts Builder", 0, 0, 1920, 1080, SDL_WINDOW_SHOWN);
    if (!win) { fprintf(stderr, "CreateWindow: %s\n", sdl.GetError()); return 1; }
    if (sdl.RaiseWindow) sdl.RaiseWindow(win);
    if (sdl.SetWindowInputFocus) sdl.SetWindowInputFocus(win);
    ren = sdl.CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = sdl.CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    x11_init(win);   // after the renderer: making it makes the window again, with another number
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
    if (!font_pick()) { fprintf(stderr, "no TTF font\n"); return 1; }
    fonts_open();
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
    if (tools_ok()) tools_heal();
    if (proot && *proot && !tools_ok() && !getenv("NXB_NO_TOOLS")) {
        fprintf(stderr, "nxb: ferramentas ausentes, instalando\n");
        theme_apply();   // the settings are read after this: without the colours the whole Preparing screen was black (up to 0.2.9)
        const char *lg = getenv("LANG"); int lang = ui_lang; ui_lang = lg && *lg && strncmp(lg, "pt", 2) != 0;   // and the language is asked after it: the console's, for this screen
        run_installer_ui(); ui_lang = lang;
        if (tools_ok()) tools_heal();
    }
    load_config();
    theme_apply();
    if (ui_scale != 100) fonts_open();
    if (!getenv("NXB_DRY") && !getenv("NXB_NO_TOOLS")) tools_update_start();   // the tools inside this AppImage are newer than the installed ones (an app update)
    write_controls();   // the games' controls file matches the settings (and exists) before any game starts
    write_app_version();
    mkdir_p(builds_dir);
    scan_library();
    // every game folder's run.sh up to this launcher now: a Steam shortcut starts it without passing through Play
    for (int i = 0; i < ngames; i++) {
        char own[1500]; snprintf(own, sizeof own, "%s/nxhost", games[i].dir);
        if (games[i].dir[0] && is_file(own)) launcher_upgrade(&games[i]);
    }
    gk_load();
    detect_games();
    auto_host_queue();
    status_start();
    if (!getenv("NXB_DRY") && !getenv("NXB_NOUPD")) upd_check(1);   // quietly: the Settings row and a note when there is a new version
    ui_start();
    if (!g_noauto && !getenv("NXB_DRY")) generic_warm_start();
    fprintf(stderr, "nxb: font %s (games: %s), %d build(s), %d jogo(s) na pasta\n", ui_font_file[0] ? ui_font_file : font_file, font_file, ngames, ndet);
    if (argc >= 4 && !strcmp(argv[1], "--shot")) {
        g_noauto = 1; g_shot = 1;
        for (int t = 0; st_pid > 0 && t < 400; t++) { status_pump(); usleep(50000); }   // the real status of the games shown
        if (getenv("NXB_STALE")) {   // or a made-up one: "Folder=bits" (1 host, 2 code, 4 shaders)
            char v[400]; snprintf(v, sizeof v, "%s", getenv("NXB_STALE")); char *eq = strrchr(v, '=');
            if (eq && nstale < MAXG) { *eq = 0; stale_t *e = (stale_t *)stale_of_dir(v); if (!e) { e = &stale[nstale++]; memset(e, 0, sizeof *e); snprintf(e->folder, sizeof e->folder, "%s", v); } e->bits = atoi(eq + 1); }
            detect_games();   // the made-up bits reach what each dump needs (need_host, host_old)
        }
        if (getenv("NXB_UPDTEST")) { upd_check(0); for (int t = 0; upd.pid > 0 && t < 600; t++) { upd_pump(); usleep(50000); } }   // the real release check
        shot_setup(argv[2]);
        int ok = shot_save(argv[3]);
        fprintf(stderr, "nxb: shot %s: %s\n", argv[3], ok ? "ok" : "failed");
        return ok ? 0 : 1;
    }
    defs_migrate();   // not for a --shot: it writes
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

    if (getenv("NXB_SCREEN")) shot_setup(getenv("NXB_SCREEN"));   // for tests: starts on that screen (the names of --shot), then runs as usual
    int running = 1;
    uint32_t last_build_render = 0, last_focus_check = 0, last_pad_check = 0;
    while (running) {
        SDL_Event e;
        while (sdl.PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_WINDOWEVENT) {
                if (e.win.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    fprintf(stderr, "nxb: window focus lost\n");
                    k_up = k_down = k_left = k_right = k_a = k_b = k_start = k_rb = k_lt = k_rt = 0;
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
            // a tap or a drag on the touchscreen (or the mouse's left button): ui.c touch_*
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == 1) touch_down(e.button.x, e.button.y);
            else if (e.type == SDL_MOUSEBUTTONUP && e.button.button == 1) touch_up(e.button.x, e.button.y);
            else if (e.type == SDL_MOUSEMOTION) touch_move(e.motion.x, e.motion.y);
            else if (e.type == SDL_MOUSEWHEEL) touch_wheel(e.wheel.direction ? -e.wheel.y : e.wheel.y);
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                int down = e.type == SDL_KEYDOWN, s = (int)e.key.sym;
                if (s == SDLK_UP || s == 'w' || s == 'W') k_up = down;
                else if (s == SDLK_DOWN || s == 's' || s == 'S') k_down = down;
                else if (s == SDLK_LEFT || s == 'a' || s == 'A') k_left = down;
                else if (s == SDLK_RIGHT || s == 'd' || s == 'D') k_right = down;
                else if (s == SDLK_RETURN || s == SDLK_SPACE) k_a = down;
                else if (s == SDLK_ESCAPE || s == SDLK_BACKSPACE) k_b = down;
                else if (s == SDLK_TAB) k_rb = down;
                else if (s == '[') k_lt = down;   // keyboard stand-ins for L2 / R2 (the settings' sub-tabs)
                else if (s == ']') k_rt = down;
                else if (s == 'q' || s == 'Q') k_start = down;   // keyboard stand-in for START
                else if (s == 'z' || s == 'Z') k_sel = down;     // keyboard stand-in for Select (blank the screen while installing)
                if (down) k_any = 1;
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
                x11_refocus(win);
            }
        }
        poll_pad();
        if (bld.active) build_pump();
        status_pump(); gk_pump();
        generic_warm_pump();
        upd_pump(); steam_all_pump();
        keys_merge(&cur);   // the keyboard works in the screens and in the picker alike
        touch_merge(&cur);  // and the touchscreen: what a tap pressed, a drag's steps
        if (keys_script(&cur)) running = 0;
        // The screen blanked while installing (Select, ui.c): anything on the pad or the keyboard lights it again, and that press does nothing else
        if (ui_blank && !bld.active && !qactive) { ui_blank = 0; cache_clear(); fprintf(stderr, "nxb: screen on: the install queue ended\n"); }   // the queue is done (or failed): light the screen to show it
        // Only a press that starts after everything was let go lights it: the Select that blanked it is still down for a few frames
        static int blank_armed;
        if (ui_blank) {
            if (!blank_armed) { if (!any_input()) blank_armed = 1; }
            else if (any_input()) { ui_blank = 0; prev = cur; cache_clear(); fprintf(stderr, "nxb: screen on\n"); }
        }
        else if (bld.active && press_sel()) { ui_blank = 1; blank_armed = 0; fprintf(stderr, "nxb: screen off while installing\n"); }
        else if (pick_active) { pick_ui_handle(); }
        else ui_handle();
        now = sdl.GetTicks();
        static uint32_t last_touch; if (any_input()) last_touch = now;
        // installing and the pad left alone for 5 s: 4 frames a second (the progress still moves), so the software renderer's frames leave the CPU to
        // the build and to Steam; a press brings back 30 at once
        // left alone for 10 s with nothing installing: the same 4 a second (a still menu on a handheld's battery)
        int calm = now - last_touch > (bld.active || qactive ? 5000 : 10000);
        if (now - last_build_render > (ui_blank ? 500 : calm ? 250 : 30)) {   // about 30 frames a second: enough for a menu, light on the software renderer (blanked: twice a second)
            last_build_render = now; ui_render();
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
