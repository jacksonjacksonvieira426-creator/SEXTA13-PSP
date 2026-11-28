#include "game.h"

Game G;
const SkinInfo SKI[SK_N] = {
    { "JASON", 30, 0.88f, W_FIST, 0, 1, "", "" },
    { "TOMMY", 8, 0.92f, W_BAT, PK_DMG, 1, "O HERÓI - TACO, 8 VIDAS", "GOLPES MAIS FORTES" },
    { "VANESSA", 5, 1.12f, W_FIST, PK_SPRINT, 0, "A CORREDORA - 5 VIDAS", "CORRE POR MAIS TEMPO" },
    { "DEBORAH", 6, 1.00f, W_CROWBAR, PK_BATT, 0, "A MECÂNICA - PÉ DE CABRA", "LANTERNA DURA MAIS" },
    { "REED", 7, 1.00f, W_KNIFE, PK_RESCUE, 1, "O XERIFE - FACA, 7 VIDAS", "RESGATE CURA 2 VIDAS" },
    { "AJ", 4, 1.18f, W_FIST, PK_SPRINT, 1, "O BATEDOR - 4 VIDAS", "O MAIS RÁPIDO, FRÁGIL" },
    { "EDDIE", 6, 1.00f, W_CROWBAR, PK_DMG, 1, "O ROQUEIRO - PÉ DE CABRA", "GOLPES MAIS FORTES" },
    { "CLAIRE", 5, 1.10f, W_FIST, PK_HEAL, 0, "A SALVA-VIDAS - 5 VIDAS", "CURATIVO CURA 3" },
    { "ROXIE", 5, 1.08f, W_KNIFE, PK_BATT, 0, "A CÉTICA - FACA, 5 VIDAS", "LANTERNA DURA MAIS" },
    { "ARTHUR", 7, 0.95f, W_PITCHFORK, PK_HEAL, 1, "O CHEFE ESCOTEIRO - FORCADO", "CURATIVO CURA 3" },
    { "LUCAS", 5, 1.00f, W_FIST, PK_HEAL | PK_RESCUE, 1, "O MÉDICO - 5 VIDAS", "CURA MAIS E RESGATA" },
    { "CHAD", 4, 1, 0, 0, 1, "", "" }, { "JENNY", 4, 1, 0, 0, 0, "", "" }, { "NERD", 4, 1, 0, 0, 1, "", "" },
    { "MARK", 4, 1, 0, 0, 1, "", "" }, { "SARAH", 4, 1, 0, 0, 0, "", "" }, { "CHAD", 4, 1, 0, 0, 1, "", "" },
    { "JENNY", 4, 1, 0, 0, 0, "", "" }, { "NERD", 4, 1, 0, 0, 1, "", "" }, { "MARK", 4, 1, 0, 0, 1, "", "" },
    { "SARAH", 4, 1, 0, 0, 0, "", "" },
};
const char *SKIN_NAME[SK_N] = { "JASON", "TOMMY", "VANESSA", "DEBORAH", "REED", "AJ", "EDDIE", "CLAIRE", "ROXIE", "ARTHUR", "LUCAS",
    "CHAD", "JENNY", "NERD", "MARK", "SARAH", "CHAD", "JENNY", "NERD", "MARK", "SARAH" };
const char *JLOOK_NAME[JL_N] = { "CLÁSSICO", "PARTE 2", "PAMELA", "PARTE 3", "PARTE 6", "PARTE 8", "JASON X", "FREDDY VS", "REINÍCIO", "NES", "SEM MÁSCARA", "MORTO-VIVO" };
int g_hunt_look = 0;
/* vida / velocidade por forma (modo Caçada) */
static const int JL_HP[JL_N] = { 30, 34, 30, 30, 36, 30, 28, 32, 26, 30, 34, 38 };
static const float JL_SPD[JL_N] = { 0.88f, 0.84f, 0.88f, 0.90f, 0.82f, 0.90f, 0.95f, 0.86f, 0.98f, 0.90f, 0.84f, 0.80f };
static const int NPC_SKIN[N_NPC] = { SK_CHAD, SK_JENNY, SK_NERD, SK_MARK, SK_SARAH, SK_CHAD2, SK_JENNY2, SK_NERD2, SK_LEADER, SK_TOURIST };
const char *WEAPON_NAME[W_N] = { "PUNHOS", "FACA", "MACHADO", "TACO", "PÉ DE CABRA", "FORCADO", "MARRETA" };
static const int W_DMG[W_N] = { 1, 2, 4, 3, 2, 3, 5 };
static const int W_RANGE[W_N] = { 14, 17, 21, 19, 18, 25, 20 };
static const int W_CD[W_N] = { 20, 17, 40, 27, 13, 30, 46 };
static const int W_ICON[W_N] = { I_SKULL, I_KNIFE, I_AXE, I_BAT, I_CROWBAR, I_PITCHFORK, I_SLEDGE };

static s16 fieldP[MH][MW];   /* distancia ate o jogador / alvo */
static s16 fieldJ[MH][MW];   /* campo de patrulha do Jason */
static int fieldP_t = 0;
static int qx[MW * MH], qy[MW * MH];

/* ----------------------------------------------------------- utilidades */
static void bfs(s16 f[MH][MW], int sx, int sy)
{
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) f[y][x] = 9999;
    if (sx < 0 || sy < 0 || sx >= map_w || sy >= map_h) return;
    int h = 0, t = 0; qx[t] = sx; qy[t++] = sy; f[sy][sx] = 0;
    static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (h < t) {
        int x = qx[h], y = qy[h++];
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (tile_blocked(nx, ny) || f[ny][nx] != 9999) continue;
            f[ny][nx] = f[y][x] + 1; qx[t] = nx; qy[t++] = ny;
        }
    }
}
static int blocked_box(float x, float y)
{
    return solid_at(x - 5, y - 5) || solid_at(x + 5, y - 5) || solid_at(x - 5, y) || solid_at(x + 5, y);
}
static int move_actor(Actor *a, float dx, float dy)
{
    int moved = 0;
    if (dx != 0 && !blocked_box(a->x + dx, a->y)) { a->x += dx; moved = 1; }
    if (dy != 0 && !blocked_box(a->x, a->y + dy)) { a->y += dy; moved = 1; }
    return moved;
}
static int dir_from(float dx, float dy, int old)
{
    if (fabsf(dx) < 0.01f && fabsf(dy) < 0.01f) return old;
    if (fabsf(dx) > fabsf(dy)) return dx > 0 ? D_RIGHT : D_LEFT;
    return dy > 0 ? D_DOWN : D_UP;
}
static float dist(const Actor *a, const Actor *b) { float dx = a->x - b->x, dy = a->y - b->y; return sqrtf(dx * dx + dy * dy); }
static void say(const char *m) { strncpy(G.msg, m, sizeof G.msg - 1); G.msg[sizeof G.msg - 1] = 0; G.msg_t = 150; }

