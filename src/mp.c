/* Multiplayer ad hoc: host = Jason (slot 0), clientes = sobreviventes (slots 1..3).
   Cada console e' autoridade do proprio personagem e transmite o estado a ~20 Hz.
   Dano e' aplicado pelo console que RECEBE o ataque (id incremental + hitbox). */
#include "game.h"
static const int MP_SK[4] = { SK_JASON, SK_TOMMY, SK_VANESSA, SK_REED };
#define MP_SKIN(i) (MP_SK[(i) & 3])

#define MAGIC 0x13
enum { PKT_HELLO = 1, PKT_JOIN = 2, PKT_STATE = 3 };
#define MAXP 4
#define TIMEOUT 180

#pragma pack(push, 1)
typedef struct { u8 magic, type, map, phase, n; u16 seed; u8 mac[MAXP][6]; } PktHello;
typedef struct { u8 magic, type; } PktJoin;
typedef struct {
    u8 magic, type, slot, flags, dir, hp, weapon, dmg, atk_seq, atk_w, atk_h, result;
    s16 x, y, ax, ay; u32 time_left;
} PktState;
#pragma pack(pop)

typedef struct { u8 mac[6]; int used, last_rx, actor, atk_seen, hp, first; } Peer;

static Peer peers[MAXP];
static int is_host, my_slot, n_players, map_sel, seed, phase, lob_t, start_t, joined, host_known;
static int lobby_exit_f, started_f, session, last_hello_rx;
static u8 my_mac[6], host_mac[6];
static int net_ready;
/* jogo */
static int atk_seq, atk_dmg, atk_x, atk_y, atk_w, atk_h, result_t, mp_end_sent;

static const char *MAP_NAME[3] = { "ACAMPAMENTO", "FLORESTA", "CEMITÉRIO" };

static void reset_state(void)
{
    memset(peers, 0, sizeof peers);
    my_slot = 0; n_players = 1; phase = 0; lob_t = 0; start_t = 0; joined = 0; host_known = 0;
    lobby_exit_f = 0; started_f = 0; net_ready = 0; last_hello_rx = 0;
    atk_seq = 0; result_t = 0; mp_end_sent = 0;
}

void mp_lobby_enter(int host)
{
    reset_state(); g_jlook = 0;
    is_host = host; session = 1;
    seed = (int)(rnd32() & 0x3FFF) + 1;
    map_sel = 0;
    music(SONG_LOBBY);
    net_begin();
}

int mp_active(void) { return session; }
int mp_lobby_started(void) { return started_f; }
int mp_lobby_exit(void) { return lobby_exit_f; }

void mp_leave(void)
{
    if (session) net_end();
    session = 0; started_f = 0;
}

static int find_mac(const u8 *m)
{
    for (int i = 0; i < MAXP; i++) if (peers[i].used && !memcmp(peers[i].mac, m, 6)) return i;
    return -1;
}

static void send_hello(void)
{
    PktHello h; memset(&h, 0, sizeof h);
    h.magic = MAGIC; h.type = PKT_HELLO; h.map = (u8)map_sel; h.phase = (u8)phase; h.n = (u8)n_players; h.seed = (u16)seed;
    for (int i = 0; i < n_players; i++) memcpy(h.mac[i], peers[i].mac, 6);
    net_send(&h, sizeof h);
}

static void lobby_net_init(void)
{
    net_mac(my_mac);
    if (is_host) {
        memcpy(peers[0].mac, my_mac, 6); peers[0].used = 1; n_players = 1; my_slot = 0; joined = 1;
    }
    net_ready = 1;
}

static void host_compact(void)
{
    int w = 1;
    for (int i = 1; i < MAXP; i++) if (peers[i].used) { if (w != i) { peers[w] = peers[i]; memset(&peers[i], 0, sizeof(Peer)); } w++; }
    n_players = w;
}

