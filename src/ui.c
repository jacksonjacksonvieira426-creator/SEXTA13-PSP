/* Telas: titulo, menus, selecao, historia, pausa, fim, multiplayer */
#include "game.h"

enum { S_TITLE, S_MENU, S_SELECT, S_INTRO, S_PLAY, S_PAUSE, S_CLEAR, S_OVER, S_ENDING, S_HUNTRES,
       S_HOWTO, S_CREDITS, S_MPMENU, S_MPLOBBY, S_MPPLAY, S_MPRES, S_ARCADE };
enum { UM_STORY, UM_HUNT, UM_SURVIVE, UM_RUSH };

typedef struct { u32 magic; int best_story, best_hunt, unlocked, clears, best_kills, best_survive, best_rush, diff; } Save;
static Save sv;
static int st, st_t, sel, fade, sub, quit_ask;
static int cur_stage, cur_skin, play_mode;
static int thunder_t, next_thunder;
static int pg_t;


static void save_game(void) { sv.magic = 0x13F13F14; plat_save(&sv, sizeof sv); }

void app_init(void)
{
    memset(&sv, 0, sizeof sv); sv.diff = 1;
    Save t;
    if (plat_load(&t, sizeof t) == 0 && t.magic == 0x13F13F14) sv = t;
    if (sv.diff < 0 || sv.diff > 2) sv.diff = 1;
    g_diff = sv.diff;
    rnd_seed(0x1313u + 7);
    st = S_TITLE; st_t = 0; fade = 20; next_thunder = 240;
    music(SONG_TITLE);
}

static void change(int s)
{
    st = s; st_t = 0; sel = 0; fade = 14; sub = 0; quit_ask = 0; pg_t = 0;
    if (s == S_TITLE || s == S_MENU || s == S_SELECT || s == S_HOWTO || s == S_CREDITS || s == S_MPMENU) music(SONG_TITLE);
    if (s == S_MPLOBBY) music(SONG_LOBBY);
}

/* ------------------------------------------------------------- utilitarios */
static void wrap(int x, int y, int maxw, const char *s, u16 col, int lh)
{
    char line[96]; line[0] = 0; int lw = 0;
    const char *p = s;
    while (*p) {
        char word[40]; int n = 0;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && n < 38) word[n++] = *p++;
        word[n] = 0;
        if (!n) break;
        int ww = text_w(word);
        if (lw + ww + (lw ? 8 : 0) > maxw && lw > 0) { text_sh(x, y, line, col); y += lh; line[0] = 0; lw = 0; }
        if (lw) { strcat(line, " "); lw += 8; }
        strcat(line, word); lw += ww;
    }
    if (line[0]) text_sh(x, y, line, col);
}

static int menu_run(const char **items, int n, const Input *in, int y0, int step)
{
    if (in->pressed & BTN_UP) { sel = (sel + n - 1) % n; sfx(SFX_BLIP); }
    if (in->pressed & BTN_DOWN) { sel = (sel + 1) % n; sfx(SFX_BLIP); }
    for (int i = 0; i < n; i++) {
        int y = y0 + i * step;
        u16 c = i == sel ? C_YEL : C_GRY;
        text_c(y, items[i], c);
        if (i == sel && (st_t / 12) % 2 == 0) { text((SW - text_w(items[i])) / 2 - 12, y, ">", C_RED); text((SW + text_w(items[i])) / 2 + 5, y, "<", C_RED); }
    }
    if (in->pressed & BTN_X) { sfx(SFX_OK); return sel; }
    return -1;
}

static void pine(int x, int base, int h, int w, u16 col)
{
    for (int j = 0; j < h; j++) { int ww = 2 + j * w / h; ww -= (j % 7 == 6) ? 2 : 0; rectf(x - ww / 2, base - h + j, ww, 1, col); }
    rectf(x - 1, base, 3, 4, col);
}

static void night_scene(int t, int flash)
{
    for (int y = 0; y < SH; y++) {
        int k = y * 60 / SH;
        rectf(0, y, SW, 1, rgb(6 + k / 4, 6 + k / 3, 22 + k));
    }
    for (int i = 0; i < 40; i++) { int x = (i * 97 + 13) % SW, y = (i * 53 + 7) % 70; if (((t / 20) + i) % 9) pix(x, y, rgb(140, 140, 180)); }
    /* lua */
    for (int r = 26; r > 15; r--) {
        int a = (26 - r) * 5; u16 c = rgb(24 + a / 3, 28 + a / 3, 50 + a / 2);
        for (int dy = -r; dy <= r; dy++) { int dx = (int)sqrtf((float)(r * r - dy * dy)); rectf(186 - dx, 30 + dy, dx * 2, 1, c); }
    }
    for (int dy = -15; dy <= 15; dy++) { int dx = (int)sqrtf((float)(225 - dy * dy)); rectf(186 - dx, 30 + dy, dx * 2, 1, rgb(226, 226, 200)); }
    pix(180, 26, rgb(190, 190, 170)); rectf(190, 34, 3, 2, rgb(200, 200, 176)); rectf(181, 36, 2, 2, rgb(200, 200, 176));
    /* arvores distantes e proximas */
    for (int i = 0; i < 14; i++) pine(i * 19 + 4, 92, 28 + (i * 7) % 10, 14, rgb(10, 18, 30));
    rectf(0, 92, SW, 6, rgb(10, 18, 30));
    /* lago */
    for (int y = 98; y < SH; y++) {
        rectf(0, y, SW, 1, rgb(8, 14 + (y - 98) / 3, 34 + (y - 98) / 2));
        int w = 8 + (int)(sinf(y * 0.7f + t * 0.05f) * 3);
        if (y % 3 == 0) rectf(186 - w / 2, y, w, 1, rgb(110, 110, 100));
    }
    for (int i = 0; i < 9; i++) pine(i * 31 - 6, 136, 60 + (i * 11) % 22, 24, rgb(2, 6, 10));
    if (flash) { tint_screen(0xFFFF, flash > 3 ? 6 : 3); }
}