static Actor *new_actor(int kind, int skin, float x, float y)
{
    if (G.na >= MAXA) return &G.a[MAXA - 1];
    Actor *a = &G.a[G.na++];
    memset(a, 0, sizeof *a);
    a->kind = kind; a->skin = skin; a->x = x; a->y = y; a->alive = 1; a->dir = D_DOWN;
    a->spd = 1.0f; a->hp = a->maxhp = 4;
    return a;
}
Actor *game_new_actor(int kind, int skin, float x, float y) { return new_actor(kind, skin, x, y); }

static int follow_field(Actor *a, s16 f[MH][MW], float spd, int flee)
{
    int tx = (int)(a->x / TS), ty = (int)((a->y - 1) / TS);
    if (tx < 0 || ty < 0 || tx >= map_w || ty >= map_h) return 0;
    int best = f[ty][tx], bx = tx, by = ty;
    static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) {
        int nx = tx + dx[d], ny = ty + dy[d];
        if (nx < 0 || ny < 0 || nx >= map_w || ny >= map_h || f[ny][nx] >= 9999) continue;
        if (flee ? f[ny][nx] > best : f[ny][nx] < best) { best = f[ny][nx]; bx = nx; by = ny; }
    }
    if (bx == tx && by == ty) return 0;
    float cx = bx * TS + 8, cy = by * TS + 12;
    float vx = cx - a->x, vy = cy - a->y, l = sqrtf(vx * vx + vy * vy);
    if (l < 0.01f) return 1;
    vx = vx / l * spd; vy = vy / l * spd;
    a->dir = dir_from(vx, vy, a->dir);
    return move_actor(a, vx, vy) ? 1 : 0;
}

/* ----------------------------------------------------------- combate */
static void kill_actor(Actor *t)
{
    t->alive = 0; t->dead_t = 0; sfx(SFX_DEATH);
    if (t->kind == A_CAMPER) { G.kills++; G.score += 500; char b[40]; sprintf(b, "VÍTIMA %d/%d", G.kills, G.total_campers); say(b); }
}
void game_hurt(Actor *t, int dmg, float sx, float sy)
{
    if (!t->alive || t->hurt_t > 0) return;
    t->hp -= dmg;
    float dx = t->x - sx, dy = t->y - sy, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.1f) { dx = 0; dy = 1; l = 1; }
    float kb = (t->kind == A_JASON) ? 1.6f : 3.2f;
    t->kx = dx / l * kb; t->ky = dy / l * kb;
    t->flash = 8;
    if (t->kind == A_JASON || (t->skin == SK_JASON)) { t->hurt_t = 10; t->stun = 14; sfx(SFX_HIT); }
    else { t->hurt_t = 50; sfx(SFX_HURT); }
    if (t->kind == A_PLAYER) G.shake = 8;
    if (t->hp <= 0) { t->hp = 0; kill_actor(t); }
}
static int rect_hit(const Actor *t, int x, int y, int w, int h)
{
    return t->x + 6 > x && t->x - 6 < x + w && t->y > y && t->y - 14 < y + h;
}
static void attack_rect(const Actor *a, int range, int *x, int *y, int *w, int *h)
{
    switch (a->dir) {
    case D_DOWN:  *x = (int)a->x - 9; *y = (int)a->y - 6; *w = 18; *h = range + 6; break;
    case D_UP:    *x = (int)a->x - 9; *y = (int)a->y - 14 - range; *w = 18; *h = range + 8; break;
    case D_LEFT:  *x = (int)a->x - range - 6; *y = (int)a->y - 16; *w = range + 6; *h = 18; break;
    default:      *x = (int)a->x;  *y = (int)a->y - 16; *w = range + 6; *h = 18; break;
    }
}
static int player_dmg(const Actor *p)
{
    if (p->skin == SK_JASON) return G.mode == M_MP ? 3 : 4;
    int d = W_DMG[p->weapon];
    if (SKI[p->skin].perk & PK_DMG) d += 1;
    return d;
}
static int player_range(const Actor *p) { return p->skin == SK_JASON ? 22 : W_RANGE[p->weapon]; }

static void player_attack(Actor *p)
{
    int rx, ry, rw, rh, range = player_range(p), dmg = player_dmg(p);
    attack_rect(p, range, &rx, &ry, &rw, &rh);
    if (G.mode == M_MP) { mp_player_attacked(dmg, rx, ry, rw, rh); return; }
    for (int i = 0; i < G.na; i++) {
        Actor *t = &G.a[i];
        if (t == p || !t->alive) continue;
        if (p->skin == SK_JASON ? t->kind != A_CAMPER : t->kind != A_JASON) continue;
        if (t->state == 99) continue;
        if (rect_hit(t, rx, ry, rw, rh)) { game_hurt(t, dmg, p->x, p->y); if (t->kind == A_JASON) G.score += 20; }
    }
}

/* ----------------------------------------------------------- itens */
static void add_item(int type, int tx, int ty)
{
    if (G.ni >= MAXI) return;
    G.it[G.ni].x = tx * TS + 8; G.it[G.ni].y = ty * TS + 10; G.it[G.ni].type = type; G.it[G.ni].active = 1; G.ni++;
}
static int find_spot(int cab, int *ox, int *oy)
{
    for (int tries = 0; tries < 200; tries++) {
        int x, y;
        if (cab >= 0) { x = G.cabx[cab] + 1 + rnd(G.cabw[cab] - 2); y = G.caby[cab] + 1 + rnd(G.cabh[cab] - 2); if (map[y][x] != T_FLOOR) continue; }
        else {
            x = 3 + rnd(map_w - 6); y = 3 + rnd(map_h - 6);
            int t = map[y][x]; if (t != T_GRASS && t != T_GRASS2 && t != T_DIRT && t != T_LEAVES && t != T_FLOWERS && t != T_SAND && t != T_COBBLE) continue;
            if (!map_reach(x, y)) continue;
            if (abs(x * TS - G.spawn_x) < 80 && abs(y * TS - G.spawn_y) < 60) continue;
        }
        int dup = 0;
        for (int i = 0; i < G.ni; i++) if ((int)G.it[i].x / TS == x && (int)G.it[i].y / TS == y) dup = 1;
        if (dup) continue;
        *ox = x; *oy = y; return 1;
    }
    return 0;
}
static void place_items(int objective)
{
    int x, y;
    rnd_seed(G.seed * 31 + 5);
    G.ni = 0;
    int objtype = G.stage == 0 ? I_KEY : I_GAS;
    if (objective > 0 && G.cab_n > 0) {
        int used[12] = { 0 };
        for (int k = 0; k < objective; k++) {
            int c = rnd(G.cab_n), n = 0;
            while (used[c] && n++ < 30) c = rnd(G.cab_n);
            used[c] = 1;
            if (find_spot(c, &x, &y)) add_item(objtype, x, y);
        }
    }
    static const int ex[] = { I_BATTERY, I_BATTERY, I_MEDKIT, I_MEDKIT, I_KNIFE, I_AXE, I_BAT, I_BATTERY, I_MEDKIT, I_CROWBAR, I_PITCHFORK, I_SLEDGE, I_BATTERY, I_MEDKIT };
    int n = G.cab_n ? 14 : 12;
    for (int i = 0; i < n; i++) {
        int type = G.cab_n ? ex[i] : (int[]){ I_MEDKIT, I_MEDKIT, I_MEDKIT, I_BATTERY, I_BATTERY, I_AXE, I_BAT, I_KNIFE, I_MEDKIT, I_BATTERY, I_SLEDGE, I_PITCHFORK }[i];
        int cab = (G.cab_n && i < 6) ? rnd(G.cab_n) : -1;
        if (find_spot(cab, &x, &y)) add_item(type, x, y);
    }
    if (G.mode != M_HUNT) {
        static const int col[] = { I_LOCKET, I_VHS, I_TROPHY, I_MASK };
        for (int i = 0; i < 3; i++) if (find_spot(-1, &x, &y)) add_item(col[(i + G.stage) % 4], x, y);
    }
}

