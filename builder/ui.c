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
// The colours, as Peanuts Android's themes have them (res/values/peanuts_themes.xml: 15 roles, Banana's bn_*): theme_apply() sets them.
//   bg the screen, card cards and dialogs, stroke a card's edge, tint tonal buttons / icon tiles / chips and the focused card, banana the one
//   primary button and the focus frame, on_banana the text on it, text / text2 the words, accent switches and the bar under the chosen tab,
//   leaf ready / done, danger a fault, warn_tint / danger_tint the cards that say so
static SDL_Color U_BG, U_BG2, U_CARD, U_CARD2, U_SEL, U_ACC, U_LINE, U_HEAD, U_TEXT, U_DIM, U_FAINT, U_OK, U_WARN, U_BAD,
    U_BANANA, U_ONBAN, U_ONLEAF, U_DTINT, U_WTINT, U_SELFILL;
typedef struct { const char *pt, *en; uint32_t bg, card, stroke, tint, banana, deep, onban, text, text2, accent, leaf, onleaf, danger, dtint, wtint, sel; } theme_t;   // sel: the Linux interface's selected fill (0: from the tint and the banana)
// The colours: the Linux interface's seven first (Blue the default), then Peanuts Android's ten (Classic the Android interface's default)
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
static int theme_light(void) { return U_BG.r + U_BG.g + U_BG.b > 3 * 128; }
static void theme_apply(void) {
    if (ui_theme < 0 || ui_theme >= NTHEMES) ui_theme = 0;
    const theme_t *t = &THEMES[ui_theme];
    U_BG = hexc(t->bg); U_CARD = hexc(t->card); U_LINE = hexc(t->stroke); U_CARD2 = hexc(t->tint); U_BANANA = hexc(t->banana); U_WARN = hexc(t->deep);
    U_ONBAN = hexc(t->onban); U_TEXT = hexc(t->text); U_DIM = hexc(t->text2); U_ACC = hexc(t->accent); U_OK = hexc(t->leaf); U_ONLEAF = hexc(t->onleaf);
    U_BAD = hexc(t->danger); U_DTINT = hexc(t->dtint); U_WTINT = hexc(t->wtint);
    U_BG2 = mixc(U_BG, U_CARD, 50); U_HEAD = U_BG; U_FAINT = mixc(U_DIM, U_BG, 38);
    U_SEL = U_CARD2; U_SEL.a = 254;   // a focused card: drawn by rrect (the Linux interface: a solid fill; Android's: the tint and the banana frame, its FocusFrame)
    U_SELFILL = t->sel ? hexc(t->sel) : mixc(U_CARD2, U_BANANA, 38);
}
static SDL_Color alpha(SDL_Color c, uint8_t a) { c.a = a; return c; }
static void ui_blend(int on) { if (sdl.SetRenderDrawBlendMode) sdl.SetRenderDrawBlendMode(ren, on ? 1 : 0); }
static void rframe(int x, int y, int w, int h, int r, int t, SDL_Color c);
static void ell_end(int fi, const char *s, int maxw, char *o, size_t n);   // text cut with an ellipsis (settings, further down)
static void ell_mid(int fi, const char *s, int maxw, char *o, size_t n);
static int text_wrap(int x, int y, int fi, const char *s, SDL_Color c, int maxw, int lh, int maxl);
static int wrap_count(int fi, const char *s, int maxw, int maxl);
static void rrect(int x, int y, int w, int h, int r, SDL_Color c) {   // a rounded rectangle, filled; U_SEL: the focused card, tint and banana frame
    if (w <= 0 || h <= 0) return;
    if (c.a == 254 && c.r == U_SEL.r && c.g == U_SEL.g && c.b == U_SEL.b) {
        if (!ui_style) { rrect(x, y, w, h, r, U_SELFILL); return; }
        SDL_Color f = U_CARD2; f.a = 255; rrect(x, y, w, h, r, f);
        rframe(x, y, w, h, r, 3, U_BANANA);
        return;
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
        if (!strcmp(b, "A")) return "✕";
        if (!strcmp(b, "B")) return "○";
        if (!strcmp(b, "X")) return "□";
        if (!strcmp(b, "Y")) return "△";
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
// a controller button as printed on the pad in hand
static int glyph(int x, int cy, const char *b) {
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
    int len = (int)strlen(t), w = len > 1 && strcmp(t, "−") && strcmp(t, "✕") && strcmp(t, "○") && strcmp(t, "□") && strcmp(t, "△") ? text_w(F_TINY, t) + 26 : 34;
    rrect(x, cy - 17, w, 34, 17, c);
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
// a message for a few seconds, with what it is: 0 information, 1 done, 2 a warning, 3 an error
static int msg_kind;
static void toast(void) {
    if (sdl.GetTicks() >= msg_until || !msg[0]) return;
    SDL_Color bg[4] = {U_CARD2, mixc(U_CARD, U_OK, 22), U_WTINT, U_DTINT};
    SDL_Color ic = msg_kind == 1 ? U_OK : msg_kind == 2 ? U_WARN : msg_kind == 3 ? U_BAD : U_ACC;
    int k = msg_kind < 0 || msg_kind > 3 ? 0 : msg_kind;
    int w = text_w(F_SMALL, msg) + 120, x = (DW - w) / 2, y = DH - 184;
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
static char cover_tried[256][17]; static int ncover_tried;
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
}

// ------------------------------------------------------------------ screens
enum { SCR_LIB, SCR_INSTALL, SCR_SETTINGS, SCR_TOPS, SCR_GAME, SCR_GAMESET, SCR_WIZARD, SCR_LOG, SCR_SAVES, SCR_DEST, SCR_PADMAP, SCR_MODS };
static int mc_sel;   // Mods & cheats (the Linux interface's page): the row
static int scr = SCR_LIB;
static int lib_sel, inst_sel, set_sel, game_sel, gs_sel, wiz_step, wiz_sel, saves_sel, dest_ui_sel;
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
    if (bld.active) ask(L("Sair do Peanuts Native? A instalação em andamento será cancelada.", "Quit Peanuts Native? The installation in progress will be cancelled."), do_quit);
    else ask(L("Sair do Peanuts Native?", "Quit Peanuts Native?"), do_quit);
}

// the library's entries: the built games with a folder, then "Install games"
static int lib_n(void) { return ngames + 1; }
static void go(int s) { scr = s; cache_clear(); }

// the sections' icons, drawn: the library (four tiles), install (an arrow into a tray), settings (a gear)
static void tab_icon(int i, int cx, int cy, SDL_Color c) {
    if (i == 0) { for (int k = 0; k < 4; k++) rrect(cx - 11 + (k % 2) * 12, cy - 11 + (k / 2) * 12, 10, 10, 3, c); return; }
    if (i == 1) {
        fill(cx - 2, cy - 12, 4, 14, c);
        sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        for (int t = 0; t < 8; t++) sdl.RenderDrawLine(ren, cx - 8 + t, cy - 4 + t, cx + 8 - t, cy - 4 + t);
        fill(cx - 12, cy + 7, 24, 4, c); fill(cx - 12, cy + 2, 4, 9, c); fill(cx + 8, cy + 2, 4, 9, c);
        return;
    }
    for (int k = 0; k < 8; k++) { double a = k * 3.14159265 / 4; circle(cx + (int)(cos(a) * 10), cy + (int)(sin(a) * 10), 3, c); }
    circle(cx, cy, 10, c); circle(cx, cy, 4, U_HEAD);
}
// header: the name, the three sections (L / R), the build's progress
static int ui_blank;   // the screen is blanked while installing (Select; nxb.c's loop: any input lights it again)
// the peanut (the app's mark): two lobes and a waist, with its dimples
static void peanut(int cx, int cy, int r, SDL_Color c, SDL_Color dot) {
    circle(cx, cy - r * 6 / 10, r * 7 / 10, c); circle(cx, cy + r * 6 / 10, r * 8 / 10, c); rrect(cx - r / 2, cy - r / 2, r, r, r / 3, c);
    int d = r / 9 > 2 ? r / 9 : 2;
    circle(cx - r / 4, cy - r * 7 / 10, d, dot); circle(cx + r / 4, cy - r * 5 / 10, d, dot); circle(cx - r / 5, cy + r * 6 / 10, d, dot);
    circle(cx + r / 3, cy + r * 8 / 10, d, dot); circle(cx + r / 8, cy + r * 3 / 10, d, dot);
}
// the line along the top while a build runs: the game, its percent (the Builds page has the rest)
static void build_chip(int right, int cy) {
    if (!bld.active) return;
    char s[120]; snprintf(s, sizeof s, "%s · %d %%", L("Construindo", "Building"), prog.pct > 0 ? prog.pct : 0);
    int w = text_w(F_SMALL, s) + 74, x = right - w;
    rrect(x, cy - 22, w, 44, 22, U_BANANA);
    rrect(x, cy - 22, w * (prog.pct > 0 ? prog.pct : 0) / 100, 44, 22, U_WARN);
    fill(x + 22, cy - 9, 18, 8, U_ONBAN); fill(x + 29, cy - 1, 5, 12, U_ONBAN);   // the hammer
    text(x + 52, cy - 13, F_SMALL, s, U_ONBAN, 0);
}
// a page's header (Builds, Settings): the way back, its title, the build's chip
static void header(int section); static void scr_lib(void); static void lib_handle(void); static void scr_game(void); static void game_handle(void);
static void a_header(int section) {
    fill(0, 0, DW, 118, U_BG);
    circle(96, 58, 30, U_CARD2); hit_pad(56, 18, 80, 80, HP_B);
    sdl.SetRenderDrawColor(ren, U_TEXT.r, U_TEXT.g, U_TEXT.b, 255);
    for (int t = -2; t <= 2; t++) { sdl.RenderDrawLine(ren, 104, 44 + t, 90, 58 + t); sdl.RenderDrawLine(ren, 90, 58 + t, 104, 72 + t); }
    text(150, 34, F_BIG, section == 1 ? L("Builds", "Builds") : L("Configurações", "Settings"), U_TEXT, 0);
    build_chip(DW - 70, 58);
    if (bld.active) {   // beside it: blank the screen while it builds (Select)
        const char *bl = L("Tela apagada", "Screens off");
        int bw = text_w(F_SMALL, bl) + text_w(F_TINY, "Select") + 26 + 46, bx = DW - 70 - (text_w(F_SMALL, "Construindo · 100 %") + 74) - 14 - bw;
        rrect(bx, 36, bw, 44, 22, U_CARD2);
        int gx = bx + 12; gx += glyph(gx, 58, "Select") + 10;
        text(gx, 45, F_SMALL, bl, U_TEXT, 0);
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


// ---------- play time: run.sh (launcher 7) adds a line per run to the game folder's playtime.tsv: start, seconds, exit code
typedef struct { char dir[1100]; time_t mt; long total, last, last_len; int runs; } playt_t;
static playt_t playts[96]; static int nplayts;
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
// the frame rate cap this game starts with (game.env), in words
static void game_fps(const game_t *g, char *o, size_t n) {
    char p[1300]; snprintf(p, sizeof p, "%s/game.env", g->dir);
    snprintf(o, n, "%s", L("Do perfil", "Profile's"));
    FILE *f = fopen(p, "r"); if (!f) return;
    char ln[400];
    while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, "DM_FPS_TARGET=", 14)) {
        char *v = ln + 14; v[strcspn(v, "\r\n")] = 0;
        if (*v == '\'') { v++; char *e = strrchr(v, '\''); if (e) *e = 0; }
        if (!*v) break;
        if (!strcmp(v, "0")) snprintf(o, n, "%s", L("Do jogo", "Game's own")); else snprintf(o, n, "%s fps", v);
        break;
    }
    fclose(f);
}
// why a game shows the state it does, in plain words
static void status_reason(const game_t *g, char *o, size_t n) {
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    int sb = g->dir[0] ? stale_bits(g->dir) : 0;
    if (!g->playable) snprintf(o, n, "%s", L("A instalação não terminou: instale de novo.", "The install did not finish: install it again."));
    else if (g->dir[0] && !is_file(own)) snprintf(o, n, "%s", L("O programa do jogo (host) não foi feito: atualize em Mais.", "The game's program (host) was not built: update it in More."));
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
// a small stat tile: a label over a value
static void stat_tile(int x, int y, int w, int h, const char *label, const char *value, SDL_Color vc) {
    rrect(x, y, w, h, 18, alpha(U_CARD, 235));
    text(x + 24, y + 18, F_TINY, label, U_FAINT, w - 48);
    text(x + 24, y + h - 54, F_ROW, value, vc, w - 48);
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

// ---------- library: carousel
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
// ---------- Home, as Peanuts Android's (dev.peanuts.ui.Library): every game in the folders, built or not, one list.
// The tabs (L1 / R1) are words with the accent's bar: All, Building (while something builds), Ready, Build needed, Not supported yet; a tab
// only for a state with games, no tabs when one state has them all. The order: Building, then Ready (the library order), Build needed A to Z,
// Not supported A to Z. Each cover carries its state as a mark top right (CoverMarks): the check for Ready, an arrow for an update, the tool
// for Build needed, an hourglass and its place in the queue, the yellow pill with the hammer and the percent while it builds, the NO SUPPORT
// tape across a greyed cover. The header has the tools: Sort, View, Build all, Builds, Settings (up from the games, or their keys).
// Five views (Select, or the View tool): Grid, Row, Compact, Carousel, Covers.
enum { HK_BUILDING, HK_READY, HK_NEED, HK_NOSUP };
typedef struct { int kind, gi, di; } hent_t;
static hent_t hall[2 * MAXG], hv[2 * MAXG]; static int nhall, nhv, hcount[4];
static int home_filter, home_sel, home_focus, home_tool;   // home_focus 1: the header's tools
enum { HV_GRID, HV_ROW, HV_COMPACT, HV_CAROUSEL, HV_COVERS, HV_N };
static const char *view_name(int v) {
    static const char *pt[HV_N] = {"Grade", "Fileira", "Compacta", "Carrossel", "Capas"}, *en[HV_N] = {"Grid", "Row", "Compact", "Carousel", "Covers"};
    return ui_lang ? en[v % HV_N] : pt[v % HV_N];
}
static int det_queued(const det_t *d) { return d->sel || (bld.active && !strcmp(d->app, qapp)); }
static int det_cmp(const void *a, const void *b) { const hent_t *x = a, *y = b; return strcasecmp(det[x->di].name, det[y->di].name); }
static const int FILT_KIND[5] = {-1, HK_BUILDING, HK_READY, HK_NEED, HK_NOSUP};
static void home_list(void) {
    static int once;
    nhall = 0; memset(hcount, 0, sizeof hcount);
    for (int i = 0; i < ndet; i++) if (!det[i].done && det_queued(&det[i])) hall[nhall++] = (hent_t){HK_BUILDING, -1, i};
    for (int i = 0; i < ngames; i++) hall[nhall++] = (hent_t){HK_READY, i, -1};
    int s0 = nhall;
    for (int i = 0; i < ndet; i++) if (!det[i].done && !det_queued(&det[i]) && det[i].prof) hall[nhall++] = (hent_t){HK_NEED, -1, i};
    qsort(hall + s0, nhall - s0, sizeof *hall, det_cmp); s0 = nhall;
    for (int i = 0; i < ndet; i++) if (!det[i].done && !det_queued(&det[i]) && !det[i].prof) hall[nhall++] = (hent_t){HK_NOSUP, -1, i};
    qsort(hall + s0, nhall - s0, sizeof *hall, det_cmp);
    for (int i = 0; i < nhall; i++) hcount[hall[i].kind]++;
    if (home_filter && !hcount[FILT_KIND[home_filter]]) home_filter = 0;   // a tab that emptied
    nhv = 0;
    for (int i = 0; i < nhall; i++) if (!home_filter || hall[i].kind == FILT_KIND[home_filter]) hv[nhv++] = hall[i];
    if (!once && nhv) { once = 1; for (int i = 0; i < nhv; i++) if (hv[i].kind == HK_READY && hv[i].gi == lib_sel) { home_sel = i; break; } }
    if (home_sel >= nhv) home_sel = nhv - 1;
    if (home_sel < 0) home_sel = 0;
}
static int home_tabs(int *ids) {   // the tabs shown: none when one state has every game
    int states = 0; for (int k = 0; k < 4; k++) if (hcount[k]) states++;
    if (states <= 1) return 0;
    int n = 0; ids[n++] = 0;
    for (int f = 1; f < 5; f++) if (hcount[FILT_KIND[f]]) ids[n++] = f;
    return n;
}
static const char *tab_name(int f) {
    static const char *pt[5] = {"Todos", "Construindo", "Prontos", "Precisa de build", "Ainda sem suporte"}, *en[5] = {"All", "Building", "Ready", "Build needed", "Not supported yet"};
    return ui_lang ? en[f] : pt[f];
}
static const char *ent_tid(const hent_t *e) { return e->gi >= 0 ? games[e->gi].tid : det[e->di].tid; }
static const char *ent_dir(const hent_t *e) { return e->gi >= 0 ? games[e->gi].dir : ""; }
static void ent_title(const hent_t *e, char *o, size_t n) { pretty_name(e->gi >= 0 ? games[e->gi].name : det[e->di].name, o, n); }
static int ent_place(const hent_t *e) {   // its place in the build queue (1 = building now)
    if (e->di < 0) return 0;
    if (bld.active && !strcmp(det[e->di].app, qapp)) return 1;
    int p = 1 + (bld.active ? 1 : 0); for (int i = 0; i < ndet; i++) if (det[i].sel && det[i].sel < det[e->di].sel && !(bld.active && !strcmp(det[i].app, qapp))) p++;
    return p;
}
// the state in words, as the card under a cover says it
static void ent_state(const hent_t *e, char *o, size_t n, SDL_Color *c) {
    switch (e->kind) {
        case HK_BUILDING: { int pl = ent_place(e);
            if (pl == 1) { snprintf(o, n, "%s · %d %%", L("Construindo", "Building"), prog.pct > 0 ? prog.pct : 0); *c = U_BANANA; }
            else { snprintf(o, n, L("Na fila · %dº", "Queued · #%d"), pl); *c = U_DIM; } return; }
        case HK_NEED: snprintf(o, n, "%s", L("Precisa de build", "Build needed")); *c = U_DIM; return;
        case HK_NOSUP: snprintf(o, n, "%s", L("Ainda sem suporte", "Not supported yet")); *c = U_FAINT; return;
    }
    status_of(&games[e->gi], o, n, c);
}
// round off a cover's corners against what is behind it
static void cover_round(int x, int y, int w, int h, int r, SDL_Color bg) {
    sdl.SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
    for (int i = 0; i < r; i++) {
        double dy = r - i - 0.5; int dx = (int)(r - sqrt((double)r * r - dy * dy) + 0.5);
        if (dx <= 0) continue;
        SDL_Rect q[4] = {{x, y + i, dx, 1}, {x + w - dx, y + i, dx, 1}, {x, y + h - 1 - i, dx, 1}, {x + w - dx, y + h - 1 - i, dx, 1}};
        for (int k = 0; k < 4; k++) sdl.RenderFillRect(ren, &q[k]);
    }
}
// the small icons of the marks and tools
static void ico_check(int cx, int cy, int s, SDL_Color c) { check_mark_c(cx - s / 2, cy - s / 2, s, c); }
static void ico_tool(int cx, int cy, int s, SDL_Color c) {   // a wrench
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    for (int t = -2; t <= 2; t++) sdl.RenderDrawLine(ren, cx - s / 2 + t, cy + s / 2, cx + s / 6 + t, cy - s / 6);
    circle(cx + s / 4, cy - s / 4, s / 4, c);
}
static void ico_arrow(int cx, int cy, int s, SDL_Color c) {
    fill(cx - 2, cy - s / 2 + 4, 5, s - 4, c);
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    for (int t = 0; t < s / 3; t++) sdl.RenderDrawLine(ren, cx - t, cy - s / 2 + t + 2, cx + t, cy - s / 2 + t + 2);
}
static void ico_hammer(int cx, int cy, int s, SDL_Color c) { fill(cx - s / 2, cy - s / 2, s, s / 3, c); fill(cx - s / 8, cy - s / 6, s / 4, s * 2 / 3, c); }
static void ico_hourglass(int cx, int cy, int s, SDL_Color c) {
    sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    for (int t = 0; t < s / 2; t++) { int w = s / 2 - t; sdl.RenderDrawLine(ren, cx - w, cy - s / 2 + t, cx + w, cy - s / 2 + t); sdl.RenderDrawLine(ren, cx - w, cy + s / 2 - t, cx + w, cy + s / 2 - t); }
}
// a cover with its mark (and its tape), on the colour behind it
static void ent_cover(const hent_t *e, int x, int y, int sz, SDL_Color behind, int focused) {
    char t[256]; ent_title(e, t, sizeof t);
    int rad = sz / 11;
    if (focused) rrect(x - 7, y - 7, sz + 14, sz + 14, rad + 7, U_BANANA);
    draw_cover(ent_tid(e), ent_dir(e), t, x, y, sz, sz, e->kind == HK_NOSUP ? 120 : 255);
    cover_round(x, y, sz, sz, rad, focused ? U_BANANA : behind);
    if (focused) cover_round(x - 7, y - 7, sz + 14, sz + 14, rad + 7, behind);
    int mr = sz * 12 / 150; if (mr < 10) mr = 10;   // the mark: 24 dp on a cover of 150 dp
    int mx = x + sz - mr - sz / 20, my = y + mr + sz / 20;
    if (e->kind == HK_NOSUP) {   // the tape
        int th = sz / 7 > 22 ? sz / 7 : 22, ty = y + sz / 2 - th / 2;
        fill(x, ty, sz, th, U_DIM);
        text_center(x + sz / 2, ty + th / 2 - (sz > 200 ? 14 : 11), sz > 200 ? F_SMALL : F_TINY, L("SEM SUPORTE", "NO SUPPORT"), U_BG);
        return;
    }
    if (e->kind == HK_BUILDING) {
        int pl = ent_place(e);
        if (pl == 1) {   // the yellow pill, growing to the left: the hammer and the percent, filling from the left
            char pc[16]; snprintf(pc, sizeof pc, "%d%%", prog.pct > 0 ? prog.pct : 0);
            int pw = mr * 2 + 14 + text_w(F_TINY, pc), px = mx + mr - pw;
            rrect(px, my - mr, pw, mr * 2, mr, mixc(U_BANANA, U_CARD, 35));
            rrect(px, my - mr, pw * (prog.pct > 0 ? prog.pct : 0) / 100 > mr * 2 ? pw * (prog.pct > 0 ? prog.pct : 0) / 100 : mr * 2, mr * 2, mr, U_BANANA);
            ico_hammer(px + mr, my, mr, U_ONBAN);
            text(px + mr * 2 + 4, my - 11, F_TINY, pc, U_ONBAN, 0);
        } else {
            char pc[16]; snprintf(pc, sizeof pc, "#%d", pl);
            int pw = mr * 2 + 10 + text_w(F_TINY, pc), px = mx + mr - pw;
            rrect(px, my - mr, pw, mr * 2, mr, mixc(U_BANANA, U_BG, 45));
            ico_hourglass(px + mr, my, mr, U_ONBAN);
            text(px + mr * 2, my - 11, F_TINY, pc, U_ONBAN, 0);
        }
        return;
    }
    if (e->kind == HK_NEED) { circle(mx, my, mr, U_CARD2); ico_tool(mx, my, mr, U_TEXT); return; }
    const game_t *g = &games[e->gi];
    int sb = g->dir[0] ? stale_bits(g->dir) : 0;
    if (!g->playable) { circle(mx, my, mr, U_BAD); fill(mx - mr / 2, my - mr / 2, mr, mr, U_BG); return; }   // a build that stopped: a square
    if (sb & (ST_CODE | ST_SHADERS | ST_HOST_MUST)) { circle(mx, my, mr, U_BANANA); ico_arrow(mx, my, mr, U_ONBAN); return; }
    circle(mx, my, mr, U_OK); ico_check(mx, my, mr, U_ONLEAF);
}
// the header: the peanut and the name, the tools at the right, the tabs under them
enum { HT_SORT, HT_VIEW, HT_BUILDALL, HT_BUILDS, HT_SETTINGS, HT_N };
static void tool_icon(int k, int cx, int cy, SDL_Color c) {
    switch (k) {
        case HT_SORT: fill(cx - 14, cy - 11, 28, 4, c); fill(cx - 14, cy - 2, 20, 4, c); fill(cx - 14, cy + 7, 12, 4, c); break;
        case HT_VIEW: for (int i = 0; i < 4; i++) rrect(cx - 12 + (i % 2) * 14, cy - 12 + (i / 2) * 14, 11, 11, 3, c); break;
        case HT_BUILDALL: ico_hammer(cx, cy, 26, c); break;
        case HT_BUILDS: fill(cx - 2, cy - 13, 5, 16, c); { sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255); for (int t = 0; t < 8; t++) sdl.RenderDrawLine(ren, cx - 8 + t, cy - 1 + t, cx + 8 - t, cy - 1 + t); }
                        fill(cx - 13, cy + 9, 26, 4, c); break;
        case HT_SETTINGS: tab_icon(2, cx, cy, c); break;
    }
}
static const char *tool_name(int k) {
    switch (k) {
        case HT_SORT: return L("Ordenar", "Sort");
        case HT_VIEW: return L("Vista", "View");
        case HT_BUILDALL: return L("Construir todos", "Build all");
        case HT_BUILDS: return L("Builds", "Builds");
        default: return L("Configurações", "Settings");
    }
}
static void home_header(void) {
    fill(0, 0, DW, 190, U_BG);
    rrect(56, 24, 76, 76, 38, U_CARD2); peanut(94, 62, 26, U_BANANA, U_WARN);
    text(152, 26, F_BIG, "Peanuts Native", U_TEXT, 0);
    text(154, 74, F_TINY, "Linux · ArmadaOS / Pocknix", U_DIM, 0);
    int bx = DW - 70 - HT_N * 84 + 12;
    for (int k = 0; k < HT_N; k++) {
        int cx = bx + k * 84 + 30, on = home_focus == 1 && home_tool == k;
        circle(cx, 62, 32, on ? U_BANANA : U_CARD2);
        tool_icon(k, cx, 62, on ? U_ONBAN : U_TEXT);
        if (k == HT_BUILDS && bld.active) { circle(cx + 24, 38, 9, U_BANANA); }
        if (on) { const char *nm = tool_name(k); int w = text_w(F_TINY, nm) + 24; rrect(cx - w / 2, 104, w, 32, 16, U_CARD); text_center(cx, 110, F_TINY, nm, U_TEXT); }
    }
    build_chip(bx - 24, 62);
    int ids[5], nt = home_tabs(ids);
    if (nt) {
        int x = 70, y = 138;
        glyph(x, y + 18, "LB"); x += 58;
        for (int i = 0; i < nt; i++) {
            char nm[80]; snprintf(nm, sizeof nm, "%s  %d", tab_name(ids[i]), ids[i] ? hcount[FILT_KIND[ids[i]]] : nhall);
            int on = ids[i] == home_filter, w = text_w(F_ROW, nm);
            text(x, y, F_ROW, nm, on ? U_TEXT : U_DIM, 0);
            if (on) rrect(x, y + 44, w, 5, 2, U_ACC);
            x += w + 44;
        }
        glyph(x - 18, y + 18, "RB");
    }
}
// the views
static void home_empty(void) {
    int cy = DH / 2 - 40;
    circle(DW / 2, cy - 60, 70, U_CARD2); peanut(DW / 2, cy - 60, 40, U_BANANA, U_WARN);
    text_center(DW / 2, cy + 40, F_BIG, L("Nenhum jogo ainda", "No games yet"), U_TEXT);
    text_center(DW / 2, cy + 100, F_SMALL, L("Ponha os seus .nsp / .xci na pasta dos jogos (Configurações › Biblioteca).", "Put your .nsp / .xci in the games folder (Settings › Library)."), U_DIM);
}
static void ent_sub(const hent_t *e, char *o, size_t n) {   // the line under a large cover: the state, the play time
    char st[120]; SDL_Color c; ent_state(e, st, sizeof st, &c);
    const playt_t *pt = e->gi >= 0 && games[e->gi].dir[0] ? play_time(games[e->gi].dir) : NULL;
    if (pt && pt->runs) { char du[60], wh[60]; fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(o, n, "%s  ·  %s  ·  %s", st, du, wh); }
    else snprintf(o, n, "%s", st);
}
static void view_grid(int covers) {
    int cols = covers ? 9 : 6, sz = covers ? 178 : 246, gx = covers ? 22 : 40, gy = covers ? 24 : 108;
    int x0 = (DW - (cols * sz + (cols - 1) * gx)) / 2, y0 = 214;
    int rows_vis = covers ? 4 : 3, row = home_sel / cols, top = row - rows_vis + 1; if (top < 0) top = 0;
    if (covers) { int ovr = (y0 + rows_vis * (sz + gy)) - (DH - 150); if (ovr > 0) rows_vis--; top = row - rows_vis + 1; if (top < 0) top = 0; }
    for (int i = top * cols; i < nhv && i < (top + rows_vis) * cols; i++) {
        int c = i % cols, r = i / cols - top, x = x0 + c * (sz + gx), y = y0 + r * (sz + gy), on = home_focus == 0 && i == home_sel;
        ent_cover(&hv[i], x, y, sz, U_BG, on);
        if (covers) continue;
        char t[256], st[120]; SDL_Color sc; ent_title(&hv[i], t, sizeof t); ent_state(&hv[i], st, sizeof st, &sc);
        text(x, y + sz + 16, F_SMALL, t, on ? U_TEXT : U_DIM, sz);
        text(x, y + sz + 54, F_TINY, st, sc, sz);
    }
    if (covers && nhv) {   // the slim bar that names the chosen game (the covers carry no names)
        char t[256], sub[300]; ent_title(&hv[home_sel], t, sizeof t); ent_sub(&hv[home_sel], sub, sizeof sub);
        int w = text_w(F_ROW, t) + text_w(F_SMALL, sub) + 110, x = (DW - w) / 2;
        rrect(x, DH - 160, w, 58, 29, U_CARD);
        text(x + 34, DH - 151, F_ROW, t, U_TEXT, 0);
        text(x + 34 + text_w(F_ROW, t) + 40, DH - 144, F_SMALL, sub, U_DIM, 0);
    }
}
static void view_row(void) {   // the chosen one large at the left, the row of covers beside it
    if (!nhv) return;
    hent_t *e = &hv[home_sel];
    int bs = 460, bx = 90, by = 230;
    ent_cover(e, bx, by, bs, U_BG, home_focus == 0);
    char t[256], sub[300]; ent_title(e, t, sizeof t); ent_sub(e, sub, sizeof sub);
    text(bx, by + bs + 34, F_BIG, t, U_TEXT, DW - 200);
    text(bx, by + bs + 90, F_SMALL, sub, U_DIM, DW - 200);
    int sz = 230, gap = 34, sx = bx + bs + 70;
    for (int k = 1; k <= 5 && home_sel + k < nhv; k++) ent_cover(&hv[home_sel + k], sx + (k - 1) * (sz + gap), by + bs - sz, sz, U_BG, 0);
}
static void view_compact(void) {
    int x = 70, y = 214, w = DW - 140, rh = 104, vis = (DH - 120 - y) / rh, top = home_sel - vis + 1; if (top < 0) top = 0;
    for (int i = top; i < nhv && i < top + vis; i++) {
        int ry = y + (i - top) * rh, on = home_focus == 0 && i == home_sel;
        rrect(x, ry, w, rh - 12, 20, on ? U_SEL : U_CARD);
        draw_cover(ent_tid(&hv[i]), ent_dir(&hv[i]), "", x + 12, ry + 10, 72, 72, hv[i].kind == HK_NOSUP ? 120 : 255);
        cover_round(x + 12, ry + 10, 72, 72, 10, on ? U_CARD2 : U_CARD);
        char t[256], st[120]; SDL_Color sc; ent_title(&hv[i], t, sizeof t); ent_state(&hv[i], st, sizeof st, &sc);
        text(x + 110, ry + 12, F_ROW, t, U_TEXT, w - 600);
        circle(x + 118, ry + 64, 6, sc); text(x + 134, ry + 50, F_SMALL, st, sc, w - 600);
        const playt_t *pt = hv[i].gi >= 0 && games[hv[i].gi].dir[0] ? play_time(games[hv[i].gi].dir) : NULL;
        if (pt && pt->runs) {
            char du[60], wh[60]; fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh);
            text_right(x + w - 30, ry + 16, F_SMALL, du, U_TEXT); text_right(x + w - 30, ry + 52, F_TINY, wh, U_DIM);
        }
    }
}
static void view_carousel(void) {
    if (!nhv) return;
    int s = home_sel, cy = 520, big = 440, small = 250, gap = 44;
    for (int d = -3; d <= 3; d++) {
        int i = s + d; if (i < 0 || i >= nhv || !d) continue;
        int cx = DW / 2 + (d > 0 ? 1 : -1) * (big / 2 + gap + small / 2 + (abs(d) - 1) * (small + gap));
        ent_cover(&hv[i], cx - small / 2, cy - small / 2, small, U_BG, 0);
    }
    ent_cover(&hv[s], DW / 2 - big / 2, cy - big / 2, big, U_BG, home_focus == 0);
    char t[256], sub[300]; ent_title(&hv[s], t, sizeof t); ent_sub(&hv[s], sub, sizeof sub);
    text_center(DW / 2, cy + big / 2 + 34, F_TITLE, t, U_TEXT);
    text_center(DW / 2, cy + big / 2 + 104, F_SMALL, sub, U_DIM);
}
static void a_scr_lib(void) {
    fill(0, 0, DW, DH, U_BG);
    home_list();
    if (lib_view < 0 || lib_view >= HV_N) lib_view = 0;
    if (!nhall) home_empty();
    else if (lib_view == HV_GRID) view_grid(0);
    else if (lib_view == HV_ROW) view_row();
    else if (lib_view == HV_COMPACT) view_compact();
    else if (lib_view == HV_CAROUSEL) view_carousel();
    else view_grid(1);
    home_header();
    const hent_t *e = nhv && home_focus == 0 ? &hv[home_sel] : NULL;
    if (home_focus == 1) { const char *h[] = {"A", tool_name(home_tool), "B", L("Voltar aos jogos", "Back to the games"), ""}; hints(h); }
    else if (e && e->kind == HK_READY) { const char *h[] = {"A", L("Jogar", "Play"), "Y", L("Gerenciar", "Manage"), "X", L("Configurações", "Settings"), "LB RB", L("Filtros", "Filters"), ""}; hints(h); }
    else if (e) { const char *h[] = {"A", e->kind == HK_BUILDING ? L("Ver o build", "See the build") : L("Abrir", "Open"), "Y", L("Gerenciar", "Manage"), "X", L("Configurações", "Settings"), "LB RB", L("Filtros", "Filters"), ""}; hints(h); }
    else { const char *h[] = {"X", L("Configurações", "Settings"), "B", L("Sair", "Quit"), ""}; hints(h); }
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
static void game_open(int gi, int area);   // the game's page (further down)
static void det_open(int di);                // the page of a game that is not built yet
static void build_all(void) {
    int n = 0;
    for (int i = 0; i < ndet; i++) if (!det[i].done && !det[i].sel && det_ok(&det[i])) { queue_mark(i, 1); n++; }
    if (!n) { say(L("Nenhum jogo para construir", "No game to build")); return; }
    if (!bld.active && !qactive) queue_start();
    char m[120]; snprintf(m, sizeof m, L("%d jogo(s) na fila de build", "%d game(s) in the build queue"), n); say_ok(m);
}
static void home_tool_do(int k) {
    switch (k) {
        case HT_SORT: lib_order = (lib_order + 1) % 4; save_config(); scan_library(); { char m[120]; snprintf(m, sizeof m, "%s: %s", L("Ordem", "Order"), order_name(lib_order)); say(m); } break;
        case HT_VIEW: lib_view = (lib_view + 1) % HV_N; save_config(); cache_clear(); say(view_name(lib_view)); break;
        case HT_BUILDALL: build_all(); break;
        case HT_BUILDS: go(SCR_INSTALL); break;
        case HT_SETTINGS: go(SCR_SETTINGS); break;
    }
}
static void a_lib_handle(void) {
    home_list();
    int ids[5], nt = home_tabs(ids);
    if (nt && (press_lb() || press_rb())) {
        int k = 0; for (int i = 0; i < nt; i++) if (ids[i] == home_filter) k = i;
        k = (k + (press_rb() ? 1 : nt - 1)) % nt; home_filter = ids[k]; home_sel = 0; cache_clear(); return;
    }
    if (press_sel()) { home_tool_do(HT_VIEW); return; }
    if (press_start()) { go(SCR_INSTALL); return; }
    if (press_x()) { go(SCR_SETTINGS); return; }
    if (home_focus == 1) {
        if (edge_left() && home_tool > 0) home_tool--;
        if (edge_right() && home_tool < HT_N - 1) home_tool++;
        if (edge_down() || press_b()) { home_focus = 0; return; }
        if (press_a()) home_tool_do(home_tool);
        return;
    }
    if (press_b()) { ask_quit(); return; }
    int cols = lib_view == HV_GRID ? 6 : lib_view == HV_COVERS ? 9 : 1;
    if (lib_view == HV_COMPACT) {
        if (edge_up()) { if (home_sel > 0) home_sel--; else home_focus = 1; }
        if (edge_down() && home_sel < nhv - 1) home_sel++;
    } else if (lib_view == HV_ROW || lib_view == HV_CAROUSEL) {
        if (edge_left() && home_sel > 0) home_sel--;
        if (edge_right() && home_sel < nhv - 1) home_sel++;
        if (edge_up()) home_focus = 1;
    } else {
        if (edge_left() && home_sel > 0) home_sel--;
        if (edge_right() && home_sel < nhv - 1) home_sel++;
        if (edge_up()) { if (home_sel >= cols) home_sel -= cols; else home_focus = 1; }
        if (edge_down() && home_sel + cols < nhv) home_sel += cols;
        else if (edge_down() && home_sel / cols < (nhv - 1) / cols) home_sel = nhv - 1;
    }
    if (!nhv) { if (edge_up()) home_focus = 1; return; }
    hent_t *e = &hv[home_sel];
    if (press_a()) {
        if (e->kind == HK_READY) { lib_sel = e->gi; cache_clear(); play_game(&games[e->gi]); scan_library(); }
        else if (e->kind == HK_BUILDING) go(SCR_INSTALL);
        else det_open(e->di);
        return;
    }
    if (press_y()) { if (e->kind == HK_READY) game_open(e->gi, -1); else det_open(e->di); }
}

// ---------- install
// Two columns. Left: the games found, filtered (all / supported / not supported: LT / RT), A puts one in the queue or takes it out.
// Right: the selected game's details (its versions and the update's, what its profile builds, whether it is supported, with or
// without the update, and whether to ignore the compatibility check), the queue below, and its buttons (start; pause / continue; finish).
// ← → moves between the columns.
static int inst_filter, inst_focus, inst_panel, inst_cur;   // the filter; 0 the list, 1 the panel; the panel's row; the game shown (det index, -1 none)
static void tap_filter(int f) { if (inst_filter != f) { inst_filter = f; inst_sel = 0; } }
static void tap_list(int r) { (void)r; inst_focus = 0; }
static void tap_panel(int r) { inst_focus = 1; inst_panel = r; }
enum { IP_UPD, IP_FORCE, IP_GO, IP_SKIP, IP_STOP, IP_N };
#define INST_NF 4
typedef struct { char name[160]; int result, secs, host_only; } qd_t;   // result: 1 done, 0 failed, 2 cancelled
#define QD_MAX 16
static qd_t qdl[QD_MAX]; static int nqd;   // the games this queue finished, in order (hist_record)
static void qapp_name(char *o, size_t n) {   // the game building now: its dump's name, else its folder's (a host built without the dump)
    for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, qapp)) { pretty_name(det[i].name, o, n); return; }
    for (int j = 0; j < ngames; j++) if (qapp[0] && !strncmp(games[j].tid, qapp, 13)) { pretty_name(games[j].name, o, n); return; }
    snprintf(o, n, "%s", qapp);
}
enum { IF_SUP, IF_UNSUP, IF_UPD, IF_UNINST };   // an installed game leaves the first two: it is in Updates when it can be, and always in Uninstall
static const char *inst_filter_name(int f) { return f == IF_SUP ? L("Suportados", "Supported") : f == IF_UNSUP ? L("Não suportados", "Not supported") : f == IF_UPD ? L("Atualizações", "Updates") : L("Desinstalar", "Uninstall"); }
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
    const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL;
    if (r == IP_UPD) return d && d->upd_ver >= 0;
    if (r == IP_FORCE) return d && d->prof && !det_ok(d);
    if (r == IP_STOP) return bld.active || qactive;
    if (r == IP_SKIP) return inst_ui && bld.active;
    if (inst_ui && (bld.active || qactive) && (r == IP_UPD || r == IP_FORCE) && inst_cur >= 0 && inst_cur == inst_current()) return 0;   // the new panel shows no options for the game installing
    return r == IP_GO;
}
// the install screen's facts: a small label over its value, on a chip; returns its width
static int fact_chip(int x, int y, const char *label, const char *value, SDL_Color vc) {
    int h = lh(F_TINY) + lh(F_SMALL) + 14;
    int w = (text_w(F_TINY, label) > text_w(F_SMALL, value) ? text_w(F_TINY, label) : text_w(F_SMALL, value)) + 36;
    rrect(x, y, w, h, 14, U_CARD2);
    textt(x + 18, y + 6, F_TINY, label, U_FAINT, 0);
    textt(x + 18, y + 6 + lh(F_TINY), F_SMALL, value, vc, 0);
    return w;
}
// what a game's files weigh: the base, its update and DLC
static long long det_bytes(const det_t *d) {
    long long n = 0; struct stat st;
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
    if (!qactive || !qdone) nqd = 0;   // a new queue (or a build on its own): a new list
    if (nqd < QD_MAX) { qd_t *q = &qdl[nqd++]; qapp_name(q->name, sizeof q->name); q->result = canceled ? 2 : ok ? 1 : 0; q->secs = (int)((sdl.GetTicks() - start_ms) / 1000); q->host_only = bld.host_only; }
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
    fprintf(f, "%ld\t%s\t%s\t%d\t%ld\t%d\t%lld\t%s\n", (long)time(NULL), qapp, name[0] ? name : qapp, canceled ? 2 : ok ? 1 : 0, secs, bld.host_only, d ? det_bytes(d) : 0, why);
    fclose(f);
}
// seconds a build of this game should take here, from the builds that went well (its own first, else by size); -1 without any
static int build_estimate(const det_t *d, int host_only) {
    bh_load();
    for (int i = nbh - 1; i >= 0; i--) if (bh[i].result == 1 && bh[i].host_only == host_only && !strcmp(bh[i].app, d->app)) return bh[i].secs;
    double sum_s = 0, sum_b = 0; int n = 0;
    for (int i = 0; i < nbh; i++) if (bh[i].result == 1 && bh[i].host_only == host_only && (host_only || bh[i].bytes > 0)) { sum_s += bh[i].secs; sum_b += (double)bh[i].bytes; n++; }
    if (!n) return -1;
    if (host_only) return (int)(sum_s / n);
    return sum_b > 0 ? (int)(sum_s / sum_b * (double)det_bytes(d)) : -1;
}