static void thunder_tick(void)
{
    if (--next_thunder <= 0) { thunder_t = 10; next_thunder = 360 + rnd(400); sfx(SFX_THUNDER); }
    if (thunder_t > 0) thunder_t--;
}

/* ------------------------------------------------------------- telas */
static void draw_title(const Input *in)
{
    thunder_tick();
    draw_cover();
    if (thunder_t > 0 && ((thunder_t / 2) & 1)) tint_screen(0xFFFF, 2);
    if (st_t < 48) tint_screen(0, 8 - st_t / 6);
    text_big(9, 5, "SEXTA-FEIRA 13", 0, 2);
    text_big(8, 4, "SEXTA-FEIRA 13", C_RED, 2);
    text_sh(8, 22, "EDIÇÃO PSP 8-BIT", C_GRY);
    if ((st_t / 30) % 2 == 0) text_c(127, "APERTE START", 0xFFFF);
    if ((in->pressed & (BTN_START | BTN_X)) && st_t > 10) { sfx(SFX_OK); change(S_MENU); }
}

static void draw_menu_bg(void)
{
    thunder_tick();
    draw_menu_art();
    tint_screen(0, 3);
    if (thunder_t > 0 && ((thunder_t / 2) & 1)) tint_screen(0xFFFF, 2);
    text_big(SW / 2 - 87, 5, "SEXTA-FEIRA 13", 0, 1);
    text_big(SW / 2 - 88, 4, "SEXTA-FEIRA 13", C_RED, 1);
}

static void frame_menu(const Input *in)
{
    static const char *items[] = { "JOGAR HISTÓRIA", "CAÇADA (SER O JASON)", "SOBREVIVÊNCIA", "DESAFIO DOS JASONS", "MULTIPLAYER AD HOC", "COMO JOGAR", "CRÉDITOS" };
    draw_menu_bg();
    rectf(SW / 2 - 92, 18, 184, 100, rgb(0, 0, 0)); rectl(SW / 2 - 92, 18, 184, 100, C_DRED);
    int r = menu_run(items, 7, in, 24, 12);
    char b[48]; sprintf(b, "RECORDE: %d", sv.best_story);
    text_sh(SW / 2 - text_w(b) / 2, 122, b, C_GRY);
    if (in->pressed & BTN_O) change(S_TITLE);
    if (r == 0) { play_mode = UM_STORY; change(S_SELECT); sel = 0; }
    else if (r == 1) { play_mode = UM_HUNT; cur_stage = 0; cur_skin = SK_JASON; change(S_SELECT); }
    else if (r == 2) { play_mode = UM_SURVIVE; cur_stage = 0; change(S_SELECT); }
    else if (r == 3) { play_mode = UM_RUSH; change(S_SELECT); }
    else if (r == 4) change(S_MPMENU);
    else if (r == 5) change(S_HOWTO);
    else if (r == 6) change(S_CREDITS);
}

static int hl_sel;
static const int HUNT_LOOKS[12] = { JL_CLASSIC, JL_SACK, JL_PAMELA, JL_PART3, JL_PART6, JL_PART8, JL_X, JL_FVJ, JL_REBOOT, JL_NES, JL_UNMASK, JL_UNDEAD };
static const char *HUNT_DESC[12] = { "A MÁSCARA DE GOLEIRO", "SACO NA CABEÇA - MAIS VIDA", "A MÃE - RÁPIDA E FRÁGIL", "A 1ª MÁSCARA - EQUILIBRADO", "ZUMBI - MUITA VIDA, LENTO",
    "LAMA DE NOVA YORK", "CIBORGUE - MUITO RÁPIDO", "BRUTAL E EQUILIBRADO", "ÁGIL, MENOS VIDA", "TRIBUTO 8-BIT ROXO", "ROSTO DEFORMADO - +VIDA", "APODRECIDO - VIDA MÁXIMA" };
static const char *DIFF_NAME[3] = { "FÁCIL", "NORMAL", "PESADELO" };
static const char *MODE_TAG[4] = { "HISTÓRIA", "CAÇADA", "SOBREVIVER", "DESAFIO" };