/* ----------------------------------------------------------- inicio */
void setup_counselor(Actor *p, int skin)
{
    if (skin < SK_TOMMY || skin > SK_LUCAS) skin = SK_TOMMY;
    p->skin = skin; p->maxhp = SKI[skin].maxhp; p->spd = SKI[skin].spd; p->weapon = SKI[skin].weapon;
    p->hp = p->maxhp;
}

static int boss_half;
void game_start(int mode, int stage, int skin)
{
    int keep_sel = G.char_sel, keep_mp = G.mp_map;
    memset(&G, 0, sizeof G);
    G.char_sel = keep_sel; G.mp_map = keep_mp;
    G.mode = mode; G.stage = stage;
    g_jlook = mode == M_STORY ? (stage == 0 ? JL_PAMELA : stage == 1 ? JL_SACK : JL_CLASSIC) : (mode == M_HUNT ? g_hunt_look : 0);
    boss_half = 0;
    G.seed = (mode == M_HUNT) ? (int)(rnd32() % 9999) + 1 : (mode == M_STORY ? 13 + stage * 7 : G.mp_map);
    G.battery_x100 = 10000; G.stamina_x100 = 10000; G.flash_on = 1; G.pl = 0;
    map_gen(stage, G.seed);
    G.exit_x = (stage == 2) ? -999 : G.exit_x;
    G.weapons = 1 << W_FIST;
    rnd_seed(G.seed * 17 + 1);
    if (mode == M_STORY) {
        G.obj_need = stage < 2 ? 3 : 0;
        place_items(G.obj_need);
        Actor *p = new_actor(A_PLAYER, skin, G.spawn_x, G.spawn_y);
        setup_counselor(p, skin);
        G.weapons |= 1 << p->weapon;
        Actor *j = new_actor(A_JASON, SK_JASON, G.jx, G.jy);
        j->hp = j->maxhp = stage == 2 ? 36 : 999; G.jason_idx = G.na - 1;
        j->state = stage == 2 ? 1 : 0; j->gx = -1;
        if (stage < 2) for (int i = 0; i < 3 - stage; i++) {
            int x, y;
            if (find_spot(G.cab_n ? rnd(G.cab_n) : -1, &x, &y)) {
                Actor *c = new_actor(A_CAMPER, NPC_SKIN[(stage * 3 + i * 4) % N_NPC], x * TS + 8, y * TS + 14);
                c->state = 99; /* cativo */
            }
        }
        G.time_left = 0;
        G.is_jason_player = 0;
        if (stage == 2) say("DERROTE O JASON!");
    } else if (mode == M_HUNT) {
        place_items(0);
        G.ni = 0;
        Actor *p = new_actor(A_PLAYER, SK_JASON, G.spawn_x, G.spawn_y);
        p->hp = p->maxhp = JL_HP[g_jlook]; p->spd = JL_SPD[g_jlook]; G.jason_idx = 0; G.is_jason_player = 1;
        G.total_campers = 7;
        for (int i = 0; i < G.total_campers; i++) {
            int x, y, tries = 0;
            do { x = 3 + rnd(map_w - 6); y = 3 + rnd(map_h - 6); tries++; }
            while (tries < 300 && (tile_blocked(x, y) || !map_reach(x, y) || abs(x * TS - G.spawn_x) + abs(y * TS - G.spawn_y) < 240));
            Actor *c = new_actor(A_CAMPER, NPC_SKIN[(i * 3 + stage) % N_NPC], x * TS + 8, y * TS + 14);
            c->maxhp = c->hp = 3 + (i % 3 == 2); c->armed = (i % 2 == 0); c->spd = 0.95f; c->state = 0;
        }
        G.time_left = 60 * 60 * 4;
    } else {
        place_items(0);
        G.is_jason_player = 0;
    }
    G.msg_t = 0;
    if (mode == M_STORY) {
        static const char *intro[3] = { "ENCONTRE 3 CHAVES", "ENCONTRE 3 GALÕES DE GÁS", "" };
        if (intro[stage][0]) say(intro[stage]);
    }
    music(stage == 2 && mode == M_STORY ? SONG_BOSS : SONG_STAGE);
}