// ---------- the install page while a queue runs (Settings › Install panel: New). Reversible: inst_ui 0 draws the classic panel.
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
static int det_host_only(const det_t *d) {   // what a queued game will build: only its host (as queue_prepare decides)
    if (!d->done || !(d->need_host || d->host_old)) return 0;
    for (int j = 0; j < ngames; j++) if (!strncmp(games[j].tid, d->app, 13) && (stale_bits(games[j].dir) & (ST_CODE | ST_SHADERS))) return 0;
    return 1;
}
static void det_kind(const det_t *d, int host_only, char *o, size_t n) {
    if (host_only) snprintf(o, n, "%s", L("só o host", "host only"));
    else if (d && d->use_upd && d->upd_ver >= 0) {
        const char *disp = NULL; for (int k = 0; k < d->nbuild; k++) if (d->bver[k] == d->upd_ver) disp = d->bdisp[k];
        if (disp) snprintf(o, n, "%s %s", L("com o update", "with the update"), disp); else snprintf(o, n, "%s v%d", L("com o update", "with the update"), d->upd_ver);
    } else snprintf(o, n, "%s", L("jogo completo", "whole game"));
}
static void shot_done_demo(void) {   // --shot install_busy: two games this queue already finished
    nqd = 0;
    if (ngames > 0) { qd_t *q = &qdl[nqd++]; pretty_name(games[0].name, q->name, sizeof q->name); q->result = 1; q->secs = 131; q->host_only = 1; }
    if (ndet > 0) { qd_t *q = &qdl[nqd++]; pretty_name(det[0].name, q->name, sizeof q->name); q->result = 0; q->secs = 48; q->host_only = 0; }
}

