#include "game.h"
#include "assets_data.h"

u16 fb[SW*SH];
u16 C_RED, C_DRED, C_YEL, C_GRY, C_DGRY, C_GRN, C_BLU, C_ORG, C_BG;

static Spr SPRS[ART_SPR_N], TILES[ART_TILES_N], ITEMS[ART_ITEMS_N];
static u16 cover_px[240 * 136], menu_px[240 * 136];
static u16 *lut[3];
static u8 lvl[SW*SH];
static int ambient_lvl = 3;

u16 rgb(int r, int g, int b) { return (u16)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); }

static int hx(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }
static void decode2(const ArtSpr *a, Spr *s)
{
    static u16 sp[ART_SPAL_N];
    static int ini = 0;
    if (!ini) { ini = 1; for (int i = 0; i < ART_SPAL_N; i++) { sp[i] = rgb(ART_SPAL[i][0], ART_SPAL[i][1], ART_SPAL[i][2]); if (!sp[i]) sp[i] = 1; } }
    s->w = a->w; s->h = a->h;
    s->px = (u16 *)malloc(a->w * a->h * 2);
    for (int i = 0; i < a->w * a->h; i++) {
        int v = hx(a->px[i * 2]) * 16 + hx(a->px[i * 2 + 1]);
        s->px[i] = v == 255 ? 0 : sp[v];
    }
}

int g_jlook = 0;

void gfx_init(void)
{
    for (int i = 0; i < ART_SPR_N; i++) decode2(&ART_SPR[i], &SPRS[i]);
    for (int i = 0; i < ART_TILES_N; i++) decode2(&ART_TILES[i], &TILES[i]);
    for (int i = 0; i < ART_ITEMS_N; i++) decode2(&ART_ITEMS[i], &ITEMS[i]);
    for (int i = 0; i < 240 * 136; i++) {
        int v = hx(ART_COVER[i * 2]) * 16 + hx(ART_COVER[i * 2 + 1]);
        cover_px[i] = rgb(ART_COVER_PAL[v][0], ART_COVER_PAL[v][1], ART_COVER_PAL[v][2]);
        v = hx(ART_MENU[i * 2]) * 16 + hx(ART_MENU[i * 2 + 1]);
        menu_px[i] = rgb(ART_MENU_PAL[v][0], ART_MENU_PAL[v][1], ART_MENU_PAL[v][2]);
    }
    static const float mul[3] = { 0.74f, 0.46f, 0.26f };
    for (int l = 0; l < 3; l++) {
        lut[l] = (u16 *)malloc(65536 * 2);
        for (int c = 0; c < 65536; c++) {
            float r = ((c >> 11) & 31) * 8.0f, g = ((c >> 5) & 63) * 4.0f, b = (c & 31) * 8.0f;
            float m = mul[l];
            r = r * m * 0.85f; g = g * m * 0.95f; b = b * m * 1.15f + 6 * (l + 1);
            if (b > 255) b = 255;
            lut[l][c] = rgb((int)r, (int)g, (int)b);
        }
    }
    C_RED = rgb(220, 24, 24); C_DRED = rgb(110, 8, 8); C_YEL = rgb(250, 210, 60); C_GRY = rgb(150, 150, 166);
    C_DGRY = rgb(60, 60, 76); C_GRN = rgb(80, 210, 90); C_BLU = rgb(90, 160, 240); C_ORG = rgb(240, 140, 30);
    C_BG = rgb(8, 8, 20);
}

const Spr *spr_find(const char *n)
{
    for (int i = 0; i < ART_SPR_N; i++) if (!strcmp(ART_SPR[i].name, n)) return &SPRS[i];
    return NULL;
}
const Spr *spr_named(const char *n) { const Spr *s = spr_find(n); return s ? s : &SPRS[0]; }

static const char *SKIN_PRE[SK_N] = { "jason", "tommy", "vanessa", "deborah", "reed", "aj", "eddie", "claire", "roxie", "arthur", "lucas",
    "npc_chad", "npc_jenny", "npc_nerd", "npc_mark", "npc_sarah", "npc_chad2", "npc_jenny2", "npc_nerd2", "npc_leader", "npc_tourist",
    "x_chef", "x_doctor", "x_mechanic", "x_sheriff", "x_cop", "x_ralph" };
static const char *JL_PRE[JL_N] = { "jason", "jsack", "pamela", "jpart3", "jpart6", "jpart8", "jasonx", "jfvj", "jreboot", "jnes", "junmask", "jundead" };