void mp_lobby_frame(const Input *in)
{
    lob_t++;
    int st = net_status();
    if (in->pressed & BTN_O) { lobby_exit_f = 1; return; }
    if (st < 0) { if (in->pressed & BTN_X) lobby_exit_f = 1; return; }
    if (st != 2) return;
    if (!net_ready) lobby_net_init();

    u8 buf[128], src[6]; int n, guard = 0;
    while ((n = net_recv(buf, sizeof buf, src)) > 0 && guard++ < 24) {
        if (n < 2 || buf[0] != MAGIC) continue;
        if (!memcmp(src, my_mac, 6)) continue;
        if (is_host && buf[1] == PKT_JOIN && phase == 0) {
            int s = find_mac(src);
            if (s < 0 && n_players < MAXP) {
                s = n_players++; memset(&peers[s], 0, sizeof(Peer)); memcpy(peers[s].mac, src, 6); peers[s].used = 1; sfx(SFX_OK);
            }
            if (s >= 0) peers[s].last_rx = lob_t;
        } else if (!is_host && buf[1] == PKT_HELLO && n >= (int)sizeof(PktHello)) {
            PktHello h; memcpy(&h, buf, sizeof h);
            if (host_known && memcmp(src, host_mac, 6)) continue;
            int me = -1;
            for (int i = 0; i < h.n && i < MAXP; i++) if (!memcmp(h.mac[i], my_mac, 6)) me = i;
            if (!host_known && h.phase != 0) continue;
            host_known = 1; memcpy(host_mac, src, 6); last_hello_rx = lob_t;
            n_players = h.n; map_sel = h.map; seed = h.seed;
            for (int i = 0; i < MAXP; i++) { memset(&peers[i], 0, sizeof(Peer)); if (i < h.n) { memcpy(peers[i].mac, h.mac[i], 6); peers[i].used = 1; } }
            if (me > 0) { if (!joined) sfx(SFX_OK); joined = 1; my_slot = me; } else joined = 0;
            if (h.phase == 1 && joined) { phase = 1; started_f = 1; }
        }
    }
    if (is_host) {
        for (int i = 1; i < MAXP; i++) if (peers[i].used && phase == 0 && lob_t - peers[i].last_rx > 150) { peers[i].used = 0; host_compact(); break; }
        if (phase == 0) {
            if (in->pressed & (BTN_LEFT | BTN_L)) { map_sel = (map_sel + 2) % 3; sfx(SFX_BLIP); }
            if (in->pressed & (BTN_RIGHT | BTN_R)) { map_sel = (map_sel + 1) % 3; sfx(SFX_BLIP); }
            if ((in->pressed & BTN_X) && n_players >= 2) { phase = 1; start_t = 0; sfx(SFX_THUNDER); }
            if (lob_t % 20 == 0) send_hello();
        } else {
            if (lob_t % 4 == 0) send_hello();
            if (++start_t > 48) started_f = 1;
        }
    } else {
        if (!joined && lob_t % 30 == 0) { PktJoin j = { MAGIC, PKT_JOIN }; net_send(&j, sizeof j); }
        if (host_known && phase == 0 && lob_t - last_hello_rx > 240) { host_known = 0; joined = 0; n_players = 1; memset(peers, 0, sizeof peers); }
        if (joined && lob_t % 30 == 0) { PktJoin j = { MAGIC, PKT_JOIN }; net_send(&j, sizeof j); }
    }
}

