#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

typedef uint8_t u8; typedef uint16_t u16; typedef int16_t s16; typedef uint32_t u32;

#define SW 240
#define SH 136
#define TS 16
#define MW 64
#define MH 48

/* ---------------- plataforma ---------------- */
enum { BTN_UP=1, BTN_DOWN=2, BTN_LEFT=4, BTN_RIGHT=8, BTN_X=16, BTN_O=32, BTN_SQ=64, BTN_TRI=128,
       BTN_L=256, BTN_R=512, BTN_START=1024, BTN_SEL=2048 };
typedef struct { u32 held, pressed; int ax, ay; } Input;   /* ax/ay: -100..100 */
extern u16 fb[SW*SH];
void plat_poll(Input *in);
void plat_present(void);
int  plat_running(void);
void plat_quit(void);
int  plat_save(const void *d, int n);
int  plat_load(void *d, int n);
void audio_mix(int16_t *out, int frames);   /* estereo intercalado, 44100 Hz */

/* ---------------- rede ad hoc ---------------- */
int  net_begin(void);            /* inicia (assincrono). 0 = ok */
int  net_status(void);           /* 0 parado, 1 conectando, 2 pronto, <0 erro */
const char *net_error(void);
void net_end(void);
int  net_send(const void *d, int n);                 /* broadcast */
int  net_recv(void *buf, int max, u8 src[6]);        /* >0 bytes, 0 nada */
void net_mac(u8 mac[6]);

/* ---------------- graficos ---------------- */
typedef struct { int w, h; u16 *px; } Spr;
enum { T_GRASS, T_GRASS2, T_DIRT, T_TREE, T_PINE, T_WATER0, T_WATER1, T_WALL, T_WINDOW, T_DOOR, T_FLOOR, T_FLOOR2,
       T_CARPET, T_BED, T_TABLE, T_CRATE, T_GRAVE, T_CROSS, T_FENCE, T_ROCK, T_BUSH, T_FIRE0, T_FIRE1, T_DOCK,
       T_STONE, T_CAR, T_BOAT, T_BRICK, T_BONES, T_ALTAR,
       T_SAND, T_SHORE0, T_SHORE1, T_FLOWERS, T_TALL, T_LEAVES, T_MUSH, T_STUMP, T_LOG, T_TENT, T_LAMP, T_SIGN,
       T_DEADTREE, T_STATUE, T_PUDDLE, T_COBBLE, T_WELL, T_BARREL,
       T_BIRCH, T_BENCH, T_GENERATOR, T_CANOE, T_TRASH, T_TARGET, T_FIREPLACE, T_ROCKS, T_BRAMBLE };
#include "assets_ids.h"   /* T_CHECKER... e I_BOOT... (gerado) */
enum { I_KEY, I_FUSE, I_GAS, I_BATTERY, I_MEDKIT, I_KNIFE, I_AXE, I_BAT, I_HEART, I_HEARTE, I_SKULL, I_FLASH, I_STAR,
       I_MACHETE, I_PITCHFORK, I_CROWBAR, I_SLEDGE, I_LANTERN, I_BANDAGE, I_MASK, I_LOCKET, I_VHS, I_TROPHY, I_CARKEYS, I_KEYCARD,
       I_MAP, I_WALKIE, I_TOOLBOX, I_COOLER, I_LIFERING, I_CAMPFIRE, I_BEARTRAP, I_PADLOCK, I_PROPELLER, I_SPARKPLUG, I_HARPOON,
       I_WARNING, I_CHAINSAW, I_BLOODVIAL };
/* skins: 0 = Jason, 1..10 = sobreviventes jogaveis, 11..20 = campistas (NPC) */
enum { SK_JASON, SK_TOMMY, SK_VANESSA, SK_DEBORAH, SK_REED, SK_AJ, SK_EDDIE, SK_CLAIRE, SK_ROXIE, SK_ARTHUR, SK_LUCAS,
       SK_CHAD, SK_JENNY, SK_NERD, SK_MARK, SK_SARAH, SK_CHAD2, SK_JENNY2, SK_NERD2, SK_LEADER, SK_TOURIST,
       SK_CHEF, SK_DOCTOR, SK_MECHANIC, SK_SHERIFF, SK_COP, SK_RALPH, SK_N };   /* ultimos 6: NPCs unicos (1 sprite) */