/* devolve sprite para skin/direcao. frame = 0..2 (0 parado, 1/2 passos). LEFT = RIGHT espelhado. */
const Spr *spr_get(int skin, int dir, int frame, int *flip)
{
    static const Spr *cache[SK_N + JL_N][4][3]; static int init = 0;
    if (skin < 0 || skin >= SK_N) skin = 0;
    if (frame < 0 || frame > 2) frame = 0;
    int slot = skin;
    const char *base = SKIN_PRE[skin];
    if (skin == SK_JASON) { int l = g_jlook < 0 || g_jlook >= JL_N ? 0 : g_jlook; base = JL_PRE[l]; slot = SK_N + l; }
    if (!init) { init = 1; memset(cache, 0, sizeof cache); }
    if (skin >= SK_CHEF) { if (flip) *flip = dir == D_LEFT; return spr_named(base); }   /* NPC de 1 sprite */
    int d = dir == D_LEFT ? D_RIGHT : dir;
    if (flip) *flip = dir == D_LEFT;
    const Spr **c = &cache[slot][d][frame];
    if (!*c) {
        char b[40];
        sprintf(b, "%s_%s%s", base, d == D_DOWN ? "down" : d == D_UP ? "up" : "right", frame == 0 ? "" : frame == 1 ? "1" : "2");
        *c = spr_named(b);
    }
    return *c;
}

/* ataque do Jason: baixo = _atk, cima = _atkup, lados = _atkr (espelhado p/ esquerda) */
const Spr *spr_jatk(int dir, int *flip)
{
    char b[40]; const char *pre = JL_PRE[g_jlook < 0 || g_jlook >= JL_N ? 0 : g_jlook];
    const Spr *s = NULL; if (flip) *flip = 0;
    if (dir == D_UP) { sprintf(b, "%s_atkup", pre); s = spr_find(b); }
    else if (dir == D_LEFT || dir == D_RIGHT) { sprintf(b, "%s_atkr", pre); s = spr_find(b); if (flip) *flip = dir == D_LEFT; }
    if (!s) { sprintf(b, "%s_atk", pre); s = spr_find(b); if (flip) *flip = 0; }
    return s ? s : spr_named("jason_atk");
}
const Spr *spr_atk(void) { int f; return spr_jatk(D_DOWN, &f); }

const Spr *spr_patk(int skin, int dir, int *flip)
{
    if (skin <= SK_JASON || skin > SK_LUCAS || (dir != D_LEFT && dir != D_RIGHT)) return NULL;
    char b[40]; sprintf(b, "%s_atk", SKIN_PRE[skin]);
    if (flip) *flip = dir == D_LEFT;
    return spr_find(b);
}

void draw_cover(void) { memcpy(fb, cover_px, sizeof fb); }
void draw_menu_art(void) { memcpy(fb, menu_px, sizeof fb); }

/* corrida de frente: so alguns personagens tem os 8 quadros */
const Spr *spr_run(int skin, int look, int i, int *flip)
{
    const char *n = NULL; char b[32];
    if (flip) *flip = 0;
    switch (skin) {
    case SK_TOMMY: n = "tommy"; break;
    case SK_VANESSA: n = "vanessa"; break;
    case SK_MARK: n = "mark"; break;
    case SK_JENNY: case SK_JENNY2: n = "jenny"; break;
    case SK_JASON: n = (look == JL_CLASSIC || look == JL_PART3) ? "jason" : (look == JL_PAMELA ? "pamela" : NULL); break;
    }
    if (!n) return NULL;
    sprintf(b, "run_%s_%d", n, i & 7);
    return spr_find(b);
}

static const char *FIN_PRE[JL_N] = { "jpart3", "jpart3", NULL, "jpart3", "jpart6", "jpart8", "jasonx", "jfvj", "jreboot", "jpart3", "jpart3", "jpart6" };
const Spr *spr_fin(int look, int i)
{
    char b[32];
    if (look < 0 || look >= JL_N || !FIN_PRE[look]) return NULL;
    sprintf(b, "fin_%s_%d", FIN_PRE[look], i);
    return spr_find(b);
}

void cls(u16 c) { for (int i = 0; i < SW * SH; i++) fb[i] = c; }
void pix(int x, int y, u16 c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = c; }
void rectf(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) fb[j * SW + i] = c;
}
void rectl(int x, int y, int w, int h, u16 c)
{
    rectf(x, y, w, 1, c); rectf(x, y + h - 1, w, 1, c); rectf(x, y, 1, h, c); rectf(x + w - 1, y, 1, h, c);
}