static void frame_select(const Input *in)
{
    int hunt = play_mode == UM_HUNT;
    draw_menu_bg();
    rectf(4, 20, SW - 8, 112, rgb(0, 0, 0)); rectl(4, 20, SW - 8, 112, C_DRED);
    int n = hunt ? 12 : N_PLAYABLE, cols = hunt ? 6 : 5, cw = hunt ? 38 : 46;
    int *cur = hunt ? &hl_sel : &G.char_sel;
    text(8, 24, MODE_TAG[play_mode], C_YEL);
    { char d[32]; sprintf(d, "DIF[TRI]: %s", DIFF_NAME[g_diff]); text(SW - 8 - text_w(d), 24, d, g_diff == 0 ? C_GRN : (g_diff == 1 ? C_YEL : C_RED)); }
    if (in->pressed & BTN_LEFT) { *cur = (*cur + n - 1) % n; sfx(SFX_BLIP); }
    if (in->pressed & BTN_RIGHT) { *cur = (*cur + 1) % n; sfx(SFX_BLIP); }
    if (in->pressed & BTN_UP) { *cur = *cur - cols >= 0 ? *cur - cols : (*cur + cols < n ? *cur + cols : *cur); sfx(SFX_BLIP); }
    if (in->pressed & BTN_DOWN) { *cur = *cur + cols < n ? *cur + cols : (*cur - cols >= 0 ? *cur - cols : *cur); sfx(SFX_BLIP); }
    if (in->pressed & BTN_TRI) { g_diff = (g_diff + 1) % 3; sv.diff = g_diff; sfx(SFX_CLICK); }
    int maxst = play_mode == UM_STORY ? sv.unlocked : (play_mode == UM_SURVIVE ? (sv.unlocked < 3 ? sv.unlocked : 3) : 0);
    if (maxst > 0) {
        if (in->pressed & BTN_L) { cur_stage = (cur_stage + maxst) % (maxst + 1); sfx(SFX_BLIP); }
        if (in->pressed & BTN_R) { cur_stage = (cur_stage + 1) % (maxst + 1); sfx(SFX_BLIP); }
    }
    if (cur_stage > maxst) cur_stage = 0;
    int keep = g_jlook;
    for (int i = 0; i < n; i++) {
        int x = 7 + (i % cols) * cw, y = 34 + (i / cols) * 31, on = i == *cur;
        rectf(x, y, cw - 2, 29, on ? rgb(52, 16, 22) : rgb(14, 8, 16));
        rectl(x, y, cw - 2, 29, on ? C_YEL : C_DGRY);
        int flip, sk = hunt ? SK_JASON : SK_TOMMY + i;
        if (hunt) g_jlook = HUNT_LOOKS[i];
        const Spr *s = spr_get(sk, on ? ((st_t / 40) % 4 == 0 ? D_RIGHT : D_DOWN) : D_DOWN, 0, &flip);
        int bob = on ? ((st_t / 10) & 1) : 0;
        blit(s, x + (cw - 2 - s->w) / 2, y + 28 - s->h - bob, flip);
    }
    g_jlook = keep;
    if (hunt) {
        text_c(98, JLOOK_NAME[HUNT_LOOKS[hl_sel]], C_YEL);
        text_c(108, HUNT_DESC[hl_sel], C_GRY);
        text_c(120, "ELE NUNCA MORRE. CACE TODOS!", C_RED);
    } else {
        const SkinInfo *k = &SKI[SK_TOMMY + G.char_sel];
        text_c(98, k->name, C_YEL);
        text_c(107, k->role, 0xFFFF);
        text_c(116, k->perk_txt, C_GRN);
        if (maxst > 0 || play_mode == UM_STORY) {
            char b[48]; sprintf(b, "FASE %d: %s (L/R)", cur_stage + 1, STAGE_NAME[cur_stage]);
            text_c(125, b, maxst > 0 ? C_YEL : C_GRY);
        } else text_c(125, play_mode == UM_RUSH ? "8 JASONS, UM DEPOIS DO OUTRO" : "ATÉ O AMANHECER", C_GRY);
    }
    if (in->pressed & BTN_O) { save_game(); change(S_MENU); }
    if (in->pressed & BTN_X) {
        sfx(SFX_OK); save_game();
        if (hunt) { g_hunt_look = HUNT_LOOKS[hl_sel]; g_jlook = g_hunt_look; cur_skin = SK_JASON; }
        else cur_skin = SK_TOMMY + G.char_sel;
        change(S_INTRO);
    }
}

static void begin_play(void)
{
    switch (play_mode) {
    case UM_HUNT: game_start(M_HUNT, rnd(2), SK_JASON); break;
    case UM_SURVIVE: game_start(M_SURVIVE, cur_stage, cur_skin); break;
    case UM_RUSH: game_start(M_RUSH, STG_GRAVE, cur_skin); break;
    default: game_start(M_STORY, cur_stage, cur_skin); break;
    }
    change(S_PLAY);
    fade = 12;
}

/* ---------------------------------------------- historia (cenas) */
typedef struct { int bg; const char *cap, *txt, *a, *b; } Page;
enum { BG_NIGHT, BG_BARN, BG_WATER, BG_GRAVE, BG_STORM, BG_HAND, BG_BLACK };