/* ----------------------------------------------------------- IA do Jason */
static void jason_ai(Actor *j, Actor *p)
{
    int boss = G.stage == 2 && G.mode == M_STORY;
    if (j->stun > 0) { j->stun--; move_actor(j, j->kx, j->ky); j->kx *= 0.8f; j->ky *= 0.8f; return; }
    if (j->hurt_t > 0) j->hurt_t--;
    if (j->atk_cd > 0) j->atk_cd--;
    float d = p->alive ? dist(j, p) : 9999;
    float spd_base = boss ? (j->hp * 2 < j->maxhp ? 1.12f : 0.95f) : (G.stage == 0 ? 0.74f : 0.88f);
    float sight = boss ? 9999 : (G.flash_on ? 150.f : 95.f);
    if (G.stage == 1) sight += 20;
    j->moving = 0;
    if (j->state == 2) { /* ataque preparado */
        j->st_t--; j->dir = dir_from(p->x - j->x, p->y - j->y, j->dir);
        if (j->st_t <= 0) {
            sfx(SFX_SLASH);
            if (p->alive && dist(j, p) < 30) game_hurt(p, 1, j->x, j->y);
            j->atk_cd = boss ? 50 : 70; j->state = 1; j->st_t = 0;
        }
        return;
    }
    if (j->state == 3) { /* investida */
        j->st_t--;
        float vx = p->x - j->x, vy = p->y - j->y, l = sqrtf(vx * vx + vy * vy) + 0.01f;
        if (j->st_t > 6) { move_actor(j, j->kx, j->ky); j->moving = 1; }
        (void)vx; (void)vy; (void)l;
        if (j->st_t <= 0) { j->state = 1; j->atk_cd = 80; }
        if (p->alive && dist(j, p) < 22) { j->state = 2; j->st_t = 8; }
        return;
    }
    if (d < sight && p->alive) { if (j->state == 0) { j->state = 1; sfx(SFX_KIKI); } j->st_t = 0; }
    if (j->state == 1) {
        if (d > sight * 1.6f && !boss) { if (++j->st_t > 300) { j->state = 0; j->gx = -1; } }
        if (!p->alive) { j->state = 0; return; }
        if (d < 26 && j->atk_cd <= 0) { j->state = 2; j->st_t = boss ? 16 : 22; return; }
        if (boss && d > 60 && d < 130 && j->atk_cd <= 0 && rnd(60) == 0) {
            float vx = p->x - j->x, vy = p->y - j->y, l = sqrtf(vx * vx + vy * vy) + 0.01f;
            j->kx = vx / l * 2.6f; j->ky = vy / l * 2.6f; j->state = 3; j->st_t = 24; j->dir = dir_from(vx, vy, j->dir); return;
        }
        j->moving = 1;
        if (d < 60) {
            float vx = p->x - j->x, vy = p->y - j->y, l = sqrtf(vx * vx + vy * vy) + 0.01f;
            j->dir = dir_from(vx, vy, j->dir);
            if (!move_actor(j, vx / l * spd_base, vy / l * spd_base)) follow_field(j, fieldP, spd_base, 0);
        } else follow_field(j, fieldP, spd_base, 0);
    } else {
        /* patrulha */
        float spd = 0.5f;
        int tx = (int)(j->x / TS), ty = (int)((j->y - 1) / TS);
        if (j->gx < 0 || (abs(tx - j->gx) + abs(ty - j->gy) < 2) || ++j->st_t > 900) {
            for (int k = 0; k < 100; k++) {
                int gx = 3 + rnd(map_w - 6), gy = 3 + rnd(map_h - 6);
                if (!tile_blocked(gx, gy) && map[gy][gx] != T_DOCK) { j->gx = gx; j->gy = gy; break; }
            }
            bfs(fieldJ, j->gx, j->gy); j->st_t = 0;
        }
        j->moving = follow_field(j, fieldJ, spd, 0);
        if (!j->moving && ++j->st_t > 40) { j->gx = -1; }
    }
}

/* ----------------------------------------------------------- IA dos campistas (modo cacada) */
static void camper_ai(Actor *c, Actor *p)
{
    if (c->hurt_t > 0) c->hurt_t--;
    if (c->flash > 0) c->flash--;
    if (c->atk_cd > 0) c->atk_cd--;
    if (c->stun > 0) { c->stun--; move_actor(c, c->kx, c->ky); c->kx *= 0.8f; c->ky *= 0.8f; return; }
    c->moving = 0;
    float d = p->alive ? dist(c, p) : 9999;
    if (c->state == 2) { /* ataque do campista */
        if (--c->st_t <= 0) { if (dist(c, p) < 26 && p->alive) game_hurt(p, 2, c->x, c->y); c->state = 0; c->atk_cd = 70; sfx(SFX_SLASH); }
        return;
    }
    if (d < 110) {
        float spd = c->spd * 1.12f;
        int tx = (int)(c->x / TS), ty = (int)((c->y - 1) / TS);
        int here = (tx >= 0 && ty >= 0 && tx < map_w && ty < map_h) ? fieldP[ty][tx] : 0;
        int moved = follow_field(c, fieldP, spd, 1);
        c->moving = moved;
        if (!moved || (here < 3)) {
            /* encurralado: luta se armado */
            if (c->armed && d < 24 && c->atk_cd <= 0) { c->state = 2; c->st_t = 16; c->dir = dir_from(p->x - c->x, p->y - c->y, c->dir); }
        }
    } else {
        if (--c->st_t <= 0) { c->st_t = 40 + rnd(80); c->tx = (rnd(3) - 1) * 0.45f; c->ty = (rnd(3) - 1) * 0.45f; }
        if (c->tx != 0 || c->ty != 0) { c->dir = dir_from(c->tx, c->ty, c->dir); c->moving = move_actor(c, c->tx, c->ty); }
    }
}

/* ----------------------------------------------------------- atualizacao */
static void update_player(Actor *p, const Input *in)
{
    if (!p->alive) return;
    if (p->hurt_t > 0) p->hurt_t--;
    if (p->flash > 0) p->flash--;
    if (p->atk_cd > 0) p->atk_cd--;
    float ix = 0, iy = 0;
    if (in->held & BTN_LEFT) ix -= 1;
    if (in->held & BTN_RIGHT) ix += 1;
    if (in->held & BTN_UP) iy -= 1;
    if (in->held & BTN_DOWN) iy += 1;
    if (abs(in->ax) > 28) ix = in->ax / 100.0f;
    if (abs(in->ay) > 28) iy = in->ay / 100.0f;
    if (G.mode == M_MP && G.is_jason_player && G.frame < 300) { ix = iy = 0; }
    float l = sqrtf(ix * ix + iy * iy);
    if (l > 1) { ix /= l; iy /= l; }
    int sprint = 0;
    if (l > 0.1f && (in->held & BTN_O) && G.stamina_x100 > 200) sprint = 1;
    float spd = p->spd * (sprint ? (p->skin == SK_JASON ? 1.7f : 1.6f) : 1.0f);
    if (sprint) G.stamina_x100 -= (SKI[p->skin].perk & PK_SPRINT) ? 28 : 42; else if (G.stamina_x100 < 10000) G.stamina_x100 += (l > 0.1f ? 18 : 40);
    if (G.stamina_x100 < 0) G.stamina_x100 = 0;
    p->moving = 0;
    if (p->atk_t > 0) { p->atk_t--; spd *= 0.35f; }
    if (l > 0.1f) {
        p->moving = move_actor(p, ix * spd, iy * spd);
        if (p->atk_t <= 0) p->dir = dir_from(ix, iy, p->dir);
        else if (!p->moving) move_actor(p, 0, 0);
    }
    move_actor(p, p->kx, p->ky); p->kx *= 0.8f; p->ky *= 0.8f;
    if (p->moving) p->anim += sprint ? 2 : 1;
    /* ataque */
    if ((in->pressed & BTN_X) && p->atk_cd <= 0) {
        p->atk_t = 16; p->atk_cd = p->skin == SK_JASON ? 22 : W_CD[p->weapon]; sfx(SFX_SLASH);
    }
    if (p->atk_t == 9) player_attack(p);
    /* lanterna / medkit / arma */
    if (p->skin != SK_JASON) {
        if (in->pressed & BTN_TRI) { G.flash_on = !G.flash_on; sfx(SFX_CLICK); }
        if (G.flash_on) { G.battery_x100 -= (SKI[p->skin].perk & PK_BATT) ? 3 : 5; if (G.battery_x100 <= 0) { G.battery_x100 = 0; G.flash_on = 0; say("BATERIA ACABOU!"); } }
        if ((in->pressed & BTN_SQ) && G.medkits > 0 && p->hp < p->maxhp) { G.medkits--; p->hp += (SKI[p->skin].perk & PK_HEAL) ? 3 : 2; if (p->hp > p->maxhp) p->hp = p->maxhp; sfx(SFX_HEAL); say("CURATIVO USADO"); }
        int dsel = ((in->pressed & BTN_R) ? 1 : 0) - ((in->pressed & BTN_L) ? 1 : 0);
        if (dsel) {
            for (int k = 1; k <= W_N; k++) {
                int w = ((p->weapon + dsel * k) % W_N + W_N) % W_N;
                if (G.weapons & (1 << w)) { p->weapon = w; sfx(SFX_CLICK); break; }
            }
        }
    }
}

