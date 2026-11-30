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
    { "COZINHEIRO", 4, 1, 0, 0, 1, "", "" }, { "DOUTORA", 4, 1, 0, 0, 0, "", "" }, { "MECÂNICO", 4, 1, 0, 0, 1, "", "" },
    { "XERIFE", 4, 1, 0, 0, 1, "", "" }, { "POLICIAL", 4, 1, 0, 0, 1, "", "" }, { "RALPH", 4, 1, 0, 0, 1, "", "" },
};
const char *SKIN_NAME[SK_N] = { "JASON", "TOMMY", "VANESSA", "DEBORAH", "REED", "AJ", "EDDIE", "CLAIRE", "ROXIE", "ARTHUR", "LUCAS",
    "CHAD", "JENNY", "NERD", "MARK", "SARAH", "CHAD", "JENNY", "NERD", "MARK", "SARAH",
    "COZINHEIRO", "DOUTORA", "MECÂNICO", "XERIFE", "POLICIAL", "RALPH" };
const char *JLOOK_NAME[JL_N] = { "CLÁSSICO", "PARTE 2", "PAMELA", "PARTE 3", "PARTE 6", "PARTE 8", "JASON X", "FREDDY VS", "REINÍCIO", "NES", "SEM MÁSCARA", "MORTO-VIVO" };
int g_hunt_look = 0;
int g_diff = 1;
const char *STAGE_NAME[N_STAGES] = { "ACAMPAMENTO", "FLORESTA SOMBRIA", "CELEIRO", "PORTO DE MANHATTAN", "CEMITÉRIO", "LABORATÓRIO" };
static const float DIFF_JSPD[3] = { 0.90f, 1.0f, 1.12f };
static const float STAGE_JSPD[N_STAGES] = { 0.74f, 0.88f, 0.90f, 0.94f, 0.95f, 1.0f };
static const int STORY_LOOK[N_STAGES] = { JL_PAMELA, JL_SACK, JL_PART3, JL_PART8, JL_PART6, JL_X };
static const int RUSH_LOOK[8] = { JL_SACK, JL_PART3, JL_PART6, JL_PART8, JL_FVJ, JL_REBOOT, JL_UNDEAD, JL_X };
static const int SURV_LOOK[8] = { JL_CLASSIC, JL_SACK, JL_PART3, JL_PART6, JL_PART8, JL_FVJ, JL_REBOOT, JL_UNMASK };
typedef struct { int skin; const char *name, *txt; int gift; } NpcInfo;
static const NpcInfo NPCS[N_STAGES] = {
    { SK_RALPH, "RALPH", "VOCÊS ESTÃO CONDENADOS! O LAGO GUARDA SANGUE. LEVE ISTO E CUIDADO COM A PAMELA!", I_BATTERY },
    { SK_COP, "POLICIAL", "A TURMA DA FLORESTA SUMIU. NÃO CORRA SEM MOTIVO E PROCURE O ALTAR NO BARRACO.", I_MEDKIT },
    { SK_CHEF, "COZINHEIRO", "ACHEI UMA MÁSCARA DE GOLEIRO NO CELEIRO. ELE VAI ATRÁS DELA. FUJA DE PICAPE!", I_HEART },
    { SK_MECHANIC, "MECÂNICO", "O BOTE SALVA-VIDAS ESTÁ NO FIM DO CAIS. O PORTO ESTÁ CHEIO DE ARMADILHAS!", I_BOOT },
    { SK_SHERIFF, "XERIFE", "TOMMY ENTERROU ELE, MAS O RAIO TROUXE DE VOLTA. ACABE COM ISSO DE UMA VEZ!", I_MEDKIT },
    { SK_DOCTOR, "DOUTORA", "ELE VIROU UM CIBORGUE E NÃO SENTE NADA. USE TUDO QUE TIVER E NÃO PARE DE ANDAR!", I_PACK },
};
/* vida / velocidade por forma (modo Caçada) */
static const int JL_HP[JL_N] = { 30, 34, 24, 30, 36, 30, 28, 32, 26, 30, 34, 38 };
static const float JL_SPD[JL_N] = { 0.88f, 0.84f, 0.96f, 0.90f, 0.82f, 0.90f, 0.95f, 0.86f, 0.98f, 0.90f, 0.84f, 0.80f };
static const int NPC_SKIN[N_NPC] = { SK_CHAD, SK_JENNY, SK_NERD, SK_MARK, SK_SARAH, SK_CHAD2, SK_JENNY2, SK_NERD2, SK_LEADER, SK_TOURIST };
const char *WEAPON_NAME[W_N] = { "PUNHOS", "FACA", "MACHADO", "TACO", "PÉ DE CABRA", "FORCADO", "MARRETA" };
static const int W_DMG[W_N] = { 1, 2, 4, 3, 2, 3, 5 };
static const int W_RANGE[W_N] = { 14, 17, 21, 19, 18, 25, 20 };
static const int W_CD[W_N] = { 20, 17, 40, 27, 13, 30, 46 };
static const int W_ICON[W_N] = { I_SKULL, I_KNIFE, I_AXE, I_BAT, I_CROWBAR, I_PITCHFORK, I_SLEDGE };