static const Page PG0[] = {
    { BG_WATER, "CRYSTAL LAKE - 1957", "Os monitores se distraem. Um menino chamado Jason Voorhees se afoga no lago. Ninguém ouve seus gritos.", 0, 0 },
    { BG_BLACK, "1958", "Na Sexta-feira 13, dois monitores são assassinados. O acampamento fecha. Dizem que o lugar é amaldiçoado.", 0, 0 },
    { BG_NIGHT, "1980 - REABERTURA", "Steve reabre o acampamento. Os jovens chegam rindo. Um velho avisa: 'Estão condenados!'", "@", "npc_jenny_down" },
    { BG_NIGHT, "NO ESCURO", "Pamela Voorhees observa. 'Jason se afogou por culpa deles. Ninguém mais vai ficar neste lugar.'", "pamela_down", 0 },
    { BG_NIGHT, "FASE 1: ACAMPAMENTO", "Ache 3 chaves, liberte os amigos presos nas cabanas e fuja de carro. Ela conhece cada canto.", "@", "pamela_down" },
};
static const Page PG1[] = {
    { BG_HAND, "O LAGO", "Você achou que tinha acabado. Mas uma mão pálida sai da água e puxa você para o fundo...", "@", 0 },
    { BG_BARN, "ALGUNS ANOS DEPOIS", "Jason sobreviveu. Vive na mata, num barraco com um altar feito da cabeça da mãe. Quem entra, não volta.", "jsack_down", 0 },
    { BG_NIGHT, "NOVA TURMA", "Uma nova turma de monitores treina perto do lago. Jason, com um saco na cabeça, vai atrás deles.", "jsack_atk", "npc_mark_down" },
    { BG_NIGHT, "FASE 2: FLORESTA", "Sem luz, só a lanterna. Ache 3 galões de gás, salve quem puder e fuja de barco.", "@", "jsack_down" },
};
static const Page PG2[] = {
    { BG_BARN, "PARTE 3 - 1982", "Dois dias depois, Jason, ferido, se esconde numa fazenda perto de Crystal Lake. Uma turma chega para o fim de semana no celeiro.", "jpart3_down", 0 },
    { BG_BARN, "A MÁSCARA", "Entre os fardos de feno, ele acha uma bolsa e dentro dela, uma máscara de goleiro de hóquei. Ele a veste. Nasce o rosto do terror.", "fin_jpart3_0", 0 },
    { BG_NIGHT, "FASE 3: CELEIRO", "A fazenda está sem energia. Ache 3 fusíveis, salve os amigos presos e fuja de picape. Cuidado: há armadilhas no milharal!", "@", "jpart3_down" },
};
static const Page PG3[] = {
    { BG_WATER, "PARTE 8 - 1989", "Um navio de formatura zarpa para Nova York. Um cabo elétrico no fundo do mar acorda Jason, e o navio vira um cemitério flutuante.", "jpart8_down", 0 },
    { BG_NIGHT, "MANHATTAN", "Os sobreviventes fogem de bote até o porto. Mas Jason, coberto de lama e limo, nada atrás deles. Nova York não está pronta.", "jpart8_atk", "npc_mark_down" },
    { BG_NIGHT, "FASE 4: PORTO", "Ache 3 cartões de acesso nos armazéns, libere o píer e fuja de bote. O porto está cheio de armadilhas e barris em chamas.", "@", "jpart8_down" },
};
static const Page PG4[] = {
    { BG_GRAVE, "PARTE 6 - 1986", "Tommy Jarvis quer cremar Jason de vez. Ele cava a cova e espeta uma cerca de ferro no cadáver apodrecido.", "tommy_down", 0 },
    { BG_STORM, "O RAIO", "Um raio atinge a cerca de ferro. A terra se abre e Jason se levanta, mais forte, sem dor e sem pressa.", "jpart6_down", 0 },
    { BG_STORM, "FASE 5: CHEFE", "Não há chave, nem barco. Para acabar com ele, é preciso derrubá-lo aqui. Quando passar da metade da vida, ele fica furioso.", "@", "jpart6_atk" },
};
static const Page PG5[] = {
    { BG_BLACK, "JASON X - ANO 2455", "A Terra está arruinada. Numa estação espacial, cientistas acordam um corpo congelado. É Jason Voorhees.", "jasonx_down", 0 },
    { BG_STORM, "UBER JASON", "Nanomáquinas reconstroem o assassino, agora meio máquina. Ele não sente dor, não cansa e não perdoa. Esta é a luta final.", "jasonx_atk", 0 },
    { BG_STORM, "FASE 6: LABORATÓRIO", "Use tudo: armas, armadilhas, cada passo. Destrua o ciborgue ou será a próxima vítima.", "@", "jasonx_down" },
};
static const Page PGE[] = {
    { BG_STORM, "", "O ciborgue cai em pedaços. Nem Uber Jason aguenta você.", 0, 0 },
    { BG_NIGHT, "", "A manhã chega. Crystal Lake, a fazenda, Manhattan e o espaço... Você sobreviveu a tudo.", "@", 0 },
    { BG_WATER, "", "Nas lendas, Jason já voltou do lago, do túmulo, de Manhattan e até do inferno...", "jason_atk", 0 },
    { BG_BLACK, "", "Mas no fundo do lago...", 0, 0 },
    { BG_HAND, "", "...algo ainda respira.", 0, 0 },
    { BG_BLACK, "", "FIM  -  OBRIGADO POR JOGAR", 0, 0 },
};
static const Page PGH[] = {
    { BG_WATER, "CAÇADA", "Agora o lago é o seu lar. A voz da sua mãe sussurra: 'Mate-os, Jason...' Ki-ki-ki, ma-ma-ma.", "jason_atk", 0 },
    { BG_NIGHT, "OBJETIVO", "Cace os 7 campistas antes que o tempo acabe. Alguns estão armados. Cuidado com as armadilhas no chão!", "jason_atk", "npc_mark_down" },
};
static const Page PGS[] = {
    { BG_NIGHT, "SOBREVIVÊNCIA", "Você ficou preso em Crystal Lake. Jason caça a noite toda. Sobreviva até o amanhecer.", "@", "jason_atk" },
    { BG_NIGHT, "REGRAS", "A cada 1:30 outro Jason, de outro filme, chega. Esconda-se no mato alto, atraia-os para as armadilhas e pegue suprimentos.", "jpart6_down", "jasonx_down" },
};
static const Page PGR[] = {
    { BG_STORM, "DESAFIO DOS JASONS", "Oito Jasons dos filmes, um depois do outro, no cemitério. Entre os rounds você respira e ganha suprimentos.", "jsack_down", "jpart3_down" },
    { BG_STORM, "OS CHEFES", "Cada forma tem vida e velocidade próprias. O último é o ciborgue Jason X. Quanto mais rounds, mais pontos. Boa sorte.", "@", "jasonx_atk" },
};