// Updates: what kind of update an installed game has, for the note on the panel: its title, a few words, its colours; 0 none
static int upd_note(const det_t *d, const char **title, char *desc, size_t n, SDL_Color *c, SDL_Color *bg) {
    int u = inst_update(d); if (!u) return 0;
    char v[80], et[40]; int est = build_estimate(d, u == 3);
    if (est > 0) fmt_eta(est, et, sizeof et); else snprintf(et, sizeof et, "%s", u == 3 ? "~2 min" : L("15 a 40 min", "15 to 40 min"));
    if (u == 1) {
        ver_text(d, d->upd_ver >= 0 ? d->upd_ver : d->base_ver, v, sizeof v);
        *title = L("Nova versão do jogo", "New version of the game"); *c = U_ACC; *bg = U_CARD2;
        snprintf(desc, n, L("A pasta dos jogos tem uma versão mais nova (%s). Atualizar instala o jogo de novo com ela (%s); o save continua.",
                            "The games folder has a newer version (%s). Updating installs the game again with it (%s); the save stays."), v, et);
    } else if (u == 4) {
        *title = L("DLC nova", "New DLC"); *c = U_ACC; *bg = U_CARD2;
        snprintf(desc, n, "%s", L("A pasta tem DLC que este jogo ainda não tem. Atualizar importa só a DLC (de segundos a poucos minutos): o jogo instalado não muda e o save continua.",
                                  "The folder has DLC this game does not have yet. Updating imports the DLC only (seconds to a few minutes): the installed game stays as it is, and so does the save."));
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
static void inst_draw_run(int px, int pw) {
    int cur = inst_current();
    const det_t *cd = cur >= 0 ? &det[cur] : NULL;
    const game_t *cg = NULL; for (int j = 0; j < ngames; j++) if (qapp[0] && !strncmp(games[j].tid, qapp, 13)) cg = &games[j];
    char nm[256], t[500], a[160], b[160];
    qapp_name(nm, sizeof nm);
    // ---- the game installing now
    int py = 124, ph = 336;
    rrect(px, py, pw, ph, 24, U_CARD);
    if (!bld.active) {
        text(px + 30, py + 24, F_SMALL, qpaused ? L("Fila pausada entre jogos", "Queue paused between games") : L("Preparando o próximo jogo…", "Preparing the next game…"), qpaused ? U_WARN : U_DIM, pw - 60);
    } else {
        if (qactive) snprintf(t, sizeof t, "%s  ·  %s %d %s %d", L("Instalando agora", "Installing now"), L("jogo", "game"), qdone + 1, L("de", "of"), qdone + queue_left());
        else snprintf(t, sizeof t, "%s", L("Instalando agora", "Installing now"));
        det_kind(cd, bld.host_only, a, sizeof a); text_right(px + pw - 30, py + 18, F_TINY, a, bld.host_only ? U_DIM : U_ACC);
        text(px + 30, py + 18, F_TINY, t, U_DIM, pw - 80 - text_w(F_TINY, a));
        draw_cover(cd ? cd->tid : cg ? cg->tid : qapp, cd ? NULL : cg ? cg->dir : NULL, nm, px + 30, py + 54, 84, 84, 255);
        text(px + 134, py + 56, F_ROW, nm, U_TEXT, pw - 164);
        bld_dur((int)((sdl.GetTicks() - prog.start) / 1000), a, sizeof a);
        if (qstopped) snprintf(t, sizeof t, "%s  ·  %s %s", L("Pausado", "Paused"), L("começou há", "started"), a);
        else { fmt_eta(prog.eta_sec, b, sizeof b); snprintf(t, sizeof t, "%s %s  ·  %s %s", L("Começou há", "Started"), a, L("faltam", "left"), prog.eta_sec < 0 ? L("calculando", "working it out") : b); }
        text(px + 134, py + 100, F_SMALL, t, qstopped ? U_WARN : U_DIM, pw - 164);
        // the steps
        int segs[4] = {SEG_HOST, SEG_IMPORT, SEG_PACK, SEG_SHADERS}, ns = bld.host_only ? 1 : 4;
        int gx = px + 30, gw = pw - 60, cw = (gw - (ns - 1) * 10) / ns, cy = py + 156;
        for (int k = 0; k < ns; k++) {
            int sg = segs[k], done = bld.host_only ? 0 : prog.seg > sg, now = bld.host_only ? 1 : prog.seg == sg;
            int cx = gx + k * (cw + 10);
            rrect(cx, cy, cw, 44, 12, now ? (qstopped ? U_WARN : U_BANANA) : done ? U_CARD2 : U_BG2);
            const char *lb = seg_label(sg); int lw = text_w(F_TINY, lb) + (done ? 26 : 0), lx = cx + (cw - lw) / 2;
            if (done) { check_mark_c(lx, cy + 13, 18, U_OK); lx += 26; }
            text(lx, cy + 9, F_TINY, lb, now ? U_ONBAN : done ? U_OK : U_FAINT, cw - 10);
        }
        // the step now: its words and its count, then its bar
        snprintf(t, sizeof t, "%s", prog.stage); char *cnt = strstr(t, "  ·  ");
        if (cnt) { *cnt = 0; cnt += 5; }
        if (t[0] >= 'a' && t[0] <= 'z') t[0] -= 32;
        text(px + 30, py + 214, F_SMALL, t, U_TEXT, pw - 60 - (cnt ? text_w(F_SMALL, cnt) + 20 : 0));
        if (cnt) text_right(px + pw - 30, py + 214, F_SMALL, cnt, U_DIM);
        int bw = pw - 60, by = py + 256;
        rrect(px + 30, by, bw, 8, 4, U_BG2);
        if (prog.seg_frac >= 0) rrect(px + 30, by, (int)(bw * (prog.seg_frac > 1 ? 1 : prog.seg_frac)), 8, 4, qstopped ? U_WARN : U_BANANA);
        else if (!qstopped) { int sw = bw / 5, off = (int)((sdl.GetTicks() / 6) % (uint64_t)(bw + sw)) - sw; int l = off < 0 ? 0 : off, r = off + sw > bw ? bw : off + sw; if (r > l) rrect(px + 30 + l, by, r - l, 8, 4, U_BANANA); }   // no count: it moves to show it works
        // the whole build
        text(px + 30, py + 274, F_SMALL, "Total", U_TEXT, 0);
        snprintf(a, sizeof a, "%d%%", prog.pct > 0 ? prog.pct : 0); text_right(px + pw - 30, py + 274, F_SMALL, a, U_TEXT);
        rrect(px + 30, py + 312, bw, 10, 5, U_BG2);
        rrect(px + 30, py + 312, (int)(bw * (prog.pct > 0 ? prog.pct : 0) / 100.0), 10, 5, qstopped ? U_WARN : U_ACC);
    }
    int y = py + ph + 12;
    // ---- the game picked on the list, when it is another one: its support and its two options
    if (inst_cur >= 0 && inst_cur != cur) {
        const det_t *d = &det[inst_cur]; int h = 156;
        rrect(px, y, pw, h, 24, U_CARD);
        pretty_name(d->name, t, sizeof t);
        text(px + 30, y + 14, F_SMALL, t, U_TEXT, pw - 60 - 160);
        text_right(px + pw - 30, y + 16, F_TINY, d->sel ? L("na fila", "queued") : L("selecionado", "selected"), d->sel ? U_ACC : U_FAINT);
        SDL_Color sc; sup_text(d, t, sizeof t, &sc); text(px + 30, y + 52, F_TINY, t, sc, pw - 60);
        int ow = (pw - 70) / 2;
        for (int r = IP_UPD; r <= IP_FORCE; r++) {
            int ok = inst_panel_ok(r), on = inst_focus == 1 && inst_panel == r, ox = px + 30 + (r - IP_UPD) * (ow + 10);
            if (ok) hit_fn(ox, y + 92, ow, 48, tap_panel, r, HP_A);
            rrect(ox, y + 92, ow, 48, 12, on ? U_SEL : U_CARD2);
            int val = r == IP_UPD ? d->use_upd : d->force;
            text(ox + 16, y + 100, F_TINY, r == IP_UPD ? L("Com o update", "With the update") : L("Ignorar o aviso", "Ignore the warning"), ok ? U_TEXT : U_FAINT, ow - 90);
            text_right(ox + ow - 16, y + 100, F_TINY, !ok ? "—" : val ? L("Sim", "Yes") : L("Não", "No"), !ok ? U_FAINT : val ? (r == IP_FORCE ? U_WARN : U_ACC) : U_DIM);
        }
        y += h + 12;
    }
    // ---- what comes next and what is done
    int bh = 72, btn_y = 124 + 520 + 16 + 230 + 14, qh = btn_y - 14 - y, lh = 38;
    rrect(px, y, pw, qh, 24, U_CARD);
    int nq = queue_left(), nnext = 0, total = 0;
    for (int i = 0; i < ndet; i++) if (det[i].sel && i != cur) { nnext++; int e = build_estimate(&det[i], det_host_only(&det[i])); total += e > 0 ? e : 0; }
    if (total > 0) { fmt_eta(total, a, sizeof a); snprintf(t, sizeof t, "%s (%d)  ·  %s", L("A seguir", "Next"), nnext, a); } else snprintf(t, sizeof t, "%s (%d)", L("A seguir", "Next"), nnext);
    text(px + 30, y + 16, F_TINY, t, U_DIM, pw - 60);
    int ly = y + 54, lines = (qh - 70) / lh, want = nnext ? nnext : 1, room_next = want;
    if (nqd) { int dl = (nqd < 3 ? nqd : 3) + 1; if (want + dl > lines) room_next = lines - 2 > 1 ? lines - 2 : 1; if (room_next > want) room_next = want; }
    else if (room_next > lines) room_next = lines > 1 ? lines : 1;
    if (!nnext) { text(px + 30, ly, F_SMALL, L("Nada depois deste jogo.", "Nothing after this game."), U_FAINT, pw - 60); ly += lh; }
    else {
        int shown = 0;
        for (int pos = 1; pos <= nq && shown < room_next; pos++)
            for (int i = 0; i < ndet; i++) {
                if (queue_pos(i) != pos || i == cur) continue;
                if (room_next >= 2 && shown == room_next - 1 && nnext > room_next) { snprintf(t, sizeof t, L("e mais %d", "and %d more"), nnext - shown); text(px + 30, ly, F_TINY, t, U_FAINT, 0); ly += lh; shown = room_next; break; }
                char pn[256]; pretty_name(det[i].name, pn, sizeof pn);
                int ho = det_host_only(&det[i]), e = build_estimate(&det[i], ho);
                det_kind(&det[i], ho, a, sizeof a);
                if (e > 0) { fmt_eta(e, b, sizeof b); snprintf(t, sizeof t, "%s  ·  %s", a, b); } else snprintf(t, sizeof t, "%s", a);
                int rw = text_w(F_TINY, t);
                snprintf(b, sizeof b, "%d.  ", shown + 1); char ln[400], more[40] = ""; if (room_next == 1 && nnext > 1) snprintf(more, sizeof more, "  (+%d)", nnext - 1);
                snprintf(ln, sizeof ln, "%s%s%s%s", b, pn, det[i].force ? L("  (forçado)", "  (forced)") : "", more);
                text(px + 30, ly, F_SMALL, ln, U_TEXT, pw - 90 - rw);
                text_right(px + pw - 30, ly + 4, F_TINY, t, U_DIM);
                ly += lh; shown++; break;
            }
    }
    if (nqd) {
        fill(px + 30, ly + 6, pw - 60, 1, U_CARD2);
        text(px + 30, ly + 14, F_TINY, qactive || bld.active ? L("Concluídos nesta fila", "Finished in this queue") : L("Última fila", "Last queue"), U_DIM, 0);
        ly += 50;
        for (int k = nqd - 1, n = 0; k >= 0 && n < 3 && ly + lh <= y + qh; k--, n++) {
            const qd_t *q = &qdl[k];
            SDL_Color c = q->result == 1 ? U_OK : q->result == 2 ? U_DIM : U_BAD;
            if (q->result == 1) check_mark_c(px + 30, ly + 6, 22, U_OK); else circle(px + 41, ly + 17, 7, c);
            bld_dur(q->secs, a, sizeof a);
            if (q->result == 1) snprintf(t, sizeof t, "%s  ·  %s", q->host_only ? L("host", "host") : L("jogo", "game"), a);
            else snprintf(t, sizeof t, "%s", q->result == 2 ? L("cancelado", "cancelled") : L("falhou: veja em Builds", "failed: see Builds"));
            text(px + 64, ly, F_SMALL, q->name, U_TEXT, pw - 120 - text_w(F_TINY, t));
            text_right(px + pw - 30, ly + 4, F_TINY, t, c);
            ly += lh;
        }
    }
    // ---- the buttons: pause or continue, skip this game, finish the queue
    int gw3 = (pw - 32) / 3;
    const char *lb[3] = {qstopped || qpaused ? L("Continuar", "Continue") : L("Pausar", "Pause"), L("Pular este jogo", "Skip this game"), L("Finalizar fila", "Finish the queue")};
    int ids[3] = {IP_GO, IP_SKIP, IP_STOP};
    for (int k = 0; k < 3; k++) {
        int on = inst_focus == 1 && inst_panel == ids[k], ok = inst_panel_ok(ids[k]), bx = px + k * (gw3 + 16);
        if (ok) hit_fn(bx, btn_y, gw3, bh, tap_panel, ids[k], HP_A);
        rrect(bx, btn_y, gw3, bh, 36, on ? (ids[k] == IP_STOP ? U_BAD : U_SEL) : U_CARD2);
        text_center(bx + gw3 / 2, btn_y + 20, F_SMALL, lb[k], ok ? U_TEXT : U_FAINT);
    }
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
static int un_backup(const game_t *g) {   // <date>_uninstall.tar.gz, made before the folder goes; 1 when it is there
    char d[1300]; snprintf(d, sizeof d, "%s/peanuts-saves/%.16s", g_home, g->tid); mkdir_p(d);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d_uninstall.tar.gz", d, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    pid_t p = fork();
    if (p == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execlp("tar", "tar", "-czf", out, "-C", g->dir, "save", (char *)NULL); _exit(127); }
    if (p < 0) return 0;
    int st = 0; while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    if (!WIFEXITED(st) || WEXITSTATUS(st) || !is_file(out)) { unlink(out); return 0; }
    return 1;
}
static void un_do(int backup) {
    if (un_gi < 0 || un_gi >= ngames) return;
    game_t *g = &games[un_gi]; if (!g->dir[0]) return;
    char nm[256], s2[400]; pretty_name(g->name, nm, sizeof nm);
    if (backup && !un_backup(g)) { say_err(L("A cópia do save falhou: o jogo não foi desinstalado", "The save copy failed: the game was not uninstalled")); return; }
    rm_rf(g->dir);
    snprintf(s2, sizeof s2, "%s %s%s", nm, L("desinstalado", "uninstalled"), backup ? L(" · save guardado em Saves", " · save kept in Saves") : "");
    say_ok(s2);
    un_gi = -1; cur_game = -1; un_bytes_ng = -1;
    scan_library(); detect_games(); st_again = 1;
}
static void un_yes_backup(void) { un_do(1); }
static void un_yes_plain(void) { un_do(0); }
static void un_ask(int gi) {
    if (gi < 0 || gi >= ngames) return;
    game_t *g = &games[gi];
    if (bld.active && qapp[0] && !strncmp(g->tid, qapp, 13)) { say_warn(L("Este jogo está sendo instalado agora", "This game is installing now")); return; }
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
static void inst_row_uninst(int gi, int x, int ry, int w, int ch, int on) {
    const game_t *g = &games[gi];
    rrect(x, ry, w, ch, 18, on ? U_SEL : U_CARD);
    draw_cover(g->tid, g->dir, g->name, x + 8, ry + 6, ch - 12, ch - 12, 255);
    char a[60]; long long by = gi < MAXG ? un_bytes[gi] : -1;
    if (by >= 0) size_text(by, a, sizeof a); else snprintf(a, sizeof a, "…");
    int bw = text_w(F_SMALL, a);
    char t[256], te[300]; pretty_name(g->name, t, sizeof t); ell_end(F_ROW, t, w - (ch + 12) - bw - 60, te, sizeof te);
    textt(x + ch + 12, text_mid(ry, ch, F_ROW), F_ROW, te, U_TEXT, 0);
    textt(x + w - 24 - bw, text_mid(ry, ch, F_SMALL), F_SMALL, a, U_DIM, 0);
}
static void inst_draw_uninst(int px, int pw) {
    int py = 124, ph = 976 - py;
    rrect(px, py, pw, ph, 24, U_CARD);
    if (un_cur < 0 || un_cur >= ngames) { textt(px + 30, py + 30, F_SMALL, L("Nenhum jogo instalado.", "No game installed."), U_DIM, pw - 60); return; }
    const game_t *g = &games[un_cur]; char t[300], a[80], b[80];
    int cs = 180; draw_cover(g->tid, g->dir, g->name, px + 30, py + 30, cs, cs, 255);
    pretty_name(g->name, t, sizeof t);
    int tx = px + 30 + cs + 24, tw = pw - (tx - px) - 30, cy = py + 34;
    cy += text_wrap(tx, cy + font_shift[F_ROW], F_ROW, t, U_TEXT, tw, lh(F_ROW), 3) + 6;
    snprintf(a, sizeof a, "%.16s", g->tid); textt(tx, cy, F_TINY, a, U_FAINT, tw);
    // its size, the time played, the save copies already kept
    int fy = py + 30 + cs + 24, fx = px + 30;
    long long by = un_cur < MAXG ? un_bytes[un_cur] : -1;
    if (by >= 0) size_text(by, a, sizeof a); else snprintf(a, sizeof a, "…");
    fx += fact_chip(fx, fy, L("No disco", "On disk"), a, U_TEXT) + 10;
    const playt_t *pt = play_time(g->dir);
    if (pt && pt->runs) fmt_dur(pt->total, b, sizeof b); else snprintf(b, sizeof b, "—");
    fx += fact_chip(fx, fy, L("Tempo jogado", "Played"), b, U_TEXT) + 10;
    int nc = un_copies(g); snprintf(b, sizeof b, "%d", nc);
    fact_chip(fx, fy, L("Cópias do save", "Save copies"), b, nc ? U_OK : U_DIM);
    fy += lh(F_TINY) + lh(F_SMALL) + 14 + 22;
    textt(px + 30, fy, F_TINY, L("Pasta", "Folder"), U_FAINT, 0); fy += lh(F_TINY);
    char pth[1400]; ell_mid(F_SMALL, g->dir, pw - 60, pth, sizeof pth); textt(px + 30, fy, F_SMALL, pth, U_DIM, 0); fy += lh(F_SMALL) + 20;
    text_wrap(px + 30, fy + font_shift[F_SMALL], F_SMALL, L("Desinstalar apaga a pasta do jogo, com o save. Antes, o Peanuts pergunta se quer guardar uma cópia do save: ela fica em Saves e volta se o jogo for instalado de novo.",
                                                          "Uninstalling deletes the game's folder, with its save. First Peanuts asks whether to keep a copy of the save: it stays in Saves and comes back when the game is installed again."), U_DIM, pw - 60, lh(F_SMALL), 5);
    // the action
    int bh = 72, bby = py + ph - 30 - bh;
    rrect(px + 30, bby, pw - 60, bh, 36, U_DTINT);
    const char *lb = L("Desinstalar", "Uninstall"); int lw = text_w(F_ROW, lb) + 60, lx = px + 30 + (pw - 60 - lw) / 2;
    glyph(lx + 18, bby + bh / 2, "A");
    textt(lx + 60, text_mid(bby, bh, F_ROW), F_ROW, lb, U_BAD, 0);
}
static void scr_install(void) {
    fill(0, 0, DW, DH, U_BG);
    header(1);
    static int rows[MAXG]; int n = inst_rows(rows), un = inst_filter == IF_UNINST;
    if (inst_sel >= n) inst_sel = n - 1; if (inst_sel < 0) inst_sel = 0;
    inst_cur = n && !un ? rows[inst_sel] : -1; un_cur = n && un ? rows[inst_sel] : -1;
    if (un) un_sizes_tick();
    // the filters, spread across the list's width: the row's size when the four fit, else the small one
    {
        int ty = 124, fx0 = 70 + 60, fw = 1060 - 120, fi = F_ROW, tws[INST_NF];
        char nm[INST_NF][80];
        for (int f = 0; f < INST_NF; f++) {
            int cnt = 0; if (f == IF_UNINST) cnt = un_rows(NULL); else for (int i = 0; i < ndet; i++) if (inst_pass(&det[i], f)) cnt++;
            snprintf(nm[f], sizeof nm[f], "%s (%d)", inst_filter_name(f), cnt);
        }
        const int fonts_try[3] = {F_ROW, F_SMALL, F_TINY};
        for (int k = 0; k < 3; k++) {   // the largest that fits all four (the row's one only while its line stays under the list)
            fi = fonts_try[k]; int tot = 3 * 8;
            for (int f = 0; f < INST_NF; f++) tot += text_w(fi, nm[f]) + 28;
            if (tot <= fw && (fi != F_ROW || lh(F_ROW) + 8 <= 52)) break;
        }
        { int tot = 3 * 8; for (int f = 0; f < INST_NF; f++) { tws[f] = text_w(fi, nm[f]) + 28; tot += tws[f]; }
          int extra = fw > tot ? (fw - tot) / INST_NF : 0; for (int f = 0; f < INST_NF; f++) tws[f] += extra; }   // the room left, shared
        int th = lh(fi) + 8; if (th < 44) th = 44;
        glyph(70, ty + th / 2, "LT");
        for (int f = 0, tx = fx0; f < INST_NF; tx += tws[f] + 8, f++) {
            int tw = tws[f];
            hit_fn(tx, ty - 6, tw, th + 12, tap_filter, f, 0);
            if (f == inst_filter) rrect(tx, ty, tw, th, th / 2, U_SEL);
            char o[90]; ell_end(fi, nm[f], tw - 16, o, sizeof o);
            textt(tx + (tw - text_w(fi, o)) / 2, text_mid(ty, th, fi), fi, o, f == inst_filter ? U_TEXT : U_DIM, 0);
        }
        glyph(fx0 + fw + 14, ty + th / 2, "RT");
    }
    // left: the games
    int x = 70, y = 184, w = 1060, rh = 84, vis = (904 + 72 - 184) / 84;
    if (!n) {
        rrect(x, y, w, 220, 24, U_CARD);
        if (un) text(x + 40, y + 40, F_ROW, L("Nenhum jogo instalado.", "No game installed."), U_TEXT, w - 80);
        else if (!ndet) {
            text(x + 40, y + 40, F_ROW, L("Nenhum jogo encontrado na pasta dos jogos.", "No games found in the games folder."), U_TEXT, w - 80);
            text_wrap(x + 40, y + 96, F_SMALL, L("Os arquivos (.nsp, .xci, .nsz, .xcz) precisam ter o title id entre colchetes, como [0100000000010000]. Mude a pasta em Configurações.",
                                                 "The files (.nsp, .xci, .nsz, .xcz) need the title id in brackets, like [0100000000010000]. Change the folder in Settings."), U_DIM, w - 80, 38, 3);
        } else text(x + 40, y + 40, F_ROW, L("Nenhum jogo neste filtro.", "No games in this filter."), U_TEXT, w - 80);
    }
    int top = inst_sel - vis + 1; if (top < 0) top = 0;
    for (int r = top; r < n && r < top + vis; r++) {
        int ry = y + (r - top) * rh, on = r == inst_sel;
        hit_add(x, ry, w, rh - 12, &inst_sel, r, tap_list, HP_A, 0);   // a tap: into the queue or out of it (Uninstall: asked first)
        if (un) { inst_row_uninst(rows[r], x, ry, w, rh - 12, on); continue; }
        const det_t *d = &det[rows[r]];
        int ch = rh - 12;
        rrect(x, ry, w, ch, 18, on ? (inst_focus == 0 ? U_SEL : U_CARD2) : U_CARD);
        draw_cover(d->tid, NULL, d->name, x + 8, ry + 6, ch - 12, ch - 12, d->done && !d->sel ? 150 : 255);
        SDL_Color bc; const char *bd = badge_of(d, &bc);
        if (d->done) {   // installed: that, or what it can be updated to
            int u = inst_update(d);
            bc = u ? U_WARN : U_OK;
            bd = u == 4 ? L("DLC nova", "New DLC") : u == 1 ? L("Versão nova", "New version") : u == 2 ? L("Perfil novo", "New profile") : u == 3 ? (d->need_host ? L("Host (obrigatório)", "Host (required)") : L("Host (opcional)", "Host (optional)")) : L("Instalado", "Installed");
            bc = u == 1 || u == 4 ? U_ACC : u == 2 ? U_WARN : u == 3 ? (d->need_host ? U_BAD : U_DIM) : U_OK;
        }
        char st[80]; snprintf(st, sizeof st, "%s", bd);
        if (bld.active && !strcmp(d->app, qapp)) { snprintf(st, sizeof st, "%s", qstopped ? L("Pausado", "Paused") : L("Instalando…", "Installing…")); bc = U_ACC; }
        int bs = 40, bx = x + w - 24 - bs, bw = text_w(F_SMALL, st);
        char t[256], te[300]; pretty_name(d->name, t, sizeof t);   // the name alone: the versions, the update and the DLC are in the panel on the right
        ell_end(F_ROW, t, bx - 24 - bw - 24 - (x + ch + 12), te, sizeof te);
        textt(x + ch + 12, text_mid(ry, ch, F_ROW), F_ROW, te, U_TEXT, 0);
        rrect(bx, ry + (ch - bs) / 2, bs, bs, 10, d->sel ? U_OK : U_BG2);
        if (d->sel) check_mark(bx + 7, ry + (ch - bs) / 2 + 6, 26);
        textt(bx - 20 - bw, text_mid(ry, ch, F_SMALL), F_SMALL, st, bc, 0);
    }
    if (n > vis) {
        int th = vis * rh - 12, bh = th * vis / n, by = y + (th - bh) * top / (n - vis);
        rrect(x + w + 12, y, 6, th, 3, U_CARD); rrect(x + w + 12, by, 6, bh, 3, U_DIM);
    }
    // right: the details (the new panel while a queue runs: inst_draw_run)
    if (un) inst_draw_uninst(x + w + 40, DW - 70 - (x + w + 40));
    else if (inst_ui && (bld.active || qactive)) inst_draw_run(x + w + 40, DW - 70 - (x + w + 40));
    else {
    int px = x + w + 40, pw = DW - 70 - px, py = 124;
    int lT = lh(F_TINY), lS = lh(F_SMALL), lR = lh(F_ROW), chip_h = lT + lS + 14, opt_h = lS + 18;
    const det_t *dd = inst_cur >= 0 ? &det[inst_cur] : NULL;
    char t[600], v[120], sup[300] = ""; SDL_Color sc = U_DIM;
    int ph = 120;
    const char *nt_title = NULL; char nt_desc[400] = ""; SDL_Color nt_c = U_DIM, nt_bg = U_CARD2; int nt_h = 0;
    if (dd && inst_filter == IF_UPD && dd->done && upd_note(dd, &nt_title, nt_desc, sizeof nt_desc, &nt_c, &nt_bg))
        nt_h = 12 + lS + 4 + wrap_count(F_TINY, nt_desc, pw - 100, 4) * lT + 12 + 12;
    if (dd) {
        sup_text(dd, sup, sizeof sup, &sc);
        int nopt = inst_panel_ok(IP_UPD) + inst_panel_ok(IP_FORCE);
        ph = nt_h + 22 + lR + 10 + chip_h + 16 + lS + 8 + wrap_count(F_SMALL, sup, pw - 60, 2) * lS + 10 + lT + (dd->bringup && det_ok(dd) ? lT : 0) + 14 + nopt * (opt_h + 10) + 12;
    }
    { int nql = queue_left(); if (nql > 3) nql = 3; if (nql < 1) nql = 1;   // the queue keeps room for its games (three at most), or its one line when empty
      int qmin = lS + 34 + (bld.active ? 28 : 0) + nql * (lS + 6); if (ph > 904 - 14 - 16 - qmin - py) ph = 904 - 14 - 16 - qmin - py; }
    rrect(px, py, pw, ph, 24, U_CARD);
    if (dd) {
        const det_t *d = dd; int cy = py + 22;
        pretty_name(d->name, t, sizeof t);
        textt(px + 30, cy, F_ROW, t, U_TEXT, pw - 60); cy += lR + 10;
        // what goes in, at a glance: the base, the update, the DLC
        int fx = px + 30;
        ver_text(d, d->base_ver, v, sizeof v); fx += fact_chip(fx, cy, L("Base", "Base"), v, U_TEXT) + 10;
        if (d->upd_ver >= 0) { ver_text(d, d->upd_ver, v, sizeof v); fx += fact_chip(fx, cy, "Update", v, det_sup(d, 1) ? (d->use_upd ? U_OK : U_DIM) : U_WARN) + 10; }
        else fx += fact_chip(fx, cy, "Update", "—", U_DIM) + 10;
        snprintf(v, sizeof v, "%d", d->ndlc); fact_chip(fx, cy, "DLC", v, d->ndlc ? U_TEXT : U_DIM);
        cy += chip_h + 16;
        // the size, the room left, the time it takes
        long long need = det_bytes(d); struct statvfs fs; long long fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0;
        char a1[40], a2[40], et[80]; size_text(need, a1, sizeof a1); size_text(fr, a2, sizeof a2);
        int est = build_estimate(d, d->done && (d->need_host || d->host_old));
        if (est > 0) fmt_eta(est, et, sizeof et); else snprintf(et, sizeof et, "%s", L("15 a 40 min", "15 to 40 min"));
        snprintf(t, sizeof t, "%s  ·  %s %s  ·  %s", a1, a2, L("livres", "free"), et);   // its size, the room left, about how long
        textt(px + 30, cy, F_SMALL, t, fr > need * 2 ? U_TEXT : U_BAD, pw - 60); cy += lS + 8;
        // can it be built
        cy += text_wrap(px + 30, cy + font_shift[F_SMALL], F_SMALL, sup, sc, pw - 60, lS, 2) + 10;
        if (nt_h) {   // Updates: which kind, in a few words
            int bh = nt_h - 12;
            rrect(px + 20, cy, pw - 40, bh, 14, nt_bg);
            fill(px + 20, cy + 14, 5, bh - 28, nt_c);
            textt(px + 42, cy + 12, F_SMALL, nt_title, nt_c.r == U_DIM.r && nt_c.g == U_DIM.g && nt_c.b == U_DIM.b ? U_TEXT : nt_c, pw - 84);
            text_wrap(px + 42, cy + 12 + lS + 4 + font_shift[F_TINY], F_TINY, nt_desc, U_DIM, pw - 100, lT, 4);
            cy += nt_h;
        }
        // what the profile builds, and the title id, on one quiet line
        size_t o;
        if (!d->prof) o = (size_t)snprintf(t, sizeof t, "%s", L("Sem perfil no repositório", "No profile in the repository"));
        else if (!d->nbuild) o = (size_t)snprintf(t, sizeof t, "%s", L("Perfil sem versões declaradas", "Profile without versions"));
        else { o = (size_t)snprintf(t, sizeof t, "%s", L("Perfil:", "Profile:")); for (int k = 0; k < d->nbuild && o < sizeof t; k++) o += (size_t)snprintf(t + o, sizeof t - o, "%s %s", k ? "," : "", d->bdisp[k]); }
        if (o < sizeof t) snprintf(t + o, sizeof t - o, "  ·  %s", d->tid);
        textt(px + 30, cy, F_TINY, t, U_FAINT, pw - 60); cy += lT;
        if (d->bringup && det_ok(d)) { textt(px + 30, cy, F_TINY, L("Perfil em testes: pode não jogar até o fim.", "Bring-up profile: it may not play through."), U_WARN, pw - 60); cy += lT; }
        cy += 14;
        // the options
        for (int r = IP_UPD; r <= IP_FORCE; r++) {
            int ok = inst_panel_ok(r), on = inst_focus == 1 && inst_panel == r;
            if (!ok) continue;   // one that does not apply here is not drawn
            if (cy + opt_h > py + ph - 8) break;
            rrect(px + 20, cy, pw - 40, opt_h, 14, on ? U_SEL : U_CARD2);
            hit_fn(px + 20, cy, pw - 40, opt_h, tap_panel, r, HP_A);
            const char *lab = r == IP_UPD ? L("Instalar com o update", "Install with the update") : L("Ignorar o aviso de compatibilidade", "Ignore the compatibility warning");
            int val = r == IP_UPD ? d->use_upd : d->force;
            const char *vs = !ok ? "—" : val ? L("Sim", "Yes") : L("Não", "No");
            textt(px + 44, text_mid(cy, opt_h, F_SMALL), F_SMALL, lab, ok ? U_TEXT : U_FAINT, pw - 120 - text_w(F_SMALL, vs));
            textt(px + pw - 44 - text_w(F_SMALL, vs), text_mid(cy, opt_h, F_SMALL), F_SMALL, vs, !ok ? U_FAINT : val ? (r == IP_FORCE ? U_WARN : U_ACC) : U_DIM, 0);
            cy += opt_h + 10;
        }
    } else textt(px + 30, py + 30, F_SMALL, L("Escolha um jogo na lista.", "Pick a game on the list."), U_DIM, pw - 60);
    // the queue: down to the buttons, each game with what it builds and about how long
    int qy = py + ph + 16, qh = 904 - 14 - qy;
    rrect(px, qy, pw, qh, 24, U_CARD);
    int nq = queue_left(), tot = 0;
    for (int i = 0; i < ndet; i++) if (det[i].sel) { int e = build_estimate(&det[i], det_host_only(&det[i])); if (e > 0) tot += e; }
    if (tot > 0) { char et[60]; fmt_eta(tot, et, sizeof et); snprintf(t, sizeof t, "%s (%d)  ·  %s", L("Fila de instalação", "Install queue"), nq, et); }
    else snprintf(t, sizeof t, "%s (%d)", L("Fila de instalação", "Install queue"), nq);
    int qly = qy + 18;
    if (bld.active) {
        char r[120], eta[64]; fmt_eta(prog.eta_sec, eta, sizeof eta);
        if (qstopped) snprintf(r, sizeof r, "%s", L("pausada", "paused"));
        else if (prog.pct > 0) snprintf(r, sizeof r, "%d%%  ·  %s %s", prog.pct, L("faltam", "left"), eta); else snprintf(r, sizeof r, "%s", L("preparando…", "preparing…"));
        int rw = text_w(F_TINY, r);
        { char te[600]; ell_end(F_SMALL, t, pw - 90 - rw, te, sizeof te); textt(px + 30, qly, F_SMALL, te, U_TEXT, 0); }
        textt(px + pw - 30 - rw, text_mid(qly, lS, F_TINY), F_TINY, r, qstopped ? U_WARN : U_ACC, 0);
        qly += lS + 8;
        rrect(px + 30, qly, pw - 60, 8, 4, U_BG2);
        rrect(px + 30, qly, (int)((pw - 60) * (prog.pct > 0 ? prog.pct : 0) / 100.0), 8, 4, qstopped ? U_WARN : U_ACC);
        qly += 20;
    } else { textt(px + 30, qly, F_SMALL, t, U_TEXT, pw - 60); qly += lS + 10; }
    if (!nq) textt(px + 30, qly, F_SMALL, L("Vazia: A num jogo da lista o põe na fila.", "Empty: A on a game puts it in the queue."), U_FAINT, pw - 60);
    else {
        int ll = lS + 6, lines = (qy + qh - 14 - qly) / ll, shown = 0; if (lines < 1) lines = 1;
        for (int pos = 1; pos <= nq && shown < lines; pos++)
            for (int i = 0; i < ndet; i++) {
                if (queue_pos(i) != pos) continue;
                if (lines >= 2 && shown == lines - 1 && nq > lines) { snprintf(t, sizeof t, L("e mais %d", "and %d more"), nq - shown); textt(px + 30, qly, F_TINY, t, U_FAINT, 0); shown = lines; break; }
                char pn[256], line[400], rt[160], kd[120]; pretty_name(det[i].name, pn, sizeof pn);
                int building = bld.active && !strcmp(det[i].app, qapp);
                if (building) snprintf(rt, sizeof rt, "%s", qstopped ? L("pausado", "paused") : L("instalando", "installing"));
                else { int ho = det_host_only(&det[i]), e = build_estimate(&det[i], ho); det_kind(&det[i], ho, kd, sizeof kd); if (e > 0) { char et[40]; fmt_eta(e, et, sizeof et); snprintf(rt, sizeof rt, "%s  ·  %s", kd, et); } else snprintf(rt, sizeof rt, "%s", kd); }
                int rw = text_w(F_TINY, rt);
                snprintf(line, sizeof line, "%d.  %s%s", pos, pn, det[i].force ? L("  (forçado)", "  (forced)") : "");
                if (lines == 1 && nq > 1) { size_t ol = strlen(line); snprintf(line + ol, sizeof line - ol, "  (+%d)", nq - 1); }
                textt(px + 30, qly, F_SMALL, line, building ? U_ACC : U_TEXT, pw - 90 - rw);
                textt(px + pw - 30 - rw, text_mid(qly, lS, F_TINY), F_TINY, rt, building ? (qstopped ? U_WARN : U_ACC) : U_DIM, 0);
                qly += ll; shown++; break;
            }
    }
    // the buttons: start, or pause / continue and finish
    int by = qy + qh + 14, bh = 72;
    int running = bld.active || qactive;
    if (!running) {
        int on = inst_focus == 1 && inst_panel == IP_GO;
        hit_fn(px, by, pw, bh, tap_panel, IP_GO, HP_A);
        rrect(px, by, pw, bh, 36, nq ? U_BANANA : U_CARD2); if (on) rframe(px - 4, by - 4, pw + 8, bh + 8, 40, 3, U_TEXT);
        snprintf(t, sizeof t, "%s (%d)", L("Iniciar fila", "Start the queue"), nq);
        text_center(px + pw / 2, by + 18, F_ROW, t, nq ? U_ONBAN : U_TEXT);
    } else {
        int bw = (pw - 16) / 2;
        int on0 = inst_focus == 1 && inst_panel == IP_GO, on1 = inst_focus == 1 && inst_panel == IP_STOP;
        hit_fn(px, by, bw, bh, tap_panel, IP_GO, HP_A); hit_fn(px + bw + 16, by, bw, bh, tap_panel, IP_STOP, HP_A);
        rrect(px, by, bw, bh, 36, on0 ? U_SEL : U_CARD2);
        text_center(px + bw / 2, by + 18, F_ROW, qstopped || qpaused ? L("Continuar", "Continue") : L("Pausar", "Pause"), U_TEXT);
        rrect(px + bw + 16, by, bw, bh, 36, on1 ? U_BAD : U_CARD2);
        text_center(px + bw + 16 + bw / 2, by + 18, F_ROW, L("Finalizar fila", "Finish the queue"), U_TEXT);
    }
    }
    if (un) { const char *h[] = {"A", L("Desinstalar", "Uninstall"), "Y", L("Procurar de novo", "Rescan"), "LT RT", L("Filtro", "Filter"), "B", L("Início", "Home"), ""}; hints(h); }
    else if (inst_focus == 0) {
        const det_t *d = inst_cur >= 0 ? &det[inst_cur] : NULL;
        const char *xa = inst_filter == IF_SUP ? L("Fila: todos os suportados", "Queue every supported game") : inst_filter == IF_UPD ? L("Fila: todas as atualizações", "Queue every update") : NULL;
        const char *h[] = {"A", d && d->sel ? L("Tirar da fila", "Remove from the queue") : L("Pôr na fila", "Add to the queue"), xa ? "X" : "Y", xa ? xa : L("Procurar de novo", "Rescan"),
                           xa ? "Y" : "LT RT", xa ? L("Procurar de novo", "Rescan") : L("Filtro", "Filter"), xa ? "LT RT" : "B", xa ? L("Filtro", "Filter") : L("Início", "Home"), ""};
        hints(h);
    } else { const char *h[] = {"A", L("Escolher", "Choose"), "‹", L("Lista", "List"), "B", L("Início", "Home"), ""}; hints(h); }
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
    for (int i = 0; i < ndet; i++) if (i != cur && (det_ok(&det[i]) || det[i].force) && inst_pass(&det[i], inst_filter)) { any = 1; if (!det[i].sel) all = 0; }
    if (!any) { say_warn(L("Nenhum jogo suportado para pôr na fila", "No supported game to queue")); return; }
    for (int i = 0; i < ndet; i++) if (i != cur && (det_ok(&det[i]) || det[i].force) && inst_pass(&det[i], inst_filter)) queue_mark(i, !all);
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
    if (!det_ok(d) && !d->force) {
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
static void inst_handle(void) {
    static int rows[MAXG]; int n = inst_rows(rows);
    if (press_lt()) { inst_filter = (inst_filter + INST_NF - 1) % INST_NF; inst_sel = 0; return; }
    if (press_rt()) { inst_filter = (inst_filter + 1) % INST_NF; inst_sel = 0; return; }
    if (press_b()) { go(SCR_LIB); return; }
    if (press_y()) { detect_games(); autohost_done = 0; char s[120]; snprintf(s, sizeof s, "%d %s", ndet, L("jogo(s) encontrado(s)", "game(s) found")); say(s); return; }
    if (inst_filter == IF_UNINST) {   // the installed games: A uninstalls (asked first)
        inst_focus = 0;
        if (edge_up() && inst_sel > 0) inst_sel--;
        if (edge_down() && inst_sel < n - 1) inst_sel++;
        if (press_a() && n) un_ask(rows[inst_sel]);
        return;
    }
    if (inst_focus == 0) {
        if (edge_up() && inst_sel > 0) inst_sel--;
        if (edge_down() && inst_sel < n - 1) inst_sel++;
        if (edge_right()) { inst_focus = 1; inst_panel = IP_GO; for (int r = IP_UPD; r < IP_N; r++) if (inst_panel_ok(r)) { inst_panel = r; break; } return; }
        if (press_x() && ndet && (inst_filter == IF_SUP || inst_filter == IF_UPD)) queue_all_toggle();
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
        case IP_FORCE: if (d) { d->force = !d->force; if (!d->force && d->sel && !det_ok(d) && !(bld.active && !strcmp(d->app, qapp))) { queue_mark(inst_cur, 0); say_warn(L("Saiu da fila: não é suportado", "Left the queue: not supported")); } } break;
        case IP_GO: inst_go(); break;
        case IP_SKIP: if (bld.active) { char nm[256], q[500]; qapp_name(nm, sizeof nm);
                          if (queue_left() > 1) snprintf(q, sizeof q, "%s %s? %s", L("Pular", "Skip"), nm, L("A instalação dele é cancelada e a fila continua com o próximo jogo.", "Its install is cancelled and the queue goes on with the next game."));
                          else snprintf(q, sizeof q, "%s %s?", L("Cancelar a instalação de", "Cancel installing"), nm);
                          ask(q, queue_skip); } break;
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
// (peanuts-docs/reference/advanced_settings.tsv, tiers friendly and advanced) as environment switches, then the Linux ones
typedef struct { const char *key, *pt, *en, *choices, *help_pt, *help_en; int ini; } opt_t;
// choices: "label_pt|label_en=value;..." ("" value = the default)
// The names and the subjects are the in-game menu's too (engine/host/plat/menu_linux.c: TAB_DISPLAY_BASE ...): the same option has one name in both.
// The window's size, fullscreen and mute are not here: the host always opens fullscreen and takes volume 0 for mute
#define AUTO3 "Automático|Auto=;Não|Off=0;Sim|On=1"
#define APP3 "Do app|The app's=;Não|Off=0;Sim|On=1"   // unset: the app's setting for every game
static const opt_t OPTS[] = {
    // Picture
    {"DM_OPMODE", "Resolução", "Resolution", "Automática|Auto=;720p|720p=0;1080p|1080p=1", "720p é o modo portátil do jogo; 1080p, o da TV.", "720p is the game's handheld mode; 1080p, its TV mode.", 0},
    {"@up", "Ampliação", "Upscaling", "Suave|Smooth=;Pixel|Pixel=DM_VK_PRESENT_NEAREST;FSR|FSR=DM_VK_FSR;SGSR|SGSR=DM_VK_PRESENT_SGSR",
     "Como a imagem cresce até a tela. FSR e SGSR refazem as bordas.", "How the picture grows to the screen. FSR and SGSR rebuild the edges.", 0},
    {"DM_VK_FSR_SHARP", "Nitidez", "Sharpness", "Automática|Auto=;Forte|Strong=0;Média|Medium=0.5;Leve|Light=1;Mínima|Minimal=2", "O quanto o FSR realça as bordas.", "How much FSR sharpens the edges.", 0},
    {"DM_RES_SCALE", "Qualidade", "Quality", "100%|100%=;75%|75%=0.75;50%|50%=0.5", "Menos qualidade dá mais velocidade.", "Less quality gives more speed.", 0},
    {"DM_VK_STRETCH", "Bordas", "Borders", "Manter|Keep=;Esticar|Stretch=1", "Manter a proporção do jogo ou esticar até encher a tela.", "Keep the game's shape, or stretch it to fill the screen.", 0},
    {"DM_VK_PICTURE_SIZE", "Tamanho da imagem", "Picture size", "100%|100%=;90%|90%=90;80%|80%=80;70%|70%=70;60%|60%=60;50%|50%=50",
     "Uma imagem menor, no centro, com bordas pretas.", "A smaller picture, centred, with black borders.", 0},
    {"DM_VK_VEGETATION", "Vegetação completa", "Full vegetation", AUTO3, "Sem ela o jogo fica mais rápido.", "Without it the game runs faster.", 0},
    // Performance
    {"@@preset", "Perfil de uso", "Profile", "Equilíbrio|Balanced=0;Desempenho|Performance=1;Bateria|Battery=2",
     "Muda várias opções de uma vez. Se você mexer nelas depois, ele vira Personalizado.", "Changes several options at once. Change one of them later and it becomes Custom.", 0},
    {"DM_FPS_TARGET", "Limite de FPS", "Frame rate cap", "Automático|Auto=;Do jogo|Game's own=0;30 fps|30 fps=30;60 fps|60 fps=60",
     "Automático usa o que é melhor para este jogo.", "Auto uses what is best for this game.", 0},
    {"hud", "FPS na tela", "FPS counter", "Desligado|Off=0;Mínimo|Minimal=1;Compacto|Compact=2;Detalhado|Detailed=3", "Mostra os quadros por segundo num canto da tela.", "Shows the frames per second in a corner of the screen.", 1},
    {"DM_VK_PSO_ASYNC", "Shaders em 2º plano", "Background shaders", "Automático|Auto=;Não|Off=0;1|1=1;2|2=2;4|4=4",
     "Menos travadas, mas algo pode aparecer com atraso.", "Fewer hitches, but some things may show up late.", 0},
    {"DM_VK_TEX_SOFT", "Texturas leves", "Light textures", AUTO3, "Usa menos memória, com menos detalhe.", "Uses less memory, with less detail.", 0},
    {"DM_VK_TEX_SOFT_LEVELS", "Redução das texturas", "Texture reduction", "Automática|Auto=;1|1=1;2|2=2;3|3=3", "Quanto maior, menos memória e menos detalhe.", "Higher uses less memory, with less detail.", 0},
    {"DM_VK_IMG_LIMIT_MB", "Memória para texturas", "Texture memory", "Automática|Auto=;1 GB|1 GB=1024;2 GB|2 GB=2048;3 GB|3 GB=3072;4 GB|4 GB=4096", "O máximo que as texturas podem ocupar.", "The most the textures may take.", 0},
    {"DM_MEM_FILEBACK", "Economia de RAM", "RAM saver", AUTO3, "Guarda os shaders em disco. Para jogos que fecham por falta de memória.", "Keeps the shaders on disk. For games that close when memory runs out.", 0},
    {"DM_VK_IMG_PSI", "Proteção de memória", "Memory guard", AUTO3, "Solta texturas quando a memória aperta.", "Lets textures go when memory runs short.", 0},
    // Controls
    {"DM_PAD_MAP", "Mapear botões", "Button mapping",
     "Do app|The app's=;Xbox|Xbox=BUTTON_A=A,BUTTON_B=B,BUTTON_X=X,BUTTON_Y=Y;Nintendo|Nintendo=BUTTON_A=B",
     "Para escolher botão por botão, abra o menu dentro do jogo.", "To choose button by button, open the menu inside the game.", 0},
    {"DM_BUTTON_ICONS", "Ícones dos botões", "Button icons", "Nintendo|Nintendo=;Xbox|Xbox=xbox;PlayStation|PlayStation=ps", "O desenho dos botões dentro do jogo.", "How the game draws its buttons.", 0},
    {"DM_BUTTON_ICONS_COLOR", "Cor dos ícones", "Icon colour", "Branco|White=;Colorido|Colour=1", "Em alguns jogos os ícones continuam brancos.", "In some games the icons stay white.", 0},
    {"DM_XBOX_LABELS", "Letras do Xbox", "Xbox letters", APP3, "Troca só as letras dos botões e mantém o desenho da Nintendo.", "Swaps the buttons' letters alone and keeps Nintendo's drawing.", 0},
    {"DM_RUMBLE", "Vibração", "Rumble", APP3, "A vibração do controle neste jogo.", "The controller's rumble in this game.", 0},
    {"DM_RUMBLE_GAIN", "Força da vibração", "Rumble strength", "Do app|The app's=;25%|25%=0.25;50%|50%=0.50;75%|75%=0.75;100%|100%=1.00;150%|150%=1.50;200%|200%=2.00",
     "O quanto o controle vibra neste jogo.", "How strong the rumble is in this game.", 0},
    {"DM_MOTION", "Giroscópio", "Gyro", APP3, "O movimento do controle, quando ele tem.", "The controller's motion, when it has it.", 0},
    {"DM_MOTION_INVERT", "Inverter giroscópio", "Invert gyro", "Do app|The app's=;Não|Off=none;Horizontal|Horizontal=h;Vertical|Vertical=v;Os dois|Both=hv", "Troca o sentido do movimento.", "Turns the motion the other way.", 0},
    // Game
    {"DM_LANG", "Idioma do jogo", "Game language", "Do app|The app's=;Português (BR)|Portuguese (BR)=pt-BR;Português|Portuguese=pt;English (US)|English (US)=en-US;English (UK)|English (UK)=en-GB;Español (LA)|Spanish (LA)=es-419;Español|Spanish=es;Français|French=fr;Français (CA)|French (CA)=fr-CA;Deutsch|German=de;Italiano|Italian=it;Nederlands|Dutch=nl;Russo|Russian=ru;Japonês|Japanese=ja;Coreano|Korean=ko;Chinês simplificado|Chinese (Simplified)=zh-Hans;Chinês tradicional|Chinese (Traditional)=zh-Hant;Polski|Polish=pl;Tailandês|Thai=th",
     "Se o jogo não tiver o idioma, vale a alternativa das Configurações do app.", "When the game lacks the language, the app's Settings give the alternative.", 0},
    {"volume", "Volume", "Volume", "0%|0%=0;10%|10%=10;20%|20%=20;30%|30%=30;40%|40%=40;50%|50%=50;60%|60%=60;70%|70%=70;80%|80%=80;90%|90%=90;100%|100%=100", "O volume deste jogo.", "This game's volume.", 1},
    // Advanced
    {"VKDRIVER", "Driver de vídeo", "Video driver", "", "O driver da GPU, só neste jogo.", "The GPU driver, for this game only.", 0},
    {"DISABLE_GAMESCOPE_WSI", "Camada da Steam", "Steam layer", "Automática|Auto=;Desligada|Off=1", "Desligue se a imagem travar ou piscar pela Steam.", "Turn it off if the picture freezes or flickers from Steam.", 0},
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
static char gp_ini[1300], gp_env[1300];
// The page's rows: OPTS, then this game's own options from its profile (<pack>/game.tsv, the rows the in-game menu's Game tab and the Android app
// show): option rows (a switch each), option_group rows (one choice among their members: key "@<group>"), the aspect ratio (aspect_plan rows);
// the vegetation only for a profile with mesh_vegetation_cut rows, and the frame rate cap with the profile's fps_modes
#define NDYN 40
static opt_t gs_dyn[NDYN]; static char gs_str[NDYN][4][360]; static int gs_ndyn;
static const opt_t *gs_rows[sizeof OPTS / sizeof *OPTS + NDYN]; static int gs_n;   // the rows of the tab shown
static const opt_t *gs_all[sizeof OPTS / sizeof *OPTS + NDYN]; static int gs_nall;   // every row of this game
// The page's subjects (LT / RT): Picture, Performance, Controls, Game (its language, volume and own options), Advanced
enum { GC_DISPLAY, GC_PERF, GC_CONTROLS, GC_GAME, GC_ADV, GC_N };
static int gs_cat = GC_DISPLAY;
static const char *gc_name(int c) {
    static const char *pt[GC_N] = {"Imagem", "Desempenho", "Controles", "Jogo", "Avançado"}, *en[GC_N] = {"Picture", "Performance", "Controls", "Game", "Advanced"};
    return ui_lang ? en[c] : pt[c];
}
static int gs_is_dyn(const opt_t *o);
static int gc_of(const opt_t *o) {
    static const char *const perf[] = {"@@preset", "DM_FPS_TARGET", "hud", "DM_VK_PSO_ASYNC", "DM_VK_TEX_SOFT", "DM_VK_TEX_SOFT_LEVELS", "DM_VK_IMG_LIMIT_MB", "DM_MEM_FILEBACK", "DM_VK_IMG_PSI", NULL};
    static const char *const disp[] = {"DM_OPMODE", "@up", "DM_VK_FSR_SHARP", "DM_RES_SCALE", "DM_VK_STRETCH", "DM_VK_PICTURE_SIZE", "DM_VK_PICTURE_ASPECT", "DM_VK_VEGETATION", NULL};
    static const char *const ctl[] = {"DM_PAD_MAP", "DM_BUTTON_ICONS", "DM_BUTTON_ICONS_COLOR", "DM_XBOX_LABELS", "DM_RUMBLE", "DM_RUMBLE_GAIN", "DM_MOTION", "DM_MOTION_INVERT", NULL};
    static const char *const adv[] = {"VKDRIVER", "DISABLE_GAMESCOPE_WSI", "DM_VK_INSTANCE", "DM_VK_CLASSIC_RP", "DM_VK_MESH_PREPASS_SKIP", "DM_NVN_GPU_TS", NULL};
    for (int i = 0; perf[i]; i++) if (!strcmp(o->key, perf[i])) return GC_PERF;
    for (int i = 0; disp[i]; i++) if (!strcmp(o->key, disp[i])) return GC_DISPLAY;
    for (int i = 0; ctl[i]; i++) if (!strcmp(o->key, ctl[i])) return GC_CONTROLS;
    for (int i = 0; adv[i]; i++) if (!strcmp(o->key, adv[i])) return GC_ADV;
    return GC_GAME;   // the language, the volume, the profile's own options
}
static const char *opt_value(const opt_t *o);
static const char *gs_env(const char *k);
static int gs_shown(const opt_t *o) {   // an option that means nothing with the others as they are is not listed
    const char *v;
    if (!strcmp(o->key, "DM_VK_FSR_SHARP")) return (v = gs_env("DM_VK_FSR")) && !strcmp(v, "1");
    if (!strcmp(o->key, "DM_VK_TEX_SOFT_LEVELS")) return (v = gs_env("DM_VK_TEX_SOFT")) && !strcmp(v, "1");
    if (!strcmp(o->key, "DM_BUTTON_ICONS_COLOR")) return (v = gs_env("DM_BUTTON_ICONS")) && *v;
    if (!strcmp(o->key, "DM_XBOX_LABELS")) return !((v = gs_env("DM_BUTTON_ICONS")) && *v);   // the icons' drawing brings its own letters (hle_fs.c labels_on)
    if (!strcmp(o->key, "DM_RUMBLE_GAIN")) return !((v = gs_env("DM_RUMBLE")) && !strcmp(v, "0"));
    if (!strcmp(o->key, "DM_MOTION_INVERT")) return !((v = gs_env("DM_MOTION")) && !strcmp(v, "0"));
    return 1;
}
static void gs_filter(void) {   // the open subject's rows, in page order
    gs_n = 0;
    for (int i = 0; i < gs_nall; i++) if (gc_of(gs_all[i]) == gs_cat && gs_shown(gs_all[i])) gs_rows[gs_n++] = gs_all[i];
}
static struct { char name[64], members[600]; } gs_grp[9]; static int gs_ngrp;   // the profile's, then "up", the upscaler's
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
            char ch[360]; size_t n = (size_t)snprintf(ch, sizeof ch, "Automático|Auto=;Do jogo|Game's own=0");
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
        const opt_t *d = gs_add("DM_VK_PICTURE_ASPECT", "Formato da imagem", "Original|Original=;16:10|16:10=16:10;21:9|21:9=21:9;4:3|4:3=4:3",
                                "Desenha o jogo em outro formato. Numa tela 16:9, os outros ficam com bordas.");
        if (d) { gs_dyn[d - gs_dyn].en = "Picture shape"; gs_dyn[d - gs_dyn].help_en = "Draws the game in another shape. On a 16:9 screen the others get borders."; gs_all[gs_nall++] = d; }
    }
    (void)first_dyn;
    snprintf(gs_grp[gs_ngrp].name, sizeof gs_grp[0].name, "up"); snprintf(gs_grp[gs_ngrp].members, sizeof gs_grp[0].members, "DM_VK_PRESENT_NEAREST,DM_VK_FSR,DM_VK_PRESENT_SGSR"); gs_ngrp++;
    gs_filter();
}
static void gs_load(const game_t *g) {
    ensure_game_settings((game_t *)g);
    gs_build(g);
    snprintf(gp_ini, sizeof gp_ini, "%s/settings.ini", g->save);
    snprintf(gp_env, sizeof gp_env, "%s/game.env", g->dir);
    n_ini = kv_load(gp_ini, g_ini, 40); n_env = kv_load(gp_env, g_env, 60);
    gs_filter();
}
static const char *gs_env(const char *k) { return kv_get(g_env, n_env, k); }
static int preset_now(void);
static void preset_apply(int p);
static const char *opt_value(const opt_t *o) {
    if (!strcmp(o->key, "@@preset")) { static const char *const v[4] = {"0", "1", "2", "3"}; return v[preset_now() & 3]; }   // 3: custom, none of its choices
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
    if (!strcmp(o->key, "@@preset")) { preset_apply(v && *v ? atoi(v) : 0); return; }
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
    return cur && strcmp(cur, "0") ? -1 : 0;
}

// ------------------------------------------------------------------ jobs: copy / move a game folder, back up / restore saves
static struct { pid_t pid; int kind; char src[1100], dst[1200], label[200]; long long total; uint32_t t0; } job;   // kind 1 copy, 2 move, 3 backup, 4 restore, 5 a mods step (src: the game, dst: its log)
static void mods_refresh(const char *dir);   // the Mods screen's env lines again after a mods step (below)
static int job_start(int kind, const char *label, const char *src, const char *dst, char *const argv[]) {
    if (job.pid > 0) { say_warn(L("Espere a tarefa atual terminar", "Wait for the current task to finish")); return 0; }
    memset(&job, 0, sizeof job); job.kind = kind;
    snprintf(job.label, sizeof job.label, "%s", label); snprintf(job.src, sizeof job.src, "%s", src); snprintf(job.dst, sizeof job.dst, "%s", dst);
    job.total = kind <= 2 ? dir_bytes(src, 0) : 0; job.t0 = sdl.GetTicks();
    pid_t p = fork();
    if (p == 0) {
        int nul = kind == 5 ? open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644) : open("/dev/null", O_WRONLY);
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
    if (ok) say(s); else if (job.kind == 5) { char e[1500]; snprintf(e, sizeof e, "%s (%s)", s, job.dst); say_err(e); } else say(s);
    if (job.kind == 5) mods_refresh(job.src);
    scan_library(); detect_games(); cache_clear();
}
static void job_card(void) {
    if (job.pid <= 0) return;
    int w = 900, h = 150, x = (DW - w) / 2, y = DH - 300;
    rrect(x, y, w, h, 24, alpha(U_CARD2, 250));
    text(x + 40, y + 26, F_ROW, job.label, U_TEXT, w - 80);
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
// the page: Play, then a row of five (Settings, Steam, Saves, Copy, More); More holds Move, the update / rebuild and Remove
enum { GA_PLAY, GA_SET, GA_MODS, GA_STEAM, GA_SAVES, GA_COPY, GA_MORE, GA_N };
static int more_open, more_sel;
static int gs_pane, gs_ch;   // the game settings: the focus on the list (0) or on the open option's choices (1), and the choice under it
static int opt_custom(const opt_t *o, int ci) { return ci < 0 && (!strcmp(o->key, "@@preset") || !strcmp(o->key, "DM_PAD_MAP")); }
static int dest_for;   // 1 copy, 2 move
static void do_remove(void) {
    game_t *g = gpage(); if (!g || !g->dir[0]) return;
    rm_rf(g->dir); say_ok(L("Jogo removido", "Game removed"));
    scan_library(); detect_games(); cur_game = -1; lib_sel = 0; go(SCR_LIB);
}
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
            if (build_start()) go(SCR_INSTALL);
            else { bld.host_only = 0; qapp[0] = 0; say_err(msg); }
            return;
        }
        say_err(L("O arquivo do jogo não está na pasta dos jogos", "The game's dump is not in the games folder"));
        return;
    }
    if (bld.active && !strcmp(det[found].app, qapp)) { say_warn(L("Este jogo já está sendo instalado", "This game is installing already")); go(SCR_INSTALL); return; }
    int busy = bld.active || qactive;
    if (!busy) for (int i = 0; i < ndet; i++) det[i].sel = 0;   // idle: marks left over are not a queue; busy: this one joins its end
    if (queue_add(found)) { if (busy) say(L("Entrou na fila de instalação", "Joined the install queue")); go(SCR_INSTALL); }
}
// ---------- game settings
// The profiles of use: a set of options at once
static const char *const PRE_KEYS[] = {"DM_FPS_TARGET", "DM_VK_PSO_ASYNC", "DM_VK_INSTANCE", "DM_VK_TEX_SOFT", "DM_VK_VEGETATION"};
#define NPREK ((int)(sizeof PRE_KEYS / sizeof *PRE_KEYS))
static const char *const PRE_VAL[3][NPREK] = {
    {"*", NULL, NULL, NULL, NULL},      // Balanced: what the game's profile chose ("*": the frame rate cap as the player left it, unless Battery's 30)
    {"*", "2", "1", "1", "0"},          // Performance: pipelines in the background, instanced draws, lighter textures and vegetation
    {"30", NULL, NULL, "1", "0"},       // Battery: 30 fps, lighter textures and vegetation
};
static int preset_now(void) {   // 0..2, or 3 custom
    for (int p = 0; p < 3; p++) {
        int same = 1;
        for (int k = 0; k < NPREK && same; k++) { const char *v = kv_get(g_env, n_env, PRE_KEYS[k]); const char *w = PRE_VAL[p][k]; if (v && !*v) v = NULL; same = (w && !strcmp(w, "*")) ? !(v && !strcmp(v, "30")) : (!v && !w) || (v && w && !strcmp(v, w)); }
        if (same) return p;
    }
    return 3;
}
static void preset_apply(int p) {
    for (int k = 0; k < NPREK; k++) {
        const char *w = PRE_VAL[p][k];
        if (w && !strcmp(w, "*")) { const char *v = kv_get(g_env, n_env, PRE_KEYS[k]); if (v && !strcmp(v, "30")) n_env = kv_set(g_env, n_env, 60, PRE_KEYS[k], NULL); continue; }
        n_env = kv_set(g_env, n_env, 60, PRE_KEYS[k], w);
    }
    kv_save(gp_env, g_env, n_env, 1, "# Peanuts Native: this game's options (the builder's game page writes them; run.sh exports them)\n");
}
// The page: on the left the subjects (an icon each, LT / RT), the open one's name, large, and its options; on the right the option under the focus, what it does
// and its choices. A goes to the choices and picks one, B comes back; ‹ › changes the value from the list. Every height comes from the text size chosen
static void opt_label(const opt_t *o, char *lb, size_t n) {
    char v[600]; int ci = opt_index(o);
    if (opt_custom(o, ci)) snprintf(lb, n, "%s", L("Personalizado", "Custom"));
    else if (ci < 0) snprintf(lb, n, "%s", opt_value(o) ? opt_value(o) : ""); else opt_choice(o, ci, lb, n, v, sizeof v);
}
static void opt_pick(const opt_t *o, int i) { char lb[200], v[600]; if (opt_choice(o, i, lb, sizeof lb, v, sizeof v) == 0) opt_set(o, v[0] ? v : (o->ini ? "0" : NULL)); }
static void opt_reset(const opt_t *o) {
    if (o->ini) opt_set(o, !strcmp(o->key, "volume") ? "80" : !strcmp(o->key, "hud") ? (def_hud ? "1" : "0") : "0");
    else opt_set(o, NULL);
}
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
static void gs_subject(int c) { gs_cat = (c + GC_N) % GC_N; gs_sel = 0; gs_pane = 0; gs_filter(); cache_clear(); }
static void tap_gsrow(int i) { gs_sel = i; gs_pane = 0; }
static void tap_gsch(int i) { if (gs_sel < gs_n) { const opt_t *o = gs_rows[gs_sel]; gs_ch = i; opt_pick(o, i); gs_keep(o); } }
static void gc_line(int x0, int y0, int x1, int y1, int t, SDL_Color c) {   // a thick line, as squares along it
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); if (!n) n = 1;
    for (int i = 0; i <= n; i++) fill(x0 + (x1 - x0) * i / n - t / 2, y0 + (y1 - y0) * i / n - t / 2, t, t, c);
}
static void gc_icon(int k, int cx, int cy, int s, SDL_Color c, SDL_Color bg) {   // the in-game menu's drawings (menu_linux.c tab_icon), about 2s wide
    int t = s / 5 > 2 ? s / 5 : 2;
    switch (k) {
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
static int gs_changed(int c) {   // how many of a subject's options are not at their default (the volume and the counter always have a value)
    int n = 0; for (int i = 0; i < gs_nall; i++) { const opt_t *o = gs_all[i]; if (gc_of(o) == c && !o->ini && gs_shown(o) && opt_index(o) != 0) n++; } return n;
}
static void scr_gameset(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    gs_filter();
    if (gs_sel >= gs_n) gs_sel = gs_n - 1; if (gs_sel < 0) gs_sel = 0;
    const int foot = DH - 84, X = 60, W = 1000, PX = 1110, PW = DW - PX;
    fill(0, 0, DW, DH, U_BG);
    fill(PX, 0, PW, foot, U_BG2);
    // the subjects
    int th = 76, gap = 14, tw = (W - (GC_N - 1) * gap) / GC_N, ty = 36;
    for (int c = 0; c < GC_N; c++) {
        int tx = X + c * (tw + gap), on = c == gs_cat; SDL_Color bg = on ? U_SELFILL : U_CARD;
        rrect(tx, ty, tw, th, 16, bg);
        gc_icon(c, tx + tw / 2, ty + th / 2, 20, on ? U_TEXT : U_DIM, bg);
        if (!on && gs_changed(c)) circle(tx + tw - 20, ty + 20, 5, U_ACC);   // something set in there
        hit_fn(tx, ty, tw, th, gs_subject, c, 0);
    }
    int y = ty + th + 26, hT = lh(F_TITLE);
    gc_icon(gs_cat, X + 34, y + hT / 2, 28, U_ACC, U_BG);
    textt(X + 88, y, F_TITLE, gc_name(gs_cat), U_TEXT, 0);
    y += hT + 22;
    // its options
    int rh = lh(F_ROW) + 26, rg = 10, vis = (foot - 20 - y + rg) / (rh + rg), top = 0;
    if (gs_n > vis) { top = gs_sel - vis / 2; if (top > gs_n - vis) top = gs_n - vis; if (top < 0) top = 0; }
    for (int i = top; i < gs_n && i < top + vis; i++) {
        const opt_t *o = gs_rows[i]; int ry = y + (i - top) * (rh + rg), on = i == gs_sel, ty1 = text_mid(ry, rh, F_ROW);
        rrect(X, ry, W, rh, 14, on ? (gs_pane ? U_CARD2 : U_SELFILL) : U_CARD);
        if (on && gs_pane) rframe(X, ry, W, rh, 14, 3, U_ACC);
        char lb[200] = ""; opt_label(o, lb, sizeof lb);
        int def = o->ini || opt_index(o) == 0, ar = on && !gs_pane, nw = textt(X + 28, ty1, F_ROW, ui_lang ? o->en : o->pt, U_TEXT, W * 62 / 100);
        int mv = W - 28 - nw - 40 - 28 - (ar ? 84 : 0), lw = text_w(F_ROW, lb); if (lw > mv) lw = mv;
        int vx = X + W - 28 - (ar ? 36 : 0) - lw;
        hit_fn(X, ry, W, rh, tap_gsrow, i, 0);
        textt(vx, ty1, F_ROW, lb, def ? (on && !gs_pane ? U_TEXT : U_DIM) : on && !gs_pane ? U_TEXT : U_ACC, mv);
        if (ar) {
            textt(vx - 36, ty1, F_ROW, "‹", U_TEXT, 0); textt(X + W - 42, ty1, F_ROW, "›", U_TEXT, 0);
            hit_pad(vx - 60, ry, 60, rh, HP_LEFT); hit_pad(X + W - 70, ry, 70, rh, HP_RIGHT);
        }
    }
    if (gs_n > vis) { int h = vis * (rh + rg) - rg, bh = h * vis / gs_n, by = y + (h - bh) * top / (gs_n - vis); rrect(X + W + 14, y, 6, h, 3, U_CARD); rrect(X + W + 14, by, 6, bh, 3, U_FAINT); }
    // the option under the focus: whose game this is, what it does, its choices
    int x = PX + 40, w = PW - 90, py = 36;
    draw_cover(g->tid, g->dir, g->name, x, py, 76, 76, 255);
    char nm[256]; pretty_name(g->name, nm, sizeof nm);
    { int h2 = lh(F_ROW) + lh(F_TINY), yy = py + (76 - h2) / 2; textt(x + 98, yy, F_ROW, nm, U_TEXT, w - 98); textt(x + 98, yy + lh(F_ROW), F_TINY, L("Configurações deste jogo", "This game's settings"), U_DIM, w - 98); }
    py += 76 + 26; fill(x, py, w, 1, U_LINE); py += 26;
    if (gs_n) {
        const opt_t *o = gs_rows[gs_sel];
        const char *on = ui_lang ? o->en : o->pt; int hf = text_w(F_TITLE, on) <= w ? F_TITLE : F_BIG;   // a name too long for one large line: the next size, in two
        py += text_wrap(x, py + font_shift[hf], hf, on, U_TEXT, w, lh(hf), 2) + 8;
        const char *hp = ui_lang ? o->help_en : o->help_pt;
        if (hp && *hp) py += text_wrap(x, py + font_shift[F_SMALL], F_SMALL, hp, U_DIM, w, lh(F_SMALL), 5);
        py += 22;
        static const char *pd_pt[3] = {"O que o perfil do jogo escolheu", "Menos travadas, texturas mais leves", "30 fps, menos calor e mais bateria"};
        static const char *pd_en[3] = {"What the game's profile chose", "Fewer hitches, lighter textures", "30 fps, less heat, more battery"};
        int pre = !strcmp(o->key, "@@preset"), ci = opt_index(o), n = 0; char lb[200], v[600];
        while (opt_choice(o, n, lb, sizeof lb, v, sizeof v) == 0) n++;
        if (!gs_pane) gs_ch = ci < 0 ? 0 : ci;
        int ch = lh(F_ROW) + (pre ? lh(F_TINY) : 0) + 24, cg = 8, cv = (foot - 24 - py + cg) / (ch + cg), ct = 0; if (cv < 1) cv = 1;
        if (n > cv) { ct = gs_ch - cv / 2; if (ct > n - cv) ct = n - cv; if (ct < 0) ct = 0; }
        for (int i = ct; i < n && i < ct + cv; i++) {
            int cy = py + (i - ct) * (ch + cg), on = i == ci, foc = gs_pane && i == gs_ch; opt_choice(o, i, lb, sizeof lb, v, sizeof v);
            SDL_Color bg = on ? U_SELFILL : U_CARD;
            rrect(x, cy, w, ch, 14, bg); if (foc) rframe(x, cy, w, ch, 14, 4, U_ACC);
            circle(x + 36, cy + ch / 2, 14, on ? U_TEXT : U_DIM); circle(x + 36, cy + ch / 2, 11, bg); if (on) circle(x + 36, cy + ch / 2, 7, U_TEXT);
            int yy = cy + (ch - lh(F_ROW) - (pre ? lh(F_TINY) : 0)) / 2;
            textt(x + 70, yy, F_ROW, lb, U_TEXT, w - 90);
            if (pre) textt(x + 70, yy + lh(F_ROW), F_TINY, ui_lang ? pd_en[i] : pd_pt[i], on ? U_TEXT : U_DIM, w - 90);
            hit_fn(x, cy, w, ch, tap_gsch, i, 0);
        }
        if (n > cv) { int h = cv * (ch + cg) - cg, bh = h * cv / n, by = py + (h - bh) * ct / (n - cv); rrect(x + w + 16, py, 6, h, 3, U_CARD); rrect(x + w + 16, by, 6, bh, 3, U_FAINT); }
    }
    if (gs_pane) { const char *h[] = {"A", L("Escolher", "Choose"), "B", L("Voltar à lista", "Back to the list"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Ver opções", "See the choices"), "LT RT", L("Assunto", "Subject"), "X", L("Restaurar", "Reset"), "B", L("Voltar", "Back"), ""}; hints(h); }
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
    if (press_b()) { go(SCR_GAME); return; }
    if (press_x()) { opt_reset(o); gs_keep(o); return; }
    if (press_a()) { gs_pane = 1; gs_ch = opt_index(o) < 0 ? 0 : opt_index(o); return; }
    int dir = edge_right() ? 1 : edge_left() ? -1 : 0;
    if (dir) { opt_cycle(o, dir); gs_keep(o); }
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
    job_start(3, L("Cópia do save", "Save copy"), g->save, out, argv);
}
// after each run (Settings › Games › Automatic save copies): <date>_auto.tar.gz beside the backups; the last 5 automatic ones stay
static void save_auto(const game_t *g) {
    if (!g->dir[0] || !is_dir(g->save)) return;
    saves_scan(g); mkdir_p(bk_dir);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    char out[1500]; snprintf(out, sizeof out, "%s/%04d-%02d-%02d_%02d-%02d-%02d_auto.tar.gz", bk_dir, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    pid_t p = fork();
    if (p == 0) { int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); } execlp("tar", "tar", "-czf", out, "-C", g->dir, "save", (char *)NULL); _exit(127); }
    if (p > 0) { int st; while (waitpid(p, &st, 0) < 0 && errno == EINTR) {} if (!WIFEXITED(st) || WEXITSTATUS(st)) unlink(out); }
    saves_scan(g);   // newest first: past the fifth automatic copy, the older ones go
    for (int i = 0, k = 0; i < nbk; i++) if (strstr(bk_name[i], "_auto.")) { if (++k > 5) { char p2[1500]; snprintf(p2, sizeof p2, "%s/%s", bk_dir, bk_name[i]); unlink(p2); } }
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
    vgrad(0, 0, DW, 120, U_HEAD, U_BG);
    draw_cover(g->tid, g->dir, g->name, 70, 26, 70, 70, 255);
    char t[256]; pretty_name(g->name, t, sizeof t);
    text(166, 26, F_BIG, L("Saves", "Saves"), U_TEXT, 0); text(166, 72, F_SMALL, t, U_DIM, DW - 300);
    static uint32_t last; if (sdl.GetTicks() - last > 1500) { last = sdl.GetTicks(); saves_scan(g); }
    // left: copy now, the automatic copies switch, where they are
    int lx = 70, lw = 620, y = 150;
    rrect(lx, y, lw, 130, 22, saves_sel == 0 ? U_SEL : U_CARD);
    hit_sel(lx, y, lw, 130, &saves_sel, 0, HP_A, 0); hit_sel(lx, y + 150, lw, 130, &saves_sel, 1, HP_A, 0);
    circle(lx + 60, y + 65, 28, U_OK); fill(lx + 47, y + 62, 26, 6, U_BG); fill(lx + 57, y + 52, 6, 26, U_BG);
    text(lx + 110, y + 26, F_ROW, L("Fazer cópia agora", "Make a copy now"), U_TEXT, lw - 140);
    text(lx + 110, y + 72, F_SMALL, L("Guarda o save como está agora", "Keeps the save as it is now"), saves_sel == 0 ? U_TEXT : U_DIM, lw - 140);
    rrect(lx, y + 150, lw, 130, 22, saves_sel == 1 ? U_SEL : U_CARD);
    text(lx + 30, y + 176, F_ROW, L("Cópias automáticas", "Automatic copies"), U_TEXT, lw - 200);
    text(lx + 30, y + 222, F_SMALL, L("Ao fechar o jogo · as 5 últimas ficam", "When the game closes · the last 5 stay"), saves_sel == 1 ? U_TEXT : U_DIM, lw - 60);
    {   // a switch
        int sx = lx + lw - 110, sy = y + 182;
        rrect(sx, sy, 76, 40, 20, auto_saves ? U_OK : U_CARD2);
        circle(auto_saves ? sx + 56 : sx + 20, sy + 20, 15, U_TEXT);
    }
    char where[1400]; snprintf(where, sizeof where, "%s %s", L("Guardadas em", "Kept in"), bk_dir);
    wrap_text(lx + 4, y + 310, F_TINY, where, U_FAINT, lw - 8, 3, 28);
    // right: the copies, newest first; A restores one
    int x = lx + lw + 40, w = DW - x - 70, rh = 96;
    text(x, y - 4, F_SMALL, L("Cópias guardadas", "Saved copies"), U_DIM, 0);
    if (!nbk) { rrect(x, y + 40, w, 120, 22, U_CARD); text(x + 30, y + 80, F_SMALL, L("Nenhuma cópia ainda. A primeira aparece aqui.", "No copies yet. The first one shows up here."), U_DIM, w - 60); }
    int vis = 7, first = saves_sel - 2 - vis + 1; if (first < 0) first = 0;
    for (int i = first; i < nbk && i < first + vis; i++) {
        int ry = y + 40 + (i - first) * rh, on = saves_sel == i + 2;
        hit_sel(x, ry, w, rh - 12, &saves_sel, i + 2, HP_A, HF_TAP2);   // restoring is asked first anyway; a tap picks, a second one asks
        rrect(x, ry, w, rh - 12, 18, on ? U_SEL : U_CARD);
        int yy, mo, dd, hh, mi, ss; char d[120];
        if (sscanf(bk_name[i], "%d-%d-%d_%d-%d-%d", &yy, &mo, &dd, &hh, &mi, &ss) == 6) snprintf(d, sizeof d, "%02d/%02d/%04d  ·  %02d:%02d", dd, mo, yy, hh, mi);
        else snprintf(d, sizeof d, "%s", bk_name[i]);
        text(x + 30, ry + 12, F_ROW, d, U_TEXT, w - 300);
        char p2[1500], sz[40]; snprintf(p2, sizeof p2, "%s/%s", bk_dir, bk_name[i]); struct stat st; size_text(!stat(p2, &st) ? st.st_size : 0, sz, sizeof sz);
        text(x + 30, ry + 52, F_TINY, sz, on ? U_TEXT : U_FAINT, 200);
        if (strstr(bk_name[i], "_auto.")) chip(x + w - 200, ry + 26, L("AUTOMÁTICA", "AUTOMATIC"), U_CARD2, U_DIM);
        else chip(x + w - 200, ry + 26, L("MANUAL", "MANUAL"), alpha(U_ACC, 60), U_ACC);
    }
    job_card();
    if (saves_sel >= 2) { const char *h[] = {"A", L("Restaurar esta cópia", "Restore this copy"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Escolher", "Select"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void saves_handle(void) {
    int n = 2 + nbk;
    if (edge_up() && saves_sel > 0) saves_sel--;
    if (edge_down() && saves_sel < n - 1) saves_sel++;
    if (edge_right() && saves_sel < 2 && nbk) saves_sel = 2;
    if (edge_left() && saves_sel >= 2) saves_sel = 0;
    if (press_b()) { go(SCR_GAME); return; }
    if (saves_sel == 1 && press_a()) { auto_saves = !auto_saves; save_config(); return; }
    if (!press_a()) return;
    if (saves_sel == 0) save_backup();
    else { snprintf(restore_pick, sizeof restore_pick, "%s", bk_name[saves_sel - 2]); ask(L("Restaurar esta cópia? O save atual fica guardado ao lado (save.before-restore).", "Restore this copy? The current save is kept beside it (save.before-restore)."), save_restore); }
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
    if (!strcmp(dst, g->dir)) { say_warn(L("O jogo já está aí", "The game is already there")); return; }
    if (is_dir(dst)) { say_err(L("Já existe um jogo com esse nome no destino", "A game with that name is already there")); return; }
    mkdir_p(parent);
    if (dest_for == 2 && !rename(g->dir, dst)) { say_ok(L("Jogo movido", "Game moved")); scan_library(); go(SCR_LIB); return; }   // the same file system: instant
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
        hit_sel(x, ry, w, rh - 14, &dest_ui_sel, i, HP_A, 0);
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
       S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, S_PADMAP, S_UPDATE,
       S_THEME, S_SCALE, S_ORDER, S_SPACE, S_STEAMALL, S_AUTOSAVE, S_STYLE, S_INSTUI, S_SETUI, S_GLANG, S_GLANG2, S_N };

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
    SDL_Color body = U_CARD2, edge = U_LINE, lit = ui_style ? U_BANANA : U_ACC, on_lit = ui_style ? U_ONBAN : U_BG;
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
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, U_HEAD, U_BG);
    text(70, 26, F_BIG, L("Mapeamento de botões", "Button mapping"), U_TEXT, 0);
    text(70, 76, F_SMALL, L("Botão do Switch ← botão do controle. Vale para todos os jogos (a página do jogo pode escolher outro).", "Switch button ← controller button. For every game (a game's page can pick another)."), U_DIM, DW - 140);
    {   // the controller at the left, the chosen Switch button lit, and what presses it
        int k = pm_sel >= PM_ACT_N ? PM_ROWS[pm_sel - PM_ACT_N] : -1;
        rrect(70, 140, 780, DH - 140 - 110, 28, U_BG2);
        pm_controller(460, 470, k);
        if (k >= 0) {
            char who[300]; pm_who(pm_cur, k, who, sizeof who);
            char l1[200]; snprintf(l1, sizeof l1, "%s %s", L("Botão do Switch:", "Switch button:"), pm_sw_label(k));
            text_center(460, 730, F_ROW, l1, U_TEXT);
            char l2[400]; snprintf(l2, sizeof l2, "%s %s", L("Apertado por:", "Pressed by:"), who);
            text_center(460, 784, F_SMALL, l2, pm_row_default(pm_cur, k) ? U_DIM : U_ACC);
        } else text_center(460, 730, F_SMALL, L("Escolha um botão na lista para vê-lo aqui", "Pick a button on the list to see it here"), U_DIM);
        const char *nm = pad ? sdl.GameControllerName(pad) : NULL;
        text_center(460, 850, F_TINY, nm ? nm : L("nenhum controle conectado", "no controller connected"), nm ? U_FAINT : U_BAD);
    }
    int x = 890, y = 140, w = DW - 70 - 890 - 30, rh = 62, vis = 12, top = pm_sel - vis + 1; if (top < 0) top = 0;
    char v[300];
    for (int i = top; i < PM_LIST && i < top + vis; i++) {
        int ry = y + (i - top) * rh, on = i == pm_sel;
        rrect(x, ry, w, rh - 8, 14, on ? U_SEL : i < PM_ACT_N ? U_CARD2 : U_CARD);
        SDL_Color vc = U_DIM;
        if (i == PM_ACT_AUTO) {
            text(x + 30, ry + 10, F_ROW, L("Detectar e mapear sozinho", "Detect and map by itself"), U_TEXT, w * 2 / 3);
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
static void tools_offer(void);   // nxb.c, after TOOLS_TAG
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
    if (upd.st == UP_TOOLS && upd.quiet) tools_offer();   // the app was updated but not its build tools: ask, as the start does without a connection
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
// the sections, as Peanuts Android's (SettingsSections): Library, Console, Graphics, Sound, Controls, App
enum { SC_LIBRARY, SC_CONSOLE, SC_NEWGAMES, SC_CONTROLS, SC_APP, SC_N };   // New games: the defaults a game gets when it is installed (window, fullscreen, FPS counter, volume)
static const int SC_ITEMS[SC_N][13] = {
    {S_GAMES, S_ADDONS, S_DEST, S_SPACE, S_ORDER, S_STEAMALL, S_AUTOSAVE, -1},
    {S_KEYS, S_TOOLS, S_LOG, -1},
    {S_WIN, S_FULL, S_HUD, S_VOL, -1},
    {S_PADMAP, S_RUMBLE, S_RGAIN, S_MOTION, S_INVH, S_INVV, S_XBOX, -1},
    {S_STYLE, S_THEME, S_SCALE, S_SETUI, S_INSTUI, S_VIEW, S_LANG, S_GLANG, S_GLANG2, S_UPDATE, S_WIZ, S_QUIT, -1},
};
static void area_icon(int a, int cx, int cy, SDL_Color c);   // the game page's (further down)
static int set_cat;
static int sc_n(int c) { int n = 0; while (n < 13 && SC_ITEMS[c][n] >= 0) n++; return n; }
// The games' languages (Settings › App): console codes and their names. The fonts have no Cyrillic, Korean or Thai, so those are named in Portuguese / English
static const char *const GLANG[][3] = {{"pt-BR", "Português (BR)", "Portuguese (BR)"}, {"pt", "Português", "Portuguese"}, {"en-US", "English (US)", "English (US)"},
    {"en-GB", "English (UK)", "English (UK)"}, {"es-419", "Español (LA)", "Spanish (LA)"}, {"es", "Español", "Spanish"}, {"fr", "Français", "French"},
    {"fr-CA", "Français (CA)", "French (CA)"}, {"de", "Deutsch", "German"}, {"it", "Italiano", "Italian"}, {"nl", "Nederlands", "Dutch"}, {"ru", "Russo", "Russian"},
    {"ja", "Japonês", "Japanese"}, {"ko", "Coreano", "Korean"}, {"zh-Hans", "Chinês simplificado", "Chinese (Simplified)"},
    {"zh-Hant", "Chinês tradicional", "Chinese (Traditional)"}, {"pl", "Polski", "Polish"}, {"th", "Tailandês", "Thai"}};
#define NGLANG (int)(sizeof GLANG / sizeof *GLANG)
static int glang_idx(const char *c) { for (int i = 0; i < NGLANG; i++) if (!strcmp(GLANG[i][0], c)) return i; return -1; }
static const char *glang_name(const char *c) { int i = glang_idx(c); return i < 0 ? c : ui_lang ? GLANG[i][2] : GLANG[i][1]; }
// the next one, d = ±1; first: "" (the interface's) comes before the list
static void glang_step(char *v, size_t n, int d, int with_same) {
    int k = with_same ? NGLANG + 1 : NGLANG, i = v[0] ? glang_idx(v) + with_same : 0;
    if (i < 0) i = 0;
    i = (i + (d < 0 ? k - 1 : 1)) % k;
    snprintf(v, n, "%s", with_same && !i ? "" : GLANG[i - with_same][0]);
}
static const char *sc_name(int c) {
    switch (c) {
        case SC_LIBRARY: return L("Biblioteca", "Library");
        case SC_CONSOLE: return L("Console", "Console");
        case SC_NEWGAMES: return L("Jogos novos", "New games");
        case SC_CONTROLS: return L("Controles", "Controls");
        default: return L("Aplicativo", "App");
    }
}
// what a row does, under the list
static const char *set_help(int i) {
    switch (i) {
        case S_LANG: return L("O idioma do Peanuts e do menu dentro do jogo.", "The language of Peanuts and of the in-game menu.");
        case S_GLANG: return L("O idioma em que todos os jogos começam (a página de cada jogo pode trocar). Igual ao do Peanuts: Português (BR) ou English (US).",
                               "The language every game starts in (each game's page can change it). Same as Peanuts: Portuguese (BR) or English (US).");
        case S_GLANG2: return L("Se o jogo não tem o idioma escolhido, ele usa este. Sem nenhum dos dois: o mesmo idioma de outra região (Português no lugar de Português (BR)), senão o do jogo.",
                                "When the game lacks the chosen language, it gets this one. Without either: the same language for another region (Portuguese for Portuguese (BR)), else the game's own.");
        case S_THEME: return L("As cores, em qualquer interface. Mudam na hora.", "The colours, in either interface. They change at once.");
        case S_STYLE: return L("Peanuts Linux: a deste builder. Peanuts Android: a do app Android (início com todos os jogos, páginas por áreas).", "Peanuts Linux: this builder's. Peanuts Android: the Android app's (one Home with every game, pages by areas).");
        case S_SCALE: return L("‹ › muda o tamanho das letras, de 80% a 150%. Vale na hora.", "‹ › changes the letter size, 80% to 150%. Applies at once.");
        case S_VIEW: return L("Como a biblioteca mostra os jogos (Y na biblioteca também muda).", "How the library shows the games (Y in the library changes it too).");
        case S_ORDER: return L("A ordem dos jogos na biblioteca.", "The order of the games in the library.");
        case S_WIZ: return L("Refaz a configuração inicial: pastas, chaves, controle.", "Runs the first-time setup again: folders, keys, controller.");
        case S_QUIT: return L("Fecha o Peanuts.", "Closes Peanuts.");
        case S_STEAMALL: return L("Põe todos os jogos na Steam como atalho. Os que já estão lá ficam como estão.", "Adds every game to Steam as a shortcut. The ones already there stay as they are.");
        case S_SETUI: return L("Lista e detalhes: as opções numa lista curta e, ao lado, a escolhida com a explicação inteira e o controle dela. Clássico: cada opção com a explicação embaixo.", "List and details: the options in a short list and, beside it, the one picked with its whole explanation and its control. Classic: each option with its explanation under it.");
        case S_INSTUI: return L("Durante a instalação, a lateral da aba Instalar mostra o jogo instalando agora, as etapas, o que vem a seguir e o que terminou. Clássico: o painel anterior.", "While installing, the Install page's side shows the game installing now, its steps, what comes next and what finished. Classic: the previous panel.");
        case S_AUTOSAVE: return L("Guarda uma cópia do save ao fechar cada jogo (as 5 últimas ficam).", "Keeps a copy of the save each time a game closes (the last 5 stay).");
        case S_GAMES: return L("Onde estão os seus .nsp / .xci. As subpastas também são lidas.", "Where your .nsp / .xci are. Subfolders are read too.");
        case S_ADDONS: return L("Updates e DLCs, se estiverem em outra pasta.", "Updates and DLC, when they are in another folder.");
        case S_KEYS: return L("As chaves do seu console. Ficam só neste aparelho.", "Your console's keys. They stay on this device.");
        case S_DEST: return L("Onde cada jogo instalado fica (uma pasta por jogo).", "Where each installed game goes (a folder per game).");
        case S_SPACE: return L("Quanto os jogos instalados ocupam e quanto resta no destino.", "How much the installed games take and how much is left at the destination.");
        case S_TOOLS: return L("O que instala os jogos. A instala de novo se faltar algo.", "What installs the games. A installs them again if something is missing.");
        case S_LOG: return L("O que aconteceu na última instalação, linha a linha.", "What happened in the last install, line by line.");
        case S_WIN: case S_FULL: case S_HUD: case S_VOL: return L("O padrão que cada jogo novo recebe ao ser instalado. Depois, cada jogo tem o seu na página do jogo e no menu dentro do jogo.", "The default each new game gets when it is installed. After that, each game has its own on its page and in the in-game menu.");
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
// the installed games' size and the free space at the destination, counted now and then (walking every folder is slow)
static void space_text(char *o, size_t n) {
    static uint32_t at; static long long used, fr; static int ng = -1;
    if (ng != ngames || !at || sdl.GetTicks() - at > 60000) {
        at = sdl.GetTicks(); ng = ngames; used = 0;
        for (int i = 0; i < ngames; i++) if (games[i].dir[0]) used += dir_bytes(games[i].dir, 0);
        struct statvfs fs; fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0;
    }
    char a[40], b[40]; size_text(used, a, sizeof a); size_text(fr, b, sizeof b);
    snprintf(o, n, L("%s em %d jogo(s)  ·  %s livres", "%s in %d game(s)  ·  %s free"), a, ngames, b);
}
static void set_row(int i, const char **plab, const char **pval, char *v, size_t vn, SDL_Color *pvc) {   // a settings row: its name, its value, the value's colour
    const char *lab = "", *val = ""; SDL_Color vc = U_DIM; v[0] = 0;
    switch (i) {
        case S_LANG: lab = L("Idioma do Peanuts", "Peanuts language"); val = ui_lang ? "English" : "Português"; break;
        case S_GLANG: lab = L("Idioma dos jogos", "Games' language");
            if (game_lang[0]) val = glang_name(game_lang); else { snprintf(v, vn, "%s (%s)", L("Igual ao do Peanuts", "Same as Peanuts"), glang_name(ui_lang ? "en-US" : "pt-BR")); val = v; } vc = U_ACC; break;
        case S_GLANG2: lab = L("Se o jogo não tiver", "If the game lacks it"); val = game_lang2[0] ? glang_name(game_lang2) : L("O do próprio jogo", "The game's own"); break;
        case S_STYLE: lab = L("Interface", "Interface"); val = ui_style ? "Peanuts Android" : "Peanuts Linux"; vc = U_ACC; break;
        case S_THEME: lab = L("Cores", "Colours"); val = ui_lang ? THEMES[ui_theme].en : THEMES[ui_theme].pt; vc = U_ACC; break;
        case S_SCALE: lab = L("Tamanho do texto", "Text size"); snprintf(v, vn, "%d%%", ui_scale); val = v; break;
        case S_VIEW: lab = ui_style ? L("Vista do início", "Home view") : L("Vista da biblioteca", "Library view");
            val = ui_style ? view_name(lib_view) : lib_view_r == 0 ? L("Carrossel", "Carousel") : lib_view_r == 1 ? L("Grade", "Grid") : L("Lista", "List"); break;
        case S_ORDER: lab = L("Ordem da biblioteca", "Library order"); val = order_name(lib_order); break;
        case S_STEAMALL: { int have = 0, m = steam_todo(&have); lab = L("Todos os jogos na Steam", "Every game in Steam");
            snprintf(v, vn, m ? L("%d para adicionar", "%d to add") : L("Todos já estão lá", "All there already"), m); val = v; vc = m ? U_ACC : U_OK; break; }
        case S_SETUI: lab = L("Layout das configurações", "Settings layout"); val = set_ui ? L("Lista e detalhes", "List and details") : L("Clássico", "Classic"); vc = U_ACC; break;
        case S_INSTUI: lab = L("Painel de instalação", "Install panel"); val = inst_ui ? L("Novo", "New") : L("Clássico", "Classic"); vc = U_ACC; break;
        case S_AUTOSAVE: lab = L("Cópias automáticas do save", "Automatic save copies"); val = auto_saves ? L("Sim", "On") : L("Não", "Off"); if (auto_saves) vc = U_OK; break;
        case S_SPACE: lab = L("Espaço usado", "Space used"); space_text(v, vn); val = v; break;
        case S_GAMES: lab = L("Pasta dos jogos", "Games folder"); val = games_dir; break;
        case S_ADDONS: lab = L("Pasta de updates e DLCs", "Updates and DLC folder"); val = addons_dir[0] ? addons_dir : L("(a mesma dos jogos)", "(the games folder)"); break;
        case S_KEYS: lab = "prod.keys"; val = keys_path; if (!is_file(keys_path)) vc = U_BAD; break;
        case S_DEST: lab = L("Onde instalar os jogos", "Where games are installed"); val = builds_dir; break;
        case S_WIN: lab = set_ui ? L("Janela", "Window") : L("Janela (jogos novos)", "Window (new games)"); val = WINDOWS[def_window]; break;
        case S_FULL: lab = set_ui ? L("Tela cheia", "Fullscreen") : L("Tela cheia (jogos novos)", "Fullscreen (new games)"); val = def_fullscreen ? L("Sim", "On") : L("Não", "Off"); break;
        case S_VOL: lab = set_ui ? L("Volume", "Volume") : L("Volume (jogos novos)", "Volume (new games)"); snprintf(v, vn, "%d%%", def_volume); val = v; break;
        case S_HUD: lab = set_ui ? L("Contador de FPS", "FPS counter") : L("Contador de FPS (jogos novos)", "FPS counter (new games)"); val = def_hud ? L("Sim", "On") : L("Não", "Off"); break;
        case S_UPDATE: lab = L("Atualizações do app", "App updates"); upd_value(v, vn, &vc); val = v; break;
        case S_TOOLS: lab = L("Ferramentas de build", "Build tools"); val = tools_ok() ? "OK" : L("ausentes: A instala", "missing: A installs"); vc = tools_ok() ? U_OK : U_BAD; break;
        case S_LOG: lab = L("Log da última instalação", "Last installation log"); val = bld.err[0] ? L("com erro", "with an error") : ""; if (bld.err[0]) vc = U_BAD; break;
        case S_WIZ: lab = L("Assistente inicial", "First-run wizard"); val = L("refazer", "run again"); break;
        case S_QUIT: lab = L("Sair do Peanuts", "Quit Peanuts"); break;
        case S_RUMBLE: lab = L("Vibração", "Rumble"); val = ctl_rumble ? L("Sim", "On") : L("Não", "Off"); break;
        case S_RGAIN: lab = L("Intensidade da vibração", "Rumble strength"); snprintf(v, vn, "%d%%", ctl_rumble_gain); val = v; if (!ctl_rumble) vc = U_FAINT; break;
        case S_MOTION: lab = L("Movimento (giroscópio)", "Motion (gyro)"); val = ctl_motion ? L("Quando houver", "When there is one") : L("Não", "Off"); break;
        case S_INVH: lab = L("Inverter giroscópio: horizontal", "Invert gyro: horizontal"); val = ctl_inv_h ? L("Sim", "On") : L("Não", "Off"); if (ctl_inv_h) vc = U_ACC; break;
        case S_INVV: lab = L("Inverter giroscópio: vertical", "Invert gyro: vertical"); val = ctl_inv_v ? L("Sim", "On") : L("Não", "Off"); if (ctl_inv_v) vc = U_ACC; break;
        case S_XBOX: lab = L("Rótulos de botões do Xbox", "Xbox button labels"); val = ctl_xbox ? L("Sim", "On") : L("Não", "Off"); break;
        case S_PADMAP: lab = L("Mapeamento de botões", "Button mapping"); val = pm_kind_label(pm_kind(ctl_padmap)); if (ctl_padmap[0]) vc = U_ACC; break;
    }
    *plab = lab; *pval = val; *pvc = vc;
}
// the sections, on the left (LT / RT; the hints at the foot say so)
static void tap_cat(int c) { if (set_cat != c) { set_cat = c; set_sel = 0; cache_clear(); } }
static void set_cats(int lx, int ly, int lw) {
    for (int c = 0; c < SC_N; c++) {   // the selected one on banana yellow, each with its icon
        int y = ly + c * 76, on = c == set_cat;
        hit_fn(lx, y, lw, 64, tap_cat, c, 0);
        if (on && ui_style) rrect(lx, y, lw, 64, 32, U_BANANA);
        else if (on) { rrect(lx, y, lw, 64, 18, U_SELFILL); fill(lx, y + 16, 5, 32, U_ACC); }
        SDL_Color ic = on ? (ui_style ? U_ONBAN : U_TEXT) : U_DIM;
        int cx = lx + 40, cy = y + 32;
        switch (c) {
            case SC_LIBRARY: tab_icon(0, cx, cy, ic); break;
            case SC_CONSOLE: rrect(cx - 16, cy - 11, 32, 22, 6, ic); fill(cx - 10, cy - 5, 20, 10, on ? U_BANANA : U_BG); break;
            case SC_NEWGAMES: area_icon(0, cx, cy, ic); break;
            case SC_CONTROLS: area_icon(2, cx, cy, ic); break;
            default: tab_icon(2, cx, cy, ic); break;
        }
        { char nm[120]; ell_end(F_ROW, sc_name(c), lw - 90, nm, sizeof nm); textt(lx + 78, text_mid(y, 64, F_ROW), F_ROW, nm, on ? (ui_style ? U_ONBAN : U_TEXT) : (ui_style ? U_TEXT : U_DIM), 0); }
    }
}
static void scr_settings_new(void);
static void scr_settings(void) {
    fill(0, 0, DW, DH, U_BG);
    header(2);
    int lx = 70, ly = 150, lw = 340;
    if (set_ui) { scr_settings_new(); return; }
    set_cats(lx, ly, lw);
    // the rows: name, what it does under it, the value on the right
    int n = sc_n(set_cat); if (set_sel >= n) set_sel = n - 1; if (set_sel < 0) set_sel = 0;
    int x = lx + lw + 40, y = 150, w = DW - x - 70, rh = 108, vis = (DH - 120 - y) / rh, top = set_sel - vis + 1; if (top < 0) top = 0;
    for (int k = top; k < n && k < top + vis; k++) {
        int i = SC_ITEMS[set_cat][k];
        int ry = y + (k - top) * rh, on = k == set_sel;
        rrect(x, ry, w, rh - 12, 18, on ? U_SEL : U_CARD);
        hit_sel(x, ry, w, rh - 12, &set_sel, k, HP_A, HF_LR);   // the row; its ends are ‹ and ›
        const char *lab, *val; char v[1300]; SDL_Color vc; set_row(i, &lab, &val, v, sizeof v, &vc);
        int vw = text_w(F_SMALL, val); if (vw > w / 2) vw = w / 2;
        text(x + 30, ry + 14, F_ROW, lab, i == S_QUIT ? U_BAD : U_TEXT, w - vw - 120);
        text(x + 30, ry + 58, F_TINY, set_help(i), on ? U_TEXT : U_FAINT, w - vw - 120);
        if (i == S_SCALE) {   // a slider, 80% to 150%, and the value at its end
            int sw = 420, sx = x + w - 30 - 110 - sw, sy = ry + 40, kx = sx + (ui_scale - 80) * sw / 70;
            rrect(sx, sy - 4, sw, 8, 4, on ? alpha(U_TEXT, 70) : U_CARD2);
            rrect(sx, sy - 4, kx - sx, 8, 4, U_ACC);
            for (int st = 80; st <= 150; st += 10) circle(sx + (st - 80) * sw / 70, sy, 3, st <= ui_scale ? U_ACC : U_FAINT);
            circle(kx, sy, on ? 15 : 12, U_TEXT);
            text(sx, sy + 14, F_TINY, "A", U_FAINT, 0); text_right(sx + sw, sy + 8, F_SMALL, "A", U_FAINT);
            text_right(x + w - 30, ry + 26, F_ROW, v, on ? U_TEXT : U_ACC);
            continue;
        }
        if (i == S_THEME) {   // the theme's colours, beside its name
            const theme_t *th = &THEMES[ui_theme]; int sx = x + w - 30 - vw - (on ? 76 : 0) - 100;
            SDL_Color sw[3] = {hexc(th->bg), hexc(th->card), hexc(th->banana)};
            for (int k2 = 0; k2 < 3; k2++) { circle(sx + k2 * 34, ry + 42, 15, alpha(U_TEXT, 120)); circle(sx + k2 * 34, ry + 42, 13, sw[k2]); }
        }
        if (on && (i == S_THEME || i == S_STYLE || i == S_ORDER || i == S_VIEW || i == S_LANG || i == S_GLANG || i == S_GLANG2)) { text(x + w - 86 - vw, ry + 28, F_SMALL, "‹", U_TEXT, 0); text_right(x + w - 30, ry + 28, F_SMALL, "›", U_TEXT); text_right(x + w - 56, ry + 30, F_SMALL, val, U_TEXT); }
        else text_right(x + w - 30, ry + 30, F_SMALL, val, vc);
    }
    if (n > vis) { int th = vis * rh - 12, bh = th * vis / n, by = y + (th - bh) * top / (n - vis); rrect(x + w + 12, y, 6, th, 3, U_CARD); rrect(x + w + 12, by, 6, bh, 3, U_DIM); }
    const char *h[] = {"A", L("Escolher", "Select"), "‹ ›", L("Mudar", "Change"), "LT RT", L("Categoria", "Category"), "B", L("Início", "Home"), ""}; hints(h);
}

// ---------- Settings, list and details (Settings › Settings layout; set_ui 0 draws the classic rows)
static void ell_end(int fi, const char *s, int maxw, char *o, size_t n) {   // s cut at its end with "…" to fit maxw
    snprintf(o, n, "%s", s); if (maxw <= 0 || text_w(fi, o) <= maxw) return;
    size_t k = strlen(s);
    while (k > 0) { k--; while (k > 0 && ((unsigned char)s[k] & 0xC0) == 0x80) k--; snprintf(o, n, "%.*s…", (int)k, s); if (text_w(fi, o) <= maxw) return; }
}
static void ell_mid(int fi, const char *s, int maxw, char *o, size_t n) {   // a path cut in its middle: "/home/user/…/keys/prod.keys"
    snprintf(o, n, "%s", s); if (maxw <= 0 || text_w(fi, o) <= maxw) return;
    size_t L0 = strlen(s);
    for (size_t keep = L0; keep > 4; keep--) {
        size_t a = keep * 2 / 5, bs = L0 - (keep - a);
        while (a > 0 && ((unsigned char)s[a] & 0xC0) == 0x80) a--;
        while (bs < L0 && ((unsigned char)s[bs] & 0xC0) == 0x80) bs++;
        snprintf(o, n, "%.*s…%s", (int)a, s, s + bs);
        if (text_w(fi, o) <= maxw) return;
    }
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
static int set_is_path(int i) { return i == S_GAMES || i == S_ADDONS || i == S_DEST || i == S_KEYS; }
static const char *set_action(int i) {   // what the buttons do on a row, at the panel's foot
    switch (i) {
        case S_GAMES: case S_ADDONS: return L("A escolhe outra pasta", "A picks another folder");
        case S_DEST: return L("A escolhe onde instalar", "A picks where to install");
        case S_KEYS: return L("A escolhe o arquivo", "A picks the file");
        case S_STEAMALL: return L("A adiciona os que faltam", "A adds the missing ones");
        case S_TOOLS: return L("A instala as ferramentas de novo", "A installs the tools again");
        case S_LOG: return L("A abre o log", "A opens the log");
        case S_WIZ: return L("A começa o assistente", "A starts the wizard");
        case S_QUIT: return L("A fecha o Peanuts", "A closes Peanuts");
        case S_UPDATE: return L("A faz o próximo passo: verificar, baixar ou instalar", "A does the next step: check, download or install");
        case S_PADMAP: return L("‹ › escolhe o padrão  ·  A abre o editor", "‹ › picks the preset  ·  A opens the editor");
        case S_SCALE: case S_RGAIN: case S_VOL: return L("‹ › ajusta", "‹ › adjusts");
        case S_SPACE: return "";
        default: return L("A ou ‹ › muda", "A or ‹ › changes");
    }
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
static void scr_settings_new(void) {
    fill(0, 0, DW, DH, U_BG);
    header(2);
    int lx = 70, ly = 150, lw = 340;
    set_cats(lx, ly, lw);
    // the rows: name and value, one line each, their height from the text size
    int n = sc_n(set_cat); if (set_sel >= n) set_sel = n - 1; if (set_sel < 0) set_sel = 0;
    int x = lx + lw + 30, y = 150, w = 760, rh = lh(F_ROW) + 26; if (rh < 66) rh = 66;
    int vis = (DH - 100 - y) / rh, top = set_sel - vis + 1; if (top < 0) top = 0;
    char v[1300], vb[1400]; const char *lab, *val; SDL_Color vc;
    for (int k = top; k < n && k < top + vis; k++) {
        int i = SC_ITEMS[set_cat][k], ry = y + (k - top) * rh, on = k == set_sel, ch = rh - 8;
        rrect(x, ry, w, ch, 16, on ? U_SEL : U_CARD);
        hit_sel(x, ry, w, ch, &set_sel, k, HP_A, HF_LR);
        set_row(i, &lab, &val, v, sizeof v, &vc);
        int vmax = w * 2 / 5;
        if (set_is_path(i)) ell_mid(F_SMALL, val, vmax, vb, sizeof vb); else ell_end(F_SMALL, val, vmax, vb, sizeof vb);
        int vw = text_w(F_SMALL, vb);
        if (i == S_THEME) {   // the colours beside their name
            const theme_t *th = &THEMES[ui_theme]; uint32_t c3[3] = {th->bg, th->card, th->banana};
            for (int q = 0; q < 3; q++) { int cx = x + w - 26 - vw - 16 - (2 - q) * 24 - 10; circle(cx, ry + ch / 2, 11, alpha(U_TEXT, 120)); circle(cx, ry + ch / 2, 9, hexc(c3[q])); }
            vw += 16 + 3 * 24;
        }
        { char lb[300]; ell_end(F_ROW, lab, w - 52 - vw - 24, lb, sizeof lb); textt(x + 26, text_mid(ry, ch, F_ROW), F_ROW, lb, i == S_QUIT ? U_BAD : U_TEXT, 0); }
        textt(x + w - 26 - text_w(F_SMALL, vb), text_mid(ry, ch, F_SMALL), F_SMALL, vb, on && vc.r == U_DIM.r && vc.g == U_DIM.g && vc.b == U_DIM.b ? U_TEXT : vc, 0);
    }
    if (n > vis) { int th = vis * rh - 8, bh = th * vis / n, by = y + (th - bh) * top / (n - vis); rrect(x + w + 8, y, 6, th, 3, U_CARD); rrect(x + w + 8, by, 6, bh, 3, U_DIM); }
    // the row picked, whole: its name, its explanation, its control, what the buttons do
    int px = x + w + 30, pw = DW - 70 - px, py = 150, ph = DH - 100 - py;
    rrect(px, py, pw, ph, 24, U_CARD);
    int i = SC_ITEMS[set_cat][set_sel], cx = px + 34, cw = pw - 68, cy = py + 28;
    set_row(i, &lab, &val, v, sizeof v, &vc);
    textt(cx, cy, F_BIG, lab, i == S_QUIT ? U_BAD : U_TEXT, cw); cy += lh(F_BIG) + 10;
    cy += text_wrap(cx, cy + font_shift[F_SMALL], F_SMALL, set_help(i), U_DIM, cw, lh(F_SMALL), 7) + 26;
    int foot = py + ph - 26 - lh(F_SMALL) - 20;   // the actions' line
    switch (i) {
        case S_SCALE: case S_RGAIN: case S_VOL: {
            int lo = i == S_SCALE ? 80 : i == S_RGAIN ? 25 : 0, hi = i == S_SCALE ? 150 : i == S_RGAIN ? 200 : 100, st = i == S_RGAIN ? 25 : 10;
            int cur = i == S_SCALE ? ui_scale : i == S_RGAIN ? ctl_rumble_gain : def_volume;
            snprintf(vb, sizeof vb, "%d%%", cur); textt(cx + (cw - text_w(F_TITLE, vb)) / 2, cy, F_TITLE, vb, i == S_RGAIN && !ctl_rumble ? U_FAINT : U_TEXT, 0); cy += lh(F_TITLE) + 14;
            set_slider(cx, cy, cw, cur, lo, hi, st, i == S_SCALE);
            break;
        }
        case S_THEME: {   // every colour scheme, two columns, the one in use marked
            int cols = 2, gw = (cw - 14) / cols, gh = lh(F_SMALL) + 18, rows = (NTHEMES + cols - 1) / cols, fit = (foot - 14 - cy) / (gh + 8);
            if (fit < 1) fit = 1;
            int r0 = ui_theme / cols - fit / 2; if (r0 > rows - fit) r0 = rows - fit; if (r0 < 0) r0 = 0;
            for (int k = r0 * cols; k < NTHEMES && k < (r0 + fit) * cols; k++) {
                int gx = cx + (k % cols) * (gw + 14), gy = cy + (k / cols - r0) * (gh + 8), cur = k == ui_theme;
                rrect(gx, gy, gw, gh, 12, cur ? U_SEL : U_CARD2);
                const theme_t *th = &THEMES[k]; uint32_t c3[3] = {th->bg, th->card, th->banana};
                for (int q = 0; q < 3; q++) { circle(gx + 22 + q * 22, gy + gh / 2, 10, alpha(U_TEXT, 120)); circle(gx + 22 + q * 22, gy + gh / 2, 8, hexc(c3[q])); }
                char tn[120]; ell_end(F_SMALL, ui_lang ? th->en : th->pt, gw - 100, tn, sizeof tn); textt(gx + 22 + 3 * 22, text_mid(gy, gh, F_SMALL), F_SMALL, tn, cur ? U_TEXT : U_DIM, 0);
            }
            break;
        }
        case S_GAMES: case S_ADDONS: case S_DEST: case S_KEYS:
            cy += path_wrap(cx, cy, F_SMALL, val, vc.r == U_BAD.r && vc.g == U_BAD.g ? U_BAD : U_TEXT, cw, 4) + 8;
            if (i == S_KEYS && !is_file(keys_path)) textt(cx, cy, F_SMALL, L("Arquivo não encontrado.", "File not found."), U_BAD, cw);
            break;
        default:
            if (val[0]) {
                int arrows = !strcmp(set_action(i), L("A ou ‹ › muda", "A or ‹ › changes")) || i == S_PADMAP;
                char o[1400]; ell_end(F_ROW, val, cw - (arrows ? 120 : 0), o, sizeof o);
                int ow = text_w(F_ROW, o), ox = cx + (arrows ? 50 : 0);
                if (arrows) { textt(cx, cy, F_ROW, "‹", U_DIM, 0); textt(ox + ow + 26, cy, F_ROW, "›", U_DIM, 0); }
                textt(ox, cy, F_ROW, o, vc.r == U_DIM.r && vc.g == U_DIM.g && vc.b == U_DIM.b ? U_TEXT : vc, 0);
            }
            break;
    }
    const char *act = set_action(i);
    if (act[0]) { fill(cx, foot - 18, cw, 1, U_CARD2); textt(cx, foot, F_SMALL, act, U_DIM, cw); }
    const char *h[] = {"A", L("Escolher", "Select"), "‹ ›", L("Mudar", "Change"), "LT RT", L("Categoria", "Category"), "B", L("Início", "Home"), ""}; hints(h);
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
        case S_GLANG: if (d || a) { glang_step(game_lang, sizeof game_lang, d ? d : 1, 1); save_config(); cache_clear(); } break;
        case S_GLANG2: if (d || a) { glang_step(game_lang2, sizeof game_lang2, d ? d : 1, 0); save_config(); cache_clear(); } break;
        case S_STYLE: if (d || a) {   // the other interface; its own colours come along when the colours were the first one's default
            int def_old = ui_style ? 7 : 0; ui_style = !ui_style;
            if (ui_theme == def_old) ui_theme = ui_style ? 7 : 0;
            theme_apply(); save_config(); cache_clear(); set_cat = SC_APP; set_sel = 0; } break;
        case S_THEME: if (d || a) { ui_theme = (ui_theme + (d < 0 ? NTHEMES - 1 : 1)) % NTHEMES; theme_apply(); save_config(); cache_clear(); } break;
        case S_SCALE: if (d) { int ns = ui_scale + 10 * d; if (ns < 80) ns = 80; if (ns > 150) ns = 150; if (ns != ui_scale) { ui_scale = ns; cache_clear(); fonts_open(); save_config(); } } break;
        case S_ORDER: if (d || a) { lib_order = (lib_order + (d < 0 ? 3 : 1)) % 4; save_config(); scan_library(); cache_clear(); } break;
        case S_STEAMALL: if (a) steam_all(); break;
        case S_AUTOSAVE: if (d || a) { auto_saves = !auto_saves; save_config(); } break;
        case S_INSTUI: if (d || a) { inst_ui = !inst_ui; save_config(); } break;
        case S_SETUI: if (d || a) { set_ui = !set_ui; save_config(); cache_clear(); } break;
        case S_VIEW: if (d || a) { if (ui_style) lib_view = (lib_view + (d < 0 ? HV_N - 1 : 1)) % HV_N; else lib_view_r = (lib_view_r + (d < 0 ? 2 : 1)) % 3; save_config(); cache_clear(); } break;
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
    draw_log_box(70, 150, DW - 140, DH - 290, 24);
    if (g_blog_path[0]) { char p[1400]; snprintf(p, sizeof p, "%s %s", L("Log completo:", "Full log:"), g_blog_path); text(70, DH - 132, F_TINY, p, U_DIM, DW - 140); }
    const char *h[] = {"X", L("Limpar", "Clear"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void log_handle(void) {
    if (press_b()) go(SCR_SETTINGS);
    if (press_x()) { bld.len = 0; bld.tail[0] = 0; bld.err[0] = 0; cache_clear(); }
}

#define WX (ui_style ? 760 : 300)
#define WW (ui_style ? DW - 760 - 150 : DW - 600)
// ------------------------------------------------------------------ first-run wizard
// 0 language, 1 games folder, 2 updates / DLC folder, 3 keys, 4 where games go, 5 summary
static void wiz_card(const char *title, const char *sub) {
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, DH, U_HEAD, U_BG);
    text(70, 46, F_BIG, "Peanuts Native", U_TEXT, 0);
    text(70, 96, F_SMALL, L("Configuração inicial", "First-time setup"), U_DIM, 0);
    if (ui_style) {   // the peanut on its round tile (SetupPeanut): whole on the welcome, a crack more with each step, open at the end
        int cx = 400, cy = 560, r = 230;
        circle(cx, cy, r, U_CARD2);
        if (wiz_step < 6) {
            peanut(cx, cy, 130, U_BANANA, U_WARN);
            sdl.SetRenderDrawColor(ren, U_ONBAN.r, U_ONBAN.g, U_ONBAN.b, 255);
            for (int k = 0; k < wiz_step; k++) {   // the cracks, zigzag across the waist
                int y = cy - 40 + k * 16;
                for (int t = 0; t < 3; t++) { sdl.RenderDrawLine(ren, cx - 60 + k * 6, y + t, cx - 20, y + 14 + t); sdl.RenderDrawLine(ren, cx - 20, y + 14 + t, cx + 18, y - 4 + t); sdl.RenderDrawLine(ren, cx + 18, y - 4 + t, cx + 56 - k * 4, y + 10 + t); }
            }
        } else {   // open: the two halves apart, the kernels between them
            circle(cx - 70, cy - 70, 90, U_BANANA); circle(cx + 80, cy + 80, 96, U_BANANA);
            circle(cx - 70, cy - 70, 66, U_WARN); circle(cx + 80, cy + 80, 70, U_WARN);
            circle(cx - 60, cy - 60, 30, mixc(U_BANANA, U_TEXT, 40)); circle(cx + 70, cy + 70, 32, mixc(U_BANANA, U_TEXT, 40));
        }
    }
    {   // the step bar: "Step 3 of 7" over seven segments
        char sp[80]; snprintf(sp, sizeof sp, L("Passo %d de 7", "Step %d of 7"), wiz_step + 1);
        int bw = 560, bx = DW - 70 - bw, sw = (bw - 6 * 8) / 7;
        text_right(DW - 70, 40, F_SMALL, sp, U_DIM);
        for (int i = 0; i < 7; i++) rrect(bx + i * (sw + 8), 86, sw, 8, 4, i < wiz_step ? U_OK : i == wiz_step ? U_ACC : U_CARD2);
    }
    rrect(WX - 60, 180, WW + 120, DH - 330, 30, U_CARD);
    text(WX, 220, F_TITLE, title, U_TEXT, WW);
    text(WX, 300, F_SMALL, sub, U_DIM, WW);
}
static void wiz_option(int i, const char *label, const char *detail, int good) {
    int x = WX, y = 380 + i * 110, w = WW, on = i == wiz_sel;
    hit_sel(x, y, w, 96, &wiz_sel, i, HP_A, 0);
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
            snprintf(d, sizeof d, "%s", games_dir);
            wiz_option(0, L("Usar esta pasta", "Use this folder"), d, 0); wiz_option(1, L("Escolher outra pasta…", "Pick another folder…"), "", 0);
            {   // what is in it, at a glance
                char c[120]; if (ndet) snprintf(c, sizeof c, ndet == 1 ? L("1 jogo encontrado", "1 game found") : L("%d jogos encontrados", "%d games found"), ndet);
                else snprintf(c, sizeof c, "%s", L("Nenhum jogo aqui", "No games here"));
                int cw = text_w(F_SMALL, c) + 70, xx = (WX + WW) - 34 - cw;
                rrect(xx, 380 + 26, cw, 44, 22, ndet ? mixc(U_CARD, U_OK, 20) : U_WTINT);
                circle(xx + 24, 380 + 48, 7, ndet ? U_OK : U_WARN);
                text(xx + 42, 380 + 33, F_SMALL, c, ndet ? U_OK : U_WARN, 0);
            }
            break;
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
            text(WX, 300, F_SMALL, fd, pad ? U_ACC : U_WARN, WW);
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
                circle(WX + 30, y + 24, 12, ok[i] ? U_OK : U_WARN);
                text(WX + 64, y + 6, F_ROW, rows[i], U_TEXT, 700);
                text_right((WX + WW), y + 10, F_SMALL, vals[i], ok[i] ? U_OK : U_WARN);
            }
            int y = 380 + 4 * 76 + 20, bw = (WW - 24) / 2;
            rrect(WX, y, bw, 90, 45, U_BANANA); if (wiz_sel == 0) rframe(WX - 5, y - 5, bw + 10, 100, 50, 3, U_TEXT);
            text_center(WX + bw / 2, y + 26, F_ROW, ngames ? L("Ir para o início", "Go Home") : L("Começar", "Start"), U_ONBAN);
            rrect(WX + bw + 24, y, bw, 90, 45, wiz_sel == 1 ? U_SEL : U_CARD2);
            char vj[120]; snprintf(vj, sizeof vj, "%s (%d)", L("Ver jogos para instalar", "See games to install"), ndet);
            text_center(WX + bw + 24 + bw / 2, y + 26, F_ROW, vj, wiz_sel == 1 ? U_TEXT : U_DIM);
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
    int n = wiz_step == 0 || wiz_step == 1 || wiz_step == 2 || wiz_step == 3 ? 2 : wiz_step == 4 ? (ndu ? (ndu < 4 ? ndu : 4) : 1) : wiz_step == 5 ? 4 : 2;
    if ((edge_up() || (wiz_step == 6 && edge_left())) && wiz_sel > 0) wiz_sel--;
    if ((edge_down() || (wiz_step == 6 && edge_right())) && wiz_sel < n - 1) wiz_sel++;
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
        case 6: wizard_done = 1; save_config(); go(wiz_sel == 0 && ngames ? SCR_LIB : SCR_INSTALL); return;
    }
    wiz_step++; wiz_sel = 0;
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
        rrect(bx, by, bw, 76, 38, i ? U_CARD2 : (ui_style ? U_BANANA : U_SEL));
        hit_pad(bx, by, bw, 76, i ? HP_B : HP_A);
        int gx = bx + bw / 2 - (text_w(F_ROW, lb[i]) + 50) / 2; gx += glyph(gx, by + 38, gl[i]) + 14;
        textt(gx, text_mid(by, 76, F_ROW), F_ROW, lb[i], i == 0 && ui_style ? U_ONBAN : U_TEXT, 0);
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
    text(70, 34, F_BIG, pk_title(), U_TEXT, DW - 140);
    // the places
    int sx = 70, sy = 150, sw = 420;
    rrect(sx, sy, sw, DH - sy - 120, 22, U_BG2);
    text(sx + 30, sy + 22, F_TINY, L("LOCAIS", "PLACES"), U_FAINT, 0);
    for (int i = 0; i < pk_npl; i++) {
        int y = sy + 60 + i * 74, on = pk_focus == 0 && i == pk_place;
        hit_fn(sx + 14, y, sw - 28, 64, tap_place, i, HP_A);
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
        hit_fn(lx, y, lw, rh - 10, tap_ent, i, HP_A);   // a folder opens, a file is picked
        entry_t *e = &ent[i];
        if (e->kind == 2) {   // "use this folder": a button
            rrect(lx, y, lw, rh - 10, 16, U_BANANA); if (on) rframe(lx - 4, y - 4, lw + 8, rh - 2, 20, 3, U_TEXT);
            text(lx + 26, y + 14, F_ROW, L("Usar esta pasta", "Use this folder"), U_ONBAN, lw - 52);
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

// ---------- a game's page, as Peanuts Android's (dev.peanuts.ui.GamePage): the game at the left (its cover, name, version, play time and the one
// yellow button: Play, or Build), its areas at the right as tiles that say what is set; A opens an area in their place, the game stays at the left;
// L1 / R1 step to the area before or after; B goes back to the tiles, and from the tiles to Home; Y plays (or builds). A game that is not built yet
// opens on its Build area.
enum { AR_GRAPHICS, AR_MODS, AR_OPTIONS, AR_CONTROLS, AR_SAVES, AR_BUILD, AR_FILES, AR_HELP, AR_ADVANCED, AR_N };
static int gp_det = -1;          // the page of a game not built yet: its row in det[]
static int gp_area = -1, gp_tile, gp_row, gp_play;   // the area open (-1: the tiles), the tile, the area's row, the focus on the yellow button
static const char *area_name(int a) {
    static const char *pt[AR_N] = {"Gráficos", "Mods e cheats", "Opções do jogo", "Controles", "Saves", "Build", "Arquivos", "Ajuda", "Avançado"};
    static const char *en[AR_N] = {"Graphics", "Mods & Cheats", "Game options", "Controls", "Saves", "Build", "Files", "Help", "Advanced"};
    return ui_lang ? en[a] : pt[a];
}
static const char *area_about(int a) {
    switch (a) {
        case AR_GRAPHICS: return L("Como o jogo é desenhado e quão rápido roda. O que não for mudado aqui segue as Configurações.", "How the game is drawn and how fast it runs. What is not set here follows Settings.");
        case AR_MODS: return L("Cheats e mods que você trouxe. Um cheat vale na hora em que o jogo abre; um mod troca arquivos do jogo.", "Cheats and mods you brought. A cheat works as the game opens; a mod replaces the game's files.");
        case AR_OPTIONS: return L("As opções do próprio jogo e o idioma dele. A maioria vale a partir do próximo início.", "The game's own switches and its language. Most apply from the next start.");
        case AR_CONTROLS: return L("Vibração, botões e movimento neste jogo. O que não for mudado aqui segue as Configurações.", "Rumble, buttons and motion for this game. What is not set here follows Settings.");
        case AR_SAVES: return L("Os saves do jogo: guarde uma cópia ou traga uma de volta.", "The game's saves: back one up or bring one back.");
        case AR_BUILD: return L("Faz o jogo a partir dos seus arquivos: a base, o update e as DLCs.", "Makes the game from your files: the base, its update and DLC.");
        case AR_FILES: return L("A pasta do jogo, o atalho na Steam, copiar, mover e remover.", "The game's folder, its Steam shortcut, copy, move and remove.");
        case AR_HELP: return L("O tempo de jogo, o último log para relatar um problema e os detalhes do jogo.", "Your play time, the newest log for a bug report, and the game's details.");
        default: return L("Para testes e problemas. Cada opção começa no Automático.", "For testing and troubleshooting. Each switch starts at Auto.");
    }
}
// the areas' icons, on their round tile
static void area_icon(int a, int cx, int cy, SDL_Color c) {
    SDL_Color b = U_CARD2;
    switch (a) {
        case AR_GRAPHICS: rframe(cx - 18, cy - 14, 36, 28, 5, 3, c); circle(cx - 6, cy - 4, 4, c); sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255); for (int t = 0; t < 10; t++) sdl.RenderDrawLine(ren, cx - 12 + t, cy + 10 - t, cx + 14, cy + 10 - t / 2); break;
        case AR_MODS: sdl.SetRenderDrawColor(ren, c.r, c.g, c.b, 255); for (int t = 0; t < 14; t++) { sdl.RenderDrawLine(ren, cx - 14 + t, cy + 14 - t, cx - 4 + t, cy + 14 - t); } circle(cx + 8, cy - 8, 10, c); circle(cx + 8, cy - 8, 4, U_CARD2); break;
        case AR_OPTIONS: rrect(cx - 18, cy - 10, 36, 22, 10, c); circle(cx - 8, cy + 1, 4, b); circle(cx + 8, cy - 2, 3, b); circle(cx + 12, cy + 4, 3, b); break;
        case AR_CONTROLS: rrect(cx - 20, cy - 10, 40, 22, 11, c); fill(cx - 13, cy - 1, 10, 3, b); fill(cx - 9, cy - 5, 3, 10, b); circle(cx + 10, cy, 3, b); break;
        case AR_SAVES: rrect(cx - 16, cy - 16, 32, 32, 5, c); fill(cx - 8, cy - 16, 16, 10, b); fill(cx - 9, cy + 3, 18, 13, b); break;
        case AR_BUILD: ico_hammer(cx, cy, 30, c); break;
        case AR_FILES: rrect(cx - 18, cy - 10, 36, 26, 5, c); rrect(cx - 18, cy - 15, 16, 8, 3, c); break;
        case AR_HELP: circle(cx, cy, 17, c); text_center(cx, cy - 15, F_SMALL, "?", b); break;
        default: tab_icon(2, cx, cy, c); break;
    }
}
// an area's rows: an option (‹ ›), an action (A), a switch (A), a line of facts, or a heading
enum { RW_OPT, RW_ACT, RW_INFO, RW_HEAD, RW_SWITCH };
enum { AC_NONE, AC_PRESET, AC_COPYNOW, AC_AUTOSAVE, AC_RESTORE, AC_STEAM, AC_COPY, AC_MOVE, AC_REMOVE, AC_REBUILD, AC_USEUPD, AC_FORCE, AC_BUILD, AC_PLAY,
       AC_CH_MASTER, AC_CH_TOGGLE, AC_CH_IMPORT, AC_CH_DELFILE, AC_MOD_TOGGLE, AC_MOD_IMPORT, AC_MOD_PURGE, AC_MOD_BUILD, AC_MOD_SHADERS, AC_MOD_PORT };
typedef struct { int type, act, arg; const opt_t *o; char lab[160], val[300]; SDL_Color vc; const char *help; } arow_t;
static arow_t arow[80]; static int narow;
static arow_t *row_add(int type, int act, const char *lab, const char *val, SDL_Color vc, const char *help) {
    if (narow >= 80) return &arow[79];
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
static chent_t chent[160]; static int nchent; static char ch_files[16][200]; static int nch_files;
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
                if (nchent >= 160) { cur = NULL; continue; }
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
    kv_save(gp_env, g_env, n_env, 1, "# Peanuts Native: this game's options (the builder's game page writes them; run.sh exports them)\n");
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
static mod_t mods[48]; static int nmods;
static void mods_load(const game_t *g) {
    nmods = 0;
    char md[1300]; snprintf(md, sizeof md, "%s/mods", g->dir);
    DIR *d = opendir(md); if (!d) return;
    struct dirent *e; char tid[17]; snprintf(tid, sizeof tid, "%.16s", g->tid);
    while ((e = readdir(d)) && nmods < 48) {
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
    mod_t tmp[48]; int nt = 0;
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
static void mods_save(const game_t *g) {
    char p[1300]; snprintf(p, sizeof p, "%s/mods/enabled.txt", g->dir);
    FILE *f = fopen(p, "w");
    char ov[4000] = ""; size_t n = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on) {
        if (f) fprintf(f, "%s\n", mods[i].name);
        if (mods[i].romfs[0]) n += (size_t)snprintf(ov + n, n < sizeof ov ? sizeof ov - n : 0, "%s%s", n ? ":" : "", mods[i].romfs);
    }
    if (f) fclose(f);
    env_put("DM_ROMFS_OVERLAY", ov);
    // the mods' SD card files, read before the game's own card folder (DM_SDCARD, run.sh): first mod first, as the overlay (hle_fs.c MountSdCard)
    char sd[4000] = ""; n = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].sd[0]) n += (size_t)snprintf(sd + n, n < sizeof sd ? sizeof sd - n : 0, "%s%s", n ? ":" : "", mods[i].sd);
    env_put("DM_SDCARD_OVERLAY", sd);
    // the mods' own shaders (pn_mods.py shaders), first mod first, as the overlay
    char sl[4000] = ""; n = 0;
    for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].shd == 2)
        n += (size_t)snprintf(sl + n, n < sizeof sl ? sizeof sl - n : 0, "%smods/%s/pn-shaders/v-%s/dmsh_vk.lib", n ? ":" : "", mods[i].name, mod_chain());
    env_put("DM_VK_SHLIB_MODS", sl);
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
// the rows of Mods & cheats (both interfaces show them)
static void mc_rows(const game_t *g) {
    cheats_load(g); mods_load(g);
    const char *b = mc_build_of(g); char v[400];
    row_add(RW_HEAD, 0, L("Cheats", "Cheats"), "", U_DIM, "");
    if (!b[0]) { row_add(RW_INFO, 0, L("Sem build ID", "No build ID"), L("refaça o jogo para usar cheats", "build the game again to use cheats"), U_DIM, ""); }
    else {
        int on = cheats_master();
        row_add(RW_SWITCH, AC_CH_MASTER, L("Cheats neste jogo", "Cheats in this game"), on ? L("Sim", "On") : L("Não", "Off"), on ? U_OK : U_DIM,
                L("Desligado, o jogo abre sem nenhum cheat. Vale no próximo início.", "Off, the game starts without any cheat. From the next start."));
        int nreal = 0; char sec[80] = "";
        for (int i = 0; i < nchent && narow < 70; i++) {
            chent_t *c = &chent[i];
            if (c->master) continue;
            if (strcmp(sec, c->section)) { snprintf(sec, sizeof sec, "%s", c->section); if (sec[0]) row_add(RW_HEAD, 0, sec, "", U_DIM, ""); }
            if (c->label) { if (strncmp(c->name, "--", 2)) row_add(RW_INFO, 0, c->name, "", U_DIM, ""); continue; }
            arow_t *r = row_add(RW_SWITCH, AC_CH_TOGGLE, c->name, c->on ? L("Sim", "On") : L("Não", "Off"), c->on && on ? U_OK : U_DIM,
                                on ? L("Liga ou desliga este cheat (vale no próximo início).", "Turns this cheat on or off (from the next start).") : L("Ligue \"Cheats neste jogo\" para que ele rode.", "Turn \"Cheats in this game\" on for it to run."));
            r->arg = i; nreal++;
        }
        if (!nreal) row_add(RW_INFO, 0, L("Nenhum cheat ainda", "No cheats yet"), "", U_DIM, "");
        snprintf(v, sizeof v, "%s.txt", b);
        row_add(RW_ACT, AC_CH_IMPORT, L("Importar arquivo de cheats…", "Import a cheat file…"), v, U_DIM,
                L("Um .txt do Atmosphère, com o nome do build deste jogo. Fica em cheats/ na pasta do jogo.", "An Atmosphère .txt named after this game's build. It goes into cheats/ in the game's folder."));
        for (int i = 0; i < nch_files; i++) { arow_t *r = row_add(RW_ACT, AC_CH_DELFILE, ch_files[i], L("Remover", "Remove"), U_BAD, L("Tira este arquivo e os cheats dele.", "Takes this file and its cheats out.")); r->arg = i; }
    }
    row_add(RW_HEAD, 0, L("Mods", "Mods"), "", U_DIM, "");
    {   // where to put them: <builds>/Peanuts Mods/<game name [titleID]> (nxb.c game_mods_link; mods/ in the game's folder is a link to it)
        char md[1300], rp[PATH_MAX]; snprintf(md, sizeof md, "%s/mods", g->dir);
        const char *w = realpath(md, rp) ? rp : md; const char *r = strstr(w, "/" MODS_ROOT "/"); if (r) w = r + 1;
        row_add(RW_INFO, 0, L("Pasta dos mods", "Mods folder"), w, U_DIM, "");
    }
    if (!nmods) row_add(RW_INFO, 0, L("Nenhum mod ainda: coloque as pastas dos mods na pasta acima", "No mods yet: put the mods' folders in the folder above"), "", U_DIM, "");
    int place = 0;
    for (int i = 0; i < nmods && narow < 76; i++) {
        mod_t *m = &mods[i];
        const char *st = !m->romfs[0] && !m->code ? L("sem romfs", "no romfs") : m->on ? L("Sim", "On") : L("Não", "Off");
        char lab[260]; if (m->on) snprintf(lab, sizeof lab, "%d. %s", ++place, m->name); else snprintf(lab, sizeof lab, "%s", m->name);
        arow_t *r = row_add(RW_SWITCH, AC_MOD_TOGGLE, lab, st, m->on && (m->romfs[0] || m->code) ? U_OK : U_DIM,
                            m->code ? L("Este mod tem código (exefs): ligado, o jogo é montado com ele em \"Montar com o código dos mods\". X sobe na ordem.", "This mod has code (exefs): when it is on, the game is built with it by \"Build with the mods' code\". X moves it up.")
                                    : L("A liga ou desliga; X sobe na ordem (o primeiro vence quando dois trocam o mesmo arquivo).", "A turns it on or off; X moves it up (the first wins when two replace the same file)."));
        r->arg = i;
    }
    {   // the mods' code and their own shaders
        int np = 0; for (int i = 0; i < nmods; i++) if (mods[i].on && mods[i].port[0]) np++;
        if (np) row_add(RW_ACT, AC_MOD_PORT, L("Converter mods para esta versão do jogo", "Convert mods for this version of the game"), L("Precisa converter", "To do"), U_WARN,
                        L("Um mod ligado foi feito para outra versão, e o Peanuts tem a conversão dele (como o CTGP Deluxe no Mario Kart 8): o código dele sai e os arquivos vão para os lugares desta versão. O Peanuts já traz o Java que ela usa.",
                          "A mod that is on was made for another version, and Peanuts has its conversion (as CTGP Deluxe on Mario Kart 8): its code goes and its files go to this version's places. Peanuts carries the Java it uses."));
        int ps = mod_pack_state(g), sh = 0, shf = 0;
        for (int i = 0; i < nmods; i++) if (mods[i].on) { if (mods[i].shd == 1) sh++; if (mods[i].shd == 4) shf++; }
        if (ps) row_add(RW_ACT, AC_MOD_BUILD, L("Montar com o código dos mods", "Build with the mods' code"), ps == 1 ? L("Pronto", "Ready") : L("Precisa montar", "To do"), ps == 1 ? U_OK : U_WARN,
                        L("Refaz o código do jogo com o exefs dos mods ligados, numa cópia à parte (a normal fica). Leva de segundos a poucos minutos. Desligar os mods de código volta ao jogo normal.",
                          "Rewrites the game's code with the exefs of the mods that are on, in a copy of its own (the normal one stays). Seconds to a few minutes. Turning the code mods off goes back to the normal game."));
        if (sh || shf) row_add(RW_ACT, AC_MOD_SHADERS, L("Preparar os shaders dos mods", "Prepare the mods' shaders"), sh ? L("Precisa preparar", "To do") : L("Falhou", "Failed"), sh ? U_WARN : U_BAD,
                        L("Traduz os shaders novos que os arquivos dos mods trazem (modelos próprios), uma vez por mod. Sem isso, esses modelos não aparecem.",
                          "Translates the new shaders the mods' files bring (models of their own), once per mod. Without it those models are not drawn."));
    }
    row_add(RW_ACT, AC_MOD_IMPORT, L("Importar mod (pasta)…", "Import a mod (folder)…"), "", U_DIM,
            L("A pasta do mod com romfs/ dentro (ou atmosphere/contents/<title ID>/romfs). Ela é copiada para a pasta dos mods (Peanuts Mods). Também dá para copiar direto para lá.", "The mod's folder with romfs/ inside (or atmosphere/contents/<title ID>/romfs). It is copied into the mods folder (Peanuts Mods); copying it there yourself works too."));
    int off = 0; for (int i = 0; i < nmods; i++) if (!mods[i].on) off++;
    if (off) row_add(RW_ACT, AC_MOD_PURGE, L("Apagar os mods desligados", "Delete the mods that are off"), "", U_BAD, L("Apaga do disco as pastas dos mods que estão desligados.", "Deletes the folders of the mods that are off."));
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
static void row_opt(const char *key) {
    for (int i = 0; i < gs_nall; i++) if (!strcmp(gs_all[i]->key, key)) {
        if (!gs_shown(gs_all[i])) return;
        const opt_t *o = gs_all[i]; int ci = opt_index(o); char lb[200] = "", v[600];
        if (ci < 0) snprintf(lb, sizeof lb, "%s", opt_value(o) ? opt_value(o) : ""); else opt_choice(o, ci, lb, sizeof lb, v, sizeof v);
        arow_t *r = row_add(RW_OPT, AC_NONE, ui_lang ? o->en : o->pt, lb, ci > 0 ? U_ACC : U_DIM, ui_lang ? o->help_en : o->help_pt); r->o = o;
        return;
    }
}
static const char *preset_label(int p) { static const char *pt[4] = {"Equilíbrio", "Desempenho", "Bateria", "Personalizado"}, *en[4] = {"Balanced", "Performance", "Battery", "Custom"}; return ui_lang ? en[p & 3] : pt[p & 3]; }
// the update / rebuild entry, as the game's state asks
static const char *more_update_label(const game_t *g, SDL_Color *c) {
    int sb = stale_bits(g->dir); *c = U_TEXT;
    if (sb & (ST_CODE | ST_SHADERS)) { *c = U_WARN; return L("Atualizar o jogo (perfil novo)", "Update the game (new profile)"); }
    if (sb & ST_HOST) { if (sb & ST_HOST_MUST) *c = U_WARN; return L("Atualizar o host do jogo", "Update the game's host"); }
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    if (g->dir[0] && !is_file(own)) { *c = U_WARN; return L("Fazer o host do jogo", "Build the game's host"); }
    return L("Construir de novo", "Build again");
}
static void area_rows(int a) {
    narow = 0;
    game_t *g = gp_det < 0 ? gpage() : NULL;
    char v[600];
    if (a == AR_BUILD && gp_det >= 0) {   // a game that is not built yet
        det_t *d = &det[gp_det];
        int ok = det_ok(d) || d->force;
        row_add(RW_HEAD, 0, L("Os arquivos do jogo", "The game's files"), "", U_DIM, "");
        snprintf(v, sizeof v, "%s", base_name(d->path)); row_add(RW_INFO, 0, L("Base", "Base"), v, U_TEXT, L("O jogo, do jeito que veio do seu console.", "The game, as it came from your console."));
        if (d->upd_ver >= 0) { snprintf(v, sizeof v, "v%d", d->upd_ver); row_add(RW_SWITCH, AC_USEUPD, L("Instalar com o update", "Install with the update"), d->use_upd ? L("Sim", "On") : L("Não", "Off"), d->use_upd ? U_OK : U_DIM, L("O update mais novo encontrado ao lado do jogo.", "The newest update found beside the game.")); }
        else row_add(RW_INFO, 0, L("Update", "Update"), L("Nenhum encontrado", "None found"), U_DIM, "");
        snprintf(v, sizeof v, "%d", d->ndlc); row_add(RW_INFO, 0, "DLC", v, U_TEXT, L("As DLCs com o mesmo title ID entram junto.", "The DLC with the same title ID go in too."));
        row_add(RW_HEAD, 0, L("Onde e como", "Where and how"), "", U_DIM, "");
        { long long need = 0; struct stat st; if (!stat(d->path, &st)) need += st.st_size; for (int k = 0; k < d->nadd; k++) if (!stat(d->add[k], &st)) need += st.st_size;
          struct statvfs fs; long long fr = !statvfs(builds_dir, &fs) ? (long long)fs.f_bavail * fs.f_frsize : 0;
          char a1[40], a2[40]; size_text(need, a1, sizeof a1); size_text(fr, a2, sizeof a2); snprintf(v, sizeof v, L("cerca de %s  ·  %s livres", "about %s  ·  %s free"), a1, a2);
          row_add(RW_INFO, 0, L("Espaço", "Space"), v, fr > need * 2 ? U_TEXT : U_BAD, L("O que o jogo ocupa pronto, contra o que resta no destino.", "What the built game takes, against what is left at the destination.")); }
        row_add(RW_INFO, 0, L("Destino", "Destination"), builds_dir, U_DIM, "");
        row_add(RW_INFO, 0, L("Tempo", "Time"), L("de 5 a 40 minutos, conforme o jogo", "5 to 40 minutes, by game"), U_DIM, L("Os shaders levam a maior parte. O console pode ficar de lado.", "The shaders take most of it. The console can be put down."));
        if (!d->prof) { row_add(RW_HEAD, 0, L("Ainda sem suporte", "Not supported yet"), "", U_BAD, ""); row_add(RW_INFO, 0, L("Este jogo não tem perfil", "This game has no profile"), L("Ainda não dá para construir", "It cannot be built yet"), U_BAD, L("Um perfil diz ao Peanuts como transformar o jogo. Os jogos com perfil chegam a cada versão.", "A profile tells Peanuts how to turn the game. Games with profiles come with each version.")); return; }
        if (!det_ok(d)) row_add(RW_SWITCH, AC_FORCE, L("Construir mesmo assim", "Build anyway"), d->force ? L("Sim", "On") : L("Não", "Off"), d->force ? U_WARN : U_DIM, L("Esta versão do jogo não foi testada: pode não abrir.", "This version of the game was not tested: it may not start."));
        row_add(RW_ACT, AC_BUILD, ok ? (bld.active || qactive ? L("Adicionar à fila", "Add to queue") : L("Construir", "Build")) : L("Construir (versão não testada)", "Build (untested version)"), "", U_BANANA, "");
        return;
    }
    if (!g) return;
    switch (a) {
        case AR_GRAPHICS: {
            int p = preset_now(); arow_t *r = row_add(RW_OPT, AC_PRESET, L("Perfil de uso", "Profile"), preset_label(p), p < 3 ? U_ACC : U_WARN,
                L("Equilíbrio: o que o perfil do jogo escolheu. Desempenho: menos travadas. Bateria: 30 fps.", "Balanced: what the game's profile chose. Performance: fewer hitches. Battery: 30 fps.")); (void)r;
            row_add(RW_HEAD, 0, L("Velocidade", "Speed"), "", U_DIM, "");
            row_opt("DM_FPS_TARGET"); row_opt("hud");
            row_add(RW_HEAD, 0, L("Imagem", "Picture"), "", U_DIM, "");
            row_opt("DM_OPMODE"); row_opt("@up"); row_opt("DM_VK_FSR_SHARP"); row_opt("DM_RES_SCALE"); row_opt("DM_VK_STRETCH"); row_opt("DM_VK_PICTURE_SIZE"); row_opt("DM_VK_PICTURE_ASPECT");
            row_add(RW_HEAD, 0, L("Driver", "Driver"), "", U_DIM, ""); row_opt("VKDRIVER");
            break;
        }
        case AR_OPTIONS: {
            int n0 = narow;
            for (int i = 0; i < gs_nall; i++) if (gs_is_dyn(gs_all[i]) && strcmp(gs_all[i]->key, "DM_FPS_TARGET") && strcmp(gs_all[i]->key, "DM_VK_PICTURE_ASPECT")) row_opt(gs_all[i]->key);
            if (narow == n0) row_add(RW_INFO, 0, L("Este jogo não tem opções próprias", "This game has no options of its own"), "", U_DIM, "");
            row_add(RW_HEAD, 0, L("Idioma e som", "Language and sound"), "", U_DIM, "");
            row_opt("DM_LANG"); row_opt("volume");
            break;
        }
        case AR_CONTROLS: row_opt("DM_RUMBLE"); row_opt("DM_RUMBLE_GAIN"); row_opt("DM_PAD_MAP"); row_opt("DM_BUTTON_ICONS"); row_opt("DM_BUTTON_ICONS_COLOR"); row_opt("DM_XBOX_LABELS"); row_opt("DM_MOTION"); row_opt("DM_MOTION_INVERT"); break;
        case AR_SAVES: {
            static uint32_t last; if (sdl.GetTicks() - last > 1500) { last = sdl.GetTicks(); saves_scan(g); }
            row_add(RW_ACT, AC_COPYNOW, L("Fazer cópia agora", "Back up now"), "", U_TEXT, L("Guarda o save como está agora.", "Keeps the save as it is now."));
            row_add(RW_SWITCH, AC_AUTOSAVE, L("Cópias automáticas", "Automatic copies"), auto_saves ? L("Sim", "On") : L("Não", "Off"), auto_saves ? U_OK : U_DIM, L("Ao fechar o jogo. As 5 últimas ficam.", "When the game closes. The last 5 stay."));
            row_add(RW_HEAD, 0, L("Trazer uma cópia de volta", "Bring a copy back"), "", U_DIM, "");
            if (!nbk) row_add(RW_INFO, 0, L("Nenhuma cópia ainda", "No copies yet"), "", U_DIM, "");
            for (int i = 0; i < nbk && narow < 76; i++) {
                int yy, mo, dd, hh, mi, ss; char d[120];
                if (sscanf(bk_name[i], "%d-%d-%d_%d-%d-%d", &yy, &mo, &dd, &hh, &mi, &ss) == 6) snprintf(d, sizeof d, "%02d/%02d/%04d  ·  %02d:%02d", dd, mo, yy, hh, mi); else snprintf(d, sizeof d, "%s", bk_name[i]);
                arow_t *r = row_add(RW_ACT, AC_RESTORE, d, strstr(bk_name[i], "_auto.") ? L("Automática", "Automatic") : L("Manual", "Manual"), U_DIM, L("A traz esta cópia de volta. O save de agora fica ao lado.", "A brings this copy back. The save of now stays beside it.")); r->arg = i;
            }
            break;
        }
        case AR_BUILD: {
            char why[200]; status_reason(g, why, sizeof why); SDL_Color c; char st[80]; status_of(g, st, sizeof st, &c);
            row_add(RW_INFO, 0, L("Estado", "State"), st, c, why);
            version_text(version_of(g->name), v, sizeof v); row_add(RW_INFO, 0, L("Versão", "Version"), v, U_TEXT, "");
            SDL_Color uc; const char *ul = more_update_label(g, &uc);
            row_add(RW_ACT, AC_REBUILD, ul, "", uc, L("Só o que mudou é refeito; os saves ficam.", "Only what changed is redone; the saves stay."));
            break;
        }
        case AR_FILES: {
            char sz[40]; size_text(game_bytes(g->dir), sz, sizeof sz);
            row_add(RW_INFO, 0, L("Pasta", "Folder"), g->dir, U_DIM, L("Ela roda sozinha: copie para outro console e use o run.sh.", "It runs on its own: copy it to another console and use run.sh."));
            row_add(RW_INFO, 0, L("Tamanho", "Size"), sz, U_TEXT, "");
            row_add(RW_ACT, AC_STEAM, steam_has(g) ? L("Atualizar o atalho na Steam", "Update the Steam shortcut") : L("Adicionar à Steam", "Add to Steam"), steam_has(g) ? L("Na Steam", "In Steam") : "", U_OK, L("Um atalho para o run.sh do jogo. Reinicie a Steam para ver.", "A shortcut to the game's run.sh. Restart Steam to see it."));
            row_add(RW_ACT, AC_COPY, L("Copiar para…", "Copy to…"), "", U_TEXT, L("Uma cópia da pasta inteira, com o save.", "A copy of the whole folder, with the save."));
            row_add(RW_ACT, AC_MOVE, L("Mover para…", "Move to…"), "", U_TEXT, L("Para o cartão SD ou outra pasta.", "To the SD card or another folder."));
            row_add(RW_ACT, AC_REMOVE, L("Remover jogo", "Remove game"), "", U_BAD, L("Apaga a pasta e o save dela. Os seus arquivos .nsp ficam.", "Deletes the folder and its save. Your .nsp files stay."));
            break;
        }
        case AR_HELP: {
            const playt_t *pt = play_time(g->dir); char du[60], wh[60]; fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh);
            row_add(RW_INFO, 0, L("Jogado", "Played"), du, U_TEXT, ""); row_add(RW_INFO, 0, L("Última vez", "Last played"), wh, U_TEXT, "");
            snprintf(v, sizeof v, "%d", pt->runs); row_add(RW_INFO, 0, L("Partidas", "Sessions"), v, U_TEXT, "");
            snprintf(v, sizeof v, "%s/logs/last-run.log", g->dir); row_add(RW_INFO, 0, L("Log da última partida", "Newest log"), v, U_DIM, L("Anexe este arquivo ao relatar um problema.", "Attach this file to a bug report."));
            row_add(RW_INFO, 0, "Title ID", g->tid, U_DIM, "");
            break;
        }
        case AR_MODS: mc_rows(g); break;
        case AR_ADVANCED: {
            static const char *k[] = {"DM_VK_PSO_ASYNC", "DM_VK_INSTANCE", "DM_VK_CLASSIC_RP", "DM_VK_VEGETATION", "DM_VK_TEX_SOFT", "DM_VK_TEX_SOFT_LEVELS", "DM_VK_IMG_LIMIT_MB",
                                      "DM_VK_IMG_PSI", "DM_MEM_FILEBACK", "DM_NVN_GPU_TS", "DM_VK_MESH_PREPASS_SKIP", "DISABLE_GAMESCOPE_WSI", NULL};
            for (int i = 0; k[i]; i++) row_opt(k[i]);
            break;
        }
    }
}
// what an area's tile says is set
static void area_line(int a, char *o, size_t n) {
    game_t *g = gpage(); o[0] = 0; if (!g) return;
    switch (a) {
        case AR_GRAPHICS: { char fp[80]; game_fps(g, fp, sizeof fp); snprintf(o, n, "%s  ·  %s", preset_label(preset_now()), fp); break; }
        case AR_OPTIONS: { int k = 0; for (int i = 0; i < gs_nall; i++) if (gs_is_dyn(gs_all[i]) && strcmp(gs_all[i]->key, "DM_FPS_TARGET") && strcmp(gs_all[i]->key, "DM_VK_PICTURE_ASPECT")) k++;
                           snprintf(o, n, k ? L("%d opções do jogo  ·  idioma", "%d game options  ·  language") : L("Idioma e som", "Language and sound"), k); break; }
        case AR_CONTROLS: { const char *r = kv_get(g_env, n_env, "DM_RUMBLE"); snprintf(o, n, "%s: %s", L("Vibração", "Rumble"), !r ? L("Padrão", "Default") : !strcmp(r, "0") ? L("Não", "Off") : L("Sim", "On")); break; }
        case AR_MODS: { cheats_load(g); mods_load(g); int c = 0, m = 0; for (int i = 0; i < nchent; i++) if (chent[i].on && !chent[i].master && !chent[i].label) c++; for (int i = 0; i < nmods; i++) if (mods[i].on) m++;
                        if (!nchent && !nmods) snprintf(o, n, "%s", L("Nenhum ainda", "None yet"));
                        else snprintf(o, n, L("%d cheat(s)%s  ·  %d mod(s) ligado(s)", "%d cheat(s)%s  ·  %d mod(s) on"), c, cheats_master() ? "" : L(" (desligados)", " (off)"), m); break; }
        case AR_SAVES: if (nbk) snprintf(o, n, L("%d cópia(s)  ·  automáticas %s", "%d copies  ·  automatic %s"), nbk, auto_saves ? L("ligadas", "on") : L("desligadas", "off"));
                       else snprintf(o, n, L("Nenhuma cópia  ·  automáticas %s", "No copies  ·  automatic %s"), auto_saves ? L("ligadas", "on") : L("desligadas", "off")); break;
        case AR_BUILD: { SDL_Color c; char st[80]; status_of(g, st, sizeof st, &c); snprintf(o, n, "%s", st); break; }
        case AR_FILES: { char sz[40]; size_text(game_bytes(g->dir), sz, sizeof sz); snprintf(o, n, "%s%s", sz, steam_has(g) ? L("  ·  na Steam", "  ·  in Steam") : ""); break; }
        case AR_HELP: { char du[60]; fmt_dur(play_time(g->dir)->total, du, sizeof du); snprintf(o, n, "%s %s", du, L("jogadas", "played")); break; }
        default: snprintf(o, n, "%s", L("Tudo no automático", "Everything on Auto")); break;
    }
}
static int area_warn(int a) { game_t *g = gpage(); return g && a == AR_BUILD && g->dir[0] && (stale_bits(g->dir) & (ST_CODE | ST_SHADERS | ST_HOST_MUST)); }
static void game_open(int gi, int area) {
    cur_game = gi; gp_det = -1; gp_area = area; gp_tile = area >= 0 ? area : 0; gp_row = 0; gp_play = 0;
    gs_load(&games[gi]); saves_scan(&games[gi]); go(SCR_GAME);
}
static void det_open(int di) { gp_det = di; cur_game = -1; gp_area = AR_BUILD; gp_row = 0; gp_play = 0; go(SCR_GAME); }
static void a_scr_game(void) {
    game_t *g = gp_det < 0 ? gpage() : NULL;
    det_t *d = gp_det >= 0 && gp_det < ndet ? &det[gp_det] : NULL;
    if (!g && !d) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    // the game, at the left
    int lw = 560, lx = 40, ly = 40, lh = DH - 40 - 104;
    rrect(lx, ly, lw, lh, 30, U_CARD);
    const char *tid = g ? g->tid : d->tid; char t[256]; pretty_name(g ? g->name : d->name, t, sizeof t);
    int cs = 360, cx = lx + (lw - cs) / 2, cy = ly + 40;
    draw_cover(tid, g ? g->dir : "", t, cx, cy, cs, cs, d && !d->prof ? 120 : 255); cover_round(cx, cy, cs, cs, 30, U_CARD);
    wrap_text(lx + 40, cy + cs + 30, F_BIG, t, U_TEXT, lw - 80, 2, 48);
    char v[200]; version_text(version_of(g ? g->name : d->name), v, sizeof v);
    int ty = cy + cs + 30 + (text_w(F_BIG, t) > lw - 80 ? 96 : 52);
    text(lx + 40, ty, F_SMALL, v, U_DIM, lw - 80);
    if (g) {
        const playt_t *pt = play_time(g->dir); char du[60], wh[60], ln[200]; fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh);
        snprintf(ln, sizeof ln, pt->runs ? L("%s jogadas  ·  %s", "%s played  ·  %s") : "%s%s", pt->runs ? du : L("Nunca jogado", "Never played"), pt->runs ? wh : "");
        { const char *cl = ""; (void)cl; }
        // the clock
        circle(lx + 52, ty + 58, 11, U_DIM); circle(lx + 52, ty + 58, 8, U_CARD); fill(lx + 51, ty + 51, 2, 8, U_DIM); fill(lx + 51, ty + 57, 6, 2, U_DIM);
        text(lx + 74, ty + 44, F_SMALL, ln, U_DIM, lw - 120);
    } else {
        SDL_Color c; char st[80]; hent_t e = {d->prof ? HK_NEED : HK_NOSUP, -1, gp_det}; if (det_queued(d)) e.kind = HK_BUILDING; ent_state(&e, st, sizeof st, &c);
        status_pill(lx + 40, ty + 40, st, c);
    }
    {   // the one yellow button: Play, or Build
        int bw = lw - 80, bx = lx + 40, by = ly + lh - 40 - 92, on = gp_play;
        int can = g ? g->playable : (d->prof && !det_queued(d));
        const char *bl = g ? L("Jogar", "Play") : det_queued(d) ? L("Na fila de build", "In the build queue") : !d->prof ? L("Ainda sem suporte", "Not supported yet") : (bld.active || qactive) ? L("Adicionar à fila", "Add to queue") : L("Construir", "Build");
        rrect(bx, by, bw, 92, 46, can ? U_BANANA : U_CARD2);
        if (on) rframe(bx - 6, by - 6, bw + 12, 104, 52, 3, U_TEXT);
        int tw = text_w(F_ROW, bl) + 50, ix = bx + (bw - tw) / 2;
        if (g) { sdl.SetRenderDrawColor(ren, U_ONBAN.r, U_ONBAN.g, U_ONBAN.b, 255); for (int k = 0; k < 24; k++) sdl.RenderDrawLine(ren, ix + k, by + 46 - 20 + k * 20 / 24, ix + k, by + 46 + 20 - k * 20 / 24); }
        else ico_hammer(ix + 12, by + 46, 26, can ? U_ONBAN : U_DIM);
        text(ix + 50, by + 27, F_ROW, bl, can ? U_ONBAN : U_DIM, 0);
        glyph(bx + bw - 54, by + 46, "Y");
    }
    // the areas, at the right
    int rx = lx + lw + 40, rw = DW - rx - 60, ry = 40;
    if (gp_area < 0) {
        text(rx, ry + 6, F_BIG, L("Ajustes deste jogo", "This game's settings"), U_TEXT, 0);
        int cols = 3, gap = 24, tw = (rw - (cols - 1) * gap) / cols, th = 196;
        for (int a = 0; a < AR_N; a++) {
            int x = rx + (a % cols) * (tw + gap), y = ry + 90 + (a / cols) * (th + gap), on = !gp_play && gp_tile == a;
            rrect(x, y, tw, th, 26, on ? U_SEL : U_CARD);
            circle(x + 58, y + 62, 34, on ? U_BANANA : U_CARD2);
            area_icon(a, x + 58, y + 62, on ? U_ONBAN : U_TEXT);
            if (area_warn(a)) circle(x + tw - 34, y + 34, 9, U_BANANA);
            int ty = y + 106, sy = ty + (font_px(F_ROW) * 13 / 10);   // the name, then its line under it, measured from the text size
            if (sy + (font_px(F_TINY) * 13 / 10) > y + th - 8) { sy = y + th - 8 - (font_px(F_TINY) * 13 / 10); ty = sy - (font_px(F_ROW) * 13 / 10); }
            textt(x + 28, ty, F_ROW, area_name(a), U_TEXT, tw - 56);
            char ln[200]; area_line(a, ln, sizeof ln); textt(x + 28, sy, F_TINY, ln, U_DIM, tw - 56);
        }
        if (!gp_play) { rrect(rx, DH - 104 - 90, rw, 70, 20, U_BG2); text(rx + 26, DH - 104 - 70, F_SMALL, area_about(gp_tile), U_DIM, rw - 52); }
        if (gp_play) { const char *h[] = {"A", g ? L("Jogar", "Play") : L("Construir", "Build"), "›", L("Ajustes", "Settings"), "B", L("Início", "Home"), ""}; hints(h); }
        else { const char *h[] = {"A", L("Abrir", "Open"), "Y", g ? L("Jogar", "Play") : L("Construir", "Build"), "B", L("Início", "Home"), ""}; hints(h); }
        return;
    }
    // an area open: its name (L1 / R1 to the next), what it is about, its rows
    {
        int x = rx; glyph(x, ry + 30, "LB"); x += 60;
        circle(x + 26, ry + 30, 26, U_BANANA); area_icon(gp_area, x + 26, ry + 30, U_ONBAN);
        text(x + 68, ry + 4, F_BIG, area_name(gp_area), U_TEXT, 0);
        glyph(x + 68 + text_w(F_BIG, area_name(gp_area)) + 24, ry + 30, "RB");
        text(rx, ry + 72, F_SMALL, area_about(gp_area), U_DIM, rw);
    }
    area_rows(gp_area);
    if (gp_row >= narow) gp_row = narow - 1;
    if (gp_row < 0) gp_row = 0;
    int y0 = ry + 130, rh = 84, vis = (DH - 104 - 110 - y0) / rh, top = gp_row - vis + 2; if (top < 0) top = 0;
    for (int i = top, k = 0; i < narow && k < vis; i++, k++) {
        arow_t *r = &arow[i]; int y = y0 + k * rh, on = !gp_play && i == gp_row;
        if (r->type == RW_HEAD) { text(rx + 8, y + 34, F_SMALL, r->lab, r->vc.r == U_BAD.r && r->vc.g == U_BAD.g ? U_BAD : U_ACC, rw); continue; }
        if (r->act == AC_BUILD) { rrect(rx, y + 4, rw, rh - 12, 36, U_BANANA); if (on) rframe(rx - 5, y - 1, rw + 10, rh - 2, 40, 3, U_TEXT);
                                  ico_hammer(rx + rw / 2 - text_w(F_ROW, r->lab) / 2 - 28, y + 4 + (rh - 12) / 2, 24, U_ONBAN); text_center(rx + rw / 2 + 12, y + 20, F_ROW, r->lab, U_ONBAN); continue; }
        rrect(rx, y, rw, rh - 10, 18, on ? U_SEL : U_CARD);
        text(rx + 28, y + 18, F_ROW, r->lab, r->act == AC_REMOVE ? U_BAD : U_TEXT, rw / 2);
        int vw = text_w(F_SMALL, r->val); if (vw > rw / 2 - 60) vw = rw / 2 - 60;
        if (r->type == RW_SWITCH) {
            int on2 = !strcmp(r->val, L("Sim", "On"));
            int sx = rx + rw - 30 - 76; rrect(sx, y + 18, 76, 38, 19, on2 ? U_ACC : U_CARD2); circle(on2 ? sx + 57 : sx + 19, y + 37, 14, on2 ? U_BG : U_DIM);
        } else if (r->type == RW_OPT) {
            if (on) { text_right(rx + rw - 28, y + 22, F_SMALL, "›", U_TEXT); text(rx + rw - 64 - vw - 22, y + 22, F_SMALL, "‹", U_TEXT, 0); }
            text_right(rx + rw - 56, y + 24, F_SMALL, r->val, on ? U_TEXT : r->vc);
        } else if (r->type == RW_ACT) {
            if (r->val[0]) text_right(rx + rw - 64, y + 24, F_SMALL, r->val, U_DIM);
            text_right(rx + rw - 28, y + 22, F_SMALL, "›", U_DIM);
        } else text_right(rx + rw - 28, y + 24, F_SMALL, r->val, r->vc);
    }
    if (narow && gp_row < narow && arow[gp_row].help[0] && !gp_play) { rrect(rx, DH - 104 - 90, rw, 70, 20, U_BG2); text(rx + 26, DH - 104 - 70, F_SMALL, arow[gp_row].help, U_DIM, rw - 52); }
    arow_t *r = narow ? &arow[gp_row] : NULL;
    if (r && r->type == RW_OPT) { const char *h[] = {"‹ ›", L("Mudar", "Change"), "Y", g ? L("Jogar", "Play") : L("Construir", "Build"), "LB RB", L("Outra área", "Other area"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Escolher", "Select"), "Y", g ? L("Jogar", "Play") : L("Construir", "Build"), "LB RB", L("Outra área", "Other area"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void det_build(void) {
    det_t *d = gp_det >= 0 ? &det[gp_det] : NULL; if (!d) return;
    if (!d->prof) { say_err(L("Este jogo ainda não tem perfil", "This game has no profile yet")); return; }
    if (det_queued(d)) { go(SCR_INSTALL); return; }
    if (!det_ok(d) && !d->force) { say_warn(L("Versão não testada: ligue \"Construir mesmo assim\"", "Untested version: turn \"Build anyway\" on")); return; }
    int busy = bld.active || qactive;
    if (!busy) for (int i = 0; i < ndet; i++) det[i].sel = 0;
    if (queue_add(gp_det)) { say_ok(busy ? L("Entrou na fila de build", "Joined the build queue") : L("Build começou", "Build started")); cache_clear(); }
}
static void game_play_or_build(void) {
    game_t *g = gp_det < 0 ? gpage() : NULL;
    if (g) { cache_clear(); play_game(g); }
    else det_build();
}
static void row_do(arow_t *r, int dir) {
    game_t *g = gpage();
    if (!dir && r->type != RW_OPT && mc_do(r)) { cache_clear(); return; }
    if (r->type == RW_OPT) {
        if (!dir) dir = 1;
        if (r->act == AC_PRESET) { int p = preset_now(); p = p > 2 ? 0 : (p + dir + 3) % 3; preset_apply(p); say_ok(preset_label(p)); cache_clear(); return; }
        if (r->o) opt_cycle(r->o, dir);
        return;
    }
    if (dir) return;
    switch (r->act) {
        case AC_COPYNOW: save_backup(); break;
        case AC_AUTOSAVE: auto_saves = !auto_saves; save_config(); break;
        case AC_RESTORE: snprintf(restore_pick, sizeof restore_pick, "%s", bk_name[r->arg]); ask(L("Trazer esta cópia de volta? O save de agora fica ao lado (save.before-restore).", "Bring this copy back? The save of now stays beside it (save.before-restore)."), save_restore); break;
        case AC_STEAM: if (g) { char err[300] = ""; int rr = steam_add(g, err, sizeof err); (rr ? say_ok : say_err)(rr ? (rr == 2 ? L("Atalho adicionado: reinicie a Steam para ver", "Shortcut added: restart Steam to see it") : L("Atalho atualizado", "Shortcut updated")) : err); } break;
        case AC_COPY: case AC_MOVE: dest_for = r->act == AC_COPY ? 1 : 2; dest_ui_sel = 0; go(SCR_DEST); break;
        case AC_REMOVE: if (g) { char q[400]; pretty_name(g->name, q, sizeof q); char t2[500]; snprintf(t2, sizeof t2, "%s \"%s\"? %s", L("Remover", "Remove"), q, L("A pasta e o save dele serão apagados.", "Its folder and save will be deleted.")); ask(t2, do_remove); } break;
        case AC_REBUILD: if (g) { int sb = stale_bits(g->dir);
            ask(sb & (ST_CODE | ST_SHADERS) ? L("Atualizar este jogo agora? Ele é refeito com o perfil novo.", "Update this game now? It is rebuilt with the new profile.")
                : sb & ST_HOST ? L("Fazer o host deste jogo de novo? Leva alguns minutos.", "Build this game's host again? It takes a few minutes.")
                : L("Construir este jogo de novo?", "Build this game again?"), do_rebuild); } break;
        case AC_USEUPD: if (gp_det >= 0) { det_t *d = &det[gp_det]; d->use_upd = !d->use_upd; if (det_ok(d)) d->force = 0; } break;
        case AC_FORCE: if (gp_det >= 0) det[gp_det].force = !det[gp_det].force; break;
        case AC_BUILD: det_build(); break;
    }
}
static void a_game_handle(void) {
    game_t *g = gp_det < 0 ? gpage() : NULL;
    if (!g && !(gp_det >= 0 && gp_det < ndet)) { go(SCR_LIB); return; }
    if (press_y()) { game_play_or_build(); return; }
    if (gp_play) {
        if (edge_right() || edge_up() || edge_down()) { gp_play = 0; return; }
        if (press_a()) { game_play_or_build(); return; }
        if (press_b()) { go(SCR_LIB); return; }
        return;
    }
    if (gp_area < 0) {   // the tiles
        int cols = 3;
        if (edge_left()) { if (gp_tile % cols) gp_tile--; else { gp_play = 1; return; } }
        if (edge_right() && gp_tile % cols < cols - 1 && gp_tile < AR_N - 1) gp_tile++;
        if (edge_up() && gp_tile >= cols) gp_tile -= cols;
        if (edge_down() && gp_tile + cols < AR_N) gp_tile += cols;
        if (press_b()) { go(SCR_LIB); return; }
        if (press_a()) { gp_area = gp_tile; gp_row = 0; cache_clear(); }
        return;
    }
    if (g && (press_lb() || press_rb())) { gp_area = (gp_area + (press_rb() ? 1 : AR_N - 1)) % AR_N; gp_tile = gp_area; gp_row = 0; cache_clear(); return; }
    if (press_b()) { if (!g) { go(SCR_LIB); return; } gp_tile = gp_area; gp_area = -1; cache_clear(); return; }
    area_rows(gp_area);
    // the focus skips headings and plain facts
    int ok_row[80]; for (int i = 0; i < narow; i++) ok_row[i] = !(arow[i].type == RW_HEAD || (arow[i].type == RW_INFO && !arow[i].help[0]));
    if (edge_up()) { int i = gp_row - 1; while (i >= 0 && !ok_row[i]) i--; if (i >= 0) gp_row = i; }
    if (edge_down()) { int i = gp_row + 1; while (i < narow && !ok_row[i]) i++; if (i < narow) gp_row = i; }
    if (gp_row < narow && !ok_row[gp_row]) { int i = gp_row; while (i < narow && !ok_row[i]) i++; if (i < narow) gp_row = i; }
    if (edge_left() && (gp_row >= narow || arow[gp_row].type != RW_OPT)) { gp_play = 1; return; }
    if (gp_row >= narow) return;
    arow_t *r = &arow[gp_row];
    if (r->type == RW_OPT) { int dir = edge_right() || press_a() ? 1 : edge_left() ? -1 : 0; if (dir) row_do(r, dir); }
    else if (press_a()) row_do(r, 0);
    if (press_x() && r->type == RW_OPT && r->o) { opt_reset(r->o); cache_clear(); }
    else if (press_x() && r->act == AC_MOD_TOGGLE) { mc_up(r); cache_clear(); }
}



// ---------- Mods & cheats, the Linux interface's page: the rows of mc_rows as cards, the way Settings lays them out
static void scr_mods(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    vgrad(0, 0, DW, 120, U_HEAD, U_BG);
    draw_cover(g->tid, g->dir, g->name, 70, 26, 70, 70, 255);
    char t[256]; pretty_name(g->name, t, sizeof t);
    text(166, 26, F_BIG, L("Mods e cheats", "Mods & Cheats"), U_TEXT, 0); text(166, 72, F_SMALL, t, U_DIM, DW - 300);
    narow = 0; mc_rows(g);
    int ok[80]; for (int i = 0; i < narow; i++) ok[i] = !(arow[i].type == RW_HEAD || (arow[i].type == RW_INFO && !arow[i].help[0]));
    if (mc_sel >= narow) mc_sel = narow - 1;
    while (mc_sel < narow - 1 && mc_sel >= 0 && !ok[mc_sel]) mc_sel++;
    int x = 70, y0 = 150, w = DW - 140, rh = 78, vis = (DH - 200 - y0) / rh, top = mc_sel - vis + 2; if (top < 0) top = 0;
    for (int i = top, k = 0; i < narow && k < vis; i++, k++) {
        arow_t *r = &arow[i]; int y = y0 + k * rh, on = i == mc_sel;
        if (ok[i]) hit_sel(x, y, w, rh - 10, &mc_sel, i, HP_A, 0);
        if (r->type == RW_HEAD) { text(x + 6, y + 30, F_SMALL, r->lab, U_ACC, w); continue; }
        rrect(x, y, w, rh - 10, 16, on ? U_SEL : U_CARD);
        text(x + 30, y + 16, F_ROW, r->lab, r->vc.r == U_BAD.r && r->vc.g == U_BAD.g && r->type == RW_ACT && !strcmp(r->val, L("Remover", "Remove")) ? U_TEXT : U_TEXT, w / 2 + 200);
        if (r->type == RW_SWITCH) {
            int sw = !strcmp(r->val, L("Sim", "On"));
            int sx = x + w - 30 - 76; rrect(sx, y + 15, 76, 38, 19, sw ? U_OK : U_CARD2); circle(sw ? sx + 57 : sx + 19, y + 34, 14, U_TEXT);
            if (strcmp(r->val, L("Sim", "On")) && strcmp(r->val, L("Não", "Off"))) text_right(sx - 20, y + 22, F_SMALL, r->val, U_DIM);
        } else text_right(x + w - 30, y + 22, F_SMALL, r->val, r->type == RW_ACT && r->act == AC_CH_DELFILE ? U_BAD : r->vc);
    }
    if (mc_sel >= 0 && mc_sel < narow && arow[mc_sel].help[0]) { rrect(x, DH - 184, w, 84, 18, U_BG2); text(x + 30, DH - 166, F_SMALL, arow[mc_sel].help, U_DIM, w - 60); }
    job_card();
    if (mc_sel >= 0 && mc_sel < narow && arow[mc_sel].act == AC_MOD_TOGGLE) { const char *h[] = {"A", L("Ligar / desligar", "On / off"), "X", L("Subir na ordem", "Move up"), "B", L("Voltar", "Back"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Escolher", "Select"), "B", L("Voltar", "Back"), ""}; hints(h); }
}
static void mods_handle(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    if (press_b()) { go(SCR_GAME); return; }
    narow = 0; mc_rows(g);
    int ok[80]; for (int i = 0; i < narow; i++) ok[i] = !(arow[i].type == RW_HEAD || (arow[i].type == RW_INFO && !arow[i].help[0]));
    if (edge_up()) { int i = mc_sel - 1; while (i >= 0 && !ok[i]) i--; if (i >= 0) mc_sel = i; }
    if (edge_down()) { int i = mc_sel + 1; while (i < narow && !ok[i]) i++; if (i < narow) mc_sel = i; }
    if (mc_sel < 0 || mc_sel >= narow) return;
    if (press_a()) { mc_do(&arow[mc_sel]); cache_clear(); }
    if (press_x()) { mc_up(&arow[mc_sel]); if (mc_sel > 0 && arow[mc_sel].act == AC_MOD_TOGGLE && arow[mc_sel - 1].act == AC_MOD_TOGGLE) mc_sel--; cache_clear(); }
}
// ---------- the "Peanuts Linux" interface (ui-refresh): its header, library views and game page; the dispatchers pick by Settings › App › Interface
static void tap_tab(int i) { if (scr != i) go(i); }
static void r_header(int section) {
    vgrad(0, 0, DW, 120, U_HEAD, alpha(U_BG, 0));
    text(70, 30, F_BIG, "PEANUTS NATIVE", U_TEXT, 0);
    const char *tabs[3] = {L("Biblioteca", "Library"), L("Instalar", "Install"), L("Configurações", "Settings")};
    int x = 520;
    x += glyph(x - 60, 52, "LB") - 34;
    for (int i = 0; i < 3; i++) {
        int w = text_w(F_ROW, tabs[i]) + 84;
        SDL_Color tc = i == section ? U_TEXT : U_DIM;
        if (i == section) rrect(x, 30, w, 46, 23, U_SEL);
        hit_fn(x, 20, w, 66, tap_tab, i, 0);
        tab_icon(i, x + 38, 53, tc);
        text(x + 60, 36, F_ROW, tabs[i], tc, 0);
        x += w + 14;
    }
    glyph(x + 6, 52, "RB");
    if (bld.active) {
        // the pill: the game and its step (new panel) or "Installing 63%", in the room the tabs leave: the game's name shortens, then it goes
        int room = DW - 70 - (x + 76), pct = prog.pct > 0 ? prog.pct : 0, w = 0;
        char nm[256] = "", s[300]; if (inst_ui) qapp_name(nm, sizeof nm);
        int cut = (int)strlen(nm);
        for (;;) {
            if (nm[0]) snprintf(s, sizeof s, "%s  ·  %s %d%%", nm, seg_label(prog.seg), pct);
            else snprintf(s, sizeof s, "%s %d%%", inst_ui ? seg_label(prog.seg) : L("Instalando", "Installing"), pct);
            w = text_w(F_SMALL, s) + 60;
            if (w <= room) break;   // Select (screen off) is at the foot, with the hints
            if (nm[0] && cut > 10) { cut -= 3; while (cut > 0 && ((unsigned char)nm[cut] & 0xC0) == 0x80) cut--; snprintf(nm + cut, sizeof nm - cut, "…"); continue; }
            if (nm[0]) { nm[0] = 0; continue; }
            if (strchr(s, ' ')) { snprintf(s, sizeof s, "%d%%", pct); w = text_w(F_SMALL, s) + 60; }
            break;
        }
        if (w <= room) {
        rrect(DW - 70 - w, 32, w, 42, 21, (SDL_Color){30, 60, 110, 255});
        circle(DW - 70 - w + 22, 53, 6, U_ACC);
        text(DW - 70 - w + 38, 40, F_SMALL, s, U_TEXT, 0);
        fill(DW - 70 - w + 18, 70, (int)((w - 36) * pct / 100.0), 3, U_ACC);
        }
    }
}
static void add_tile(int x, int y, int w, int h, int selected) {
    rrect(x, y, w, h, w / 14, selected ? U_CARD2 : U_CARD);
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
        hit_sel(x, y, sz, sz, &lib_sel, i, HP_A, HF_TAP2);   // a cover beside: it comes to the middle; the one in the middle: Play
        if (i == ngames) { add_tile(x, y, sz, sz, d == 0); continue; }
        if (d == 0) { rrect(x - 10, y - 10, sz + 20, sz + 20, 26, U_ACC); }
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, d ? 150 : 255);
    }
    if (s < ngames) {
        game_t *g = &games[s];
        char t[256], v[120], st[80]; SDL_Color sc;
        pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v); status_of(g, st, sizeof st, &sc);
        text_center(DW / 2, cy + big / 2 + 40, F_TITLE, t, U_TEXT);
        const playt_t *pt = g->dir[0] ? play_time(g->dir) : NULL;
        char line[300], du[60], wh[60];
        if (pt && pt->runs) { fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(line, sizeof line, "%s  ·  %s %s  ·  %s", v, du, L("jogadas", "played"), wh); }
        else snprintf(line, sizeof line, "%s  ·  %s", v, L("Nunca jogado", "Never played"));
        if (s == lib_recent()) { const char *c = L("CONTINUAR JOGANDO", "CONTINUE PLAYING"); int w = text_w(F_TINY, c) + 28; chip(DW / 2 - w / 2, cy - big / 2 - 58, c, U_ACC, (SDL_Color){12, 16, 24, 255}); }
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
static void lib_grid(void) {
    header(0);
    int cols = 6, sz = 250, gx = 34, gy = 96, x0 = (DW - (cols * sz + (cols - 1) * gx)) / 2, y0 = 150;
    int n = lib_n(), rows_vis = 3, row = lib_sel / cols, top = row - rows_vis + 1; if (top < 0) top = 0;
    for (int i = top * cols; i < n && i < (top + rows_vis) * cols; i++) {
        int c = i % cols, r = i / cols - top, x = x0 + c * (sz + gx), y = y0 + r * (sz + gy);
        int on = i == lib_sel;
        hit_sel(x, y, sz, sz + 70, &lib_sel, i, HP_A, HF_TAP2);
        if (i == ngames) { add_tile(x, y, sz, sz, on); continue; }
        if (on) rrect(x - 8, y - 8, sz + 16, sz + 16, 22, U_ACC);
        draw_cover(games[i].tid, games[i].dir, games[i].name, x, y, sz, sz, 255);
        char t[256]; pretty_name(games[i].name, t, sizeof t);
        text(x, y + sz + 14, F_SMALL, t, on ? U_TEXT : U_DIM, sz);
        char st[80]; SDL_Color sc; status_of(&games[i], st, sizeof st, &sc);
        circle(x + 6, y + sz + 62, 5, sc); text(x + 20, y + sz + 50, F_TINY, st, U_FAINT, sz - 20);
    }
}
static void lib_list(void) {
    header(0);
    int x = 70, y = 150, w = 1040, rh = 112, n = lib_n(), vis = 7, top = lib_sel - vis + 1; if (top < 0) top = 0;
    int rec = lib_recent();
    {   // the order, above the list
        char o[160]; snprintf(o, sizeof o, "%s: %s", L("Ordem", "Order"), order_name(lib_order));
        text(x + 4, y - 40 + 6, F_TINY, o, U_FAINT, 0);
    }
    for (int i = top; i < n && i < top + vis; i++) {
        int ry = y + (i - top) * rh, on = i == lib_sel;
        rrect(x, ry, w, rh - 12, 18, on ? U_SEL : U_CARD);
        hit_sel(x, ry, w, rh - 12, &lib_sel, i, HP_A, HF_TAP2);
        if (i == ngames) {
            circle(x + 56, ry + 50, 30, U_CARD2); fill(x + 42, ry + 47, 28, 6, U_TEXT); fill(x + 53, ry + 36, 6, 28, U_TEXT);
            text(x + 120, ry + 30, F_ROW, L("Instalar jogos", "Install games"), U_TEXT, 0); continue;
        }
        draw_cover(games[i].tid, games[i].dir, games[i].name, x + 10, ry + 10, 80, 80, 255);
        char t[256], v[120], st[80], sub[300], du[60], wh[60]; SDL_Color sc;
        pretty_name(games[i].name, t, sizeof t); version_text(version_of(games[i].name), v, sizeof v); status_of(&games[i], st, sizeof st, &sc);
        const playt_t *pt = games[i].dir[0] ? play_time(games[i].dir) : NULL;
        if (pt && pt->runs) { fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(sub, sizeof sub, "%s  ·  %s  ·  %s", v, du, wh); }
        else snprintf(sub, sizeof sub, "%s  ·  %s", v, L("Nunca jogado", "Never played"));
        int pw = text_w(F_SMALL, st) + 56;
        text(x + 112, ry + 14, F_ROW, t, U_TEXT, w - 112 - pw - 60);
        text(x + 112, ry + 58, F_SMALL, sub, on ? U_TEXT : U_DIM, w - 112 - pw - 60);
        status_pill(x + w - pw - 24, ry + 30, st, sc);
        if (i == rec && !on) fill(x, ry + 20, 5, rh - 52, U_ACC);
    }
    if (n > vis) { int th = vis * rh - 12, bh = th * vis / n, by = y + (th - bh) * top / (n - vis); rrect(x + w + 10, y, 6, th, 3, U_CARD); rrect(x + w + 10, by, 6, bh, 3, U_DIM); }
    // the selected game: cover, state and why, play time, last played, frame rate, size
    int px = x + w + 40, pw = DW - px - 70, py = y - 10, ph = DH - py - 112;
    rrect(px, py, pw, ph, 24, U_CARD);
    hit_pad(px, py, pw, ph, lib_sel < ngames ? HP_X : HP_A);   // the panel: the game's page (or Install games)
    if (lib_sel < ngames) {
        game_t *g = &games[lib_sel];
        int cs = 260;
        draw_cover(g->tid, g->dir, g->name, px + 36, py + 36, cs, cs, 255);
        char t[256], v[120], st[80], why[200]; SDL_Color sc;
        pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v); status_of(g, st, sizeof st, &sc); status_reason(g, why, sizeof why);
        int tx = px + 36 + cs + 28, tw = pw - cs - 100;
        if (lib_sel == rec) chip(tx, py + 40, L("CONTINUAR JOGANDO", "CONTINUE PLAYING"), U_ACC, (SDL_Color){12, 16, 24, 255});
        status_pill(tx, py + (lib_sel == rec ? 90 : 44), st, sc);
        wrap_text(tx, py + (lib_sel == rec ? 146 : 100), F_SMALL, why, U_DIM, tw, 3, 34);
        text(px + 36, py + cs + 60, F_BIG, t, U_TEXT, pw - 72);
        char vl[200]; snprintf(vl, sizeof vl, "%s  ·  %s", v, g->tid);
        text(px + 36, py + cs + 114, F_SMALL, vl, U_DIM, pw - 72);
        const playt_t *pt = g->dir[0] ? play_time(g->dir) : NULL;
        char du[60], wh[60], fp[80], sz[40];
        fmt_dur(pt ? pt->total : 0, du, sizeof du); fmt_when(pt ? pt->last : 0, wh, sizeof wh); game_fps(g, fp, sizeof fp);
        size_text(g->dir[0] ? game_bytes(g->dir) : 0, sz, sizeof sz);
        int ty = py + cs + 170, gw = (pw - 72 - 20) / 2, gh = 120;
        stat_tile(px + 36, ty, gw, gh, L("TEMPO JOGADO", "TIME PLAYED"), du, U_TEXT);
        stat_tile(px + 36 + gw + 20, ty, gw, gh, L("ÚLTIMA VEZ", "LAST PLAYED"), wh, U_TEXT);
        stat_tile(px + 36, ty + gh + 20, gw, gh, L("LIMITE DE FPS", "FRAME RATE CAP"), fp, U_TEXT);
        stat_tile(px + 36 + gw + 20, ty + gh + 20, gw, gh, L("TAMANHO", "SIZE"), sz, U_TEXT);
    } else {
        text(px + 40, py + 60, F_BIG, L("Instalar jogos", "Install games"), U_TEXT, pw - 80);
        text(px + 40, py + 120, F_SMALL, L("Os jogos da sua pasta, com capa,", "The games in your folder, with covers,"), U_DIM, pw - 80);
        text(px + 40, py + 156, F_SMALL, L("updates e DLCs encontrados.", "updates and DLC found."), U_DIM, pw - 80);
    }
}
static void r_scr_lib(void) {
    fill(0, 0, DW, DH, U_BG);
    if (lib_sel >= lib_n()) lib_sel = lib_n() - 1;
    if (lib_sel < 0) lib_sel = 0;
    if (lib_view_r == 0) lib_carousel(); else if (lib_view_r == 1) lib_grid(); else lib_list();
    char vy[80]; snprintf(vy, sizeof vy, "%s", L("Mudar vista", "Change view"));
    if (lib_sel < ngames) { const char *h[] = {"A", L("Jogar", "Play"), "X", L("Página do jogo", "Game page"), "Y", vy, "B", L("Sair", "Quit"), ""}; hints(h); }
    else { const char *h[] = {"A", L("Instalar jogos", "Install games"), "Y", vy, "B", L("Sair", "Quit"), ""}; hints(h); }
}
static void r_lib_handle(void) {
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
        if (lib_sel >= ngames) { go(SCR_INSTALL); return; }
        cache_clear(); play_game(&games[lib_sel]); scan_library();
    }
    if (press_x() && lib_sel < ngames) { cur_game = lib_sel; game_sel = 0; go(SCR_GAME); }
}
static void act_icon(int k, int cx, int cy, SDL_Color c) {
    SDL_Color bg = U_CARD;
    switch (k) {
        case GA_SET: for (int i = 0; i < 3; i++) { fill(cx - 18, cy - 14 + i * 14, 36, 4, c); circle(cx - 10 + ((i * 13) % 24), cy - 12 + i * 14, 6, c); } break;
        case GA_STEAM: circle(cx, cy, 18, c); circle(cx, cy, 12, bg); circle(cx + 5, cy - 4, 6, c); fill(cx - 16, cy + 2, 16, 5, c); break;
        case GA_SAVES: rrect(cx - 17, cy - 17, 34, 34, 5, c); fill(cx - 9, cy - 17, 18, 11, bg); fill(cx - 10, cy + 3, 20, 14, bg); break;
        case GA_COPY: rframe(cx - 16, cy - 16, 24, 26, 5, 3, c); rrect(cx - 6, cy - 6, 24, 26, 5, c); break;
        case GA_MORE: for (int i = -1; i <= 1; i++) circle(cx + i * 14, cy, 5, c); break;
        case GA_MODS: area_icon(1, cx, cy, c); break;
    }
}
static const char *r_more_update_label(const game_t *g, SDL_Color *c) {
    int sb = stale_bits(g->dir); *c = U_TEXT;
    if (sb & (ST_CODE | ST_SHADERS)) { *c = U_WARN; return L("Atualizar o jogo (perfil novo)", "Update the game (new profile)"); }
    if (sb & ST_HOST) { if (sb & ST_HOST_MUST) *c = U_WARN; return L("Atualizar o host do jogo", "Update the game's host"); }
    char own[1200]; snprintf(own, sizeof own, "%s/nxhost", g->dir);
    if (g->dir[0] && !is_file(own)) { *c = U_WARN; return L("Fazer o host do jogo", "Build the game's host"); }
    return L("Recompilar o jogo", "Rebuild the game");
}
static void r_scr_game(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    fill(0, 0, DW, DH, U_BG);
    lib_backdrop(g);
    int cs = 440, cx = 110, cy = 120;
    rrect(cx - 10, cy - 10, cs + 20, cs + 20, 28, (SDL_Color){255, 255, 255, 30});
    draw_cover(g->tid, g->dir, g->name, cx, cy, cs, cs, 255);
    char t[256], v[120], st[80], why[200]; SDL_Color sc;
    pretty_name(g->name, t, sizeof t); version_text(version_of(g->name), v, sizeof v); status_of(g, st, sizeof st, &sc); status_reason(g, why, sizeof why);
    text(cx, cy + cs + 30, F_BIG, t, U_TEXT, cs + 160);
    char line[300]; snprintf(line, sizeof line, "%s  ·  %s", v, g->tid);
    text(cx, cy + cs + 82, F_SMALL, line, U_DIM, cs + 160);
    status_pill(cx, cy + cs + 128, st, sc);
    text(cx, cy + cs + 182, F_SMALL, why, (sc.r == U_WARN.r && sc.g == U_WARN.g) ? U_WARN : U_DIM, cs + 200);
    const playt_t *pt = g->dir[0] ? play_time(g->dir) : NULL;
    // Play
    int ax = 720, ay = 120, aw = DW - ax - 90;
    {
        int on = game_sel == GA_PLAY && !more_open, h = 170;
        hit_sel(ax, ay, aw, h, &game_sel, GA_PLAY, HP_A, 0);
        rrect(ax, ay, aw, h, 28, on ? (SDL_Color){46, 150, 98, 255} : (SDL_Color){28, 70, 52, 240});
        if (on) rframe(ax - 4, ay - 4, aw + 8, h + 8, 32, 3, U_OK);
        int ix = ax + 70, iy = ay + h / 2;   // the play triangle
        sdl.SetRenderDrawColor(ren, U_TEXT.r, U_TEXT.g, U_TEXT.b, 255);
        for (int k = 0; k < 36; k++) sdl.RenderDrawLine(ren, ix + k, iy - 30 + k * 30 / 36, ix + k, iy + 30 - k * 30 / 36);
        text(ax + 140, ay + 34, F_TITLE, L("Jogar", "Play"), U_TEXT, 0);
        char sub[300], du[60], wh[60];
        if (pt && pt->runs) { fmt_dur(pt->total, du, sizeof du); fmt_when(pt->last, wh, sizeof wh); snprintf(sub, sizeof sub, "%s %s  ·  %s %s", L("Última vez:", "Last played:"), wh, du, L("no total", "in all")); }
        else snprintf(sub, sizeof sub, "%s", L("Primeira vez: os shaders podem levar um momento", "First time: the shaders may take a moment"));
        text(ax + 142, ay + 104, F_SMALL, sub, (SDL_Color){210, 236, 220, 255}, aw - 180);
    }
    // Settings, Steam, Saves, Copy, More
    {
        int ry = ay + 200, gap = 18, tw = (aw - (GA_N - 2) * gap) / (GA_N - 1), th = 150;
        const char *lab[GA_N] = {"", L("Ajustes", "Settings"), L("Mods", "Mods"), steam_has(g) ? L("Na Steam", "In Steam") : L("Steam", "Steam"), L("Saves", "Saves"), L("Copiar", "Copy"), L("Mais", "More")};
        int warn_more = g->dir[0] && (stale_bits(g->dir) & (ST_CODE | ST_SHADERS | ST_HOST_MUST));
        for (int k = GA_SET; k < GA_N; k++) {
            int x = ax + (k - 1) * (tw + gap), on = game_sel == k && !more_open;
            hit_sel(x, ry, tw, th, &game_sel, k, HP_A, 0);
            rrect(x, ry, tw, th, 22, on ? U_SEL : alpha(U_CARD, 235));
            act_icon(k, x + tw / 2, ry + 56, on ? U_TEXT : U_DIM);
            text_center(x + tw / 2, ry + 96, F_SMALL, lab[k], on ? U_TEXT : U_DIM);
            if (k == GA_MORE && warn_more) circle(x + tw - 24, ry + 24, 8, U_WARN);
        }
    }
    // the numbers
    {
        int ry = ay + 380, gap = 18, tw = (aw - 3 * gap) / 4, th = 120;
        char du[60], wh[60], fp[80], sz[40];
        fmt_dur(pt ? pt->total : 0, du, sizeof du); fmt_when(pt ? pt->last : 0, wh, sizeof wh); game_fps(g, fp, sizeof fp);
        size_text(g->dir[0] ? game_bytes(g->dir) : 0, sz, sizeof sz);
        stat_tile(ax, ry, tw, th, L("TEMPO JOGADO", "TIME PLAYED"), du, U_TEXT);
        stat_tile(ax + tw + gap, ry, tw, th, L("ÚLTIMA VEZ", "LAST PLAYED"), wh, U_TEXT);
        stat_tile(ax + 2 * (tw + gap), ry, tw, th, L("LIMITE DE FPS", "FRAME RATE CAP"), fp, U_TEXT);
        stat_tile(ax + 3 * (tw + gap), ry, tw, th, L("TAMANHO", "SIZE"), sz, U_TEXT);
    }
    // what needs doing, when something does
    if (g->dir[0] && (stale_bits(g->dir) & (ST_CODE | ST_SHADERS | ST_HOST_MUST))) {
        int ry = ay + 530;
        rrect(ax, ry, aw, 92, 20, (SDL_Color){58, 46, 24, 235});
        circle(ax + 44, ry + 46, 16, U_WARN); text_center(ax + 44, ry + 32, F_SMALL, "!", (SDL_Color){12, 14, 20, 255});
        SDL_Color c; text(ax + 80, ry + 16, F_SMALL, r_more_update_label(g, &c), U_TEXT, aw - 120);
        text(ax + 80, ry + 52, F_TINY, L("Em Mais. Só o que mudou é refeito; os saves ficam.", "In More. Only what changed is redone; the saves stay."), U_DIM, aw - 120);
    }
    if (more_open) {   // More: a small menu over the page
        int mw = 620, mh = 3 * 92 + 120, mx = (DW - mw) / 2, my = (DH - mh) / 2;
        fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 140});
        hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(mx, my, mw, mh, 0);
        rrect(mx, my, mw, mh, 28, alpha(U_CARD2, 252));
        text(mx + 40, my + 30, F_ROW, L("Mais", "More"), U_TEXT, 0);
        SDL_Color uc; const char *ul = r_more_update_label(g, &uc);
        const char *it[3] = {L("Mover para…", "Move to…"), ul, L("Remover jogo", "Remove game")};
        SDL_Color ic[3] = {U_TEXT, uc, U_BAD};
        for (int i = 0; i < 3; i++) {
            int y = my + 90 + i * 92, on = i == more_sel;
            hit_sel(mx + 24, y, mw - 48, 80, &more_sel, i, HP_A, 0);
            rrect(mx + 24, y, mw - 48, 80, 18, on ? U_SEL : U_CARD);
            text(mx + 56, y + 22, F_ROW, it[i], on ? U_TEXT : ic[i], mw - 112);
        }
        const char *h[] = {"A", L("Escolher", "Select"), "B", L("Fechar", "Close"), ""}; hints(h);
        return;
    }
    const char *h[] = {"A", game_sel == GA_PLAY ? L("Jogar", "Play") : L("Abrir", "Open"), "B", L("Voltar", "Back"), ""}; hints(h);
}
static void r_game_handle(void) {
    game_t *g = gpage(); if (!g) { go(SCR_LIB); return; }
    if (more_open) {
        if (edge_up() && more_sel > 0) more_sel--;
        if (edge_down() && more_sel < 2) more_sel++;
        if (press_b()) { more_open = 0; return; }
        if (!press_a()) return;
        more_open = 0;
        if (more_sel == 0) { dest_for = 2; dest_ui_sel = 0; go(SCR_DEST); return; }
        if (more_sel == 1) {
            int sb = stale_bits(g->dir);
            ask(sb & (ST_CODE | ST_SHADERS) ? L("Atualizar este jogo agora? Ele é recompilado com o perfil novo.", "Update this game now? It is rebuilt with the new profile.")
                : sb & ST_HOST ? L("Compilar o host deste jogo de novo? Leva alguns minutos.", "Build this game's host again? It takes a few minutes.")
                : L("Recompilar este jogo agora?", "Rebuild this game now?"), do_rebuild);
            return;
        }
        char q[400]; pretty_name(g->name, q, sizeof q); char t2[500];
        snprintf(t2, sizeof t2, "%s \"%s\"? %s", L("Remover", "Remove"), q, L("A pasta e o save dele serão apagados.", "Its folder and save will be deleted."));
        ask(t2, do_remove);
        return;
    }
    if (game_sel < 0 || game_sel >= GA_N) game_sel = GA_PLAY;
    static int row_last = GA_SET;
    if (game_sel == GA_PLAY) { if (edge_down()) game_sel = row_last; }
    else {
        if (edge_up()) { row_last = game_sel; game_sel = GA_PLAY; }
        if (edge_left() && game_sel > GA_SET) game_sel--;
        if (edge_right() && game_sel < GA_MORE) game_sel++;
    }
    if (press_b()) { go(SCR_LIB); return; }
    if (!press_a()) return;
    switch (game_sel) {
        case GA_PLAY: cache_clear(); play_game(g); break;
        case GA_SET: gs_load(g); gs_sel = 0; gs_pane = 0; gs_cat = GC_DISPLAY; gs_filter(); go(SCR_GAMESET); break;
        case GA_MODS: gs_load(g); mc_sel = 0; go(SCR_MODS); break;
        case GA_STEAM: { char err[300] = ""; int r = steam_add(g, err, sizeof err); (r ? say_ok : say_err)(r ? (r == 2 ? L("Atalho adicionado: reinicie a Steam para ver", "Shortcut added: restart Steam to see it") : L("Atalho atualizado", "Shortcut updated")) : err); break; }
        case GA_SAVES: saves_sel = 0; go(SCR_SAVES); break;
        case GA_COPY: dest_for = 1; dest_ui_sel = 0; go(SCR_DEST); break;
        case GA_MORE: more_open = 1; more_sel = 0; break;
    }
}
static void header(int section) { if (ui_style) a_header(section); else r_header(section); }
static void scr_lib(void) { if (ui_style) a_scr_lib(); else r_scr_lib(); }
static void lib_handle(void) { if (ui_style) a_lib_handle(); else r_lib_handle(); }
static void scr_game(void) { if (ui_style) a_scr_game(); else r_scr_game(); }
static void game_handle(void) { if (ui_style) a_game_handle(); else r_game_handle(); }


// ---------- a build that failed, in plain words: what went wrong, what helps, Try again / See log
static void err_plain(const char *e, const char **what, const char **help) {
    char l[400]; snprintf(l, sizeof l, "%s", e ? e : ""); for (char *c = l; *c; c++) *c = (char)tolower((unsigned char)*c);
    if (strstr(l, "space") || strstr(l, "enospc") || strstr(l, "espa")) { *what = L("Faltou espaço no disco.", "The disk ran out of space."); *help = L("Libere espaço (ou mude o destino em Configurações) e tente de novo.", "Free some space (or change the destination in Settings) and try again."); return; }
    if (strstr(l, "key") || strstr(l, "chave")) { *what = L("As chaves (prod.keys) não abrem este jogo.", "The keys (prod.keys) do not open this game."); *help = L("Use um prod.keys tirado do seu console, de um firmware igual ou mais novo que o do jogo.", "Use a prod.keys from your console, from a firmware as new as the game's or newer."); return; }
    if (strstr(l, "no base game") || strstr(l, "base")) { *what = L("O arquivo do jogo base não foi achado.", "The base game's file was not found."); *help = L("Confira se o .nsp / .xci ainda está na pasta dos jogos.", "Check that the .nsp / .xci is still in the games folder."); return; }
    if (strstr(l, "is none of the profile") || strstr(l, "not supported") || strstr(l, "version") || strstr(l, "build v")) { *what = L("Esta versão do jogo não é a que o perfil conhece.", "This version of the game is not the one the profile knows."); *help = L("Instale com o update que o perfil suporta (ou sem ele).", "Install with the update the profile supports (or without it)."); return; }
    if (strstr(l, "shader")) { *what = L("A tradução dos shaders falhou.", "Translating the shaders failed."); *help = L("Tente de novo; se repetir, o log ajuda a relatar o problema.", "Try again; if it happens again, the log helps report it."); return; }
    if (strstr(l, "host")) { *what = L("O programa do jogo (host) não compilou.", "The game's program (host) did not build."); *help = L("Atualize as ferramentas em Configurações e tente de novo.", "Update the tools in Settings and try again."); return; }
    if (strstr(l, "memory") || strstr(l, "killed") || strstr(l, "mem")) { *what = L("Faltou memória.", "It ran out of memory."); *help = L("Feche outros programas (e o jogo) e tente de novo.", "Close other programs (and the game) and try again."); return; }
    if (strstr(l, "interrupted")) { *what = L("O build foi interrompido.", "The build was interrupted."); *help = L("Tente de novo: ele começa do início.", "Try again: it starts over."); return; }
    *what = L("O build parou com um erro.", "The build stopped with an error."); *help = L("Tente de novo. Se repetir, veja o log: as últimas linhas dizem o que houve.", "Try again. If it happens again, see the log: its last lines say what happened.");
}
static void fail_draw(void) {
    int w = 1100, h = 470, x = (DW - w) / 2, y = (DH - h) / 2;
    fill(0, 0, DW, DH, (SDL_Color){0, 0, 0, 160});
    hit_modal(); hit_pad(0, 0, DW, DH, HP_B); hit_pad(x, y, w, h, 0);
    rrect(x, y, w, h, 30, U_CARD);
    circle(x + 86, y + 86, 34, U_BAD); text_center(x + 86, y + 62, F_BIG, "!", U_BG);
    char t[400]; snprintf(t, sizeof t, "%s %s", L("O build parou:", "The build stopped:"), fail_name[0] ? fail_name : fail_app);
    text(x + 150, y + 50, F_ROW, t, U_TEXT, w - 190);
    const char *what, *help; err_plain(fail_err, &what, &help);
    text(x + 150, y + 112, F_ROW, what, U_TEXT, w - 190);
    wrap_text(x + 150, y + 172, F_SMALL, help, U_DIM, w - 190, 2, 40);
    text(x + 150, y + 270, F_TINY, fail_err, U_FAINT, w - 190);
    int bw = (w - 60 * 2 - 24) / 2, by = y + h - 120;
    rrect(x + 60, by, bw, 80, 40, ui_style ? U_BANANA : U_SEL);
    hit_pad(x + 60, by, bw, 80, HP_A); hit_pad(x + 60 + bw + 24, by, bw, 80, HP_X);
    int gx = x + 60 + bw / 2 - (text_w(F_ROW, L("Tentar de novo", "Try again")) + 50) / 2; gx += glyph(gx, by + 40, "A") + 14;
    text(gx, by + 22, F_ROW, L("Tentar de novo", "Try again"), ui_style ? U_ONBAN : U_TEXT, 0);
    rrect(x + 60 + bw + 24, by, bw, 80, 40, U_CARD2);
    gx = x + 60 + bw + 24 + bw / 2 - (text_w(F_ROW, L("Ver log", "See log")) + 50) / 2; gx += glyph(gx, by + 40, "X") + 14;
    text(gx, by + 22, F_ROW, L("Ver log", "See log"), U_TEXT, 0);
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
            if (queue_add(i)) say_ok(busy ? L("De volta à fila", "Back in the queue") : L("Build recomeçou", "The build started again"));
            return;
        }
        say_err(L("O arquivo do jogo não está mais na pasta", "The game's file is no longer in the folder"));
    }
}
static void bp_unqueue_yes(void) { if (inst_ask_i >= 0 && inst_ask_i < ndet) { queue_mark(inst_ask_i, 0); say(L("Saiu da fila", "Left the queue")); } }

// ---------- the Builds page of the Android interface (dev.peanuts.ui.BuildsPage): two tabs, L1 / R1 between them.
//   Now: the game that builds, its steps (the one it is in turning), its percent and the time left; then Up next, each waiting game with its
//        place and time; Pause / Continue, Stop, Build all.
//   History: the builds that ended on this console (build_history.tsv), newest first, each with its time, and a stopped one with why in words
//        and Try again.
static int bp_tab, bp_sel;
static int bp_queue(int *ids) {   // the waiting games, in their order (the building one first)
    int n = 0;
    for (int pos = 1; pos <= queue_left() + 1; pos++) for (int i = 0; i < ndet; i++) if (queue_pos(i) == pos) { ids[n++] = i; break; }
    return n;
}
static void bp_step_row(int x, int y, int w, int k, const char *name, int state) {   // state 0 to come, 1 now, 2 done
    SDL_Color c = state == 2 ? U_OK : state == 1 ? U_BANANA : U_CARD2;
    circle(x + 18, y + 18, 16, c);
    if (state == 2) check_mark_c(x + 6, y + 6, 24, U_ONLEAF);
    else if (state == 1) {   // turning: a small arc of dots
        int t = (int)(sdl.GetTicks() / 120 % 8);
        for (int i = 0; i < 8; i++) { double a = (i + t) * 3.14159 / 4; circle(x + 18 + (int)(cos(a) * 9), y + 18 + (int)(sin(a) * 9), i < 3 ? 3 : 2, i < 3 ? U_ONBAN : mixc(U_BANANA, U_ONBAN, 40)); }
    } else { char n[4]; snprintf(n, sizeof n, "%d", k + 1); text_center(x + 18, y + 6, F_TINY, n, U_DIM); }
    text(x + 50, y + 4, F_SMALL, name, state == 1 ? U_TEXT : U_DIM, w - 60);
}
static void a_scr_builds(void) {
    fill(0, 0, DW, DH, U_BG);
    header(1);
    {   // the tabs: words with the accent's bar
        int x = 150, y = 120; const char *tn[2] = {L("Agora", "Now"), L("Histórico", "History")};
        glyph(x - 60, y + 18, "LB");
        for (int i = 0; i < 2; i++) { int w = text_w(F_ROW, tn[i]); text(x, y, F_ROW, tn[i], i == bp_tab ? U_TEXT : U_DIM, 0); if (i == bp_tab) rrect(x, y + 44, w, 5, 2, U_ACC); x += w + 50; }
        glyph(x - 14, y + 18, "RB");
    }
    int x = 70, y = 200, w = DW - 140;
    if (bp_tab == 0) {
        int ids[MAXG], nq = bp_queue(ids), cur = bld.active ? inst_current() : -1;
        // the build now
        int ch = 330;
        rrect(x, y, w, ch, 26, U_CARD);
        if (cur >= 0 || bld.active) {
            const det_t *d = cur >= 0 ? &det[cur] : NULL;
            char t[256] = ""; if (d) pretty_name(d->name, t, sizeof t); else snprintf(t, sizeof t, "%s", qapp);
            if (d) { draw_cover(d->tid, NULL, d->name, x + 30, y + 30, 200, 200, 255); cover_round(x + 30, y + 30, 200, 200, 22, U_CARD); }
            text(x + 260, y + 30, F_BIG, t, U_TEXT, w - 300);
            char st[200], eta[64]; fmt_eta(prog.eta_sec, eta, sizeof eta);
            if (qstopped) snprintf(st, sizeof st, "%s", L("Pausado", "Paused"));
            else if (prog.eta_sec > 0) snprintf(st, sizeof st, "%d %%  ·  %s %s", prog.pct > 0 ? prog.pct : 0, L("faltam", "left"), eta);
            else snprintf(st, sizeof st, "%d %%", prog.pct > 0 ? prog.pct : 0);
            text(x + 260, y + 86, F_ROW, st, qstopped ? U_WARN : U_BANANA, 0);
            rrect(x + 260, y + 140, w - 300, 14, 7, U_BG2);
            rrect(x + 260, y + 140, (w - 300) * (prog.pct > 0 ? prog.pct : 0) / 100, 14, 7, qstopped ? U_WARN : U_BANANA);
            const char *sn[SEG_N] = {L("Host do jogo", "Game host"), L("Importar", "Import"), L("Montar o pack", "Pack"), L("Shaders", "Shaders"), L("Terminar", "Finish")};
            int sw = (w - 300) / SEG_N;
            for (int k = 0; k < SEG_N; k++) bp_step_row(x + 260 + k * sw, y + 180, sw, k, sn[k], prog.seg > k ? 2 : prog.seg == k ? 1 : 0);
            if (prog.stage[0]) text(x + 260, y + 240, F_TINY, prog.stage, U_FAINT, w - 300);
            int bw = 240, by = y + ch - 76;
            int on0 = bp_sel == 0, on1 = bp_sel == 1;
            rrect(x + w - 30 - 2 * bw - 20, by, bw, 56, 28, on0 ? U_BANANA : U_CARD2); text_center(x + w - 30 - 2 * bw - 20 + bw / 2, by + 12, F_SMALL, qstopped ? L("Continuar", "Continue") : L("Pausar", "Pause"), on0 ? U_ONBAN : U_TEXT);
            rrect(x + w - 30 - bw, by, bw, 56, 28, on1 ? U_BAD : U_CARD2); text_center(x + w - 30 - bw / 2, by + 12, F_SMALL, L("Parar", "Stop"), on1 ? U_BG : U_TEXT);
        } else {
            circle(x + 130, y + ch / 2, 80, U_CARD2); ico_hammer(x + 130, y + ch / 2, 60, U_DIM);
            text(x + 260, y + 90, F_BIG, qpaused ? L("Fila parada", "Queue stopped") : L("Nada sendo construído", "Nothing is building"), U_TEXT, w - 300);
            int need = 0; for (int i = 0; i < ndet; i++) if (!det[i].done && det_ok(&det[i])) need++;
            char m[200]; snprintf(m, sizeof m, need ? L("%d jogo(s) prontos para construir", "%d game(s) ready to build") : L("Todos os jogos suportados já estão prontos", "Every supported game is built"), need);
            text(x + 260, y + 150, F_SMALL, m, U_DIM, w - 300);
            if (need || qpaused) { int on = bp_sel == 0; rrect(x + 260, y + 210, 420, 70, 35, U_BANANA); if (on) rframe(x + 255, y + 205, 430, 80, 40, 3, U_TEXT);
                                   text_center(x + 260 + 210, y + 228, F_ROW, qpaused ? L("Retomar a fila", "Resume the queue") : L("Construir todos", "Build all"), U_ONBAN); }
        }
        // up next
        int uy = y + ch + 30;
        text(x + 6, uy, F_SMALL, L("A seguir", "Up next"), U_ACC, 0);
        int shown = 0, rh = 84, base = bld.active ? 2 : 0;
        for (int i = 0; i < nq; i++) {
            if (ids[i] == cur) continue;
            if (uy + 44 + shown * rh > DH - 200) break;
            const det_t *d = &det[ids[i]]; int ry = uy + 44 + shown * rh, on = bp_sel == base + shown;
            rrect(x, ry, w, rh - 10, 18, on ? U_SEL : U_CARD);
            char t[300], n2[256]; pretty_name(d->name, n2, sizeof n2); snprintf(t, sizeof t, "%d.  %s", shown + (cur >= 0 ? 2 : 1), n2);
            text(x + 30, ry + 18, F_ROW, t, U_TEXT, w - 400);
            int est = build_estimate(d, d->done && (d->need_host || d->host_old)); char et[60]; if (est > 0) fmt_eta(est, et, sizeof et); else snprintf(et, sizeof et, "15–40 min");
            text_right(x + w - 30, ry + 22, F_SMALL, et, U_DIM);
            shown++;
        }
        if (!shown) text(x + 6, uy + 50, F_SMALL, L("Nenhum jogo esperando.", "No game waiting."), U_FAINT, 0);
        if (bld.active) { const char *h[] = {"A", L("Escolher", "Select"), "LB RB", L("Histórico", "History"), "B", L("Início", "Home"), ""}; hints(h); }
        else { const char *h[] = {"A", L("Escolher", "Select"), "LB RB", L("Histórico", "History"), "B", L("Início", "Home"), ""}; hints(h); }
        return;
    }
    // history
    bh_load();
    if (!nbh) { rrect(x, y, w, 160, 24, U_CARD); text(x + 40, y + 56, F_ROW, L("Nenhum build terminou neste console ainda.", "No build has ended on this console yet."), U_DIM, w - 80);
                const char *h[] = {"LB RB", L("Agora", "Now"), "B", L("Início", "Home"), ""}; hints(h); return; }
    int rh = 116, vis = (DH - 110 - y) / rh, n = nbh;
    if (bp_sel >= n) bp_sel = n - 1;
    int top = bp_sel - vis + 1; if (top < 0) top = 0;
    char lastday[40] = "";
    for (int k = top, row = 0; k < n && row < vis; k++, row++) {
        const bh_t *e = &bh[n - 1 - k]; int ry = y + row * rh, on = k == bp_sel;
        rrect(x, ry, w, rh - 12, 20, on ? U_SEL : U_CARD);
        SDL_Color c = e->result == 1 ? U_OK : e->result == 2 ? U_DIM : U_BAD;
        circle(x + 50, ry + 52, 22, c);
        if (e->result == 1) check_mark_c(x + 36, ry + 38, 28, U_ONLEAF); else text_center(x + 50, ry + 36, F_SMALL, e->result == 2 ? "■" : "!", U_BG);
        text(x + 96, ry + 14, F_ROW, e->name, U_TEXT, w - 520);
        char when[60]; fmt_when(e->end, when, sizeof when); char du[60]; fmt_dur(e->secs, du, sizeof du);
        char l2[400];
        if (e->result == 1) snprintf(l2, sizeof l2, "%s  ·  %s %s%s", when, L("levou", "took"), du, e->host_only ? L("  ·  só o host", "  ·  host only") : "");
        else if (e->result == 2) snprintf(l2, sizeof l2, "%s  ·  %s", when, L("parado por você", "stopped by you"));
        else { const char *what, *help; err_plain(e->err, &what, &help); snprintf(l2, sizeof l2, "%s  ·  %s", when, what); }
        text(x + 96, ry + 60, F_SMALL, l2, e->result == 0 ? U_BAD : U_DIM, w - 320);
        if (e->result == 0 && on) text_right(x + w - 30, ry + 36, F_SMALL, L("A tenta de novo", "A tries again"), U_TEXT);
        (void)lastday;
    }
    const char *h[] = {"A", L("Tentar de novo", "Try again"), "LB RB", L("Agora", "Now"), "B", L("Início", "Home"), ""}; hints(h);
}
static void a_builds_handle(void) {
    if (press_lb() || press_rb()) { bp_tab = !bp_tab; bp_sel = 0; cache_clear(); return; }
    if (press_b()) { go(SCR_LIB); return; }
    if (bp_tab == 0) {
        int ids[MAXG], nq = bp_queue(ids), cur = bld.active ? inst_current() : -1;
        int nwait = 0; for (int i = 0; i < nq; i++) if (ids[i] != cur) nwait++;
        int nbtn = bld.active ? 2 : 1, n = nbtn + nwait;
        if (bld.active) { if (edge_left() && bp_sel == 1) bp_sel = 0; if (edge_right() && bp_sel == 0) bp_sel = 1; }
        if (edge_up() && bp_sel > 0) bp_sel = bp_sel >= nbtn ? (bp_sel == nbtn ? 0 : bp_sel - 1) : bp_sel;
        if (edge_down() && bp_sel < n - 1) bp_sel = bp_sel < nbtn ? nbtn : bp_sel + 1;
        if (bp_sel >= n) bp_sel = n - 1; if (bp_sel < 0) bp_sel = 0;
        if (!press_a()) return;
        if (bld.active && bp_sel == 0) { inst_go(); return; }
        if (bld.active && bp_sel == 1) { ask(L("Parar o build? A fila também para.", "Stop the build? The queue stops too."), inst_stop_yes); return; }
        if (!bld.active && bp_sel == 0) { if (qpaused) queue_resume(); else build_all(); return; }
        int k = bp_sel - nbtn, j = 0;
        for (int i = 0; i < nq; i++) if (ids[i] != cur) { if (j == k) { char pn[256], q[400]; pretty_name(det[ids[i]].name, pn, sizeof pn); snprintf(q, sizeof q, "%s %s %s", L("Tirar", "Take"), pn, L("da fila?", "out of the queue?")); inst_ask_i = ids[i]; ask(q, bp_unqueue_yes); return; } j++; }
        return;
    }
    bh_load();
    if (edge_up() && bp_sel > 0) bp_sel--;
    if (edge_down() && bp_sel < nbh - 1) bp_sel++;
    if (press_a() && bp_sel < nbh) {
        const bh_t *e = &bh[nbh - 1 - bp_sel];
        if (e->result == 1) return;
        for (int i = 0; i < ndet; i++) if (!strcmp(det[i].app, e->app)) {
            int busy = bld.active || qactive;
            if (!busy) for (int k = 0; k < ndet; k++) det[k].sel = 0;
            if (queue_add(i)) { say_ok(busy ? L("De volta à fila", "Back in the queue") : L("Build recomeçou", "The build started again")); bp_tab = 0; bp_sel = 0; }
            return;
        }
        say_err(L("O arquivo do jogo não está mais na pasta", "The game's file is no longer in the folder"));
    }
}
static void ui_render(void) {
    hit_clear();
    if (ui_blank) { sdl.SetRenderDrawColor(ren, 0, 0, 0, 255); sdl.RenderClear(ren); sdl.RenderPresent(ren); return; }   // blanked while installing
    ui_blend(1);
    if (dest_active) screen_dest();
    else if (pick_active) scr_pick();
    else {
        switch (scr) {
            case SCR_LIB: scr_lib(); break;
            case SCR_INSTALL: if (ui_style) a_scr_builds(); else scr_install(); break;
            case SCR_SETTINGS: scr_settings(); break;
            case SCR_GAME: scr_game(); job_card(); break;
            case SCR_GAMESET: scr_gameset(); break;
            case SCR_WIZARD: scr_wizard(); break;
            case SCR_LOG: scr_log(); break;
            case SCR_SAVES: scr_saves(); break;
            case SCR_DEST: scr_dest(); break;
            case SCR_PADMAP: scr_padmap(); break;
            case SCR_MODS: scr_mods(); break;
        }
        if (job.pid > 0 && scr != SCR_GAME && scr != SCR_SAVES) job_card();
        if (fail_open && !confirm_on && !notes_on) fail_draw();
        if (notes_on && !confirm_on) notes_draw();
        if (confirm_on) confirm_draw();
        toast();
    }
    sdl.RenderPresent(ren);
}
static void ui_handle(void) {
    job_pump();
    if (confirm_on) { confirm_handle(); return; }
    if (notes_on) { notes_handle(); return; }
    if (fail_open && scr != SCR_LOG && !pick_active && !dest_active) { fail_handle(); return; }
    if (!ui_style && scr < SCR_TOPS) {   // Peanuts Linux: the three sections, L / R
        if (press_lb()) { go((scr + SCR_TOPS - 1) % SCR_TOPS); return; }
        if (press_rb()) { go((scr + 1) % SCR_TOPS); return; }
    }
    switch (scr) {
        case SCR_LIB: lib_handle(); break;
        case SCR_INSTALL: if (ui_style) a_builds_handle(); else inst_handle(); break;
        case SCR_SETTINGS: settings_handle(); break;
        case SCR_GAME: game_handle(); break;
        case SCR_GAMESET: gameset_handle(); break;
        case SCR_WIZARD: wizard_handle(); break;
        case SCR_LOG: log_handle(); break;
        case SCR_SAVES: saves_handle(); break;
        case SCR_DEST: dest_ui_handle(); break;
        case SCR_PADMAP: padmap_handle(); break;
        case SCR_MODS: mods_handle(); break;
    }
}
static void ui_start(void) { scr = wizard_done ? (ngames ? SCR_LIB : SCR_INSTALL) : SCR_WIZARD; write_lang(); }