void mp_lobby_draw(void)
{
    cls(rgb(8, 4, 14));
    for (int i = 0; i < 30; i++) { int x = (i * 53 + lob_t / 3) % SW, y = (i * 37) % 60; pix(x, y, rgb(90, 90, 120)); }
    rectf(0, 62, SW, 1, rgb(60, 10, 10));
    text_c(6, "MULTIPLAYER AD HOC", C_RED);
    text_c(16, is_host ? "VOCÊ É O JASON (ANFITRIÃO)" : "VOCÊ É UM SOBREVIVENTE", C_YEL);
    int st = net_status();
    if (st < 0) {
        text_c(60, "ERRO DE REDE", C_RED);
        text_c(72, net_error(), 0xFFFF);
        text_c(90, "LIGUE O SWITCH WLAN (LADO)", C_GRY);
        text_c(118, "X - VOLTAR", C_YEL);
        return;
    }
    if (st != 2) {
        const char *d[4] = { "CONECTANDO", "CONECTANDO.", "CONECTANDO..", "CONECTANDO..." };
        text_c(66, d[(lob_t / 15) & 3], 0xFFFF);
        text_c(118, "O - VOLTAR", C_GRY);
        return;
    }
    for (int i = 0; i < MAXP; i++) {
        int x = 12 + i * 56, y = 30;
        int has = peers[i].used;
        rectf(x, y, 52, 62, has ? rgb(24, 12, 34) : rgb(14, 8, 20));
        rectl(x, y, 52, 62, has ? (i == my_slot && joined ? C_YEL : C_GRY) : C_DGRY);
        if (has) {
            int skin = i == 0 ? SK_JASON : MP_SKIN(i), flip;
            const Spr *s = spr_get(skin, D_DOWN, 0, &flip);
            blit_walk(s, x + 26 - s->w / 2, y + 44 - s->h, flip, ((lob_t / 10) & 1) ? 1 : 0, 0);
            text(x + 4, y + 4, i == 0 ? "JASON" : SKIN_NAME[skin], i == 0 ? C_RED : 0xFFFF);
            char b[16]; sprintf(b, "P%d", i + 1); text(x + 4, y + 50, b, C_GRY);
            if (i == my_slot && joined) text(x + 22, y + 50, "VOCÊ", C_YEL);
        } else text(x + 12, y + 28, "...", C_DGRY);
    }
    char b[48];
    sprintf(b, "MAPA: %s", MAP_NAME[map_sel % 3]);
    text_c(98, b, 0xFFFF);
    if (is_host) {
        if (phase == 1) text_c(112, "COMECANDO...", C_RED);
        else if (n_players < 2) text_c(112, "AGUARDANDO JOGADORES...", (lob_t / 20) & 1 ? C_YEL : C_GRY);
        else text_c(112, "X - COMEÇAR   L/R - MAPA", C_YEL);
    } else {
        if (!host_known) text_c(112, "PROCURANDO ANFITRIÃO...", (lob_t / 20) & 1 ? C_YEL : C_GRY);
        else if (!joined) text_c(112, "ENTRANDO NA SALA...", C_YEL);
        else if (phase == 1) text_c(112, "COMECANDO...", C_RED);
        else text_c(112, "AGUARDANDO O ANFITRIÃO", (lob_t / 20) & 1 ? C_YEL : C_GRY);
    }
    text_c(126, "O - SAIR", C_GRY);
}

/* ------------------------------------------------------------- jogo */
void mp_game_begin(void)
{
    G.mp_map = seed; g_jlook = 0;
    int stage = map_sel % 3;
    int skin = my_slot == 0 ? SK_JASON : MP_SKIN(my_slot);
    game_start(M_MP, stage, skin);
    G.mp_slot = my_slot; G.mp_n = n_players; G.is_jason_player = (my_slot == 0);
    G.total_campers = n_players - 1; G.time_left = 60 * 60 * 4; G.pl = 0;
    G.exit_x = -999;

    float sx[MAXP], sy[MAXP];
    for (int i = 0; i < MAXP; i++) {
        if (i == 0) { sx[i] = (float)G.jx; sy[i] = (float)G.jy; }
        else { sx[i] = G.spawn_x + (i - 2) * 18.0f; sy[i] = (float)G.spawn_y; }
    }
    Actor *p = game_new_actor(A_PLAYER, skin, sx[my_slot], sy[my_slot]);
    if (my_slot == 0) { p->hp = p->maxhp = 40; p->spd = 0.9f; G.jason_idx = 0; }
    else { setup_counselor(p, skin); G.weapons |= 1 << p->weapon; G.medkits = 1; }
    for (int i = 0; i < MAXP; i++) {
        peers[i].actor = -1;
        if (i == my_slot || !peers[i].used) continue;
        int sk = i == 0 ? SK_JASON : MP_SKIN(i);
        Actor *r = game_new_actor(A_REMOTE, sk, sx[i], sy[i]);
        if (i == 0) { r->hp = r->maxhp = 40; G.jason_idx = G.na - 1; } else { Actor t; setup_counselor(&t, sk); r->hp = r->maxhp = t.maxhp; }
        r->tx = sx[i]; r->ty = sy[i]; r->slot = i;
        peers[i].actor = G.na - 1; peers[i].last_rx = 0; peers[i].first = 1; peers[i].hp = r->hp;
    }
    G.mp_result = 0; result_t = 0; atk_seq = 0; mp_end_sent = 0;
    char m[40]; sprintf(m, my_slot == 0 ? "CAÇE TODOS! (%d)" : "SOBREVIVA 4 MINUTOS!", n_players - 1); G.msg_t = 0;
    snprintf(G.msg, sizeof G.msg, "%s", m); G.msg_t = 200;
    music(SONG_STAGE);
}