static s16 fieldP[MH][MW];   /* distancia ate o jogador / alvo */
static s16 fieldJ[MAXJ][MH][MW];   /* campo de patrulha de cada Jason */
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
    if (t->kind == A_CAMPER || t->kind == A_PLAYER) {      /* o Jason mais proximo faz a finalizacao */
        Actor *best = NULL; float bd = 50;
        for (int i = 0; i < G.na; i++) { Actor *j = &G.a[i]; if (j == t || !j->alive || j->skin != SK_JASON) continue; float d = dist(j, t); if (d < bd) { bd = d; best = j; } }
        if (best) best->fin_t = 72;
    }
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
        if (cab >= 0) { x = G.cabx[cab] + 1 + rnd(G.cabw[cab] - 2); y = G.caby[cab] + 1 + rnd(G.cabh[cab] - 2); int ft = map[y][x]; if (ft != T_FLOOR && ft != T_FLOOR2 && ft != T_CHECKER && ft != T_FLOOR3) continue; }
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
static int obj_item(void) { static const int t[4] = { I_KEY, I_GAS, I_FUSE, I_KEYCARD }; return t[G.stage >= 0 && G.stage < 4 ? G.stage : 0]; }
static int jboss(void) { return (G.mode == M_STORY && STAGE_IS_BOSS(G.stage)) || G.mode == M_RUSH; }