static int pg_n(const Page *p, int n) { (void)p; return n; }
static const Page *story_pages(int *n)
{
    if (play_mode == UM_HUNT) { *n = 2; return PGH; }
    if (play_mode == UM_SURVIVE) { *n = 2; return PGS; }
    if (play_mode == UM_RUSH) { *n = 2; return PGR; }
    switch (cur_stage) {
    case 0: *n = 5; return PG0;
    case 1: *n = 4; return PG1;
    case 2: *n = 3; return PG2;
    case 3: *n = 3; return PG3;
    case 4: *n = 3; return PG4;
    }
    *n = 3; return PG5;
}

static void bg_story(int bg, int t)
{
    switch (bg) {
    case BG_NIGHT: night_scene(t, 0); tint_screen(0, 3); break;
    case BG_BARN:
        for (int y = 0; y < SH; y++) rectf(0, y, SW, 1, rgb(18 + y / 12, 8 + y / 20, 8));
        for (int x = 0; x < SW; x += 20) { rectf(x, 0, 2, SH, rgb(8, 4, 4)); }
        rectf(150, 12, 48, 34, rgb(10, 14, 36)); rectl(150, 12, 48, 34, rgb(60, 36, 20)); rectf(173, 12, 2, 34, rgb(60, 36, 20));
        rectf(150, 29, 48, 2, rgb(60, 36, 20));
        if ((t / 90) % 4 == 0 && t % 90 < 4) tint_screen(0xFFFF, 4);
        break;
    case BG_WATER:
        for (int y = 0; y < SH; y++) rectf(0, y, SW, 1, rgb(4, 14 + y / 5, 36 + y / 3));
        for (int i = 0; i < 10; i++) { int x = (i * 53 + 20) % SW, y = SH - ((t * (1 + i % 3) / 2 + i * 31) % SH); rectl(x, y, 3 + i % 2, 3 + i % 2, rgb(120, 170, 220)); }
        for (int i = 0; i < 4; i++) rectf(60 + i * 40 + (int)(sinf(t * 0.03f + i) * 6), 0, 2, SH, rgb(14, 40, 80));
        break;
    case BG_GRAVE: case BG_STORM: {
        for (int y = 0; y < SH; y++) rectf(0, y, SW, 1, rgb(10 + y / 14, 8 + y / 18, 22 + y / 8));
        for (int i = 0; i < 8; i++) { int x = 10 + i * 31, h = 20 + (i * 7) % 14; rectf(x, 70 - h, 3, h, rgb(10, 8, 14)); rectf(x - 4, 70 - h + 5, 11, 3, rgb(10, 8, 14)); }
        rectf(0, 70, SW, SH - 70, rgb(14, 20, 16));
        for (int i = 0; i < 7; i++) { int x = 8 + i * 36 + (i % 2) * 8, y = 74 + (i % 3) * 8; rectf(x, y, 12, 14, rgb(52, 56, 66)); rectf(x + 1, y - 2, 10, 2, rgb(52, 56, 66)); rectf(x + 2, y + 3, 8, 1, rgb(30, 32, 40)); }
        rectf(190, 20, 3, 50, rgb(6, 4, 8)); rectf(176, 34, 16, 2, rgb(6, 4, 8)); rectf(194, 44, 12, 2, rgb(6, 4, 8));   /* arvore morta */
        if (bg == BG_STORM) {
            int ph = t % 110;
            if (ph < 8) { tint_screen(0xFFFF, ph & 2 ? 6 : 3); if (ph == 0) sfx(SFX_THUNDER); }
            if (ph < 5) { int x = 120; for (int y = 0; y < 70; y += 6) { rectf(x, y, 2, 6, 0xFFFF); x += (y / 6 % 2) ? 5 : -4; } }
        } else tint_screen(0, 2);
        break; }
    case BG_HAND: {
        night_scene(t, 0); tint_screen(0, 4);
        int ph = t % 200;
        if (ph > 80) {
            int up = ph > 140 ? 6 : (ph - 80) / 10;
            rectf(176, 98, 6, 3, rgb(60, 80, 60)); rectf(177, 98 - up, 4, up, rgb(76, 98, 76));
            rectf(174, 98 - up - 4, 2, 5, rgb(76, 98, 76)); rectf(177, 98 - up - 5, 2, 6, rgb(76, 98, 76)); rectf(180, 98 - up - 4, 2, 5, rgb(76, 98, 76));
        }
        break; }
    default: cls(0); for (int i = 0; i < 16; i++) pix((i * 47 + t / 3) % SW, (i * 31) % 70, rgb(50, 50, 70)); break;
    }
}

static int utf_len(const char *s) { int n = 0; u32 c; (void)c; while (*s) { s += ((unsigned char)*s == 0xC3) ? 2 : 1; n++; } return n; }

static const Spr *page_spr(const char *nm, int *flip)
{
    *flip = 0;
    if (!nm) return 0;
    if (nm[0] == '@') return spr_get(cur_skin, D_DOWN, 0, flip);
    return spr_named(nm);
}