#define N_PLAYABLE 10
#define N_NPC 10
enum { PK_SPRINT = 1, PK_BATT = 2, PK_HEAL = 4, PK_DMG = 8, PK_RESCUE = 16 };
typedef struct { const char *name; int maxhp; float spd; int weapon, perk, male; const char *role, *perk_txt; } SkinInfo;
extern const SkinInfo SKI[SK_N];
/* formas do Jason (g_jlook): 0 classico, 1 saco (parte 2), 2 Pamela, 3.. filmes */
enum { JL_CLASSIC, JL_SACK, JL_PAMELA, JL_PART3, JL_PART6, JL_PART8, JL_X, JL_FVJ, JL_REBOOT, JL_NES, JL_UNMASK, JL_UNDEAD, JL_N };
extern const char *JLOOK_NAME[JL_N];
extern int g_hunt_look;
enum { D_DOWN, D_UP, D_LEFT, D_RIGHT };

u16 rgb(int r, int g, int b);
void gfx_init(void);
void cls(u16 c);
void pix(int x, int y, u16 c);
void rectf(int x, int y, int w, int h, u16 c);
void rectl(int x, int y, int w, int h, u16 c);
void blit(const Spr *s, int x, int y, int flip);
void blit_walk(const Spr *s, int x, int y, int flip, int phase, int flash);
void blit_scaled(const Spr *s, int x, int y, int sc, int flip);
void blit_rot(const Spr *s, int x, int y);          /* deitado (morto) */
const Spr *spr_get(int skin, int dir, int frame, int *flip);
const Spr *spr_named(const char *n);
const Spr *spr_find(const char *n);                   /* NULL se nao existir */
const Spr *spr_atk(void);
const Spr *spr_run(int skin, int look, int i, int *flip);  /* corrida de frente (8 quadros) ou NULL */
const Spr *spr_fin(int look, int i);                       /* finalizacao do Jason (0..5) ou NULL */
void draw_menu_art(void);                                  /* arte do acampamento 240x136 */
const Spr *spr_jatk(int dir, int *flip);              /* ataque do Jason/Pamela por direcao */
const Spr *spr_patk(int skin, int dir, int *flip);    /* ataque lateral dos sobreviventes (ou NULL) */
void draw_cover(void);                                /* arte de capa 240x136 */
extern int g_jlook;   /* forma do Jason: ver JL_* */
void tile_draw(int id, int x, int y);
void item_draw(int id, int x, int y);
void text(int x, int y, const char *s, u16 c);
void text_sh(int x, int y, const char *s, u16 c);
void text_c(int y, const char *s, u16 c);
void text_big(int x, int y, const char *s, u16 c, int sc);
int  text_w(const char *s);
void light_reset(int ambient);
void light_circle(int cx, int cy, int r);
void light_cone(int cx, int cy, int dir, int len);
void light_apply(void);
void tint_screen(u16 c, int a);                      /* a: 0..8 */

#define COL_WHITE 0xFFFF
#define COL_BLACK 0x0000
extern u16 C_RED, C_DRED, C_YEL, C_GRY, C_DGRY, C_GRN, C_BLU, C_ORG, C_BG;

/* ---------------- audio ---------------- */
enum { SONG_NONE, SONG_TITLE, SONG_STAGE, SONG_CHASE, SONG_BOSS, SONG_WIN, SONG_OVER, SONG_LOBBY };
enum { SFX_BLIP, SFX_OK, SFX_SLASH, SFX_HIT, SFX_HURT, SFX_PICK, SFX_DEATH, SFX_KIKI, SFX_HEART, SFX_CLICK, SFX_DOOR, SFX_HEAL, SFX_THUNDER, SFX_ESCAPE };
void audio_init(void);
void music(int song);
void sfx(int id);
extern int g_music_vol;