static void pickups(Actor *p)
{
    if (G.mode == M_HUNT || p->skin == SK_JASON) return;
    for (int i = 0; i < G.ni; i++) {
        Item *it = &G.it[i];
        if (!it->active) continue;
        float dx = it->x - p->x, dy = it->y - (p->y - 6);
        if (dx * dx + dy * dy > 13 * 13) continue;
        char b[40];
        switch (it->type) {
        case I_KEY: case I_GAS: case I_FUSE:
            G.obj_have++; G.score += 100; {
                static const char *kl[2][3] = { { "CHAVE 1/3: ELA ESTÁ AQUI", "CHAVE 2/3: CORRA, CORRA!", "CHAVE 3/3: VÁ AO CARRO" },
                                                { "GÁS 1/3: CHEIRO DE MORTE", "GÁS 2/3: ELE ESTÁ PERTO", "GÁS 3/3: VÁ AO BARCO" } };
                if (G.mode == M_STORY && G.stage < 2 && G.obj_have >= 1 && G.obj_have <= 3) strcpy(b, kl[G.stage][G.obj_have - 1]);
                else sprintf(b, "%s %d/%d", it->type == I_KEY ? "CHAVE" : "GÁS", G.obj_have, G.obj_need);
            } say(b); sfx(SFX_PICK); break;
        case I_BATTERY: G.battery_x100 += 5000; if (G.battery_x100 > 10000) G.battery_x100 = 10000; say("BATERIA +50%"); sfx(SFX_PICK); break;
        case I_MEDKIT: if (G.medkits >= 3) continue; G.medkits++; say("CURATIVO (QUADRADO)"); sfx(SFX_PICK); break;
        case I_KNIFE: G.weapons |= 1 << W_KNIFE; if (p->weapon < W_KNIFE) p->weapon = W_KNIFE; say("FACA!"); sfx(SFX_PICK); break;
        case I_AXE: G.weapons |= 1 << W_AXE; p->weapon = W_AXE; say("MACHADO!"); sfx(SFX_PICK); break;
        case I_BAT: G.weapons |= 1 << W_BAT; if (p->weapon == W_FIST) p->weapon = W_BAT; say("TACO!"); sfx(SFX_PICK); break;
        case I_CROWBAR: G.weapons |= 1 << W_CROWBAR; if (p->weapon == W_FIST) p->weapon = W_CROWBAR; say("PÉ DE CABRA!"); sfx(SFX_PICK); break;
        case I_PITCHFORK: G.weapons |= 1 << W_PITCHFORK; if (p->weapon == W_FIST) p->weapon = W_PITCHFORK; say("FORCADO! ALCANCE LONGO"); sfx(SFX_PICK); break;
        case I_SLEDGE: G.weapons |= 1 << W_SLEDGE; if (p->weapon == W_FIST) p->weapon = W_SLEDGE; say("MARRETA! LENTA E FORTE"); sfx(SFX_PICK); break;
        case I_LOCKET: G.score += 250; say("MEDALHÃO DA PAMELA +250"); sfx(SFX_PICK); break;
        case I_VHS: G.score += 250; say("FITA VHS +250"); sfx(SFX_PICK); break;
        case I_TROPHY: G.score += 400; say("TROFÉU DO ACAMPAMENTO +400"); sfx(SFX_PICK); break;
        case I_MASK: G.score += 300; say("MÁSCARA DE GOLEIRO +300"); sfx(SFX_PICK); break;
        }
        it->active = 0;
    }
}

void game_update(const Input *in)
{
    G.frame++;
    Actor *p = &G.a[G.pl];
    if (G.msg_t > 0) G.msg_t--;
    if (G.shake > 0) G.shake--;
    if (in->pressed & BTN_SEL) G.show_map = !G.show_map;

    if (G.mode == M_STORY || G.mode == M_HUNT) {
        if (G.frame - fieldP_t > 10) { bfs(fieldP, (int)(p->x / TS), (int)((p->y - 1) / TS)); fieldP_t = G.frame; }
    }
    update_player(p, in);
    pickups(p);
    G.chase = 0;
    float nearest = 9999;
    for (int i = 0; i < G.na; i++) {
        Actor *a = &G.a[i];
        if (a == p || a->kind == A_NONE) continue;
        if (a->flash > 0 && a->kind != A_CAMPER && a->kind != A_JASON) a->flash--;
        if (!a->alive) { a->dead_t++; continue; }
        if (a->kind == A_JASON) {
            jason_ai(a, p);
            if (G.mode == M_STORY && G.stage == 2 && !boss_half && a->hp * 2 < a->maxhp) { boss_half = 1; say("ELE NÃO SENTE DOR!"); G.shake = 20; sfx(SFX_THUNDER); }
            if (a->flash > 0) a->flash--;
            float d = p->alive ? dist(a, p) : 9999;
            if (d < nearest) nearest = d;
            if (a->state == 1 || a->state == 2 || a->state == 3) G.chase = 1;
            if (a->moving) a->anim++;
        } else if (a->kind == A_CAMPER) {
            if (a->state == 99) {
                a->anim++;
                if (G.a[G.pl].alive && dist(a, p) < 16) {
                    a->alive = 0; a->kind = A_NONE; G.rescued++; G.score += 300;
                    p->hp += (SKI[p->skin].perk & PK_RESCUE) ? 2 : 1; if (p->hp > p->maxhp) p->hp = p->maxhp;
                    { char nb[40]; sprintf(nb, "%s SALV%s! +1", SKIN_NAME[a->skin], SKI[a->skin].male ? "O" : "A"); say(nb); } sfx(SFX_HEAL);
                }
            } else { camper_ai(a, p); if (a->moving) a->anim++; }
        } else if (a->kind == A_REMOTE) {
            float dx = a->tx - a->x, dy = a->ty - a->y;
            if (fabsf(dx) + fabsf(dy) > 80) { a->x = a->tx; a->y = a->ty; }
            else { a->x += dx * 0.3f; a->y += dy * 0.3f; }
            if (a->hurt_t > 0) a->hurt_t--;
            if (a->atk_t > 0) a->atk_t--;
            if (a->moving) a->anim++;
            if (a->skin == SK_JASON && p->alive) { float d = dist(a, p); if (d < nearest) nearest = d; if (d < 90) G.chase = 1; }
        }
    }
    /* efeitos sonoros de proximidade */
    if (p->skin != SK_JASON && nearest < 110 && p->alive) {
        if (G.frame % (nearest < 60 ? 28 : 50) == 0) sfx(SFX_HEART);
        if (G.frame % 170 == 0 && G.mode == M_STORY) sfx(SFX_KIKI);
    }
    if (G.stage != 2 || G.mode != M_STORY) music(G.mode == M_MP && !G.is_jason_player ? (G.chase ? SONG_CHASE : SONG_STAGE) : (G.chase ? SONG_CHASE : SONG_STAGE));

    if (G.mode == M_MP) { mp_game_tick(); goto camera; }

    /* regras de vitoria / derrota */
    if (G.mode == M_STORY) {
        Actor *j = &G.a[G.jason_idx];
        if (!p->alive) { if (++G.over_t > 100) G.result = 2; }
        else if (G.stage == 2) { if (!j->alive && ++G.clear_t > 120) { G.score += 3000; G.result = 1; } }
        else if (G.obj_need > 0 && G.obj_have >= G.obj_need) {
            float dx = G.exit_x - p->x, dy = G.exit_y - (p->y - 8);
            if (G.frame % 90 == 0 && G.msg_t == 0) say(G.stage == 0 ? "VÁ ATÉ O CARRO!" : "VÁ ATÉ O BARCO!");
            if (dx * dx + dy * dy < 30 * 30) { sfx(SFX_ESCAPE); G.score += 1000; G.result = 1; }
        } else if (G.obj_need > 0) {
            float dx = G.exit_x - p->x, dy = G.exit_y - (p->y - 8);
            if (dx * dx + dy * dy < 30 * 30 && G.frame % 120 == 0) say("FALTAM ITENS!");
        }
    } else if (G.mode == M_HUNT) {
        G.time_left--;
        if (!p->alive) { if (++G.over_t > 100) G.result = 2; }
        else if (G.kills >= G.total_campers) { G.score += G.time_left / 6; if (++G.clear_t > 60) G.result = 1; }
        else if (G.time_left <= 0) G.result = 2;
    }
camera:
    {
        float tx = p->x - SW / 2, ty = p->y - 10 - SH / 2;
        if (G.frame < 2) { G.camx = tx; G.camy = ty; }
        G.camx += (tx - G.camx) * 0.2f; G.camy += (ty - G.camy) * 0.2f;
        if (G.camx < 0) G.camx = 0;
        if (G.camy < 0) G.camy = 0;
        if (G.camx > map_w * TS - SW) G.camx = (float)(map_w * TS - SW);
        if (G.camy > map_h * TS - SH) G.camy = (float)(map_h * TS - SH);
    }
}