/* desenha uma pagina com maquina de escrever; retorna 1 quando o texto terminou */
static int draw_page(const Page *p, int t)
{
    bg_story(p->bg, t);
    int fl;
    const Spr *a = page_spr(p->a, &fl), *b = page_spr(p->b, &fl);
    if (a && b) { blit_scaled(a, 30, 78 - a->h * 3, 3, 0); blit_scaled(b, SW - 30 - b->w * 3, 78 - b->h * 3, 3, 1); }
    else if (a) blit_scaled(a, SW / 2 - a->w * 3 / 2, 78 - a->h * 3, 3, 0);
    rectf(0, 80, SW, SH - 80, rgb(0, 0, 4)); rectf(0, 80, SW, 1, C_DRED);
    if (p->cap[0]) text(8, 84, p->cap, C_YEL);
    int len = utf_len(p->txt), n = t / 2;
    char buf[200]; strncpy(buf, p->txt, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    int i = 0, c = 0;
    while (buf[i] && c < n) { i += ((unsigned char)buf[i] == 0xC3) ? 2 : 1; c++; }
    buf[i] = 0;
    if (p->cap[0]) wrap(8, 96, SW - 16, buf, 0xFFFF, 10);
    else text_c(100, buf, 0xFFFF);
    return n >= len;
}

static void frame_intro(const Input *in)
{
    int n; const Page *pg = story_pages(&n);
    if (sub >= n) { begin_play(); return; }
    int done = draw_page(&pg[sub], pg_t++);
    if (pg_t > 400) done = 1;
    if (done && (st_t / 20) % 2 == 0) text(SW - 8 - 3 * 8, 84, "X >", C_GRY);
    if (in->pressed & BTN_START) { sfx(SFX_OK); begin_play(); return; }
    if (pg_t > 10 && (in->pressed & BTN_X)) {
        sfx(SFX_BLIP);
        if (!done) pg_t = 800;
        else { sub++; pg_t = 0; if (sub >= n) { sfx(SFX_OK); begin_play(); } }
    }
}

static void frame_play(const Input *in)
{
    game_update(in);
    game_draw();
    if (in->pressed & BTN_START) { change(S_PAUSE); return; }
    if (G.result) {
        int sc = G.score;
        if (G.mode == M_HUNT) {
            if (sc > sv.best_hunt) sv.best_hunt = sc;
            if (G.kills > sv.best_kills) sv.best_kills = G.kills;
            save_game();
            change(S_HUNTRES); sub = G.result; music(G.result == 1 ? SONG_WIN : SONG_OVER);
        } else if (G.mode == M_SURVIVE || G.mode == M_RUSH) {
            int *best = G.mode == M_SURVIVE ? &sv.best_survive : &sv.best_rush;
            if (sc > *best) *best = sc;
            save_game();
            change(S_ARCADE); sub = G.result; music(G.result == 1 ? SONG_WIN : SONG_OVER);
        } else if (G.result == 1) {
            if (sc > sv.best_story) sv.best_story = sc;
            if (cur_stage + 1 > sv.unlocked && cur_stage < N_STAGES - 1) sv.unlocked = cur_stage + 1;
            if (cur_stage == N_STAGES - 1) sv.clears++;
            save_game();
            change(cur_stage == N_STAGES - 1 ? S_ENDING : S_CLEAR); music(SONG_WIN);
        } else { change(S_OVER); music(SONG_OVER); }
    }
}

static void frame_pause(const Input *in)
{
    static const char *items[] = { "CONTINUAR", "REINICIAR FASE", "SAIR PARA O MENU" };
    game_draw();
    tint_screen(0, 5);
    rectf(SW / 2 - 70, 34, 140, 68, 0); rectl(SW / 2 - 70, 34, 140, 68, C_RED);
    text_c(40, "PAUSADO", C_RED);
    int r = menu_run(items, 3, in, 60, 14);
    if (in->pressed & BTN_START) { change(S_PLAY); fade = 0; return; }
    if (r == 0) { change(S_PLAY); fade = 0; }
    else if (r == 1) begin_play();
    else if (r == 2) change(S_MENU);
}

static void frame_clear(const Input *in)
{
    cls(rgb(4, 10, 8));
    text_c(14, "FASE CONCLUÍDA!", C_GRN);
    text_c(28, STAGE_NAME[cur_stage], C_YEL);
    char b[48];
    static const char *tease[N_STAGES] = { "MAS O LAGO NÃO ESTÁ VAZIO...", "ELE AINDA VAI ACHAR A MÁSCARA...", "MAS ELE SEGUE PARA NOVA YORK...", "MAS ELE VOLTA DA COVA...", "MAS ALGO NOVO ACORDA NO FUTURO...", "" };
    text_c(38, tease[cur_stage], C_GRY);
    sprintf(b, "SALVOS: %d", G.rescued); text_c(52, b, 0xFFFF);
    sprintf(b, "PONTOS: %d", G.score); text_c(66, b, C_YEL);
    sprintf(b, "RECORDE: %d", sv.best_story); text_c(80, b, C_GRY);
    int flip; const Spr *s = spr_get(cur_skin, D_RIGHT, 0, &flip);
    blit_scaled(s, SW / 2 - s->w, 94 + (int)(sinf(st_t * 0.3f)), 2, flip);
    if ((st_t / 20) % 2 == 0) text_c(124, "X - PRÓXIMA FASE", C_GRY);
    if (st_t > 30 && (in->pressed & BTN_X)) { sfx(SFX_OK); cur_stage++; change(S_INTRO); }
}

static void frame_over(const Input *in)
{
    static const char *items[] = { "TENTAR DE NOVO", "SAIR PARA O MENU" };
    cls(rgb(20, 0, 0));
    for (int i = 0; i < 12; i++) { int x = 10 + i * 20, ln = 10 + ((i * 13 + st_t / 3) % 30); rectf(x, 0, 3, ln, C_DRED); }
    text_big(SW / 2 - 76, 30, "VOCÊ MORREU", C_RED, 2);
    text_c(60, play_mode == UM_RUSH ? "O JASON VENCEU O ROUND..." : (play_mode == UM_SURVIVE ? "NÃO DEU PARA ATÉ O AMANHECER..." : "O JASON PEGOU VOCÊ..."), C_GRY);
    if (st_t > 30) {
        int r = menu_run(items, 2, in, 84, 14);
        if (r == 0) begin_play(); else if (r == 1) change(S_MENU);
    }
}

static void frame_huntres(const Input *in)
{
    cls(rgb(12, 0, 0));
    text_big(SW / 2 - 64, 14, sub == 1 ? "MASSACRE!" : "TEMPO ESGOTADO", sub == 1 ? C_RED : C_GRY, sub == 1 ? 2 : 1);
    if (sub != 1) text_c(14 + 10, "", 0);
    char b[48];
    sprintf(b, "VÍTIMAS: %d/%d", G.kills, G.total_campers); text_c(44, b, 0xFFFF);
    sprintf(b, "PONTOS: %d", G.score); text_c(58, b, C_YEL);
    sprintf(b, "RECORDE: %d", sv.best_hunt); text_c(72, b, C_GRY);
    blit_scaled(spr_named("jason_atk"), SW / 2 - 20, 84, 2, 0);
    if ((st_t / 20) % 2 == 0) text_c(124, "X - MENU    O - DE NOVO", C_GRY);
    if (st_t > 30 && (in->pressed & BTN_X)) change(S_MENU);
    if (st_t > 30 && (in->pressed & BTN_O)) { play_mode = UM_HUNT; begin_play(); }
}

static void frame_arcade(const Input *in)
{
    int win = sub == 1;
    cls(win ? rgb(4, 10, 8) : rgb(12, 0, 0));
    char b[56];
    if (play_mode == UM_SURVIVE) text_big(SW / 2 - 56, 14, win ? "AMANHECEU!" : "ELE TE PEGOU", win ? C_GRN : C_RED, 2);
    else text_big(SW / 2 - 64, 14, win ? "VITÓRIA!" : "DERROTA", win ? C_GRN : C_RED, 2);
    if (play_mode == UM_SURVIVE) {
        int el = (G.nrounds - G.time_left) / 60; if (win) el = G.nrounds / 60;
        sprintf(b, "SOBREVIVEU %d:%02d  JASONS: %d", el / 60, el % 60, G.wave + 1); text_c(44, b, 0xFFFF);
    } else {
        int r = G.round < G.nrounds ? G.round : G.nrounds;
        sprintf(b, "ROUNDS VENCIDOS: %d/%d", r, G.nrounds); text_c(44, b, 0xFFFF);
    }
    sprintf(b, "PONTOS: %d", G.score); text_c(58, b, C_YEL);
    sprintf(b, "RECORDE: %d", play_mode == UM_SURVIVE ? sv.best_survive : sv.best_rush); text_c(72, b, C_GRY);
    int flip; const Spr *s = spr_get(cur_skin, D_RIGHT, 0, &flip);
    blit_scaled(s, SW / 2 - s->w, 86 + (int)(sinf(st_t * 0.3f)), 2, flip);
    if ((st_t / 20) % 2 == 0) text_c(124, "X - MENU    O - DE NOVO", C_GRY);
    if (st_t > 30 && (in->pressed & BTN_X)) change(S_MENU);
    if (st_t > 30 && (in->pressed & BTN_O)) begin_play();
}

static void frame_ending(const Input *in)
{
    int n = (int)(sizeof PGE / sizeof PGE[0]);
    if (sub >= n) { change(S_CREDITS); return; }
    int done = draw_page(&PGE[sub], pg_t++);
    if (sub == 4 && pg_t == 150) sfx(SFX_KIKI);
    if (sub == 5) { char b[48]; sprintf(b, "PONTOS: %d", G.score); text_c(120, b, C_YEL); }
    if (pg_t > 60 && done && (in->pressed & BTN_X || pg_t > 420)) { sub++; pg_t = 0; }
}

static void frame_howto(const Input *in)
{
    draw_menu_bg();
    rectf(6, 22, SW - 12, 106, 0); rectl(6, 22, SW - 12, 106, C_DRED);
    if (in->pressed & BTN_RIGHT) { sub = (sub + 1) % 3; sfx(SFX_BLIP); }
    if (in->pressed & BTN_LEFT) { sub = (sub + 2) % 3; sfx(SFX_BLIP); }
    if (sub == 0) {
        text_c(26, "CONTROLES", C_YEL);
        text(14, 40, "D-PAD/ANALOG", C_GRY); text(124, 40, "MOVER", 0xFFFF);
        text(14, 50, "X", C_GRY);            text(124, 50, "ATACAR", 0xFFFF);
        text(14, 60, "O (SEGURE)", C_GRY);   text(124, 60, "CORRER", 0xFFFF);
        text(14, 70, "QUADRADO", C_GRY);     text(124, 70, "USAR CURATIVO", 0xFFFF);
        text(14, 80, "TRIÂNGULO", C_GRY);    text(124, 80, "LANTERNA", 0xFFFF);
        text(14, 90, "L / R", C_GRY);        text(124, 90, "TROCAR ARMA", 0xFFFF);
        text(14, 100, "SELECT", C_GRY);      text(124, 100, "MINIMAPA", 0xFFFF);
        text(14, 110, "START", C_GRY);       text(124, 110, "PAUSAR", 0xFFFF);
    } else if (sub == 2) {
        text_c(26, "MODOS E SISTEMAS", C_YEL);
        wrap(14, 38, SW - 28, "HISTÓRIA: 6 capítulos dos filmes. SOBREVIVÊNCIA: aguente até o amanhecer; a cada 1:30 chega outro Jason. DESAFIO: 8 Jasons seguidos. Mato alto: pare para se esconder. Armadilhas no chão prendem você... e o Jason. Bússola, rádio e botas ajudam. TRIÂNGULO na seleção muda a dificuldade.", 0xFFFF, 10);
    } else {
        text_c(26, "DICAS", C_YEL);
        wrap(14, 40, SW - 28, "Jason fica mais perto quando vê a lanterna. Apague-a para se esconder, mas lembre-se da bateria. Correr gasta fôlego. Ouça o coração: quanto mais rápido, mais perto ele está. Resgate sobreviventes para ganhar vida. Ache armas (taco, pé de cabra, forcado, marreta) e colecionáveis para pontos.", 0xFFFF, 10);
        wrap(14, 92, SW - 28, "MULTIPLAYER: um PSP cria a sala e é o Jason; até 3 outros entram como sobreviventes. Ligue o WLAN do console.", C_GRY, 10);
    }
    text_c(118, "< > PÁGINA    O - VOLTAR", C_GRY);
    if (in->pressed & BTN_O) change(S_MENU);
}

static void frame_credits(const Input *in)
{
    draw_menu_bg();
    rectf(6, 22, SW - 12, 106, 0); rectl(6, 22, SW - 12, 106, C_DRED);
    text_c(28, "CRÉDITOS", C_YEL);
    text_c(46, "SEXTA-FEIRA 13  -  PSP", C_RED);
    text_c(62, "JOGO 8-BIT FEITO EM C / PSPSDK", 0xFFFF);
    text_c(74, "ARTE 8-BIT: SPRITES E TILESETS PRÓPRIOS", 0xFFFF);
    text_c(86, "FONTE: PRESS START 2P", C_GRY);
    text_c(98, "JOGO FEITO POR FÃ - SEM FINS LUCRATIVOS", C_GRY);
    text_c(116, "O - VOLTAR", C_GRY);
    if (in->pressed & (BTN_O | BTN_X)) change(S_MENU);
}

/* ------------------------------------------------------------- multiplayer */
static void frame_mpmenu(const Input *in)
{
    static const char *items[] = { "CRIAR SALA (SER O JASON)", "ENTRAR EM UMA SALA", "VOLTAR" };
    draw_menu_bg();
    rectf(10, 26, SW - 20, 100, 0); rectl(10, 26, SW - 20, 100, C_DRED);
    text_c(30, "MULTIPLAYER AD HOC", C_YEL);
    int r = menu_run(items, 3, in, 50, 14);
    wrap(16, 96, SW - 32, "2 a 4 PSPs com WLAN ligado. O anfitrião é o Jason; os outros são sobreviventes.", C_GRY, 10);
    if (in->pressed & BTN_O) change(S_MENU);
    if (r == 0) { mp_lobby_enter(1); change(S_MPLOBBY); }
    else if (r == 1) { mp_lobby_enter(0); change(S_MPLOBBY); }
    else if (r == 2) change(S_MENU);
}

static void frame_mplobby(const Input *in)
{
    mp_lobby_frame(in);
    mp_lobby_draw();
    if (mp_lobby_exit()) { mp_leave(); change(S_MPMENU); return; }
    if (mp_lobby_started()) { mp_game_begin(); change(S_MPPLAY); fade = 12; }
}

static void frame_mpplay(const Input *in)
{
    game_update(in);
    game_draw();
    if (in->pressed & BTN_START) quit_ask = !quit_ask;
    if (quit_ask) {
        rectf(SW / 2 - 70, 48, 140, 36, 0); rectl(SW / 2 - 70, 48, 140, 36, C_RED);
        text_c(54, "SAIR DA PARTIDA?", C_YEL);
        text_c(68, "X - SIM    O - NÃO", 0xFFFF);
        if (in->pressed & BTN_X) { mp_leave(); change(S_MPMENU); return; }
        if (in->pressed & BTN_O) quit_ask = 0;
    }
    if (G.result) { change(S_MPRES); sub = G.result; music(sub == 1 ? SONG_WIN : SONG_OVER); }
}

static void frame_mpres(const Input *in)
{
    cls(rgb(8, 0, 12));
    const char *t1 = sub == 1 ? "VITÓRIA!" : sub == 2 ? "DERROTA" : "CONEXÃO PERDIDA";
    text_big(SW / 2 - text_w(t1), 24, t1, sub == 1 ? C_GRN : C_RED, 2);
    const char *t2 = sub == 3 ? "O anfitrião saiu da partida." :
        G.is_jason_player ? (sub == 1 ? "Nenhum sobrevivente restou." : "Os sobreviventes escaparam.")
                          : (sub == 1 ? "Vocês sobreviveram à noite!" : "Jason pegou todos...");
    text_c(64, t2, 0xFFFF);
    if ((st_t / 20) % 2 == 0) text_c(110, "X - CONTINUAR", C_GRY);
    if (st_t > 30 && (in->pressed & BTN_X)) { mp_leave(); change(S_MPMENU); }
}

/* ------------------------------------------------------------- loop */
void app_frame(const Input *in)
{
    st_t++;
    switch (st) {
    case S_TITLE: draw_title(in); break;
    case S_MENU: frame_menu(in); break;
    case S_SELECT: frame_select(in); break;
    case S_INTRO: frame_intro(in); break;
    case S_PLAY: frame_play(in); break;
    case S_PAUSE: frame_pause(in); break;
    case S_CLEAR: frame_clear(in); break;
    case S_OVER: frame_over(in); break;
    case S_ENDING: frame_ending(in); break;
    case S_HUNTRES: frame_huntres(in); break;
    case S_ARCADE: frame_arcade(in); break;
    case S_HOWTO: frame_howto(in); break;
    case S_CREDITS: frame_credits(in); break;
    case S_MPMENU: frame_mpmenu(in); break;
    case S_MPLOBBY: frame_mplobby(in); break;
    case S_MPPLAY: frame_mpplay(in); break;
    case S_MPRES: frame_mpres(in); break;
    }
    if (fade > 0) { tint_screen(0, fade > 8 ? 8 : fade); fade--; }
}