void blit(const Spr *s, int x, int y, int flip)
{
    for (int j = 0; j < s->h; j++) {
        int yy = y + j; if ((unsigned)yy >= SH) continue;
        for (int i = 0; i < s->w; i++) {
            int xx = x + i; if ((unsigned)xx >= SW) continue;
            u16 c = s->px[j * s->w + (flip ? s->w - 1 - i : i)];
            if (c) fb[yy * SW + xx] = c;
        }
    }
}

/* quique leve. flash 1=branco 2=vermelho */
void blit_walk(const Spr *s, int x, int y, int flip, int phase, int flash)
{
    int bob = (phase & 1) ? -1 : 0;
    for (int j = 0; j < s->h; j++) {
        for (int i = 0; i < s->w; i++) {
            int sx = flip ? s->w - 1 - i : i;
            u16 c = s->px[j * s->w + sx];
            if (!c) continue;
            int xx = x + i, yy = y + j + bob;
            if ((unsigned)xx >= SW || (unsigned)yy >= SH) continue;
            if (flash == 1) c = 0xFFFF; else if (flash == 2) c = (u16)((c & 0xF800) | 0x4000 | ((c >> 1) & 0x0400));
            fb[yy * SW + xx] = c;
        }
    }
}

void blit_scaled(const Spr *s, int x, int y, int sc, int flip)
{
    for (int j = 0; j < s->h; j++) for (int i = 0; i < s->w; i++) {
        u16 c = s->px[j * s->w + (flip ? s->w - 1 - i : i)];
        if (c) rectf(x + i * sc, y + j * sc, sc, sc, c);
    }
}

void blit_rot(const Spr *s, int x, int y)
{
    /* sprite deitado: x,y = pes. transposto */
    for (int j = 0; j < s->h; j++) for (int i = 0; i < s->w; i++) {
        u16 c = s->px[j * s->w + i]; if (!c) continue;
        pix(x - s->h / 2 + j, y - s->w + i, c);
    }
}

void tile_draw(int id, int x, int y)
{
    if (x <= -TS || y <= -TS || x >= SW || y >= SH) return;
    const Spr *s = &TILES[id];
    for (int j = 0; j < TS; j++) {
        int yy = y + j; if ((unsigned)yy >= SH) continue;
        for (int i = 0; i < TS; i++) { int xx = x + i; if ((unsigned)xx < SW) fb[yy * SW + xx] = s->px[j * TS + i]; }
    }
}
void item_draw(int id, int x, int y) { blit(&ITEMS[id], x, y, 0); }

/* ---------- texto ---------- */
typedef struct { u32 cp; char base; int acc; } Acc;
static const Acc ACCS[] = {
    {0xC1,'A',1},{0xC0,'A',2},{0xC2,'A',3},{0xC3,'A',4},{0xC9,'E',1},{0xCA,'E',3},{0xCD,'I',1},{0xD3,'O',1},{0xD4,'O',3},{0xD5,'O',4},{0xDA,'U',1},{0xC7,'C',5},
    {0xE1,'a',1},{0xE0,'a',2},{0xE2,'a',3},{0xE3,'a',4},{0xE9,'e',1},{0xEA,'e',3},{0xED,'i',1},{0xF3,'o',1},{0xF4,'o',3},{0xF5,'o',4},{0xFA,'u',1},{0xE7,'c',5},
};
static void glyph(int x, int y, char ch, u16 col)
{
    if (ch < 32 || ch > 126) return;
    const u8 *g = ART_FONT[ch - 32];
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j] & (0x80 >> i)) pix(x + i, y + j, col);
}
static void glyph_s(int x, int y, char ch, u16 col, int sc)
{
    if (ch < 32 || ch > 126) return;
    const u8 *g = ART_FONT[ch - 32];
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j] & (0x80 >> i)) rectf(x + i * sc, y + j * sc, sc, sc, col);
}
static int next_cp(const char **p, u32 *cp)
{
    const u8 *s = (const u8 *)*p;
    if (!*s) return 0;
    if (*s < 0x80) { *cp = *s; *p += 1; }
    else if ((*s & 0xE0) == 0xC0 && s[1]) { *cp = ((*s & 0x1F) << 6) | (s[1] & 0x3F); *p += 2; }
    else { *cp = '?'; *p += 1; }
    return 1;
}
static void put_cp(int x, int y, u32 cp, u16 col, int sc)
{
    char base = (char)cp; int acc = 0;
    if (cp >= 0x80) { base = '?'; for (unsigned i = 0; i < sizeof ACCS / sizeof *ACCS; i++) if (ACCS[i].cp == cp) { base = ACCS[i].base; acc = ACCS[i].acc; } }
    glyph_s(x, y, base, col, sc);
    if (acc) {
        int ay = y - sc * ((base >= 'a') ? 0 : 1);
        if (acc == 1) rectf(x + 4 * sc, ay, sc, sc, col);
        if (acc == 2) rectf(x + 2 * sc, ay, sc, sc, col);
        if (acc == 3) { rectf(x + 2 * sc, ay, sc, sc, col); rectf(x + 4 * sc, ay, sc, sc, col); }
        if (acc == 4) { rectf(x + 1 * sc, ay, 2 * sc, sc, col); rectf(x + 4 * sc, ay, sc, sc, col); }
        if (acc == 5) rectf(x + 3 * sc, y + 7 * sc, sc, sc, col);
    }
}
void text_big(int x, int y, const char *s, u16 c, int sc)
{
    u32 cp; while (next_cp(&s, &cp)) { put_cp(x, y, cp, c, sc); x += 8 * sc; }
}
void text(int x, int y, const char *s, u16 c) { text_big(x, y, s, c, 1); }
void text_sh(int x, int y, const char *s, u16 c) { text(x + 1, y + 1, s, 0); text(x, y, s, c); }
int text_w(const char *s) { int n = 0; u32 cp; while (next_cp(&s, &cp)) n++; return n * 8; }
void text_c(int y, const char *s, u16 c) { text_sh((SW - text_w(s)) / 2, y, s, c); }