static void place_items(int objective)
{
    int x, y;
    rnd_seed(G.seed * 31 + 5);
    G.ni = 0;
    int objtype = obj_item();
    if (objective > 0 && G.cab_n > 0) {
        int used[12] = { 0 };
        for (int k = 0; k < objective; k++) {
            int c = rnd(G.cab_n), n = 0;
            while (used[c] && n++ < 30) c = rnd(G.cab_n);
            used[c] = 1;
            if (find_spot(c, &x, &y)) add_item(objtype, x, y);
        }
    }
    static const int ex[] = { I_BATTERY, I_BATTERY, I_MEDKIT, I_MEDKIT, I_KNIFE, I_AXE, I_BAT, I_BATTERY, I_MEDKIT, I_CROWBAR, I_PITCHFORK, I_SLEDGE, I_BATTERY, I_MEDKIT, I_BOOT, I_PACK };
    static const int ox[] = { I_MEDKIT, I_MEDKIT, I_MEDKIT, I_BATTERY, I_BATTERY, I_AXE, I_BAT, I_KNIFE, I_MEDKIT, I_BATTERY, I_SLEDGE, I_PITCHFORK, I_BOOT, I_PACK };
    int n = G.cab_n ? 16 : 14;
    for (int i = 0; i < n; i++) {
        int type = G.cab_n ? ex[i] : ox[i];
        int cab = (G.cab_n && i < 7) ? rnd(G.cab_n) : -1;
        if (find_spot(cab, &x, &y)) add_item(type, x, y);
    }
    if (G.mode == M_STORY && objective > 0) {
        if (find_spot(-1, &x, &y)) add_item(I_COMPASS, x, y);
        if (G.stage >= STG_BARN && find_spot(-1, &x, &y)) add_item(I_RADIO, x, y);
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
static int rush_hp(int r) { return 24 + 5 * r + (r == 7 ? 8 : 0); }
static float rush_spd(int r) { return 0.88f + 0.035f * r; }

static Actor *spawn_jason(int look, float x, float y, int hp, float spdf)
{
    int n = 0;
    for (int i = 0; i < G.na; i++) if (G.a[i].kind == A_JASON) n++;
    Actor *j = new_actor(A_JASON, SK_JASON, x, y);
    j->look = look; j->hp = j->maxhp = hp; j->spd = spdf; j->jid = n % MAXJ; j->state = 0; j->gx = -1;
    return j;
}
static void place_npc(int stage)
{
    int x, y;
    for (int k = 0; k < 60; k++) {
        if (!find_spot(-1, &x, &y)) break;
        float dx = x * TS - G.spawn_x, dy = y * TS - G.spawn_y;
        if (dx * dx + dy * dy > 70 * 70 && dx * dx + dy * dy < 230 * 230) {
            Actor *n = new_actor(A_CAMPER, NPCS[stage].skin, x * TS + 8, y * TS + 14);
            n->state = 98; n->hp = n->maxhp = 99; return;
        }
    }
    int tx = G.spawn_x / TS + 3, ty = G.spawn_y / TS - 1;
    if (!tile_blocked(tx, ty)) { Actor *n = new_actor(A_CAMPER, NPCS[stage].skin, tx * TS + 8, ty * TS + 14); n->state = 98; n->hp = n->maxhp = 99; }
}

void game_start(int mode, int stage, int skin)
{
    int keep_sel = G.char_sel, keep_mp = G.mp_map;
    memset(&G, 0, sizeof G);
    G.char_sel = keep_sel; G.mp_map = keep_mp;
    if (mode == M_RUSH) stage = STG_GRAVE;
    if (stage < 0 || stage >= N_STAGES) stage = 0;
    G.mode = mode; G.stage = stage;
    float dj = DIFF_JSPD[g_diff];
    g_jlook = mode == M_STORY ? STORY_LOOK[stage] : (mode == M_HUNT ? g_hunt_look : (mode == M_RUSH ? RUSH_LOOK[0] : 0));
    boss_half = 0;
    G.seed = (mode == M_HUNT || mode == M_SURVIVE) ? (int)(rnd32() % 9999) + 1 : (mode == M_STORY ? 13 + stage * 7 : (mode == M_RUSH ? 77 : G.mp_map));
    G.battery_x100 = 10000; G.stamina_x100 = 10000; G.flash_on = 1; G.pl = 0;
    map_gen(stage, G.seed);
    G.exit_x = STAGE_IS_BOSS(stage) ? -999 : G.exit_x;
    G.weapons = 1 << W_FIST;
    rnd_seed(G.seed * 17 + 1);
    if (mode == M_STORY) {
        int boss = STAGE_IS_BOSS(stage);
        G.obj_need = boss ? 0 : 3;
        place_items(G.obj_need);
        Actor *p = new_actor(A_PLAYER, skin, G.spawn_x, G.spawn_y);
        setup_counselor(p, skin);
        G.weapons |= 1 << p->weapon;
        Actor *j = spawn_jason(g_jlook, G.jx, G.jy, boss ? (stage == STG_GRAVE ? 44 : 64) : 999, dj);
        G.jason_idx = G.na - 1;
        j->state = boss ? 1 : 0;
        if (!boss) {
            static const int ncap[4] = { 3, 2, 2, 2 };
            for (int i = 0; i < ncap[stage]; i++) {
                int x, y;
                if (find_spot(G.cab_n ? rnd(G.cab_n) : -1, &x, &y)) {
                    Actor *c = new_actor(A_CAMPER, NPC_SKIN[(stage * 3 + i * 4) % N_NPC], x * TS + 8, y * TS + 14);
                    c->state = 99; /* cativo */
                }
            }
        }
        place_npc(stage);
        G.time_left = 0;
        G.is_jason_player = 0;
    } else if (mode == M_HUNT) {
        place_items(0);
        G.ni = 0;
        Actor *p = new_actor(A_PLAYER, SK_JASON, G.spawn_x, G.spawn_y);
        p->look = g_jlook;
        p->hp = p->maxhp = JL_HP[g_jlook]; p->spd = JL_SPD[g_jlook]; G.jason_idx = 0; G.is_jason_player = 1;
        G.total_campers = 7;
        for (int i = 0; i < G.total_campers; i++) {
            int x, y, tries = 0;
            do { x = 3 + rnd(map_w - 6); y = 3 + rnd(map_h - 6); tries++; }
            while (tries < 300 && (tile_blocked(x, y) || !map_reach(x, y) || abs(x * TS - G.spawn_x) + abs(y * TS - G.spawn_y) < 240));
            Actor *c = new_actor(A_CAMPER, NPC_SKIN[(i * 3 + stage) % N_NPC], x * TS + 8, y * TS + 14);
            c->maxhp = c->hp = 3 + (i % 3 == 2); c->armed = (i % 2 == 0); c->spd = 0.95f; c->state = 0;
        }
        G.time_left = 60 * 60 * (g_diff == 0 ? 5 : (g_diff == 1 ? 4 : 3));
    } else if (mode == M_SURVIVE) {
        place_items(0);
        Actor *p = new_actor(A_PLAYER, skin, G.spawn_x, G.spawn_y);
        setup_counselor(p, skin);
        G.weapons |= 1 << p->weapon;
        g_jlook = SURV_LOOK[rnd(8)];
        spawn_jason(g_jlook, G.jx, G.jy, 999, dj * 0.96f);
        G.jason_idx = G.na - 1;
        G.time_left = G.nrounds = 60 * 60 * (g_diff == 0 ? 4 : (g_diff == 1 ? 5 : 6));
        G.is_jason_player = 0;
        say("SOBREVIVA ATÉ O AMANHECER");
    } else if (mode == M_RUSH) {
        place_items(0);
        Actor *p = new_actor(A_PLAYER, skin, G.spawn_x, G.spawn_y);
        setup_counselor(p, skin);
        G.weapons |= 1 << p->weapon;
        Actor *j = spawn_jason(RUSH_LOOK[0], G.jx, G.jy, rush_hp(0), rush_spd(0) * dj);
        G.jason_idx = G.na - 1; j->state = 1;
        G.nrounds = 8; G.round = 0; G.is_jason_player = 0;
        say("ROUND 1: JASON PARTE 2");
    } else {
        place_items(0);
        G.is_jason_player = 0;
    }
    G.msg_t = 0;
    if (mode == M_STORY) {
        static const char *intro[N_STAGES] = { "ENCONTRE 3 CHAVES", "ENCONTRE 3 GALÕES DE GÁS", "ENCONTRE 3 FUSÍVEIS", "ENCONTRE 3 CARTÕES DE ACESSO", "DERROTE O JASON!", "DESTRUA O CIBORGUE!" };
        say(intro[stage]);
    }
    music(jboss() ? SONG_BOSS : SONG_STAGE);
}

/* ----------------------------------------------------------- IA do Jason */
static void jason_ai(Actor *j, Actor *p)
{
    int boss = jboss();
    s16 (*fj)[MW] = fieldJ[j->jid % MAXJ];
    if (j->fin_t > 30) { j->moving = 0; j->run = 0; return; }
    if (j->stun > 0) { j->stun--; move_actor(j, j->kx, j->ky); j->kx *= 0.8f; j->ky *= 0.8f; return; }
    if (j->hurt_t > 0) j->hurt_t--;
    if (j->atk_cd > 0) j->atk_cd--;
    float d = p->alive ? dist(j, p) : 9999;
    float base = boss ? (j->hp * 2 < j->maxhp ? 1.12f : 0.95f) : (G.mode == M_SURVIVE ? 0.86f : STAGE_JSPD[G.stage]);
    float spd_base = base * j->spd;
    float sight = boss ? 9999 : (G.flash_on ? 150.f : 95.f);
    if (G.stage == STG_FOREST) sight += 20;
    if (p->hidden && !boss) sight = 26;
    int dmg = g_diff == 2 ? 2 : 1;
    j->moving = 0; j->run = 0;
    if (j->state == 2) { /* ataque preparado */
        j->st_t--; j->dir = dir_from(p->x - j->x, p->y - j->y, j->dir);
        if (j->st_t <= 0) {
            sfx(SFX_SLASH);
            if (p->alive && dist(j, p) < 30) game_hurt(p, dmg, j->x, j->y);
            j->atk_cd = (boss ? 50 : 70) * (g_diff == 0 ? 13 : 10) / 10; j->state = 1; j->st_t = 0;
        }
        return;
    }
    if (j->state == 3) { /* investida */
        j->st_t--;
        if (j->st_t > 6) { move_actor(j, j->kx, j->ky); j->moving = 1; j->run = 1; }
        if (j->st_t <= 0) { j->state = 1; j->atk_cd = 80; }
        if (p->alive && dist(j, p) < 22) { j->state = 2; j->st_t = 8; }
        return;
    }
    if (d < sight && p->alive) { if (j->state == 0) { j->state = 1; sfx(SFX_KIKI); } j->st_t = 0; }
    if (j->state == 1) {
        if (d > sight * 1.6f && !boss) { j->st_t += p->hidden ? 6 : 1; if (j->st_t > 300) { j->state = 0; j->gx = -1; } }
        if (!p->alive) { j->state = 0; return; }
        if (d < 26 && j->atk_cd <= 0) { j->state = 2; j->st_t = boss ? 16 : 22; return; }
        if (boss && d > 60 && d < 130 && j->atk_cd <= 0 && rnd(60) == 0) {
            float vx = p->x - j->x, vy = p->y - j->y, l = sqrtf(vx * vx + vy * vy) + 0.01f;
            j->kx = vx / l * 2.6f; j->ky = vy / l * 2.6f; j->state = 3; j->st_t = 24; j->dir = dir_from(vx, vy, j->dir); return;
        }
        j->moving = 1; j->run = 1;
        if (d < 60) {
            float vx = p->x - j->x, vy = p->y - j->y, l = sqrtf(vx * vx + vy * vy) + 0.01f;
            j->dir = dir_from(vx, vy, j->dir);
            if (!move_actor(j, vx / l * spd_base, vy / l * spd_base)) follow_field(j, fieldP, spd_base, 0);
        } else follow_field(j, fieldP, spd_base, 0);
    } else {
        /* patrulha */
        float spd = 0.5f * (j->spd > 0 ? j->spd : 1.0f);
        int tx = (int)(j->x / TS), ty = (int)((j->y - 1) / TS);
        if (j->gx < 0 || (abs(tx - j->gx) + abs(ty - j->gy) < 2) || ++j->st_t > 900) {
            for (int k = 0; k < 100; k++) {
                int gx = 3 + rnd(map_w - 6), gy = 3 + rnd(map_h - 6);
                if (!tile_blocked(gx, gy) && map[gy][gx] != T_DOCK) { j->gx = gx; j->gy = gy; break; }
            }
            bfs(fj, j->gx, j->gy); j->st_t = 0;
        }
        j->moving = follow_field(j, fj, spd, 0);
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
    c->moving = 0; c->run = 0;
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
        c->moving = moved; c->run = moved;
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
    p->run = sprint;
    float spd = p->spd * (sprint ? (p->skin == SK_JASON ? 1.7f : 1.6f) : 1.0f);
    if (G.slow_t > 0) { G.slow_t--; spd *= 0.55f; }
    if (G.boots_t > 0) { G.boots_t--; spd *= 1.22f; }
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
    p->hidden = 0;
    if (p->skin != SK_JASON && !p->moving && p->atk_t <= 0) {
        int tx = (int)(p->x / TS), ty = (int)((p->y - 1) / TS);
        if (tx >= 0 && ty >= 0 && tx < map_w && ty < map_h && (map[ty][tx] == T_TALL || map[ty][tx] == T_FERN)) p->hidden = 1;
    }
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

static void trap_check(Actor *a)
{
    int tx = (int)(a->x / TS), ty = (int)((a->y - 3) / TS);
    if (tx < 0 || ty < 0 || tx >= map_w || ty >= map_h || map[ty][tx] != T_TRAP) return;
    if (a->kind != A_PLAYER && a->kind != A_JASON) return;
    map[ty][tx] = T_TRAPOPEN; sfx(SFX_HURT); G.shake = 10;
    if (a->kind == A_PLAYER) {
        if (a->skin == SK_JASON) { a->hurt_t = 0; game_hurt(a, 2, a->x, a->y + 1); G.slow_t = 120; say("ARMADILHA! -2"); }
        else { a->hurt_t = 0; game_hurt(a, 1, a->x, a->y + 1); G.slow_t = 150; G.traps_hit++; say("ARMADILHA! -1 VIDA"); }
    } else { a->stun = 150; a->hurt_t = 10; G.score += 150; say("JASON PEGO NA ARMADILHA!"); }
}

/* aplica o efeito de um item. devolve 0 se nao pegou (ex.: curativos cheios) */
static int apply_item(Actor *p, int type)
{
    char b[40];
    switch (type) {
    case I_KEY: case I_GAS: case I_FUSE: case I_KEYCARD:
        G.obj_have++; G.score += 100; {
            static const char *kl[2][3] = { { "CHAVE 1/3: ELA ESTÁ AQUI", "CHAVE 2/3: CORRA, CORRA!", "CHAVE 3/3: VÁ AO CARRO" },
                                            { "GÁS 1/3: CHEIRO DE MORTE", "GÁS 2/3: ELE ESTÁ PERTO", "GÁS 3/3: VÁ AO BARCO" } };
            if (G.mode == M_STORY && G.stage < 2 && G.obj_have >= 1 && G.obj_have <= 3) strcpy(b, kl[G.stage][G.obj_have - 1]);
            else sprintf(b, "%s %d/%d", type == I_KEY ? "CHAVE" : type == I_GAS ? "GÁS" : type == I_FUSE ? "FUSÍVEL" : "CARTÃO", G.obj_have, G.obj_need);
        } say(b); sfx(SFX_PICK); return 1;
    case I_BATTERY: G.battery_x100 += 5000; if (G.battery_x100 > 10000) G.battery_x100 = 10000; say("BATERIA +50%"); sfx(SFX_PICK); return 1;
    case I_MEDKIT: if (G.medkits >= (g_diff == 0 ? 5 : (g_diff == 1 ? 3 : 2))) return 0; G.medkits++; say("CURATIVO (QUADRADO)"); sfx(SFX_PICK); return 1;
    case I_HEART: p->hp += 2; if (p->hp > p->maxhp) p->hp = p->maxhp; say("VIDA +2"); sfx(SFX_HEAL); return 1;
    case I_KNIFE: G.weapons |= 1 << W_KNIFE; if (p->weapon < W_KNIFE) p->weapon = W_KNIFE; say("FACA!"); sfx(SFX_PICK); return 1;
    case I_AXE: G.weapons |= 1 << W_AXE; p->weapon = W_AXE; say("MACHADO!"); sfx(SFX_PICK); return 1;
    case I_BAT: G.weapons |= 1 << W_BAT; if (p->weapon == W_FIST) p->weapon = W_BAT; say("TACO!"); sfx(SFX_PICK); return 1;
    case I_CROWBAR: G.weapons |= 1 << W_CROWBAR; if (p->weapon == W_FIST) p->weapon = W_CROWBAR; say("PÉ DE CABRA!"); sfx(SFX_PICK); return 1;
    case I_PITCHFORK: G.weapons |= 1 << W_PITCHFORK; if (p->weapon == W_FIST) p->weapon = W_PITCHFORK; say("FORCADO! ALCANCE LONGO"); sfx(SFX_PICK); return 1;
    case I_SLEDGE: G.weapons |= 1 << W_SLEDGE; if (p->weapon == W_FIST) p->weapon = W_SLEDGE; say("MARRETA! LENTA E FORTE"); sfx(SFX_PICK); return 1;
    case I_LOCKET: G.score += 250; say("MEDALHÃO DA PAMELA +250"); sfx(SFX_PICK); return 1;
    case I_VHS: G.score += 250; say("FITA VHS +250"); sfx(SFX_PICK); return 1;
    case I_TROPHY: G.score += 400; say("TROFÉU DO ACAMPAMENTO +400"); sfx(SFX_PICK); return 1;
    case I_MASK: G.score += 300; say("MÁSCARA DE GOLEIRO +300"); sfx(SFX_PICK); return 1;
    case I_COMPASS: G.compass = 1; say("BÚSSOLA: SIGA A SETA"); sfx(SFX_PICK); return 1;
    case I_BOOT: G.stamina_x100 = 10000; G.boots_t = 900; say("BOTAS! MAIS RÁPIDO"); sfx(SFX_PICK); return 1;
    case I_PACK: if (G.medkits < 5) G.medkits++; G.battery_x100 += 3000; if (G.battery_x100 > 10000) G.battery_x100 = 10000; say("MOCHILA: CURATIVO E BATERIA"); sfx(SFX_PICK); return 1;
    case I_RADIO: G.radio_t = 1500; say("RÁDIO: JASON LOCALIZADO"); sfx(SFX_PICK); return 1;
    }
    return 1;
}

static void pickups(Actor *p)
{
    if (G.mode == M_HUNT || p->skin == SK_JASON) return;
    /* altar da Pamela (segredo) */
    if (!G.shrine) {
        int tx = (int)(p->x / TS), ty = (int)((p->y - 6) / TS);
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
            if (tx + dx >= 0 && ty + dy >= 0 && tx + dx < map_w && ty + dy < map_h && map[ty + dy][tx + dx] == T_SHRINE) {
                G.shrine = 1; G.score += 500; if (p->hp < p->maxhp) p->hp++;
                say("ALTAR DA PAMELA +500"); sfx(SFX_KIKI);
            }
    }
    for (int i = 0; i < G.ni; i++) {
        Item *it = &G.it[i];
        if (!it->active) continue;
        float dx = it->x - p->x, dy = it->y - (p->y - 6);
        if (dx * dx + dy * dy > 13 * 13) continue;
        if (!apply_item(p, it->type)) continue;
        it->active = 0;
    }
}

static void dlg_start(const char *name, const char *txt)
{
    strncpy(G.dlg_name, name, sizeof G.dlg_name - 1); G.dlg_name[sizeof G.dlg_name - 1] = 0;
    strncpy(G.dlg_txt, txt, sizeof G.dlg_txt - 1); G.dlg_txt[sizeof G.dlg_txt - 1] = 0;
    G.dlg_t = 480;
}
static void npc_update(Actor *a, Actor *p)
{
    if (a->armed || !p->alive || dist(a, p) > 28) return;
    a->armed = 1; G.npc_met++;
    const NpcInfo *n = &NPCS[G.stage < N_STAGES ? G.stage : 0];
    dlg_start(n->name, n->txt);
    apply_item(p, n->gift); G.score += 150; sfx(SFX_OK);
}

static void survive_spawn(void)
{
    static const int wl[3] = { JL_PART6, JL_X, JL_UNDEAD };
    Actor *p = &G.a[G.pl];
    float cx[3] = { (float)G.jx, (float)(map_w * TS - G.jx), (float)G.jx }, cy[3] = { (float)G.jy, (float)(map_h * TS - G.jy), (float)(map_h * TS - G.jy) };
    for (int k = 0; k < 3; k++) {
        float dx = cx[k] - p->x, dy = cy[k] - p->y;
        if (dx * dx + dy * dy < 170 * 170 || solid_at(cx[k], cy[k])) continue;
        spawn_jason(wl[G.wave % 3], cx[k], cy[k], 999, DIFF_JSPD[g_diff] * (0.9f + 0.05f * G.wave));
        G.wave++; say("OUTRO JASON CHEGOU!"); sfx(SFX_THUNDER); G.shake = 14; return;
    }
}
static void rush_round_start(void)
{
    Actor *j = &G.a[G.jason_idx], *p = &G.a[G.pl];
    int r = G.round;
    j->alive = 1; j->dead_t = 0; j->look = RUSH_LOOK[r]; g_jlook = j->look;
    j->hp = j->maxhp = rush_hp(r); j->spd = rush_spd(r) * DIFF_JSPD[g_diff];
    j->state = 1; j->stun = 0; j->atk_cd = 70; j->fin_t = 0; j->hurt_t = 0; j->x = (float)G.jx; j->y = (float)G.jy;
    boss_half = 0;
    (void)p;
    char b[40]; sprintf(b, "ROUND %d: %s", r + 1, JLOOK_NAME[j->look]); say(b); sfx(SFX_THUNDER); G.shake = 16;
}
static void rush_round_end(void)
{
    Actor *p = &G.a[G.pl];
    int x, y;
    G.score += 1000 + 300 * G.round; G.round++;
    if (G.round >= G.nrounds) { say("VOCÊ VENCEU TODOS!"); return; }
    G.rest_t = 360;
    p->hp += 2; if (p->hp > p->maxhp) p->hp = p->maxhp;
    G.battery_x100 = 10000; if (G.medkits < 3) G.medkits++;
    for (int k = 0; k < 2; k++) if (find_spot(-1, &x, &y)) add_item(k ? I_BATTERY : I_MEDKIT, x, y);
    say("ROUND CLEAR! RESPIRE...");
}

void game_update(const Input *in)
{
    G.frame++;
    Actor *p = &G.a[G.pl];
    if (p->fin_t > 0) p->fin_t--;
    if (G.dlg_t > 0) G.dlg_t--;
    if (G.radio_t > 0) G.radio_t--;
    if (G.msg_t > 0) G.msg_t--;
    if (G.shake > 0) G.shake--;
    if (in->pressed & BTN_SEL) G.show_map = !G.show_map;

    if (G.mode == M_STORY || G.mode == M_HUNT) {
        if (G.frame - fieldP_t > 10) { bfs(fieldP, (int)(p->x / TS), (int)((p->y - 1) / TS)); fieldP_t = G.frame; }
    }
    update_player(p, in);
    pickups(p);
    trap_check(p);
    G.chase = 0;
    float nearest = 9999;
    for (int i = 0; i < G.na; i++) {
        Actor *a = &G.a[i];
        if (a == p || a->kind == A_NONE) continue;
        if (a->flash > 0 && a->kind != A_CAMPER && a->kind != A_JASON) a->flash--;
        if (!a->alive) { a->dead_t++; continue; }
        if (a->kind == A_JASON) {
            jason_ai(a, p);
            trap_check(a);
            if (a->fin_t > 0) a->fin_t--;
            if (jboss() && !boss_half && a->alive && a->hp * 2 < a->maxhp) { boss_half = 1; say("ELE NÃO SENTE DOR!"); G.shake = 20; sfx(SFX_THUNDER); }
            if (a->flash > 0) a->flash--;
            float d = p->alive ? dist(a, p) : 9999;
            if (d < nearest) nearest = d;
            if (a->state == 1 || a->state == 2 || a->state == 3) G.chase = 1;
            if (a->moving) a->anim++;
        } else if (a->kind == A_CAMPER) {
            if (a->state == 98) { a->anim++; npc_update(a, p); }
            else if (a->state == 99) {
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
    if (!jboss()) music(G.mode == M_MP && !G.is_jason_player ? (G.chase ? SONG_CHASE : SONG_STAGE) : (G.chase ? SONG_CHASE : SONG_STAGE));

    if (G.mode == M_MP) { mp_game_tick(); goto camera; }

    /* regras de vitoria / derrota */
    if (G.mode == M_STORY) {
        Actor *j = &G.a[G.jason_idx];
        if (!p->alive) { if (++G.over_t > 100) G.result = 2; }
        else if (STAGE_IS_BOSS(G.stage)) { if (!j->alive && ++G.clear_t > 120) { G.score += G.stage == STG_JASONX ? 6000 : 3000; G.result = 1; } }
        else if (G.obj_need > 0 && G.obj_have >= G.obj_need) {
            static const char *go[4] = { "VÁ ATÉ O CARRO!", "VÁ ATÉ O BARCO!", "VÁ ATÉ A PICAPE!", "VÁ ATÉ O BOTE!" };
            float dx = G.exit_x - p->x, dy = G.exit_y - (p->y - 8);
            if (G.frame % 90 == 0 && G.msg_t == 0) say(go[G.stage < 4 ? G.stage : 0]);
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
    } else if (G.mode == M_SURVIVE) {
        G.time_left--;
        int el = G.nrounds - G.time_left;
        if (!p->alive) { if (++G.over_t > 100) G.result = 2; }
        else {
            if (G.frame % 60 == 0) G.score += 10;
            if (G.wave < 3 && el > (G.wave + 1) * 5400) survive_spawn();
            if (el > 0 && el % 1500 == 0) { int x, y; if (find_spot(-1, &x, &y)) { add_item((el / 1500) % 2 ? I_MEDKIT : I_BATTERY, x, y); say("SUPRIMENTOS NO MAPA"); } }
            if (G.time_left <= 0) { G.score += p->hp * 200 + G.nrounds / 6; G.result = 1; }
        }
    } else if (G.mode == M_RUSH) {
        Actor *j = &G.a[G.jason_idx];
        if (!p->alive) { if (++G.over_t > 100) G.result = 2; }
        else if (!j->alive) {
            if (G.rest_t == 0 && G.round < G.nrounds) rush_round_end();
            if (G.round >= G.nrounds) { if (++G.clear_t > 150) { G.score += 5000; G.result = 1; } }
            else if (G.rest_t > 0 && --G.rest_t == 0) rush_round_start();
        }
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

static void draw_actor_in(const Actor *a, int ox, int oy)
{
    int sx = (int)a->x - ox, sy = (int)a->y - oy;
    if (sx < -30 || sx > SW + 30 || sy < -10 || sy > SH + 50) return;
    static const int seq[4] = { 0, 1, 0, 2 };
    int flip = 0, phase = a->moving ? (a->anim / 6) & 3 : 0, fr = a->moving ? seq[phase] : 0;
    if (a->state == 99) fr = (a->anim / 14) & 1;
    const Spr *s = spr_get(a->skin, a->dir, fr, &flip);
    int is_atk = 0;
    if (a->state == 98) { s = spr_get(a->skin, D_DOWN, 0, &flip); phase = 0; }
    if (a->alive && a->run && a->moving && a->dir == D_DOWN && a->state != 2) {
        int rf; const Spr *rs = spr_run(a->skin, g_jlook, (a->anim / 3) & 7, &rf);
        if (rs) { s = rs; flip = rf; is_atk = 1; }
    }
    if (a->alive && a->hidden) { const Spr *hs = spr_find("st_grass"); if (hs) { s = hs; flip = 0; is_atk = 1; } }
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
    if (a->skin == SK_JASON && a->alive && a->fin_t > 0 && (!a->moving || a->kind == A_JASON)) {
        const Spr *fs = spr_fin(g_jlook, a->fin_t > 44 ? 3 : 5);
        if (fs) { s = fs; flip = 0; is_atk = 1; }
    }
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
    if (a->state == 98 && !a->armed && (G.frame / 16) & 1) text(sx - 4, sy - s->h - 10, "?", C_YEL);
}
static void draw_actor(const Actor *a, int ox, int oy)
{
    int keepl = g_jlook;
    if (a->skin == SK_JASON) g_jlook = a->look;
    draw_actor_in(a, ox, oy);
    g_jlook = keepl;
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
        case T_TRAP: c = rgb(230, 60, 40); break;
        case T_CHECKER: case T_CHECKER2: case T_CAVEFLOOR: case T_WEBFLOOR: case T_BLOODFLOOR: c = rgb(90, 90, 100); break;
        case T_BIRCH: case T_BERRY: case T_FERN: case T_BRAMBLE: c = rgb(20, 80, 30); break;
        case T_TRUCK: case T_TRUCKW: case T_ROWBOAT: case T_BOAT: case T_CAR: c = rgb(240, 200, 60); break;
        case T_SHRINE: c = rgb(200, 60, 200); break;
        case T_FENCE: case T_BARBED: c = rgb(130, 90, 50); break;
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
    int rain = G.mode == M_RUSH || (G.mode != M_MP && (st == STG_HARBOR || st == STG_GRAVE));
    if (rain) {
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
    if (st <= STG_BARN && !rain) {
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

static void draw_arrow(int cx, int cy, float dx, float dy, u16 col)
{
    float l = sqrtf(dx * dx + dy * dy); if (l < 1) return;
    dx /= l; dy /= l; float px = -dy, py = dx;
    for (int k = -4; k <= 4; k++) pix(cx + (int)(dx * k), cy + (int)(dy * k), col);
    for (int w = 1; w <= 3; w++) {
        pix(cx + (int)(dx * (4 - w) + px * w), cy + (int)(dy * (4 - w) + py * w), col);
        pix(cx + (int)(dx * (4 - w) - px * w), cy + (int)(dy * (4 - w) - py * w), col);
    }
}
static void draw_dialog(void)
{
    if (G.dlg_t <= 0) return;
    char buf[120]; int vis = 0, i = 0, shown = (480 - G.dlg_t) / 2;
    while (G.dlg_txt[i] && vis < shown) { i += ((unsigned char)G.dlg_txt[i] == 0xC3) ? 2 : 1; vis++; }
    memcpy(buf, G.dlg_txt, (size_t)i); buf[i] = 0;
    rectf(4, SH - 44, SW - 8, 40, 0); rectl(4, SH - 44, SW - 8, 40, C_YEL);
    text(8, SH - 42, G.dlg_name, C_YEL);
    char line[72]; int lc = 0, ll = 0, y = SH - 31; line[0] = 0;
    const char *p = buf;
    while (*p) {
        char w[48]; int wn = 0, wl = 0;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && wn < 40) { if ((unsigned char)*p == 0xC3 && p[1]) { w[wn++] = *p++; w[wn++] = *p++; } else w[wn++] = *p++; wl++; }
        w[wn] = 0; if (!wn) break;
        if (ll + wl + (ll ? 1 : 0) > 27 && ll) { text(8, y, line, 0xFFFF); y += 9; line[0] = 0; lc = 0; ll = 0; }
        if (ll) { line[lc++] = ' '; line[lc] = 0; ll++; }
        strcpy(line + lc, w); lc += wn; ll += wl;
    }
    if (line[0]) text(8, y, line, 0xFFFF);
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
    int amb = ((G.stage == STG_FOREST || G.stage == STG_HARBOR) && G.mode != M_HUNT) ? 3 : 2;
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
    if (jboss()) { Actor *j = &G.a[G.jason_idx]; if (j->alive) light_circle((int)j->x - ox, (int)j->y - oy - 8, 20); }
    if (G.mode == M_SURVIVE) for (int i = 0; i < G.na; i++) if (G.a[i].kind == A_JASON && G.a[i].alive) light_circle((int)G.a[i].x - ox, (int)G.a[i].y - oy - 8, 12);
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
        item_draw(obj_item(), SW - 52, 1); text_sh(SW - 36, 8, b, C_YEL);
    }
    if (p->skin != SK_JASON) {
        item_draw(W_ICON[p->weapon], SW - 20, SH - 20);
    }
    if (G.mode == M_HUNT) {
        int s = G.time_left / 60; char b[24]; sprintf(b, "%d:%02d", s / 60, s % 60);
        text_sh(SW / 2 - 16, 3, b, s < 30 ? C_RED : 0xFFFF);
        sprintf(b, "VÍTIMAS %d/%d", G.kills, G.total_campers); text_sh(SW / 2 - 44, 15, b, C_YEL);
    }
    if (jboss()) {
        Actor *j = &G.a[G.jason_idx];
        const char *nm = G.mode == M_RUSH ? JLOOK_NAME[j->look] : "JASON";
        text_sh(SW / 2 - text_w(nm) / 2, 3, nm, C_RED);
        bar(SW / 2 - 40, 14, 80, j->hp, j->maxhp, C_RED);
        if (G.mode == M_RUSH) {
            char b[40]; sprintf(b, "ROUND %d/%d", G.round < G.nrounds ? G.round + 1 : G.nrounds, G.nrounds);
            text_sh(SW / 2 - text_w(b) / 2, 20, b, C_YEL);
            if (G.rest_t > 0) { sprintf(b, "PRÓXIMO EM %d", G.rest_t / 60 + 1); text_c(36, b, 0xFFFF); }
        }
    }
    if (G.mode == M_SURVIVE) {
        int s = G.time_left / 60, nj = 0; char b[32];
        for (int i = 0; i < G.na; i++) if (G.a[i].kind == A_JASON && G.a[i].alive) nj++;
        sprintf(b, "%d:%02d", s / 60, s % 60); text_sh(SW / 2 - 16, 3, b, s < 30 ? C_RED : 0xFFFF);
        sprintf(b, "JASONS %d", nj); text_sh(SW / 2 - 32, 15, b, C_YEL);
    }
    /* bussola: aponta para o proximo objetivo */
    if (G.compass && G.mode == M_STORY && p->alive && !STAGE_IS_BOSS(G.stage)) {
        float best = 1e9f, tx = 0, ty = 0; int found = 0;
        for (int i = 0; i < G.ni; i++) if (G.it[i].active && G.it[i].type == obj_item()) {
            float dx = G.it[i].x - p->x, dy = G.it[i].y - p->y, d = dx * dx + dy * dy;
            if (d < best) { best = d; tx = dx; ty = dy; found = 1; }
        }
        if (!found && G.exit_x > 0) { tx = G.exit_x - p->x; ty = G.exit_y - p->y; found = 1; }
        if (found && ((G.frame / 8) & 7) != 7) draw_arrow((int)p->x - ox + (int)(tx / sqrtf(tx * tx + ty * ty + 0.01f) * 30), (int)p->y - oy - 8 + (int)(ty / sqrtf(tx * tx + ty * ty + 0.01f) * 30), tx, ty, C_YEL);
    }
    /* radio: mostra onde esta cada Jason */
    if (G.radio_t > 0 && p->alive && (G.radio_t > 240 || (G.frame / 6) & 1)) {
        for (int i = 0; i < G.na; i++) if (G.a[i].kind == A_JASON && G.a[i].alive) {
            float dx = G.a[i].x - p->x, dy = G.a[i].y - p->y;
            if (dx * dx + dy * dy < 90 * 90) continue;
            float l = sqrtf(dx * dx + dy * dy);
            draw_arrow((int)p->x - ox + (int)(dx / l * 42), (int)p->y - oy - 8 + (int)(dy / l * 42), dx, dy, C_RED);
        }
        text_sh(4, SH - 12, "RÁDIO", C_RED);
    }
    if (p->hidden && p->alive) text_sh(SW / 2 - 36, SH - 26, "ESCONDIDO", C_GRN);
    if (G.boots_t > 0) item_draw(I_BOOT, 3, SH - 36);
    if (G.slow_t > 0) text_sh(22, SH - 30, "LENTO", C_RED);
    draw_dialog();
    if (G.mode == M_MP) mp_game_draw_hud();
    if (G.show_map) draw_minimap(p);
    if (G.msg_t > 0) text_c(SH - 14, G.msg, 0xFFFF);
}