/* ----------------------------------------------------------- desenho */
static void draw_heart(int x, int y, int full)
{
    static const u8 h[6] = { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 };
    u16 c = full ? C_RED : C_DGRY;
    for (int j = 0; j < 6; j++) for (int i = 0; i < 7; i++) if (h[j] & (0x40 >> i)) pix(x + i, y + j, c);
    if (full) { pix(x + 1, y + 1, rgb(255, 150, 140)); }
}
static void bar(int x, int y, int w, int v, int vmax, u16 col)
{
    rectf(x - 1, y - 1, w + 2, 5, 0);
    rectf(x, y, w, 3, C_DGRY);
    rectf(x, y, w * v / (vmax ? vmax : 1), 3, col);
}

static void draw_slash(const Actor *a, int sx, int sy)
{
    if (a->atk_t <= 0 || a->atk_t > 12) return;
    int ph = 12 - a->atk_t;              /* 0..11 */
    int cx = sx, cy = sy - 8, rr = 14 + (a->skin == SK_JASON ? 6 : 0);
    u16 col = a->skin == SK_JASON ? rgb(255, 255, 255) : rgb(230, 240, 255);
    for (int k = 0; k < 9; k++) {
        float ang = -1.1f + (ph / 11.0f) * 2.2f + (k - 8) * 0.07f;   /* rastro */
        float bx, by;
        switch (a->dir) {
        case D_DOWN:  bx = sinf(ang); by = cosf(ang); break;
        case D_UP:    bx = -sinf(ang); by = -cosf(ang); break;
        case D_LEFT:  bx = -cosf(ang); by = sinf(ang); break;
        default:      bx = cosf(ang); by = sinf(ang); break;
        }
        if (a->dir == D_RIGHT) by = -sinf(ang);
        int px = cx + (int)(bx * rr), py = cy + (int)(by * rr);
        pix(px, py, col); if (k > 4) pix(px + 1, py, col);
    }
}

static int cmp_y(const void *a, const void *b)
{
    float ya = (*(Actor *const *)a)->y, yb = (*(Actor *const *)b)->y;
    return ya < yb ? -1 : ya > yb ? 1 : 0;
}

static void draw_actor(const Actor *a, int ox, int oy)
{
    int sx = (int)a->x - ox, sy = (int)a->y - oy;
    if (sx < -30 || sx > SW + 30 || sy < -10 || sy > SH + 50) return;
    static const int seq[4] = { 0, 1, 0, 2 };
    int flip = 0, phase = a->moving ? (a->anim / 6) & 3 : 0, fr = a->moving ? seq[phase] : 0;
    if (a->state == 99) fr = (a->anim / 14) & 1;
    const Spr *s = spr_get(a->skin, a->dir, fr, &flip);
    int is_atk = 0;
    if (a->skin == SK_JASON && (a->state == 2 || a->atk_t > 3 || a->state == 3)) {
        int use = 0, af = 0;
        if (a->kind != A_PLAYER || a->atk_t > 3) use = 1;
        if (a->state == 2 && a->st_t > 4) use = 1;
        if (use) {
            s = spr_jatk(a->dir, &af); flip = af; is_atk = 1;
            if (a->kind == A_JASON && G.mode == M_STORY && G.stage == 2 && boss_half && g_jlook == JL_CLASSIC && a->dir == D_DOWN) { s = spr_named("jx_rage"); flip = 0; }
        }
    } else if (a->skin != SK_JASON && a->atk_t > 3 && a->alive) {
        int pf; const Spr *ps = spr_patk(a->skin, a->dir, &pf);
        if (ps) { s = ps; flip = pf; is_atk = 1; }
    }
    if (a->skin == SK_JASON && a->kind == A_JASON && a->alive && a->stun > 6 && g_jlook == JL_CLASSIC) { s = spr_named("jx_flinch"); flip = 0; }
    if (!a->alive) {
        if (a->dead_t < 240 || a->kind == A_REMOTE) {
            rectf(sx - 6, sy - 3, 12, 3, rgb(40, 0, 0));
            if (a->skin == SK_JASON && g_jlook == JL_CLASSIC) { const Spr *d = spr_named(a->dead_t < 14 ? "jx_kneel" : "jx_dead"); blit(d, sx - d->w / 2, sy - d->h + 2, 0); }
            else blit_rot(s, sx, sy);
        }
        return;
    }
    rectf(sx - 5, sy - 2, 10, 3, rgb(8, 24, 10));
    if (a->hurt_t > 0 && a->kind != A_JASON && (a->hurt_t / 3) & 1) return;   /* piscar */
    int fl = a->flash > 0 ? ((a->flash & 2) ? 1 : 2) : 0;
    if (a->state == 99) phase = (a->anim / 14) & 1;
    if (is_atk) blit_walk(s, sx - s->w / 2, sy - s->h + 2, flip, 0, fl);
    else blit_walk(s, sx - s->w / 2, sy - s->h + 2, flip, phase, fl);
    draw_slash(a, sx, sy);
    if (a->state == 2 && a->kind != A_PLAYER && a->st_t > 6) { rectf(sx - 1, sy - s->h - 6, 2, 4, C_RED); rectf(sx - 1, sy - s->h - 1, 2, 1, C_RED); }
    if (a->state == 99 && (G.frame / 20) & 1) text(sx - 4, sy - s->h - 10, "!", C_YEL);
}