/* ---------------- jogo ---------------- */
enum { M_STORY, M_HUNT, M_MP, M_SURVIVE, M_RUSH };
/* capitulos da historia (um por filme) */
enum { STG_CAMP, STG_FOREST, STG_BARN, STG_HARBOR, STG_GRAVE, STG_JASONX, N_STAGES };
#define STAGE_IS_BOSS(s) ((s) >= STG_GRAVE)
extern const char *STAGE_NAME[N_STAGES];
extern int g_diff;   /* 0 facil, 1 normal, 2 pesadelo */
#define MAXJ 3
enum { A_NONE, A_PLAYER, A_JASON, A_CAMPER, A_REMOTE };
enum { W_FIST, W_KNIFE, W_AXE, W_BAT, W_CROWBAR, W_PITCHFORK, W_SLEDGE, W_N };

typedef struct {
    int kind, skin, dir, hp, maxhp, slot;
    float x, y, spd;
    int anim, moving, atk_t, atk_cd, hurt_t, stun, weapon, state, st_t, armed, alive, dead_t, flash;
    float kx, ky, tx, ty;
    int gx, gy;         /* objetivo (tile) da IA */
    int last_rx;        /* remoto: ultimo frame que recebemos pacote */
    int atk_seen;
    int look, jid, fin_t, run, hidden;   /* forma do Jason, campo da IA, finalizacao, corrida, escondido */
} Actor;

typedef struct { float x, y; int type, active; } Item;

#define MAXA 16
#define MAXI 72

typedef struct {
    int mode, stage, seed, mp_map;
    int frame, over_t, clear_t;
    Actor a[MAXA]; int na;
    Item it[MAXI]; int ni;
    int pl;                    /* indice do jogador local */
    int obj_need, obj_have, rescued, kills, total_campers;
    int battery_x100, stamina_x100, flash_on, medkits, weapons;
    int score, time_left;      /* time_left em frames (contagem regressiva) */
    int exit_x, exit_y;        /* px */
    int jason_idx;
    int result;                /* 0 jogando, 1 vitoria, 2 derrota */
    int mp_result;
    char msg[40]; int msg_t;
    int show_map;
    float camx, camy;
    int shake, flashbang, chase;
    int char_sel;
    int is_jason_player;
    int fire_n; int fire_x[6], fire_y[6];
    int spawn_x, spawn_y, jx, jy;
    int cab_n; int cabx[12], caby[12], cabw[12], cabh[12];
    int mp_slot, mp_n;
    int compass, radio_t, slow_t, boots_t;      /* bussola, radio, armadilha, botas */
    int round, nrounds, rest_t, wave;           /* desafio dos jasons / sobrevivencia */
    int shrine, traps_hit, npc_met;
    char dlg_name[14], dlg_txt[110]; int dlg_t;  /* dialogo de NPC */
} Game;
extern Game G;
extern u8 map[MH][MW];
extern int map_w, map_h;

void map_gen(int stage, int seed);
int  map_reach(int tx, int ty);
int  solid_at(float x, float y);
int  tile_blocked(int tx, int ty);
void game_start(int mode, int stage, int skin);
void game_update(const Input *in);
void game_draw(void);
Actor *game_new_actor(int kind, int skin, float x, float y);
void game_hurt(Actor *t, int dmg, float sx, float sy);
void setup_counselor(Actor *p, int skin);

/* ui / loop principal */
void app_init(void);
void app_frame(const Input *in);

/* rng */
u32 rnd32(void);
int rnd(int n);
void rnd_seed(u32 s);

extern const char *SKIN_NAME[SK_N];
extern const char *WEAPON_NAME[W_N];

/* multiplayer */
void mp_lobby_enter(int host);
void mp_lobby_frame(const Input *in);
int  mp_lobby_started(void);
int  mp_lobby_exit(void);
void mp_lobby_draw(void);
void mp_game_begin(void);
void mp_game_tick(void);
void mp_game_draw_hud(void);
void mp_leave(void);
int  mp_active(void);
void mp_player_attacked(int dmg, int x, int y, int w, int h);
#endif