void mp_player_attacked(int dmg, int x, int y, int w, int h)
{
    atk_seq = (atk_seq + 1) & 0xFF; atk_dmg = dmg; atk_x = x; atk_y = y; atk_w = w; atk_h = h;
    /* envia logo para reduzir latencia */
    PktState s; memset(&s, 0, sizeof s);
    Actor *p = &G.a[0];
    s.magic = MAGIC; s.type = PKT_STATE; s.slot = (u8)my_slot; s.flags = (u8)((p->alive ? 1 : 0) | (p->moving ? 2 : 0));
    s.dir = (u8)p->dir; s.hp = (u8)p->hp; s.weapon = (u8)p->weapon; s.dmg = (u8)atk_dmg; s.atk_seq = (u8)atk_seq;
    s.atk_w = (u8)atk_w; s.atk_h = (u8)atk_h; s.ax = (s16)atk_x; s.ay = (s16)atk_y; s.x = (s16)p->x; s.y = (s16)p->y;
    s.result = (u8)G.mp_result; s.time_left = (u32)G.time_left;
    net_send(&s, sizeof s);
}

static void apply_state(const PktState *s)
{
    int sl = s->slot;
    if (sl < 0 || sl >= MAXP || sl == my_slot || !peers[sl].used || peers[sl].actor < 0) return;
    Peer *pe = &peers[sl];
    Actor *r = &G.a[pe->actor], *me = &G.a[0];
    pe->last_rx = G.frame;
    r->tx = s->x; r->ty = s->y; r->dir = s->dir & 3; r->moving = (s->flags & 2) ? 1 : 0; r->weapon = s->weapon;
    int alive = s->flags & 1;
    if (r->alive && !alive) { r->alive = 0; r->dead_t = 0; sfx(SFX_DEATH); }
    if (s->hp < pe->hp && alive) { r->flash = 8; r->hurt_t = r->skin == SK_JASON ? 0 : 20; sfx(r->skin == SK_JASON ? SFX_HIT : SFX_HURT); }
    pe->hp = s->hp; r->hp = s->hp;
    if (pe->first) { pe->first = 0; pe->atk_seen = s->atk_seq; r->x = s->x; r->y = s->y; }
    else if (s->atk_seq != pe->atk_seen) {
        pe->atk_seen = s->atk_seq;
        r->atk_t = 16; sfx(SFX_SLASH);
        int att_j = (sl == 0), me_j = (my_slot == 0);
        if (att_j != me_j && me->alive) {
            int x = s->ax, y = s->ay, w = s->atk_w, h = s->atk_h;
            if (me->x + 7 > x - 3 && me->x - 7 < x + w + 3 && me->y + 2 > y && me->y - 15 < y + h + 3)
                game_hurt(me, s->dmg, x + w / 2.0f, y + h / 2.0f);
        }
    }
    if (sl == 0) {
        if (s->result && !G.mp_result) G.mp_result = s->result;
        if (abs((int)s->time_left - G.time_left) > 30) G.time_left = (int)s->time_left;
    }
}