static void draw_minimap(const Actor *p)
{
    int ox = SW - map_w - 4, oy = 4;
    rectf(ox - 1, oy - 1, map_w + 2, map_h + 2, 0);
    for (int y = 0; y < map_h; y++) for (int x = 0; x < map_w; x++) {
        int t = map[y][x]; u16 c;
        switch (t) {
        case T_WATER0: case T_WATER1: c = rgb(30, 70, 170); break;
        case T_TREE: case T_PINE: case T_BUSH: c = rgb(20, 80, 30); break;
        case T_WALL: case T_WINDOW: case T_BRICK: c = rgb(150, 100, 50); break;
        case T_DIRT: case T_DOCK: case T_DOOR: c = rgb(190, 150, 90); break;
        case T_FLOOR: case T_FLOOR2: case T_CARPET: c = rgb(110, 70, 30); break;
        case T_GRASS: case T_GRASS2: case T_FLOWERS: case T_TALL: case T_LEAVES: case T_MUSH: c = rgb(40, 110, 50); break;
        case T_SAND: case T_COBBLE: c = rgb(200, 180, 120); break;
        case T_SHORE0: case T_SHORE1: c = rgb(30, 70, 170); break;
        case T_LAMP: c = rgb(255, 230, 120); break;
        case T_DEADTREE: case T_STUMP: case T_LOG: c = rgb(20, 80, 30); break;
        case T_TENT: case T_BARREL: case T_WELL: case T_SIGN: c = rgb(150, 100, 50); break;
        default: c = rgb(110, 110, 120);
        }
        pix(ox + x, oy + y, c);
    }
    if ((G.frame / 15) & 1) {
        pix(ox + (int)p->x / TS, oy + (int)p->y / TS, 0xFFFF);
        if (G.exit_x > 0 && G.obj_have >= G.obj_need) rectf(ox + G.exit_x / TS - 1, oy + G.exit_y / TS - 1, 3, 3, C_YEL);
    }
    if (G.mode == M_HUNT) for (int i = 0; i < G.na; i++) if (G.a[i].kind == A_CAMPER && G.a[i].alive && (G.frame / 15) & 1) pix(ox + (int)G.a[i].x / TS, oy + (int)G.a[i].y / TS, C_RED);
}


static unsigned hsh(unsigned a)
{
    a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16; return a;
}
static void blend_px(int x, int y, u16 c, int a)
{
    if ((unsigned)x >= SW || (unsigned)y >= SH) return;
    u16 p = fb[y * SW + x];
    int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
    int tr = (c >> 11) & 31, tg = (c >> 5) & 63, tb = c & 31;
    r = (r * (8 - a) + tr * a) >> 3; g = (g * (8 - a) + tg * a) >> 3; b = (b * (8 - a) + tb * a) >> 3;
    fb[y * SW + x] = (u16)((r << 11) | (g << 5) | b);
}
/* nevoa, vagalumes, folhas e chuva (so visual; nao usa o rnd do jogo) */
static void draw_weather(void)
{
    int st = G.stage, f = G.frame;
    if (G.mode == M_MP && st > 2) st = 0;
    if (st == 2 && G.mode == M_STORY) {
        /* chuva */
        for (int i = 0; i < 46; i++) {
            unsigned h = hsh(i * 977 + 5);
            int x = (int)((h % (SW + 40)) - (f * 2 + i * 3) % (SW + 40) + SW + 40) % (SW + 40) - 10;
            int y = (int)((h >> 8) % SH + f * (5 + (i & 3))) % SH;
            blend_px(x, y, rgb(170, 190, 240), 4); blend_px(x - 1, y + 2, rgb(170, 190, 240), 3); blend_px(x - 1, y + 3, rgb(170, 190, 240), 2);
        }
        /* nevoa baixa */
        for (int b = 0; b < 3; b++) {
            int by = SH - 22 - b * 34 + (int)(sinf(f * 0.01f + b * 2) * 6);
            int sh = (f / 3 + b * 50) & 255;
            for (int y = by - 8; y < by + 8; y++) {
                if ((unsigned)y >= SH) continue;
                int a = 2 - (abs(y - by) > 4);
                for (int x = ((y + b) & 1); x < SW; x += 2) {
                    int w = (int)(sinf((x + sh) * 0.04f + b) * 4);
                    if (abs(y - by + w) < 7) blend_px(x, y, rgb(150, 160, 190), a);
                }
            }
        }
    } else if (st == 1) {
        /* folhas caindo */
        for (int i = 0; i < 14; i++) {
            unsigned h = hsh(i * 313 + 9);
            int x = (int)((h % SW) + f / 2 + (int)(sinf(f * 0.05f + i) * 8)) % SW;
            int y = (int)((h >> 9) % SH + f * (1 + (i & 1)) / 2) % SH;
            u16 c = (i & 1) ? rgb(200, 110, 30) : rgb(150, 150, 40);
            blend_px(x, y, c, 8); blend_px(x + 1, y, c, 6);
        }
        /* nevoa rala */
        for (int b = 0; b < 2; b++) {
            int by = 34 + b * 60 + (int)(sinf(f * 0.008f + b * 3) * 10);
            for (int y = by - 7; y < by + 7; y++) {
                if ((unsigned)y >= SH) continue;
                for (int x = ((y + b) & 1); x < SW; x += 2)
                    if (sinf((x + f * 0.4f) * 0.05f + y * 0.1f + b) > 0.1f) blend_px(x, y, rgb(140, 160, 170), 1);
            }
        }
    }
    if (st < 2) {
        /* vagalumes */
        for (int i = 0; i < 12; i++) {
            unsigned h = hsh(i * 7919 + 3);
            int x = (int)(h % SW) + (int)(sinf(f * 0.021f + i * 1.7f) * 14);
            int y = (int)((h >> 10) % SH) + (int)(cosf(f * 0.017f + i) * 10);
            int ph = (f + i * 37) % 120;
            if (ph < 70) {
                blend_px(x, y, rgb(230, 255, 120), 8);
                if (ph > 15 && ph < 55) { blend_px(x + 1, y, rgb(200, 255, 80), 3); blend_px(x - 1, y, rgb(200, 255, 80), 3); blend_px(x, y + 1, rgb(200, 255, 80), 3); blend_px(x, y - 1, rgb(200, 255, 80), 3); }
            }
        }
    }
}

