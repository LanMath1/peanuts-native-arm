// The builder's interface (included by nxb.c, one compilation unit): the library (carousel, grid, list), the installer,
// a page for each game, the settings, and the first-run wizard. Portuguese and English (Settings > Language).
//   Library    the built games, by their covers; A plays, X opens the game's page, Y changes the view
//   Install    the games found in the games folder, one subject each: to install, without support, updates, uninstall, and the queue
//   Game page  the game (Play), its settings (the host's settings.ini and the per-game options of the Android app's
//              Game settings, kept in the folder's game.env), its mods and cheats, its saves, its Steam shortcut, its files
//   Settings   the library's folders, the console's keys and tools, new games' defaults, the controllers, the app
// Every page is drawn the same way, as the in-game menu is (the kit, below): a strip of icons, a large title, rows, and a panel
// Covers: the game's own icon, read from its dump with nximport_cli (the user's keys), kept in
// ~/.cache/peanuts/covers/<title id>.png and copied into the game folder (cover.png) when it is built.


// ------------------------------------------------------------------ drawing kit
// The colours, as Peanuts Android's themes have them (res/values/peanuts_themes.xml: 15 roles, Banana's bn_*): theme_apply() sets them.
//   bg the screen, card cards and dialogs, stroke a card's edge, tint tonal buttons / icon tiles / chips and the focused card, banana the one
//   primary button and the focus frame, on_banana the text on it, text / text2 the words, accent switches and the bar under the chosen tab,
//   leaf ready / done, danger a fault, warn_tint / danger_tint the cards that say so
static SDL_Color U_BG, U_BG2, U_CARD, U_CARD2, U_SEL, U_ACC, U_LINE, U_HEAD, U_TEXT, U_DIM, U_FAINT, U_OK, U_WARN, U_BAD,
    U_BANANA, U_ONBAN, U_ONLEAF, U_DTINT, U_WTINT, U_SELFILL;
typedef struct { const char *pt, *en; uint32_t bg, card, stroke, tint, banana, deep, onban, text, text2, accent, leaf, onleaf, danger, dtint, wtint, sel; } theme_t;   // sel: the selected card's fill (0: from the tint and the banana)
// The colours: this app's seven first (Blue the default), then Peanuts Android's ten
static const theme_t THEMES[] = {
    {"Azul", "Blue", 0x0B0D12, 0x181D27, 0x2C3444, 0x202734, 0x62A6FF, 0xF0BA50, 0x0B0D12, 0xECF0F6, 0x969EAC, 0x62A6FF, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x345CAA},
    {"Preto (OLED)", "Black (OLED)", 0x000000, 0x101114, 0x22242A, 0x1A1C21, 0x62A6FF, 0xF0BA50, 0x000000, 0xECF0F6, 0x969EAC, 0x62A6FF, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x2C4C8C},
    {"Ametista", "Amethyst", 0x0E0B14, 0x1D172A, 0x362C4A, 0x28203A, 0xB28CFF, 0xF0BA50, 0x0E0B14, 0xECF0F6, 0x969EAC, 0xB28CFF, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x6842AA},
    {"Esmeralda", "Emerald", 0x090F0D, 0x14201C, 0x283C34, 0x1C2C26, 0x52D6A0, 0xF0BA50, 0x090F0D, 0xECF0F6, 0x969EAC, 0x52D6A0, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x227658},
    {"Âmbar", "Amber", 0x100D09, 0x221C14, 0x3E3426, 0x2E261B, 0xFFB85A, 0xF0BA50, 0x100D09, 0xECF0F6, 0x969EAC, 0xFFB85A, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x925E1E},
    {"Rosa", "Pink", 0x110B0F, 0x251720, 0x422A38, 0x321F2B, 0xFF80B4, 0xF0BA50, 0x110B0F, 0xECF0F6, 0x969EAC, 0xFF80B4, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x9C3A6C},
    {"Grafite", "Graphite", 0x101011, 0x202023, 0x38383E, 0x2C2C30, 0xC8CCD6, 0xF0BA50, 0x101011, 0xECF0F6, 0x969EAC, 0xC8CCD6, 0x52C88C, 0x0B0D12, 0xE86060, 0x3E1E22, 0x3A2E18, 0x52545C},
    {"Clássico", "Classic", 0x17120C, 0x241C14, 0x3A2E20, 0x3A2D17, 0xFFD43B, 0xF2B705, 0x3B2611, 0xFFF1D2, 0xCDB48C, 0xFFD43B, 0x7FC79A, 0x10241A, 0xFF9670, 0x3D2016, 0x3F3014},
    {"Clássico claro", "Classic light", 0xFFF6E0, 0xFFFDF6, 0xF1DFAE, 0xFFF0C2, 0xFFD43B, 0xF2B705, 0x3B2611, 0x3B2A1A, 0x7A6347, 0x9A6400, 0x1E5B3A, 0xFFF6E0, 0xB83A12, 0xFDE3D8, 0xFFE7B0},
    {"Preto", "Black", 0x000000, 0x141210, 0x2A2622, 0x221F1B, 0xFFD43B, 0xF2B705, 0x3B2611, 0xF7F2EA, 0xADA497, 0xFFD43B, 0x7FC79A, 0x0E2117, 0xFF8A65, 0x2B1510, 0x2B2311},
    {"Aurora", "Aurora", 0x071219, 0x0F1F27, 0x1C333D, 0x163039, 0xB9A4FF, 0x9A80F5, 0x1A0F3D, 0xE7F3F2, 0x9DBAB7, 0xB9A4FF, 0x74E0AE, 0x05261A, 0xFF8F85, 0x3A1A1C, 0x2E2A14},
    {"Contornos", "Contours", 0x12171A, 0x1A2125, 0x2A3338, 0x232C31, 0xFF9F5A, 0xF07F33, 0x2E1404, 0xECEFEA, 0xA3AEAA, 0xFF9F5A, 0x8BD3A4, 0x0F2418, 0xFF8C82, 0x3A1D1B, 0x352A18},
    {"Horizonte", "Horizon", 0x1B1230, 0x22172F, 0x3A2A4A, 0x31233F, 0xFFB36B, 0xF5934A, 0x3A1A05, 0xFBF0F2, 0xCDB0C2, 0xFFB36B, 0x8EDDB0, 0x0E2619, 0xFF8A8A, 0x3E1A22, 0x3A2A17},
    {"Papel", "Paper", 0xF5F2EA, 0xFFFDF8, 0xE3DDD0, 0xECE6DA, 0x2D5BA8, 0x24498A, 0xFFFFFF, 0x1E2226, 0x5A616B, 0x2D5BA8, 0x2E7A4E, 0xFFFFFF, 0xB3261E, 0xF8DEDB, 0xF4E6C2},
    {"Monocromático", "Monochrome", 0x111111, 0x1B1B1B, 0x2E2E2E, 0x262626, 0xEDEDED, 0xCFCFCF, 0x111111, 0xF2F2F2, 0xA8A8A8, 0xEDEDED, 0xD4D4D4, 0x111111, 0xE6E6E6, 0x3A3A3A, 0x303030},
    {"Gelo", "Frost", 0xE6EEF5, 0xF8FBFD, 0xD2DEE8, 0xE2EBF2, 0x2C6CAA, 0x235889, 0xFFFFFF, 0x13202D, 0x4C5D6E, 0x2C6CAA, 0x2E7A4E, 0xFFFFFF, 0xB3261E, 0xF6DEDC, 0xF2E7C6},
    {"Iridescente", "Iridescent", 0x0E0B16, 0x17131F, 0x2C2538, 0x221C2E, 0xF0A8E8, 0xD985D0, 0x2A0A28, 0xF5F0FA, 0xB9AFC8, 0x8FE3E0, 0x9BE8B4, 0x0B2616, 0xFF8F8F, 0x3A1820, 0x2F2A16},
};
#define NTHEMES ((int)(sizeof THEMES / sizeof *THEMES))
static SDL_Color hexc(uint32_t v) { return (SDL_Color){(uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v, 255}; }
static SDL_Color mixc(SDL_Color a, SDL_Color b, int pct) {   // pct of b over a
    return (SDL_Color){(uint8_t)(a.r + (b.r - a.r) * pct / 100), (uint8_t)(a.g + (b.g - a.g) * pct / 100), (uint8_t)(a.b + (b.b - a.b) * pct / 100), 255};
}
static void theme_apply(void) {
    if (ui_theme < 0 || ui_theme >= NTHEMES) ui_theme = 0;
    const theme_t *t = &THEMES[ui_theme];
    U_BG = hexc(t->bg); U_CARD = hexc(t->card); U_LINE = hexc(t->stroke); U_CARD2 = hexc(t->tint); U_BANANA = hexc(t->banana); U_WARN = hexc(t->deep);
    U_ONBAN = hexc(t->onban); U_TEXT = hexc(t->text); U_DIM = hexc(t->text2); U_ACC = hexc(t->accent); U_OK = hexc(t->leaf); U_ONLEAF = hexc(t->onleaf);
    U_BAD = hexc(t->danger); U_DTINT = hexc(t->dtint); U_WTINT = hexc(t->wtint);
    U_BG2 = mixc(U_BG, U_CARD, 50); U_HEAD = U_BG; U_FAINT = mixc(U_DIM, U_BG, 38);
    U_SEL = U_CARD2; U_SEL.a = 254;   // a focused card: rrect draws it in U_SELFILL
    U_SELFILL = t->sel ? hexc(t->sel) : mixc(U_CARD2, U_BANANA, 38);
}
static SDL_Color alpha(SDL_Color c, uint8_t a) { c.a = a; return c; }
static void ui_blend(int on) { if (sdl.SetRenderDrawBlendMode) sdl.SetRenderDrawBlendMode(ren, on ? 1 : 0); }
static void rframe(int x, int y, int w, int h, int r, int t, SDL_Color c);
static void ell_end(int fi, const char *s, int maxw, char *o, size_t n);   // text cut with an ellipsis (settings, further down)
static void ell_mid(int fi, const char *s, int maxw, char *o, size_t n);
static int text_wrap(int x, int y, int fi, const char *s, SDL_Color c, int maxw, int lh, int maxl);
static int wrap_count(int fi, const char *s, int maxw, int maxl);
static void rrect(int x, int y, int w, int h, int r, SDL_Color c) {   // a rounded rectangle, filled; U_SEL: the focused card, U_SELFILL
    if (w <= 0 || h <= 0) return;
    if (c.a == 254 && c.r == U_SEL.r && c.g == U_SEL.g && c.b == U_SEL.b) {
        rrect(x, y, w, h, r, U_SELFILL); return;
    }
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
static void check_mark_c(int x, int y, int s, SDL_Color c) {   // a tick in an s x s box, 4 pixels thick
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    for (int t = -2; t <= 2; t++) {
        sdl.RenderDrawLine(ren, x + s / 8, y + s / 2 + t, x + s * 3 / 8, y + s * 3 / 4 + t);
        sdl.RenderDrawLine(ren, x + s * 3 / 8, y + s * 3 / 4 + t, x + s * 7 / 8, y + s / 4 + t);
    }
}
static void check_mark(int x, int y, int s) { check_mark_c(x, y, s, U_TEXT); }
static void vgrad(int x, int y, int w, int h, SDL_Color a, SDL_Color b) {   // a vertical gradient, in bands
    for (int i = 0; i < h; i += 4) {
        double t = (double)i / (h > 1 ? h - 1 : 1);
        SDL_Color c = {(uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t), (uint8_t)(a.b + (b.b - a.b) * t), (uint8_t)(a.a + (b.a - a.a) * t)};
        fill(x, y + i, w, h - i < 4 ? h - i : 4, c);
    }
}
// the controller in hand, for the button glyphs: Xbox-like (A green, B red, X blue, Y yellow), Nintendo (neutral,
// + and − for Start and Select, L R ZL ZR), PlayStation (the four shapes' colours on a dark button), or a generic pad
enum { PADK_XBOX, PADK_NINTENDO, PADK_PS, PADK_GENERIC };
static int pad_kind(void) {
    static SDL_GameController *seen; static int kind = PADK_GENERIC;
    static const char *test; static int rd; if (!rd) { rd = 1; test = getenv("NXB_PAD"); }   // for tests: ps, nintendo or xbox with no pad there
    if (test && *test) return *test == 'p' ? PADK_PS : *test == 'n' ? PADK_NINTENDO : PADK_XBOX;
    if (!pad) return PADK_GENERIC;
    if (pad == seen) return kind;
    seen = pad;
    const char *nm = sdl.GameControllerName(pad); char n[200] = "";
    for (int i = 0; nm && nm[i] && i < 199; i++) { n[i] = (char)tolower((unsigned char)nm[i]); n[i + 1] = 0; }
    kind = (strstr(n, "nintendo") || strstr(n, "switch") || strstr(n, "pro controller") || strstr(n, "joy-con")) ? PADK_NINTENDO
         : (strstr(n, "xbox") || strstr(n, "x-box") || strstr(n, "xinput") || strstr(n, "microsoft")) ? PADK_XBOX
         : (strstr(n, "playstation") || strstr(n, "dualsense") || strstr(n, "dualshock") || strstr(n, "ps4") || strstr(n, "ps5") || strstr(n, "sony")) ? PADK_PS
         : PADK_XBOX;   // the consoles' own pads (Odin) are laid out as an Xbox pad
    return kind;
}
// the name printed on the button in hand for one of the builder's buttons (A, B, X, Y, LB, RB, LT, RT, Select, Start)
static const char *btn_label(const char *b) {
    int k = pad_kind();
    if (k == PADK_NINTENDO) {
        if (!strcmp(b, "Start")) return "+";
        if (!strcmp(b, "Select")) return "−";
        if (!strcmp(b, "LB")) return "L";
        if (!strcmp(b, "RB")) return "R";
        if (!strcmp(b, "LT")) return "ZL";
        if (!strcmp(b, "RT")) return "ZR";
        if (!strcmp(b, "LT RT")) return "ZL ZR";
    } else if (k == PADK_XBOX) {
        if (!strcmp(b, "Start")) return "Menu";
        if (!strcmp(b, "Select")) return "View";
    } else if (k == PADK_PS) {
        if (!strcmp(b, "LB")) return "L1";
        if (!strcmp(b, "RB")) return "R1";
        if (!strcmp(b, "LT")) return "L2";
        if (!strcmp(b, "RT")) return "R2";
        if (!strcmp(b, "LT RT")) return "L2 R2";
        if (!strcmp(b, "Start")) return "Options";
        if (!strcmp(b, "Select")) return "Share";
    }
    return b;
}
// PlayStation's four shapes, drawn: the app's font (Lexend) does not have them. b: A the cross, B the circle, X the square, Y the triangle
static void ps_shape(int cx, int cy, const char *b, SDL_Color c, SDL_Color bg) {
    int s = 8, t = 3;
    if (*b == 'A') for (int y = -s; y <= s; y++) { fill(cx + y - 2, cy + y, 4, 1, c); fill(cx - y - 2, cy + y, 4, 1, c); }
    else if (*b == 'B') { circle(cx, cy, s + 1, c); circle(cx, cy, s + 1 - t, bg); }
    else if (*b == 'X') { fill(cx - s, cy - s, 2 * s, 2 * s, c); fill(cx - s + t, cy - s + t, 2 * (s - t), 2 * (s - t), bg); }
    else {
        int h = 2 * s - 1, top = cy - s - 1;
        for (int i = 0; i <= h; i++) { int w = i * 10 / 17; fill(cx - w - t / 2, top + i, t, 1, c); fill(cx + w - t / 2, top + i, t, 1, c); }
        int w = h * 10 / 17; fill(cx - w - t / 2, top + h - t + 1, 2 * w + t, t, c);
    }
}
// a controller button as printed on the pad in hand
static int glyph(int x, int cy, const char *b) {
    if (!strcmp(b, "^v")) {   // up and down: drawn, the menus' font has no such arrows
        rrect(x, cy - 17, 56, 34, 17, (SDL_Color){90, 98, 114, 255});
        for (int i = 0; i < 8; i++) { fill(x + 19 - i, cy - 4 + i, 2 * i + 1, 1, U_TEXT); fill(x + 37 - i, cy + 4 - i, 2 * i + 1, 1, U_TEXT); }
        return 56;
    }
    int k = pad_kind(), face = !strcmp(b, "A") || !strcmp(b, "B") || !strcmp(b, "X") || !strcmp(b, "Y");
    SDL_Color c = (SDL_Color){90, 98, 114, 255}, tc = U_TEXT;
    if (face && (k == PADK_XBOX || k == PADK_GENERIC))
        c = !strcmp(b, "A") ? (SDL_Color){70, 180, 110, 255} : !strcmp(b, "B") ? (SDL_Color){214, 84, 84, 255}
          : !strcmp(b, "X") ? (SDL_Color){70, 130, 230, 255} : (SDL_Color){230, 180, 60, 255};
    else if (face && k == PADK_PS) {
        c = (SDL_Color){34, 38, 48, 255};
        tc = !strcmp(b, "A") ? (SDL_Color){120, 160, 240, 255} : !strcmp(b, "B") ? (SDL_Color){236, 100, 110, 255}
           : !strcmp(b, "X") ? (SDL_Color){220, 130, 200, 255} : (SDL_Color){90, 200, 170, 255};
    } else if (face && k == PADK_NINTENDO) c = (SDL_Color){62, 68, 82, 255};
    const char *t = btn_label(b);
    int len = (int)strlen(t), w = len > 1 && strcmp(t, "−") ? text_w(F_TINY, t) + 26 : 34;
    rrect(x, cy - 17, w, 34, 17, c);
    if (face && k == PADK_PS) { ps_shape(x + w / 2, cy, b, tc, c); return w; }
    text_center(x + w / 2, cy - 11, F_TINY, t, tc);
    return w;
}
// the hint bar: pairs of (button, label), "" ends; four at most, the most useful first
// ------------------------------------------------------------------ touch (the touchscreen, or a mouse): a tap does what its place on the screen does
// Each screen says, as it draws, what a tap on a place does (hit_*): press buttons (the hints at the foot, a value's arrows), pick a row and press A on
// it, or call a function. The list is the frame's last; a dialog drawn over a page starts it again (hit_modal), so only the dialog answers. A drag moves
// the selection as the D-pad does, a step a row, and the wheel too. nxb.c's event loop calls touch_down / touch_move / touch_up / touch_wheel and
// touch_merge adds the buttons to the pad's for one turn of the loop: the screens' own handling does the rest, as for a button
enum { HP_UP = 1 << 0, HP_DOWN = 1 << 1, HP_LEFT = 1 << 2, HP_RIGHT = 1 << 3, HP_A = 1 << 4, HP_B = 1 << 5, HP_X = 1 << 6, HP_Y = 1 << 7,
       HP_LB = 1 << 8, HP_RB = 1 << 9, HP_LT = 1 << 10, HP_RT = 1 << 11, HP_START = 1 << 12, HP_SEL = 1 << 13 };
enum { HF_LR = 1, HF_TAP2 = 2 };   // LR: a tap on the row's left or right quarter is ‹ or ›; TAP2: a tap picks the row, a tap on the picked one presses
typedef struct { int x, y, w, h, *sel, val, act, flags; void (*fn)(int); } hit_t;
static hit_t g_hit[256]; static int g_nhit;
static int g_tpulse, g_tany;            // buttons a tap pressed, for one turn of the loop; a finger went down (it wakes a blanked screen)
static int g_tsteps, g_taxis;           // a drag's steps not sent yet (the sign is the direction); 0 up / down, 1 left / right
static int g_tdown, g_tdrag, g_tx0, g_ty0, g_tax, g_tay;
static void hit_clear(void) { g_nhit = 0; }
static void hit_modal(void) { g_nhit = 0; }
static void hit_add(int x, int y, int w, int h, int *sel, int val, void (*fn)(int), int act, int flags) {
    if (g_nhit < (int)(sizeof g_hit / sizeof *g_hit)) g_hit[g_nhit++] = (hit_t){x, y, w, h, sel, val, act, flags, fn};
}
static void hit_pad(int x, int y, int w, int h, int act) { hit_add(x, y, w, h, NULL, 0, NULL, act, 0); }
static void hit_sel(int x, int y, int w, int h, int *sel, int val, int act, int flags) { hit_add(x, y, w, h, sel, val, NULL, act, flags); }
static void hit_fn(int x, int y, int w, int h, void (*fn)(int), int val, int act) { hit_add(x, y, w, h, NULL, val, fn, act, 0); }
static int hint_act(const char *b) {
    static const struct { const char *k; int a; } m[] = {{"A", HP_A}, {"B", HP_B}, {"X", HP_X}, {"Y", HP_Y}, {"LB", HP_LB}, {"RB", HP_RB}, {"LT", HP_LT}, {"RT", HP_RT},
        {"Start", HP_START}, {"Select", HP_SEL}, {"‹", HP_LEFT}, {"›", HP_RIGHT}, {"L1", HP_LB}, {"R1", HP_RB}, {"L2", HP_LT}, {"R2", HP_RT}};
    for (size_t i = 0; i < sizeof m / sizeof *m; i++) if (!strcmp(b, m[i].k)) return m[i].a;
    return 0;
}
static void hint_hit(int x0, int x1, const char *b) {   // a hint's place: its button; "LT RT", "‹ ›": the left half the first, the right half the second
    const char *sp = strchr(b, ' ');
    if (!sp) { hit_pad(x0, DH - 84, x1 - x0, 84, hint_act(b)); return; }
    char a[16]; snprintf(a, sizeof a, "%.*s", (int)(sp - b), b);
    int mid = (x0 + x1) / 2;
    hit_pad(x0, DH - 84, mid - x0, 84, hint_act(a)); hit_pad(mid, DH - 84, x1 - mid, 84, hint_act(sp + 1));
}
static void touch_tap(int x, int y) {
    for (int i = g_nhit - 1; i >= 0; i--) {   // the last drawn is on top
        const hit_t *h = &g_hit[i];
        if (x < h->x || y < h->y || x >= h->x + h->w || y >= h->y + h->h) continue;
        int act = h->act, was = h->sel && *h->sel == h->val;
        if (h->sel) *h->sel = h->val;
        if (h->fn) h->fn(h->val);
        if (h->flags & HF_LR) { if (x < h->x + h->w / 4) act = HP_LEFT; else if (x >= h->x + h->w * 3 / 4) act = HP_RIGHT; }
        if ((h->flags & HF_TAP2) && !was) act = 0;
        g_tpulse |= act;
        return;
    }
}
#define TSTEP 96   // a drag's step: about a row
static void touch_down(int x, int y) { g_tdown = 1; g_tdrag = 0; g_tx0 = g_tax = x; g_ty0 = g_tay = y; g_tany = 1; }
static void touch_move(int x, int y) {
    if (!g_tdown) return;
    if (!g_tdrag) {
        int dx = x - g_tx0, dy = y - g_ty0;
        if (dx * dx + dy * dy < 30 * 30) return;
        g_tdrag = 1; g_taxis = abs(dx) > abs(dy); g_tsteps = 0;
    }
    int d = g_taxis ? x - g_tax : y - g_tay;
    while (d <= -TSTEP) { g_tsteps++; d += TSTEP; if (g_taxis) g_tax -= TSTEP; else g_tay -= TSTEP; }   // the finger up (or left): the next row, as a scroll
    while (d >= TSTEP) { g_tsteps--; d -= TSTEP; if (g_taxis) g_tax += TSTEP; else g_tay += TSTEP; }
}
static void touch_up(int x, int y) { if (g_tdown && !g_tdrag) touch_tap(x, y); g_tdown = 0; g_tdrag = 0; }
static void touch_wheel(int dy) { g_taxis = 0; g_tsteps -= dy; }   // the wheel up: the row above
static void touch_merge(pads_t *p) {
    static int odd;
    if (g_tany) { p->other = 1; g_tany = 0; }
    int a = g_tpulse; g_tpulse = 0;
    if (!a && g_tsteps) {   // one step every other turn: the D-pad's edge needs a turn released between two
        if (!odd) { a = g_tsteps > 0 ? (g_taxis ? HP_RIGHT : HP_DOWN) : (g_taxis ? HP_LEFT : HP_UP); g_tsteps += g_tsteps > 0 ? -1 : 1; }
        odd = !odd;
    }
    if (!a) return;
    p->up |= !!(a & HP_UP); p->down |= !!(a & HP_DOWN); p->left |= !!(a & HP_LEFT); p->right |= !!(a & HP_RIGHT);
    p->a |= !!(a & HP_A); p->b |= !!(a & HP_B); p->x |= !!(a & HP_X); p->y |= !!(a & HP_Y);
    p->lb |= !!(a & HP_LB); p->rb |= !!(a & HP_RB); p->lt |= !!(a & HP_LT); p->rt |= !!(a & HP_RT); p->start |= !!(a & HP_START); p->sel |= !!(a & HP_SEL);
}
static void hints(const char *const *p) {
    int y = DH - 46;
    fill(0, DH - 84, DW, 84, U_BG);
    fill(0, DH - 84, DW, 1, U_LINE);
    int x = 70;
    for (int i = 0, n = 0; p[i] && p[i][0] && n < 4; i += 2, n++) {
        int x0 = x - 16;
        x += glyph(x, y, p[i]) + 12;
        x += text(x, y - 13, F_SMALL, p[i + 1], U_DIM, 0) + 44;
        hint_hit(x0, x - 28, p[i]);
    }
    if (bld.active) { int x0 = x - 16; x += glyph(x, y, "Select") + 12; x += text(x, y - 13, F_SMALL, L("Apagar tela", "Screen off"), U_DIM, 0) + 44; hint_hit(x0, x - 28, "Select"); }   // anywhere, while it installs
    char v[200]; snprintf(v, sizeof v, "Peanuts Native · nxb %s", NXB_VERSION);
    if (x < DW - 70 - text_w(F_TINY, v) - 20) text_right(DW - 70, y - 11, F_TINY, v, U_FAINT);
}
enum { SCR_LIB, SCR_INSTALL, SCR_SETTINGS, SCR_TOPS, SCR_GAME, SCR_GAMESET, SCR_WIZARD, SCR_LOG, SCR_PADMAP, SCR_APPLY };
static int scr = SCR_LIB;
// a message for a few seconds, with what it is: 0 information, 1 done, 2 a warning, 3 an error
static int msg_kind;
static void toast(void) {
    if (sdl.GetTicks() >= msg_until || !msg[0]) return;
    SDL_Color bg[4] = {U_CARD2, mixc(U_CARD, U_OK, 22), U_WTINT, U_DTINT};
    SDL_Color ic = msg_kind == 1 ? U_OK : msg_kind == 2 ? U_WARN : msg_kind == 3 ? U_BAD : U_ACC;
    int k = msg_kind < 0 || msg_kind > 3 ? 0 : msg_kind;
    int w = text_w(F_SMALL, msg) + 120, x = scr == SCR_LIB || scr == SCR_WIZARD || pick_active ? (DW - w) / 2 : w > 1000 ? 60 : 560 - w / 2, y = DH - 184;   // over the rows, not over the panel's button
    rrect(x, y, w, 66, 33, bg[k]);
    rframe(x, y, w, 66, 33, 2, (SDL_Color){ic.r, ic.g, ic.b, 160});
    circle(x + 40, y + 33, 18, ic);
    if (k == 1) check_mark_c(x + 26, y + 19, 28, U_BG);
    else text_center(x + 40, y + 20, F_SMALL, k == 3 ? "×" : k == 2 ? "!" : "i", U_BG);
    text(x + 74, y + 17, F_SMALL, msg, U_TEXT, 0);
}
static void say_k(int kind, const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_kind = kind; msg_until = sdl.GetTicks() + 3500; }
static void say(const char *s) { say_k(0, s); }
static void say_ok(const char *s) { say_k(1, s); }
static void say_warn(const char *s) { say_k(2, s); }
static void say_err(const char *s) { say_k(3, s); }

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
static char cover_tried[MAXG * 4][17]; static int ncover_tried;
static const char *nximport_bin(void) {
    static char p[1300]; snprintf(p, sizeof p, "%s/.build/nximport/nximport_cli", g_repo);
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
    if (ncover_tried < MAXG * 4) snprintf(cover_tried[ncover_tried++], 17, "%s", base);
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
    rrect(x, y, w, h, w / 16, (SDL_Color){U_CARD2.r, U_CARD2.g, U_CARD2.b, (uint8_t)alpha});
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
    if (!ui_lang) for (char *c = out; *c; c++) if (*c == '.') *c = ',';
}

// ------------------------------------------------------------------ screens
static int lib_sel, inst_sel, set_sel, gs_sel, wiz_step, wiz_sel;
static int cur_game = -1;   // the game of the game page (index in games[])
static int confirm_on, confirm_sel, confirm_n = 2; static char confirm_text[300]; static void (*confirm_yes)(void);
static const char *confirm_lab[3]; static void (*confirm_cb[3])(void);   // ask3: three answers, the last one Cancel
static void ask(const char *t, void (*yes)(void)) { snprintf(confirm_text, sizeof confirm_text, "%s", t); confirm_yes = yes; confirm_n = 2; confirm_cb[0] = yes; confirm_cb[1] = confirm_cb[2] = NULL; confirm_on = 1; confirm_sel = 1; }
static void ask3(const char *t, const char *l0, void (*c0)(void), const char *l1, void (*c1)(void)) {
    snprintf(confirm_text, sizeof confirm_text, "%s", t); confirm_yes = NULL; confirm_n = 3;
    confirm_lab[0] = l0; confirm_lab[1] = l1; confirm_lab[2] = L("Cancelar", "Cancel"); confirm_cb[0] = c0; confirm_cb[1] = c1; confirm_cb[2] = NULL;
    confirm_on = 1; confirm_sel = 2;
}

// quitting: always asked first; an installation in progress is cancelled (its process group stopped) before the app exits
static void build_cancel(void);
static void do_quit(void) {
    if (bld.active) { build_cancel(); for (int i = 0; i < 20 && bld.active; i++) { build_pump(); usleep(100000); } }
    sdl.Quit(); exit(0);
}
static void ask_quit(void) {
    if (job_on(NULL)) { ask(L("Um jogo ou um save está sendo copiado agora. Sair mesmo assim? A cópia pode ficar pela metade.", "A game or a save is being copied now. Quit anyway? The copy may be left half done."), do_quit); return; }
    if (bld.active) ask(L("Sair do Peanuts Native? A instalação em andamento será cancelada.", "Quit Peanuts Native? The installation in progress will be cancelled."), do_quit);
    else ask(L("Sair do Peanuts Native?", "Quit Peanuts Native?"), do_quit);
}

// the library's entries: the built games with a folder, then "Install games"
static int lib_n(void) { return ngames + 1; }
static void go(int s) { scr = s; cache_clear(); }

static int ui_blank;   // the screen is blanked while installing (Select; nxb.c's loop: any input lights it again)
static void header(int section);   // the three pages' (Library, Install, Settings), further down
static void err_plain(const char *e, const char **what, const char **help);
static void inst_set(int f); static void inst_open_queue(void);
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


// ---------- play time: run.sh (launcher 7) adds a line per run to the game folder's playtime.tsv: start, seconds, exit code
typedef struct { char dir[1100]; time_t mt; long total, last, last_len; int runs; } playt_t;
static playt_t playts[MAXG]; static int nplayts;
static const playt_t *play_time(const char *dir) {
    static playt_t none, fake;
    if (getenv("NXB_SHOTPLAY")) {   // --shot only: made-up play time, from the folder name's length
        size_t l = strlen(dir); fake.runs = 3; fake.total = (long)(l * 997 % 40000) + 1800; fake.last = (long)time(NULL) - (long)(l * 7919 % 400000); return &fake;
    }
    char p[1300]; snprintf(p, sizeof p, "%s/playtime.tsv", dir);
    struct stat st; if (stat(p, &st)) return &none;
    playt_t *e = NULL;
    for (int i = 0; i < nplayts; i++) if (!strcmp(playts[i].dir, dir)) { e = &playts[i]; break; }
    if (e && e->mt == st.st_mtime) return e;
    if (!e) { if (nplayts == (int)(sizeof playts / sizeof *playts)) nplayts = 0; e = &playts[nplayts++]; }
    memset(e, 0, sizeof *e); snprintf(e->dir, sizeof e->dir, "%s", dir); e->mt = st.st_mtime;
    FILE *f = fopen(p, "r");
    if (f) {
        char ln[200]; long s0, len; int rc;
        while (fgets(ln, sizeof ln, f)) if (sscanf(ln, "%ld\t%ld\t%d", &s0, &len, &rc) >= 2 && len >= 0 && len < 86400 * 3) {
            e->total += len; e->runs++; if (s0 >= e->last) { e->last = s0; e->last_len = len; }
        }
        fclose(f);
    }
    return e;
}
static void fmt_dur(long s, char *o, size_t n) {
    if (s < 60) snprintf(o, n, "%s", s ? L("< 1 min", "< 1 min") : "—");
    else if (s < 3600) snprintf(o, n, "%ld min", s / 60);
    else snprintf(o, n, "%ld h %02ld min", s / 3600, (s / 60) % 60);
}
static void fmt_when(long t, char *o, size_t n) {
    if (!t) { snprintf(o, n, "%s", L("Nunca", "Never")); return; }
    long d = (long)time(NULL) - t;
    if (d < 3600) snprintf(o, n, "%s", L("Agora há pouco", "Just now"));
    else if (d < 86400) snprintf(o, n, L("Há %ld h", "%ld h ago"), d / 3600);
    else if (d < 2 * 86400) snprintf(o, n, "%s", L("Ontem", "Yesterday"));
    else if (d < 30 * 86400) snprintf(o, n, L("Há %ld dias", "%ld days ago"), d / 86400);
    else { struct tm tm; time_t tt = (time_t)t; localtime_r(&tt, &tm); strftime(o, n, "%d/%m/%Y", &tm); }
}

// the library's order (Settings): name, last played, most played, last installed; the first time, the game played last is selected
static long installed_at(const game_t *g) { struct stat st; char p[1300]; snprintf(p, sizeof p, "%s/nxhost", g->dir); if (stat(p, &st) && stat(g->nup, &st)) return 0; return (long)st.st_mtime; }
static int lib_cmp(const void *a, const void *b) {
    const game_t *x = a, *y = b; long kx = 0, ky = 0;
    if (lib_order == 1) { kx = x->dir[0] ? play_time(x->dir)->last : 0; ky = y->dir[0] ? play_time(y->dir)->last : 0; }
    else if (lib_order == 2) { kx = x->dir[0] ? play_time(x->dir)->total : 0; ky = y->dir[0] ? play_time(y->dir)->total : 0; }
    else if (lib_order == 3) { kx = installed_at(x); ky = installed_at(y); }
    if (kx != ky) return kx > ky ? -1 : 1;
    return strcasecmp(x->name, y->name);
}
static int lib_recent(void) {   // the game played last ("Continue playing"), -1 none
    int best = -1; long bt = 0;
    for (int i = 0; i < ngames; i++) if (games[i].dir[0]) { long t = play_time(games[i].dir)->last; if (t > bt) { bt = t; best = i; } }
    return best;
}
static void lib_sort(void) {
    static int first = 1;
    if (lib_order) qsort(games, ngames, sizeof *games, lib_cmp);
    if (first) { first = 0; int r = lib_recent(); if (r >= 0) lib_sel = r; }
}
static const char *order_name(int o) {
    static const char *pt[4] = {"Nome", "Jogados por último", "Mais jogados", "Instalados por último"}, *en[4] = {"Name", "Last played", "Most played", "Last installed"};
    return ui_lang ? en[o & 3] : pt[o & 3];
}
// a game folder's size, kept (walking a folder of several GB each frame would be slow)
static long long game_bytes(const char *dir) {
    static char d[8][700]; static long long b[8]; static int nx;
    for (int i = 0; i < 8; i++) if (d[i][0] && !strcmp(d[i], dir)) return b[i];
    int k = nx++ % 8; snprintf(d[k], sizeof d[k], "%s", dir); b[k] = dir_bytes(dir, 0); return b[k];
}
// why a game shows the state it does, in plain words
static void status_reason(const game_t *g, char *o, size_t n) {
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    int sb = g->dir[0] ? stale_bits(g->dir) : 0;
    if (!g->playable) snprintf(o, n, "%s", L("A instalação não terminou: instale de novo.", "The install did not finish: install it again."));
    else if (g->dir[0] && !is_file(own)) snprintf(o, n, "%s", L("O programa do jogo (host) não foi feito: atualize em Arquivos.", "The game's program (host) was not built: update it in Files."));
    else if (sb & (ST_CODE | ST_SHADERS)) snprintf(o, n, "%s", L("Há um perfil novo: atualize para ter as correções.", "There is a new profile: update to get its fixes."));
    else if (sb & ST_HOST_MUST) snprintf(o, n, "%s", L("O host precisa ser refeito para rodar esta versão.", "The host must be rebuilt to run this version."));
    else if (sb & ST_HOST) snprintf(o, n, "%s", L("Pronto. Há melhorias opcionais do host.", "Ready. Optional host improvements available."));
    else if (g->bringup) snprintf(o, n, "%s", L("Perfil experimental: pode travar ou ter falhas.", "Experimental profile: it may crash or glitch."));
    else snprintf(o, n, "%s", L("Pronto para jogar.", "Ready to play."));
}
// text over several lines, broken at spaces; returns the lines used
static int wrap_text(int x, int y, int fi, const char *s, SDL_Color c, int maxw, int maxl, int lh) {
    int nl = 0; const char *p = s;
    while (*p && nl < maxl) {
        int len = (int)strlen(p), cut = len;
        char tmp[600];
        for (;;) {
            snprintf(tmp, sizeof tmp, "%.*s", cut, p);
            if (cut == len && text_w(fi, tmp) <= maxw) break;
            if (text_w(fi, tmp) <= maxw && (p[cut] == ' ' || !p[cut])) break;
            int k = cut - 1; while (k > 0 && p[k] != ' ') k--;
            if (k <= 0) { cut = len; snprintf(tmp, sizeof tmp, "%.*s", cut, p); break; }   // one word longer than the line: cut by text()
            cut = k;
        }
        if (nl == maxl - 1 && p[cut]) { snprintf(tmp, sizeof tmp, "%s", p); }   // the last line: the rest, cut by text()
        text(x, y + nl * lh, fi, tmp, c, maxw); nl++;
        p += cut; while (*p == ' ') p++;
    }
    return nl;
}
// a status pill: dot and word on a tinted background; returns its width
static int status_pill(int x, int y, const char *st, SDL_Color sc) {
    int w = text_w(F_SMALL, st) + 56;
    rrect(x, y, w, 40, 20, mixc(U_CARD, sc, 20));
    circle(x + 22, y + 20, 6, sc);
    text(x + 36, y + 7, F_SMALL, st, sc, 0);
    return w;
}
static void chip(int x, int y, const char *t, SDL_Color bg, SDL_Color fg) { int w = text_w(F_TINY, t) + 28; rrect(x, y, w, 32, 16, bg); text(x + 14, y + 6, F_TINY, t, fg, 0); }

// ---------- the pages' kit: Install, Settings, a game's page and its settings are one drawing, the in-game menu's (engine/host/plat/menu_linux.c):
// a strip of icons, one a subject (LT / RT), the open one's name, large, beside its icon, its rows under it, and at the right a panel with the row under
// the focus: what it is, what it does, its choices. Every height comes from the text size (lh), so 150% text still has its room
enum { KX = 60, KW = 1000, KPX = 1110, KG = 10 };   // the left column, the panel's left edge, the room between two rows
typedef void (*kicon_t)(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg);   // an icon about 2s wide; bg: what is behind it
enum { KM_SET = -1, KM_WARN = -2 };   // a mark on a subject's icon: something is set in there, something in there needs the player; above 0: a count
static int kit_foot(void) { return DH - 84; }
static int kit_rh(void) { return lh(F_ROW) + 26; }
static int kit_same(SDL_Color a, SDL_Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
static void gc_line(int x0, int y0, int x1, int y1, int t, SDL_Color c) {   // a thick line, as squares along it
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); if (!n) n = 1;
    for (int i = 0; i <= n; i++) fill(x0 + (x1 - x0) * i / n - t / 2, y0 + (y1 - y0) * i / n - t / 2, t, t, c);
}
static void kit_arc(int cx, int cy, int r, int a0, int a1, int t, SDL_Color c) {   // degrees, clockwise from the right
    for (int a = a0; a <= a1; a += 3) { double q = a * 3.14159265 / 180; fill(cx + (int)(r * cos(q)) - t / 2, cy + (int)(r * sin(q)) - t / 2, t, t, c); }
}
enum { KI_TILES, KI_DOWN, KI_GEAR, KI_BAN, KI_RELOAD, KI_TRASH, KI_LIST, KI_CONSOLE, KI_NEW, KI_HOME, KI_PUZZLE, KI_DISK, KI_STEAM, KI_FOLDER };
static void kit_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {
    int t = s / 5 > 2 ? s / 5 : 2;
    switch (k) {
        case KI_TILES: { int q = s * 9 / 10; for (int i = 0; i < 4; i++) rrect(i % 2 ? cx + s / 10 : cx - s / 10 - q, i / 2 ? cy + s / 10 : cy - s / 10 - q, q, q, s / 4, c); break; }
        case KI_DOWN:   // an arrow into a tray
            fill(cx - t / 2, cy - s, t, s, c);
            for (int y = 0; y < s * 6 / 10; y++) fill(cx - s * 6 / 10 + y, cy - s * 3 / 10 + y, 2 * (s * 6 / 10 - y), 1, c);
            fill(cx - s, cy + s - t, 2 * s, t, c); fill(cx - s, cy + s * 4 / 10, t, s * 6 / 10, c); fill(cx + s - t, cy + s * 4 / 10, t, s * 6 / 10, c); break;
        case KI_GEAR:
            for (int i = 0; i < 8; i++) { double a = i * 3.14159265 / 4; circle(cx + (int)(cos(a) * s * 8 / 10), cy + (int)(sin(a) * s * 8 / 10), s / 4, c); }
            circle(cx, cy, s * 8 / 10, c); circle(cx, cy, s * 3 / 10, bg); break;
        case KI_BAN: circle(cx, cy, s, c); circle(cx, cy, s - t, bg); gc_line(cx - s * 6 / 10, cy - s * 6 / 10, cx + s * 6 / 10, cy + s * 6 / 10, t, c); break;
        case KI_RELOAD:   // two arrows round
            kit_arc(cx, cy, s * 8 / 10, 200, 330, t, c); kit_arc(cx, cy, s * 8 / 10, 20, 150, t, c);
            for (int y = 0; y < s * 5 / 10; y++) { fill(cx + s - s * 5 / 10 + y - s / 10, cy - s * 2 / 10 - y, s * 5 / 10 - y, 1, c); fill(cx - s + s / 10, cy + s * 2 / 10 + y, s * 5 / 10 - y, 1, c); }
            break;
        case KI_TRASH:
            fill(cx - s * 9 / 10, cy - s * 7 / 10, s * 18 / 10, t, c); rrect(cx - s * 4 / 10, cy - s, s * 8 / 10, s * 4 / 10, 2, c);
            rrect(cx - s * 7 / 10, cy - s * 4 / 10, s * 14 / 10, s * 14 / 10, s / 5, c); fill(cx - s * 3 / 10 - t / 4, cy - s / 10, t * 7 / 10, s * 8 / 10, bg); fill(cx + s * 3 / 10 - t / 4, cy - s / 10, t * 7 / 10, s * 8 / 10, bg); break;
        case KI_LIST: for (int i = -1; i <= 1; i++) { int y = cy + i * s * 7 / 10; circle(cx - s * 8 / 10, y, t * 8 / 10 + 1, c); fill(cx - s * 4 / 10, y - t / 2, s * 14 / 10, t, c); } break;
        case KI_CONSOLE:   // a handheld: its screen between the two sides
            rrect(cx - s * 12 / 10, cy - s * 7 / 10, s * 24 / 10, s * 14 / 10, s * 4 / 10, c); fill(cx - s * 7 / 10, cy - s * 7 / 10 + t, s * 14 / 10, s * 14 / 10 - 2 * t, bg);
            circle(cx - s * 95 / 100, cy - s / 6, s / 7 + 1, bg); circle(cx + s * 95 / 100, cy + s / 6, s / 7 + 1, bg); break;
        case KI_NEW:   // a cartridge with a plus
            rrect(cx - s * 8 / 10, cy - s, s * 16 / 10, 2 * s, s / 4, c); rrect(cx - s * 8 / 10 + t, cy - s + t, s * 16 / 10 - 2 * t, 2 * s - 2 * t, s / 6, bg);
            fill(cx - s * 4 / 10, cy - t / 2, s * 8 / 10, t, c); fill(cx - t / 2, cy - s * 4 / 10, t, s * 8 / 10, c); break;
        case KI_HOME:
            for (int y = 0; y < s * 9 / 10; y++) fill(cx - y * 12 / 10, cy - s + y, y * 24 / 10 + 1, 1, c);
            rrect(cx - s * 7 / 10, cy - s * 2 / 10, s * 14 / 10, s * 11 / 10, s / 6, c); rrect(cx - s / 4, cy + s * 3 / 10, s / 2, s * 6 / 10 + 1, 2, bg); break;
        case KI_PUZZLE:
            rrect(cx - s * 9 / 10, cy - s * 5 / 10, s * 15 / 10, s * 15 / 10, s / 6, c); circle(cx - s * 15 / 100, cy - s * 6 / 10, s * 3 / 10, c); circle(cx + s * 7 / 10, cy + s / 4, s * 3 / 10, c);
            circle(cx - s * 85 / 100, cy + s / 4, s * 28 / 100, bg); circle(cx - s * 15 / 100, cy + s * 95 / 100, s * 28 / 100, bg); break;
        case KI_DISK:
            rrect(cx - s * 9 / 10, cy - s * 9 / 10, s * 18 / 10, s * 18 / 10, s / 5, c); fill(cx - s * 4 / 10, cy - s * 9 / 10, s * 9 / 10, s * 6 / 10, bg); fill(cx + s * 15 / 100, cy - s * 9 / 10, s / 5, s * 45 / 100, c);
            rrect(cx - s * 5 / 10, cy + s / 10, s, s * 6 / 10, 2, bg); break;
        case KI_STEAM: circle(cx, cy, s, c); circle(cx, cy, s - t, bg); circle(cx + s * 3 / 10, cy - s * 3 / 10, s * 4 / 10, c); circle(cx + s * 3 / 10, cy - s * 3 / 10, s / 5, bg);
            gc_line(cx - s * 8 / 10, cy + s * 2 / 10, cx - s / 10, cy + s * 4 / 10, t, c); circle(cx - s * 15 / 100, cy + s * 4 / 10, s / 4, c); break;
        default:   // a folder
            rrect(cx - s, cy - s * 8 / 10, s, s * 6 / 10, s / 5, c); rrect(cx - s, cy - s * 5 / 10, 2 * s, s * 13 / 10, s / 5, c);
            rrect(cx - s + t, cy - s * 5 / 10 + t, 2 * s - 2 * t, s * 13 / 10 - 2 * t, s / 7, bg); break;
    }
}
static void kit_panel(int top) { fill(KPX, top, DW - KPX, kit_foot() - top, U_BG2); }
static int kit_strip(int y, int n, int cur, kicon_t icon, void (*tap)(int), const int *mark) {   // returns the y under it
    int gw = 66, x0 = KX + gw, gap = 14, tw = (KW - 2 * gw - (n - 1) * gap) / n, th = 76, rw = text_w(F_TINY, btn_label("RT")) + 26;
    hit_pad(KX - 30, y, gw + 26, th, HP_LT); hit_pad(KX + KW - gw + 4, y, gw + 20, th, HP_RT);
    glyph(KX, y + th / 2, "LT"); glyph(KX + KW - rw, y + th / 2, "RT");
    for (int k = 0; k < n; k++) {
        int x = x0 + k * (tw + gap), on = k == cur, m = mark ? mark[k] : 0; SDL_Color bg = on ? U_SELFILL : U_CARD, c = on ? U_TEXT : U_DIM;
        rrect(x, y, tw, th, 16, bg);
        char b[16] = ""; if (m > 0) snprintf(b, sizeof b, "%d", m);
        int bw = b[0] ? text_w(F_ROW, b) + 16 : 0;
        icon(k, x + (tw - bw) / 2, y + th / 2, 20, c, bg);
        if (b[0]) textt(x + (tw - bw) / 2 + 36, text_mid(y, th, F_ROW), F_ROW, b, on ? U_TEXT : U_ACC, 0);
        if (m == KM_WARN || (m == KM_SET && !on)) circle(x + tw - 20, y + 20, m == KM_WARN ? 7 : 5, m == KM_WARN ? U_WARN : U_ACC);
        hit_fn(x, y, tw, th, tap, k, 0);
    }
    return y + th + 22;
}
static int kit_title(int y, kicon_t icon, int k, const char *name, const char *right) {   // returns the first row's y
    int h = lh(F_TITLE), rw = right && *right ? text_w(F_SMALL, right) : 0;
    icon(k, KX + 34, y + h / 2, 28, U_ACC, U_BG);
    textt(KX + 88, y, F_TITLE, name, U_TEXT, KW - 88 - (rw ? rw + 30 : 0));
    if (rw) textt(KX + KW - rw, y + h * 62 / 100 - lh(F_SMALL) / 2, F_SMALL, right, U_DIM, 0);
    return y + h + 20;
}
// a row: its name, its value at the right. st: 0, 1 the focus, 2 the focus while the panel has the pad. lx: where the name starts (28, or past a cover)
enum { KR_VALUE, KR_SMALL, KR_ARROWS, KR_OFF, KR_ON, KR_OPEN };   // the value alone (the row's size, or the small one), between ‹ ›, a switch, or a › that says it opens something
static void kit_box(int x, int y, int w, int h, int r, int t, SDL_Color line, SDL_Color bg) { if (t) rrect(x, y, w, h, r, line); rrect(x + t, y + t, w - 2 * t, h - 2 * t, r - t, bg); }   // a card with an edge t wide (0: none)
static void kit_card(int x, int w, int y, int h, int st) { kit_box(x, y, w, h, 14, st == 2 ? 3 : 0, U_ACC, st == 1 ? U_SELFILL : st ? U_CARD2 : U_CARD); }
static void kit_row(int x, int w, int y, int h, int st, int lx, const char *lab, SDL_Color lc, const char *val, SDL_Color vc, int kind) {
    kit_card(x, w, y, h, st);
    int ty = text_mid(y, h, F_ROW), vx = x + w - 28;
    if (kind == KR_ON || kind == KR_OFF) {   // the value beside a switch: only when it says more than on or off
        int sh = 38, sw = 72, sy = y + (h - sh) / 2, on = kind == KR_ON; SDL_Color off = st == 1 ? mixc(U_SELFILL, U_BG, 45) : U_CARD2;
        rrect(vx - sw, sy, sw, sh, sh / 2, on ? (SDL_Color){46, 150, 98, 255} : off); circle(on ? vx - sh / 2 : vx - sw + sh / 2, y + h / 2, 14, U_TEXT); vx -= sw + 20;
    }
    int ar = kind == KR_ARROWS && st == 1, room = vx - (x + lx) - 30, nw = text_w(F_ROW, lab); if (val && *val && nw > room * 68 / 100) nw = room * 68 / 100;
    textt(x + lx, ty, F_ROW, lab, lc, val && *val ? nw : room);
    if (kind == KR_OPEN) { textt(vx - text_w(F_ROW, "›"), ty, F_ROW, "›", st == 1 ? U_TEXT : U_DIM, 0); vx -= 34; }
    if (!val || !*val) return;
    int fi = kind == KR_ARROWS || kind == KR_VALUE ? F_ROW : F_SMALL, mv = vx - (x + lx + nw) - 30 - (ar ? 72 : 0), vw = text_w(fi, val); if (vw > mv) vw = mv;
    if (ar) { textt(vx - 14, ty, F_ROW, "›", U_TEXT, 0); hit_pad(vx - 42, y, 70, h, HP_RIGHT); vx -= 36; textt(vx - vw - 36, ty, F_ROW, "‹", U_TEXT, 0); hit_pad(vx - vw - 60, y, 60, h, HP_LEFT); }
    textt(vx - vw, text_mid(y, h, fi), fi, val, st != 1 ? vc : kit_same(vc, U_DIM) || kit_same(vc, U_ACC) ? U_TEXT : mixc(vc, U_TEXT, 45), mv);
}
static void kit_scroll(int x, int y, int h, int top, int vis, int n) { if (n <= vis) return; int bh = h * vis / n, by = y + (h - bh) * top / (n - vis); rrect(x, y, 6, h, 3, U_CARD); rrect(x, by, 6, bh, 3, U_FAINT); }
static int kit_first(int sel, int n, int vis) { int t = 0; if (n > vis) { t = sel - vis / 2; if (t > n - vis) t = n - vis; if (t < 0) t = 0; } return t; }   // the first row shown: the focus in the middle
static int kit_vfirst(const int *h, int n, int sel, int room) {   // the same for rows of different heights (the KG between them counted)
    int tot = 0, at = 0; for (int i = 0; i < n; i++) { if (i < sel) at += h[i] + KG; tot += h[i] + KG; }
    tot -= KG; if (tot <= room || !n) return 0;
    int off = at + h[sel < n ? sel : n - 1] / 2 - room / 2; if (off > tot - room) off = tot - room; if (off < 0) off = 0;
    int t = 0, y = 0; while (t < n - 1 && y < off) y += h[t++] + KG;
    return t;
}
static int kit_ch(int sub) { return lh(F_ROW) + (sub ? lh(F_TINY) : 0) + 24; }
static void kit_choice(int x, int y, int w, int h, int on, int foc, const char *lab, const char *sub) {   // one of a row's choices, on the panel
    SDL_Color bg = on ? U_SELFILL : U_CARD;
    kit_box(x, y, w, h, 14, foc ? 4 : 0, on ? U_TEXT : U_ACC, bg);
    circle(x + 36, y + h / 2, 14, on ? U_TEXT : U_DIM); circle(x + 36, y + h / 2, 11, bg); if (on) circle(x + 36, y + h / 2, 7, U_TEXT);
    int s = sub && *sub, yy = y + (h - lh(F_ROW) - (s ? lh(F_TINY) : 0)) / 2;
    textt(x + 70, yy, F_ROW, lab, U_TEXT, w - 90);
    if (s) textt(x + 70, yy + lh(F_ROW), F_TINY, sub, on ? U_TEXT : U_DIM, w - 90);
}
static void kit_tag(int x, int y, int w, int h, const char *lab, const char *t, int on) {   // a word at a choice's right end (the default one), where its name leaves room
    int tw = text_w(F_TINY, t); if (70 + text_w(F_ROW, lab) + 24 + tw + 24 <= w) textt(x + w - 24 - tw, y + (h - lh(F_TINY)) / 2, F_TINY, t, on ? U_TEXT : U_DIM, 0);
}
enum { KB_PLAIN, KB_MAIN, KB_GO, KB_BAD, KB_OFF };
static int kit_bh(void) { return lh(F_ROW) + 28; }
static void kit_button(int x, int y, int w, int kind, int foc, const char *g, const char *lab) {   // g: the pad's button that presses it, drawn before its words (NULL: the focus and A)
    int h = kit_bh(); SDL_Color bg = kind == KB_MAIN ? U_SELFILL : kind == KB_GO ? (SDL_Color){46, 150, 98, 255} : kind == KB_BAD ? U_DTINT : kind == KB_OFF ? U_CARD : U_CARD2;
    if (foc && kind == KB_BAD) bg = U_BAD; else if (foc && kind == KB_PLAIN) bg = U_SELFILL;
    if (foc) { rrect(x - 6, y - 6, w + 12, h + 12, 22, U_TEXT); rrect(x - 3, y - 3, w + 6, h + 6, 19, U_BG2); }
    rrect(x, y, w, h, 16, bg);
    char o[200]; int gw = g ? 34 + 16 : 0; ell_end(F_ROW, lab, w - 40 - gw, o, sizeof o);
    int bx = x + (w - gw - text_w(F_ROW, o)) / 2; if (g) bx += glyph(bx, y + h / 2, g) + 16;
    textt(bx, text_mid(y, h, F_ROW), F_ROW, o, kind == KB_OFF ? U_FAINT : kind == KB_BAD && !foc ? U_BAD : U_TEXT, 0);
}
static int kit_fact(int x, int y, int w, const char *lab, const char *val, SDL_Color vc) {   // a line of facts; returns its height
    int nw = text_w(F_SMALL, lab), vw = text_w(F_SMALL, val), mv = w - nw - 24; if (vw > mv) vw = mv;
    textt(x, y, F_SMALL, lab, U_DIM, 0); textt(x + w - vw, y, F_SMALL, val, vc, mv);
    return lh(F_SMALL) + 8;
}
static int kit_head(int x, int y, int w, const char *name, const char *help, int maxl) {   // the panel's title and what the row does; returns the height
    int y0 = y, hf = text_w(F_TITLE, name) <= w ? F_TITLE : F_BIG;   // a name too long for one large line: the next size, in two
    y += text_wrap(x, y + font_shift[hf], hf, name, U_TEXT, w, lh(hf), 2) + 8;
    if (help && *help) y += text_wrap(x, y + font_shift[F_SMALL], F_SMALL, help, U_DIM, w, lh(F_SMALL), maxl);
    return y - y0 + 20;
}
static int kit_whose(int x, int y, int w, const game_t *g, const char *sub) {   // whose game this is: its cover, its name, the page; returns the height, a rule under it
    int cs = lh(F_ROW) + lh(F_TINY) > 76 ? lh(F_ROW) + lh(F_TINY) : 76;
    draw_cover(g->tid, g->dir, g->name, x, y, cs, cs, 255);
    char nm[256]; pretty_name(g->name, nm, sizeof nm);
    int yy = y + (cs - lh(F_ROW) - lh(F_TINY)) / 2; textt(x + cs + 22, yy, F_ROW, nm, U_TEXT, w - cs - 22); textt(x + cs + 22, yy + lh(F_ROW), F_TINY, sub, U_DIM, w - cs - 22);
    fill(x, y + cs + 24, w, 1, U_LINE);
    return cs + 24 + 24;
}

// ---------- library
static void lib_backdrop(const game_t *g) {
    const char *p = cover_of(g->tid, g->dir);
    SDL_Texture *t = img_get(p, NULL, NULL);
    if (t) {
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, 46);
        SDL_Rect d = {0, -(DW - DH) / 2, DW, DW}; sdl.RenderCopy(ren, t, NULL, &d);
        if (sdl.SetTextureAlphaMod) sdl.SetTextureAlphaMod(t, 255);
    }
    vgrad(0, 0, DW, DH, alpha(U_BG, 150), alpha(U_BG, 250));
}
static void gsum_reset(void); static int steam_has(const game_t *g); static int steam_add(const game_t *g, char *err, size_t en); static int steam_remove_under(const char *dir, char *err, size_t en); static const char *steam_when(void);   // steam.c, further down
static int steam_todo(int *have) {
    int n = 0; *have = 0;
    for (int i = 0; i < ngames; i++) {
        char run[1300]; snprintf(run, sizeof run, "%s/run.sh", games[i].dir);
        if (!games[i].dir[0] || !games[i].playable || !is_file(run)) continue;
        if (steam_has(&games[i])) (*have)++; else n++;
    }
    return n;
}
// every missing game goes to Steam, one a frame: each takes about a second (its images), and the message says which one it is at
static struct { int on, i, shown, total, added, fail; char err[300]; } sall;
static void steam_all_yes(void) { int have; memset(&sall, 0, sizeof sall); sall.total = steam_todo(&have); sall.on = sall.total > 0; sall.shown = -1; }
static void steam_all_pump(void) {
    if (!sall.on) return;
    for (; sall.i < ngames; sall.i++) {
        const game_t *g = &games[sall.i]; char run[1300]; snprintf(run, sizeof run, "%s/run.sh", g->dir);
        if (!g->dir[0] || !g->playable || !is_file(run) || (sall.shown != sall.i && steam_has(g))) continue;
        if (sall.shown != sall.i) {   // said first, done in the next frame
            char nm[256], s[400]; pretty_name(g->name, nm, sizeof nm); sall.shown = sall.i;
            snprintf(s, sizeof s, "%s %d/%d · %s", L("Adicionando à Steam", "Adding to Steam"), sall.added + sall.fail + 1, sall.total, nm); say(s); return;
        }
        if (steam_add(g, sall.err, sizeof sall.err)) sall.added++; else { sall.fail++; fprintf(stderr, "nxb: steam: %s: %s\n", g->name, sall.err); }
        sall.i++; return;
    }
    char s[400]; sall.on = 0;
    if (sall.fail && !sall.added) { say_err(sall.err); return; }
    if (sall.fail) snprintf(s, sizeof s, "%d %s, %d %s", sall.added, L("adicionado(s)", "added"), sall.fail, L("com erro", "failed"));
    else snprintf(s, sizeof s, "%d %s%s", sall.added, L("jogo(s) na Steam", "game(s) in Steam"), steam_when());
    say_ok(s); gsum_reset();
}
static void steam_all(void) {
    if (sall.on) return;
    int have = 0, n = steam_todo(&have);
    if (!n) { say(have ? L("Todos os jogos já estão na Steam", "Every game is in Steam already") : L("Nenhum jogo para adicionar", "No game to add")); return; }
    static char q[300];
    if (have) snprintf(q, sizeof q, "%s %d %s (%d %s)", L("Adicionar", "Add"), n, L("jogo(s) à Steam?", "game(s) to Steam?"), have, L("já estão lá e ficam como estão", "are there already and stay as they are"));
    else snprintf(q, sizeof q, "%s %d %s", L("Adicionar", "Add"), n, L("jogo(s) à Steam?", "game(s) to Steam?"));
    ask(q, steam_all_yes);
}
static void game_open(int gi, int area);   // the game's page (further down)
// ---------- install
// The page's subjects (LT / RT): the games to install, the ones without support, the updates, uninstalling, and the queue. On the first three A puts a
// game in the queue or takes it out; the panel has the game's facts, its options (with or without the update, ignoring the compatibility check) and
// the queue's button. The queue lists what installs now, what comes next and what ended, and its panel pauses, skips and finishes it. ← → moves
// between the list and the panel; Start starts the queue from any subject.
static int inst_filter, inst_focus, inst_panel, inst_cur;   // the filter; 0 the list, 1 the panel; the panel's row; the game shown (det index, -1 none)
static void tap_filter(int f) { if (inst_filter != f) inst_set(f); }
static void tap_list(int r) { (void)r; inst_focus = 0; }
static void tap_panel(int r) { inst_focus = 1; inst_panel = r; }
enum { IP_UPD, IP_FORCE, IP_GO, IP_SKIP, IP_STOP, IP_N };
#define INST_NF 5
static void qapp_name(char *o, size_t n) {   // the game building now: its dump's name, else its folder's (a host built without the dump)
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) { pretty_name(det[i].name, o, n); return; }
    for (int j = 0; j < ngames; j++) if (qapp[0] && !strncmp(games[j].tid, qapp, 13)) { pretty_name(games[j].name, o, n); return; }
    snprintf(o, n, "%s", qapp);
}
enum { IF_SUP, IF_UNSUP, IF_UPD, IF_UNINST, IF_QUEUE };   // an installed game leaves the first two: it is in Updates when it can be, and always in Uninstall
static const char *inst_filter_name(int f) {
    static const char *pt[INST_NF] = {"Para instalar", "Sem suporte", "Atualizações", "Desinstalar", "Fila"}, *en[INST_NF] = {"To install", "Not supported", "Updates", "Uninstall", "Queue"};
    return ui_lang ? en[f] : pt[f];
}
// what an installed game can be brought up to: 1 a newer version of the game in the games folder (an update the profile builds),
// 2 the game behind the profile (code or shaders), 3 its host behind the sources; 0 nothing (or not installed)
static int inst_update(const det_t *d) {
    if (!d->done) return 0;
    for (int j = 0; j < ngames; j++) {
        if (strncmp(games[j].tid, d->app, 13) || !games[j].playable) continue;
        int have = ver_of(games[j].name);
        if (have < 0 && games[j].dir[0]) { const char *b = strrchr(games[j].dir, '/'); have = ver_of(b ? b + 1 : games[j].dir); }
        int avail = d->upd_ver >= 0 && det_sup(d, 1) ? d->upd_ver : -1;
        if (d->base_ver > avail && det_sup(d, 0)) avail = d->base_ver;
        if (have >= 0 && avail > have) return 1;
        if (d->dlc_new) return 4;   // a DLC in the folders the installed game lacks
        int sb = games[j].dir[0] ? stale_bits(games[j].dir) : 0;
        if (sb & (ST_CODE | ST_SHADERS)) return 2;
        if (d->need_host || d->host_old) return 3;
        return 0;
    }
    return 0;
}
static int inst_pass(const det_t *d, int f) { return f == IF_SUP ? !d->done && det_any(d) : f == IF_UNSUP ? !d->done && !det_any(d) : f == IF_UPD ? inst_update(d) > 0 : 0; }
static int un_rows(int *rows) { int n = 0; for (int j = 0; j < ngames; j++) if (games[j].dir[0]) { if (rows) rows[n] = j; n++; } return n; }   // Uninstall: the installed games (their folders), dump or not
static int un_cur = -1;   // Uninstall: the game shown (games[] index)
static int inst_rows(int *rows) { if (inst_filter == IF_UNINST) return un_rows(rows); int n = 0; for (int i = 0; i < ndet; i++) if (inst_pass(&det[i], inst_filter)) rows[n++] = i; return n; }
static int inst_current(void);
static void ver_text(const det_t *d, int v, char *out, size_t n) {   // "v458752 (1.1.2)" when the profile names it
    for (int k = 0; k < d->nbuild; k++) if (d->bver[k] == v) { snprintf(out, n, "v%d (%s)", v, d->bdisp[k]); return; }
    snprintf(out, n, "v%d", v);
}
// how far the game was played with its kit: on this console's chip with Mesa's driver when somebody did, else on any Android device
static const char *gk_tried(const gkit_t *k, SDL_Color *c) {
    const char *h = k->here, *a = k->any;
    if (!strcmp(h, "broken")) { *c = U_BAD; return L("com problemas neste chip", "has problems on this chip"); }
    if (gk_good(h)) { *c = U_OK; return L("já jogado neste chip", "played on this chip"); }
    if (!strcmp(h, "experimental") || !strcmp(a, "experimental")) { *c = U_WARN; return L("só se sabe que abre", "only known to start"); }
    if (gk_good(a)) { *c = U_OK; return L("já jogado em outro chip", "played on another chip"); }
    *c = U_WARN; return L("ninguém testou ainda", "nobody tried it yet");
}
static int gk_line(const det_t *d, char *out, size_t n, SDL_Color *c) {   // the support line of such a game
    const gkit_t *k = gk_of(d->tid);
    if (!gk_on && !d->prof && !d->done && k && k->ok) { snprintf(out, n, "%s", L("Há um kit para este jogo: ligue em Configurações › Instalação", "There is a kit for this game: turn it on in Settings › Installation")); *c = U_WARN; return 1; }
    if (!gk_waits(d)) return 0;
    *c = U_WARN;
    if (k && !k->ok) snprintf(out, n, "%s", L("O kit deste jogo pede uma versão mais nova do Peanuts", "This game's kit needs a newer Peanuts"));
    else if (gk_state == GK_RUN || gk_state == GK_NONE) { snprintf(out, n, "%s", k ? L("Baixando o kit deste jogo…", "Downloading this game's kit…") : L("Procurando um kit para este jogo…", "Looking for a kit for this game…")); *c = U_ACC; }
    else if (gk_state == GK_OFFLINE) snprintf(out, n, "%s", k ? L("Há um kit para este jogo: conecte à internet para baixar", "There is a kit for this game: go online to download it") : L("Sem internet para procurar o kit deste jogo", "No network to look for this game's kit"));
    else { snprintf(out, n, "%s", L("O kit deste jogo não passou na verificação e não foi usado", "This game's kit did not pass its check and was not used")); *c = U_BAD; }
    return 1;
}
// the support line: its text and colour
static void sup_text(const det_t *d, char *out, size_t n, SDL_Color *c) {
    int up = d->use_upd && d->upd_ver >= 0;
    if (d->done && inst_update(d) != 1 && det_ready(d)) { snprintf(out, n, "%s", L("Instalado", "Installed")); *c = U_OK; return; }   // not about the dumps in the folder
    if (gk_line(d, out, n, c)) return;
    if (!d->prof) { snprintf(out, n, "%s", L("Não suportado: ainda não há perfil nem kit para este jogo", "Not supported: no profile and no kit for this game yet")); *c = U_BAD; return; }
    if (det_ok(d)) {
        snprintf(out, n, "%s%s", gk_placed(d->tid) ? L("Suportado por um kit", "Supported by a kit") : L("Suportado", "Supported"), up ? L(", com o update", ", with the update") : d->upd_ver >= 0 ? L(", sem o update", ", without the update") : "");
        *c = d->bringup ? U_WARN : U_OK; return;
    }
    if (up && det_sup(d, 0)) snprintf(out, n, "%s", L("O update não é suportado: instale sem ele", "The update is not supported: install without it"));
    else if (!up && d->upd_ver >= 0 && det_sup(d, 1)) snprintf(out, n, "%s", L("Só é suportado com o update", "Only supported with the update"));
    else {   // the versions it is for: the player knows which update to look for
        char vs[120]; size_t o = 0; vs[0] = 0; for (int k = d->nbuild > 3 ? d->nbuild - 3 : 0; k < d->nbuild && o < sizeof vs; k++) o += (size_t)snprintf(vs + o, sizeof vs - o, "%s%s", o ? L(" ou ", " or ") : "", d->bdisp[k]);
        snprintf(out, n, L("Não suportado nesta versão: o jogo precisa ser a %s", "Not supported in this version: the game has to be %s"), vs[0] ? vs : "?");
    }
    *c = d->force ? U_WARN : U_BAD;
}
static const char *badge_of(const det_t *d, SDL_Color *c) {
    if (gk_waits(d)) { *c = gk_state == GK_RUN ? U_ACC : U_WARN; return gk_state == GK_RUN ? L("Procurando…", "Looking…") : L("Falta o kit", "Kit missing"); }
    if (!gk_on && !d->prof && gk_of(d->tid) && gk_of(d->tid)->ok) { *c = U_WARN; return L("Kit desligado", "Kit off"); }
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
static int wrap_count(int fi, const char *s, int maxw, int maxl) {   // the lines text_wrap would take
    char line[600] = "", word[300]; int nl = 0; const char *p = s;
    while (*p && nl < maxl) {
        size_t k = strcspn(p, " "); snprintf(word, sizeof word, "%.*s", (int)k, p); p += k; while (*p == ' ') p++;
        char t[900]; snprintf(t, sizeof t, "%s%s%s", line, line[0] ? " " : "", word);
        if (line[0] && text_w(fi, t) > maxw) { nl++; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", t);
    }
    if (line[0] && nl < maxl) nl++;
    return nl;
}
static int inst_panel_ok(int r) {   // which panel rows exist now
    int run = bld.active || qactive || qpaused, q = inst_filter == IF_QUEUE;
    if (r == IP_GO) return inst_filter != IF_UNINST && (run || queue_left() > 0);
    if (r == IP_SKIP) return q && bld.active;
    if (r == IP_STOP) return q && (bld.active || qactive);
    const det_t *d = !q && inst_filter != IF_UNINST && inst_cur >= 0 ? &det[inst_cur] : NULL;
    if (!d || (bld.active && inst_cur == inst_current())) return 0;   // the game installing now: no options
    if (d->done && inst_update(d) != 1) return 0;   // made from what is installed: the dumps do not matter
    return r == IP_UPD ? d->upd_ver >= 0 : r == IP_FORCE ? d->prof && !det_ok(d) : 0;
}
// what a game's files weigh: the base, its update and DLC
static long long det_bytes(const det_t *d) {
    long long n = 0; struct stat st;
    if (det_work(d) == 2) {   // the DLC it lacks, alone
        for (int j = 0; j < ngames; j++) if (!strncmp(games[j].tid, d->app, 13) && games[j].dir[0]) { for (int k = 0; k < d->nadd; k++) if (dlc_wanted(d->add[k], games[j].dir) && !stat(d->add[k], &st)) n += st.st_size; break; }
        return n;
    }
    if (!stat(d->path, &st)) n += st.st_size;
    for (int k = 0; k < d->nadd; k++) if (!stat(d->add[k], &st)) n += st.st_size;
    return n;
}
// ---------- the builds this console made (build_history.tsv beside the config): the Builds page's history and the time estimates
//   end (epoch) \t title id \t name \t result (1 done, 0 failed, 2 stopped) \t seconds \t host only \t bytes \t why
typedef struct { long end; char app[14], name[200], err[300]; int result, secs, host_only; long long bytes; } bh_t;
static bh_t bh[80]; static int nbh; static time_t bh_mt = -1;
static void bh_path(char *o, size_t n) { if (getenv("NXB_HIST")) { snprintf(o, n, "%s", getenv("NXB_HIST")); return; } snprintf(o, n, "%s", g_config); char *sl = strrchr(o, '/'); if (sl) snprintf(sl + 1, n - (size_t)(sl + 1 - o), "build_history.tsv"); }
static void bh_load(void) {
    char p[1300]; bh_path(p, sizeof p);
    struct stat st; if (stat(p, &st)) { nbh = 0; return; }
    if (st.st_mtime == bh_mt) return;
    bh_mt = st.st_mtime; nbh = 0;
    FILE *f = fopen(p, "r"); if (!f) return;
    char ln[900];
    while (fgets(ln, sizeof ln, f)) {
        ln[strcspn(ln, "\r\n")] = 0;
        char *c[8] = {0}; int k = 0; char *sv = NULL;
        for (char *t = strtok_r(ln, "\t", &sv); t && k < 8; t = strtok_r(NULL, "\t", &sv)) c[k++] = t;
        if (k < 7) continue;
        bh_t e; memset(&e, 0, sizeof e);
        e.end = atol(c[0]); snprintf(e.app, sizeof e.app, "%s", c[1]); snprintf(e.name, sizeof e.name, "%s", c[2]); e.result = atoi(c[3]); e.secs = atoi(c[4]);
        e.host_only = atoi(c[5]); e.bytes = atoll(c[6]); if (k > 7) snprintf(e.err, sizeof e.err, "%s", c[7]);
        if (nbh == 80) { memmove(bh, bh + 1, sizeof bh[0] * 79); nbh = 79; }
        bh[nbh++] = e;
    }
    fclose(f);
}
// a build that ended (nxb.c build_pump): one line more
static int fail_open; static char fail_app[14], fail_name[256], fail_err[300];   // the card a failed build leaves on the screen
void hist_record(int ok, int canceled, uint64_t start_ms) {
    if (!ok && !canceled) {
        fail_open = 1; snprintf(fail_app, sizeof fail_app, "%s", qapp); snprintf(fail_err, sizeof fail_err, "%s", bld.err); fail_name[0] = 0;
        for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) pretty_name(det[i].name, fail_name, sizeof fail_name);
    }
    char p[1300]; bh_path(p, sizeof p);
    FILE *f = fopen(p, "a"); if (!f) return;
    const det_t *d = NULL; for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) d = &det[i];
    char name[256] = ""; if (d) pretty_name(d->name, name, sizeof name);
    for (char *c = name; *c; c++) if (*c == '\t') *c = ' ';
    char why[300]; snprintf(why, sizeof why, "%s", ok || canceled ? "" : bld.err); for (char *c = why; *c; c++) if (*c == '\t' || *c == '\n') *c = ' ';
    long secs = (long)((sdl.GetTicks() - start_ms) / 1000);
    fprintf(f, "%ld\t%s\t%s\t%d\t%ld\t%d\t%lld\t%s\n", (long)time(NULL), qapp, name[0] ? name : qapp, canceled ? 2 : ok ? 1 : 0, secs, g_dlc_job ? 2 : bld.host_only, d ? det_bytes(d) : 0, why);
    fclose(f);
}
// How many shaders a game's profile has: the rows of its shader_map.tsv (the kits' and the app's own tables; 0 without one). Read once, again when the file changes;
// the file is looked at every 3 seconds at most (the lists ask on every frame)
static int map_rows(const char *app) {
    static struct { char app[14]; int n; long long size; uint32_t at; } c[96]; static int nc;
    uint32_t now = sdl.GetTicks ? (uint32_t)sdl.GetTicks() : 0; int i = 0;
    while (i < nc && strcmp(c[i].app, app)) i++;
    if (i < nc && now - c[i].at < 3000) return c[i].n;
    char p[1400]; snprintf(p, sizeof p, "%s/games/%s000/shader_map.tsv", g_repo, app);
    struct stat st; long long size = stat(p, &st) ? 0 : (long long)st.st_size;
    if (i == nc) { if (nc == 96) i = 95; else nc++; snprintf(c[i].app, sizeof c[i].app, "%s", app); c[i].size = -1; }
    c[i].at = now;
    if (c[i].size == size) return c[i].n;
    c[i].size = size; c[i].n = 0;
    FILE *f = size ? fopen(p, "r") : NULL;
    if (f) { static char b[65536]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0) for (char *q = b; (q = memchr(q, '\n', k - (size_t)(q - b))); q++) c[i].n++; fclose(f); }
    return c[i].n;
}
// a first build by its size and its shaders, on the Odin 2: 6 s, 4 s a GB, 11 s a thousand shaders (GRIS 39 s, Minecraft Dungeons 165, Spyro 570, Bravely Default II 486,
// Princess Peach 880: 5 GB with 56,594 shaders, which its size alone called 2 minutes)
static double est_shaders(long long bytes, int rows) { return 6 + 4 * (double)bytes / 1e9 + 11 * rows / 1000.0; }
// seconds a build of this game should take here, from the builds that went well: its own first, else by its size and shaders, corrected by how the builds so far went on this
// console, else by its size alone; -1 without any
static int build_estimate(const det_t *d, int host_only) {
    bh_load();
    for (int i = nbh - 1; i >= 0; i--) if (bh[i].result == 1 && bh[i].host_only == host_only && !strcmp(bh[i].app, d->app)) return bh[i].secs;
    double sum_s = 0, sum_b = 0, map_s = 0, map_e = 0; int n = 0, rows = host_only ? 0 : map_rows(d->app);
    for (int i = 0; i < nbh; i++) if (bh[i].result == 1 && bh[i].host_only == host_only && (host_only || bh[i].bytes > 0)) {
        int r = host_only ? 0 : map_rows(bh[i].app);
        if (r) { map_s += bh[i].secs; map_e += est_shaders(bh[i].bytes, r); if (!rows) continue; }   // a game without a map is not measured by the kits' long ones
        sum_s += bh[i].secs; sum_b += (double)bh[i].bytes; n++;
    }
    if (rows) {
        double k = map_e > 60 ? map_s / map_e : 1; if (k < 0.4) k = 0.4; if (k > 3) k = 3;
        return (int)(k * est_shaders(det_bytes(d), rows));
    }
    if (!n) return -1;
    if (host_only) return (int)(sum_s / n);
    return sum_b > 0 ? (int)(sum_s / sum_b * (double)det_bytes(d)) : -1;
}
static int job_estimate(void) {   // nxb.c prog_tick: the whole game being installed now
    if (bld.host_only || g_dlc_job) return -1;
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) return build_estimate(&det[i], 0);
    return -1;
}

static const char *seg_label(int seg) {
    switch (seg) {
        case SEG_HOST: return "Host";
        case SEG_IMPORT: return L("Importar", "Import");
        case SEG_PACK: return L("Empacotar", "Pack");
        case SEG_SHADERS: return "Shaders";
        case SEG_END: return L("Finalizando", "Finishing");
        default: return L("Preparando", "Preparing");
    }
}
static void bld_dur(int sec, char *o, size_t n) {
    if (sec < 60) snprintf(o, n, "%d s", sec);
    else if (sec < 3600) snprintf(o, n, "%d min", (sec + 30) / 60);
    else snprintf(o, n, "%d h %02d min", sec / 3600, (sec % 3600) / 60);
}
static void det_kind(const det_t *d, int work, char *o, size_t n) {   // work: nxb.c det_work
    if (work == 2) snprintf(o, n, "%s", L("só a DLC", "the DLC only"));
    else if (work) snprintf(o, n, "%s", L("só o host", "host only"));
    else if (d && d->use_upd && d->upd_ver >= 0) {
        const char *disp = NULL; for (int k = 0; k < d->nbuild; k++) if (d->bver[k] == d->upd_ver) disp = d->bdisp[k];
        if (disp) snprintf(o, n, "%s %s", L("com o update", "with the update"), disp); else snprintf(o, n, "%s v%d", L("com o update", "with the update"), d->upd_ver);
    } else snprintf(o, n, "%s", L("jogo completo", "whole game"));
}
// Updates: what kind of update an installed game has, for the note on the panel: its title, a few words, its colours; 0 none
static int upd_note(const det_t *d, const char **title, char *desc, size_t n, SDL_Color *c, SDL_Color *bg) {
    int u = inst_update(d); if (!u) return 0;
    char v[80], et[40]; int est = build_estimate(d, u == 3 ? 1 : u == 4 ? 2 : 0);
    if (est > 0) fmt_eta(est, et, sizeof et); else snprintf(et, sizeof et, "%s", u == 3 ? "~2 min" : L("15 a 40 min", "15 to 40 min"));
    if (u == 1) {
        ver_text(d, d->upd_ver >= 0 ? d->upd_ver : d->base_ver, v, sizeof v);
        *title = L("Nova versão do jogo", "New version of the game"); *c = U_ACC; *bg = U_CARD2;
        snprintf(desc, n, L("A pasta dos jogos tem uma versão mais nova (%s). Atualizar instala o jogo de novo com ela (%s); o save continua.",
                            "The games folder has a newer version (%s). Updating installs the game again with it (%s); the save stays."), v, et);
    } else if (u == 4) {
        *title = d->dlc_new == 2 ? L("Preparar a DLC", "Prepare the DLC") : L("DLC nova", "New DLC"); *c = U_ACC; *bg = U_CARD2;
        if (d->dlc_new == 2) snprintf(desc, n, "%s", L("A DLC deste jogo está instalada, mas falta conferir os shaders dela: sem eles, algo novo da DLC pode não aparecer. O jogo e o save não mudam.",
                                                       "This game's DLC is installed, but its shaders were not looked at yet: without them something the DLC adds may not show. The game and the save stay as they are."));
        else
        snprintf(desc, n, "%s", L("A pasta tem DLC que este jogo ainda não tem, ou uma versão mais nova dela. Atualizar instala só a DLC e os shaders dela: o jogo instalado não muda e o save continua.",
                                  "The folder has DLC this game does not have yet, or a newer version of it. Updating installs the DLC only, with its shaders: the installed game stays as it is, and so does the save."));
    } else if (u == 2) {
        *title = L("Atualização de perfil", "Profile update"); *c = U_WARN; *bg = U_WTINT;
        snprintf(desc, n, L("O perfil deste jogo mudou (código ou shaders). Recomendada: o jogo é recompilado com o perfil novo (%s); o save continua.",
                            "This game's profile changed (code or shaders). Recommended: the game is built again with the new profile (%s); the save stays."), et);
    } else if (d->need_host) {
        *title = L("Atualização obrigatória do host", "Required host update"); *c = U_BAD; *bg = U_DTINT;
        snprintf(desc, n, L("O host atual não roda esta versão do jogo: precisa ser refeito antes de jogar. Só o host é refeito (%s).",
                            "The current host cannot run this version of the game: it must be built again before playing. Only the host is built (%s)."), et);
    } else {
        *title = L("Atualização opcional do host", "Optional host update"); *c = U_DIM; *bg = U_CARD2;
        snprintf(desc, n, L("Há melhorias no host, o programa que roda o jogo (inclui o menu dentro do jogo). O jogo continua rodando sem ela. Só o host é refeito (%s).",
                            "The host, the program that runs the game (with the in-game menu), has improvements. The game keeps running without them. Only the host is built (%s)."), et);
    }
    return u;
}
// ---------- Uninstall (the Install page's last filter): the installed games, their size on disk, and A to remove one, asked first
// whether to keep a copy of its save (in ~/peanuts-saves/<title id>, beside the Saves page's copies: it comes back when the game is installed again)
static long long un_bytes[MAXG]; static int un_bytes_ng = -1;   // each game folder's size, measured one per frame (-1 not yet)
static void un_sizes_tick(void) {
    if (un_bytes_ng != ngames) { for (int k = 0; k < MAXG; k++) un_bytes[k] = -1; un_bytes_ng = ngames; }
    for (int k = 0; k < ngames && k < MAXG; k++) if (un_bytes[k] < 0 && games[k].dir[0]) { un_bytes[k] = dir_bytes(games[k].dir, 0); break; }
}
static int un_copies(const game_t *g) {
    char d[1300]; snprintf(d, sizeof d, "%s/peanuts-saves/%.16s", g_home, g->tid);
    int n = 0; DIR *dd = opendir(d); if (!dd) return 0;
    struct dirent *e; while ((e = readdir(dd))) { size_t l = strlen(e->d_name); if (l > 7 && !strcmp(e->d_name + l - 7, ".tar.gz")) n++; }
    closedir(dd); return n;
}
static int un_gi = -1;   // the game being asked about
static const char *save_dev(const game_t *g);
static int un_backup(const game_t *g) {   // <date>_uninstall.tar.gz, made before the folder goes; 1 when it is there
    char d[1300]; snprintf(d, sizeof d, "%s/peanuts-saves/%.16s", g_home, g->tid); mkdir_p(d);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d_uninstall.tar.gz", d, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    pid_t p = fork();
    if (p == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execlp("tar", "tar", "-czf", out, "-C", g->dir, "save", save_dev(g), (char *)NULL); _exit(127); }
    if (p < 0) return 0;
    int st = 0; while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    if (!WIFEXITED(st) || WEXITSTATUS(st) || !is_file(out)) { unlink(out); return 0; }
    return 1;
}
// games[] is read again while a page, a question or the Apply list is open (an installation that ends, a copy, a card put back): each index follows its game by its folder.
// Before, "Uninstall X?" answered after another game came in took the one that had moved into X's place
static char hold_cur[1024], hold_un[1024], hold_lib[1024], (*hold_ap)[700]; static int hold_nap;
static int game_at(const char *dir) { if (dir[0]) for (int i = 0; i < ngames; i++) if (!strcmp(games[i].dir, dir)) return i; return -1; }
static const char *dir_at(int i) { return i >= 0 && i < ngames ? games[i].dir : ""; }
static int ap_n(void); static int *ap_gi(int i); static void ap_drop(void);   // defaults.c
static void sel_hold(void) {
    snprintf(hold_cur, sizeof hold_cur, "%s", dir_at(cur_game)); snprintf(hold_un, sizeof hold_un, "%s", dir_at(un_gi)); snprintf(hold_lib, sizeof hold_lib, "%s", dir_at(lib_sel));
    hold_nap = 0; int n = ap_n(); if (n && !hold_ap) hold_ap = malloc(MAXG * sizeof *hold_ap);
    if (hold_ap) for (int i = 0; i < n; i++) snprintf(hold_ap[hold_nap++], sizeof hold_ap[0], "%s", dir_at(*ap_gi(i)));
}
static void sel_back(void) {
    if (hold_cur[0]) cur_game = game_at(hold_cur);
    if (hold_un[0]) un_gi = game_at(hold_un);
    if (hold_lib[0]) { int k = game_at(hold_lib); if (k >= 0) lib_sel = k; else if (lib_sel > ngames) lib_sel = ngames; }
    for (int i = 0; i < hold_nap; i++) *ap_gi(i) = game_at(hold_ap[i]);
    if (hold_nap) ap_drop();
}
static void un_do(int backup) {
    if (un_gi < 0 || un_gi >= ngames) return;
    game_t *g = &games[un_gi]; if (!g->dir[0]) return;
    char nm[256], s2[400]; pretty_name(g->name, nm, sizeof nm);
    if (backup && !un_backup(g)) { say_err(L("A cópia do save falhou: o jogo não foi desinstalado", "The save copy failed: the game was not uninstalled")); return; }
    int sc = 0; char se[300]; if (steam_has(g)) sc = steam_remove_under(g->dir, se, sizeof se) > 0;   // its shortcut in Steam would start nothing
    rm_rf(g->dir);
    snprintf(s2, sizeof s2, "%s %s%s%s", nm, L("desinstalado", "uninstalled"), backup ? L(" · save guardado em Saves", " · save kept in Saves") : "", sc ? L(" · atalho da Steam removido", " · Steam shortcut removed") : "");
    say_ok(s2);
    un_gi = -1; cur_game = -1; un_bytes_ng = -1;
    scan_library(); detect_games(); st_again = 1;
    if (scr == SCR_GAME) { lib_sel = 0; go(SCR_LIB); }   // asked from the game's own page
}
static void un_yes_backup(void) { un_do(1); }
static void un_yes_plain(void) { un_do(0); }
static void un_ask(int gi) {
    if (gi < 0 || gi >= ngames) return;
    game_t *g = &games[gi];
    if (bld.active && qapp[0] && !strncmp(g->tid, qapp, 13)) { say_warn(L("Este jogo está sendo instalado agora", "This game is installing now")); return; }
    if (job_on(g->dir)) { say_warn(L("Espere a tarefa atual terminar", "Wait for the current task to finish")); return; }
    un_gi = gi;
    char nm[256], q[300]; pretty_name(g->name, nm, sizeof nm);
    if (is_dir(g->save) && dir_bytes(g->save, 0) > 0) {
        snprintf(q, sizeof q, L("Desinstalar %s? Quer fazer um backup do save antes?", "Uninstall %s? Back up its save first?"), nm);
        ask3(q, L("Fazer backup e desinstalar", "Back up and uninstall"), un_yes_backup, L("Desinstalar sem backup", "Uninstall without a backup"), un_yes_plain);
    } else {
        snprintf(q, sizeof q, L("Desinstalar %s? A pasta dele é apagada (não há save para guardar).", "Uninstall %s? Its folder is deleted (there is no save to keep)."), nm);
        ask(q, un_yes_plain);
    }
}
// ---------- the Install page's drawing: the subjects' strip, the games of the open one, and the panel with the game under the focus; the queue is a
// subject of its own (what installs now with its steps, what comes next, what ended here before)
static void inst_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {
    static const int m[INST_NF] = {KI_DOWN, KI_BAN, KI_RELOAD, KI_TRASH, KI_LIST}; kit_icon(m[k % INST_NF], cx, cy, s, c, bg);
}
static int inst_running(void) { return bld.active || qactive || qpaused; }
static int un_copies(const game_t *g);
// the queue's rows: 0 the game installing (i: det[], -1 a host made without its dump), 1 one that waits (det[]), 2 one that ended (bh[], newest first), 3 a heading
typedef struct { int kind, i, h; char lab[120]; } qrow_t;
static qrow_t qrows[MAXG + 40]; static int nqrows;
static int q_card_h(void) { return 22 + lh(F_ROW) + lh(F_SMALL) + 18 + lh(F_TINY) + 20 + 18 + lh(F_SMALL) + 8 + 8 + 14 + lh(F_SMALL) + 8 + 10 + 24; }
static void inst_fix(void) { if (inst_sel >= nqrows) inst_sel = nqrows - 1; if (inst_sel < 0) inst_sel = 0; while (inst_sel < nqrows - 1 && qrows[inst_sel].kind == 3) inst_sel++; }   // the focus on a row, not on a heading
static void q_rows(void) {
    nqrows = 0; bh_load(); int cur = inst_current(), rh = kit_rh(), hh = lh(F_SMALL) + 12;
    if (bld.active) qrows[nqrows++] = (qrow_t){0, cur, q_card_h(), ""};
    int nn = 0, tot = 0;
    for (int i = 0; i < ndet; i++) if (det[i].sel && i != cur) { nn++; int e = build_estimate(&det[i], det_work(&det[i])); if (e > 0) tot += e; }
    if (nn) {
        if (bld.active) { qrow_t *q = &qrows[nqrows++]; *q = (qrow_t){3, 0, hh, ""}; char et[40]; if (tot > 0) { fmt_eta(tot, et, sizeof et); snprintf(q->lab, sizeof q->lab, "%s (%d)  ·  %s", L("A seguir", "Next"), nn, et); } else snprintf(q->lab, sizeof q->lab, "%s (%d)", L("A seguir", "Next"), nn); }
        for (int pos = 1, nq = queue_left(); pos <= nq; pos++) for (int i = 0; i < ndet; i++) if (queue_pos(i) == pos && i != cur) { qrows[nqrows++] = (qrow_t){1, i, rh, ""}; break; }
    }
    int max = ui_detail ? 30 : 8;
    if (nbh) { qrow_t *q = &qrows[nqrows++]; *q = (qrow_t){3, 0, hh, ""}; snprintf(q->lab, sizeof q->lab, "%s", L("Terminados", "Finished")); }
    for (int k = nbh - 1; k >= 0 && k >= nbh - max; k--) qrows[nqrows++] = (qrow_t){2, k, rh, ""};
}
static void inst_draw_now(int x, int y, int w, int h, int on) {   // the game installing now: its steps, what it is doing and how much is done
    int cur = inst_current(); const det_t *cd = cur >= 0 ? &det[cur] : NULL;
    const game_t *cg = NULL; for (int j = 0; j < ngames; j++) if (qapp[0] && !strncmp(games[j].tid, qapp, 13)) cg = &games[j];
    char nm[256], t[500], a[160], b[160]; qapp_name(nm, sizeof nm);
    kit_box(x, y, w, h, 18, on ? 4 : 0, U_ACC, U_CARD);
    int px = x + 28, pw = w - 56, cs = lh(F_ROW) + lh(F_SMALL), cy = y + 22;
    draw_cover(cd ? cd->tid : cg ? cg->tid : qapp, cd ? NULL : cg ? cg->dir : NULL, nm, px, cy, cs, cs, 255);
    det_kind(cd, g_dlc_job ? 2 : bld.host_only, a, sizeof a); int kw = text_w(F_SMALL, a);
    textt(px + pw - kw, text_mid(cy, lh(F_ROW), F_SMALL), F_SMALL, a, U_DIM, 0);
    textt(px + cs + 22, cy, F_ROW, nm, U_TEXT, pw - cs - 22 - kw - 24); cy += lh(F_ROW);
    bld_dur((int)((sdl.GetTicks() - prog.start) / 1000), a, sizeof a);
    if (qstopped) snprintf(t, sizeof t, "%s  ·  %s %s", L("Pausado", "Paused"), L("começou há", "started"), a);
    else { fmt_eta(prog.eta_sec, b, sizeof b); snprintf(t, sizeof t, "%s %s  ·  %s", L("Começou há", "Started"), a, prog.eta_sec < 0 ? L("calculando o tempo", "working out the time") : ""); if (prog.eta_sec >= 0) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, "%s %s", L("faltam", "left:"), b); } }
    textt(px + cs + 22, cy, F_SMALL, t, qstopped ? U_WARN : U_DIM, pw - cs - 22); cy += lh(F_SMALL) + 18;
    // the steps
    static const int whole[4] = {SEG_HOST, SEG_IMPORT, SEG_PACK, SEG_SHADERS}, of_dlc[2] = {SEG_IMPORT, SEG_SHADERS};
    const int *segs = g_dlc_job ? of_dlc : whole; int ns = bld.host_only ? 1 : g_dlc_job ? 2 : 4, cw = (pw - (ns - 1) * 10) / ns, sh = lh(F_TINY) + 20;
    for (int k = 0; k < ns; k++) {
        int sg = segs[k], done = bld.host_only ? 0 : prog.seg > sg, now = bld.host_only ? 1 : g_dlc_job ? (sg == SEG_IMPORT) == (prog.seg <= SEG_IMPORT) : prog.seg == sg, cx = px + k * (cw + 10);
        rrect(cx, cy, cw, sh, 12, now ? (qstopped ? U_WARN : U_BANANA) : done ? U_CARD2 : U_BG2);
        const char *lb = seg_label(sg); int lw = text_w(F_TINY, lb) + (done ? 26 : 0), lx = cx + (cw - lw) / 2;
        if (done) { check_mark_c(lx, cy + sh / 2 - 9, 18, U_OK); lx += 26; }
        textt(lx, text_mid(cy, sh, F_TINY), F_TINY, lb, now ? U_ONBAN : done ? U_OK : U_FAINT, cw - 10);
    }
    cy += sh + 18;
    snprintf(t, sizeof t, "%s", prog.stage); char *cnt = strstr(t, "  ·  "); if (cnt) { *cnt = 0; cnt += 5 + 1; while (*cnt == ' ') cnt++; }   // the step's words, and its count at the right
    if (t[0] >= 'a' && t[0] <= 'z') t[0] -= 32;
    int nw = cnt ? text_w(F_SMALL, cnt) : 0;
    textt(px, cy, F_SMALL, t, U_TEXT, pw - nw - 20); if (cnt) textt(px + pw - nw, cy, F_SMALL, cnt, U_DIM, 0);
    cy += lh(F_SMALL) + 8;
    rrect(px, cy, pw, 8, 4, U_BG2);
    if (prog.seg_frac >= 0) rrect(px, cy, (int)(pw * (prog.seg_frac > 1 ? 1 : prog.seg_frac)), 8, 4, qstopped ? U_WARN : U_BANANA);
    else if (!qstopped) { int sw = pw / 5, off = (int)((sdl.GetTicks() / 6) % (uint64_t)(pw + sw)) - sw, l = off < 0 ? 0 : off, r = off + sw > pw ? pw : off + sw; if (r > l) rrect(px + l, cy, r - l, 8, 4, U_BANANA); }   // no count: it moves to show it works
    cy += 8 + 14;
    int pct = prog.pct > 0 ? prog.pct : 0; snprintf(a, sizeof a, "%d%%", pct);
    textt(px, cy, F_SMALL, "Total", U_TEXT, 0); textt(px + pw - text_w(F_SMALL, a), cy, F_SMALL, a, U_TEXT, 0); cy += lh(F_SMALL) + 8;
    rrect(px, cy, pw, 10, 5, U_BG2); rrect(px, cy, pw * pct / 100, 10, 5, qstopped ? U_WARN : U_ACC);
}
static void inst_draw_queue(int y) {   // the queue's rows
    int foot = kit_foot() - 20, h[MAXG + 40]; for (int i = 0; i < nqrows; i++) h[i] = qrows[i].h;
    if (!nqrows) { rrect(KX, y, KW, 3 * lh(F_SMALL) + 60, 18, U_CARD); text_wrap(KX + 36, y + 30 + font_shift[F_SMALL], F_SMALL, L("Nenhum jogo na fila. Escolha em \"Para instalar\" ou \"Atualizações\": A põe o jogo aqui.", "No game in the queue. Pick them in \"To install\" or \"Updates\": A puts a game here."), U_DIM, KW - 72, lh(F_SMALL), 3); return; }
    int top = kit_vfirst(h, nqrows, inst_sel, foot - y), cy = y, i = top, place = 0;
    for (int k = 0; k < top; k++) if (qrows[k].kind == 1) place++;
    for (; i < nqrows && cy + h[i] <= foot; cy += h[i] + KG, i++) {
        const qrow_t *q = &qrows[i]; int on = i == inst_sel ? (inst_focus ? 2 : 1) : 0;
        if (q->kind == 3) { textt(KX + 6, cy + 8, F_SMALL, q->lab, U_ACC, KW); continue; }
        hit_add(KX, cy, KW, h[i], &inst_sel, i, tap_list, HP_A, q->kind == 1 ? 0 : HF_TAP2);
        if (q->kind == 0) { inst_draw_now(KX, cy, KW, h[i], on == 1); continue; }
        char t[400], a[120], b[200]; int cs = h[i] - 16;
        if (q->kind == 1) {
            const det_t *d = &det[q->i]; char pn[256]; pretty_name(d->name, pn, sizeof pn); int ho = det_work(d), e = build_estimate(d, ho);
            snprintf(t, sizeof t, "%d.  %s%s", ++place, pn, d->force ? L("  (forçado)", "  (forced)") : ""); det_kind(d, ho, a, sizeof a);
            if (e > 0) { char et[60]; fmt_eta(e, et, sizeof et); if (ui_detail) snprintf(b, sizeof b, "%s  ·  %s", a, et); else snprintf(b, sizeof b, "%s", et); } else snprintf(b, sizeof b, "%s", a);
            kit_row(KX, KW, cy, h[i], on, 8 + cs + 18, t, U_TEXT, b, U_DIM, KR_SMALL); draw_cover(d->tid, NULL, d->name, KX + 8, cy + 8, cs, cs, 255);
        } else {
            const bh_t *e = &bh[q->i]; char wh[60]; fmt_when(e->end, wh, sizeof wh);
            SDL_Color c = e->result == 1 ? U_DIM : e->result == 2 ? U_DIM : U_BAD;
            if (e->result == 1) { bld_dur(e->secs, a, sizeof a); if (ui_detail) snprintf(b, sizeof b, "%s%s  ·  %s", e->host_only == 2 ? L("só a DLC, ", "DLC only, ") : e->host_only ? L("só o host, ", "host only, ") : "", a, wh); else snprintf(b, sizeof b, "%s", wh); }
            else snprintf(b, sizeof b, "%s", e->result == 2 ? L("Cancelado", "Cancelled") : L("Falhou", "Failed"));
            kit_row(KX, KW, cy, h[i], on, 76, e->name, U_TEXT, b, c, KR_SMALL);
            int ix = KX + 40, iy = cy + h[i] / 2; if (e->result == 1) check_mark_c(ix - 13, iy - 13, 26, U_OK); else { circle(ix, iy, 13, c); text_center(ix, iy - 14, F_SMALL, e->result == 2 ? "–" : "!", U_BG); }
        }
    }
    kit_scroll(KX + KW + 14, y, foot - y, top, i - top, nqrows);
}
static void inst_buttons(int x, int w, int foot) {   // the queue's buttons, from the foot up
    int run = inst_running(), nq = queue_left(), ids[3], n = 0; char s[120];
    if (inst_panel_ok(IP_GO)) ids[n++] = IP_GO;
    if (inst_filter == IF_QUEUE) { if (inst_panel_ok(IP_SKIP)) ids[n++] = IP_SKIP; if (inst_panel_ok(IP_STOP)) ids[n++] = IP_STOP; }
    int bh = kit_bh(), y = foot - n * bh - (n - 1) * 12;
    for (int k = 0; k < n; k++, y += bh + 12) {
        int on = inst_focus == 1 && inst_panel == ids[k], kind = KB_PLAIN; const char *lb = s;
        if (ids[k] == IP_GO) {
            if (inst_filter != IF_QUEUE && run) { snprintf(s, sizeof s, "%s (%d)", L("Ver a fila", "See the queue"), nq); kind = KB_MAIN; }
            else if (!run) { snprintf(s, sizeof s, "%s (%d)", L("Iniciar fila", "Start the queue"), nq); kind = KB_GO; }
            else { lb = qstopped || qpaused ? L("Continuar", "Continue") : L("Pausar", "Pause"); kind = KB_MAIN; }
        } else if (ids[k] == IP_SKIP) lb = L("Pular este jogo", "Skip this game");
        else { lb = L("Finalizar fila", "Finish the queue"); kind = KB_BAD; }
        hit_fn(x, y, w, bh, tap_panel, ids[k], HP_A);
        kit_button(x, y, w, kind, on, !on && ids[k] == IP_GO && !run ? "Start" : NULL, lb);
    }
}
static void inst_panel_queue(int x, int w, int y) {
    int foot = kit_foot() - 26, run = inst_running(), nq = queue_left(); char t[300], a[80];
    const qrow_t *q = inst_sel < nqrows ? &qrows[inst_sel] : NULL;
    if (q && q->kind == 2 && !inst_focus) {   // one that ended: when, how long, and what went wrong
        const bh_t *e = &bh[q->i]; const char *what = "", *help = "";
        if (e->result == 0) err_plain(e->err, &what, &help);
        y += kit_head(x, y, w, e->name, e->result == 1 ? L("Instalado. Está na biblioteca.", "Installed. It is in the library.") : e->result == 2 ? L("A instalação foi cancelada por você.", "You cancelled the installation.") : what, 4);
        fmt_when(e->end, a, sizeof a); y += kit_fact(x, y, w, L("Quando", "When"), a, U_TEXT);
        bld_dur(e->secs, a, sizeof a); y += kit_fact(x, y, w, L("Levou", "It took"), a, U_TEXT);
        y += kit_fact(x, y, w, L("O que foi feito", "What was made"), e->host_only == 2 ? L("Só a DLC", "The DLC only") : e->host_only ? L("Só o host", "The host only") : L("O jogo", "The game"), U_TEXT);
        if (e->result == 0) { y += 14; y += text_wrap(x, y + font_shift[F_SMALL], F_SMALL, help, U_TEXT, w, lh(F_SMALL), 4) + 14; if (ui_detail) text_wrap(x, y + font_shift[F_TINY], F_TINY, e->err, U_FAINT, w, lh(F_TINY), 4); }
        if (e->result != 1) { hit_pad(x, foot - kit_bh(), w, kit_bh(), HP_A); kit_button(x, foot - kit_bh(), w, KB_MAIN, 0, "A", L("Tentar de novo", "Try again")); }
        return;
    }
    const char *tt = !run ? (nq ? L("Pronto para começar", "Ready to start") : L("Fila vazia", "Empty queue")) : qstopped || qpaused ? L("Fila pausada", "Queue paused") : L("Instalando", "Installing");
    const char *hp = run ? L("Dá para apagar a tela com Select: a instalação continua, e qualquer botão acende de novo.", "Select turns the screen off: the installation goes on, and any button turns it back on.")
                         : nq ? L("O console pode ficar de lado enquanto instala. Os shaders levam a maior parte do tempo.", "The console can be put down while it installs. The shaders take most of the time.") : "";
    y += kit_head(x, y, w, tt, hp, 4);
    long long need = 0; int tot = 0, all = 1;
    for (int i = 0; i < ndet; i++) if (det[i].sel) { need += det_work(&det[i]) ? 0 : det_bytes(&det[i]); if (i == inst_current()) { if (prog.eta_sec > 0) tot += prog.eta_sec; continue; } int e = build_estimate(&det[i], det_work(&det[i])); if (e > 0) tot += e; else all = 0; }
    struct statvfs fs; long long fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0;
    if (nq || run) {
        if (qactive) snprintf(t, sizeof t, L("%d de %d", "%d of %d"), qdone + 1, qdone + nq); else snprintf(t, sizeof t, "%d", nq);
        y += kit_fact(x, y, w, L("Jogos", "Games"), t, U_TEXT);
        if (tot > 0) { fmt_eta(tot, a, sizeof a); snprintf(t, sizeof t, "%s%s", a, all ? "" : L(" ou mais", " or more")); } else snprintf(t, sizeof t, "%s", L("15 a 40 min por jogo", "15 to 40 min a game"));
        y += kit_fact(x, y, w, run ? L("Falta", "Left") : L("Tempo", "Time"), t, U_TEXT);
        size_text(need, a, sizeof a); y += kit_fact(x, y, w, L("Tamanho dos arquivos", "Size of the files"), a, U_TEXT);
        size_text(fr, a, sizeof a); y += kit_fact(x, y, w, L("Espaço livre", "Free space"), a, fr > need * 2 ? U_TEXT : U_BAD);
    }
    inst_buttons(x, w, foot);
}
static void inst_panel_uninst(int x, int w, int y) {
    if (un_cur < 0 || un_cur >= ngames) { textt(x, y, F_SMALL, L("Nenhum jogo instalado.", "No game installed."), U_DIM, w); return; }
    const game_t *g = &games[un_cur]; char t[300], a[80]; int foot = kit_foot() - 26, cs = 150;
    draw_cover(g->tid, g->dir, g->name, x, y, cs, cs, 255);
    pretty_name(g->name, t, sizeof t); int th = wrap_count(F_BIG, t, w - cs - 26, 3) * lh(F_BIG); text_wrap(x + cs + 26, y + (cs - th) / 2 + font_shift[F_BIG], F_BIG, t, U_TEXT, w - cs - 26, lh(F_BIG), 3);
    y += cs + 24; fill(x, y, w, 1, U_LINE); y += 22;
    long long by = un_cur < MAXG ? un_bytes[un_cur] : -1; if (by >= 0) size_text(by, a, sizeof a); else snprintf(a, sizeof a, "…");
    y += kit_fact(x, y, w, L("Libera", "Frees"), a, U_TEXT);
    const playt_t *pt = play_time(g->dir); if (pt && pt->runs) fmt_dur(pt->total, a, sizeof a); else snprintf(a, sizeof a, "%s", L("Nunca jogado", "Never played")); y += kit_fact(x, y, w, L("Tempo jogado", "Time played"), a, U_TEXT);
    int nc = un_copies(g); snprintf(a, sizeof a, "%d", nc); y += kit_fact(x, y, w, L("Cópias do save", "Save copies"), a, U_TEXT);
    if (ui_detail) { char p[1400]; ell_mid(F_SMALL, g->dir, w * 6 / 10, p, sizeof p); y += kit_fact(x, y, w, L("Pasta", "Folder"), p, U_TEXT); }
    y += 16;
    text_wrap(x, y + font_shift[F_SMALL], F_SMALL, L("Apaga a pasta do jogo, com o save. Antes, o Peanuts pergunta se quer guardar uma cópia do save, que volta se você instalar o jogo de novo.",
                                                    "Deletes the game's folder, with its save. First Peanuts asks whether to keep a copy of the save, which comes back if you install the game again."), U_DIM, w, lh(F_SMALL), 6);
    hit_pad(x, foot - kit_bh(), w, kit_bh(), HP_A); kit_button(x, foot - kit_bh(), w, KB_BAD, 0, "A", L("Desinstalar", "Uninstall"));
}
static const char *other_dlc_text(int n) {   // the DLC of another edition of the game (nxb.c det_other_dlc)
    static char t[400];
    if (n == 1) snprintf(t, sizeof t, "%s", L("1 DLC na pasta é de outra edição deste jogo (outro código) e não entra nesta. Para usar, é preciso a DLC da mesma edição do jogo.",
                                              "1 DLC in the folder is another edition's of this game (another code) and does not go into this one. The DLC must be of the game's own edition."));
    else snprintf(t, sizeof t, L("%d DLCs na pasta são de outra edição deste jogo (outro código) e não entram nesta. Para usar, é preciso a DLC da mesma edição do jogo.",
                                 "%d DLC in the folder are another edition's of this game (another code) and do not go into this one. The DLC must be of the game's own edition."), n);
    return t;
}
static void inst_panel_game(int x, int w, int y) {   // the game under the focus: what it is, whether it can be installed, its options, and the queue's button
    const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL; int foot = kit_foot() - 26, bh = kit_bh(), go = inst_panel_ok(IP_GO);
    if (go) inst_buttons(x, w, foot);
    int room = go ? foot - bh - 24 : foot;
    if (!d) return;
    char t[600], v[120], sup[300]; SDL_Color sc; sup_text(d, sup, sizeof sup, &sc); pretty_name(d->name, t, sizeof t);
    // its cover, its name and whether it is supported
    int cs = 150, tx = x + cs + 26, tw = w - cs - 26, h1 = wrap_count(F_BIG, t, tw, 2) * lh(F_BIG), h2 = wrap_count(F_SMALL, sup, tw, 3) * lh(F_SMALL), hh = h1 + 6 + h2 > cs ? h1 + 6 + h2 : cs, ty = y + (hh - h1 - h2 - 6) / 2;
    draw_cover(d->tid, NULL, d->name, x, y, cs, cs, 255);
    text_wrap(tx, ty + font_shift[F_BIG], F_BIG, t, U_TEXT, tw, lh(F_BIG), 2); text_wrap(tx, ty + h1 + 6 + font_shift[F_SMALL], F_SMALL, sup, sc, tw, lh(F_SMALL), 3);
    y += hh + 24; fill(x, y, w, 1, U_LINE); y += 20;
    // Updates: which kind, in a few words
    const char *nt = NULL; char nd[400] = ""; SDL_Color nc = U_DIM, nb = U_CARD2;
    if (inst_filter == IF_UPD && d->done && upd_note(d, &nt, nd, sizeof nd, &nc, &nb)) {
        int lines = wrap_count(F_SMALL, nd, w - 60, 7), nh = 16 + lh(F_SMALL) + 4 + lines * lh(F_SMALL) + 16; if (kit_same(nc, U_DIM)) nc = U_TEXT;
        rrect(x, y, w, nh, 14, nb); fill(x, y + 16, 5, nh - 32, nc);
        textt(x + 28, y + 16, F_SMALL, nt, nc, w - 56); text_wrap(x + 28, y + 16 + lh(F_SMALL) + 4 + font_shift[F_SMALL], F_SMALL, nd, U_DIM, w - 60, lh(F_SMALL), 7);
        y += nh + 18;
    }
    int oh = lh(F_ROW) + 22, no = inst_panel_ok(IP_UPD) + inst_panel_ok(IP_FORCE), fh = lh(F_SMALL) + 8, lim = room - no * (oh + 8) - (no ? 14 : 0);
    // the facts: its size, the room left, the time; with more detail its versions and what the profile builds
    long long need = det_bytes(d); struct statvfs fs; long long fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0; int work = det_work(d), est = build_estimate(d, work); if (inst_filter == IF_UPD && d->dlc_new == 2 && work == 2) need = 0;
    if (need && y + fh <= lim) { size_text(need, v, sizeof v); y += kit_fact(x, y, w, L("Tamanho dos arquivos", "Size of the files"), v, U_TEXT); }
    if (y + fh <= lim) { size_text(fr, v, sizeof v); y += kit_fact(x, y, w, L("Espaço livre", "Free space"), v, fr > need * 2 ? U_TEXT : U_BAD); }
    if (y + fh <= lim) { if (est > 0) fmt_eta(est, v, sizeof v); else snprintf(v, sizeof v, "%s", work == 2 ? L("poucos minutos", "a few minutes") : L("15 a 40 min", "15 to 40 min")); y += kit_fact(x, y, w, L("Tempo", "Time"), v, U_TEXT); }
    if (ui_detail) {
        ver_text(d, d->base_ver, v, sizeof v); if (y + fh <= lim) y += kit_fact(x, y, w, "Base", v, U_TEXT);
        if (d->upd_ver >= 0) ver_text(d, d->upd_ver, v, sizeof v); else snprintf(v, sizeof v, "—"); if (y + fh <= lim) y += kit_fact(x, y, w, "Update", v, d->upd_ver >= 0 && !det_sup(d, 1) ? U_WARN : U_TEXT);
        snprintf(v, sizeof v, "%d", d->ndlc); if (y + fh <= lim) y += kit_fact(x, y, w, "DLC", v, U_TEXT);
        size_t o = 0; t[0] = 0; for (int k = 0; k < d->nbuild && o < sizeof t; k++) o += (size_t)snprintf(t + o, sizeof t - o, "%s%s", k ? ", " : "", d->bdisp[k]);
        if (d->nbuild && y + fh <= lim) y += kit_fact(x, y, w, L("Versões do perfil", "The profile's versions"), t, U_TEXT);
        if (gk_placed(d->tid) && gk_of(d->tid) && y + fh <= lim) y += kit_fact(x, y, w, L("Versão do kit", "The kit's version"), gk_of(d->tid)->ver, U_DIM);
        if (y + fh <= lim) y += kit_fact(x, y, w, "Title ID", d->tid, U_DIM);
    }
    if (gk_placed(d->tid)) { SDL_Color kc; const gkit_t *k = gk_of(d->tid); if (k && y + fh <= lim) { const char *kt = gk_tried(k, &kc); y += kit_fact(x, y, w, "Kit", kt, kc); } }
    else if (d->bringup && det_ok(d) && y + fh <= lim) y += text_wrap(x, y + font_shift[F_SMALL], F_SMALL, L("Perfil em testes: pode não jogar até o fim.", "Bring-up profile: it may not play through."), U_WARN, w, lh(F_SMALL), y + 2 * fh <= lim ? 2 : 1);
    if (d->nother && y + fh <= lim) { const char *ot = other_dlc_text(d->nother); int ml = (lim - y) / lh(F_SMALL), nl = wrap_count(F_SMALL, ot, w, ml < 5 ? ml : 5); y += 8; y += text_wrap(x, y + font_shift[F_SMALL], F_SMALL, ot, U_WARN, w, lh(F_SMALL), nl); }
    y += 12;
    for (int r = IP_UPD; r <= IP_FORCE; r++) {
        if (!inst_panel_ok(r)) continue;   // one that does not apply here is not drawn
        int val = r == IP_UPD ? d->use_upd : d->force;
        hit_fn(x, y, w, oh, tap_panel, r, HP_A);
        kit_row(x, w, y, oh, inst_focus == 1 && inst_panel == r, 24, r == IP_UPD ? L("Instalar com o update", "Install with the update") : L("Ignorar o aviso", "Ignore the warning"), U_TEXT, "", U_DIM, val ? KR_ON : KR_OFF);
        y += oh + 8;
    }
}
static void scr_install(void) {
    fill(0, 0, DW, DH, U_BG);
    kit_panel(104); header(1);
    static int rows[MAXG]; int un = inst_filter == IF_UNINST, qu = inst_filter == IF_QUEUE, n = 0;
    if (qu) { q_rows(); inst_fix(); } else { n = inst_rows(rows); if (inst_sel >= n) inst_sel = n - 1; if (inst_sel < 0) inst_sel = 0; }
    inst_cur = n && !un ? rows[inst_sel] : -1; un_cur = n && un ? rows[inst_sel] : -1;
    if (un) un_sizes_tick();
    int cnt[INST_NF], mark[INST_NF] = {0}; for (int f = 0; f < INST_NF; f++) { cnt[f] = 0; if (f == IF_UNINST) cnt[f] = un_rows(NULL); else if (f == IF_QUEUE) cnt[f] = queue_left(); else for (int i = 0; i < ndet; i++) if (inst_pass(&det[i], f)) cnt[f]++; }
    mark[IF_UPD] = cnt[IF_UPD]; mark[IF_QUEUE] = cnt[IF_QUEUE];
    int y = kit_strip(118, INST_NF, inst_filter, inst_icon, tap_filter, mark); char r[200] = "", a[40];
    struct statvfs fs; size_text(!statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0, a, sizeof a);
    if (!qu) snprintf(r, sizeof r, cnt[inst_filter] == 1 ? L("%d jogo  ·  %s livres", "%d game  ·  %s free") : L("%d jogos  ·  %s livres", "%d games  ·  %s free"), cnt[inst_filter], a);
    y = kit_title(y, inst_icon, inst_filter, inst_filter_name(inst_filter), r);
    int px = KPX + 40, pw = DW - KPX - 90, foot = kit_foot() - 20;
    if (qu) { inst_draw_queue(y); inst_panel_queue(px, pw, 130); }
    else {
        if (!n) {
            const char *s1 = un ? L("Nenhum jogo instalado.", "No game installed.") : !ndet ? L("Nenhum jogo encontrado na pasta dos jogos.", "No games found in the games folder.")
                           : inst_filter == IF_SUP && gk_looking() ? L("Procurando kits para os seus jogos…", "Looking for kits for your games…")
                           : inst_filter == IF_SUP ? L("Todos os jogos com suporte já estão instalados.", "Every supported game is installed.") : inst_filter == IF_UPD ? L("Todos os jogos estão em dia.", "Every game is up to date.") : L("Todos os seus jogos têm suporte.", "All your games are supported.");
            const char *s2 = !ndet && !un ? L("Os arquivos (.nsp, .xci, .nsz, .xcz) precisam ter o title ID entre colchetes no nome, como [0100000000010000]. A pasta é escolhida em Configurações.",
                                              "The files (.nsp, .xci, .nsz, .xcz) need the title ID in brackets in their name, like [0100000000010000]. The folder is chosen in Settings.") : "";
            int h1 = wrap_count(F_ROW, s1, KW - 72, 2) * lh(F_ROW), h = 30 + h1 + (s2[0] ? 10 + wrap_count(F_SMALL, s2, KW - 72, 5) * lh(F_SMALL) : 0) + 30;
            rrect(KX, y, KW, h, 18, U_CARD); text_wrap(KX + 36, y + 30 + font_shift[F_ROW], F_ROW, s1, U_TEXT, KW - 72, lh(F_ROW), 2); if (s2[0]) text_wrap(KX + 36, y + 40 + h1 + font_shift[F_SMALL], F_SMALL, s2, U_DIM, KW - 72, lh(F_SMALL), 5);
        }
        int rh = kit_rh(), vis = (foot - y + KG) / (rh + KG), top = kit_first(inst_sel, n, vis), cs = rh - 16;
        for (int k = top; k < n && k < top + vis; k++) {
            int ry = y + (k - top) * (rh + KG), st = k == inst_sel ? (inst_focus ? 2 : 1) : 0; char t[256], v[80]; SDL_Color c = U_DIM;
            hit_add(KX, ry, KW, rh, &inst_sel, k, tap_list, HP_A, 0);   // a tap: into the queue or out of it (Uninstall: asked first)
            if (un) {
                const game_t *g = &games[rows[k]]; long long by = rows[k] < MAXG ? un_bytes[rows[k]] : -1; if (by >= 0) size_text(by, v, sizeof v); else snprintf(v, sizeof v, "…");
                pretty_name(g->name, t, sizeof t); kit_row(KX, KW, ry, rh, st, 8 + cs + 18, t, U_TEXT, v, c, KR_VALUE); draw_cover(g->tid, g->dir, g->name, KX + 8, ry + 8, cs, cs, 255);
                continue;
            }
            const det_t *d = &det[rows[k]]; int bs = 40;
            const char *bd = badge_of(d, &c);
            if (d->done) { int u = inst_update(d); bd = u == 4 ? (d->dlc_new == 2 ? L("Preparar a DLC", "Prepare the DLC") : L("DLC nova", "New DLC")) : u == 1 ? L("Versão nova", "New version") : u == 2 ? L("Perfil novo", "New profile") : d->need_host ? L("Host (obrigatório)", "Host (required)") : L("Host (opcional)", "Host (optional)"); c = u == 1 || u == 4 ? U_ACC : u == 2 ? U_WARN : d->need_host ? U_BAD : U_DIM; }
            else if (det_ok(d) && !d->bringup) { size_text(det_bytes(d), v, sizeof v); bd = v; c = U_DIM; }   // nothing to say about it: its size
            if (bld.active && !strcmp(d->app, qapp)) { bd = qstopped ? L("Pausado", "Paused") : L("Instalando…", "Installing…"); c = U_ACC; }
            pretty_name(d->name, t, sizeof t); kit_card(KX, KW, ry, rh, st);
            int bx = KX + KW - 28 - bs, bw = text_w(F_SMALL, bd), nx = KX + 8 + cs + 18;
            rrect(bx, ry + (rh - bs) / 2, bs, bs, 10, d->sel ? U_OK : U_BG2); if (d->sel) check_mark_c(bx + 7, ry + (rh - bs) / 2 + 6, 26, U_BG);
            textt(nx, text_mid(ry, rh, F_ROW), F_ROW, t, U_TEXT, bx - 22 - bw - 24 - nx);
            textt(bx - 22 - bw, text_mid(ry, rh, F_SMALL), F_SMALL, bd, st == 1 && kit_same(c, U_DIM) ? U_TEXT : c, 0);
            draw_cover(d->tid, NULL, d->name, KX + 8, ry + 8, cs, cs, d->done && !d->sel ? 170 : 255);
        }
        kit_scroll(KX + KW + 14, y, vis * (rh + KG) - KG, top, vis, n);
        if (un) inst_panel_uninst(px, pw, 130); else inst_panel_game(px, pw, 130);
    }
    if (inst_focus) { const char *h[] = {"A", L("Escolher", "Choose"), "‹", L("Lista", "List"), "B", L("Início", "Home"), ""}; hints(h); return; }
    if (un) { const char *h[] = {"A", L("Desinstalar", "Uninstall"), "Y", L("Procurar de novo", "Rescan"), "B", L("Início", "Home"), ""}; hints(h); return; }
    if (qu) {
        const qrow_t *q = inst_sel < nqrows ? &qrows[inst_sel] : NULL; const char *a1 = !q || q->kind == 3 ? "" : q->kind == 0 ? L("Cancelar este jogo", "Cancel this game") : q->kind == 1 ? L("Tirar da fila", "Remove from the queue") : bh[q->i].result != 1 ? L("Tentar de novo", "Try again") : "";
        const char *h[8]; int k = 0; if (*a1) { h[k++] = "A"; h[k++] = a1; } if (inst_running() || queue_left()) { h[k++] = "›"; h[k++] = L("Botões da fila", "The queue's buttons"); } h[k++] = "B"; h[k++] = L("Início", "Home"); h[k] = ""; hints(h); return;
    }
    const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL; const char *h[10]; int k = 0;
    if (d) { h[k++] = "A"; h[k++] = d->sel ? L("Tirar da fila", "Remove from the queue") : L("Pôr na fila", "Add to the queue"); }
    if (n && (inst_filter == IF_SUP || inst_filter == IF_UPD)) { h[k++] = "X"; h[k++] = L("Todos", "All"); }
    h[k++] = "Y"; h[k++] = L("Procurar de novo", "Rescan"); h[k++] = "B"; h[k++] = L("Início", "Home"); h[k] = ""; hints(h);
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
    for (int i = 0; i < ndet; i++) if (i != cur && det_ready(&det[i]) && inst_pass(&det[i], inst_filter)) { any = 1; if (!det[i].sel) all = 0; }
    if (!any) { say_warn(L("Nenhum jogo suportado para pôr na fila", "No supported game to queue")); return; }
    for (int i = 0; i < ndet; i++) if (i != cur && det_ready(&det[i]) && inst_pass(&det[i], inst_filter)) queue_mark(i, !all);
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
    if (!d->prof) { say_err(L("Este jogo não tem perfil: não há como instalá-lo", "This game has no profile: it cannot be installed")); return; }
    if (!det_ready(d)) {
        if (d->upd_ver >= 0 && det_sup(d, !d->use_upd)) {
            say_err(d->use_upd ? L("O update não é suportado: desligue \"Instalar com o update\" (›)", "The update is not supported: turn \"Install with the update\" off (›)")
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
static void inst_set(int f) {   // a subject opened; the queue, when it only waits for its start: on that button
    inst_filter = (f + INST_NF) % INST_NF; inst_sel = 0; inst_focus = 0;
    if (inst_filter == IF_QUEUE && !inst_running() && queue_left()) { inst_focus = 1; inst_panel = IP_GO; }
    cache_clear();
}
static void inst_open_queue(void) { go(SCR_INSTALL); inst_set(IF_QUEUE); }
static void inst_begin(void) { inst_go(); if (bld.active || qactive) inst_set(IF_QUEUE); }
static void inst_retry(const bh_t *e) {   // a build that failed or was cancelled, again
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, e->app)) {
        int busy = bld.active || qactive;
        if (!busy) for (int k = 0; k < ndet; k++) det[k].sel = 0;
        if (queue_add(i)) { say_ok(busy ? L("De volta à fila", "Back in the queue") : L("A instalação recomeçou", "The installation started again")); inst_set(IF_QUEUE); }
        return;
    }
    say_err(L("O arquivo do jogo não está mais na pasta", "The game's file is no longer in the folder"));
}
static void inst_handle(void) {
    static int rows[MAXG]; int n = inst_filter == IF_QUEUE ? 0 : inst_rows(rows), run = inst_running();
    if (press_lt()) { inst_set(inst_filter - 1); return; }
    if (press_rt()) { inst_set(inst_filter + 1); return; }
    if (press_start() && !run && queue_left()) { inst_begin(); return; }
    if (press_b()) { if (inst_focus) { inst_focus = 0; return; } go(SCR_LIB); return; }
    if (press_y() && inst_filter != IF_QUEUE) { detect_games(); autohost_done = 0; char s[120]; snprintf(s, sizeof s, "%d %s", ndet, L("jogo(s) encontrado(s)", "game(s) found")); say(s); return; }
    if (inst_filter == IF_UNINST) {   // the installed games: A uninstalls (asked first)
        inst_focus = 0;
        if (edge_up() && inst_sel > 0) inst_sel--;
        if (edge_down() && inst_sel < n - 1) inst_sel++;
        if (press_a() && n) un_ask(rows[inst_sel]);
        return;
    }
    if (inst_focus == 0) {
        if (edge_right()) { for (int r = 0; r < IP_N; r++) if (inst_panel_ok(r)) { inst_focus = 1; inst_panel = r; break; } return; }
        if (inst_filter == IF_QUEUE) {
            q_rows(); inst_fix();
            if (edge_up()) { int i = inst_sel - 1; while (i >= 0 && qrows[i].kind == 3) i--; if (i >= 0) inst_sel = i; }
            if (edge_down()) { int i = inst_sel + 1; while (i < nqrows && qrows[i].kind == 3) i++; if (i < nqrows) inst_sel = i; }
            if (!press_a() || inst_sel >= nqrows) return;
            const qrow_t *q = &qrows[inst_sel];
            if (q->kind == 0) { if (q->i >= 0) inst_toggle(q->i); else ask(L("Cancelar esta instalação?", "Cancel this installation?"), queue_skip); }
            else if (q->kind == 1) inst_toggle(q->i);
            else if (q->kind == 2 && bh[q->i].result != 1) inst_retry(&bh[q->i]);
            return;
        }
        if (edge_up() && inst_sel > 0) inst_sel--;
        if (edge_down() && inst_sel < n - 1) inst_sel++;
        if (press_x() && ndet && (inst_filter == IF_SUP || inst_filter == IF_UPD)) queue_all_toggle();
        if (press_a() && n && inst_sel < n) inst_toggle(rows[inst_sel]);
        return;
    }
    if (edge_left()) { inst_focus = 0; return; }
    if (!inst_panel_ok(inst_panel)) { inst_panel = -1; for (int r = 0; r < IP_N; r++) if (inst_panel_ok(r)) { inst_panel = r; break; } if (inst_panel < 0) { inst_panel = 0; inst_focus = 0; return; } }
    if (edge_up()) for (int r = inst_panel - 1; r >= 0; r--) if (inst_panel_ok(r)) { inst_panel = r; break; }
    if (edge_down()) for (int r = inst_panel + 1; r < IP_N; r++) if (inst_panel_ok(r)) { inst_panel = r; break; }
    if (!press_a()) return;
    det_t *d = inst_cur >= 0 && inst_cur < ndet ? &det[inst_cur] : NULL;
    switch (inst_panel) {
        case IP_UPD: if (d && !(bld.active && !strcmp(d->app, qapp))) { d->use_upd = !d->use_upd; if (det_ok(d)) d->force = 0; } break;
        case IP_FORCE: if (d) { d->force = !d->force; if (!d->force && d->sel && !det_ok(d) && !(bld.active && !strcmp(d->app, qapp))) { queue_mark(inst_cur, 0); say_warn(L("Saiu da fila: não é suportado", "Left the queue: not supported")); } } break;
        case IP_GO: if (inst_filter != IF_QUEUE && run) inst_set(IF_QUEUE); else if (!run) inst_begin(); else inst_go(); break;
        case IP_SKIP: if (bld.active) { char nm[256], q[500]; qapp_name(nm, sizeof nm);
                          if (queue_left() > 1) snprintf(q, sizeof q, "%s %s? %s", L("Pular", "Skip"), nm, L("A instalação dele é cancelada e a fila continua com o próximo jogo.", "Its install is cancelled and the queue goes on with the next game."));
                          else snprintf(q, sizeof q, "%s %s?", L("Cancelar a instalação de", "Cancel installing"), nm);
                          ask(q, queue_skip); } break;
        case IP_STOP: ask(L("Finalizar a fila? A instalação em andamento é cancelada e a fila esvaziada.", "Finish the queue? The install running now is cancelled and the queue emptied."), inst_stop_yes); break;
    }
}

// ------------------------------------------------------------------ per-game files: settings.ini (the host) and game.env (the options)
typedef struct { char k[64], v[4096]; } kv_t;   // v: a list of mod folders is the longest (the in-game menu's kv_t too)
// a value with an apostrophe is written as '...'\''...' (the shell's way inside single quotes) and read back here; the in-game menu does the same
static void kv_unquote(char *v) { for (char *r = v, *w = v; ; ) { if (!strncmp(r, "'\\''", 4)) { *w++ = '\''; r += 4; continue; } if (!(*w++ = *r++)) break; } }
static int kv_load(const char *path, kv_t *kv, int max) {
    FILE *f = fopen(path, "r"); if (!f) return 0;
    static char line[4400]; int n = 0;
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
    int bad = ferror(f); if (fclose(f) || bad || rename(tmp, path)) { unlink(tmp); fprintf(stderr, "nxb: could not write %s\n", path); }   // a full disk: the file as it was
}

// The game page's options. "" = the default (unset). The host's own (settings.ini) first, then the Android app's per-game Game settings
// (peanuts-docs/reference/advanced_settings.tsv, tiers friendly and advanced) as environment switches, then the Linux ones
#include "profile_own.h"
typedef struct { const char *key, *pt, *en, *choices, *help_pt, *help_en; int ini; const char *prof; } opt_t;   // prof: a row of "This game" (gs_build): the value that means the same as the profile's, which is the "" choice
// choices: "label_pt|label_en=value;..." ("" value = the default)
// The names and the subjects are the in-game menu's too (engine/host/plat/menu_linux.c: TAB_DISPLAY_BASE ...): the same option has one name in both.
// The window's size, fullscreen and mute are not here: the host always opens fullscreen and takes volume 0 for mute
#define AUTO3 "Automático|Auto=;Não|Off=0;Sim|On=1"
#define APP3 "Do app|The app's=;Não|Off=0;Sim|On=1"   // unset: the app's setting for every game
#define ICON_CHOICES "Nintendo|Nintendo=nintendo;Nintendo, letras do Xbox|Nintendo, Xbox letters=letters;Xbox|Xbox=xbox;PlayStation|PlayStation=ps"   // DM_BUTTON_ICONS and DM_XBOX_LABELS as one choice
static const opt_t OPTS[] = {
    // Picture
    {"DM_OPMODE", "Resolução", "Resolution", "Automática|Auto=;720p|720p=0;1080p|1080p=1", "720p é o modo portátil do jogo; 1080p, o da TV.", "720p is the game's handheld mode; 1080p, its TV mode.", 0},
    {"@up", "Ampliação", "Upscaling", "Suave|Smooth=;Pixel|Pixel=DM_VK_PRESENT_NEAREST;FSR|FSR=DM_VK_FSR;SGSR|SGSR=DM_VK_PRESENT_SGSR",
     "Como a imagem cresce até a tela. FSR e SGSR refazem as bordas.", "How the picture grows to the screen. FSR and SGSR rebuild the edges.", 0},
    {"DM_VK_FSR_SHARP", "Nitidez", "Sharpness", "Automática|Auto=;Forte|Strong=0;Média|Medium=0.5;Leve|Light=1;Mínima|Minimal=2", "O quanto o FSR realça as bordas.", "How much FSR sharpens the edges.", 0},
    {"DM_VK_CRT", "Filtro de tela", "Screen filter", "Desligado|Off=;Linhas|Scanlines=1;TV antiga|Old TV=2;TV antiga curva|Curved old TV=3;Pontos|Dots=4;LCD|LCD=5",
     "Imita uma TV antiga ou a tela de um portátil. Fica no lugar da ampliação.", "Looks like an old TV or a handheld's screen. It takes Upscaling's place.", 0},
    {"DM_RES_SCALE", "Qualidade", "Quality", "100%|100%=;75%|75%=0.75;50%|50%=0.5", "Menos qualidade dá mais velocidade.", "Less quality gives more speed.", 0},
    {"DM_VK_STRETCH", "Bordas", "Borders", "Manter|Keep=;Esticar|Stretch=1", "Manter a proporção do jogo ou esticar até encher a tela.", "Keep the game's shape, or stretch it to fill the screen.", 0},
    {"DM_VK_PICTURE_SIZE", "Tamanho da imagem", "Picture size", "100%|100%=;90%|90%=90;80%|80%=80;70%|70%=70;60%|60%=60;50%|50%=50",
     "Uma imagem menor, no centro, com bordas pretas.", "A smaller picture, centred, with black borders.", 0},
    {"DM_VK_VEGETATION", "Vegetação completa", "Full vegetation", AUTO3, "Sem ela o jogo fica mais rápido.", "Without it the game runs faster.", 0},
    // Performance
    {"DM_FPS_TARGET", "Limite de FPS", "Frame rate cap", "Automático|Auto=;Do jogo|Game's own=0;30 fps|30 fps=30;60 fps|60 fps=60",
     "Automático usa o que é melhor para este jogo.", "Auto uses what is best for this game.", 0},
    {"hud", "FPS na tela", "FPS counter", "Desligado|Off=0;Mínimo|Minimal=1;Compacto|Compact=2;Detalhado|Detailed=3", "Mostra os quadros por segundo num canto da tela.", "Shows the frames per second in a corner of the screen.", 1},
    {"DM_VK_PSO_ASYNC", "Shaders em 2º plano", "Background shaders", "Automático|Auto=;Não|Off=0;1|1=1;2|2=2;4|4=4",
     "Menos travadas, mas algo pode aparecer com atraso.", "Fewer hitches, but some things may show up late.", 0},
    {"DM_VK_TEX_SOFT", "Texturas leves", "Light textures", AUTO3, "Usa menos memória, com menos detalhe.", "Uses less memory, with less detail.", 0},
    {"DM_VK_TEX_SOFT_LEVELS", "Redução das texturas", "Texture reduction", "Automática|Auto=;1|1=1;2|2=2;3|3=3", "Quanto maior, menos memória e menos detalhe.", "Higher uses less memory, with less detail.", 0},
    // Controls
    {"DM_PAD_MAP", "Mapear botões", "Button mapping",
     "Do app|The app's=;Xbox|Xbox=BUTTON_A=A,BUTTON_B=B,BUTTON_X=X,BUTTON_Y=Y;Nintendo|Nintendo=BUTTON_A=B",
     "Para escolher botão por botão, abra o menu dentro do jogo.", "To choose button by button, open the menu inside the game.", 0},
    {"@@icons", "Ícones dos botões", "Button icons", "Do app|The app's=;" ICON_CHOICES, "O desenho e as letras dos botões dentro do jogo.", "How the game draws its buttons, and their letters.", 0},
    {"DM_BUTTON_ICONS_COLOR", "Cor dos ícones", "Icon colour", "Branco|White=;Colorido|Colour=1", "Em alguns jogos os ícones continuam brancos.", "In some games the icons stay white.", 0},
    {"DM_RUMBLE", "Vibração", "Rumble", APP3, "A vibração do controle neste jogo.", "The controller's rumble in this game.", 0},
    {"DM_RUMBLE_GAIN", "Força da vibração", "Rumble strength", "Do app|The app's=;25%|25%=0.25;50%|50%=0.50;75%|75%=0.75;100%|100%=1.00;150%|150%=1.50;200%|200%=2.00",
     "O quanto o controle vibra neste jogo.", "How strong the rumble is in this game.", 0},
    {"DM_MOTION", "Giroscópio", "Gyro", APP3, "O movimento do controle, quando ele tem.", "The controller's motion, when it has it.", 0},
    {"DM_MOTION_INVERT", "Inverter giroscópio", "Invert gyro", "Do app|The app's=;Não|Off=none;Horizontal|Horizontal=h;Vertical|Vertical=v;Os dois|Both=hv", "Troca o sentido do movimento.", "Turns the motion the other way.", 0},
    {"DM_MOTION_SENS", "Sensibilidade do giroscópio", "Gyro sensitivity", "Do app|The app's=;50%|50%=0.50;75%|75%=0.75;100%|100%=1.00;125%|125%=1.25;150%|150%=1.50;200%|200%=2.00;300%|300%=3.00",
     "Quanto a mira anda quando você gira o controle.", "How far the aim goes when you turn the controller.", 0},
    // Game
    {"DM_LANG", "Idioma do jogo", "Game language", "Igual ao do Peanuts|Same as Peanuts=;Português (BR)|Portuguese (BR)=pt-BR;Português|Portuguese=pt;English (US)|English (US)=en-US;English (UK)|English (UK)=en-GB;Español (LA)|Spanish (LA)=es-419;Español|Spanish=es;Français|French=fr;Français (CA)|French (CA)=fr-CA;Deutsch|German=de;Italiano|Italian=it;Nederlands|Dutch=nl;Russo|Russian=ru;Japonês|Japanese=ja;Coreano|Korean=ko;Chinês simplificado|Chinese (Simplified)=zh-Hans;Chinês tradicional|Chinese (Traditional)=zh-Hant;Polski|Polish=pl;Tailandês|Thai=th",
     "Se o jogo não tiver este idioma, vale a próxima opção.", "When the game lacks this language, the next option counts.", 0},
    {"DM_LANG_FALLBACK", "Se o jogo não tiver", "If the game lacks it", "English (US)|English (US)=;English (UK)|English (UK)=en-GB;Português (BR)|Portuguese (BR)=pt-BR;Português|Portuguese=pt;Español (LA)|Spanish (LA)=es-419;Español|Spanish=es;Français|French=fr;Français (CA)|French (CA)=fr-CA;Deutsch|German=de;Italiano|Italian=it;Nederlands|Dutch=nl;Russo|Russian=ru;Japonês|Japanese=ja;Coreano|Korean=ko;Chinês simplificado|Chinese (Simplified)=zh-Hans;Chinês tradicional|Chinese (Traditional)=zh-Hant;Polski|Polish=pl;Tailandês|Thai=th",
     "O idioma quando o jogo não tem o escolhido.", "The language when the game does not have the one chosen.", 0},
    {"DM_TIME_OFFSET", "Data e hora", "Date and time", "A do console|The console's=;Escolher…|Choose…=@", "O dia e a hora que o jogo vê. O relógio do console não muda.", "The day and time the game sees. The console's clock does not change.", 0},
    {"volume", "Volume", "Volume", "0%|0%=0;10%|10%=10;20%|20%=20;30%|30%=30;40%|40%=40;50%|50%=50;60%|60%=60;70%|70%=70;80%|80%=80;90%|90%=90;100%|100%=100", "O volume do jogo. Em 0% fica mudo.", "The game's volume. At 0% it is muted.", 1},
    {"menu_size", "Tamanho do menu", "Menu size", "80%|80%=80;90%|90%=90;100%|100%=100;110%|110%=110;120%|120%=120;130%|130%=130", "O tamanho do menu que abre dentro do jogo.", "The size of the menu that opens inside the game.", 1},
    // Advanced
    {"VKDRIVER", "Driver de vídeo", "Video driver", "", "O driver da GPU, só neste jogo.", "The GPU driver, for this game only.", 0},
    {"DISABLE_GAMESCOPE_WSI", "Camada da Steam", "Steam layer", "Automática|Auto=;Desligada|Off=1", "Desligue se a imagem travar ou piscar pela Steam.", "Turn it off if the picture freezes or flickers from Steam.", 0},
    {"DM_VK_IMG_LIMIT_MB", "Memória para texturas", "Texture memory", "Automática|Auto=;1 GB|1 GB=1024;2 GB|2 GB=2048;3 GB|3 GB=3072;4 GB|4 GB=4096", "O máximo que as texturas podem ocupar.", "The most the textures may take.", 0},
    {"DM_MEM_FILEBACK", "Economia de RAM", "RAM saver", AUTO3, "Guarda os shaders em disco. Para jogos que fecham por falta de memória.", "Keeps the shaders on disk. For games that close when memory runs out.", 0},
    {"DM_VK_IMG_PSI", "Proteção de memória", "Memory guard", AUTO3, "Solta texturas quando a memória aperta.", "Lets textures go when memory runs short.", 0},
    {"DM_VK_INSTANCE", "Desenhos agrupados", "Grouped draws", AUTO3, "Junta desenhos repetidos para aliviar o processador.", "Joins repeated draws to ease the processor.", 0},
    {"DM_VK_CLASSIC_RP", "Render clássico", "Classic render", AUTO3, "Outro caminho de desenho, para testar.", "Another drawing path, to try.", 0},
    {"DM_VK_MESH_PREPASS_SKIP", "Correção de malhas", "Mesh fix", AUTO3, "Para objetos que somem em alguns drivers.", "For objects that vanish on some drivers.", 0},
    {"DM_NVN_GPU_TS", "Medição da GPU", "GPU timing", "Automática|Auto=;Por segmento|Per segment=segment;Por envio|Per submission=submission", "Como o jogo mede o tempo da GPU.", "How the game measures GPU time.", 0},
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
#define ENV_HEAD "# Peanuts Native: this game's options (the builder's game page and the in-game menu write them; run.sh exports them)\n"
static char gs_pack[780];   // the open game's pack (its profile says which frame rates it takes)
static char gp_ini[1300], gp_env[1300];
// The page's rows: OPTS, then this game's own options from its profile (<pack>/game.tsv, the rows the in-game menu's Game tab and the Android app
// show): option rows (a switch each), option_group rows (one choice among their members: key "@<group>"), the aspect ratio (aspect_plan rows);
// the vegetation only for a profile with mesh_vegetation_cut rows, and the frame rate cap with the profile's fps_modes
#define NDYN 56
static opt_t gs_dyn[NDYN]; static char gs_str[NDYN][4][360]; static int gs_ndyn;
static const opt_t *gs_rows[sizeof OPTS / sizeof *OPTS + NDYN + 1]; static int gs_n;   // the rows of the tab shown
static const opt_t *gs_all[sizeof OPTS / sizeof *OPTS + NDYN]; static int gs_nall;   // every row of this game
// The page's subjects (LT / RT): This game (what its profile sets up: its own options, the frame rate, the picture's shape; only in a game whose profile has any),
// Picture, Performance, Controls, Game (its language and volume), Advanced
enum { GC_OWN, GC_DISPLAY, GC_PERF, GC_CONTROLS, GC_GAME, GC_ADV, GC_N };
static int gs_cat = GC_DISPLAY;
static const char *gc_name(int c) {
    static const char *pt[GC_N] = {"Deste jogo", "Imagem", "Desempenho", "Controles", "Jogo", "Avançado"}, *en[GC_N] = {"This game", "Picture", "Performance", "Controls", "Game", "Advanced"};
    return ui_lang ? en[c] : pt[c];
}
static int gc_of(const opt_t *o) {
    static const char *const perf[] = {"DM_FPS_TARGET", "hud", "DM_VK_PSO_ASYNC", "DM_VK_TEX_SOFT", "DM_VK_TEX_SOFT_LEVELS", NULL};
    static const char *const disp[] = {"DM_OPMODE", "@up", "DM_VK_FSR_SHARP", "DM_VK_CRT", "DM_RES_SCALE", "DM_VK_STRETCH", "DM_VK_PICTURE_SIZE", "DM_VK_PICTURE_ASPECT", "DM_VK_VEGETATION", NULL};
    static const char *const ctl[] = {"DM_PAD_MAP", "@@icons", "DM_BUTTON_ICONS_COLOR", "DM_RUMBLE", "DM_RUMBLE_GAIN", "DM_MOTION", "DM_MOTION_INVERT", "DM_MOTION_SENS", NULL};
    static const char *const adv[] = {"VKDRIVER", "DISABLE_GAMESCOPE_WSI", "DM_VK_IMG_LIMIT_MB", "DM_MEM_FILEBACK", "DM_VK_IMG_PSI", "DM_VK_INSTANCE", "DM_VK_CLASSIC_RP", "DM_VK_MESH_PREPASS_SKIP", "DM_NVN_GPU_TS", NULL};
    if (o->prof) return GC_OWN;
    for (int i = 0; perf[i]; i++) if (!strcmp(o->key, perf[i])) return GC_PERF;
    for (int i = 0; disp[i]; i++) if (!strcmp(o->key, disp[i])) return GC_DISPLAY;
    for (int i = 0; ctl[i]; i++) if (!strcmp(o->key, ctl[i])) return GC_CONTROLS;
    for (int i = 0; adv[i]; i++) if (!strcmp(o->key, adv[i])) return GC_ADV;
    return GC_GAME;   // the language, the volume, the menu's size
}
static const char *opt_value(const opt_t *o);
static const char *gs_env(const char *k);
static int gs_shown(const opt_t *o) {   // an option that means nothing with the others as they are is not listed
    const char *v;
    if (!strcmp(o->key, "DM_VK_FSR_SHARP")) return (v = gs_env("DM_VK_FSR")) && !strcmp(v, "1");
    if (!strcmp(o->key, "DM_VK_TEX_SOFT_LEVELS")) return (v = gs_env("DM_VK_TEX_SOFT")) && !strcmp(v, "1");
    if (!strcmp(o->key, "DM_BUTTON_ICONS_COLOR")) return (v = gs_env("DM_BUTTON_ICONS")) ? *v != 0 : ctl_icons[0] && !gs_env("DM_XBOX_LABELS");
    if (!strcmp(o->key, "DM_RUMBLE_GAIN")) return !((v = gs_env("DM_RUMBLE")) && !strcmp(v, "0"));
    if (!strcmp(o->key, "DM_MOTION_INVERT") || !strcmp(o->key, "DM_MOTION_SENS")) return !((v = gs_env("DM_MOTION")) && !strcmp(v, "0"));
    return 1;
}
static int gs_has(int c) { if (c != GC_OWN) return 1; for (int i = 0; i < gs_nall; i++) if (gs_all[i]->prof) return 1; return 0; }   // a subject this game has
static const opt_t OWN_ALL = {"@@profile", "Usar tudo do perfil", "Use the profile for all", "", "Deixa todas as opções desta tela como o perfil do jogo recomenda.", "Sets every option on this screen the way the game's profile recommends.", 0, ""};   // the last row of This game
static void gs_filter(void) {   // the open subject's rows, in page order
    gs_n = 0;
    if (!gs_has(gs_cat)) gs_cat = GC_DISPLAY;
    for (int i = 0; i < gs_nall; i++) if (gc_of(gs_all[i]) == gs_cat && gs_shown(gs_all[i])) gs_rows[gs_n++] = gs_all[i];
    if (gs_cat == GC_OWN) gs_rows[gs_n++] = &OWN_ALL;
}
static struct { char name[64], members[600]; } gs_grp[9]; static int gs_ngrp;   // the profile's, then "up", the upscaler's
static const opt_t *gs_add(const char *key, const char *label, const char *choices, const char *help) {
    if (gs_ndyn >= NDYN) return NULL;
    int k = gs_ndyn++;
    snprintf(gs_str[k][0], sizeof gs_str[0][0], "%s", key); snprintf(gs_str[k][1], sizeof gs_str[0][1], "%s", label);
    snprintf(gs_str[k][2], sizeof gs_str[0][2], "%s", choices); snprintf(gs_str[k][3], sizeof gs_str[0][3], "%s", help);
    gs_dyn[k] = (opt_t){gs_str[k][0], gs_str[k][1], gs_str[k][1], gs_str[k][2], gs_str[k][3], gs_str[k][3], 0, NULL};
    return &gs_dyn[k];
}
static char gs_estr[NDYN][2][360], gs_same[NDYN][16];   // the English name and help of a row of This game, and its prof
static void gs_own(const char *key, const char *pt, const char *en, const char *choices, const char *hpt, const char *hen, const char *same) {   // a row of This game
    const opt_t *d = gs_add(key, pt, choices, hpt); if (!d) return;
    int k = (int)(d - gs_dyn);
    snprintf(gs_estr[k][0], sizeof gs_estr[0][0], "%s", en); snprintf(gs_estr[k][1], sizeof gs_estr[0][1], "%s", hen); snprintf(gs_same[k], sizeof gs_same[0], "%s", same);
    gs_dyn[k].en = gs_estr[k][0]; gs_dyn[k].help_en = gs_estr[k][1]; gs_dyn[k].prof = gs_same[k];
    gs_all[gs_nall++] = d;
}
#define ASPECTS "Original|Original=;16:10|16:10=16:10;21:9|21:9=21:9;4:3|4:3=4:3"
#define ASPECT_PT "Desenha o jogo em outro formato. Numa tela 16:9, os outros ficam com bordas."
#define ASPECT_EN "Draws the game in another shape. On a 16:9 screen the others get borders."
static void gs_build(const game_t *g) {
    gs_ndyn = 0; gs_nall = 0; gs_ngrp = 0;
    char path[1400]; snprintf(path, sizeof path, "%s/game.tsv", g->pack);
    FILE *f = g->pack[0] ? fopen(path, "r") : NULL;
    static struct { char env[96], label[200], desc[360], group[64]; } op[32]; int nop = 0;
    static struct { char name[64], label[200], desc[360]; } gr[8]; int ngr = 0;
    int aspect = 0, veg = 0; char line[2048]; own_t own; memset(&own, 0, sizeof own);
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
        else own_row(&own, c, k);
    }
    if (f) fclose(f);
    for (int i = 0; i < NOPTS; i++) {
        const opt_t *o = &OPTS[i];
        if (!strcmp(o->key, "DM_VK_VEGETATION") && !veg) continue;   // only a game whose profile cuts vegetation
        if (!strcmp(o->key, "DM_FPS_TARGET") && own.modes[0]) {   // the game's own frame rate modes
            char ch[360]; size_t n = (size_t)snprintf(ch, sizeof ch, "Automático|Auto=;Do jogo|Game's own=0");
            int v[8], nv = 0; char m[64]; snprintf(m, sizeof m, "%s", own.modes);
            for (char *sv = NULL, *t = strtok_r(m, ",", &sv); t && nv < 8; t = strtok_r(NULL, ",", &sv)) v[nv++] = atoi(t);
            for (int j = nv - 1; j >= 0; j--) if (v[j] > 0) n += (size_t)snprintf(ch + n, n < sizeof ch ? sizeof ch - n : 0, ";%d fps|%d fps=%d", v[j], v[j], v[j]);
            const opt_t *d = gs_add(o->key, o->pt, ch, o->help_pt);
            if (d) { gs_dyn[d - gs_dyn].en = o->en; gs_dyn[d - gs_dyn].help_en = o->help_en; gs_all[gs_nall++] = d; }
            continue;
        }
        gs_all[gs_nall++] = o;
    }
    if (aspect) {
        const opt_t *d = gs_add("DM_VK_PICTURE_ASPECT", "Formato da imagem", ASPECTS, ASPECT_PT);
        if (d) { gs_dyn[d - gs_dyn].en = "Picture shape"; gs_dyn[d - gs_dyn].help_en = ASPECT_EN; gs_all[gs_nall++] = d; }
    }
    // This game: its own options (only here), then what the profile chooses of the other subjects' (there too, with the same value)
    for (int i = 0; i < ngr && gs_ngrp < 8; i++) {   // a group: one choice among its members
        char ch[360] = "Nenhum|None=", key[80]; size_t n = strlen(ch), mo = 0;
        snprintf(gs_grp[gs_ngrp].name, sizeof gs_grp[0].name, "%s", gr[i].name); gs_grp[gs_ngrp].members[0] = 0;
        for (int j = 0; j < nop; j++) if (!strcmp(op[j].group, gr[i].name)) {
            n += (size_t)snprintf(ch + n, n < sizeof ch ? sizeof ch - n : 0, ";%s|%s=%s", own_pt(op[j].label), op[j].label, op[j].env);
            mo += (size_t)snprintf(gs_grp[gs_ngrp].members + mo, mo < sizeof gs_grp[0].members ? sizeof gs_grp[0].members - mo : 0, "%s%s", mo ? "," : "", op[j].env);
        }
        gs_ngrp++;
        snprintf(key, sizeof key, "@%s", gr[i].name);
        gs_own(key, own_pt(gr[i].label), gr[i].label, ch, own_pt_help(gr[i].label, gr[i].desc), gr[i].desc, "");
    }
    for (int j = 0; j < nop; j++) if (!op[j].group[0]) gs_own(op[j].env, own_pt(op[j].label), op[j].label, "Não|Off=;Sim|On=1", own_pt_help(op[j].label, op[j].desc), op[j].desc, "0");
    char fc[200], same[16];
    if (own_fps_choices(&own, fc, sizeof fc, same, sizeof same)) gs_own("DM_FPS_TARGET", "Limite de FPS", "Frame rate cap", fc, "Mais quadros deixam o jogo mais liso e gastam mais bateria.", "More frames make the game smoother and use more battery.", same);
    if (own.handheld) gs_own("DM_OPMODE", "Resolução", "Resolution", "720p|720p=;1080p|1080p=1", "720p é o modo portátil do jogo; 1080p, o da TV.", "720p is the game's handheld mode; 1080p, its TV mode.", "0");
    if (aspect) gs_own("DM_VK_PICTURE_ASPECT", "Formato da imagem", "Picture shape", ASPECTS, ASPECT_PT, ASPECT_EN, "");
    if (veg) gs_own("DM_VK_VEGETATION", "Vegetação completa", "Full vegetation", "Não|Off=0;Sim|On=", "Sem ela o jogo fica mais rápido.", "Without it the game runs faster.", "1");
    snprintf(gs_grp[gs_ngrp].name, sizeof gs_grp[0].name, "up"); snprintf(gs_grp[gs_ngrp].members, sizeof gs_grp[0].members, "DM_VK_PRESENT_NEAREST,DM_VK_FSR,DM_VK_PRESENT_SGSR"); gs_ngrp++;
    gs_filter();
}
static void gs_load(const game_t *g) {
    ensure_game_settings((game_t *)g);
    gs_build(g); snprintf(gs_pack, sizeof gs_pack, "%s", g->pack);
    snprintf(gp_ini, sizeof gp_ini, "%s/settings.ini", g->save);
    snprintf(gp_env, sizeof gp_env, "%s/game.env", g->dir);
    n_ini = kv_load(gp_ini, g_ini, 40); n_env = kv_load(gp_env, g_env, 60);
    gs_filter();
}
static const char *gs_env(const char *k) { return kv_get(g_env, n_env, k); }
static int def_of(const opt_t *o) { for (int k = 0; k < NDEF; k++) if (!strcmp(o->key, DEF_KEY[k])) return k; return -1; }   // its place in Settings › Games, -1: it has none there
static const char *def_for(const char *pack, int k);
static const char *opt_value(const opt_t *o) {
    if (o->ini) { const char *v = kv_get(g_ini, n_ini, o->key); int k = def_of(o); return v ? v : k >= 0 ? DEF_FACT[k] : NULL; }
    if (!strcmp(o->key, "@@icons")) {   // an empty DM_BUTTON_ICONS is a choice too: Nintendo's, whatever the app's is
        const char *bi = kv_get(g_env, n_env, "DM_BUTTON_ICONS"), *xl = kv_get(g_env, n_env, "DM_XBOX_LABELS");
        return bi && *bi ? bi : !bi && !xl ? NULL : xl && atoi(xl) > 0 ? "letters" : "nintendo";
    }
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
static void clk_open(void); static void clk_label(const char *off, char *o, size_t n);   // extras.c: the window that picks the game's date and time
static void opt_set(const opt_t *o, const char *v) {
    if (v && !strcmp(v, "@") && !strcmp(o->key, "DM_TIME_OFFSET")) { clk_open(); return; }
    if (o->ini) { n_ini = kv_set(g_ini, n_ini, 40, o->key, v); kv_save(gp_ini, g_ini, n_ini, 0, NULL); return; }
    const char *val = v && v[0] ? v : NULL;
    if (o->prof && !val) { int k = def_of(o); if (k >= 0 && o->prof[0] && !strcmp(def_for(gs_pack, k), o->prof)) val = o->prof; }   // the games' default says the same: the game goes on following it
    if (!strcmp(o->key, "@@icons")) {
        int own = val && (!strcmp(val, "xbox") || !strcmp(val, "ps"));
        n_env = kv_set(g_env, n_env, 60, "DM_BUTTON_ICONS", !val ? NULL : own ? val : ""); n_env = kv_set(g_env, n_env, 60, "DM_XBOX_LABELS", !val || own ? NULL : !strcmp(val, "letters") ? "1" : "0");
    }
    else if (o->key[0] == '@') {   // a group: its members off, the one chosen on
        for (int g = 0; g < gs_ngrp; g++) if (!strcmp(gs_grp[g].name, o->key + 1)) {
            char tmp[600]; snprintf(tmp, sizeof tmp, "%s", gs_grp[g].members);
            for (char *sv = NULL, *t = strtok_r(tmp, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) n_env = kv_set(g_env, n_env, 60, t, NULL);
        }
        if (val) n_env = kv_set(g_env, n_env, 60, val, "1");
    }
    else if (!strcmp(o->key, "VKDRIVER")) { n_env = kv_set(g_env, n_env, 60, "VK_DRIVER_FILES", val); n_env = kv_set(g_env, n_env, 60, "VK_ICD_FILENAMES", val); }
    else n_env = kv_set(g_env, n_env, 60, o->key, val);
    kv_save(gp_env, g_env, n_env, 1, ENV_HEAD);
}
static int opt_index(const opt_t *o) {   // the current choice
    const char *cur = opt_value(o); char lb[200], v[600];
    if (!strcmp(o->key, "DM_TIME_OFFSET")) return cur != NULL;
    if (o->prof && cur && !strcmp(cur, o->prof)) cur = NULL;   // the profile's value, written out
    for (int i = 0; opt_choice(o, i, lb, sizeof lb, v, sizeof v) == 0; i++) if ((!cur && !v[0]) || (cur && !strcmp(cur, v))) return i;
    return cur && (o->prof || strcmp(cur, "0")) ? -1 : 0;
}

#include "defaults.c"

// ------------------------------------------------------------------ jobs: copy / move a game folder, back up / restore saves
static struct { pid_t pid; int kind; char src[1100], dst[1200], label[200]; long long total; uint32_t t0; } job;   // kind 1 copy, 2 move, 3 backup, 4 restore (src: the game), 5 a mods step (src: the game, dst: its log)
static const char *job_log(void) { static char p[1200]; snprintf(p, sizeof p, "%s/job.log", g_app); return p; }   // what the copy / the restore said (why it failed)
// a task that moves, copies or restores this game now (NULL: any game): it is not played, installed over nor removed meanwhile
static int job_on(const char *dir) { return job.pid > 0 && (job.kind == 1 || job.kind == 2 || job.kind == 4) && (!dir || !strcmp(job.src, dir)); }
static void mods_refresh(const char *dir);   // the Mods screen's env lines again after a mods step (below)
static int job_start(int kind, const char *label, const char *src, const char *dst, char *const argv[]) {
    if (job.pid > 0) { say_warn(L("Espere a tarefa atual terminar", "Wait for the current task to finish")); return 0; }
    memset(&job, 0, sizeof job); job.kind = kind;
    snprintf(job.label, sizeof job.label, "%s", label); snprintf(job.src, sizeof job.src, "%s", src); snprintf(job.dst, sizeof job.dst, "%s", dst);
    job.total = kind <= 2 ? dir_bytes(src, 0) : 0; job.t0 = sdl.GetTicks();
    pid_t p = fork();
    if (p == 0) {
        int nul = kind == 5 ? open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644) : open(job_log(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
        if (kind == 5) { build_low_priority(); build_env(); setenv("PEANUTS_ROOT", g_app, 1); }   // as an install: low priority, the tools' environment
        execvp(argv[0], argv); _exit(127);
    }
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
    if (!ok && job.kind == 3) unlink(job.dst);   // half a copy of a save is not listed as one
    if (ok) say(s); else if (job.kind == 5) { char e[1500]; snprintf(e, sizeof e, "%s (%s)", s, job.dst); say_err(e); }
    else {
        char e[700], ln[300] = "", why[300] = ""; FILE *f = fopen(job_log(), "r"); if (f) { while (fgets(ln, sizeof ln, f)) if (ln[0] != '\n') { ln[strcspn(ln, "\r\n")] = 0; snprintf(why, sizeof why, "%s", ln); } fclose(f); }
        if (job.kind == 4) snprintf(e, sizeof e, "%s", L("Não deu certo: o save de agora continua no lugar", "It did not work: the save of now stays in place"));
        else if (strstr(why, "No space left")) snprintf(e, sizeof e, "%s: %s", job.label, L("faltou espaço livre no destino", "the destination is full"));
        else snprintf(e, sizeof e, "%s%s%s%s", s, why[0] ? " (" : "", why, why[0] ? ")" : "");
        fprintf(stderr, "nxb: %s: %s\n", job.label, why); say_err(e);
    }
    if (job.kind == 5) mods_refresh(job.src);
    scan_library(); detect_games(); cache_clear();
}
static void job_card(void) {
    if (job.pid <= 0) return;
    int w = 900, h = 150, x = 110, y = DH - 260;   // over the rows
    rrect(x, y, w, h, 24, alpha(U_CARD2, 250));
    text(x + 40, y + (job.kind == 5 ? 16 : 26), F_ROW, job.label, U_TEXT, w - 80);
    if (job.kind == 5) {   // the step's last line (a mod's name, the build's stage)
        static char last[300]; static uint32_t at; uint32_t now = sdl.GetTicks();
        if (now - at > 500) {
            at = now; FILE *f = fopen(job.dst, "r");
            if (f) { char ln[300]; while (fgets(ln, sizeof ln, f)) if (ln[0] && ln[0] != '\n' && ln[0] != '+') { ln[strcspn(ln, "\r\n")] = 0; snprintf(last, sizeof last, "%s", ln); } fclose(f); }
        }
        text(x + 40, y + 58, F_SMALL, last, U_DIM, w - 80);
    }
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
static int gs_pane, gs_ch;   // the game settings: the focus on the list (0) or on the open option's choices (1), and the choice under it
static int opt_custom(const opt_t *o, int ci) { return ci < 0 && !strcmp(o->key, "DM_PAD_MAP"); }
static int dest_for;   // 1 copy, 2 move
static void do_rebuild(void) {
    game_t *g = gpage(); if (!g) return;
    int found = -1;
    for (int i = 0; i < ndet; i++) if (!strncmp(det[i].app, g->tid, 13)) found = i;
    if (found < 0) {
        // only the host is behind: everything it is built from is in the game's folder (the pack, its profile), so the dump is not needed
        if (g->dir[0] && strlen(g->tid) >= 16 && !(stale_bits(g->dir) & (ST_CODE | ST_SHADERS))) {
            if (bld.active || qactive) { say_warn(L("Espere a instalação atual terminar", "Wait for the current install to finish")); return; }
            snprintf(qapp, sizeof qapp, "%.13s", g->tid);
            snprintf(bld.final, sizeof bld.final, "%s", g->dir);
            snprintf(bld.tid, sizeof bld.tid, "%.16s", g->tid);
            bld.host_only = 1;
            if (build_start()) inst_open_queue();
            else { bld.host_only = 0; qapp[0] = 0; say_err(msg); }
            return;
        }
        say_err(L("O arquivo do jogo não está na pasta dos jogos", "The game's dump is not in the games folder"));
        return;
    }
    if (bld.active && !strcmp(det[found].app, qapp)) { say_warn(L("Este jogo já está sendo instalado", "This game is installing already")); inst_open_queue(); return; }
    int busy = bld.active || qactive;
    if (!busy) for (int i = 0; i < ndet; i++) det[i].sel = 0;   // idle: marks left over are not a queue; busy: this one joins its end
    if (queue_add(found)) { if (busy) say(L("Entrou na fila de instalação", "Joined the install queue")); inst_open_queue(); }
}
// ---------- game settings
// The page: on the left the subjects (an icon each, LT / RT), the open one's name, large, and its options; on the right the option under the focus, what it does
// and its choices. A goes to the choices and picks one, B comes back; ‹ › changes the value from the list. Every height comes from the text size chosen
static void opt_label(const opt_t *o, char *lb, size_t n) {
    char v[600]; int ci = opt_index(o);
    if (ci == 1 && !strcmp(o->key, "DM_TIME_OFFSET")) clk_label(opt_value(o), lb, n);
    else if (opt_custom(o, ci)) snprintf(lb, n, "%s", L("Personalizado", "Custom"));
    else if (ci < 0 && !strcmp(o->key, "DM_FPS_TARGET")) { int f = atoi(opt_value(o)); if (f > 0) snprintf(lb, n, "%d fps", f); else snprintf(lb, n, "%s", L("Do jogo", "Game's own")); }
    else if (ci < 0) snprintf(lb, n, "%s", opt_value(o) ? opt_value(o) : ""); else opt_choice(o, ci, lb, n, v, sizeof v);
}
static void opt_pick(const opt_t *o, int i) { char lb[200], v[600]; if (o->prof && i == opt_index(o)) return; if (opt_choice(o, i, lb, sizeof lb, v, sizeof v) == 0) opt_set(o, v[0] ? v : (o->ini ? "0" : NULL)); }
static const char *opt_def(const opt_t *o) { if (o->prof) return ""; int k = def_of(o); return k >= 0 ? def_for(gs_pack, k) : ""; }   // what this game has when the player chooses nothing in it
static int opt_def_index(const opt_t *o) { char lb[200], v[600]; const char *d = opt_def(o); for (int i = 0; opt_choice(o, i, lb, sizeof lb, v, sizeof v) == 0; i++) if (!strcmp(v, d)) return i; return 0; }
static int opt_is_def(const opt_t *o) { return opt_index(o) == opt_def_index(o); }
static int opt_of_app(const opt_t *o) { return !o->prof && (def_of(o) >= 0 || (gc_of(o) == GC_CONTROLS && strcmp(o->key, "DM_BUTTON_ICONS_COLOR"))); }   // the app has a value of its own for it: another here is this game's alone
static void opt_reset(const opt_t *o) { const char *d = opt_def(o); game_t *g = gpage(); opt_set(o, d[0] ? d : NULL); if (g && !o->prof && def_of(o) >= 0) defs_note(g, def_of(o)); }
static void opt_cycle(const opt_t *o, int dir) {
    int n = 0; char lb[200], v[600];
    while (opt_choice(o, n, lb, sizeof lb, v, sizeof v) == 0) n++;
    if (!n) return;
    int i = opt_index(o); if (i < 0) i = dir > 0 ? n - 1 : 0;   // a value of its own: the first or the last choice next
    opt_pick(o, (i + dir + n) % n);
    cache_clear();
}
static void gs_keep(const opt_t *o) {   // after a change: the rows it brings or takes away, the focus on the same option
    gs_filter();
    for (int i = 0; i < gs_n; i++) if (gs_rows[i] == o) gs_sel = i;
    if (gs_sel >= gs_n) gs_sel = gs_n ? gs_n - 1 : 0;
    cache_clear();
}
static int own_diff(void) { int n = 0; for (int i = 0; i < gs_nall; i++) if (gs_all[i]->prof && !opt_is_def(gs_all[i])) n++; return n; }   // how many are not the profile's
static void own_use_all(void) { for (int i = 0; i < gs_nall; i++) if (gs_all[i]->prof && !opt_is_def(gs_all[i])) opt_reset(gs_all[i]); cache_clear(); }
static void gs_subject(int c) { int d = c < gs_cat ? -1 : 1; do { gs_cat = (c + GC_N) % GC_N; c += d; } while (!gs_has(gs_cat)); gs_sel = 0; gs_pane = 0; gs_filter(); cache_clear(); }
static void tap_gsrow(int i) { gs_sel = i; gs_pane = 0; }
static void tap_gsch(int i) { if (gs_sel < gs_n) { const opt_t *o = gs_rows[gs_sel]; gs_ch = i; opt_pick(o, i); gs_keep(o); } }
static void gc_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {   // the in-game menu's drawings (menu_linux.c tab_icon), about 2s wide
    int t = s / 5 > 2 ? s / 5 : 2;
    switch (k) {
        case GC_OWN: {   // a star
            int px[10], py[10]; for (int i = 0; i < 10; i++) { double a = -1.5707963 + i * 0.6283185, r = i & 1 ? s * 0.46 : s * 1.1; px[i] = cx + (int)lround(r * cos(a)); py[i] = cy + (int)lround(r * sin(a)) + s / 12; }
            for (int y = cy - 2 * s; y <= cy + 2 * s; y++) {   // filled, by rows
                int x[10], n = 0;
                for (int i = 0; i < 10; i++) { int j = (i + 1) % 10; if ((py[i] <= y && py[j] > y) || (py[j] <= y && py[i] > y)) x[n++] = px[i] + (y - py[i]) * (px[j] - px[i]) / (py[j] - py[i]); }
                for (int i = 1; i < n; i++) for (int j = i; j > 0 && x[j - 1] > x[j]; j--) { int t2 = x[j]; x[j] = x[j - 1]; x[j - 1] = t2; }
                for (int i = 0; i + 1 < n; i += 2) fill(x[i], y, x[i + 1] - x[i] + 1, 1, c);
            }
            break; }
        case GC_DISPLAY:
            rrect(cx - s, cy - s * 3 / 4, 2 * s, s * 3 / 2, s / 3, c); rrect(cx - s + t, cy - s * 3 / 4 + t, 2 * s - 2 * t, s * 3 / 2 - 2 * t, s / 5, bg);
            for (int y = 0; y < s * 7 / 10; y++) fill(cx - s / 4 - y * 8 / 10, cy - s / 10 + y, y * 16 / 10 + 1, 1, c);
            circle(cx + s / 2, cy - s / 4, s / 5 > 2 ? s / 5 : 2, c); break;
        case GC_PERF:
            for (int a = 0; a <= 180; a += 3) { double r = a * 3.14159265 / 180; fill(cx + (int)(s * cos(r)) - t / 2, cy + s / 3 - (int)(s * sin(r)) - t / 2, t, t, c); }
            gc_line(cx, cy + s / 3, cx + s * 6 / 10, cy - s * 3 / 10, t, c); circle(cx, cy + s / 3, t, c); break;
        case GC_CONTROLS:
            rrect(cx - s * 12 / 10, cy - s * 7 / 10, s * 24 / 10, s * 14 / 10, s * 7 / 10, c); rrect(cx - s * 12 / 10 + t, cy - s * 7 / 10 + t, s * 24 / 10 - 2 * t, s * 14 / 10 - 2 * t, s * 7 / 10 - t, bg);
            fill(cx - s * 8 / 10, cy - t / 2, s * 6 / 10, t, c); fill(cx - s / 2 - t / 2, cy - s * 3 / 10, t, s * 6 / 10, c);
            circle(cx + s * 4 / 10, cy + s / 6, s / 6 > 2 ? s / 6 : 2, c); circle(cx + s * 7 / 10, cy - s / 6, s / 6 > 2 ? s / 6 : 2, c); break;
        case GC_GAME:   // a cartridge
            rrect(cx - s * 8 / 10, cy - s, s * 16 / 10, 2 * s, s / 4, c); rrect(cx - s * 8 / 10 + t, cy - s + t, s * 16 / 10 - 2 * t, 2 * s - 2 * t, s / 6, bg);
            fill(cx - s * 4 / 10, cy - s / 3, s * 8 / 10, t, c); fill(cx - s * 4 / 10, cy + s / 6, s * 8 / 10, t, c); break;
        default:   // sliders
            for (int i = 0; i < 3; i++) { int y = cy - s * 7 / 10 + i * s * 7 / 10, kx = cx + (i == 1 ? s / 3 : -s / 3); fill(cx - s, y - t / 2, 2 * s, t, c); circle(kx, y, t + 2, bg); circle(kx, y, t, c); }
    }
}
static int gs_changed(int c) {   // how many of a subject's options are not at their default
    int n = 0; for (int i = 0; i < gs_nall; i++) { const opt_t *o = gs_all[i]; if (gc_of(o) == c && gs_shown(o) && !opt_is_def(o)) n++; } return n;
}
// a game whose profile sets nothing up has no This game: its strip starts at Picture
static void gc_icon2(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) { gc_icon(k + 1, cx, cy, s, c, bg); }
static void gs_subject2(int k) { gs_subject(k + 1); }
static void gs_all_profile(void) { if (own_diff()) { own_use_all(); say_ok(L("Tudo igual ao perfil do jogo", "Everything as the game's profile has it")); } }
static void tap_ownall(int i) { (void)i; gs_all_profile(); }
static void scr_gameset(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    gs_filter();
    if (gs_sel >= gs_n) gs_sel = gs_n - 1; if (gs_sel < 0) gs_sel = 0;
    fill(0, 0, DW, DH, U_BG); kit_panel(0);
    int mark[GC_N]; for (int c = 0; c < GC_N; c++) mark[c] = gs_changed(c) ? KM_SET : 0;
    int f0 = !gs_has(GC_OWN), y = kit_strip(36, GC_N - f0, gs_cat - f0, f0 ? gc_icon2 : gc_icon, f0 ? gs_subject2 : gs_subject, mark + f0), foot = kit_foot();
    y = kit_title(y, gc_icon, gs_cat, gc_name(gs_cat), "");
    // its options
    int rh = kit_rh(), vis = (foot - 20 - y + KG) / (rh + KG), top = kit_first(gs_sel, gs_n, vis);
    for (int i = top; i < gs_n && i < top + vis; i++) {
        const opt_t *o = gs_rows[i]; int ry = y + (i - top) * (rh + KG); char lb[200] = ""; opt_label(o, lb, sizeof lb);
        if (o != &OWN_ALL) hit_fn(KX, ry, KW, rh, tap_gsrow, i, 0);
        if (o == &OWN_ALL) {   // the last one, an action, a little apart: how many differ
            if (gs_n < vis) ry += 18;
            hit_fn(KX, ry, KW, rh, tap_gsrow, i, 0);
            int d = own_diff(); if (d) snprintf(lb, sizeof lb, d == 1 ? L("%d diferente", "%d differs") : L("%d diferentes", "%d differ"), d); else snprintf(lb, sizeof lb, "%s", L("Já está igual", "Already the same"));
            kit_row(KX, KW, ry, rh, i == gs_sel, 28, ui_lang ? o->en : o->pt, U_TEXT, lb, d ? U_ACC : U_DIM, KR_SMALL); continue;
        }
        int own = !opt_is_def(o), st = i == gs_sel ? (gs_pane ? 2 : 1) : 0; const char *nm = ui_lang ? o->en : o->pt;
        kit_row(KX, KW, ry, rh, st, 28, nm, U_TEXT, lb, own ? U_ACC : U_DIM, KR_ARROWS);
        if (own && (o->prof || opt_of_app(o))) {   // the app (in This game, the profile) says something else: a tag beside the name, where there is room for it
            char t[240]; if (o->prof) { char pl[200], v[600]; opt_choice(o, opt_def_index(o), pl, sizeof pl, v, sizeof v); snprintf(t, sizeof t, L("perfil: %s", "profile: %s"), pl); } else snprintf(t, sizeof t, "%s", L("só neste jogo", "this game only"));
            int tw = text_w(F_TINY, t) + 24, th = lh(F_TINY) + 4, tx = KX + 28 + text_w(F_ROW, nm) + 18, end = KX + KW - 28 - text_w(F_ROW, lb) - (st == 1 ? 72 : 0) - 24;
            if (tx + tw <= end) { kit_box(tx, ry + (rh - th) / 2, tw, th, th / 2, 2, st == 1 ? U_TEXT : U_ACC, st == 1 ? U_SELFILL : st ? U_CARD2 : U_CARD); textt(tx + 12, ry + (rh - lh(F_TINY)) / 2, F_TINY, t, st == 1 ? U_TEXT : U_ACC, 0); }
            else if (tx + 14 <= end) circle(tx + 5, ry + rh / 2, 5, st == 1 ? U_TEXT : U_ACC);
        }
    }
    kit_scroll(KX + KW + 14, y, vis * (rh + KG) - KG, top, vis, gs_n);
    // the option under the focus: whose game this is, what it does, its choices
    int x = KPX + 40, w = DW - KPX - 90, py = 36; py += kit_whose(x, py, w, g, L("Ajustes deste jogo", "This game's settings"));
    if (gs_n && gs_rows[gs_sel] == &OWN_ALL) {   // what it would change, and its button
        py += kit_head(x, py, w, ui_lang ? OWN_ALL.en : OWN_ALL.pt, ui_lang ? OWN_ALL.help_en : OWN_ALL.help_pt, 5);
        int by = foot - 26 - kit_bh(), d = own_diff();
        for (int i = 0; i < gs_nall && py + lh(F_SMALL) + 8 <= by; i++) {
            const opt_t *o = gs_all[i]; if (!o->prof || opt_is_def(o)) continue;
            char a[200], b[200], v[600], t[420]; opt_label(o, a, sizeof a); opt_choice(o, opt_def_index(o), b, sizeof b, v, sizeof v); snprintf(t, sizeof t, "%s › %s", a, b);
            py += kit_fact(x, py, w, ui_lang ? o->en : o->pt, t, U_ACC);
        }
        if (d) { kit_button(x, by, w, KB_MAIN, 0, "A", L("Usar o perfil", "Use the profile")); hit_fn(x, by, w, kit_bh(), tap_ownall, 0, 0); }
        else textt(x, by + (kit_bh() - lh(F_SMALL)) / 2, F_SMALL, L("Igual ao perfil do jogo.", "Same as the game's profile."), U_FAINT, w);
    } else if (gs_n) {
        const opt_t *o = gs_rows[gs_sel];
        py += kit_head(x, py, w, ui_lang ? o->en : o->pt, ui_lang ? o->help_en : o->help_pt, 5);
        int ci = opt_index(o), n = 0; char lb[200], v[600];
        while (opt_choice(o, n, lb, sizeof lb, v, sizeof v) == 0) n++;
        if (!gs_pane) gs_ch = ci < 0 ? 0 : ci;
        int di = opt_def_index(o), app = opt_of_app(o), by = foot - 26 - kit_bh();   // at the foot: X, back to the default
        if (ci != di) {
            char b[260]; opt_choice(o, di, lb, sizeof lb, v, sizeof v); snprintf(b, sizeof b, "%s (%s)", o->prof ? L("Voltar ao perfil", "Back to the profile") : L("Voltar ao padrão", "Back to the default"), lb);
            if (text_w(F_ROW, b) > w - 100) snprintf(b, sizeof b, o->prof ? L("Perfil: %s", "Profile: %s") : L("Padrão: %s", "Default: %s"), lb);
            hit_pad(x, by, w, kit_bh(), HP_X); kit_button(x, by, w, KB_PLAIN, 0, "X", b);
        } else if (o->prof) textt(x, by + (kit_bh() - lh(F_SMALL)) / 2, F_SMALL, L("Igual ao perfil do jogo.", "Same as the game's profile."), U_FAINT, w);
        else if (app) textt(x, by + (kit_bh() - lh(F_SMALL)) / 2, F_SMALL, def_of(o) >= 0 ? L("Igual ao padrão dos jogos.", "Same as the games' default.") : L("Segue Configurações › Controles.", "Follows Settings › Controls."), U_FAINT, w);
        int ch = kit_ch(0), cg = 8, cv = (by - 18 - py + cg) / (ch + cg); if (cv < 1) cv = 1;
        int ct = kit_first(gs_ch, n, cv);
        for (int i = ct; i < n && i < ct + cv; i++) {
            int cy = py + (i - ct) * (ch + cg); opt_choice(o, i, lb, sizeof lb, v, sizeof v);
            kit_choice(x, cy, w, ch, i == ci, gs_pane && i == gs_ch, lb, NULL);
            if ((app || o->prof) && i == di) kit_tag(x, cy, w, ch, lb, o->prof ? L("do perfil", "profile's") : L("padrão", "default"), i == ci);
            hit_fn(x, cy, w, ch, tap_gsch, i, 0);
        }
        kit_scroll(x + w + 16, py, cv * (ch + cg) - cg, ct, cv, n);
    }
    if (gs_pane) { const char *h[] = {"A", L("Escolher", "Choose"), "B", L("Voltar à lista", "Back to the list"), ""}; hints(h); }
    else if (gs_n && gs_rows[gs_sel] == &OWN_ALL) { const char *h[] = {own_diff() ? "A" : "B", own_diff() ? L("Usar o perfil", "Use the profile") : L("Voltar", "Back"), own_diff() ? "B" : "", L("Voltar", "Back"), ""}; hints(h); }
    else if (gs_n && !opt_is_def(gs_rows[gs_sel])) { const char *h[] = {"A", L("Ver opções", "See the choices"), "‹ ›", L("Mudar", "Change"), "X", gs_rows[gs_sel]->prof ? L("Perfil", "Profile") : L("Padrão", "Default"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Ver opções", "See the choices"), "‹ ›", L("Mudar", "Change"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void gameset_handle(void) {
    if (press_lt() || press_lb()) { gs_subject(gs_cat - 1); return; }
    if (press_rt() || press_rb()) { gs_subject(gs_cat + 1); return; }
    if (gs_sel >= gs_n) { if (press_b()) go(SCR_GAME); return; }
    const opt_t *o = gs_rows[gs_sel];
    if (gs_pane) {
        int n = 0; char lb[200], v[600]; while (opt_choice(o, n, lb, sizeof lb, v, sizeof v) == 0) n++;
        if (edge_up() && gs_ch > 0) gs_ch--;
        if (edge_down() && gs_ch < n - 1) gs_ch++;
        if (press_a()) { opt_pick(o, gs_ch); gs_keep(o); gs_pane = 0; return; }
        if (press_b() || edge_left()) gs_pane = 0;
        return;
    }
    if (edge_up() && gs_sel > 0) gs_sel--;
    if (edge_down() && gs_sel < gs_n - 1) gs_sel++;
    if (press_b()) { gsum_reset(); go(SCR_GAME); return; }
    if (o == &OWN_ALL) { if (press_a() || press_x()) { gs_all_profile(); gs_keep(o); } return; }
    if (press_x()) { if (!o->prof || !opt_is_def(o)) opt_reset(o); gs_keep(o); return; }
    if (press_a()) { gs_pane = 1; gs_ch = opt_index(o) < 0 ? 0 : opt_index(o); return; }
    int dir = edge_right() ? 1 : edge_left() ? -1 : 0;
    if (dir) { opt_cycle(o, dir); gs_keep(o); }
}
// ---------- saves
static char bk_dir[1300]; static char bk_name[256][80]; static int nbk;
// a copy holds save/ and, in a game with two saves (Mario Kart 8 Deluxe), save_device/, the console's own
static const char *save_dev(const game_t *g) { char p[1300]; snprintf(p, sizeof p, "%s/save_device", g->dir); return is_dir(p) ? "save_device" : NULL; }
// $T/save, a whole copy, takes the save's place and the one of now goes to save.before-restore; the console's own save (save_device) the same way when the copy has it
#define SAVE_SWAP "  rm -rf \"$D/save.before-restore\"; { [ ! -e \"$D/save\" ] || mv \"$D/save\" \"$D/save.before-restore\"; } && mv \"$T/save\" \"$D/save\"; R=$?\n" \
    "  if [ $R = 0 ] && [ -d \"$T/save_device\" ]; then rm -rf \"$D/save_device.before-restore\"; { [ ! -e \"$D/save_device\" ] || mv \"$D/save_device\" \"$D/save_device.before-restore\"; } && mv \"$T/save_device\" \"$D/save_device\"; R=$?; fi\n"
static void saves_scan(const game_t *g) {
    char tid[17]; snprintf(tid, sizeof tid, "%.16s", g->tid);
    snprintf(bk_dir, sizeof bk_dir, "%s/peanuts-saves/%s", g_home, tid);
    nbk = 0; DIR *d = opendir(bk_dir); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && nbk < 256) { size_t l = strlen(e->d_name); if (l > 7 && !strcmp(e->d_name + l - 7, ".tar.gz")) snprintf(bk_name[nbk++], 80, "%s", e->d_name); }
    closedir(d);
    for (int i = 0; i < nbk; i++) for (int j = i + 1; j < nbk; j++) if (strcmp(bk_name[i], bk_name[j]) < 0) { char t[80]; memcpy(t, bk_name[i], 80); memcpy(bk_name[i], bk_name[j], 80); memcpy(bk_name[j], t, 80); }
}
static void save_backup(void) {
    game_t *g = gpage(); if (!g) return;
    saves_scan(g); mkdir_p(bk_dir);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d.tar.gz", bk_dir, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    char *argv[] = {"tar", "-czf", out, "-C", (char *)g->dir, "save", (char *)save_dev(g), NULL};
    job_start(3, L("Cópia do save", "Save copy"), g->save, out, argv);
}
// after each run (Settings › Library › Automatic save copies): <date>_auto.tar.gz beside the backups; the last 5 automatic ones stay
// before another version of the game goes into its folder: <date>_update.tar.gz, which stays as the uninstall's does
static void save_keep(const game_t *g, const char *tag) {
    if (!g->dir[0] || !is_dir(g->save)) return;
    saves_scan(g); mkdir_p(bk_dir);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d_%s.tar.gz", bk_dir, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, tag);
    pid_t p = fork();
    if (p == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execlp("tar", "tar", "-czf", out, "-C", g->dir, "save", save_dev(g), (char *)NULL); _exit(127); }
    if (p > 0) { int st; while (waitpid(p, &st, 0) < 0 && errno == EINTR) {} if (!WIFEXITED(st) || WEXITSTATUS(st)) unlink(out); }
    if (strcmp(tag, "auto")) return;
    saves_scan(g);   // newest first: past the fifth automatic copy, the older ones go
    for (int i = 0, k = 0; i < nbk; i++) if (strstr(bk_name[i], "_auto.")) { if (++k > 5) { char p2[1500]; snprintf(p2, sizeof p2, "%s/%s", bk_dir, bk_name[i]); unlink(p2); } }
}
static void save_auto(const game_t *g) { save_keep(g, "auto"); }
static char restore_pick[80];
static void save_restore(void) {
    game_t *g = gpage(); if (!g) return;
    saves_scan(g);   // bk_dir is this game's again (an installation that ended meanwhile copies another game's save)
    char in[1500]; snprintf(in, sizeof in, "%s/%s", bk_dir, restore_pick);
    // the copy is unpacked beside the save first; only a whole one takes its place, and the save of now goes to save.before-restore then
    char *argv[] = {"sh", "-c", "D=$1; T=\"$D/.save-restore\"; rm -rf \"$T\"; mkdir \"$T\" || exit 1\n"
        "if tar -xzf \"$2\" -C \"$T\" && [ -d \"$T/save\" ]; then\n" SAVE_SWAP "else R=1; fi\n"
        "rm -rf \"$T\"; exit $R", "restore", g->dir, in, NULL};
    job_start(4, L("Restaurar save", "Restore save"), g->dir, g->save, argv);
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
            mnt_unescape(mnt);
            if (strncmp(mnt, "/run/media/", 11) && strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5)) continue;
            if (!strcmp(opts, "ro") || !strncmp(opts, "ro,", 3)) continue;
            snprintf(du_path[ndu], 1024, "%s/peanuts-games", mnt); snprintf(du_label[ndu++], 200, "%s", L("Cartão SD", "SD card"));
        }
        fclose(f);
    }
    du_path[ndu][0] = 0; snprintf(du_label[ndu++], 200, "%s", L("Outra pasta…", "Another folder…"));
}
static void copy_to(const char *parent) {
    game_t *g = gpage(); if (!g || !g->dir[0]) return;
    if (dest_for == 2 && (bld.active || qactive)) { say_warn(L("Espere a instalação atual terminar", "Wait for the current install to finish")); return; }
    const char *bn = strrchr(g->dir, '/'); bn = bn ? bn + 1 : g->dir;
    char dst[1300]; snprintf(dst, sizeof dst, "%s/%s", parent, bn);
    if (!strcmp(dst, g->dir)) { say_warn(L("O jogo já está aí", "The game is already there")); return; }
    if (is_dir(dst)) { say_err(L("Já existe um jogo com esse nome no destino", "A game with that name is already there")); return; }
    mkdir_p(parent);
    if (dest_for == 2 && !rename(g->dir, dst)) { say_ok(L("Jogo movido", "Game moved")); scan_library(); go(SCR_LIB); return; }   // the same file system: instant
    struct statvfs fs; long long need = dir_bytes(g->dir, 0);
    if (!statvfs(parent, &fs) && (long long)fs.f_bavail * (long long)fs.f_frsize < need + (64ll << 20)) {
        char a[40], b[40], s[300]; size_text(need, a, sizeof a); size_text((long long)fs.f_bavail * (long long)fs.f_frsize, b, sizeof b);
        snprintf(s, sizeof s, L("Não cabe: o jogo tem %s e o destino tem %s livres", "It does not fit: the game is %s and the destination has %s free"), a, b); say_err(s); return;
    }
    // under a hidden name until it is whole: a copy cut short (a card pulled out, the power) never looks like a game, and a failed one is cleaned up
    char tmp[1400]; snprintf(tmp, sizeof tmp, "%s/.copying-%s", parent, bn);
    char *argv[] = {"sh", "-c", "rm -rf \"$2\"; cp -a \"$1\" \"$2\" && mv \"$2\" \"$3\" && exit 0; rm -rf \"$2\"; exit 1", "copy", g->dir, tmp, dst, NULL};
    char lab[300]; char pn[256]; pretty_name(g->name, pn, sizeof pn);
    snprintf(lab, sizeof lab, "%s %s", dest_for == 2 ? L("Movendo", "Moving") : L("Copiando", "Copying"), pn);
    if (job_start(dest_for, lab, g->dir, tmp, argv)) go(SCR_GAME);
}
void ui_copy_pick_done(const char *path) { copy_to(path); }
// ------------------------------------------------------------------ settings
// The subjects (LT / RT; LB / RB stay the app's three pages): the library, the games' defaults, the controllers, what installs the games, the app
enum { S_LANG, S_VIEW, S_GAMES, S_ADDONS, S_KEYS, S_DEST, S_TOOLS, S_LOG, S_WIZ, S_QUIT,
       S_RUMBLE, S_RGAIN, S_MOTION, S_INV, S_SENS, S_ICONS, S_PADMAP, S_UPDATE,
       S_THEME, S_SCALE, S_ORDER, S_SPACE, S_STEAMALL, S_AUTOSAVE, S_DETAIL, S_KITS,
       S_DEF = 40,                                // + D_*: a default of the games (def_val)
       SH_PICTURE = 60, SH_PERF, SH_SOUND };      // headings among the rows: no focus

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
    if (kind != PMP_AUTO && !pad) { say_err(L("Nenhum controle encontrado: conecte um e tente de novo.", "No controller found: connect one and try again.")); return; }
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
        if (press_a() && pad) { memcpy(pm_cur, PM_PRESET[lab], sizeof pm_cur); pm_store(pm_cur); pm_pop = PMP_NONE; say_ok(L("Mapeamento automático aplicado.", "Automatic mapping applied.")); }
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
    if (++pm_step >= PM_N) { pm_store(pm_cur); pm_pop = PMP_NONE; say_ok(L("Mapeamento em sequência salvo.", "Sequence mapping saved.")); }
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

// the controller, drawn: every Switch button in its place, the one of the chosen row lit, and what feeds it below
static void pm_controller(int cx, int cy, int sel_k) {
    SDL_Color body = U_CARD2, edge = U_LINE, lit = U_ACC, on_lit = U_BG;
    // the shoulders: ZL / ZR behind, L / R in front
    int kz[2] = {6, 7}, kl[2] = {4, 5};
    for (int sd = 0; sd < 2; sd++) {
        int x = sd ? cx + 150 : cx - 330;
        rrect(x, cy - 200, 180, 46, 23, sel_k == kz[sd] ? lit : body); text_center(x + 90, cy - 196, F_SMALL, PM_SW[kz[sd]], sel_k == kz[sd] ? on_lit : U_TEXT);
        rrect(x + 10, cy - 146, 160, 40, 20, sel_k == kl[sd] ? lit : body); text_center(x + 90, cy - 143, F_SMALL, PM_SW[kl[sd]], sel_k == kl[sd] ? on_lit : U_TEXT);
    }
    // the body and its grips
    circle(cx - 250, cy + 70, 130, edge); circle(cx + 250, cy + 70, 130, edge);
    rrect(cx - 330, cy - 110, 660, 230, 90, edge);
    circle(cx - 250, cy + 70, 124, body); circle(cx + 250, cy + 70, 124, body);
    rrect(cx - 324, cy - 104, 648, 218, 86, body);
    // the sticks (their clicks: LS, RS)
    circle(cx - 220, cy - 34, 46, sel_k == 8 ? lit : U_BG2); circle(cx - 220, cy - 34, 30, sel_k == 8 ? mixc(lit, U_TEXT, 30) : U_CARD);
    text_center(cx - 220, cy - 48, F_TINY, "LS", sel_k == 8 ? on_lit : U_DIM);
    circle(cx + 90, cy + 60, 46, sel_k == 9 ? lit : U_BG2); circle(cx + 90, cy + 60, 30, sel_k == 9 ? mixc(lit, U_TEXT, 30) : U_CARD);
    text_center(cx + 90, cy + 46, F_TINY, "RS", sel_k == 9 ? on_lit : U_DIM);
    // the d-pad
    int dx = cx - 90, dy = cy + 60; const int dk[4] = {12, 13, 14, 15}; const int ox[4] = {0, 0, -34, 34}, oy[4] = {-34, 34, 0, 0};
    rrect(dx - 17, dy - 52, 34, 104, 6, U_BG2); rrect(dx - 52, dy - 17, 104, 34, 6, U_BG2);
    for (int i = 0; i < 4; i++) if (sel_k == dk[i]) rrect(dx + ox[i] - 17, dy + oy[i] - 17, 34, 34, 6, lit);
    // the face buttons, as on a Switch: X top, A right, B bottom, Y left
    int fx = cx + 220, fy = cy - 34; const int fk[4] = {2, 0, 1, 3}; const int fox[4] = {0, 44, 0, -44}, foy[4] = {-44, 0, 44, 0};
    for (int i = 0; i < 4; i++) { int k = fk[i]; circle(fx + fox[i], fy + foy[i], 25, sel_k == k ? lit : U_BG2); text_center(fx + fox[i], fy + foy[i] - 14, F_SMALL, PM_SW[k], sel_k == k ? on_lit : U_TEXT); }
    // − and +
    circle(cx - 80, cy - 70, 18, sel_k == 11 ? lit : U_BG2); text_center(cx - 80, cy - 84, F_SMALL, "−", sel_k == 11 ? on_lit : U_TEXT);
    circle(cx + 80, cy - 70, 18, sel_k == 10 ? lit : U_BG2); text_center(cx + 80, cy - 84, F_SMALL, "+", sel_k == 10 ? on_lit : U_TEXT);
}
static void scr_padmap(void) {
    fill(0, 0, DW, DH, U_BG); kit_panel(0);
    int y = kit_title(36, gc_icon, GC_CONTROLS, L("Mapear botões", "Button mapping"), ""), foot = kit_foot() - 20, rh = kit_rh(), vis = (foot - y + KG) / (rh + KG), top = kit_first(pm_sel, PM_LIST, vis);
    char v[300];
    for (int i = top; i < PM_LIST && i < top + vis; i++) {
        int ry = y + (i - top) * (rh + KG); SDL_Color vc = U_DIM; const char *lab;
        if (i == PM_ACT_AUTO) { const char *nm = pad ? sdl.GameControllerName(pad) : NULL; lab = L("Detectar e mapear sozinho", "Detect and map by itself"); snprintf(v, sizeof v, "%s", nm ? nm : L("Sem controle", "No controller")); if (!pad) vc = U_BAD; }
        else if (i == PM_ACT_SEQ) { lab = L("Mapear em sequência", "Map in sequence"); snprintf(v, sizeof v, "%s", L("Um botão por vez", "One button at a time")); }
        else {
            int k = PM_ROWS[i - PM_ACT_N], none = 1; lab = pm_sw_label(k); pm_who(pm_cur, k, v, sizeof v);
            for (int q = 0; q < PM_N; q++) if (pm_cur[q] == k) none = 0;
            vc = none ? U_WARN : pm_row_default(pm_cur, k) ? U_DIM : U_ACC;
        }
        hit_sel(KX, ry, KW, rh, &pm_sel, i, HP_A, HF_TAP2);
        kit_row(KX, KW, ry, rh, i == pm_sel, 28, lab, U_TEXT, v, vc, KR_SMALL);
    }
    kit_scroll(KX + KW + 14, y, vis * (rh + KG) - KG, top, vis, PM_LIST);
    // the controller on the panel, the chosen Switch button lit, and what presses it
    int k = pm_sel >= PM_ACT_N ? PM_ROWS[pm_sel - PM_ACT_N] : -1, x = KPX + 40, w = DW - KPX - 90, cx = KPX + (DW - KPX) / 2, py = 700;
    pm_controller(cx, 400, k);
    if (k >= 0) {
        char who[300]; pm_who(pm_cur, k, who, sizeof who);
        py += kit_fact(x, py, w, L("Botão do Switch", "Switch button"), pm_sw_label(k), U_TEXT); py += kit_fact(x, py, w, L("No seu controle", "On your controller"), who, pm_row_default(pm_cur, k) ? U_TEXT : U_ACC);
    } else py += text_wrap(x, py + font_shift[F_SMALL], F_SMALL, L("Escolha um botão na lista para vê-lo aqui. Vale para todos os jogos; os ajustes de cada jogo podem escolher outro.", "Pick a button on the list to see it here. For every game; a game's own settings can pick another."), U_DIM, w, lh(F_SMALL), 4);
    const char *nm = pad ? sdl.GameControllerName(pad) : NULL;
    kit_fact(x, py, w, L("Controle", "Controller"), nm ? nm : L("Nenhum conectado", "None connected"), nm ? U_TEXT : U_BAD);
    if (pm_sel < PM_ACT_N) { const char *h[] = {"A", L("Abrir", "Open"), "Y", L("Xbox / Nintendo", "Xbox / Nintendo"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Mapear", "Map"), "X", L("Restaurar", "Reset"), "Y", L("Xbox / Nintendo", "Xbox / Nintendo"), "B", L("Voltar", "Back"), ""}; hints(h); }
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
enum { UP_IDLE, UP_CHECK, UP_LATEST, UP_AVAIL, UP_TOOLS, UP_DL, UP_READY, UP_ERR };
static struct {
    int st, quiet; pid_t pid; int fd; char buf[131072]; size_t len;
    char tag[40], app_url[500], tools_url[500], part[1400], err[200];
    long long app_size, tools_size, got;
    char notes[8000];   // the release's text (its "body"), as lines to show: notes_draw
} upd = {.fd = -1};
// ---------- What's new: the release's notes in a small window over the screen when a new version is found (at the start, or A on Settings' row).
// A downloads it (as Settings' row does, without asking again), B closes the window; up / down (or a drag) scroll a long text
static int notes_on, notes_top, notes_more;
static void notes_body(const char *buf) {   // the JSON string "body": unescaped, its Markdown made plain (headings marked with \x01, items with •)
    upd.notes[0] = 0;
    const char *q = strstr(buf, "\"body\""); if (!q) return;
    q += 6; while (*q == ' ' || *q == ':') q++;
    if (*q != '"') return;
    q++;
    char raw[8000]; size_t n = 0;
    while (*q && *q != '"' && n + 8 < sizeof raw) {
        if (*q != '\\') { raw[n++] = *q++; continue; }
        q++;
        switch (*q) {
            case 'n': raw[n++] = '\n'; q++; break;
            case 't': raw[n++] = ' '; q++; break;
            case 'r': q++; break;
            case 'u': {
                unsigned u = 0; if (sscanf(q + 1, "%4x", &u) != 1) { q++; break; }
                q += 5;
                if (u >= 0xd800 && u < 0xdc00 && q[0] == '\\' && q[1] == 'u') { unsigned lo = 0; if (sscanf(q + 2, "%4x", &lo) == 1) { u = 0x10000 + ((u - 0xd800) << 10) + (lo - 0xdc00); q += 6; } }
                if (u < 0x80) raw[n++] = (char)u;
                else if (u < 0x800) { raw[n++] = (char)(0xc0 | u >> 6); raw[n++] = (char)(0x80 | (u & 63)); }
                else if (u < 0x10000) { raw[n++] = (char)(0xe0 | u >> 12); raw[n++] = (char)(0x80 | (u >> 6 & 63)); raw[n++] = (char)(0x80 | (u & 63)); }
                else { raw[n++] = (char)(0xf0 | u >> 18); raw[n++] = (char)(0x80 | (u >> 12 & 63)); raw[n++] = (char)(0x80 | (u >> 6 & 63)); raw[n++] = (char)(0x80 | (u & 63)); }
                break;
            }
            default: raw[n++] = *q++; break;   // \" \\ \/
        }
    }
    raw[n] = 0;
    // the release text is in English, then "# Português": the part in the interface's language (the other one, a "---" and the link between them left out)
    char *body = raw, *pt = strstr(raw, "\n# Portugu");
    if (pt) {
        if (ui_lang) { *pt = 0; char *rule = strstr(raw, "\n---"); if (rule) *rule = 0; }
        else { body = strchr(pt + 1, '\n'); body = body ? body + 1 : pt + 1; }
    }
    size_t o = 0; int blank = 1, fence = 0;
    for (char *sv = NULL, *ln = strtok_r(body, "\n", &sv); ln; ln = strtok_r(NULL, "\n", &sv)) {
        while (*ln == ' ') ln++;
        if (!strncmp(ln, "```", 3)) { fence = !fence; continue; }   // a code block (the checksums): not for this window
        if (fence || !strncmp(ln, "SHA-256", 7) || (strstr(ln, "English") && strstr(ln, "Portugu"))) continue;
        char t[1200]; size_t k = 0; int head = 0;
        if (*ln == '#') { while (*ln == '#') ln++; while (*ln == ' ') ln++; head = 1; }
        else if ((ln[0] == '-' || ln[0] == '*') && ln[1] == ' ') { k += (size_t)snprintf(t, sizeof t, "•  "); ln += 2; }
        for (const char *c = ln; *c && k + 4 < sizeof t; c++) {
            if (!strncmp(c, "→", 3)) { memcpy(t + k, "›", 3); k += 3; c += 2; continue; }   // the menus' font has no arrow
            if ((c[0] == '*' && c[1] == '*') || (c[0] == '_' && c[1] == '_')) { c++; continue; }
            if (*c == '`') continue;
            if (*c == '[') { const char *e = strstr(c, "]("); const char *z = e ? strchr(e, ')') : NULL; if (e && z) { k += (size_t)snprintf(t + k, sizeof t - k, "%.*s", (int)(e - c - 1), c + 1); c = z; continue; } }
            t[k++] = *c;
        }
        t[k] = 0;
        if (!k) { if (!blank && o + 2 < sizeof upd.notes) { upd.notes[o++] = '\n'; blank = 1; } continue; }
        o += (size_t)snprintf(upd.notes + o, sizeof upd.notes - o, "%s%s\n", head ? "\x01" : "", t); blank = 0;
        if (o >= sizeof upd.notes - 1) break;
    }
    while (o && upd.notes[o - 1] == '\n') upd.notes[--o] = 0;
}
static void notes_open(void) { notes_on = 1; notes_top = 0; cache_clear(); }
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
    notes_body(upd.buf);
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
    if (upd.st == UP_AVAIL && upd.quiet) notes_open();   // what's new, in a window: A updates, B closes
}
static void upd_tools(void);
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
            unlink(upd.part); upd.st = UP_ERR; snprintf(upd.err, sizeof upd.err, "%s", L("o download falhou", "the download failed"));
            say_err(L("O download da versão nova falhou. Tente de novo em Configurações › Aplicativo.", "The new version's download failed. Try again in Settings › App.")); return;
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
    if (bld.active || qactive) { say_warn(L("Espere a instalação terminar", "Wait for the installation to finish")); return; }
    if (upd_tools_inside()) {
        cache_clear(); run_installer_ui(); if (tools_ok()) tools_heal(); cache_clear();
        if (tools_ok()) { char p[1300]; snprintf(p, sizeof p, "%s/tools.tag", g_app); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", upd.tag); fclose(f); } upd.st = UP_LATEST; status_start(); }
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
        case UP_IDLE: snprintf(v, n, "%s", NXB_VERSION); break;
        case UP_CHECK: snprintf(v, n, "%s", L("verificando...", "checking...")); break;
        case UP_LATEST: snprintf(v, n, "%s, %s", NXB_VERSION, L("em dia", "up to date")); *c = U_OK; break;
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
            if (!notes_on) { notes_open(); break; }   // what's new first; its A comes back here
            notes_on = 0;
            if (!getenv("APPIMAGE")) { char s[200]; snprintf(s, sizeof s, "%s %s %s", L("Instalação de desenvolvimento: atualize pelo git (", "Development install: update with git ("), upd.tag, ")"); say(s); break; }
            if (!upd.app_url[0]) { say_err(L("A versão nova não tem o AppImage", "The new version has no AppImage")); break; }
            upd_download();   // the window asked already
            break;
        case UP_TOOLS: { static char q[200];
            if (upd_tools_inside()) snprintf(q, sizeof q, "%s %s?", L("Instalar as ferramentas de build", "Install the build tools"), upd.tag);
            else snprintf(q, sizeof q, "%s %s (%lld MB)?", L("Baixar as ferramentas de build", "Download the build tools"), upd.tag, upd.tools_size >> 20);
            ask(q, upd_tools); break; }
        case UP_READY: ask(L("Reiniciar o Peanuts agora?", "Restart Peanuts now?"), upd_restart); break;
        default: upd_check(0); break;
    }
}
enum { SC_LIBRARY, SC_GAMES, SC_CONTROLS, SC_INSTALL, SC_APP, SC_N };
static const int SC_ITEMS[SC_N][18] = {
    {S_GAMES, S_ADDONS, S_DEST, S_SPACE, S_VIEW, S_ORDER, S_STEAMALL, S_AUTOSAVE, -1},
    {SH_PICTURE, S_DEF + D_RES, S_DEF + D_UP, S_DEF + D_SHARP, S_DEF + D_CRT, S_DEF + D_QUAL, S_DEF + D_BORDERS, SH_PERF, S_DEF + D_FPS, S_DEF + D_HUD, SH_SOUND, S_DEF + D_VOL, S_DEF + D_LANG, S_DEF + D_LANG2, S_DEF + D_MENU, -1},
    {S_PADMAP, S_ICONS, S_RUMBLE, S_RGAIN, S_MOTION, S_INV, S_SENS, -1},
    {S_KEYS, S_KITS, S_TOOLS, S_LOG, -1},
    {S_THEME, S_SCALE, S_DETAIL, S_LANG, S_UPDATE, S_WIZ, S_QUIT, -1},
};
static int set_cat, set_it[18], set_ni;   // the open subject, and its rows
static int set_def(int i) { return i >= S_DEF && i < S_DEF + NDEF ? i - S_DEF : -1; }
static int set_head(int i) { return i >= SH_PICTURE; }
static int set_at(void) {   // the subject's rows now (Sharpness only with FSR), the focus on one that is not a heading; returns the row under it
    set_ni = 0;
    for (int k = 0; k < 18 && SC_ITEMS[set_cat][k] >= 0; k++) if (SC_ITEMS[set_cat][k] != S_DEF + D_SHARP || !strcmp(def_val[D_UP], "DM_VK_FSR")) set_it[set_ni++] = SC_ITEMS[set_cat][k];
    if (set_sel >= set_ni) set_sel = set_ni - 1; if (set_sel < 0) set_sel = 0;
    while (set_sel < set_ni - 1 && set_head(set_it[set_sel])) set_sel++;
    return set_it[set_sel];
}
static void set_move(int d) { int k = set_sel + d; while (k >= 0 && k < set_ni && set_head(set_it[k])) k += d; if (k >= 0 && k < set_ni) set_sel = k; }
// the buttons' drawing in the games, as one choice (ctl_icons, ctl_xbox)
static int icons_cur(void) { return !strcmp(ctl_icons, "xbox") ? 2 : !strcmp(ctl_icons, "ps") ? 3 : ctl_xbox ? 1 : 0; }
static const opt_t ICONS = {"", "", "", ICON_CHOICES, "", "", 0};
static const char *icons_name(int k) { static char lb[4][80]; char v[600]; opt_choice(&ICONS, k, lb[k & 3], sizeof lb[0], v, sizeof v); return lb[k & 3]; }
static const char *sc_name(int c) {
    switch (c) {
        case SC_LIBRARY: return L("Biblioteca", "Library");
        case SC_GAMES: return L("Jogos", "Games");
        case SC_CONTROLS: return L("Controles", "Controls");
        case SC_INSTALL: return L("Instalação", "Installation");
        default: return L("Aplicativo", "App");
    }
}
// what a row does, under the list
static const char *set_help(int i) {
    int k = set_def(i);
    if (k == D_LANG) return L("O idioma em que os jogos começam. Igual ao do Peanuts acompanha o idioma do app.", "The language the games start in. Same as Peanuts follows the app's language.");
    if (k == D_LANG2) return L("O idioma quando o jogo não tem o escolhido. Sem este também, vale o do próprio jogo.", "The language when a game does not have the one chosen. Without this one too, the game's own.");
    if (k == D_FPS) return L("Automático usa o que é melhor para cada jogo. Um jogo que não aceita o valor escolhido fica no automático.", "Auto uses what is best for each game. A game that does not take the value chosen stays on auto.");
    if (k >= 0) return ui_lang ? def_opt(k)->help_en : def_opt(k)->help_pt;
    switch (i) {
        case S_LANG: return L("O idioma do Peanuts e do menu dentro do jogo.", "The language of Peanuts and of the in-game menu.");
        case S_THEME: return L("As cores do app. Mudam na hora.", "The app's colours. They change at once.");
        case S_SCALE: return L("De 80% a 150%. As linhas crescem junto com as letras.", "From 80% to 150%. The rows grow with the letters.");
        case S_VIEW: return L("Como a biblioteca mostra os jogos (Y na biblioteca também muda).", "How the library shows the games (Y in the library changes it too).");
        case S_ORDER: return L("A ordem dos jogos na biblioteca.", "The order of the games in the library.");
        case S_WIZ: return L("Refaz a configuração inicial: pastas, chaves, controle e configuração dos jogos.", "Runs the first-time setup again: folders, keys, controller and game settings.");
        case S_QUIT: return L("Fecha o Peanuts.", "Closes Peanuts.");
        case S_STEAMALL: return L("Põe todos os jogos na Steam como atalho. Os que já estão lá ficam como estão.", "Adds every game to Steam as a shortcut. The ones already there stay as they are.");
        case S_DETAIL: return L("Quanto cada tela mostra: a biblioteca, a página do jogo e a instalação.", "How much each page shows: the library, a game's page and the installation.");
        case S_AUTOSAVE: return L("Guarda uma cópia do save ao fechar cada jogo (as 5 últimas ficam).", "Keeps a copy of the save each time a game closes (the last 5 stay).");
        case S_GAMES: return L("Onde estão os seus .nsp / .xci. As subpastas também são lidas.", "Where your .nsp / .xci are. Subfolders are read too.");
        case S_ADDONS: return L("Updates e DLCs, se estiverem em outra pasta.", "Updates and DLC, when they are in another folder.");
        case S_KITS: return L("Baixa sozinho o kit (o perfil, uns 400 KB) dos jogos da sua pasta que o app ainda não traz. Os kits são do projeto Peanuts Kits, assinados, e saem do GitHub.", "Downloads by itself the kit (the profile, some 400 KB) of the games in your folder that the app does not bring yet. The kits are the Peanuts Kits project's, signed, from GitHub.");
        case S_KEYS: return L("As chaves do seu console. Ficam só neste aparelho.", "Your console's keys. They stay on this device.");
        case S_DEST: return L("Onde cada jogo instalado fica (uma pasta por jogo).", "Where each installed game goes (a folder per game).");
        case S_SPACE: return L("Quanto os jogos instalados ocupam e quanto resta no destino.", "How much the installed games take and how much is left at the destination.");
        case S_TOOLS: return L("O que instala os jogos. A instala de novo se faltar algo.", "What installs the games. A installs them again if something is missing.");
        case S_LOG: return L("O que aconteceu na última instalação, linha a linha.", "What happened in the last install, line by line.");
        case S_RUMBLE: return L("A vibração do jogo no controle. Vale para todos os jogos; a página do jogo pode mudar só nele.", "The game's rumble on the controller. For every game; a game's page can change it for that game.");
        case S_SENS: return L("Quanto a mira anda quando você gira o controle (no próximo início do jogo).", "How far the aim goes when you turn the controller (from the game's next start).");
        case S_RGAIN: return L("A força da vibração (no próximo início do jogo).", "How strong the rumble is (from the game's next start).");
        case S_MOTION: return L("O giroscópio do controle, quando ele tem um (DualSense, Switch Pro, o modo DualSense do console). Sem sensor, o jogo segue sem.", "The controller's gyro, when it has one (DualSense, Switch Pro, the handheld's DualSense mode). Without a sensor the game goes on without.");
        case S_INV: return L("Troca o sentido do giro. Horizontal: mirar para a esquerda vira direita. Vertical: para cima vira para baixo.", "Turns the motion the other way. Horizontal: aiming left becomes right. Vertical: up becomes down.");
        case S_PADMAP: return L("Qual botão confirma. Dá também para escolher botão por botão.", "Which button confirms. You can also pick button by button.");
        case S_UPDATE: return L("Procura a versão nova do Peanuts no GitHub. Ela é baixada e o app reinicia; o arquivo antigo fica guardado como .prev.", "Looks for a new Peanuts on GitHub (the peanuts-native-arm releases). In the AppImage it is downloaded and the app restarts; the old file stays as .prev.");
        case S_ICONS: return L("O desenho e as letras dos botões dentro dos jogos. A página do jogo pode mudar só nele.", "How the games draw the buttons, and their letters. A game's page can change it for that game.");
        default: return "";
    }
}
// the installed games' size and the free space at the destination, counted now and then (walking every folder is slow)
static void space_text(char *o, size_t n) {
    static uint32_t at; static long long used, fr; static int ng = -1;
    if (ng != ngames || !at || sdl.GetTicks() - at > 60000) {
        at = sdl.GetTicks(); ng = ngames; used = 0;
        for (int i = 0; i < ngames; i++) if (games[i].dir[0]) used += dir_bytes(games[i].dir, 0);
        struct statvfs fs; fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0;
    }
    char a[40], b[40]; size_text(used, a, sizeof a); size_text(fr, b, sizeof b);
    snprintf(o, n, ngames == 1 ? L("%s em %d jogo  ·  %s livres", "%s in %d game  ·  %s free") : L("%s em %d jogos  ·  %s livres", "%s in %d games  ·  %s free"), a, ngames, b);
}
static const char *inv_name(int k) { return k == 0 ? L("Não", "Off") : k == 1 ? "Horizontal" : k == 2 ? "Vertical" : L("Os dois", "Both"); }
static void set_row(int i, const char **plab, const char **pval, char *v, size_t vn, SDL_Color *pvc) {   // a settings row: its name, its value, the value's colour
    const char *lab = "", *val = ""; SDL_Color vc = U_DIM; v[0] = 0; int d = set_def(i);
    if (d >= 0) {   // a default of the games: the option's own words
        def_label(d, def_val[d], v, vn); *plab = d == D_LANG ? L("Idioma dos jogos", "Games' language") : ui_lang ? def_opt(d)->en : def_opt(d)->pt; *pval = v; *pvc = strcmp(def_val[d], DEF_FACT[d]) ? U_ACC : U_DIM; return;
    }
    switch (i) {
        case S_LANG: lab = L("Idioma do Peanuts", "Peanuts language"); val = ui_lang ? "English" : "Português"; break;
        case S_THEME: lab = L("Cores", "Colours"); val = ui_lang ? THEMES[ui_theme].en : THEMES[ui_theme].pt; break;
        case S_SCALE: lab = L("Tamanho do texto", "Text size"); snprintf(v, vn, "%d%%", ui_scale); val = v; break;
        case S_VIEW: lab = L("Vista da biblioteca", "Library view"); val = lib_view_r == 0 ? L("Carrossel", "Carousel") : lib_view_r == 1 ? L("Grade", "Grid") : L("Lista", "List"); break;
        case S_DETAIL: lab = L("Detalhes na tela", "Detail on screen"); val = ui_detail ? L("Mais", "More") : L("Menos", "Less"); break;
        case S_ORDER: lab = L("Ordem da biblioteca", "Library order"); val = order_name(lib_order); break;
        case S_STEAMALL: { int have = 0, m = steam_todo(&have); lab = L("Todos os jogos na Steam", "Every game in Steam");
            snprintf(v, vn, m ? L("%d para adicionar", "%d to add") : L("Todos já estão lá", "All there already"), m); val = v; vc = m ? U_ACC : U_OK; break; }
        case S_AUTOSAVE: lab = L("Cópia automática do save", "Automatic save copy"); val = auto_saves ? L("Sim", "On") : L("Não", "Off"); if (auto_saves) vc = U_OK; break;
        case S_SPACE: lab = L("Espaço usado", "Space used"); space_text(v, vn); val = v; break;
        case S_GAMES: lab = L("Pasta dos jogos", "Games folder"); val = cfg_path(0, games_dir); break;
        case S_ADDONS: lab = L("Updates e DLCs", "Updates and DLC"); val = cfg_path(2, addons_dir)[0] ? cfg_path(2, addons_dir) : L("A mesma dos jogos", "The games folder"); break;
        case S_KITS: lab = L("Kits de jogos novos", "Kits for new games"); val = gk_on ? L("Sim", "On") : L("Não", "Off"); if (gk_on) vc = U_OK; break;
        case S_KEYS: lab = "prod.keys"; val = keys_path; if (!is_file(keys_path)) vc = U_BAD; break;
        case S_DEST: lab = L("Onde instalar os jogos", "Where games are installed"); val = cfg_path(1, builds_dir); break;
        case S_UPDATE: lab = L("Atualizações do app", "App updates"); upd_value(v, vn, &vc); val = v; break;
        case S_TOOLS: lab = L("Ferramentas de build", "Build tools"); val = tools_ok() ? "OK" : L("Faltam", "Missing"); vc = tools_ok() ? U_OK : U_BAD; break;
        case S_LOG: lab = L("Log da última instalação", "Last installation log"); val = bld.err[0] ? L("com erro", "with an error") : ""; if (bld.err[0]) vc = U_BAD; break;
        case S_WIZ: lab = L("Assistente inicial", "First-run wizard"); val = L("refazer", "run again"); break;
        case S_QUIT: lab = L("Sair do Peanuts", "Quit Peanuts"); break;
        case S_RUMBLE: lab = L("Vibração", "Rumble"); val = ctl_rumble ? L("Sim", "On") : L("Não", "Off"); break;
        case S_RGAIN: lab = L("Força da vibração", "Rumble strength"); snprintf(v, vn, "%d%%", ctl_rumble_gain); val = v; if (!ctl_rumble) vc = U_FAINT; break;
        case S_MOTION: lab = L("Giroscópio", "Gyro"); val = ctl_motion ? L("Quando houver", "When there is one") : L("Não", "Off"); break;
        case S_INV: lab = L("Inverter giroscópio", "Invert gyro"); val = inv_name(ctl_inv_h | ctl_inv_v << 1); if (!ctl_motion) vc = U_FAINT; else if (ctl_inv_h || ctl_inv_v) vc = U_ACC; break;
        case S_SENS: lab = L("Sensibilidade do giroscópio", "Gyro sensitivity"); snprintf(v, vn, "%d%%", ctl_sens); val = v; if (!ctl_motion) vc = U_FAINT; else if (ctl_sens != 100) vc = U_ACC; break;
        case S_ICONS: lab = L("Ícones dos botões", "Button icons"); val = icons_name(icons_cur()); break;
        case S_PADMAP: lab = L("Mapear botões", "Button mapping"); val = pm_kind_label(pm_kind(ctl_padmap)); break;
    }
    *plab = lab; *pval = val; *pvc = vc;
}
static void ell_end(int fi, const char *s, int maxw, char *o, size_t n) {   // s cut at its end with "…" to fit maxw
    snprintf(o, n, "%s", s); if (maxw <= 0 || text_w(fi, o) <= maxw) return;
    size_t lo = 0, hi = strlen(s);   // the longest cut that fits, by halves: measuring text is what costs here
    while (lo + 1 < hi) { size_t k = (lo + hi) / 2, q = k; while (q > 0 && ((unsigned char)s[q] & 0xC0) == 0x80) q--; snprintf(o, n, "%.*s…", (int)q, s); if (text_w(fi, o) <= maxw) lo = k; else hi = k; }
    while (lo > 0 && ((unsigned char)s[lo] & 0xC0) == 0x80) lo--;
    snprintf(o, n, "%.*s…", (int)lo, s);
}
static void ell_mid_at(const char *s, size_t len, size_t keep, char *o, size_t n) {
    size_t a = keep * 2 / 5, b = len - (keep - a);
    while (a > 0 && ((unsigned char)s[a] & 0xC0) == 0x80) a--;
    while (b < len && ((unsigned char)s[b] & 0xC0) == 0x80) b++;
    snprintf(o, n, "%.*s…%s", (int)a, s, s + b);
}
static void ell_mid(int fi, const char *s, int maxw, char *o, size_t n) {   // a path cut in its middle: "/home/user/…/keys/prod.keys"
    snprintf(o, n, "%s", s); if (maxw <= 0 || text_w(fi, o) <= maxw) return;
    size_t len = strlen(s), lo = 4, hi = len;
    while (lo + 1 < hi) { size_t k = (lo + hi) / 2; ell_mid_at(s, len, k, o, n); if (text_w(fi, o) <= maxw) lo = k; else hi = k; }
    ell_mid_at(s, len, lo, o, n);
}
static int path_wrap(int x, int top, int fi, const char *s, SDL_Color c, int maxw, int maxl) {   // a path over lines, broken after a "/" when it can
    int nl = 0; const char *p = s; char line[600];
    while (*p && nl < maxl) {
        size_t n = strlen(p), best = 0, slash = 0;
        for (size_t k = 1; k <= n && k < sizeof line; k++) {
            if (k < n && ((unsigned char)p[k] & 0xC0) == 0x80) continue;
            snprintf(line, sizeof line, "%.*s", (int)k, p);
            if (text_w(fi, line) > maxw) break;
            best = k; if (p[k - 1] == '/') slash = k;
        }
        if (!best) best = 1;
        if (best < n && slash > best / 2) best = slash;
        if (nl == maxl - 1 && best < n) { char o[600]; ell_end(fi, p, maxw, o, sizeof o); textt(x, top + nl * lh(fi), fi, o, c, 0); return (nl + 1) * lh(fi); }
        snprintf(line, sizeof line, "%.*s", (int)best, p); textt(x, top + nl * lh(fi), fi, line, c, 0);
        p += best; nl++;
    }
    return nl * lh(fi);
}
static void sc_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {   // the subjects' icons
    switch (k) {
        case SC_LIBRARY: kit_icon(KI_TILES, cx, cy, s, c, bg); break;
        case SC_GAMES: gc_icon(GC_GAME, cx, cy, s, c, bg); break;
        case SC_INSTALL: kit_icon(KI_DOWN, cx, cy, s, c, bg); break;
        case SC_CONTROLS: gc_icon(GC_CONTROLS, cx, cy, s, c, bg); break;
        default: gc_icon(GC_ADV, cx, cy, s, c, bg); break;
    }
}
static int set_is_path(int i) { return i == S_GAMES || i == S_ADDONS || i == S_KEYS || i == S_DEST; }
static int *set_switch(int i) {   // the rows that are only on or off
    switch (i) { case S_AUTOSAVE: return &auto_saves; case S_KITS: return &gk_on; case S_RUMBLE: return &ctl_rumble; case S_MOTION: return &ctl_motion; }
    return NULL;
}
// a row's choices, as the panel lists them: how many (0: it has none, it is an action, a slider or a fact), which one is on, each one's words, and picking one
static int set_n(int i) {
    if (set_switch(i)) return 2;
    if (set_def(i) >= 0) { int n = 0; char lb[200], v[600]; while (opt_choice(def_opt(set_def(i)), n, lb, sizeof lb, v, sizeof v) == 0) n++; return n; }
    switch (i) {
        case S_LANG: case S_DETAIL: return 2;
        case S_ICONS: case S_INV: return 4;
        case S_THEME: return NTHEMES; case S_VIEW: return 3; case S_ORDER: return 4;
        case S_PADMAP: return PRE_N + 1;
        case S_DEST: if (!dest_n) dest_scan(); return dest_n;
    }
    return 0;
}
static int set_cur(int i) {
    if (set_switch(i)) return !*set_switch(i);
    if (set_def(i) >= 0) { char lb[200], v[600]; for (int k = 0; opt_choice(def_opt(set_def(i)), k, lb, sizeof lb, v, sizeof v) == 0; k++) if (!strcmp(v, def_val[set_def(i)])) return k; return -1; }
    switch (i) {
        case S_LANG: return ui_lang; case S_DETAIL: return ui_detail;
        case S_ICONS: return icons_cur(); case S_INV: return ctl_inv_h | ctl_inv_v << 1;
        case S_THEME: return ui_theme; case S_VIEW: return lib_view_r; case S_ORDER: return lib_order;
        case S_PADMAP: { int k = pm_kind(ctl_padmap); return k < PRE_N ? k : PRE_N; }
        case S_DEST: for (int k = 0; k < dest_n; k++) if (dest_path[k][0] && !strcmp(dest_path[k], builds_dir)) return k; return -1;
    }
    return -1;
}
static void set_choice(int i, int k, char *o, size_t n, const char **sub) {
    *sub = "";
    if (set_switch(i)) { snprintf(o, n, "%s", k ? L("Desligado", "Off") : L("Ligado", "On")); return; }
    if (set_def(i) >= 0) { char v[600]; opt_choice(def_opt(set_def(i)), k, o, n, v, sizeof v); if (set_def(i) == D_LANG && !k) *sub = ui_lang ? "English (US)" : "Português (BR)"; return; }
    switch (i) {
        case S_LANG: snprintf(o, n, "%s", k ? "English" : "Português"); break;
        case S_DETAIL: snprintf(o, n, "%s", k ? L("Mais", "More") : L("Menos", "Less"));
            *sub = k ? L("Mostra mods, saves, versões e outros dados", "Shows mods, saves, versions and other facts") : L("Só o principal, com mais espaço livre", "Only the essentials, with more room"); break;
        case S_ICONS: snprintf(o, n, "%s", icons_name(k)); break;
        case S_INV: snprintf(o, n, "%s", inv_name(k)); break;
        case S_THEME: snprintf(o, n, "%s", ui_lang ? THEMES[k].en : THEMES[k].pt); break;
        case S_VIEW: snprintf(o, n, "%s", k == 0 ? L("Carrossel", "Carousel") : k == 1 ? L("Grade", "Grid") : L("Lista", "List")); break;
        case S_ORDER: snprintf(o, n, "%s", order_name(k)); break;
        case S_PADMAP: if (k < PRE_N) { snprintf(o, n, "%s", pm_kind_label(k)); *sub = pm_preset_desc(k); } else { snprintf(o, n, "%s", L("Escolher os botões…", "Pick the buttons…")); *sub = L("Um por vez ou em sequência", "One at a time or in sequence"); } break;
        case S_DEST: snprintf(o, n, "%s", dest_label[k]); *sub = dest_path[k]; break;
    }
}
static void set_pick(int i, int k) {
    if (set_switch(i)) { *set_switch(i) = !k; save_config(); return; }
    if (set_def(i) >= 0) {
        char lb[200], v[600]; if (opt_choice(def_opt(set_def(i)), k, lb, sizeof lb, v, sizeof v) == 0) snprintf(def_val[set_def(i)], sizeof def_val[0], "%s", v);
        save_config(); cache_clear(); return;
    }
    switch (i) {
        case S_LANG: ui_lang = k; dest_n = 0; break;
        case S_DETAIL: ui_detail = k; break;
        case S_ICONS: snprintf(ctl_icons, sizeof ctl_icons, "%s", k == 2 ? "xbox" : k == 3 ? "ps" : ""); ctl_xbox = k == 1; break;
        case S_INV: ctl_inv_h = k & 1; ctl_inv_v = k >> 1; break;
        case S_THEME: ui_theme = k; theme_apply(); break;
        case S_VIEW: lib_view_r = k; break;
        case S_ORDER: lib_order = k; save_config(); scan_library(); break;
        case S_PADMAP: if (k < PRE_N) { memcpy(pm_cur, PM_PRESET[k], sizeof pm_cur); pm_store(pm_cur); } else { pm_parse(ctl_padmap, pm_cur); pm_sel = 0; go(SCR_PADMAP); } break;
        case S_DEST: dest_choose(k); return;
    }
    save_config(); cache_clear();
}
static const char *set_action(int i) {   // what A does on a row without choices: the button at the panel's foot
    switch (i) {
        case S_GAMES: case S_ADDONS: return L("Escolher a pasta", "Pick the folder");
        case S_KEYS: return L("Escolher o arquivo", "Pick the file");
        case S_STEAMALL: { int h = 0; return steam_todo(&h) ? L("Adicionar os que faltam", "Add the missing ones") : ""; }
        case S_TOOLS: return L("Instalar de novo", "Install again");
        case S_LOG: return L("Abrir o log", "Open the log");
        case S_WIZ: return L("Começar", "Start");
        case S_QUIT: return L("Fechar o Peanuts", "Close Peanuts");
        case S_UPDATE: switch (upd.st) { case UP_AVAIL: return L("Ver a versão nova", "See the new version"); case UP_TOOLS: return L("Instalar as ferramentas", "Install the tools"); case UP_READY: return L("Reiniciar o Peanuts", "Restart Peanuts"); default: return L("Procurar agora", "Check now"); }
    }
    return "";
}
static void set_slider(int x, int top, int w, int val, int lo, int hi, int step, int letters) {   // a slider; letters: a small and a large "A" outside its ends
    int a0 = letters ? text_w(F_TINY, "A") + 28 : 0, a1 = letters ? text_w(F_ROW, "A") + 28 : 0;
    int sx = x + a0, sw = w - a0 - a1, cy = top + 20, kx = sx + (val - lo) * sw / (hi - lo);
    rrect(sx, cy - 4, sw, 8, 4, U_CARD2);
    rrect(sx, cy - 4, kx - sx, 8, 4, U_ACC);
    for (int st = lo; st <= hi; st += step) circle(sx + (st - lo) * sw / (hi - lo), cy, 3, st <= val ? U_ACC : U_FAINT);
    circle(kx, cy, 15, U_TEXT);
    if (letters) { textt(x, cy - lh(F_TINY) / 2, F_TINY, "A", U_FAINT, 0); textt(sx + sw + 28, cy - lh(F_ROW) / 2, F_ROW, "A", U_FAINT, 0); }
}
static int set_pane, set_ch;   // the focus on the rows (0) or on the open row's choices (1), and the choice under it
static void set_subject(int c) { set_cat = (c + SC_N) % SC_N; set_sel = 0; set_pane = 0; dest_n = 0; cache_clear(); }
static void tap_setch(int k) { set_ch = k; set_pane = 0; set_pick(set_at(), k); }
static void set_swatches(int x, int cy, const theme_t *th) {   // a colour scheme, in three dots
    uint32_t c3[3] = {th->bg, th->card, th->banana};
    for (int q = 0; q < 3; q++) { circle(x + 12 + q * 28, cy, 12, alpha(U_TEXT, 120)); circle(x + 12 + q * 28, cy, 10, hexc(c3[q])); }
}
static void scr_settings(void) {
    fill(0, 0, DW, DH, U_BG);
    kit_panel(104); header(2);
    int y = kit_strip(118, SC_N, set_cat, sc_icon, set_subject, NULL), foot = kit_foot() - 20;
    y = kit_title(y, sc_icon, set_cat, sc_name(set_cat), "");
    int i = set_at(), n = set_ni, h[18], rh = kit_rh(); for (int k = 0; k < n; k++) h[k] = set_head(set_it[k]) ? lh(F_SMALL) + 12 : rh;
    int top = kit_vfirst(h, n, set_sel, foot - y), ry = y, k = top; if (top == 1 && set_head(set_it[0])) top = k = 0;
    char v[1300], vb[1400]; const char *lab, *val; SDL_Color vc;
    for (; k < n && ry + h[k] <= foot; ry += h[k] + KG, k++) {
        int q = set_it[k], st = k == set_sel ? (set_pane ? 2 : 1) : 0;
        if (set_head(q)) { textt(KX + 6, ry + 8, F_SMALL, q == SH_PICTURE ? L("Imagem", "Picture") : q == SH_PERF ? L("Desempenho", "Performance") : L("Som, idioma e menu", "Sound, language and menu"), U_ACC, KW); continue; }
        set_row(q, &lab, &val, v, sizeof v, &vc);
        hit_sel(KX, ry, KW, rh, &set_sel, k, HP_A, HF_TAP2);
        if (set_switch(q)) { kit_row(KX, KW, ry, rh, st, 28, lab, U_TEXT, "", U_DIM, *set_switch(q) ? KR_ON : KR_OFF); continue; }
        int slider = q == S_SCALE || q == S_RGAIN || q == S_SENS, kind = (set_n(q) && q != S_DEST) || slider ? KR_ARROWS : KR_SMALL;
        if (set_is_path(q)) { ell_mid(F_SMALL, val, KW - 28 - text_w(F_ROW, lab) - 90, vb, sizeof vb); val = vb; }
        kit_row(KX, KW, ry, rh, st, 28, lab, q == S_QUIT ? U_BAD : U_TEXT, val, vc, kind);
        if (q == S_THEME) set_swatches(KX + KW - 28 - text_w(F_ROW, val) - 106 - (st == 1 ? 72 : 0), ry + rh / 2, &THEMES[ui_theme]);
    }
    kit_scroll(KX + KW + 14, y, foot - y, top, k - top, n);
    // the row under the focus: what it does, its choices or its action
    int x = KPX + 40, w = DW - KPX - 90, py = 130, nc = set_n(i), cur = set_cur(i); foot = kit_foot() - 26;
    set_row(i, &lab, &val, v, sizeof v, &vc);
    py += kit_head(x, py, w, lab, set_help(i), 6);
    int apply = set_def(i) >= 0 && ngames > 0;
    if (set_def(i) >= 0) {   // whom it is for, and the way to the games that are here
        if (apply) { hit_pad(x, foot - kit_bh(), w, kit_bh(), HP_X); kit_button(x, foot - kit_bh(), w, KB_PLAIN, 0, "X", L("Aplicar aos jogos…", "Apply to games…")); foot -= kit_bh() + 12; }
        foot -= lh(F_TINY); textt(x, foot, F_TINY, L("Vale para os jogos que você instalar.", "For the games you install from now on."), U_DIM, w); foot -= 14;
    }
    if (nc) {
        if (!set_pane) set_ch = cur < 0 ? 0 : cur;
        const char *sub; int subs = 0; for (int k = 0; k < nc; k++) { set_choice(i, k, vb, sizeof vb, &sub); if (sub[0]) subs = 1; }
        int ch = kit_ch(subs), cg = 8, cv = (foot - py + cg) / (ch + cg); if (cv < 1) cv = 1;
        int ct = kit_first(set_ch, nc, cv);
        for (int k = ct; k < nc && k < ct + cv; k++) {
            int cy = py + (k - ct) * (ch + cg); set_choice(i, k, vb, sizeof vb, &sub); char sb[300]; ell_mid(F_TINY, sub, w - 90, sb, sizeof sb);
            kit_choice(x, cy, w, ch, k == cur, set_pane && k == set_ch, vb, sb);
            if (i == S_THEME) set_swatches(x + w - 106, cy + ch / 2, &THEMES[k]);
            hit_fn(x, cy, w, ch, tap_setch, k, 0);
        }
        kit_scroll(x + w + 16, py, cv * (ch + cg) - cg, ct, cv, nc);
    } else if (i == S_SCALE || i == S_RGAIN || i == S_SENS) {
        int lo = i == S_SCALE ? 80 : 25, hi = i == S_SCALE ? 150 : i == S_SENS ? 300 : 200, st = i == S_SCALE ? 10 : 25, c = i == S_SCALE ? ui_scale : i == S_SENS ? ctl_sens : ctl_rumble_gain;
        py += 10; snprintf(vb, sizeof vb, "%d%%", c); textt(x + (w - text_w(F_TITLE, vb)) / 2, py, F_TITLE, vb, (i == S_RGAIN && !ctl_rumble) || (i == S_SENS && !ctl_motion) ? U_FAINT : U_TEXT, 0); py += lh(F_TITLE) + 14;
        set_slider(x, py, w, c, lo, hi, st, i == S_SCALE);
        hit_pad(x - 20, py - 20, w / 2 + 20, 90, HP_LEFT); hit_pad(x + w / 2, py - 20, w / 2 + 20, 90, HP_RIGHT);
    } else {
        if (set_is_path(i)) { py += path_wrap(x, py, F_SMALL, val, vc.r == U_BAD.r && vc.g == U_BAD.g ? U_BAD : U_TEXT, w, 4) + 8; if (i == S_KEYS && !is_file(keys_path)) textt(x, py, F_SMALL, L("Arquivo não encontrado.", "File not found."), U_BAD, w);
            int lk = i == S_GAMES ? 0 : i == S_DEST ? 1 : i == S_ADDONS ? 2 : -1;   // on a card that is out: what stands in for it (cfg_stand_in)
            if (lk >= 0 && strcmp(cfg_path(lk, lk == 0 ? games_dir : lk == 1 ? builds_dir : addons_dir), lk == 0 ? games_dir : lk == 1 ? builds_dir : addons_dir)) {
                char lt[1300]; const char *now = lk == 0 ? games_dir : lk == 1 ? builds_dir : L("a pasta dos jogos", "the games folder"); snprintf(lt, sizeof lt, L("Não está aí agora (cartão fora?). Por enquanto: %s", "Not there now (card out?). For now: %s"), now);
                text_wrap(x, py + font_shift[F_SMALL], F_SMALL, lt, U_WARN, w, lh(F_SMALL), 4);
            } }
        else if (i == S_SPACE) {
            for (int k = 0; k < ngames && k < MAXG; k++) if (py + lh(F_SMALL) + 8 <= foot && games[k].dir[0]) { un_sizes_tick(); pretty_name(games[k].name, vb, sizeof vb); char o[300], a[40]; ell_end(F_SMALL, vb, w - 180, o, sizeof o); if (un_bytes[k] >= 0) size_text(un_bytes[k], a, sizeof a); else snprintf(a, sizeof a, "…"); py += kit_fact(x, py, w, o, a, U_TEXT); }
        } else if (val[0]) text_wrap(x, py + font_shift[F_ROW], F_ROW, val, kit_same(vc, U_DIM) ? U_TEXT : vc, w, lh(F_ROW), 3);
        const char *act = set_action(i);
        if (act[0]) { hit_pad(x, foot - kit_bh(), w, kit_bh(), HP_A); kit_button(x, foot - kit_bh(), w, i == S_QUIT ? KB_BAD : KB_MAIN, 0, "A", act); }
    }
    if (set_pane) { const char *h[] = {"A", L("Escolher", "Choose"), "B", L("Voltar à lista", "Back to the list"), ""}; hints(h); }
    else if (set_switch(i)) { const char *h[] = {"A", L("Ligar ou desligar", "On or off"), "B", L("Início", "Home"), ""}; hints(h); }
    else if (apply) { const char *h[] = {"A", L("Ver opções", "See the choices"), "‹ ›", L("Mudar", "Change"), "X", L("Aplicar aos jogos", "Apply to games"), "B", L("Início", "Home"), ""}; hints(h); }
    else if (nc && i != S_DEST) { const char *h[] = {"A", L("Ver opções", "See the choices"), "‹ ›", L("Mudar", "Change"), "B", L("Início", "Home"), ""}; hints(h); }
    else if (i == S_SCALE || i == S_RGAIN || i == S_SENS) { const char *h[] = {"‹ ›", L("Ajustar", "Adjust"), "B", L("Início", "Home"), ""}; hints(h); }
    else if (nc || set_action(i)[0]) { const char *h[] = {"A", L("Escolher", "Select"), "B", L("Início", "Home"), ""}; hints(h); }
    else { const char *h[] = {"B", L("Início", "Home"), ""}; hints(h); }
}
static void ap_open(int k);
static void settings_handle(void) {
    if (press_lt()) { set_subject(set_cat - 1); return; }
    if (press_rt()) { set_subject(set_cat + 1); return; }
    int i = set_at(), nc = set_n(i);
    if (set_pane) {
        if (edge_up() && set_ch > 0) set_ch--;
        if (edge_down() && set_ch < nc - 1) set_ch++;
        if (press_a()) { set_pane = 0; set_pick(i, set_ch); return; }
        if (press_b() || edge_left() || !nc) set_pane = 0;
        return;
    }
    if (edge_up()) { set_move(-1); return; }
    if (edge_down()) { set_move(1); return; }
    if (press_b()) { go(SCR_LIB); return; }
    if (press_x() && set_def(i) >= 0 && ngames) { ap_open(set_def(i)); return; }
    int d = edge_right() ? 1 : edge_left() ? -1 : 0, a = press_a();
    if (set_switch(i)) { if (a || d) set_pick(i, *set_switch(i) ? 1 : 0); return; }
    if (nc) {
        if (a) { set_ch = set_cur(i) < 0 ? 0 : set_cur(i); set_pane = 1; return; }
        if (!d || i == S_DEST) return;
        int m = i == S_PADMAP ? PRE_N : nc, c = set_cur(i); if (c < 0 || c >= m) c = d > 0 ? m - 1 : 0;
        set_pick(i, (c + d + m) % m); return;
    }
    switch (i) {
        case S_SENS: if (d) { ctl_sens += 25 * d; if (ctl_sens < 25) ctl_sens = 25; if (ctl_sens > 300) ctl_sens = 300; save_config(); } break;
        case S_RGAIN: if (d) { ctl_rumble_gain += 25 * d; if (ctl_rumble_gain < 25) ctl_rumble_gain = 25; if (ctl_rumble_gain > 200) ctl_rumble_gain = 200; save_config(); } break;
        case S_SCALE: if (d) { int ns = ui_scale + 10 * d; if (ns < 80) ns = 80; if (ns > 150) ns = 150; if (ns != ui_scale) { ui_scale = ns; cache_clear(); fonts_open(); save_config(); } } break;
        case S_STEAMALL: if (a) steam_all(); break;
        case S_GAMES: if (a) pick_start(PICK_GAMES); break;
        case S_ADDONS: if (a) pick_start(PICK_ADDONS); break;
        case S_KEYS: if (a) pick_start(PICK_SKEYS); break;
        case S_UPDATE: if (a) upd_action(); break;
        case S_TOOLS: if (a) { cache_clear(); run_installer_ui(); if (tools_ok()) tools_heal(); cache_clear(); } break;
        case S_LOG: if (a) go(SCR_LOG); break;
        case S_WIZ: if (a) { wiz_step = 0; wiz_sel = ui_lang; ndu = 0; go(SCR_WIZARD); } break;
        case S_QUIT: if (a) ask_quit(); break;
    }
}
// ---------- Settings › Games › Apply to games (defaults.c): the games on the left, each with what it has and what it would get, marked or not; what to apply on the right
static int ap_sel, ap_pane, ap_pr;   // the game under the focus; the focus on the panel, and its row there (one option, all of them, the button)
static void ap_open(int k) { ap_k = k; ap_all = 0; ap_sel = ap_pane = ap_pr = 0; ap_scan(); go(SCR_APPLY); }
static void ap_scope(int all) { if (ap_all != all) { ap_all = all; ap_sel = 0; ap_scan(); } cache_clear(); }
static void ap_arrow(int x, int cy, int s, SDL_Color c) { fill(x, cy - 1, s, 3, c); for (int i = 0; i < s / 3; i++) { fill(x + s - i, cy - i, 2, 2, c); fill(x + s - i, cy + i, 2, 2, c); } }   // the font has none
static int ap_change(int x, int y, int fi, const char *a, const char *b, SDL_Color ca, SDL_Color cb, int maxw) {   // "720p → 1080p"; returns its width
    int aw = lh(fi) * 7 / 10, gap = lh(fi) / 3, wb = text_w(fi, b), ma = maxw - aw - 2 * gap - wb, wa = text_w(fi, a); if (wa > ma) wa = ma;
    textt(x, y, fi, a, ca, wa); ap_arrow(x + wa + gap, y + lh(fi) / 2, aw, cb); textt(x + wa + aw + 2 * gap, y, fi, b, cb, 0); return wa + aw + 2 * gap + wb;
}
static void ap_yes(void) {
    int n = ap_run(); char s[160]; snprintf(s, sizeof s, n == 1 ? L("Aplicado em %d jogo", "Applied to %d game") : L("Aplicado em %d jogos", "Applied to %d games"), n);
    gsum_reset(); cache_clear(); say_ok(s); go(SCR_SETTINGS);
}
static void ap_go(void) {
    int own, n = ap_marked(&own);
    if (!n) { say_warn(L("Marque pelo menos um jogo", "Mark at least one game")); return; }
    if (!own) { ap_yes(); return; }
    char q[260]; snprintf(q, sizeof q, own == 1 ? L("%d dos jogos marcados tem um ajuste seu. Trocar pelo que está em Jogos?", "%d of the marked games has a setting of yours. Replace it with what Games says?")
        : L("%d dos jogos marcados têm um ajuste seu. Trocar pelo que está em Jogos?", "%d of the marked games have a setting of yours. Replace it with what Games says?"), own);
    ask(q, ap_yes);
}
static void ap_mark(int i) { if (i >= 0 && i < napg && apg[i].n) apg[i].mark = !apg[i].mark; }
static void tap_apg(int i) { ap_pane = 0; ap_sel = i; ap_mark(i); }
static void tap_apr(int k) { ap_pane = 1; ap_pr = k; if (k < 2) ap_scope(k); else ap_go(); }
static int ap_all_on(void) { for (int i = 0; i < napg; i++) if (apg[i].n && !apg[i].mark) return 0; return 1; }
static void scr_apply(void) {
    fill(0, 0, DW, DH, U_BG); kit_panel(0);
    char s[200], nv[80], nm[256]; snprintf(s, sizeof s, napg == 1 ? L("%d jogo", "%d game") : L("%d jogos", "%d games"), napg);
    int y = kit_title(36, sc_icon, SC_GAMES, L("Aplicar aos jogos", "Apply to games"), s), foot = kit_foot() - 20;
    int rh = lh(F_ROW) + lh(F_TINY) + 24, vis = (foot - y + KG) / (rh + KG), top = kit_first(ap_sel, napg, vis); def_label(ap_k, def_val[ap_k], nv, sizeof nv);
    for (int i = top; i < napg && i < top + vis; i++) {
        const apg_t *a = &apg[i]; int ry = y + (i - top) * (rh + KG), st = i == ap_sel && !ap_pane ? 1 : i == ap_sel ? 2 : 0, can = a->n > 0, bx = KX + 24, bs = 34, by = ry + (rh - bs) / 2, tx = KX + 84, ty = ry + 11 + lh(F_ROW);
        SDL_Color bg = st == 1 ? U_SELFILL : st ? U_CARD2 : U_CARD, dim = st == 1 ? mixc(U_TEXT, U_SELFILL, 25) : U_DIM;
        kit_card(KX, KW, ry, rh, st); hit_fn(KX, ry, KW, rh, tap_apg, i, 0);
        if (can) {
            kit_box(bx, by, bs, bs, 9, 3, a->mark ? (st == 1 ? U_TEXT : U_ACC) : dim, a->mark ? (st == 1 ? U_TEXT : U_ACC) : bg);
            if (a->mark) { gc_line(bx + 8, by + 17, bx + 14, by + 24, 5, st == 1 ? U_SELFILL : U_BG); gc_line(bx + 14, by + 24, bx + 26, by + 10, 5, st == 1 ? U_SELFILL : U_BG); }
        }
        pretty_name(games[a->gi].name, nm, sizeof nm); textt(tx, ry + 11, F_ROW, nm, can ? U_TEXT : dim, KX + KW - 28 - tx);
        int w1;
        if (!a->takes) { snprintf(s, sizeof s, L("Não aceita %s", "Does not take %s"), nv); textt(tx, ty, F_TINY, s, dim, 0); continue; }
        if (!can) { textt(tx, ty, F_TINY, L("Já está assim", "Already so"), dim, 0); continue; }
        if (ap_all) { snprintf(s, sizeof s, a->n == 1 ? L("%d mudança", "%d change") : L("%d mudanças", "%d changes"), a->n); w1 = textt(tx, ty, F_TINY, s, dim, 0); }
        else { def_label(ap_k, a->from, s, sizeof s); w1 = ap_change(tx, ty, F_TINY, s, nv, dim, st == 1 ? U_TEXT : U_ACC, KW * 6 / 10); }
        if (a->own) { snprintf(s, sizeof s, "  ·  %s", L("seu ajuste", "your setting")); textt(tx + w1, ty, F_TINY, s, st == 1 ? U_TEXT : U_WARN, 0); }
    }
    kit_scroll(KX + KW + 14, y, vis * (rh + KG) - KG, top, vis, napg);
    // what to apply, how many games it changes, and the button
    int x = KPX + 40, w = DW - KPX - 90, py = 36, own, nm_ = ap_marked(&own), stay = napg - nm_; foot = kit_foot() - 26; const char *lab, *val; char v[300], c0[300]; SDL_Color vc;
    py += kit_head(x, py, w, L("O que aplicar", "What to apply"), "", 0);
    set_row(S_DEF + ap_k, &lab, &val, v, sizeof v, &vc); int ch = kit_ch(1);
    snprintf(c0, sizeof c0, L("Só %s", "%s alone"), lab); kit_choice(x, py, w, ch, !ap_all, ap_pane && ap_pr == 0, c0, val); hit_fn(x, py, w, ch, tap_apr, 0, 0); py += ch + 8;
    kit_choice(x, py, w, ch, ap_all, ap_pane && ap_pr == 1, L("Todas as opções", "Every option"), L("Tudo o que está em Jogos", "Everything in Games")); hit_fn(x, py, w, ch, tap_apr, 1, 0); py += ch + 24;
    snprintf(s, sizeof s, "%d", nm_); py += kit_fact(x, py, w, L("Vão mudar", "Will change"), s, nm_ ? U_ACC : U_TEXT);
    snprintf(s, sizeof s, "%d", stay); py += kit_fact(x, py, w, L("Ficam como estão", "Stay as they are"), s, U_TEXT);
    foot -= kit_bh(); if (!nm_) snprintf(s, sizeof s, "%s", L("Nenhum jogo marcado", "No game marked")); else snprintf(s, sizeof s, nm_ == 1 ? L("Aplicar em %d jogo", "Apply to %d game") : L("Aplicar em %d jogos", "Apply to %d games"), nm_);
    hit_fn(x, foot, w, kit_bh(), tap_apr, 2, 0); kit_button(x, foot, w, nm_ ? KB_MAIN : KB_OFF, ap_pane && ap_pr == 2, nm_ && !(ap_pane && ap_pr == 2) ? "Start" : NULL, s); foot -= 20;
    if (napg && ap_sel < napg && apg[ap_sel].n) {   // the game under the focus: its changes, one by one
        const apg_t *a = &apg[ap_sel]; if (ap_all || a->own) fill(x, py + 8, w, 1, U_LINE); py += 24;
        if (ap_all) {
            static int lg = -1, lk; static uint32_t at; static char fr[NDEF][40]; static int ow[NDEF];   // read once a game, not at every frame
            if (lg != a->gi || lk != ap_k || sdl.GetTicks() - at > 3000) { gf_load(games[a->gi].dir, games[a->gi].save); lg = a->gi; lk = ap_k; at = sdl.GetTicks(); for (int k = 0; k < NDEF; k++) { snprintf(fr[k], sizeof fr[0], "%s", gf_val(k)); ow[k] = gf_own(k); } }
            for (int k = 0; k < NDEF; k++) if (strcmp(fr[k], def_val[k]) && !(k == D_FPS && !fps_takes(games[a->gi].pack, def_val[k]))) {
                if (py + lh(F_TINY) > foot) break;
                char f1[80], t1[80]; def_label(k, fr[k], f1, sizeof f1); def_label(k, def_val[k], t1, sizeof t1); set_row(S_DEF + k, &lab, &val, v, sizeof v, &vc);
                int lw = w * 46 / 100; textt(x, py, F_TINY, lab, ow[k] ? U_WARN : U_DIM, lw); ap_change(x + lw + 12, py, F_TINY, f1, t1, U_DIM, U_TEXT, w - lw - 12); py += lh(F_TINY) + 8;
            }
        } else if (a->own && py + 3 * lh(F_SMALL) <= foot) text_wrap(x, py + font_shift[F_SMALL], F_SMALL, a->mark ? L("Este jogo tem um ajuste seu. Ele será trocado.", "This game has a setting of yours. It will be replaced.") : L("Este jogo tem um ajuste seu e fica como está. Marque se quiser trocar.", "This game has a setting of yours and stays as it is. Mark it to replace it."), U_DIM, w, lh(F_SMALL), 4);
    }
    if (ap_pane) { const char *h[] = {"A", L("Escolher", "Choose"), "Start", L("Aplicar", "Apply"), "B", L("Voltar à lista", "Back to the list"), ""}; hints(h); }
    else if (!napg || !apg[0].n) { const char *h[] = {"›", L("O que aplicar", "What to apply"), "B", L("Voltar", "Back"), ""}; hints(h); }   // nothing would change
    else { const char *h[] = {"A", L("Marcar", "Mark"), "X", ap_all_on() ? L("Desmarcar todos", "Unmark all") : L("Marcar todos", "Mark all"), "›", L("O que aplicar", "What to apply"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void apply_handle(void) {
    if (press_start()) { ap_go(); return; }
    if (ap_pane) {
        if (edge_up() && ap_pr > 0) ap_pr--;
        if (edge_down() && ap_pr < 2) ap_pr++;
        if (press_a()) { if (ap_pr < 2) ap_scope(ap_pr); else ap_go(); return; }
        if (press_b() || edge_left()) ap_pane = 0;
        return;
    }
    if (press_b()) { go(SCR_SETTINGS); return; }
    if (edge_up() && ap_sel > 0) ap_sel--;
    if (edge_down() && ap_sel < napg - 1) ap_sel++;
    if (edge_right()) { ap_pane = 1; ap_pr = ap_all; return; }
    if (press_a()) ap_mark(ap_sel);
    if (press_x()) { int on = !ap_all_on(); for (int i = 0; i < napg; i++) if (apg[i].n) apg[i].mark = on; }
}
static void glog_draw(void); static void glog_handle(void); static char glog_dir[700];   // extras.c: a game's log on this screen
static void scr_log(void) {
    if (glog_dir[0]) { glog_draw(); return; }
    fill(0, 0, DW, DH, U_BG);
    text(70, 36, F_TITLE, L("Log da instalação", "Installation log"), U_TEXT, 0);
    if (bld.err[0]) text(70, 104, F_SMALL, bld.err, U_BAD, DW - 140);
    draw_log_box(70, 150, DW - 140, DH - 290, 24);
    if (g_blog_path[0]) { char p[1400]; snprintf(p, sizeof p, "%s %s", L("Log completo:", "Full log:"), g_blog_path); text(70, DH - 132, F_TINY, p, U_DIM, DW - 140); }
    const char *h[] = {"X", L("Limpar", "Clear"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void log_handle(void) {
    if (glog_dir[0]) { glog_handle(); return; }
    if (press_b()) go(SCR_SETTINGS);
    if (press_x()) { bld.len = 0; bld.tail[0] = 0; bld.err[0] = 0; cache_clear(); }
}

#define WX 300
#define WW (DW - 600)
// ------------------------------------------------------------------ first-run wizard
// 0 language, 1 games folder, 2 updates / DLC folder, 3 keys, 4 where games go, 5 the controller, 6 how the games start (Settings › Games' main options), 7 summary.
// Run again (Settings), each step opens on what is set now, so A alone changes nothing
#define WIZ_N 8
static const int WIZ_DEF[] = {D_RES, D_UP, D_QUAL, D_FPS, D_HUD, D_LANG};
#define NWIZ_DEF ((int)(sizeof WIZ_DEF / sizeof *WIZ_DEF))
static int wiz_top;
static void wiz_card(const char *title, const char *sub) {
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, DH, U_HEAD, U_BG);
    text(70, 46, F_BIG, "Peanuts Native", U_TEXT, 0);
    text(70, 96, F_SMALL, L("Configuração inicial", "First-time setup"), U_DIM, 0);
    {   // the step bar: "Step 3 of 8" over its segments
        char sp[80]; snprintf(sp, sizeof sp, L("Passo %d de %d", "Step %d of %d"), wiz_step + 1, WIZ_N);
        int bw = 560, bx = DW - 70 - bw, sw = (bw - (WIZ_N - 1) * 8) / WIZ_N;
        text_right(DW - 70, 40, F_SMALL, sp, U_DIM);
        for (int i = 0; i < WIZ_N; i++) rrect(bx + i * (sw + 8), 86, sw, 8, 4, i < wiz_step ? U_OK : i == wiz_step ? U_ACC : U_CARD2);
    }
    rrect(WX - 60, 180, WW + 120, DH - 330, 30, U_CARD);
    text(WX, 220, F_TITLE, title, U_TEXT, WW);
    text(WX, 300, F_SMALL, sub, U_DIM, WW);
}
static int wiz_oh(void) { int h = lh(F_ROW) + lh(F_SMALL) + 24; return h > 96 ? h : 96; }
static void wiz_option(int i, const char *label, const char *detail, int good) {
    int x = WX, h = wiz_oh(), y = 380 + i * (h + 14), w = WW, on = i == wiz_sel, two = detail && detail[0], ty = y + (h - lh(F_ROW) - (two ? lh(F_SMALL) : 0)) / 2;
    hit_sel(x, y, w, h, &wiz_sel, i, HP_A, 0);
    rrect(x, y, w, h, 18, on ? U_SEL : U_CARD2);
    textt(x + 34, ty, F_ROW, label, U_TEXT, w - 140);
    if (two) textt(x + 34, ty + lh(F_ROW), F_SMALL, detail, on ? U_TEXT : good ? U_OK : U_DIM, w - 140);
}
static void wiz_tag(int i, const char *t) {   // a word at an option's right end: the one in use
    int h = wiz_oh(), y = 380 + i * (h + 14), tw = text_w(F_TINY, t) + 28, th = lh(F_TINY) + 10, x = WX + WW - 34 - tw, on = i == wiz_sel;
    rrect(x, y + (h - th) / 2, tw, th, th / 2, on ? U_TEXT : U_ACC); rrect(x + 2, y + (h - th) / 2 + 2, tw - 4, th - 4, th / 2 - 2, on ? U_SELFILL : U_CARD2);
    text(x + 14, y + (h - lh(F_TINY)) / 2, F_TINY, t, on ? U_TEXT : U_ACC, 0);
}
static void wiz_dest(void) {   // where games go: the places found, and the one in use when it is another
    du_build();
    for (int i = 0; i < ndu; i++) if (!strcmp(du_path[i], builds_dir)) return;
    if (!wizard_done) return;
    int n = ndu < 6 ? ndu : 5;
    memmove(du_path + 1, du_path, (size_t)n * sizeof du_path[0]); memmove(du_label + 1, du_label, (size_t)n * sizeof du_label[0]); ndu = n + 1;
    snprintf(du_path[0], sizeof du_path[0], "%s", builds_dir); snprintf(du_label[0], sizeof du_label[0], "%s", L("A pasta de agora", "The folder in use"));
    du_path[ndu - 1][0] = 0; snprintf(du_label[ndu - 1], sizeof du_label[0], "%s", L("Outra pasta…", "Another folder…"));
}
static int wiz_dn(void) { return ndu < 4 ? ndu : 4; }
static int wiz_di(int i) { return ndu > 4 && i == 3 ? ndu - 1 : i; }   // four at most: the last is always "Another folder…"
static int wiz_padn(void) { return pm_kind(ctl_padmap) < PRE_N ? 3 : 4; }   // Xbox, Nintendo, map in sequence; first of all the player's own map, when there is one
static void wiz_at(void) {   // the focus on what is set now
    wiz_sel = 0; wiz_top = 0;
    if (wiz_step == 0) wiz_sel = ui_lang;
    else if (wiz_step == 2) wiz_sel = addons_dir[0] != 0;
    else if (wiz_step == 4) { if (!ndu) wiz_dest(); for (int i = 0; i < wiz_dn(); i++) if (!strcmp(du_path[wiz_di(i)], builds_dir)) wiz_sel = i; }
    else if (wiz_step == 5) { int k = pm_kind(ctl_padmap); wiz_sel = k == PRE_NIN ? 1 : 0; }
}
static void wiz_go(int d) { wiz_step += d; ndu = 0; wiz_at(); cache_clear(); }
// step 6, the games' settings: a row each, the one under the focus open with its choices (‹ ›, or a tap) and what it does
static int wiz_dk(void) { return S_DEF + WIZ_DEF[wiz_sel < NWIZ_DEF ? wiz_sel : 0]; }
static void wiz_chip(int k) { set_pick(wiz_dk(), k); }
static void wiz_row_tap(int i) { wiz_sel = i; }
static void wiz_turn(int d) { int n = set_n(wiz_dk()), c = set_cur(wiz_dk()); if (n > 0) set_pick(wiz_dk(), ((c < 0 ? 0 : c + d) + n) % n); }
static int wiz_rh(void) { return lh(F_ROW) + 14; }   // the six fit at the usual text size; larger, the list scrolls
static const char *wiz_help(int i) { return WIZ_DEF[i] == D_FPS ? L("Automático usa o que é melhor para cada jogo.", "Auto uses what is best for each game.") : set_help(S_DEF + WIZ_DEF[i]); }
static int wiz_open_h(int i, int w) { return lh(F_SMALL) + 18 + 10 + wrap_count(F_SMALL, wiz_help(i), w - 56, 2) * lh(F_SMALL) + 12; }   // what the open row adds
static void wiz_games(void) {
    int x = WX, w = WW, y = 300 + lh(F_SMALL) + 16, end = DH - 164, rh = wiz_rh(), g = 8;
    if (wiz_sel < wiz_top) wiz_top = wiz_sel;
    while (wiz_top < wiz_sel && (wiz_sel - wiz_top + 1) * (rh + g) - g + wiz_open_h(wiz_sel, w) > end - y) wiz_top++;
    int y0 = y, i;
    for (i = wiz_top; i < NWIZ_DEF; i++) {
        int k = S_DEF + WIZ_DEF[i], on = i == wiz_sel, h = rh + (on ? wiz_open_h(i, w) : 0); if (y + h > end) break;
        const char *lab, *val; char v[700]; SDL_Color vc; set_row(k, &lab, &val, v, sizeof v, &vc);
        hit_fn(x, y, w, h, wiz_row_tap, i, 0);
        if (on) { rrect(x, y, w, h, 16, U_ACC); rrect(x + 3, y + 3, w - 6, h - 6, 13, U_CARD2); } else rrect(x, y, w, h, 16, U_CARD2);
        textt(x + 28, y + (rh - lh(F_ROW)) / 2, F_ROW, lab, U_TEXT, w / 2);
        if (!on) { char o[300]; ell_end(F_SMALL, val, w / 2 - 60, o, sizeof o); text_right(x + w - 28, y + (rh - lh(F_SMALL)) / 2, F_SMALL, o, strcmp(def_val[WIZ_DEF[i]], DEF_FACT[WIZ_DEF[i]]) ? U_ACC : U_DIM); }
        else {
            int n = set_n(k), c = set_cur(k), cy = y + rh - 2, ch = lh(F_SMALL) + 18, cx = x + 20, cw = w - 40; char t[300], o[300]; const char *sub = NULL;
            if (n <= 4) for (int j = 0; j < n; j++) {
                int one = (cw - (n - 1) * 10) / n, jx = cx + j * (one + 10); set_choice(k, j, t, sizeof t, &sub);
                rrect(jx, cy, one, ch, 12, j == c ? U_SELFILL : mixc(U_CARD2, U_TEXT, 8)); ell_end(F_SMALL, t, one - 16, o, sizeof o);
                text_center(jx + one / 2, cy + (ch - lh(F_SMALL)) / 2, F_SMALL, o, U_TEXT); hit_fn(jx, cy, one, ch, wiz_chip, j, 0);
            } else {   // a long list (the languages): one at a time
                set_choice(k, c < 0 ? 0 : c, t, sizeof t, &sub); char u[420]; snprintf(u, sizeof u, sub && *sub ? "‹  %s · %s  ›" : "‹  %s  ›", t, sub);
                rrect(cx, cy, cw, ch, 12, U_SELFILL); ell_end(F_SMALL, u, cw - 40, o, sizeof o); text_center(cx + cw / 2, cy + (ch - lh(F_SMALL)) / 2, F_SMALL, o, U_TEXT);
                hit_pad(cx, cy, cw / 2, ch, HP_LEFT); hit_pad(cx + cw / 2, cy, cw - cw / 2, ch, HP_RIGHT);
            }
            wrap_text(x + 28, cy + ch + 10, F_SMALL, wiz_help(i), U_DIM, w - 56, 2, lh(F_SMALL));
        }
        y += h + g;
    }
    kit_scroll(x + w + 22, y0, end - y0, wiz_top, i - wiz_top, NWIZ_DEF);
}
static void scr_wizard(void) {
    char d[1400];
    switch (wiz_step) {
        case 0: wiz_card(L("Bem-vindo", "Welcome"), L("Escolha o idioma da interface.", "Pick the interface language."));
            wiz_option(0, "Português", "", 0); wiz_option(1, "English", "", 0); break;
        case 1: wiz_card(L("Pasta dos jogos", "Games folder"), L("Onde estão os seus arquivos .nsp / .xci (subpastas incluídas).", "Where your .nsp / .xci files are (subfolders too)."));
            snprintf(d, sizeof d, "%s", games_dir);
            wiz_option(0, L("Usar esta pasta", "Use this folder"), d, 0); wiz_option(1, L("Escolher outra pasta…", "Pick another folder…"), "", 0);
            {   // what is in it, at a glance
                char c[120]; if (ndet) snprintf(c, sizeof c, ndet == 1 ? L("1 jogo encontrado", "1 game found") : L("%d jogos encontrados", "%d games found"), ndet);
                else snprintf(c, sizeof c, "%s", L("Nenhum jogo aqui", "No games here"));
                int cw = text_w(F_SMALL, c) + 70, xx = (WX + WW) - 34 - cw, ch = lh(F_SMALL) + 14, cy = 380 + (wiz_oh() - ch) / 2;
                rrect(xx, cy, cw, ch, ch / 2, ndet ? mixc(U_CARD, U_OK, 20) : U_WTINT);
                circle(xx + 24, cy + ch / 2, 7, ndet ? U_OK : U_WARN);
                textt(xx + 42, cy + 7, F_SMALL, c, ndet ? U_OK : U_WARN, 0);
            }
            break;
        case 2: { wiz_card(L("Updates e DLCs", "Updates and DLC"), L("Os updates e DLCs podem estar na mesma pasta ou em outra.", "Updates and DLC can be in the same folder or another one."));
            char up[1200]; snprintf(up, sizeof up, "%s/UPDATES", games_dir);
            wiz_option(0, L("Na mesma pasta dos jogos", "In the games folder"), games_dir, 0);
            if (addons_dir[0]) { wiz_option(1, L("Usar esta pasta", "Use this folder"), addons_dir, 0); wiz_option(2, L("Escolher outra pasta…", "Pick another folder…"), "", 0); }
            else wiz_option(1, L("Escolher outra pasta…", "Pick another folder…"), is_dir(up) ? up : "", 0);
            break; }
        case 3: wiz_card(L("Chaves (prod.keys)", "Keys (prod.keys)"), L("As suas chaves, tiradas do seu console. Ficam só neste aparelho e servem só para instalar.",
                                                                       "Your keys, dumped from your console. They stay on this device and are used only to install."));
            wiz_option(0, is_file(keys_path) ? L("Usar estas chaves", "Use these keys") : L("Nenhum prod.keys encontrado", "No prod.keys found"), keys_path, is_file(keys_path));
            wiz_option(1, L("Escolher o arquivo…", "Pick the file…"), "", 0); break;
        case 4: wiz_card(L("Onde instalar os jogos", "Where to install games"), L("Cada jogo vira uma pasta que roda sozinha (uns 6 GB por jogo).", "Each game becomes a folder that runs on its own (about 6 GB a game)."));
            if (!ndu) wiz_dest();
            for (int i = 0; i < wiz_dn(); i++) wiz_option(i, du_label[wiz_di(i)], du_path[wiz_di(i)], 0);
            break;
        case 5: {   // the controller: the default is Nintendo; picking Xbox makes Xbox the default (Settings › Controls › Button mapping has the full editor)
            wiz_card(L("Controle", "Controller"), "");
            char fd[400];
            const char *nm = pad ? sdl.GameControllerName(pad) : NULL;
            if (pad) snprintf(fd, sizeof fd, "%s", nm ? nm : "?"); else snprintf(fd, sizeof fd, "%s", L("Nenhum controle encontrado: conecte um, ou continue e configure depois.", "No controller found: connect one, or go on and set it later."));
            text(WX, 300, F_SMALL, fd, pad ? U_ACC : U_WARN, WW);
            int k = pm_kind(ctl_padmap), own = wiz_padn() == 4, n = 0;
            if (own) wiz_option(n++, L("Mapeado botão a botão", "Mapped button by button"), L("Os botões que você escolheu", "The buttons you chose"), 0);
            wiz_option(n++, "Xbox", pm_preset_desc(PRE_XBOX), 0);
            wiz_option(n++, "Nintendo", pm_preset_desc(PRE_NIN), 0);
            wiz_option(n, L("Mapear em sequência agora", "Map in sequence now"), L("Um botão por vez", "One button at a time"), 0);
            wiz_tag(own || k != PRE_NIN ? 0 : 1, L("em uso", "in use"));
            if (pm_pop) pm_pop_draw();
            break;
        }
        case 6: wiz_card(L("Configuração dos jogos", "Game settings"), L("Vale para os jogos que você instalar. Dá para mudar depois, em todos ou em um só.", "For the games you install. You can change it later, for all of them or for one."));
            wiz_games(); break;
        case 7: {
            wiz_card(L("Tudo pronto?", "All set?"), L("O que o Peanuts encontrou:", "What Peanuts found:"));
            struct statvfs fs; long long fr = 0; mkdir_p(builds_dir); if (!statvfs(builds_dir, &fs)) fr = (long long)fs.f_bavail * fs.f_frsize;
            char sz[40]; size_text(fr, sz, sizeof sz);
            const char *rows[5] = {L("Ferramentas de build", "Build tools"), "prod.keys", L("Jogos encontrados", "Games found"), L("Espaço livre no destino", "Free space at the destination"), L("Configuração dos jogos", "Game settings")};
            char vals[5][240]; int ok[5];
            snprintf(vals[0], 120, "%s", tools_ok() ? "OK" : L("faltam (instala em Configurações)", "missing (install in Settings)")); ok[0] = tools_ok();
            snprintf(vals[1], 120, "%s", is_file(keys_path) ? "OK" : L("não encontrado", "not found")); ok[1] = is_file(keys_path);
            snprintf(vals[2], 120, "%d", ndet); ok[2] = ndet > 0;
            snprintf(vals[3], 120, "%s", sz); ok[3] = fr > (8ll << 30);
            {   // the picture's and the cap's, or Automatic when they are as Peanuts comes
                static const int q[4] = {D_RES, D_UP, D_QUAL, D_FPS}; int own = 0; size_t o = 0; vals[4][0] = 0; ok[4] = 1;
                for (int i = 0; i < 4; i++) { char lb[100]; def_label(q[i], def_val[q[i]], lb, sizeof lb); own |= strcmp(def_val[q[i]], DEF_FACT[q[i]]) != 0; if (o < sizeof vals[4]) o += (size_t)snprintf(vals[4] + o, sizeof vals[4] - o, "%s%s", i ? " · " : "", lb); }
                if (!own) snprintf(vals[4], sizeof vals[4], "%s", L("Automática", "Automatic"));
            }
            for (int i = 0; i < 5; i++) {
                int y = 380 + i * 76;
                circle(WX + 30, y + 24, 12, ok[i] ? U_OK : U_WARN);
                text(WX + 64, y + 6, F_ROW, rows[i], U_TEXT, 700);
                text_right((WX + WW), y + 10, F_SMALL, vals[i], ok[i] ? U_OK : U_WARN);
            }
            int y = 380 + 5 * 76 + 14, bw = (WW - 24) / 2; char vj[120]; snprintf(vj, sizeof vj, "%s (%d)", L("Ver jogos para instalar", "See games to install"), ndet);
            hit_sel(WX, y, bw, kit_bh(), &wiz_sel, 0, HP_A, 0); hit_sel(WX + bw + 24, y, bw, kit_bh(), &wiz_sel, 1, HP_A, 0);
            kit_button(WX, y, bw, KB_GO, wiz_sel == 0, NULL, ngames ? L("Ir para o início", "Go Home") : L("Começar", "Start")); kit_button(WX + bw + 24, y, bw, KB_PLAIN, wiz_sel == 1, NULL, vj);
            break;
        }
    }
    if (wiz_step == 0) { const char *h[] = {"A", L("Continuar", "Continue"), ""}; hints(h); }
    else if (wiz_step == 6) { const char *h[] = {"A", L("Continuar", "Continue"), "‹ ›", L("Mudar", "Change"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Continuar", "Continue"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void wizard_handle(void) {
    static int picked; if (picked) { picked = 0; wiz_at(); }   // back from the folder picker: on what was picked
    if (wiz_step == 5 && pm_pop) {   // the controller step's small window (the sequence) has the pad
        pm_pop_handle();
        if (!pm_pop && pm_step >= PM_N) wiz_go(1);   // mapped: on to the next
        return;
    }
    int n = wiz_step == 2 ? 2 + (addons_dir[0] != 0) : wiz_step == 4 ? wiz_dn() : wiz_step == 5 ? wiz_padn() : wiz_step == 6 ? NWIZ_DEF : 2;
    if ((edge_up() || (wiz_step == 7 && edge_left())) && wiz_sel > 0) wiz_sel--;
    if ((edge_down() || (wiz_step == 7 && edge_right())) && wiz_sel < n - 1) wiz_sel++;
    if (wiz_step == 6) { if (edge_left()) wiz_turn(-1); if (edge_right()) wiz_turn(1); }
    if (press_b()) { if (wiz_step > 0) wiz_go(-1); return; }
    if (!press_a()) return;
    cache_clear();
    switch (wiz_step) {
        case 0: ui_lang = wiz_sel; save_config(); break;
        case 1: if (wiz_sel == 1) { picked = 1; pick_start(PICK_GAMES); return; } break;
        case 2:
            if (wiz_sel == n - 1) { picked = 1; pick_start(PICK_ADDONS); return; }
            if (wiz_sel == 0 && addons_dir[0]) { cfg_lost[2].want[0] = 0; addons_dir[0] = 0; save_config(); detect_games(); }
            break;
        case 3: if (wiz_sel == 1 || !is_file(keys_path)) { picked = 1; pick_start(PICK_SKEYS); return; } break;
        case 4: {
            const char *to = du_path[wiz_di(wiz_sel)];
            if (!to[0]) { pick_start(PICK_BUILDS); wiz_go(1); return; }
            if (strcmp(to, builds_dir)) { char old[1024]; snprintf(old, sizeof old, "%s", builds_dir); cfg_lost[1].want[0] = 0; snprintf(builds_dir, sizeof builds_dir, "%s", to); mkdir_p(builds_dir); migrate_saves(old, builds_dir); save_config(); scan_library(); detect_games(); }
            break; }
        case 5: {
            int own = wiz_padn() == 4;
            if (wiz_sel == n - 1) { pm_parse(ctl_padmap, pm_cur); pm_open(PMP_SEQ); return; }   // no controller: pm_open says so and stays
            int k = wiz_sel - own;   // -1: the player's own map, as it is
            if (k >= 0 && (own || k != (pm_kind(ctl_padmap) == PRE_NIN))) { memcpy(pm_cur, PM_PRESET[k ? PRE_NIN : PRE_XBOX], sizeof pm_cur); pm_store(pm_cur); }   // the new default
            break; }
        case 6: break;   // each change is kept as it is made
        case 7: wizard_done = 1; save_config(); go(wiz_sel == 0 && ngames ? SCR_LIB : SCR_INSTALL); return;
    }
    wiz_go(1);
}

// ------------------------------------------------------------------ the frame and the input
static void notes_draw(void) {
    ui_blend(1);
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    int w = 1060, h = 760, x = (DW - w) / 2, y = (DH - h) / 2;
    hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0);
    rrect(x, y, w, h, 30, U_CARD);
    chip(x + 50, y + 40, L("NOVA VERSÃO", "NEW VERSION"), U_ACC, (SDL_Color){12, 16, 24, 255});
    char t[200]; snprintf(t, sizeof t, "Peanuts Native %s", upd.tag);
    textt(x + 50, y + 86, F_BIG, t, U_TEXT, w - 100);
    char sub[200];
    if (upd.app_size > 0) snprintf(sub, sizeof sub, "%s %s  ·  %lld MB", L("Você tem a", "You have"), NXB_VERSION, (upd.app_size + (1 << 20) - 1) >> 20);
    else snprintf(sub, sizeof sub, "%s %s", L("Você tem a", "You have"), NXB_VERSION);
    textt(x + 50, y + 86 + lh(F_BIG) + 4, F_SMALL, sub, U_DIM, w - 100);
    int by = y + h - 40 - 76, top = y + 86 + lh(F_BIG) + lh(F_SMALL) + 30, bot = by - 24;
    fill(x + 50, top - 14, w - 100, 1, U_CARD2);
    // the notes, from notes_top; what does not fit waits for a scroll
    const char *nt = upd.notes[0] ? upd.notes : L("Sem notas nesta versão.", "No notes for this version.");
    int cy = top, idx = 0; notes_more = 0;
    for (const char *ln = nt; *ln; idx++) {
        const char *e = strchr(ln, '\n'); size_t len = e ? (size_t)(e - ln) : strlen(ln);
        char l[1300]; snprintf(l, sizeof l, "%.*s", (int)len, ln); ln += len + (e ? 1 : 0);
        if (idx < notes_top) continue;
        int head = l[0] == '\x01', fi = head ? F_ROW : F_SMALL;
        const char *body = head ? l + 1 : l;
        if (!body[0]) { cy += lh(F_SMALL) / 2; continue; }
        if (head && cy > top) cy += lh(F_SMALL) / 2;   // a heading: a little room above it
        int need = wrap_count(fi, body, w - 100, 8) * lh(fi);
        if (cy + need > bot) { notes_more = 1; break; }
        cy += text_wrap(x + 50, cy + font_shift[fi], fi, body, head ? U_TEXT : U_DIM, w - 100, lh(fi), 8) + (head ? 6 : 2);
    }
    if (notes_top > 0 || notes_more) text_right(x + w - 50, bot - lh(F_TINY), F_TINY, notes_more ? L("mais abaixo", "more below") : L("mais acima", "more above"), U_FAINT);
    // the buttons
    int bw = (w - 100 - 24) / 2;
    const char *lb[2] = {getenv("APPIMAGE") ? L("Atualizar", "Update") : L("Como atualizar", "How to update"), L("Agora não", "Not now")};
    const char *gl[2] = {"A", "B"};
    for (int i = 0; i < 2; i++) {
        int bx = x + 50 + i * (bw + 24);
        rrect(bx, by, bw, 76, 38, i ? U_CARD2 : U_SEL);
        hit_pad(bx, by, bw, 76, i ? HP_B : HP_A);
        int gx = bx + bw / 2 - (text_w(F_ROW, lb[i]) + 50) / 2; gx += glyph(gx, by + 38, gl[i]) + 14;
        textt(gx, text_mid(by, 76, F_ROW), F_ROW, lb[i], U_TEXT, 0);
    }
}
static void notes_handle(void) {
    if (edge_down() && notes_more) notes_top++;
    if (edge_up() && notes_top > 0) notes_top--;
    if (press_b()) { notes_on = 0; cache_clear(); return; }
    if (press_a()) upd_action();   // UP_AVAIL with the window open: the download (or, from git, how to update)
}
static void confirm_draw(void) {
    ui_blend(1);
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    int w = 1100, nl = wrap_count(F_ROW, confirm_text, w - 100, 3), th = nl * lh(F_ROW);
    int bh = confirm_n == 3 ? (lh(F_ROW) + 22 > 72 ? lh(F_ROW) + 22 : 72) : 84;
    int h = 50 + th + 40 + (confirm_n == 3 ? 3 * bh + 2 * 14 : bh) + 46, x = (DW - w) / 2, y = (DH - h) / 2;
    hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0);   // a tap outside: No; inside, only the buttons
    rrect(x, y, w, h, 30, U_CARD);
    text_wrap(x + 50, y + 50 + font_shift[F_ROW], F_ROW, confirm_text, U_TEXT, w - 100, lh(F_ROW), 3);
    if (confirm_n == 3) {   // three answers, one under the other: the first two act, the last cancels
        for (int i = 0; i < 3; i++) {
            int by = y + 50 + th + 40 + i * (bh + 14);
            rrect(x + 50, by, w - 100, bh, bh / 2, i == confirm_sel ? (i == 2 ? U_SEL : i == 1 ? U_BAD : U_OK) : U_CARD2);
            hit_sel(x + 50, by, w - 100, bh, &confirm_sel, i, HP_A, 0);
            char o[200]; ell_end(F_ROW, confirm_lab[i], w - 160, o, sizeof o);
            textt(x + 50 + (w - 100 - text_w(F_ROW, o)) / 2, text_mid(by, bh, F_ROW), F_ROW, o, i == confirm_sel && i < 2 ? U_BG : U_TEXT, 0);
        }
        return;
    }
    const char *o[2] = {L("Sim", "Yes"), L("Não", "No")};
    for (int i = 0; i < 2; i++) {
        int bx = x + 50 + i * 520, by = y + h - 46 - bh;
        rrect(bx, by, 480, bh, 42, i == confirm_sel ? (i ? U_SEL : U_BAD) : U_CARD2);
        hit_sel(bx, by, 480, bh, &confirm_sel, i, HP_A, 0);
        textt(bx + (480 - text_w(F_ROW, o[i])) / 2, text_mid(by, bh, F_ROW), F_ROW, o[i], U_TEXT, 0);
    }
}
static void confirm_handle(void) {
    if (confirm_n == 3) { if ((edge_up() || edge_left()) && confirm_sel > 0) confirm_sel--; if ((edge_down() || edge_right()) && confirm_sel < 2) confirm_sel++; }
    else { if (edge_left()) confirm_sel = 0; if (edge_right()) confirm_sel = 1; }
    if (press_b()) { confirm_on = 0; cache_clear(); return; }
    if (press_a()) { confirm_on = 0; cache_clear(); void (*cb)(void) = confirm_cb[confirm_sel]; if (cb) cb(); }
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
static void tap_place(int i) { pk_focus = 0; pk_place = i; }
static void tap_ent(int i) { pk_focus = 1; pick_sel = i; }
static void scr_pick(void) {
    if (!pk_npl) pk_places();
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, U_HEAD, U_BG);
    int rh = lh(F_ROW) + 24, ih = 32, sx = KX, sy = 40 + lh(F_TITLE) + 24, sw = 480, foot = kit_foot() - 20;
    textt(KX, 36, F_TITLE, pk_title(), U_TEXT, DW - 140);
    // the places
    rrect(sx, sy, sw, foot - sy, 18, U_BG2);
    textt(sx + 28, sy + 18, F_SMALL, L("Locais", "Places"), U_ACC, 0);
    for (int i = 0, y = sy + 18 + lh(F_SMALL) + 12; i < pk_npl && y + rh <= foot; i++, y += rh + 8) {
        int on = pk_focus == 0 && i == pk_place, here = !strncmp(pick_path, pk_pl[i].path, strlen(pk_pl[i].path)) && strcmp(pk_pl[i].path, "/");
        hit_fn(sx + 14, y, sw - 28, rh, tap_place, i, HP_A);
        if (on || here) rrect(sx + 14, y, sw - 28, rh, 14, on ? U_SELFILL : U_CARD);
        pk_folder_icon(sx + 34, y + (rh - ih) / 2, on ? U_TEXT : U_ACC);
        textt(sx + 88, text_mid(y, rh, F_ROW), F_ROW, pk_pl[i].label, on || here ? U_TEXT : U_DIM, sw - 110);
    }
    // the path and the list
    int lx = sx + sw + 24, lw = DW - lx - 70, ph = lh(F_SMALL) + 28; char pt[1300]; ell_mid(F_SMALL, pick_path, lw - 52, pt, sizeof pt);
    rrect(lx, sy, lw, ph, 14, U_CARD); textt(lx + 26, sy + 14, F_SMALL, pt, U_DIM, 0);
    int top_y = sy + ph + 16, vis = (foot - top_y + 8) / (rh + 8);
    if (pick_sel >= nent) pick_sel = nent ? nent - 1 : 0;
    if (pick_sel < pick_top) pick_top = pick_sel;
    if (pick_sel >= pick_top + vis) pick_top = pick_sel - vis + 1;
    if (!nent) textt(lx + 26, top_y + 14, F_SMALL, L("Pasta vazia", "Empty folder"), U_FAINT, 0);
    for (int i = pick_top; i < nent && i < pick_top + vis; i++) {
        int y = top_y + (i - pick_top) * (rh + 8), on = pk_focus == 1 && i == pick_sel; entry_t *e = &ent[i];
        hit_fn(lx, y, lw, rh, tap_ent, i, HP_A);   // a folder opens, a file is picked
        if (e->kind == 2) {   // "use this folder": a button
            kit_box(lx, y, lw, rh, 14, on ? 4 : 0, U_TEXT, (SDL_Color){46, 150, 98, 255}); textt(lx + 28, text_mid(y, rh, F_ROW), F_ROW, L("Usar esta pasta", "Use this folder"), U_TEXT, lw - 56); continue;
        }
        rrect(lx, y, lw, rh, 14, on ? U_SELFILL : U_CARD);
        if (e->kind == 0) pk_folder_icon(lx + 24, y + (rh - ih) / 2, on ? U_TEXT : U_ACC); else pk_file_icon(lx + 24, y + (rh - ih) / 2, on ? U_TEXT : U_OK);
        textt(lx + 78, text_mid(y, rh, F_ROW), F_ROW, !strcmp(e->name, "..") ? L(".. (voltar)", ".. (up)") : e->name, U_TEXT, lw - 110);
    }
    kit_scroll(DW - 56, top_y, vis * (rh + 8) - 8, pick_top, vis, nent);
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

static void bk_when(const char *name, char *o, size_t n); static void env_peek(const char *dir, const char *key, char *o, size_t n); static void gsum_reset(void); static void glog_open(const char *dir);
enum { GP_HOME, GP_SET, GP_MODS, GP_SAVES, GP_STEAM, GP_FILES, GP_N };   // a game's page: its subjects
#include "extras.c"
// ---------- a game's page: its subjects and its rows (drawn further down, after the mods and cheats they list)
static int gp_sub, gp_row, gp_pane, gp_ch;   // the open subject, its row, the focus on the panel's choices (where to copy to) and the choice under it
// a subject's rows: an action (A), a switch (A), a line of facts, or a heading
enum { RW_ACT, RW_INFO, RW_HEAD, RW_SWITCH };
enum { AC_NONE, AC_PLAY, AC_GO, AC_GS, AC_COPYNOW, AC_RESTORE, AC_ES_PICK, AC_ES, AC_END, AC_STEAM, AC_STEAM_ART, AC_COPY, AC_MOVE, AC_REMOVE, AC_REBUILD, AC_WHERE, AC_DLC,
       AC_CH_MASTER, AC_CH_TOGGLE, AC_CH_IMPORT, AC_CH_DELFILE, AC_MOD_TOGGLE, AC_MOD_IMPORT, AC_MOD_PURGE, AC_MOD_BUILD, AC_MOD_SHADERS, AC_MOD_PORT };
typedef struct { int type, act, arg; char lab[160], val[300]; SDL_Color vc; const char *help; } arow_t;
enum { AROWS = 900 };   // a game with hundreds of cheats and mods shows them all
static arow_t arow[AROWS]; static int narow;
static arow_t *row_add(int type, int act, const char *lab, const char *val, SDL_Color vc, const char *help) {
    if (narow >= AROWS) return &arow[AROWS - 1];
    arow_t *r = &arow[narow++]; memset(r, 0, sizeof *r);
    r->type = type; r->act = act; snprintf(r->lab, sizeof r->lab, "%s", lab ? lab : ""); snprintf(r->val, sizeof r->val, "%s", val ? val : ""); r->vc = vc; r->help = help ? help : "";
    return r;
}

// ---------- Mods & cheats, wired the way Peanuts Android does (ModRuntime, Cheats): the host already reads both
//   cheats: <game>/cheats/<build>.txt, Atmosphère's format, named by the first 16 hex digits of main's build ID (pack.tsv's "build main=");
//           the player's files are kept in cheats/imported/ and merged into that one file (a section each when there are several);
//           <build>.enabled lists the cheats turned on, one name a line (the host's states_read); game.env DM_CHEATS=cheats is the
//           game's Cheats switch (run.sh starts in the game folder, so the folder is named from there)
//   mods:   <game>/mods/<name>/, each with its RomFS files (romfs/, or atmosphere/contents/<title ID>/romfs/); mods/enabled.txt the ones
//           on, in order, the first winning a file both have; game.env DM_ROMFS_OVERLAY=<romfs>:<romfs>... (hle_fs.c reads them live, nothing
//           is copied). A mod with code (exefs) is listed, but its code is not run: that needs the game built with it
static char mc_build[17], mc_for[700];
static const char *mc_build_of(const game_t *g) {
    if (!strcmp(mc_for, g->dir)) return mc_build;
    snprintf(mc_for, sizeof mc_for, "%s", g->dir); mc_build[0] = 0;
    char p[1300]; snprintf(p, sizeof p, "%s/pack.tsv", g->pack);
    FILE *f = fopen(p, "r"); if (!f) return mc_build;
    char ln[400];
    while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, "build\tmain=", 11)) {
        int k = 0; for (const char *c = ln + 11; *c && k < 16 && isxdigit((unsigned char)*c); c++) mc_build[k++] = (char)toupper((unsigned char)*c);
        mc_build[k == 16 ? 16 : 0] = 0; break;
    }
    fclose(f);
    return mc_build;
}
typedef struct { char name[120], key[132], section[80]; int master, label, on; } chent_t;
enum { NCHENT = 600, NMODS = 256 };
static chent_t chent[NCHENT]; static int nchent; static char ch_files[16][200]; static int nch_files;
static void cheats_load(const game_t *g) {
    nchent = 0; nch_files = 0;
    const char *b = mc_build_of(g); if (!b[0]) return;
    char p[1400]; snprintf(p, sizeof p, "%s/cheats/imported", g->dir);
    DIR *d = opendir(p);
    if (d) { struct dirent *e; while ((e = readdir(d)) && nch_files < 16) if (e->d_name[0] != '.') snprintf(ch_files[nch_files++], 200, "%s", e->d_name); closedir(d); }
    snprintf(p, sizeof p, "%s/cheats/%s.txt", g->dir, b);
    FILE *f = fopen(p, "r");
    if (f) {
        char ln[600], sec[80] = ""; chent_t *cur = NULL; int code = 0;
        while (fgets(ln, sizeof ln, f)) {
            char *s0 = ln; while (*s0 == ' ' || *s0 == '\t') s0++;
            if ((*s0 == '[' || *s0 == '{') && strchr(s0, *s0 == '[' ? ']' : '}')) {
                if (cur && !code) cur->label = 1;
                char close = *s0 == '[' ? ']' : '}', *e = strchr(s0, close); *e = 0;
                const char *nm = s0 + 1;
                if (!strncmp(nm, "--SectionStart:", 15)) { snprintf(sec, sizeof sec, "%.*s", (int)strcspn(nm + 15, "-"), nm + 15); cur = NULL; code = 1; continue; }
                if (!strncmp(nm, "--SectionEnd:", 13)) { sec[0] = 0; cur = NULL; code = 1; continue; }
                if (nchent >= NCHENT) { cur = NULL; continue; }
                cur = &chent[nchent++]; memset(cur, 0, sizeof *cur);
                snprintf(cur->name, sizeof cur->name, "%s", nm); snprintf(cur->section, sizeof cur->section, "%s", sec); cur->master = close == '}'; code = 0;
                continue;
            }
            int hx = 0; for (char *c = s0; *c && !hx; c++) if (isxdigit((unsigned char)*c)) { int k = 0; while (isxdigit((unsigned char)c[k])) k++; if (k >= 8) hx = 1; c += k - 1; }
            if (hx) code = 1;
        }
        if (cur && !code) cur->label = 1;
        fclose(f);
    }
    for (int i = 0; i < nchent; i++) {   // a name's later entries are "Name #2", "Name #3" (the host's cheat_key)
        int dup = 0; for (int j = 0; j < i; j++) if (!strcmp(chent[j].name, chent[i].name)) dup++;
        if (dup) snprintf(chent[i].key, sizeof chent[i].key, "%s #%d", chent[i].name, dup + 1); else snprintf(chent[i].key, sizeof chent[i].key, "%s", chent[i].name);
    }
    snprintf(p, sizeof p, "%s/cheats/%s.enabled", g->dir, b);
    f = fopen(p, "r");
    if (f) { char ln[300]; while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\r\n")] = 0; for (int i = 0; i < nchent; i++) if (!strcmp(chent[i].key, ln)) chent[i].on = 1; } fclose(f); }
}
static void cheats_save(const game_t *g) {
    const char *b = mc_build_of(g); if (!b[0]) return;
    char p[1400]; snprintf(p, sizeof p, "%s/cheats/%s.enabled", g->dir, b);
    FILE *f = fopen(p, "w"); if (!f) return;
    for (int i = 0; i < nchent; i++) if (chent[i].on && !chent[i].master && !chent[i].label) fprintf(f, "%s\n", chent[i].key);
    fclose(f);
}
static int cheats_master(void) { const char *v = kv_get(g_env, n_env, "DM_CHEATS"); return v && *v; }
static void env_put(const char *k, const char *v) {
    n_env = kv_set(g_env, n_env, 60, k, v && *v ? v : NULL);
    kv_save(gp_env, g_env, n_env, 1, ENV_HEAD);
}
// the one file the host reads, from the imported ones (a section each when there are more than one)
static void cheats_merge(const game_t *g) {
    const char *b = mc_build_of(g); if (!b[0]) return;
    char p[1400]; snprintf(p, sizeof p, "%s/cheats/%s.txt", g->dir, b);
    FILE *o = fopen(p, "w"); if (!o) return;
    cheats_load(g);   // the file list
    for (int i = 0; i < nch_files; i++) {
        char q[1500]; snprintf(q, sizeof q, "%s/cheats/imported/%s", g->dir, ch_files[i]);
        FILE *f = fopen(q, "r"); if (!f) continue;
        if (nch_files > 1) fprintf(o, "[--SectionStart:%s--]\n", ch_files[i]);
        char ln[600]; while (fgets(ln, sizeof ln, f)) { if (!strncasecmp(ln, "build ", 6)) continue; fputs(ln, o); }
        if (nch_files > 1) fprintf(o, "\n[--SectionEnd:%s--]\n", ch_files[i]);
        fputc('\n', o); fclose(f);
    }
    fclose(o);
    if (!nch_files) unlink(p);
}
static int hex16_name(const char *n) { for (int k = 0; k < 16; k++) if (!isxdigit((unsigned char)n[k])) return 0; return 1; }
void ui_cheat_pick_done(const char *path) {
    game_t *g = gpage(); if (!g) return;
    const char *b = mc_build_of(g);
    if (!b[0]) { say_err(L("Não achei o build ID deste jogo (pack.tsv)", "This game's build ID was not found (pack.tsv)")); return; }
    const char *nm = base_name(path);
    if (hex16_name(nm) && strncasecmp(nm, b, 16)) { char m[300]; snprintf(m, sizeof m, L("Este arquivo é de outra versão do jogo (este é o build %s)", "This file is for another version of the game (this is build %s)"), b); say_err(m); return; }
    char dir[1300]; snprintf(dir, sizeof dir, "%s/cheats/imported", g->dir); mkdir_p(dir);
    char dst[1600]; snprintf(dst, sizeof dst, "%s/%s", dir, nm);
    if (!copy_file(path, dst)) { say_err(L("Não deu para copiar o arquivo", "The file could not be copied")); return; }
    cheats_merge(g);
    if (!cheats_master()) env_put("DM_CHEATS", "cheats");
    cheats_load(g);
    int n = 0; for (int i = 0; i < nchent; i++) if (!chent[i].master && !chent[i].label) n++;
    char m[200]; snprintf(m, sizeof m, L("%d cheat(s) importado(s): ligue os que quiser", "%d cheat(s) imported: turn on the ones you want"), n); say_ok(m);
}
// mods
typedef struct { char name[200], romfs[400], port[64], sd[400]; int on, code, shd; } mod_t;   // sd: its SD card files (DM_SDCARD_OVERLAY): sdcard/ (the Android app's layout), else the mod's folder when it is an SD card's root (atmosphere/ beside Cobalt's engage/, a log folder...)   // port: the game's mod port that knows this mod, not run yet (pn_mods.py port)   // shd: 0 none (no romfs), 1 to do, 2 its library, 3 no new shader, 4 failed
// The shader library version of the tools (engine/gfx/nvn/dmsh_chain_vk.h DMSH_VK_CHAIN): a mod's own shaders are made for one (pn_mods.py shaders)
static const char *mod_chain(void) {
    static char c[40]; static int done;
    if (!done) {
        done = 1; char p[1300]; snprintf(p, sizeof p, "%s/engine/gfx/nvn/dmsh_chain_vk.h", g_repo);
        FILE *f = fopen(p, "r"); char ln[300];
        while (f && fgets(ln, sizeof ln, f)) { char *q = strstr(ln, "#define DMSH_VK_CHAIN \""); if (q) { q += 23; int k = 0; while (isxdigit((unsigned char)q[k]) && k < 39) { c[k] = q[k]; k++; } c[k] = 0; break; } }
        if (f) fclose(f);
    }
    return c;
}
static mod_t mods[NMODS]; static int nmods;
static void mods_load(const game_t *g) {
    nmods = 0;
    char md[1300]; snprintf(md, sizeof md, "%s/mods", g->dir);
    DIR *d = opendir(md); if (!d) return;
    struct dirent *e; char tid[17]; snprintf(tid, sizeof tid, "%.16s", g->tid);
    while ((e = readdir(d)) && nmods < NMODS) {
        if (e->d_name[0] == '.' || strchr(e->d_name, ':')) continue;
        char p[1600]; snprintf(p, sizeof p, "%s/%s", md, e->d_name);
        if (!is_dir(p)) continue;
        mod_t *m = &mods[nmods]; memset(m, 0, sizeof *m); snprintf(m->name, sizeof m->name, "%s", e->d_name);
        const char *cand[4] = {"romfs", "atmosphere/contents/%s/romfs", "contents/%s/romfs", "%s/romfs"};
        for (int k = 0; k < 4 && !m->romfs[0]; k++) {
            char rel[200]; snprintf(rel, sizeof rel, cand[k], tid);
            char q[1900]; snprintf(q, sizeof q, "%s/%s", p, rel);
            if (is_dir(q)) snprintf(m->romfs, sizeof m->romfs, "mods/%s/%s", e->d_name, rel);
        }
        {   char q[1900]; snprintf(q, sizeof q, "%s/sdcard", p);
            if (is_dir(q)) snprintf(m->sd, sizeof m->sd, "mods/%s/sdcard", e->d_name);
            else { snprintf(q, sizeof q, "%s/atmosphere", p); if (is_dir(q)) snprintf(m->sd, sizeof m->sd, "mods/%s", e->d_name); }
        }
        // its code: modules (exefs/), patch sets (exefs_patches/), Skyline plugins (romfs/skyline/plugins): the same test as pn_mods.py Mod.code
        const char *ex[6] = {"exefs", "atmosphere/contents/%s/exefs", "contents/%s/exefs", "%s/exefs", "exefs_patches", "atmosphere/exefs_patches"};
        for (int k = 0; k < 6; k++) { char rel[200]; snprintf(rel, sizeof rel, ex[k], tid); char q[1900]; snprintf(q, sizeof q, "%s/%s", p, rel); if (is_dir(q)) m->code = 1; }
        if (m->romfs[0]) {
            char q[1900]; snprintf(q, sizeof q, "%s/%s/skyline/plugins", g->dir, m->romfs); if (is_dir(q)) m->code = 1;
            const char *ch = mod_chain(); m->shd = 1;
            snprintf(q, sizeof q, "%s/pn-shaders/v-%s/dmsh_vk.lib", p, ch); if (is_file(q)) m->shd = 2;
            snprintf(q, sizeof q, "%s/pn-shaders/v-%s/none", p, ch); if (m->shd == 1 && is_file(q)) m->shd = 3;
            snprintf(q, sizeof q, "%s/pn-shaders/v-%s/failed", p, ch); if (m->shd == 1 && is_file(q)) m->shd = 4;
        }
        {   // a mod one of the game's mod ports knows (games/<titleID>/mod_ports/*.tsv: every "match" path is in the mod), not converted yet (.port/port.tsv)
            char pd[1300], q[1900]; snprintf(pd, sizeof pd, "%s/games/%s/mod_ports", g_repo, tid); snprintf(q, sizeof q, "%s/.port/port.tsv", p);
            DIR *pdir = is_file(q) ? NULL : opendir(pd); struct dirent *pe;
            while (pdir && (pe = readdir(pdir)) && !m->port[0]) {
                size_t nl = strlen(pe->d_name); if (nl < 5 || strcmp(pe->d_name + nl - 4, ".tsv")) continue;
                char pf[1600]; snprintf(pf, sizeof pf, "%s/%s", pd, pe->d_name);
                FILE *f = fopen(pf, "r"); if (!f) continue;
                char ln[600]; int nm = 0, ok = 1;
                while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, "match\t", 6)) { ln[strcspn(ln, "\r\n")] = 0; nm++; snprintf(q, sizeof q, "%s/%s", p, ln + 6); struct stat st; if (stat(q, &st)) ok = 0; }
                fclose(f);
                if (nm && ok) snprintf(m->port, sizeof m->port, "%.*s", (int)(nl - 4), pe->d_name);
            }
            if (pdir) closedir(pdir);
        }
        nmods++;
    }
    closedir(d);
    // the order: enabled.txt first (on), then the rest A to Z (off)
    static mod_t tmp[NMODS]; int nt = 0;
    snprintf(md, sizeof md, "%s/mods/enabled.txt", g->dir);
    FILE *f = fopen(md, "r");
    if (f) { char ln[300]; while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\r\n")] = 0; for (int i = 0; i < nmods; i++) if (!mods[i].on && !strcmp(mods[i].name, ln)) { mods[i].on = 1; tmp[nt++] = mods[i]; } } fclose(f); }
    for (int i = 0; i < nmods; i++) if (!mods[i].on) tmp[nt++] = mods[i];
    for (int i = 0; i < nt; i++) for (int j = i + 1; j < nt; j++) if (!tmp[i].on && !tmp[j].on && strcasecmp(tmp[i].name, tmp[j].name) > 0) { mod_t t = tmp[i]; tmp[i] = tmp[j]; tmp[j] = t; }
    memcpy(mods, tmp, sizeof(mod_t) * (size_t)nt); nmods = nt;
}
// What the build with mods is made from, as pn_mods.py signature writes it to <pack>/../android-pack-mods/mods.sig: the mods on that have code, in order, and the
// normal pack's main key (it moves when the game or the tools change)
static void mods_sig(const game_t *g, char *out, size_t n) {
    size_t k = 0; out[0] = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].code && !mods[i].port[0]) k += (size_t)snprintf(out + k, k < n ? n - k : 0, "%s\n", mods[i].name);
    char p[1400], key[200] = ""; snprintf(p, sizeof p, "%s/main.android.key", g->pack);
    FILE *f = fopen(p, "r"); if (f) { if (!fgets(key, sizeof key, f)) key[0] = 0; fclose(f); }
    key[strcspn(key, "\r\n")] = 0;
    char *e = key + strlen(key); while (e > key && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    if (k < n) snprintf(out + k, n - k, "key=%s\n", key);
}
// 0: no mod on has code; 1: the build with mods is of these mods; 2: it is to be made (again)
static int mod_pack_state(const game_t *g) {
    int any = 0; for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].code && !mods[i].port[0]) any = 1;   // a mod its port converts loses its code: not built with it
    if (!any) return 0;
    char want[4000], have[4000] = "", p[1500]; mods_sig(g, want, sizeof want);
    snprintf(p, sizeof p, "%s/../android-pack-mods/mods.sig", g->pack);
    FILE *f = fopen(p, "r"); if (f) { size_t r = fread(have, 1, sizeof have - 1, f); have[r] = 0; fclose(f); }
    return strcmp(want, have) ? 2 : 1;
}
static void mods_job(const game_t *g, const char *cmd, const char *label) {
    char sc[1300], dir[1100], lg[1200]; snprintf(sc, sizeof sc, "%s", g_hostbuild); char *sl = strrchr(sc, '/'); if (sl) snprintf(sl + 1, sizeof sc - (size_t)(sl + 1 - sc), "pn_mods.py");
    snprintf(dir, sizeof dir, "%s", g->dir); snprintf(lg, sizeof lg, "%s/logs", g->dir); mkdir_p(lg); snprintf(lg, sizeof lg, "%s/logs/mods-%s.log", g->dir, cmd);
    if (!is_file(sc)) { say_err(L("pn_mods.py não está nas ferramentas: atualize as ferramentas de build", "pn_mods.py is not in the tools: update the build tools")); return; }
    char *argv[] = {g_python, sc, (char *)cmd, dir, NULL};
    job_start(5, label, dir, lg, argv);
}
// one more folder in a ':' list, whole or not at all: 1 when it went in. The host takes 4095 bytes with each path made whole (run.sh puts the game's folder, abs bytes, before it)
static int mods_join(char *out, size_t cap, size_t *n, size_t *k, size_t abs, const char *path) {
    size_t l = strlen(path) + (*n ? 1 : 0);
    if (*n + l >= cap || *n + l + (*k + 1) * abs > 4090) return 0;
    *n += (size_t)snprintf(out + *n, cap - *n, "%s%s", *n ? ":" : "", path); (*k)++; return 1;
}
static void mods_save(const game_t *g) {
    char p[1300], pt[1320]; snprintf(p, sizeof p, "%s/mods/enabled.txt", g->dir); snprintf(pt, sizeof pt, "%s.tmp", p);
    FILE *f = fopen(pt, "w");
    for (int i = 0; f && i < nmods; i++) if (mods[i].on) fprintf(f, "%s\n", mods[i].name);
    if (f) { int bad = ferror(f); if (fclose(f) || bad || rename(pt, p)) unlink(pt); }
    int left = 0;
    char ov[4000] = ""; size_t n = 0, abs = strlen(g->dir) + 1, k = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].romfs[0]) left += !mods_join(ov, sizeof ov, &n, &k, abs, mods[i].romfs);
    env_put("DM_ROMFS_OVERLAY", ov);
    // the mods' SD card files, read before the game's own card folder (DM_SDCARD, run.sh): first mod first, as the overlay (hle_fs.c MountSdCard)
    char sd[4000] = ""; n = 0; k = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].sd[0]) left += !mods_join(sd, sizeof sd, &n, &k, abs, mods[i].sd);
    env_put("DM_SDCARD_OVERLAY", sd);
    // the mods' own shaders (pn_mods.py shaders), first mod first, as the overlay
    char sl[4000] = ""; n = 0; k = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].shd == 2) { char one[700]; snprintf(one, sizeof one, "mods/%s/pn-shaders/v-%s/dmsh_vk.lib", mods[i].name, mod_chain()); left += !mods_join(sl, sizeof sl, &n, &k, 0, one); }
    env_put("DM_VK_SHLIB_MODS", sl);
    if (left) say_warn(L("Mods demais ligados ao mesmo tempo: os últimos da lista não entram no jogo", "Too many mods on at once: the last ones of the list do not go into the game"));
    env_put("NXB_MOD_PACK", mod_pack_state(g) == 1 ? "1" : NULL);   // the build with the mods' code, when it is of the mods that are on now
}
// The Mods screen's lines of a game folder again (a mods step ended: its library or its build is there now)
static void mods_refresh(const char *dir) {
    char e[1400]; snprintf(e, sizeof e, "%s/game.env", dir);
    if (strcmp(gp_env, e)) return;   // env_put writes the open game's game.env: another game's page is open, its Mods screen writes them when it opens
    for (int i = 0; i < ngames; i++) if (!strcmp(games[i].dir, dir)) { mods_load(&games[i]); mods_save(&games[i]); return; }
}
void ui_mod_pick_done(const char *path) {
    game_t *g = gpage(); if (!g) return;
    char md[1300]; snprintf(md, sizeof md, "%s/mods", g->dir); mkdir_p(md);
    char dst[1700]; snprintf(dst, sizeof dst, "%s/%s", md, base_name(path));
    if (strchr(base_name(path), ':')) { say_err(L("O nome da pasta do mod não pode ter ':'", "The mod's folder name cannot have ':'")); return; }
    if (is_dir(dst)) { say_warn(L("Já existe um mod com esse nome", "A mod with that name is there already")); return; }
    char *argv[] = {"cp", "-a", (char *)path, dst, NULL};
    job_start(1, L("Importando o mod", "Importing the mod"), path, dst, argv);
}
// the rows of Mods & cheats
static const char *mods_where(const game_t *g) {   // where to put them: <builds>/Peanuts Mods/<game name [titleID]> (nxb.c game_mods_link; mods/ in the game's folder is a link to it)
    static char rp[PATH_MAX]; char md[1300]; snprintf(md, sizeof md, "%s/mods", g->dir);
    return realpath(md, rp) ? rp : g->dir;
}
static void mc_rows(const game_t *g) {
    cheats_load(g); mods_load(g);
    row_add(RW_HEAD, 0, L("Mods", "Mods"), "", U_DIM, "");
    if (!nmods) row_add(RW_INFO, 0, L("Nenhum mod ainda", "No mods yet"), "", U_DIM, "");
    int place = 0;
    for (int i = 0; i < nmods && narow < AROWS - 10; i++) {
        mod_t *m = &mods[i];
        const char *st = !m->romfs[0] && !m->code ? L("sem romfs", "no romfs") : m->on ? L("Sim", "On") : L("Não", "Off");
        char lab[260]; if (m->on) snprintf(lab, sizeof lab, "%d. %s", ++place, m->name); else snprintf(lab, sizeof lab, "%s", m->name);
        arow_t *r = row_add(RW_SWITCH, AC_MOD_TOGGLE, lab, st, m->on && (m->romfs[0] || m->code) ? U_OK : U_DIM,
                            m->code ? L("Este mod tem código (exefs): ligado, o jogo é montado com ele em \"Montar com os mods\". X sobe na ordem.", "This mod has code (exefs): when it is on, the game is built with it by \"Build with the mods\". X moves it up.")
                                    : L("Vale na próxima vez que o jogo abrir. X sobe na ordem: quando dois mods trocam o mesmo arquivo, o primeiro vence.", "From the next time the game opens. X moves it up: when two mods replace the same file, the first one wins."));
        r->arg = i;
    }
    {   // the mods' code and their own shaders
        int np = 0; for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].port[0]) np++;
        if (np) row_add(RW_ACT, AC_MOD_PORT, L("Converter os mods", "Convert the mods"), L("Precisa converter", "To do"), U_WARN,
                        L("Um mod ligado foi feito para outra versão, e o Peanuts tem a conversão dele (como o CTGP Deluxe no Mario Kart 8): o código dele sai e os arquivos vão para os lugares desta versão. O Peanuts já traz o Java que ela usa.",
                          "A mod that is on was made for another version, and Peanuts has its conversion (as CTGP Deluxe on Mario Kart 8): its code goes and its files go to this version's places. Peanuts carries the Java it uses."));
        int ps = mod_pack_state(g), sh = 0, shf = 0;
        for (int i = 0; i < nmods; i++) if (mods[i].on) { if (mods[i].shd == 1) sh++; if (mods[i].shd == 4) shf++; }
        if (ps) row_add(RW_ACT, AC_MOD_BUILD, L("Montar com os mods", "Build with the mods"), ps == 1 ? L("Pronto", "Ready") : L("Precisa montar", "To do"), ps == 1 ? U_OK : U_WARN,
                        L("Refaz o código do jogo com o exefs dos mods ligados, numa cópia à parte (a normal fica). Leva de segundos a poucos minutos. Desligar os mods de código volta ao jogo normal.",
                          "Rewrites the game's code with the exefs of the mods that are on, in a copy of its own (the normal one stays). Seconds to a few minutes. Turning the code mods off goes back to the normal game."));
        if (sh || shf) row_add(RW_ACT, AC_MOD_SHADERS, L("Preparar os shaders", "Prepare the shaders"), sh ? L("Precisa preparar", "To do") : L("Falhou", "Failed"), sh ? U_WARN : U_BAD,
                        L("Traduz os shaders novos que os arquivos dos mods trazem (modelos próprios), uma vez por mod. Sem isso, esses modelos não aparecem.",
                          "Translates the new shaders the mods' files bring (models of their own), once per mod. Without it those models are not drawn."));
    }
    row_add(RW_ACT, AC_MOD_IMPORT, L("Importar mod", "Import a mod"), "", U_DIM,
            L("Escolha a pasta do mod (com romfs/ ou atmosphere/ dentro). Também dá para copiar direto para a pasta abaixo.", "Pick the mod's folder (with romfs/ or atmosphere/ inside). Copying it yourself into the folder below works too."));
    int off = 0; for (int i = 0; i < nmods; i++) if (!mods[i].on) off++;
    if (off) row_add(RW_ACT, AC_MOD_PURGE, L("Apagar os mods desligados", "Delete the mods that are off"), "", U_BAD, L("Apaga do disco as pastas dos mods que estão desligados.", "Deletes the folders of the mods that are off."));
    const char *b = mc_build_of(g); 
    row_add(RW_HEAD, 0, L("Cheats", "Cheats"), "", U_DIM, "");
    if (!b[0]) { row_add(RW_INFO, 0, L("Sem build ID", "No build ID"), L("refaça o jogo para usar cheats", "build the game again to use cheats"), U_DIM, ""); }
    else {
        int on = cheats_master();
        row_add(RW_SWITCH, AC_CH_MASTER, L("Cheats neste jogo", "Cheats in this game"), on ? L("Sim", "On") : L("Não", "Off"), on ? U_OK : U_DIM,
                L("Desligado, o jogo abre sem nenhum cheat. Vale no próximo início.", "Off, the game starts without any cheat. From the next start."));
        int nreal = 0; char sec[80] = "";
        for (int i = 0; i < nchent && narow < AROWS - 10; i++) {
            chent_t *c = &chent[i];
            if (c->master) continue;
            if (strcmp(sec, c->section)) { snprintf(sec, sizeof sec, "%s", c->section); if (sec[0]) row_add(RW_HEAD, 0, sec, "", U_DIM, ""); }
            if (c->label) { if (strncmp(c->name, "--", 2)) row_add(RW_INFO, 0, c->name, "", U_DIM, ""); continue; }
            arow_t *r = row_add(RW_SWITCH, AC_CH_TOGGLE, c->name, c->on ? L("Sim", "On") : L("Não", "Off"), c->on && on ? U_OK : U_DIM,
                                on ? L("Liga ou desliga este cheat (vale no próximo início).", "Turns this cheat on or off (from the next start).") : L("Ligue \"Cheats neste jogo\" para que ele rode.", "Turn \"Cheats in this game\" on for it to run."));
            r->arg = i; nreal++;
        }
        if (!nreal) row_add(RW_INFO, 0, L("Nenhum cheat ainda", "No cheats yet"), "", U_DIM, "");
        row_add(RW_ACT, AC_CH_IMPORT, L("Importar cheats", "Import cheats"), "", U_DIM,
                L("Um .txt do Atmosphère, com o nome do build deste jogo. Fica em cheats/ na pasta do jogo.", "An Atmosphère .txt named after this game's build. It goes into cheats/ in the game's folder."));
        for (int i = 0; i < nch_files; i++) { arow_t *r = row_add(RW_ACT, AC_CH_DELFILE, ch_files[i], L("Remover", "Remove"), U_BAD, L("Tira este arquivo e os cheats dele.", "Takes this file and its cheats out.")); r->arg = i; }
    }
}
static void mods_purge(void) {
    game_t *g = gpage(); if (!g) return;
    mods_load(g); int n = 0;
    for (int i = 0; i < nmods; i++) if (!mods[i].on) { char p[1600]; snprintf(p, sizeof p, "%s/mods/%s", g->dir, mods[i].name); rm_rf(p); n++; }
    char m[120]; snprintf(m, sizeof m, L("%d mod(s) apagado(s)", "%d mod(s) deleted"), n); say_ok(m);
}
static int ch_del_i;
static void cheat_file_del(void) {
    game_t *g = gpage(); if (!g || ch_del_i >= nch_files) return;
    char p[1500]; snprintf(p, sizeof p, "%s/cheats/imported/%s", g->dir, ch_files[ch_del_i]); unlink(p);
    cheats_merge(g); say_ok(L("Arquivo de cheats removido", "Cheat file removed"));
}
// a row's action; 1 when it was one of these
static int mc_do(arow_t *r) {
    game_t *g = gpage(); if (!g) return 0;
    switch (r->act) {
        case AC_CH_MASTER: env_put("DM_CHEATS", cheats_master() ? NULL : "cheats"); return 1;
        case AC_CH_TOGGLE: cheats_load(g); if (r->arg < nchent) { chent[r->arg].on = !chent[r->arg].on; cheats_save(g); } return 1;
        case AC_CH_IMPORT: pick_start(PICK_CHEAT); return 1;
        case AC_CH_DELFILE: ch_del_i = r->arg; ask(L("Remover este arquivo de cheats?", "Remove this cheat file?"), cheat_file_del); return 1;
        case AC_MOD_TOGGLE: mods_load(g); if (r->arg < nmods && (mods[r->arg].romfs[0] || mods[r->arg].code)) {
                                mod_t m = mods[r->arg]; m.on = !m.on;   // turned on: last of the ones on; off: out of the order
                                for (int i = r->arg; i < nmods - 1; i++) mods[i] = mods[i + 1];
                                int k = 0; while (k < nmods - 1 && mods[k].on) k++;
                                for (int i = nmods - 1; i > k; i--) mods[i] = mods[i - 1];
                                mods[k] = m; mods_save(g);
                            } else if (r->arg < nmods) say_warn(L("Este mod não tem arquivos que o Peanuts use", "This mod has no files Peanuts uses"));
                            return 1;
        case AC_MOD_IMPORT: pick_start(PICK_MOD); return 1;
        case AC_MOD_BUILD: mods_job(g, "build", L("Montando o jogo com o código dos mods", "Building the game with the mods' code")); return 1;
        case AC_MOD_SHADERS: mods_job(g, "shaders", L("Preparando os shaders dos mods", "Preparing the mods' shaders")); return 1;
        case AC_MOD_PORT: mods_job(g, "port", L("Convertendo os mods para esta versão", "Converting the mods for this version")); return 1;
        case AC_MOD_PURGE: ask(L("Apagar os mods desligados? As pastas deles saem do disco.", "Delete the mods that are off? Their folders leave the disk."), mods_purge); return 1;
    }
    return 0;
}
static void mc_up(arow_t *r) {   // X: a mod that is on, one place up
    game_t *g = gpage(); if (!g || r->act != AC_MOD_TOGGLE) return;
    mods_load(g); int i = r->arg;
    if (i > 0 && i < nmods && mods[i].on && mods[i - 1].on) { mod_t t = mods[i]; mods[i] = mods[i - 1]; mods[i - 1] = t; mods_save(g); }
}
// ---------- a game's page: the strip has the page's subjects (LT / RT): the game itself (Play, and what each of the others says is set), its settings,
// its mods and cheats, its saves, its Steam shortcut and its files. Each is a list of rows (arow_t) with the panel beside it; Y plays from any of them
static void gp_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {
    static const int m[GP_N] = {KI_HOME, 0, KI_PUZZLE, KI_DISK, KI_STEAM, KI_FOLDER};
    if (k == GP_SET) gc_icon(GC_ADV, cx, cy, s, c, bg); else kit_icon(m[k % GP_N], cx, cy, s, c, bg);
}
static const char *gp_name(int k) {
    static const char *pt[GP_N] = {"Jogo", "Ajustes", "Mods e cheats", "Saves", "Steam", "Arquivos"}, *en[GP_N] = {"Game", "Settings", "Mods & cheats", "Saves", "Steam", "Files"};
    return ui_lang ? en[k] : pt[k];
}
static int row_ok(const arow_t *r) { return !(r->type == RW_HEAD || (r->type == RW_INFO && !r->help[0])); }   // the focus skips headings and plain facts
static void bk_when(const char *name, char *o, size_t n) {   // a save copy's date, from its file's name: today and yesterday by name
    int yy, mo, dd, hh, mi, ss;
    if (sscanf(name, "%d-%d-%d_%d-%d-%d", &yy, &mo, &dd, &hh, &mi, &ss) != 6) { snprintf(o, n, "%s", name); return; }
    time_t now = time(NULL); struct tm a; localtime_r(&now, &a); time_t yes = now - 86400; struct tm b; localtime_r(&yes, &b);
    if (a.tm_year + 1900 == yy && a.tm_mon + 1 == mo && a.tm_mday == dd) snprintf(o, n, "%s, %02d:%02d", L("Hoje", "Today"), hh, mi);
    else if (b.tm_year + 1900 == yy && b.tm_mon + 1 == mo && b.tm_mday == dd) snprintf(o, n, "%s, %02d:%02d", L("Ontem", "Yesterday"), hh, mi);
    else if (a.tm_year + 1900 == yy) snprintf(o, n, ui_lang ? "%02d/%02d, %02d:%02d" : "%02d/%02d, %02d:%02d", ui_lang ? mo : dd, ui_lang ? dd : mo, hh, mi);
    else snprintf(o, n, "%02d/%02d/%04d, %02d:%02d", ui_lang ? mo : dd, ui_lang ? dd : mo, yy, hh, mi);
}
// what a game has set, in a few words each: the page's first list and the library with more detail. Read from its folder every other second, not every frame
typedef struct { char dir[700]; uint32_t at; int mon, mn, con, copies, steam, end; char img[60], fps[60], when[60]; } gsum_t;
static gsum_t gsums[4]; static int gsum_nx;
static void gsum_reset(void) { for (int i = 0; i < 4; i++) gsums[i].dir[0] = 0; }
static void env_peek(const char *dir, const char *key, char *o, size_t n) {   // one switch of a game's game.env, "" when it is not set
    char p[1300], ln[700]; size_t kl = strlen(key); o[0] = 0; snprintf(p, sizeof p, "%s/game.env", dir);
    FILE *f = fopen(p, "r"); if (!f) return;
    while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, key, kl) && ln[kl] == '=') { char *v = ln + kl + 1; v[strcspn(v, "\r\n")] = 0; if (*v == '\'') { v++; char *e = strrchr(v, '\''); if (e) *e = 0; } snprintf(o, n, "%s", v); }
    fclose(f);
}
static const gsum_t *game_sum(const game_t *g) {
    uint32_t now = sdl.GetTicks(); gsum_t *s = NULL;
    for (int i = 0; i < 4; i++) if (gsums[i].dir[0] && !strcmp(gsums[i].dir, g->dir)) s = &gsums[i];
    if (s && now - s->at < 2000) return s;
    if (!s) s = &gsums[gsum_nx++ % 4];
    memset(s, 0, sizeof *s); snprintf(s->dir, sizeof s->dir, "%s", g->dir); s->at = now;
    char v[700];
    env_peek(g->dir, "DM_OPMODE", v, sizeof v); if (v[0]) snprintf(s->img, sizeof s->img, "%s", !strcmp(v, "1") ? "1080p" : "720p");
    env_peek(g->dir, "DM_FPS_TARGET", v, sizeof v); if (v[0]) { if (strcmp(v, "0")) snprintf(s->fps, sizeof s->fps, "%.40s fps", v); else snprintf(s->fps, sizeof s->fps, "%s", L("FPS do jogo", "game's own FPS")); }
    env_peek(g->dir, "DM_CHEATS", v, sizeof v); int csw = v[0] != 0;
    mods_load(g); s->mn = nmods; for (int i = 0; i < nmods; i++) if (mods[i].on) s->mon++;
    if (csw) { cheats_load(g); for (int i = 0; i < nchent; i++) if (chent[i].on && !chent[i].master && !chent[i].label) s->con++; }
    saves_scan(g); s->copies = nbk;
    if (nbk) { bk_when(bk_name[0], s->when, sizeof s->when); if (s->when[0] >= 'A' && s->when[0] <= 'Z') s->when[0] += 32; char *c = strchr(s->when, ','); if (c) memmove(c, c + 1, strlen(c)); }   // "today 21:40"
    s->steam = steam_has(g); s->end = run_last(g->dir);
    return s;
}
// what a subject has set, for the rows of the first list and the library's chips (short: the chip's words)
static void gp_line(const game_t *g, int k, int brief, char *o, size_t n, SDL_Color *c) {
    const gsum_t *s = game_sum(g); *c = U_DIM; o[0] = 0;
    switch (k) {
        case GP_SET: if (s->img[0] || s->fps[0]) snprintf(o, n, "%s%s%s", s->img, s->img[0] && s->fps[0] ? ", " : "", s->fps); else snprintf(o, n, "%s", L("Automático", "Automatic")); break;
        case GP_MODS:
            if (brief) { if (s->mon) snprintf(o, n, s->mon == 1 ? L("%d mod ligado", "%d mod on") : L("%d mods ligados", "%d mods on"), s->mon); else if (s->con) snprintf(o, n, s->con == 1 ? L("%d cheat", "%d cheat") : L("%d cheats", "%d cheats"), s->con); else snprintf(o, n, "%s", L("Sem mods", "No mods")); break; }
            if (!s->mn && !s->con) { snprintf(o, n, "%s", L("Nenhum", "None")); break; }
            if (s->mn && !s->mon) snprintf(o, n, s->mn == 1 ? L("%d desligado", "%d off") : L("%d desligados", "%d off"), s->mn); else if (s->mn) snprintf(o, n, s->mon == 1 ? L("%d ligado de %d", "%d on of %d") : L("%d ligados de %d", "%d on of %d"), s->mon, s->mn);
            if (s->con) { size_t l = strlen(o); snprintf(o + l, n - l, "%s%d %s", l ? ", " : "", s->con, s->con == 1 ? "cheat" : "cheats"); } break;
        case GP_SAVES: if (!s->copies) snprintf(o, n, "%s", L("Nenhuma cópia", "No copies")); else if (brief) snprintf(o, n, s->copies == 1 ? L("%d cópia", "%d copy") : L("%d cópias", "%d copies"), s->copies);
                       else snprintf(o, n, s->copies == 1 ? L("%d cópia, %s", "%d copy, %s") : L("%d cópias, %s", "%d copies, %s"), s->copies, s->when); break;
        case GP_STEAM: snprintf(o, n, "%s", brief ? (s->steam ? L("Na Steam", "In Steam") : L("Fora da Steam", "Not in Steam")) : s->steam ? L("Na biblioteca", "In the library") : L("Fora da biblioteca", "Not in the library")); break;
        case GP_FILES: { char sz[40]; size_text(game_bytes(g->dir), sz, sizeof sz);
                         if (stale_bits(g->dir) & (ST_CODE | ST_SHADERS | ST_HOST_MUST)) { *c = U_WARN; snprintf(o, n, "%s", L("Precisa atualizar", "Needs an update")); } else snprintf(o, n, "%s", sz); break; }
    }
}
// the update / rebuild entry, as the game's state asks
static const char *update_label(const game_t *g, const char **val, SDL_Color *c, const char **help) {
    int sb = stale_bits(g->dir); *c = U_DIM; *val = L("Em dia", "Up to date"); char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    *help = L("O jogo está em dia. Dá para refazer se algo estiver errado: os saves ficam.", "The game is up to date. It can be made again when something is wrong: the saves stay.");
    if (sb & (ST_CODE | ST_SHADERS)) { *c = U_WARN; *val = L("Perfil novo", "New profile"); *help = L("O perfil deste jogo mudou e traz correções. Só o que mudou é refeito; os saves ficam.", "This game's profile changed and brings fixes. Only what changed is made again; the saves stay."); return L("Atualizar o jogo", "Update the game"); }
    if (!is_file(own)) { *c = U_WARN; *val = L("Falta fazer", "To do"); *help = L("O programa que roda o jogo (host) não foi feito. Leva alguns minutos.", "The program that runs the game (host) was not made. It takes a few minutes."); return L("Fazer o host", "Make the host"); }
    if (sb & ST_HOST) {
        if (sb & ST_HOST_MUST) { *c = U_WARN; *val = L("Obrigatório", "Required"); *help = L("O programa que roda o jogo (host) precisa ser refeito para esta versão. Leva alguns minutos; os saves ficam.", "The program that runs the game (host) must be made again for this version. It takes a few minutes; the saves stay."); }
        else { *c = U_ACC; *val = L("Opcional", "Optional"); *help = L("Há melhorias no programa que roda o jogo (host). O jogo funciona sem elas. Leva alguns minutos; os saves ficam.", "The program that runs the game (host) has improvements. The game works without them. It takes a few minutes; the saves stay."); }
        return L("Atualizar o host", "Update the host");
    }
    return L("Refazer o jogo", "Make the game again");
}
static int other_dlc(const char *tid) { for (int i = 0; i < ndet; i++) if (!strncmp(det[i].app, tid, 13)) return det[i].nother; return 0; }   // nxb.c det_other_dlc
static int dlc_count(const char *dir) { char p[1400], ln[64]; int n = 0; snprintf(p, sizeof p, "%s/addons.txt", dir); FILE *f = fopen(p, "r"); while (f && fgets(ln, sizeof ln, f)) if (strlen(ln) > 16) n++; if (f) fclose(f); return n; }
static void gp_rows(const game_t *g) {   // the open subject's rows
    narow = 0; char v[600]; SDL_Color c; arow_t *r;
    switch (gp_sub) {
        case GP_HOME:
            row_add(RW_ACT, AC_PLAY, L("Jogar", "Play"), "", U_TEXT, "");
            if (run_bad(game_sum(g)->end)) row_add(RW_ACT, AC_END, L("Última partida", "Last session"), L("Fechou sozinha", "Closed by itself"), U_WARN, "");
            for (int k = GP_SET; k < GP_N; k++) { gp_line(g, k, 0, v, sizeof v, &c); r = row_add(RW_ACT, AC_GO, gp_name(k), v, c, ""); r->arg = k; }
            break;
        case GP_SET: {
            static const char *hp[GC_N] = {"O que o perfil do jogo recomenda, e o que está diferente dele.", "Resolução, ampliação e bordas.", "Limite de FPS, perfil de uso e texturas.", "Botões, vibração e giroscópio.", "Idioma, volume e tamanho do menu.", "Driver, memória e correções, para quando algo der errado."};
            static const char *he[GC_N] = {"What the game's profile recommends, and what differs from it.", "Resolution, upscaling and borders.", "Frame rate cap, profile and textures.", "Buttons, rumble and gyro.", "Language, volume and the menu's size.", "Driver, memory and fixes, for when something goes wrong."};
            for (int k = 0; k < GC_N; k++) { if (!gs_has(k)) continue; int m = gs_changed(k); if (k == GC_OWN) { if (m) snprintf(v, sizeof v, m == 1 ? L("%d diferente", "%d differs") : L("%d diferentes", "%d differ"), m); else snprintf(v, sizeof v, "%s", L("Igual ao perfil", "As the profile")); } else if (m) snprintf(v, sizeof v, m == 1 ? L("%d mudada", "%d changed") : L("%d mudadas", "%d changed"), m); else snprintf(v, sizeof v, "%s", L("Padrão", "Default"));
                r = row_add(RW_ACT, AC_GS, gc_name(k), v, m ? U_ACC : U_DIM, ui_lang ? he[k] : hp[k]); r->arg = k; }
            break; }
        case GP_MODS: mc_rows(g); break;
        case GP_SAVES: {
            static uint32_t last; if (sdl.GetTicks() - last > 1500) { last = sdl.GetTicks(); saves_scan(g); }
            row_add(RW_ACT, AC_COPYNOW, L("Fazer cópia agora", "Back up now"), "", U_TEXT, L("Guarda o save como está neste momento.", "Keeps the save as it is right now."));
            row_add(RW_ACT, AC_ES_PICK, L("Importar de uma pasta…", "Import from a folder…"), "", U_TEXT, L("O save deste jogo feito em outro emulador, ou uma pasta com os arquivos dele.", "This game's save made in another emulator, or a folder with its files."));
            if (strcmp(es_for, g->dir)) es_scan(g);
            if (nes) row_add(RW_HEAD, 0, es_picked ? L("Achados nessa pasta", "Found in that folder") : L("Achados em outros emuladores", "Found in other emulators"), "", U_DIM, "");
            for (int i = 0; i < nes; i++) {
                char d[120]; es_when(&es[i], d, sizeof d); r = row_add(RW_ACT, AC_ES, es[i].who[0] ? es[i].who : d, es[i].who[0] ? d : "", U_DIM, L("Usa este save aqui. O de agora é guardado antes, e você pode trazer de volta.", "Uses this save here. The one of now is kept first, and you can bring it back.")); r->arg = i;
            }
            row_add(RW_HEAD, 0, L("Cópias guardadas", "Saved copies"), "", U_DIM, "");
            if (!nbk) row_add(RW_INFO, 0, L("Nenhuma ainda", "None yet"), "", U_DIM, "");   // the automatic ones: Settings › Library
            for (int i = 0; i < nbk && narow < AROWS - 10; i++) {
                char d[120]; bk_when(bk_name[i], d, sizeof d);
                r = row_add(RW_ACT, AC_RESTORE, d, strstr(bk_name[i], "_auto.") ? L("Automática", "Automatic") : strstr(bk_name[i], "_uninstall.") ? L("Ao desinstalar", "On uninstall") : strstr(bk_name[i], "_update.") ? L("Antes da versão nova", "Before the new version") : strstr(bk_name[i], "_import.") ? L("Antes de importar", "Before an import") : L("Manual", "Manual"), U_DIM, L("Traz esta cópia de volta. O save de agora fica guardado ao lado.", "Brings this copy back. The save of now is kept beside it.")); r->arg = i;
            }
            break; }
        case GP_STEAM: {
            int on = steam_has(g);
            row_add(RW_SWITCH, AC_STEAM, L("Atalho na Steam", "Steam shortcut"), on ? L("Sim", "On") : L("Não", "Off"), U_DIM, L("O jogo aparece na biblioteca da Steam, com a capa.", "The game shows in the Steam library, with its cover."));
            if (on) row_add(RW_ACT, AC_STEAM_ART, L("Refazer as imagens", "Make the images again"), "", U_TEXT, L("Use se a capa do atalho estiver errada ou faltando na Steam.", "Use it when the shortcut's cover is wrong or missing in Steam."));
            break; }
        case GP_FILES: {
            const char *uv, *uh, *ul = update_label(g, &uv, &c, &uh); row_add(RW_ACT, AC_REBUILD, ul, uv, c, uh);
            row_add(RW_ACT, AC_COPY, L("Copiar para…", "Copy to…"), "", U_TEXT, L("Uma cópia da pasta inteira, com o save. Ela funciona sozinha, até em outro console.", "A copy of the whole folder, with the save. It works on its own, even on another console."));
            row_add(RW_ACT, AC_MOVE, L("Mover para…", "Move to…"), "", U_TEXT, L("Leva a pasta do jogo para outro lugar, como o cartão SD.", "Takes the game's folder somewhere else, such as the SD card."));
            int nd = dlc_count(g->dir); if (nd) snprintf(v, sizeof v, nd == 1 ? L("%d instalada", "%d installed") : L("%d instaladas", "%d installed"), nd); else snprintf(v, sizeof v, "%s", L("Nenhuma", "None"));
            int no = other_dlc(g->tid); size_t vl = strlen(v); if (no) snprintf(v + vl, sizeof v - vl, L("  ·  %d de outra edição", "  ·  %d of another edition"), no);
            row_add(RW_INFO, AC_DLC, "DLC", v, no ? U_WARN : U_DIM, no ? other_dlc_text(no) : L("Para instalar mais, ponha os arquivos na pasta de Updates e DLCs e abra Instalar › Atualizações: só a DLC entra, o jogo não é refeito.",
                                                        "To install more, put the files in the Updates and DLC folder and open Install › Updates: the DLC alone goes in, the game is not made again."));
            char sz[40]; size_text(game_bytes(g->dir), sz, sizeof sz); row_add(RW_INFO, AC_WHERE, L("Pasta do jogo", "The game's folder"), sz, U_DIM, L("Ela funciona sozinha: dá para copiar para outro console e abrir pelo run.sh.", "It works on its own: copy it to another console and start its run.sh."));
            row_add(RW_ACT, AC_REMOVE, L("Desinstalar o jogo", "Uninstall the game"), "", U_BAD, L("Apaga a pasta do jogo. Dá para guardar uma cópia do save antes. Seus arquivos .nsp e .xci ficam.", "Deletes the game's folder. You can keep a copy of the save first. Your .nsp and .xci files stay."));
            break; }
    }
}
static const char *row_action(const arow_t *r) {   // what A does on a row: the button at the panel's foot
    int on = !strcmp(r->val, L("Sim", "On"));
    switch (r->act) {
        case AC_GS: return L("Abrir", "Open");
        case AC_COPYNOW: return L("Fazer cópia", "Back up");
        case AC_CH_MASTER: case AC_CH_TOGGLE: case AC_MOD_TOGGLE: return on ? L("Desligar", "Turn off") : L("Ligar", "Turn on");
        case AC_RESTORE: return L("Trazer de volta", "Bring it back");
        case AC_ES_PICK: return L("Escolher a pasta", "Pick the folder"); case AC_ES: return L("Importar este save", "Import this save"); case AC_END: return L("Ver o motivo", "See why");
        case AC_STEAM: return on ? L("Tirar da Steam", "Take it out of Steam") : L("Pôr na Steam", "Put it in Steam");
        case AC_STEAM_ART: return L("Refazer", "Make again");
        case AC_REBUILD: return kit_same(r->vc, U_DIM) ? L("Refazer", "Make again") : L("Atualizar", "Update");
        case AC_REMOVE: return L("Desinstalar", "Uninstall"); case AC_CH_DELFILE: return L("Remover", "Remove"); case AC_MOD_PURGE: return L("Apagar", "Delete");
        case AC_CH_IMPORT: return L("Escolher o arquivo", "Pick the file"); case AC_MOD_IMPORT: return L("Escolher a pasta", "Pick the folder");
        case AC_MOD_BUILD: return L("Montar", "Build"); case AC_MOD_SHADERS: return L("Preparar", "Prepare"); case AC_MOD_PORT: return L("Converter", "Convert");
    }
    return "";
}
static int row_h(const arow_t *r, int i) { return r->type == RW_HEAD ? lh(F_SMALL) + 12 : gp_sub == GP_HOME && !i ? lh(F_TITLE) + lh(F_SMALL) + 34 : kit_rh(); }
static void rows_draw(const game_t *g, int y, int foot) {
    static int h[AROWS]; for (int i = 0; i < narow; i++) h[i] = row_h(&arow[i], i);
    int top = kit_vfirst(h, narow, gp_row, foot - y), cy = y, i = top;
    for (; i < narow && cy + h[i] <= foot; cy += h[i] + KG, i++) {
        const arow_t *r = &arow[i]; int st = i == gp_row ? (gp_pane ? 2 : 1) : 0;
        if (row_ok(r)) hit_sel(KX, cy, KW, h[i], &gp_row, i, HP_A, HF_TAP2);
        if (r->type == RW_HEAD) { textt(KX + 6, cy + 8, F_SMALL, r->lab, U_ACC, KW); continue; }
        if (r->act == AC_PLAY) {   // Play, and when it was last played
            const playt_t *pt = play_time(g->dir); char s[300], du[60], wh[60]; int hh = h[i];
            kit_box(KX, cy, KW, hh, 20, st ? 4 : 0, U_OK, st ? (SDL_Color){46, 150, 98, 255} : (SDL_Color){28, 86, 60, 255});
            sdl.SetRenderDrawColor(ren, U_TEXT.r, U_TEXT.g, U_TEXT.b, 255); for (int k = 0; k < 40; k++) sdl.RenderDrawLine(ren, KX + 46 + k, cy + hh / 2 - 32 + k * 32 / 40, KX + 46 + k, cy + hh / 2 + 32 - k * 32 / 40);
            if (pt && pt->runs) { fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(s, sizeof s, "%s  ·  %s %s", wh, du, L("no total", "in all")); } else snprintf(s, sizeof s, "%s", L("Primeira vez: os shaders podem levar um momento", "First time: the shaders may take a moment"));
            textt(KX + 118, cy + 15, F_TITLE, r->lab, U_TEXT, 0); textt(KX + 120, cy + 15 + lh(F_TITLE), F_SMALL, s, (SDL_Color){210, 236, 220, 255}, KW - 150);
            continue;
        }
        int lx = 28, kind = r->type == RW_SWITCH ? (!strcmp(r->val, L("Sim", "On")) ? KR_ON : KR_OFF) : r->act == AC_GO || r->act == AC_GS || r->act == AC_COPY || r->act == AC_MOVE ? KR_OPEN : KR_SMALL;
        const char *val = r->type == RW_SWITCH && (kind == KR_ON || !strcmp(r->val, L("Não", "Off"))) ? "" : r->val;
        if (r->act == AC_GO || r->act == AC_END) lx = 86;
        kit_row(KX, KW, cy, h[i], st, lx, r->lab, r->act == AC_REMOVE || r->act == AC_MOD_PURGE ? U_BAD : r->type == RW_INFO && !r->help[0] ? U_DIM : U_TEXT, val, r->vc, kind);
        if (r->act == AC_GO) gp_icon(r->arg, KX + 46, cy + h[i] / 2, 17, st == 1 ? U_TEXT : U_ACC, st == 1 ? U_SELFILL : U_CARD);
        if (r->act == AC_END) { circle(KX + 46, cy + h[i] / 2, 17, U_WARN); text_center(KX + 46, cy + h[i] / 2 - 14 + font_shift[F_SMALL], F_SMALL, "!", U_BG); }
    }
    kit_scroll(KX + KW + 14, y, foot - y, top, i - top, narow);
}
static void tap_dest(int i);
static void gp_panel(const game_t *g, int x, int w, int y) {   // the row under the focus: what it is, its facts, its choices or its action
    int foot = kit_foot() - 26; char v[1400];
    const arow_t *r = gp_row >= 0 && gp_row < narow ? &arow[gp_row] : NULL;
    if (gp_sub == GP_HOME) {   // the game: its cover, its version and its state
        char st[80], why[200], ver[120], nm[256]; SDL_Color sc; status_of(g, st, sizeof st, &sc); status_reason(g, why, sizeof why); version_text(version_of(g->name), ver, sizeof ver); pretty_name(g->name, nm, sizeof nm);
        int plain = kit_same(sc, U_OK) && !(stale_bits(g->dir) & ST_HOST), fh = lh(F_SMALL) + 8, below = 26 + lh(F_SMALL) + 12 + 40 + (plain ? 0 : 14 + 2 * lh(F_SMALL)) + (ui_detail ? 24 + 4 * fh : 0), cs = foot - y - below; if (cs > 560) cs = 560;
        int cx = x + (w - cs) / 2, cy = y + (foot - y - below - cs) / 2;
        draw_cover(g->tid, g->dir, nm, cx, cy, cs, cs, 255); cy += cs + 26;
        text_center(x + w / 2, cy + font_shift[F_SMALL], F_SMALL, ver, U_DIM); cy += lh(F_SMALL) + 12;
        int pw = text_w(F_SMALL, st) + 56; status_pill(x + (w - pw) / 2, cy, st, sc); cy += 40;
        if (!plain) { cy += 14; int nl = wrap_count(F_SMALL, why, w, 2); if (nl == 1) text_center(x + w / 2, cy + font_shift[F_SMALL], F_SMALL, why, U_DIM); else text_wrap(x, cy + font_shift[F_SMALL], F_SMALL, why, U_DIM, w, lh(F_SMALL), 2); cy += 2 * lh(F_SMALL); }
        if (ui_detail) {
            cy += 24; const playt_t *pt = play_time(g->dir); char a[80]; fmt_dur(pt->total, a, sizeof a); cy += kit_fact(x, cy, w, L("Tempo jogado", "Time played"), a, U_TEXT);
            snprintf(a, sizeof a, "%d", pt->runs); cy += kit_fact(x, cy, w, L("Partidas", "Sessions"), a, U_TEXT);
            size_text(game_bytes(g->dir), a, sizeof a); cy += kit_fact(x, cy, w, L("Tamanho", "Size"), a, U_TEXT); kit_fact(x, cy, w, "Title ID", g->tid, U_DIM);
        }
        return;
    }
    y += kit_whose(x, y, w, g, gp_name(gp_sub));
    if (!r) return;
    y += kit_head(x, y, w, r->lab, r->help, 7);
    const char *act = row_action(r); int lim = act[0] ? foot - kit_bh() - 20 : foot, fh = lh(F_SMALL) + 8;
    switch (r->act) {
        case AC_GS:   // the subject's options as they are
            for (int i = 0; i < gs_nall && y + fh <= lim; i++) { const opt_t *o = gs_all[i]; if (gc_of(o) != r->arg || !gs_shown(o)) continue; char lb[200] = ""; opt_label(o, lb, sizeof lb); y += kit_fact(x, y, w, ui_lang ? o->en : o->pt, lb, o->ini || opt_index(o) == 0 ? U_TEXT : U_ACC); }
            break;
        case AC_MOD_TOGGLE: if (r->arg < nmods) {
            const mod_t *m = &mods[r->arg]; int place = 0; for (int i = 0; i <= r->arg; i++) if (mods[i].on) place++;
            if (m->on) { snprintf(v, sizeof v, L("%dº", "%d"), place); y += kit_fact(x, y, w, L("Ordem", "Order"), v, U_TEXT); }
            y += kit_fact(x, y, w, L("Troca arquivos do jogo", "Replaces the game's files"), m->romfs[0] ? L("Sim", "Yes") : L("Não", "No"), U_TEXT);
            y += kit_fact(x, y, w, L("Tem código próprio", "Has its own code"), m->code ? L("Sim", "Yes") : L("Não", "No"), U_TEXT);
            if (m->shd == 1 || m->shd == 4) kit_fact(x, y, w, "Shaders", m->shd == 1 ? L("A preparar", "To prepare") : L("Falharam", "Failed"), U_WARN); break; }
            break;
        case AC_RESTORE: if (r->arg < nbk) { snprintf(v, sizeof v, "%s/%s", bk_dir, bk_name[r->arg]); struct stat s; char a[40]; size_text(!stat(v, &s) ? s.st_size : 0, a, sizeof a); y += kit_fact(x, y, w, L("Tipo", "Kind"), r->val, U_TEXT); y += kit_fact(x, y, w, L("Tamanho", "Size"), a, U_TEXT);
            if (ui_detail) { textt(x, y, F_SMALL, L("Pasta", "Folder"), U_DIM, 0); path_wrap(x, y + lh(F_SMALL), F_SMALL, bk_dir, U_TEXT, w, 3); } } break;
        case AC_ES: if (r->arg < nes) { const esave_t *s = &es[r->arg]; char a[40]; es_size(s->bytes, a, sizeof a); snprintf(v, sizeof v, "%d", s->files); y += kit_fact(x, y, w, L("Arquivos", "Files"), v, U_TEXT); y += kit_fact(x, y, w, L("Tamanho", "Size"), a, U_TEXT) + 12;
            if (y + 4 * lh(F_SMALL) < lim) { textt(x, y, F_SMALL, L("Pasta", "Folder"), U_DIM, 0); path_wrap(x, y + lh(F_SMALL), F_SMALL, s->dir, U_TEXT, w, 3); } } break;
        case AC_MOD_IMPORT: textt(x, y, F_SMALL, L("Pasta dos mods deste jogo", "This game's mods folder"), U_DIM, w); path_wrap(x, y + lh(F_SMALL) + 2, F_SMALL, mods_where(g), U_TEXT, w, 4); break;
        case AC_CH_IMPORT: snprintf(v, sizeof v, "%s.txt", mc_build_of(g)); textt(x, y, F_SMALL, L("Nome que o arquivo precisa ter", "The name the file needs"), U_DIM, w); textt(x, y + lh(F_SMALL) + 2, F_SMALL, v, U_TEXT, w); break;
        case AC_REBUILD: { char st[80]; SDL_Color sc; status_of(g, st, sizeof st, &sc); y += kit_fact(x, y, w, L("Estado", "State"), st, sc); version_text(version_of(g->name), v, sizeof v); kit_fact(x, y, w, L("Versão", "Version"), v, U_TEXT); break; }
        case AC_WHERE: y += path_wrap(x, y, F_SMALL, g->dir, U_TEXT, w, 5) + 16; y += kit_fact(x, y, w, L("Tamanho", "Size"), r->val, U_TEXT); y += kit_fact(x, y, w, "Title ID", g->tid, U_TEXT);
            y += 16; textt(x, y, F_SMALL, L("Log da última partida, para relatar um problema", "The last run's log, to report a problem"), U_DIM, w); path_wrap(x, y + lh(F_SMALL) + 2, F_SMALL, "logs/last-run.log", U_TEXT, w, 1); break;
        case AC_REMOVE: size_text(game_bytes(g->dir), v, sizeof v); y += kit_fact(x, y, w, L("Libera", "Frees"), v, U_TEXT); snprintf(v, sizeof v, "%d", nbk); kit_fact(x, y, w, L("Cópias do save guardadas", "Save copies kept"), v, nbk ? U_TEXT : U_WARN); break;
        case AC_COPY: case AC_MOVE: {
            if (!ndu) du_build();
            int ch = kit_ch(1), cg = 8;
            for (int i = 0; i < ndu && y + ch <= foot; i++, y += ch + cg) { char sb[600]; ell_mid(F_TINY, du_path[i][0] ? du_path[i] : L("Escolher onde", "Pick where"), w - 90, sb, sizeof sb); kit_choice(x, y, w, ch, 0, gp_pane && i == gp_ch, du_label[i], sb); hit_fn(x, y, w, ch, tap_dest, i, 0); }
            break; }
    }
    if (act[0]) { hit_pad(x, foot - kit_bh(), w, kit_bh(), HP_A); kit_button(x, foot - kit_bh(), w, r->act == AC_REMOVE || r->act == AC_CH_DELFILE || r->act == AC_MOD_PURGE ? KB_BAD : KB_MAIN, 0, "A", act); }
}
static void gp_fix(void) { if (gp_row >= narow) gp_row = narow - 1; if (gp_row < 0) gp_row = 0; int i = gp_row; while (i < narow && !row_ok(&arow[i])) i++; if (i >= narow) { i = gp_row; while (i > 0 && !row_ok(&arow[i])) i--; } gp_row = i; }
static void gp_go(int k) { gp_sub = (k + GP_N) % GP_N; gp_row = 0; gp_pane = 0; ndu = 0; gsum_reset(); cache_clear(); }
static void game_open(int gi, int sub) { cur_game = gi; gs_load(&games[gi]); saves_scan(&games[gi]); gp_go(sub); go(SCR_GAME); }
static void scr_game(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG); kit_panel(0);
    int mark[GP_N] = {0}; if (stale_bits(g->dir) & (ST_CODE | ST_SHADERS | ST_HOST_MUST)) mark[GP_FILES] = KM_WARN;
    int y = kit_strip(36, GP_N, gp_sub, gp_icon, gp_go, mark), foot = kit_foot() - 20; char t[256]; pretty_name(g->name, t, sizeof t);
    y = kit_title(y, gp_icon, gp_sub, gp_sub == GP_HOME ? t : gp_name(gp_sub), "");
    gp_rows(g); gp_fix();
    rows_draw(g, y, foot); gp_panel(g, KPX + 40, DW - KPX - 90, 36);
    const arow_t *r = gp_row < narow ? &arow[gp_row] : NULL; const char *h[10]; int k = 0;
    if (gp_pane) { const char *hp[] = {"A", L("Escolher", "Choose"), "B", L("Voltar à lista", "Back to the list"), ""}; hints(hp); return; }
    if (r && (row_action(r)[0] || r->type == RW_ACT)) { h[k++] = "A"; h[k++] = r->act == AC_PLAY ? L("Jogar", "Play") : r->act == AC_GO ? L("Abrir", "Open") : r->act == AC_COPY || r->act == AC_MOVE ? L("Escolher onde", "Pick where") : row_action(r); }
    if (r && r->act == AC_MOD_TOGGLE && !strcmp(r->val, L("Sim", "On"))) { h[k++] = "X"; h[k++] = L("Subir na ordem", "Move up"); }
    if (gp_sub != GP_HOME) { h[k++] = "Y"; h[k++] = L("Jogar", "Play"); }
    h[k++] = "B"; h[k++] = L("Biblioteca", "Library"); h[k] = ""; hints(h);
}
static void steam_off(void) {
    game_t *g = gpage(); char err[300] = ""; if (!g || !g->dir[0]) return;
    int r = steam_remove_under(g->dir, err, sizeof err); char s[200]; snprintf(s, sizeof s, "%s%s", L("Atalho removido da Steam", "Shortcut removed from Steam"), steam_when()); if (r < 0) say_err(err); else say_ok(s); gsum_reset();
}
static void steam_on(const game_t *g) {
    char err[300] = "", s[200]; int r = steam_add(g, err, sizeof err);
    snprintf(s, sizeof s, "%s%s", r == 2 ? L("Atalho adicionado à Steam", "Shortcut added to Steam") : L("Imagens refeitas", "Images made again"), steam_when());
    if (r) say_ok(s); else say_err(err);
    gsum_reset();
}
// the in-game menu writes the same game.env and settings.ini: read again after a run, or the next change on this page wrote the options as they were before it
static void gp_play(game_t *g) { cache_clear(); play_game(g); gs_load(g); gsum_reset(); }
static void gp_do(arow_t *r) {   // A on a row
    game_t *g = gpage(); if (!g) return;
    if (mc_do(r)) { gsum_reset(); cache_clear(); return; }
    switch (r->act) {
        case AC_PLAY: gp_play(g); break;
        case AC_GO: gp_go(r->arg); break;
        case AC_GS: gs_sel = 0; gs_pane = 0; gs_cat = r->arg; gs_filter(); go(SCR_GAMESET); break;
        case AC_COPYNOW: save_backup(); gsum_reset(); break;
        case AC_RESTORE: snprintf(restore_pick, sizeof restore_pick, "%s", bk_name[r->arg]); ask(L("Trazer esta cópia de volta? O save de agora fica guardado ao lado (save.before-restore).", "Bring this copy back? The save of now is kept beside it (save.before-restore)."), save_restore); break;
        case AC_ES_PICK: pick_start(PICK_SAVE); break;
        case AC_ES: es_ask(r->arg); break;
        case AC_END: rend_fill(g, run_last(g->dir)); rend.on = rend.kind != EN_NONE; break;
        case AC_STEAM: if (steam_has(g)) ask(L("Tirar o atalho deste jogo da Steam? O jogo continua instalado aqui.", "Take this game's shortcut out of Steam? The game stays installed here."), steam_off); else steam_on(g); break;
        case AC_STEAM_ART: steam_on(g); break;
        case AC_COPY: case AC_MOVE: dest_for = r->act == AC_COPY ? 1 : 2; if (!ndu) du_build(); gp_pane = 1; gp_ch = 0; break;
        case AC_REMOVE: un_ask(cur_game); break;   // the same as Install › Uninstall: the save first
        case AC_REBUILD: { int sb = stale_bits(g->dir);
            ask(sb & (ST_CODE | ST_SHADERS) ? L("Atualizar este jogo agora? Ele é refeito com o perfil novo; os saves ficam.", "Update this game now? It is made again with the new profile; the saves stay.")
                : sb & ST_HOST ? L("Fazer o host deste jogo de novo? Leva alguns minutos.", "Make this game's host again? It takes a few minutes.")
                : L("Refazer este jogo agora? Pode levar de alguns minutos a meia hora; os saves ficam.", "Make this game again now? It can take from a few minutes to half an hour; the saves stay."), do_rebuild); break; }
    }
}
static void gp_dest(int i) {   // where the copy or the move goes
    gp_pane = 0; if (i < 0 || i >= ndu) return;
    if (!du_path[i][0]) { pick_start(PICK_COPYDEST); return; }
    char p[1024]; snprintf(p, sizeof p, "%s", du_path[i]); copy_to(p);
}
static void tap_dest(int i) { if (gp_row < narow && (arow[gp_row].act == AC_COPY || arow[gp_row].act == AC_MOVE)) dest_for = arow[gp_row].act == AC_COPY ? 1 : 2; gp_dest(i); }
static void game_handle(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    if (gp_pane) {
        if (edge_up() && gp_ch > 0) gp_ch--;
        if (edge_down() && gp_ch < ndu - 1) gp_ch++;
        if (press_a()) { gp_dest(gp_ch); return; }
        if (press_b() || edge_left()) gp_pane = 0;
        return;
    }
    if (press_lt() || press_lb()) { gp_go(gp_sub - 1); return; }
    if (press_rt() || press_rb()) { gp_go(gp_sub + 1); return; }
    if (press_b()) { go(SCR_LIB); return; }
    if (press_y() && gp_sub != GP_HOME) { gp_play(g); return; }
    gp_rows(g); gp_fix();
    if (edge_up()) { int i = gp_row - 1; while (i >= 0 && !row_ok(&arow[i])) i--; if (i >= 0) gp_row = i; }
    if (edge_down()) { int i = gp_row + 1; while (i < narow && !row_ok(&arow[i])) i++; if (i < narow) gp_row = i; }
    if (gp_row >= narow) return;
    if (press_a()) { gp_do(&arow[gp_row]); return; }
    if (press_x() && arow[gp_row].act == AC_MOD_TOGGLE && gp_row > 0 && arow[gp_row - 1].act == AC_MOD_TOGGLE && !strcmp(arow[gp_row].val, L("Sim", "On"))) { mc_up(&arow[gp_row]); gp_row--; cache_clear(); }
}
// ---------- the header of the three pages (Library, Install, Settings; L / R) and the library's views: carousel, grid, list
static void tap_tab(int i) { if (scr != i) { go(i); if (i == SCR_INSTALL && inst_running()) inst_set(IF_QUEUE); } }
// the new version of the app, from x0 to the right edge: its number, how much of it came and a bar; then that it is ready (a tap asks to restart).
// Less room, or larger letters: the version alone goes first, then the percentage is what stays
static void tap_dl(int i) { (void)i; if (upd.st == UP_READY) upd_action(); }
static void header_dl(int x0, int cy) {
    const char *v = upd.tag[0] == 'v' ? upd.tag + 1 : upd.tag; int room = DW - 50 - x0, f = F_TINY, th = lh(f);
    if (upd.st == UP_READY) {
        char t[100]; snprintf(t, sizeof t, L("Versão %s pronta", "Version %s ready"), v); f = F_SMALL; th = lh(f);
        int w = text_w(f, t) + 66;
        if (w > room) { snprintf(t, sizeof t, "%s %s", v, L("pronta", "ready")); w = text_w(f, t) + 66; }
        if (w > room) { snprintf(t, sizeof t, "%s", L("Pronta", "Ready")); w = text_w(f, t) + 66; if (w > room) return; }
        int x = DW - 50 - w, h = th + 20; rrect(x, cy - h / 2, w, h, h / 2, mixc(U_BG, U_OK, 34)); hit_fn(x, 10, w, 84, tap_dl, 0, 0);
        check_mark_c(x + 18, cy - 12, 24, U_OK); textt(x + 48, cy - th / 2, f, t, U_OK, 0); return;
    }
    char a[60], b[60]; int pct = upd.app_size > 0 ? (int)(100 * upd.got / upd.app_size) : -1; if (pct > 100) pct = 100;
    long long g = (upd.got + (1 << 19)) >> 20, tot = (upd.app_size + (1 << 19)) >> 20;
    snprintf(a, sizeof a, "%s %s", L("Versão", "Version"), v);
    if (pct >= 0) snprintf(b, sizeof b, L("%lld de %lld MB", "%lld of %lld MB"), g, tot); else snprintf(b, sizeof b, "%lld MB", g);
    char m[60]; if (pct >= 0) snprintf(m, sizeof m, L("%lld de %lld MB", "%lld of %lld MB"), tot, tot); else snprintf(m, sizeof m, "9999 MB");
    int full = text_w(f, m) + 8, w = text_w(f, a) + 24 + full + 44;   // the box keeps its width as the number grows
    if (w > room) { snprintf(a, sizeof a, "%s", v); w = text_w(f, a) + 24 + full + 44; }
    if (w > room) { a[0] = 0; if (pct >= 0) snprintf(b, sizeof b, "%d%%", pct); w = text_w(f, "100%") + 60; if (w > room) return; }
    int h = th + 34, x = DW - 50 - w, y = cy - h / 2; rrect(x, y, w, h, 16, U_CARD);
    if (a[0]) textt(x + 22, y + 9, f, a, U_TEXT, 0);
    textt(x + w - 22 - text_w(f, b), y + 9, f, b, U_DIM, 0);
    int bw = w - 44, by = y + h - 17; rrect(x + 22, by, bw, 8, 4, U_LINE);
    if (pct >= 0) { int k = bw * pct / 100; if (k > 0) rrect(x + 22, by, k < 8 ? 8 : k, 8, 4, U_ACC); }
    else rrect(x + 22 + (int)(sdl.GetTicks() / 5 % (uint32_t)(bw - 60)), by, 60, 8, 4, U_ACC);
}
static void header(int section) {
    if (section == 0) vgrad(0, 0, DW, 120, U_HEAD, alpha(U_BG, 0)); else fill(0, 0, DW, 104, U_HEAD);
    const char *tabs[3] = {L("Biblioteca", "Library"), L("Instalar", "Install"), L("Configurações", "Settings")}; static const int ic[3] = {KI_TILES, KI_DOWN, KI_GEAR};
    int cy = 52, h = lh(F_ROW) + 14, s = font_px(F_ROW) * 4 / 10, x = KX;
    x += textt(x, cy - lh(F_BIG) / 2, F_BIG, "PEANUTS NATIVE", U_TEXT, 0) + 36;
    x += glyph(x, cy, "LB") + 16;
    for (int i = 0; i < 3; i++) {
        int w = text_w(F_ROW, tabs[i]) + 2 * s + 58, on = i == section; SDL_Color tc = on ? U_TEXT : U_DIM;
        if (on) rrect(x, cy - h / 2, w, h, h / 2, U_SELFILL);
        hit_fn(x, 10, w, 84, tap_tab, i, 0);
        kit_icon(ic[i], x + 22 + s, cy, s, tc, on ? U_SELFILL : U_HEAD);
        textt(x + 34 + 2 * s, cy - lh(F_ROW) / 2, F_ROW, tabs[i], tc, 0);
        x += w + 8;
    }
    x += glyph(x + 8, cy, "RB") + 8;
    int dl = upd.st == UP_DL || upd.st == UP_READY;
    if (dl && !(bld.active && sdl.GetTicks() / 4000 % 2)) { header_dl(x + 22, cy); return; }   // with an installation too, the two take turns
    if (!bld.active) return;
    // the installation: the game and its step in the room the tabs leave; the name shortens, then it goes
    int room = DW - 50 - (x + 30), pct = prog.pct > 0 ? prog.pct : 0, w = 0; char nm[256] = "", t[300]; qapp_name(nm, sizeof nm); int cut = (int)strlen(nm);
    for (;;) {
        if (nm[0]) snprintf(t, sizeof t, "%s  ·  %d%%", nm, pct); else snprintf(t, sizeof t, "%s %d%%", L("Instalando", "Installing"), pct);
        w = text_w(F_SMALL, t) + 62; if (w <= room) break;
        if (nm[0] && cut > 10) { cut -= 3; while (cut > 0 && ((unsigned char)nm[cut] & 0xC0) == 0x80) cut--; snprintf(nm + cut, sizeof nm - cut, "…"); continue; }
        if (nm[0]) { nm[0] = 0; continue; }
        snprintf(t, sizeof t, "%d%%", pct); w = text_w(F_SMALL, t) + 62; break;
    }
    if (w > room) return;
    int px = DW - 50 - w, ph = lh(F_SMALL) + 16; rrect(px, cy - ph / 2, w, ph, ph / 2, mixc(U_BG, U_ACC, 28));
    circle(px + 26, cy, 6, U_ACC); textt(px + 42, cy - lh(F_SMALL) / 2, F_SMALL, t, U_TEXT, 0); fill(px + 22, cy + ph / 2 - 5, (w - 44) * pct / 100, 3, U_ACC);
}
static void add_tile(int x, int y, int w, int h, int selected) {
    rrect(x, y, w, h, w / 14, selected ? U_CARD2 : U_CARD);
    rframe(x, y, w, h, w / 14, 2, selected ? U_ACC : U_LINE);
    int fi = w > 300 ? F_ROW : F_SMALL, two = text_w(fi, L("Instalar jogos", "Install games")) > w - 24, th = lh(fi) * (two ? 2 : 1), r = w / 8, cx = x + w / 2, cy = y + (h - 2 * r - 14 - th) / 2 + r;
    circle(cx, cy, r, selected ? U_ACC : U_CARD2); fill(cx - r / 2, cy - 3, r, 6, U_TEXT); fill(cx - 3, cy - r / 2, 6, r, U_TEXT);
    int ty = cy + r + 14 + font_shift[fi]; if (two) { text_center(cx, ty, fi, L("Instalar", "Install"), U_TEXT); text_center(cx, ty + lh(fi), fi, L("jogos", "games"), U_TEXT); } else text_center(cx, ty, fi, L("Instalar jogos", "Install games"), U_TEXT);
}
static void lib_line(const game_t *g, char *o, size_t n) {   // under a game's name: its version, how long and when it was played
    char v[120], du[60], wh[60]; version_text(version_of(g->name), v, sizeof v); const playt_t *pt = g->dir[0] ? play_time(g->dir) : NULL;
    if (pt && pt->runs) { fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(o, n, "%s  ·  %s  ·  %s", v, du, wh); } else snprintf(o, n, "%s  ·  %s", v, L("Nunca jogado", "Never played"));
}
static void lib_open_at(int k) { if (lib_sel < ngames) game_open(lib_sel, k); }
static void lib_chips(const game_t *g, int cx, int y) {   // more detail: what the game has set, each a way into that part of its page
    static const int k[4] = {GP_SET, GP_MODS, GP_SAVES, GP_STEAM}; char t[4][160]; int w[4], tot = -14, h = lh(F_SMALL) + 24; SDL_Color c;
    for (int i = 0; i < 4; i++) { gp_line(g, k[i], 1, t[i], sizeof t[i], &c); w[i] = text_w(F_SMALL, t[i]) + 84; tot += w[i] + 14; }
    for (int i = 0, x = cx - tot / 2; i < 4; x += w[i] + 14, i++) { rrect(x, y, w[i], h, 14, alpha(U_CARD, 235)); hit_fn(x, y, w[i], h, lib_open_at, k[i], 0); gp_icon(k[i], x + 36, y + h / 2, 14, U_ACC, U_CARD); textt(x + 62, y + 12, F_SMALL, t[i], U_TEXT, 0); }
}
static void lib_carousel(void) {
    int n = lib_n(), s = lib_sel, det = ui_detail && s < ngames;
    if (s < ngames) lib_backdrop(&games[s]);
    header(0);
    // the covers take what the words under them leave: the name, its line, the chips with more detail, the dots
    int hT = lh(F_TITLE), hS = lh(F_SMALL), under = 26 + hT + 6 + hS + 10 + (ui_detail ? 16 + hS + 24 : 0) + 34 + 20, chip_h = hS + 10;
    int big = kit_foot() - 104 - under - chip_h - 30; if (big > 450) big = 450;
    int y0 = 104 + (kit_foot() - 104 - under - chip_h - 24 - big) / 2 + chip_h + 12, cy = y0 + big / 2, small = big * 6 / 10, gap = 40;
    for (int d = -3; d <= 3; d++) {
        int i = s + d; if (i < 0 || i >= n) continue;
        int sz = d ? small : big;
        int cx = DW / 2 + (d == 0 ? 0 : (d > 0 ? 1 : -1) * (big / 2 + gap + small / 2 + (abs(d) - 1) * (small + gap)));
        int x = cx - sz / 2, y = cy - sz / 2;
        hit_sel(x, y, sz, sz, &lib_sel, i, HP_A, HF_TAP2);   // a cover beside: it comes to the middle; the one in the middle: Play
        if (i == ngames) { add_tile(x, y, sz, sz, d == 0); continue; }
        if (d == 0) rrect(x - 10, y - 10, sz + 20, sz + 20, 26, U_ACC);
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, d ? 150 : 255);
    }
    int y = y0 + big + 26;
    if (s < ngames) {
        const game_t *g = &games[s]; char t[256], st[80], line[300]; SDL_Color sc;
        pretty_name(g->name, t, sizeof t); status_of(g, st, sizeof st, &sc); lib_line(g, line, sizeof line);
        if (s == lib_recent()) { const char *c = L("Continuar jogando", "Continue playing"); int w = text_w(F_TINY, c) + 36, h = lh(F_TINY) + 8, cy2 = y0 - 22 - h; rrect(DW / 2 - w / 2, cy2, w, h, h / 2, U_ACC); text_center(DW / 2, cy2 + 4 + font_shift[F_TINY], F_TINY, c, U_ONBAN); }
        char te[300]; ell_end(F_TITLE, t, DW - 200, te, sizeof te); text_center(DW / 2, y + font_shift[F_TITLE], F_TITLE, te, U_TEXT); y += hT + 6;
        int lw = text_w(F_SMALL, line), sw = text_w(F_SMALL, st) + 36, lx = DW / 2 - (lw + 22 + sw) / 2;
        textt(lx, y + 5, F_SMALL, line, U_DIM, 0); rrect(lx + lw + 22, y, sw, hS + 10, (hS + 10) / 2, mixc(U_BG, sc, 24)); textt(lx + lw + 40, y + 5, F_SMALL, st, sc, 0); y += hS + 10;
        if (det) { lib_chips(g, DW / 2, y + 16); }
    } else {
        text_center(DW / 2, y + font_shift[F_TITLE], F_TITLE, ngames ? L("Instalar mais jogos", "Install more games") : L("Nenhum jogo instalado ainda", "No games installed yet"), U_TEXT); y += hT + 6;
        text_center(DW / 2, y + 5 + font_shift[F_SMALL], F_SMALL, L("Escolha os jogos da sua pasta e o Peanuts prepara cada um", "Pick games from your folder and Peanuts prepares each one"), U_DIM);
    }
    // the position: one dot a game
    int dots = n > 24 ? 24 : n, dx = DW / 2 - dots * 11, dy = y0 + big + under - 26;
    for (int i = 0; i < dots; i++) { int on = i == (s * dots / (n ? n : 1)); circle(dx + i * 22 + 11, dy, on ? 6 : 4, on ? U_ACC : U_FAINT); }
}
static void lib_grid(void) {
    header(0);
    int cols = 6, sz = 262, gx = 40, x0 = (DW - (cols * sz + (cols - 1) * gx)) / 2, th = lh(F_SMALL) + (ui_detail ? lh(F_TINY) : 0) + 14, y0 = 126, gy = 26;
    int rows_vis = (kit_foot() - 6 - y0 + gy) / (sz + th + gy); if (rows_vis < 1) rows_vis = 1;
    int n = lib_n(), row = lib_sel / cols, nrow = (n + cols - 1) / cols, top = kit_first(row, nrow, rows_vis);
    for (int i = top * cols; i < n && i < (top + rows_vis) * cols; i++) {
        int c = i % cols, r = i / cols - top, x = x0 + c * (sz + gx), y = y0 + r * (sz + th + gy), on = i == lib_sel;
        hit_sel(x, y, sz, sz + th, &lib_sel, i, HP_A, HF_TAP2);
        if (i == ngames) { add_tile(x, y, sz, sz, on); continue; }
        if (on) rrect(x - 8, y - 8, sz + 16, sz + 16, 22, U_ACC);
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, 255);
        char t[256], st[80]; SDL_Color sc; pretty_name(games[i].name, t, sizeof t); status_of(&games[i], st, sizeof st, &sc);
        int dot = !ui_detail && !kit_same(sc, U_OK);   // less detail: a dot only on a game that has something to say
        if (dot) circle(x + 8, y + sz + 14 + lh(F_SMALL) / 2, 6, sc);
        textt(x + (dot ? 26 : 0), y + sz + 14, F_SMALL, t, on ? U_TEXT : U_DIM, sz - (dot ? 26 : 0));
        if (ui_detail) { circle(x + 7, y + sz + 14 + lh(F_SMALL) + lh(F_TINY) / 2, 5, sc); textt(x + 22, y + sz + 14 + lh(F_SMALL), F_TINY, st, U_FAINT, sz - 22); }
    }
    kit_scroll(DW - 40, y0, rows_vis * (sz + th + gy) - gy, top, rows_vis, nrow);
}
static void lib_list(void) {
    kit_panel(104); header(0);
    int y = 126, foot = kit_foot() - 20, rh = ui_detail ? lh(F_ROW) + lh(F_SMALL) + 26 : kit_rh() + 8, n = lib_n(), vis = (foot - y + KG) / (rh + KG), top = kit_first(lib_sel, n, vis), cs = rh - 16;
    for (int i = top; i < n && i < top + vis; i++) {
        int ry = y + (i - top) * (rh + KG), st = i == lib_sel, nx = KX + 8 + cs + 20;
        kit_card(KX, KW, ry, rh, st); hit_sel(KX, ry, KW, rh, &lib_sel, i, HP_A, HF_TAP2);
        if (i == ngames) { int cx = KX + 8 + cs / 2, cy = ry + rh / 2; circle(cx, cy, 26, st ? mixc(U_SELFILL, U_BG, 40) : U_CARD2); fill(cx - 13, cy - 3, 26, 6, U_TEXT); fill(cx - 3, cy - 13, 6, 26, U_TEXT); textt(nx, text_mid(ry, rh, F_ROW), F_ROW, L("Instalar jogos", "Install games"), U_TEXT, 0); continue; }
        draw_cover(games[i].tid, games[i].dir, games[i].name, KX + 8, ry + 8, cs, cs, 255);
        char t[256], sn[80], sub[300]; SDL_Color sc; pretty_name(games[i].name, t, sizeof t); status_of(&games[i], sn, sizeof sn, &sc); lib_line(&games[i], sub, sizeof sub);
        int ok = kit_same(sc, U_OK), pw = ui_detail || !ok ? text_w(F_SMALL, sn) + 30 : 0, room = KX + KW - 28 - pw - 20 - nx;
        if (pw) { circle(KX + KW - 28 - pw + 8, ry + rh / 2, 6, sc); textt(KX + KW - 28 - pw + 26, text_mid(ry, rh, F_SMALL), F_SMALL, sn, sc, 0); }
        if (ui_detail) { textt(nx, ry + 13, F_ROW, t, U_TEXT, room); textt(nx, ry + 13 + lh(F_ROW), F_SMALL, sub, st ? U_TEXT : U_DIM, room); }
        else textt(nx, text_mid(ry, rh, F_ROW), F_ROW, t, U_TEXT, room);
    }
    kit_scroll(KX + KW + 14, y, vis * (rh + KG) - KG, top, vis, n);
    // the game under the focus, on the panel
    int x = KPX + 40, w = DW - KPX - 90, py = 130; foot = kit_foot() - 26;
    hit_pad(KPX, 104, DW - KPX, kit_foot() - 104, lib_sel < ngames ? HP_X : HP_A);   // the panel: the game's page (or Install games)
    if (lib_sel >= ngames) { kit_head(x, py, w, L("Instalar jogos", "Install games"), L("Os jogos da sua pasta, com os updates e DLCs encontrados.", "The games in your folder, with the updates and DLC found."), 4); return; }
    const game_t *g = &games[lib_sel]; char t[256], st[80], why[200], a[160]; SDL_Color sc; pretty_name(g->name, t, sizeof t); status_of(g, st, sizeof st, &sc); status_reason(g, why, sizeof why);
    int fh = lh(F_SMALL) + 8, nf = ui_detail ? 8 : 2, plain = kit_same(sc, U_OK), nl = wrap_count(F_BIG, t, w, 2), below = 24 + nl * lh(F_BIG) + 12 + (plain ? 0 : 2 * lh(F_SMALL) + 10) + nf * fh, cs2 = foot - py - below; if (cs2 > 400) cs2 = 400; if (cs2 < 160) cs2 = 160;
    draw_cover(g->tid, g->dir, t, x + (w - cs2) / 2, py, cs2, cs2, 255); py += cs2 + 24;
    py += text_wrap(x, py + font_shift[F_BIG], F_BIG, t, U_TEXT, w, lh(F_BIG), 2) + 12;
    if (!plain) py += text_wrap(x, py + font_shift[F_SMALL], F_SMALL, why, sc, w, lh(F_SMALL), 2) + 10;
    const playt_t *pt = play_time(g->dir); fmt_dur(pt->total, a, sizeof a); py += kit_fact(x, py, w, L("Tempo jogado", "Time played"), a, U_TEXT); fmt_when(pt->last, a, sizeof a); py += kit_fact(x, py, w, L("Última vez", "Last played"), a, U_TEXT);
    if (ui_detail) for (int k = GP_SET; k < GP_N && py + fh <= foot; k++) { gp_line(g, k, 0, a, sizeof a, &sc); py += kit_fact(x, py, w, gp_name(k), a, kit_same(sc, U_DIM) ? U_TEXT : sc); }
    if (ui_detail && py + fh <= foot) { version_text(version_of(g->name), a, sizeof a); kit_fact(x, py, w, L("Versão", "Version"), a, U_TEXT); }
}
static void scr_lib(void) {
    fill(0, 0, DW, DH, U_BG);
    if (lib_sel >= lib_n()) lib_sel = lib_n() - 1;
    if (lib_sel < 0) lib_sel = 0;
    if (lib_view_r == 0) lib_carousel(); else if (lib_view_r == 1) lib_grid(); else lib_list();
    if (lib_sel < ngames) { const char *h[] = {"A", L("Jogar", "Play"), "X", L("Página do jogo", "Game page"), "Y", L("Mudar vista", "Change view"), "B", L("Sair", "Quit"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Instalar jogos", "Install games"), "Y", L("Mudar vista", "Change view"), "B", L("Sair", "Quit"), ""}; hints(h); }
}
static void lib_handle(void) {
    if (press_start() && ngames) { steam_all(); return; }
    int n = lib_n();
    if (lib_view_r == 1) {
        if (edge_left() && lib_sel > 0) lib_sel--;
        if (edge_right() && lib_sel < n - 1) lib_sel++;
        if (edge_up() && lib_sel >= 6) lib_sel -= 6;
        if (edge_down()) { lib_sel += 6; if (lib_sel > n - 1) lib_sel = n - 1; }
    } else if (lib_view_r == 0) {
        if (edge_left() && lib_sel > 0) lib_sel--;
        if (edge_right() && lib_sel < n - 1) lib_sel++;
    } else {
        if (edge_up() && lib_sel > 0) lib_sel--;
        if (edge_down() && lib_sel < n - 1) lib_sel++;
    }
    if (press_y()) { lib_view_r = (lib_view_r + 1) % 3; save_config(); cache_clear(); }
    if (press_b()) { ask_quit(); return; }
    if (press_a()) {
        if (lib_sel >= ngames) { tap_tab(SCR_INSTALL); return; }
        cache_clear(); play_game(&games[lib_sel]); scan_library(); gsum_reset();
    }
    if (press_x() && lib_sel < ngames) game_open(lib_sel, GP_HOME);
}

// ---------- a build that failed, in plain words: what went wrong, what helps, Try again / See log
static void err_plain(const char *e, const char **what, const char **help) {
    char l[400]; snprintf(l, sizeof l, "%s", e ? e : ""); for (char *c = l; *c; c++) *c = (char)tolower((unsigned char)*c);
    if (strstr(l, "[red] dlc: ")) {   // pn_dlc.py: "<what stopped> (1 of 3) | <file>: <the importer's words>"
        static char w[300]; const char *f = e ? strstr(e, " | ") : NULL; char nm[160] = ""; if (f) { snprintf(nm, sizeof nm, "%s", f + 3); char *x = strstr(nm, ": "); if (x) *x = 0; }
        const char *why = f ? strstr(f, ": ") : NULL;
        if (strstr(l, "not enough room")) { *what = L("Falta espaço no disco para a DLC.", "There is not enough room on the disk for the DLC."); *help = L("Libere espaço e tente de novo. O jogo instalado não mudou.", "Free some space and try again. The installed game did not change."); return; }
        if (nm[0]) { snprintf(w, sizeof w, "%s %s", L("Não entrou:", "It did not go in:"), nm); *what = w; } else *what = L("A DLC não entrou.", "The DLC did not go in.");
        if (why && (strcasestr(why, "key") || strcasestr(why, "ticket") || strcasestr(why, "decrypt"))) *help = L("O prod.keys não abre este arquivo: use um tirado do seu console, de um firmware mais novo.", "The prod.keys does not open this file: use one from your console, from a newer firmware.");
        else if (strstr(l, "the others did")) *help = L("As outras DLCs entraram e ficam. Confira se este arquivo está inteiro; o motivo está no log.", "The other DLC went in and stays. Check that this file is whole; the log says why.");
        else *help = L("O jogo instalado não mudou. Confira se o arquivo está inteiro e é deste jogo; o motivo está no log.", "The installed game did not change. Check that the file is whole and of this game; the log says why.");
        return;
    }
    // The importer's errors begin with the game file's name ("nup: Dead Space.nsp: the base game is damaged: ..."): it is shown, and taken out of the text, or a word of the
    // name would pick the reason ("space", "key", "base")
    static char file[200]; file[0] = 0;
    static const char *ext[] = {".nsp: ", ".xci: ", ".nsz: ", ".xcz: "};
    for (size_t i = 0; i < sizeof ext / sizeof *ext && !file[0]; i++) {
        char *x = strstr(l, ext[i]); if (!x) continue;
        char *b = x; while (b > l && strncmp(b, ": ", 2)) b--;
        if (!strncmp(b, ": ", 2)) b += 2; else if (!strncmp(b, "[red] ", 6)) b += 6;
        char *sl = b; for (char *c = b; c < x; c++) if (*c == '/') sl = c + 1;
        snprintf(file, sizeof file, "%.*s", (int)(x + 4 - sl), e + (sl - l));
        memmove(b, x + 6, strlen(x + 6) + 1);
    }
    // a game file that is damaged or cut (nx_verify.c, nx_nca.c): before the keys, whose word some of these have
    if (strstr(l, "damaged") || strstr(l, "cut off") || strstr(l, "cut short") || strstr(l, "not an nsp or xci") || strstr(l, "checksum")) {
        static char w[400]; int k = strstr(l, "the update") ? 1 : strstr(l, "the dlc") ? 2 : strstr(l, "the base game") ? 0 : 3;
        const char *pt[] = {"O arquivo do jogo base está danificado ou incompleto", "O arquivo do update está danificado ou incompleto", "O arquivo da DLC está danificado ou incompleto", "Um arquivo do jogo está danificado ou incompleto"};
        const char *en[] = {"The base game's file is damaged or incomplete", "The update's file is damaged or incomplete", "The DLC's file is damaged or incomplete", "A game file is damaged or incomplete"};
        snprintf(w, sizeof w, file[0] ? "%s: %s" : "%s.", L(pt[k], en[k]), file); *what = w;
        *help = L("Copie o arquivo de novo para o console e tente outra vez. Se repetir, a cópia original também está com defeito.", "Copy the file to the console again and try once more. If it happens again, the original copy is bad too."); return;
    }
    if (strstr(l, "is not the one this update was made for")) { *what = L("O update não é deste jogo base.", "The update is not for this base game."); *help = L("Use o jogo base e o update da mesma edição (mesmo Title ID).", "Use the base game and the update of the same edition (the same title ID)."); return; }
    if (strstr(l, "space") || strstr(l, "enospc") || strstr(l, "espa")) { *what = L("Faltou espaço no disco.", "The disk ran out of space."); *help = L("Libere espaço (ou mude o destino em Configurações) e tente de novo.", "Free some space (or change the destination in Settings) and try again."); return; }
    // (" key", not "key": Donkey Kong)
    if (strstr(l, "keys") || strstr(l, " key") || strstr(l, "chave")) { *what = L("As chaves (prod.keys) não abrem este jogo.", "The keys (prod.keys) do not open this game."); *help = L("Use um prod.keys tirado do seu console, de um firmware igual ou mais novo que o do jogo.", "Use a prod.keys from your console, from a firmware as new as the game's or newer."); return; }
    if (strstr(l, "no base") || strstr(l, "base game's nsp") || (strstr(l, "base") && strstr(l, "not found"))) { *what = L("O arquivo do jogo base não foi achado.", "The base game's file was not found."); *help = L("Confira se o .nsp / .xci ainda está na pasta dos jogos.", "Check that the .nsp / .xci is still in the games folder."); return; }
    if (strstr(l, "is none of the profile") || strstr(l, "not supported") || strstr(l, "version") || strstr(l, "build v")) { *what = L("Esta versão do jogo não é a que o perfil conhece.", "This version of the game is not the one the profile knows."); *help = L("Instale com o update que o perfil suporta (ou sem ele).", "Install with the update the profile supports (or without it)."); return; }
    if (strstr(l, "shader")) { *what = L("A tradução dos shaders falhou.", "Translating the shaders failed."); *help = L("Tente de novo; se repetir, o log ajuda a relatar o problema.", "Try again; if it happens again, the log helps report it."); return; }
    if (strstr(l, "host")) { *what = L("O programa do jogo (host) não compilou.", "The game's program (host) did not build."); *help = L("Atualize as ferramentas em Configurações e tente de novo.", "Update the tools in Settings and try again."); return; }
    if (strstr(l, "memory") || strstr(l, "killed") || strstr(l, "mem")) { *what = L("Faltou memória.", "It ran out of memory."); *help = L("Feche outros programas (e o jogo) e tente de novo.", "Close other programs (and the game) and try again."); return; }
    if (strstr(l, "interrupted")) { *what = L("A instalação foi interrompida.", "The installation was interrupted."); *help = L("Tente de novo: ela começa do início.", "Try again: it starts over."); return; }
    *what = L("A instalação parou com um erro.", "The installation stopped with an error."); *help = L("Tente de novo. Se repetir, veja o log: as últimas linhas dizem o que houve.", "Try again. If it happens again, see the log: its last lines say what happened.");
}
static void fail_draw(void) {
    const char *what, *help; err_plain(fail_err, &what, &help); char t[400]; snprintf(t, sizeof t, "%s %s", L("A instalação parou:", "The installation stopped:"), fail_name[0] ? fail_name : fail_app);
    int w = 1200, tw = w - 210, n1 = wrap_count(F_ROW, t, tw, 2), n2 = wrap_count(F_SMALL, what, tw, 2), n3 = wrap_count(F_SMALL, help, tw, 3);
    int h = 46 + n1 * lh(F_ROW) + 14 + (n2 + n3) * lh(F_SMALL) + 10 + (ui_detail ? 14 + 2 * lh(F_TINY) : 0) + 34 + kit_bh() + 46, x = (DW - w) / 2, y = (DH - h) / 2;
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 170});
    hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0);
    rrect(x, y, w, h, 30, U_CARD);
    circle(x + 92, y + 86, 34, U_BAD); text_center(x + 92, y + 62, F_BIG, "!", U_BG);
    int tx = x + 160, cy = y + 46;
    cy += text_wrap(tx, cy + font_shift[F_ROW], F_ROW, t, U_TEXT, tw, lh(F_ROW), 2) + 14;
    cy += text_wrap(tx, cy + font_shift[F_SMALL], F_SMALL, what, U_TEXT, tw, lh(F_SMALL), 2) + 10;
    cy += text_wrap(tx, cy + font_shift[F_SMALL], F_SMALL, help, U_DIM, tw, lh(F_SMALL), 3);
    if (ui_detail) text_wrap(tx, cy + 14 + font_shift[F_TINY], F_TINY, fail_err, U_FAINT, tw, lh(F_TINY), 2);
    int bw = (w - 50 * 2 - 24) / 2, by = y + h - 46 - kit_bh();
    hit_pad(x + 50, by, bw, kit_bh(), HP_A); hit_pad(x + 50 + bw + 24, by, bw, kit_bh(), HP_X);
    kit_button(x + 50, by, bw, KB_MAIN, 0, "A", L("Tentar de novo", "Try again")); kit_button(x + 50 + bw + 24, by, bw, KB_PLAIN, 0, "X", L("Ver log", "See log"));
    const char *hh[] = {"A", L("Tentar de novo", "Try again"), "X", L("Ver log", "See log"), "B", L("Fechar", "Close"), ""}; hints(hh);
}
static void fail_handle(void) {
    if (press_b()) { fail_open = 0; return; }
    if (press_x()) { fail_open = 0; go(SCR_LOG); return; }
    if (press_a()) {
        fail_open = 0;
        for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, fail_app)) {
            int busy = bld.active || qactive;
            if (!busy) for (int k = 0; k < ndet; k++) det[k].sel = 0;
            if (queue_add(i)) say_ok(busy ? L("De volta à fila", "Back in the queue") : L("A instalação recomeçou", "The installation started again"));
            return;
        }
        say_err(L("O arquivo do jogo não está mais na pasta", "The game's file is no longer in the folder"));
    }
}
static void ui_render(void) {
    hit_clear();
    if (ui_blank) { sdl.SetRenderDrawColor(ren, 0, 0, 0, 255); sdl.RenderClear(ren); sdl.RenderPresent(ren); return; }   // blanked while installing
    ui_blend(1);
    if (pick_active) scr_pick();
    else {
        switch (scr) {
            case SCR_LIB: scr_lib(); break;
            case SCR_INSTALL: scr_install(); break;
            case SCR_SETTINGS: scr_settings(); break;
            case SCR_GAME: scr_game(); break;
            case SCR_GAMESET: scr_gameset(); break;
            case SCR_WIZARD: scr_wizard(); break;
            case SCR_LOG: scr_log(); break;
            case SCR_PADMAP: scr_padmap(); break;
            case SCR_APPLY: scr_apply(); break;
        }
        job_card();
        if (clk.on) clk_draw();
        if (rend.on && !fail_open && !confirm_on && !notes_on) rend_draw();
        if (fail_open && !confirm_on && !notes_on) fail_draw();
        if (notes_on && !confirm_on) notes_draw();
        if (confirm_on) confirm_draw();
        toast();
    }
    if (!shot_hold) sdl.RenderPresent(ren);
}
// a folder of nxb.ini that was not there when the app opened (cfg_stand_in: a card mounted a little later, or put back in): taken back once it is
static void cfg_back(void) {
    static uint32_t at; uint32_t now = sdl.GetTicks(); if (now - at < 2000) return; at = now;
    if (bld.active || qactive || job.pid > 0 || pick_active || confirm_on || (scr != SCR_LIB && scr != SCR_INSTALL && scr != SCR_SETTINGS)) return;
    char *cur[3] = {games_dir, builds_dir, addons_dir}; int back = 0;
    for (int k = 0; k < 3; k++) {
        if (!cfg_lost[k].want[0] || strcmp(cur[k], cfg_lost[k].got)) continue;
        char par[1024]; snprintf(par, sizeof par, "%s", cfg_lost[k].want); char *sl = strrchr(par, '/'); if (sl && sl != par) *sl = 0;
        if (!is_dir(cfg_lost[k].want) && !(k == 1 && is_dir(par))) continue;
        snprintf(cur[k], 1024, "%s", cfg_lost[k].want); cfg_lost[k].want[0] = 0; back |= 1 << k;
    }
    if (!back) return;
    if (back & 2) mkdir_p(builds_dir);
    scan_library(); detect_games(); st_again = 1; cache_clear(); lib_sel = 0;
    say_ok(L("A pasta do cartão apareceu: usando ela de novo", "The card's folder is there again: using it"));
}
static void cfg_lost_say(void) {   // at the start, for a card: what stands in for it
    for (int k = 0; k < 2; k++) if (cfg_lost[k].want[0] && removable_path(cfg_lost[k].want)) {
        char s[1300]; snprintf(s, sizeof s, L("Não achei %s (cartão fora?). Quando ele voltar, uso de novo", "%s was not found (card out?). It is used again once it is back"), cfg_lost[k].want); say_warn(s); return;
    }
}
static void ui_handle(void) {
    job_pump(); cfg_back();
    if (confirm_on) { confirm_handle(); return; }
    if (notes_on) { notes_handle(); return; }
    if (fail_open && scr != SCR_LOG && !pick_active) { fail_handle(); return; }
    if (rend.on && scr != SCR_LOG && !pick_active) { rend_handle(); return; }
    if (clk.on) { clk_handle(); return; }
    if (scr < SCR_TOPS) {   // the three pages, L / R
        if (press_lb()) { tap_tab((scr + SCR_TOPS - 1) % SCR_TOPS); return; }
        if (press_rb()) { tap_tab((scr + 1) % SCR_TOPS); return; }
    }
    switch (scr) {
        case SCR_LIB: lib_handle(); break;
        case SCR_INSTALL: inst_handle(); break;
        case SCR_SETTINGS: settings_handle(); break;
        case SCR_GAME: game_handle(); break;
        case SCR_GAMESET: gameset_handle(); break;
        case SCR_WIZARD: wizard_handle(); break;
        case SCR_LOG: log_handle(); break;
        case SCR_PADMAP: padmap_handle(); break;
        case SCR_APPLY: apply_handle(); break;
    }
}
static void ui_start(void) { scr = wizard_done ? (ngames ? SCR_LIB : SCR_INSTALL) : SCR_WIZARD; write_lang(); cfg_lost_say(); }