void mp_game_tick(void)
{
    Actor *p = &G.a[0];
    if (G.time_left > 0) G.time_left--;
    u8 buf[128], src[6]; int n, guard = 0;
    while ((n = net_recv(buf, sizeof buf, src)) > 0 && guard++ < 32) {
        if (n >= (int)sizeof(PktState) && buf[0] == MAGIC && buf[1] == PKT_STATE) {
            PktState s; memcpy(&s, buf, sizeof s);
            apply_state(&s);
        }
    }
    /* envio ~20 Hz */
    if (G.frame % 3 == 0) {
        PktState s; memset(&s, 0, sizeof s);
        s.magic = MAGIC; s.type = PKT_STATE; s.slot = (u8)my_slot;
        s.flags = (u8)((p->alive ? 1 : 0) | (p->moving ? 2 : 0));
        s.dir = (u8)p->dir; s.hp = (u8)p->hp; s.weapon = (u8)p->weapon; s.dmg = (u8)atk_dmg; s.atk_seq = (u8)atk_seq;
        s.atk_w = (u8)atk_w; s.atk_h = (u8)atk_h; s.ax = (s16)atk_x; s.ay = (s16)atk_y;
        s.x = (s16)p->x; s.y = (s16)p->y; s.result = (u8)G.mp_result; s.time_left = (u32)G.time_left;
        net_send(&s, sizeof s);
    }
    /* timeouts */
    if (G.frame > 60) for (int i = 0; i < MAXP; i++) {
        Peer *pe = &peers[i];
        if (i == my_slot || !pe->used || pe->actor < 0) continue;
        Actor *r = &G.a[pe->actor];
        if (G.frame - pe->last_rx > TIMEOUT && pe->last_rx >= 0) {
            if (i == 0 && !G.mp_result) { G.mp_result = 3; result_t = 60; }
            if (r->alive) { r->alive = 0; r->dead_t = 0; }
        }
    }
    /* quem decide e' o Jason (host) */
    if (my_slot == 0 && !G.mp_result && G.frame > 30) {
        int alive_c = 0, total_c = 0;
        for (int i = 1; i < MAXP; i++) if (peers[i].used && peers[i].actor >= 0) { total_c++; if (G.a[peers[i].actor].alive) alive_c++; }
        if (total_c > 0 && alive_c == 0) G.mp_result = 1;            /* Jason venceu */
        else if (!p->alive || G.time_left <= 0) G.mp_result = 2;     /* sobreviventes venceram */
        else if (total_c == 0) G.mp_result = 3;
    }
    if (G.mp_result && !G.result) {
        if (++result_t > 100) {
            if (G.mp_result == 3) G.result = 3;
            else if (G.mp_result == 1) G.result = G.is_jason_player ? 1 : 2;
            else G.result = G.is_jason_player ? 2 : 1;
        }
    }
}

void mp_game_draw_hud(void)
{
    Actor *p = &G.a[0];
    int ox = (int)G.camx, oy = (int)G.camy;
    int s = G.time_left / 60; char b[40];
    sprintf(b, "%d:%02d", s / 60, s % 60);
    text_sh(SW / 2 - 16, 3, b, s < 30 ? C_RED : 0xFFFF);
    int alive_c = 0;
    for (int i = 1; i < MAXP; i++) if (peers[i].used) {
        int ai = (i == my_slot) ? 0 : peers[i].actor;
        if (ai >= 0 && G.a[ai].alive) alive_c++;
    }
    sprintf(b, "VIVOS %d/%d", alive_c, n_players - 1);
    text_sh(SW / 2 - 36, 13, b, C_YEL);
    if (!G.is_jason_player) {
        Actor *j = &G.a[G.jason_idx];
        rectf(SW / 2 - 32, 23, 64, 3, C_DGRY);
        rectf(SW / 2 - 32, 23, 64 * j->hp / (j->maxhp ? j->maxhp : 1), 3, C_RED);
        text_sh(SW / 2 - 12, 28, "JASON", C_RED);
    }
    if (G.is_jason_player && G.frame < 300) {
        sprintf(b, "LIBERADO EM %d", (300 - G.frame) / 60 + 1);
        text_c(SH / 2 - 20, b, C_RED);
    }
    /* rotulos dos aliados proximos */
    if (!G.is_jason_player) for (int i = 1; i < MAXP; i++) {
        if (i == my_slot || !peers[i].used || peers[i].actor < 0) continue;
        Actor *r = &G.a[peers[i].actor];
        float dx = r->x - p->x, dy = r->y - p->y;
        if (dx * dx + dy * dy > 90 * 90 || !r->alive) continue;
        char t[12]; sprintf(t, "P%d", i + 1);
        text_sh((int)r->x - ox - 7, (int)r->y - oy - 30, t, C_GRN);
    }
    if (!p->alive) text_c(SH - 26, G.is_jason_player ? "VOCÊ MORREU" : "VOCÊ MORREU - AGUARDE O FIM", C_RED);
    (void)ox; (void)oy;
}