void game_draw(void)
{
    Actor *p = &G.a[G.pl];
    int ox = (int)G.camx, oy = (int)G.camy;
    if (G.shake > 0) { ox += (G.frame & 1) ? 2 : -2; oy += (G.frame & 2) ? 1 : -1; }
    int tx0 = ox / TS, ty0 = oy / TS;
    int anim = (G.frame / 24) & 1;
    int lampx[24], lampy[24], nlamp = 0;
    for (int ty = ty0; ty <= ty0 + SH / TS + 1; ty++) for (int tx = tx0; tx <= tx0 + SW / TS + 1; tx++) {
        int t = (tx < 0 || ty < 0 || tx >= map_w || ty >= map_h) ? T_TREE : map[ty][tx];
        if (t == T_WATER0) t = T_WATER0 + ((anim + tx + ty) & 1 ? 1 : 0);
        else if (t == T_SHORE0 || t == T_SHORE1) t = T_SHORE0 + ((anim + tx + ty) & 1);
        if (t == T_FIRE0) t = T_FIRE0 + (((G.frame / 6) + tx) & 1);
        tile_draw(t, tx * TS - ox, ty * TS - oy);
        if (t == T_LAMP && nlamp < 24) { lampx[nlamp] = tx * TS + 8 - ox; lampy[nlamp] = ty * TS + 4 - oy; nlamp++; }
    }
    /* itens */
    for (int i = 0; i < G.ni; i++) {
        Item *it = &G.it[i]; if (!it->active) continue;
        int sx = (int)it->x - ox - 8, sy = (int)it->y - oy - 12 + (int)(sinf((G.frame + i * 13) * 0.1f) * 1.5f);
        if (sx < -16 || sx > SW || sy < -16 || sy > SH) continue;
        rectf(sx + 4, sy + 13, 8, 2, rgb(10, 30, 12));
        item_draw(it->type, sx, sy);
        if (it->type <= I_GAS && ((G.frame / 10) & 3) == 0) { pix(sx + 2, sy + 2, 0xFFFF); pix(sx + 13, sy + 4, 0xFFFF); }
    }
    /* saida piscando */
    if (G.exit_x > 0 && G.obj_need > 0 && G.obj_have >= G.obj_need && ((G.frame / 12) & 1)) {
        int sx = G.exit_x - ox, sy = G.exit_y - oy;
        item_draw(I_STAR, sx - 8, sy - 26);
    }
    /* atores ordenados por y */
    Actor *order[MAXA]; int n = 0;
    for (int i = 0; i < G.na; i++) if (G.a[i].kind != A_NONE) order[n++] = &G.a[i];
    qsort(order, n, sizeof(Actor *), cmp_y);
    for (int i = 0; i < n; i++) draw_actor(order[i], ox, oy);

    /* iluminacao */
    int amb = (G.stage == 1 && G.mode != M_HUNT) ? 3 : 2;
    light_reset(amb);
    int psx = (int)p->x - ox, psy = (int)p->y - oy - 8;
    if (p->skin == SK_JASON) light_circle(psx, psy, 62);
    else {
        light_circle(psx, psy, 24);
        int ok = G.flash_on && !(G.battery_x100 < 1500 && rnd(7) == 0);
        if (G.chase && rnd(20) == 0) ok = 0;
        if (ok) light_cone(psx, psy, p->dir, 92);
    }
    for (int i = 0; i < G.fire_n; i++) light_circle(G.fire_x[i] * TS + 8 - ox, G.fire_y[i] * TS + 8 - oy, 48 + (int)(sinf(G.frame * 0.3f + i) * 2));
    if (G.mode == M_STORY && G.stage == 2) { Actor *j = &G.a[G.jason_idx]; if (j->alive) light_circle((int)j->x - ox, (int)j->y - oy - 8, 20); }
    if (G.exit_x > 0 && G.obj_have >= G.obj_need && G.obj_need > 0) light_circle(G.exit_x - ox, G.exit_y - oy, 26);
    for (int i = 0; i < nlamp; i++) light_circle(lampx[i], lampy[i], 30 + (int)(sinf(G.frame * 0.15f + i * 2) * 1.5f));
    light_apply();
    draw_weather();
    for (int i = 0; i < nlamp; i++) { pix(lampx[i], lampy[i] - 2, rgb(255, 240, 160)); pix(lampx[i] - 1, lampy[i] - 2, rgb(255, 220, 120)); }
    if (p->hurt_t > 38) tint_screen(rgb(255, 0, 0), 3);
    if (G.chase && (G.frame / 20) % 6 == 0 && G.mode != M_HUNT) tint_screen(rgb(120, 0, 0), 1);
    if (!p->alive) tint_screen(rgb(120, 0, 0), 4);

    /* HUD */
    int hy;
    if (p->maxhp > 12) { bar(4, 4, 56, p->hp, p->maxhp, C_RED); hy = 11; }
    else { for (int i = 0; i < p->maxhp; i++) draw_heart(4 + (i % 8) * 9, 4 + (i / 8) * 8, i < p->hp); hy = p->maxhp > 8 ? 20 : 13; }
    bar(4, hy, 40, G.stamina_x100, 10000, C_GRN);
    if (p->skin != SK_JASON) {
        bar(4, hy + 6, 40, G.battery_x100, 10000, G.flash_on ? C_YEL : C_GRY);
        if (G.medkits) { item_draw(I_MEDKIT, 3, hy + 9); char b[8]; sprintf(b, "x%d", G.medkits); text_sh(19, hy + 13, b, 0xFFFF); }
    }
    if (G.mode == M_STORY && G.obj_need > 0) {
        char b[16]; sprintf(b, "%d/%d", G.obj_have, G.obj_need);
        item_draw(G.stage == 0 ? I_KEY : I_GAS, SW - 52, 1); text_sh(SW - 36, 8, b, C_YEL);
    }
    if (p->skin != SK_JASON) {
        item_draw(W_ICON[p->weapon], SW - 20, SH - 20);
    }
    if (G.mode == M_HUNT) {
        int s = G.time_left / 60; char b[24]; sprintf(b, "%d:%02d", s / 60, s % 60);
        text_sh(SW / 2 - 16, 3, b, s < 30 ? C_RED : 0xFFFF);
        sprintf(b, "VÍTIMAS %d/%d", G.kills, G.total_campers); text_sh(SW / 2 - 44, 15, b, C_YEL);
    }
    if (G.mode == M_STORY && G.stage == 2) {
        Actor *j = &G.a[G.jason_idx];
        text_sh(SW / 2 - 20, 3, "JASON", C_RED);
        bar(SW / 2 - 40, 14, 80, j->hp, j->maxhp, C_RED);
    }
    if (G.mode == M_MP) mp_game_draw_hud();
    if (G.show_map) draw_minimap(p);
    if (G.msg_t > 0) text_c(SH - 14, G.msg, 0xFFFF);
}