/* ---------- iluminacao ---------- */
void light_reset(int amb) { ambient_lvl = amb; memset(lvl, amb, sizeof lvl); }
static inline void lset(int x, int y, int l) { u8 *p = &lvl[y * SW + x]; if (l < *p) *p = (u8)l; }
void light_circle(int cx, int cy, int r)
{
    int x0 = cx - r, x1 = cx + r, y0 = cy - r, y1 = cy + r;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= SW) x1 = SW - 1;
    if (y1 >= SH) y1 = SH - 1;
    int a = (int)(r * r * 0.28f), b = (int)(r * r * 0.62f), c = r * r;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        int dx = x - cx, dy = y - cy, d = dx * dx + dy * dy, l;
        if (d < a) l = 0;
        else if (d < b) l = ((x + y) & 1) && d > (a * 3 + b) / 4 ? 1 : (d < (a + b) / 2 ? 0 : 1);
        else if (d < c) l = 2 - (((x + y) & 1) && d < (b + c) / 2 ? 1 : 0);
        else continue;
        if (l < 0) l = 0;
        lset(x, y, l);
    }
}
void light_cone(int cx, int cy, int dir, int len)
{
    int x0 = cx - len, x1 = cx + len, y0 = cy - len, y1 = cy + len;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= SW) x1 = SW - 1;
    if (y1 >= SH) y1 = SH - 1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        int dx = x - cx, dy = y - cy, f, s;
        switch (dir) { case D_DOWN: f = dy; s = dx; break; case D_UP: f = -dy; s = dx; break; case D_LEFT: f = -dx; s = dy; break; default: f = dx; s = dy; }
        if (f < 0 || f > len) continue;
        int as = s < 0 ? -s : s;
        if (as * 10 > f * 9 + 14) continue;
        int l;
        if (f < len * 45 / 100) l = 0;
        else if (f < len * 75 / 100) l = ((x + y) & 1) ? 1 : 0;
        else l = ((x + y) & 1) ? 2 : 1;
        if (as * 10 > f * 6 + 10 && l < 2) l++;
        lset(x, y, l);
    }
}
void light_apply(void)
{
    for (int i = 0; i < SW * SH; i++) { u8 l = lvl[i]; if (l) fb[i] = lut[l - 1][fb[i]]; }
}

void tint_screen(u16 c, int a)
{
    int tr = (c >> 11) & 31, tg = (c >> 5) & 63, tb = c & 31;
    for (int i = 0; i < SW * SH; i++) {
        u16 p = fb[i]; int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        r = (r * (8 - a) + tr * a) >> 3; g = (g * (8 - a) + tg * a) >> 3; b = (b * (8 - a) + tb * a) >> 3;
        fb[i] = (u16)((r << 11) | (g << 5) | b);
    }
}
