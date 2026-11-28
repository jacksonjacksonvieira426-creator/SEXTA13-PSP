#include "game.h"
#include <string.h>

u8 map[MH][MW];
int map_w = MW, map_h = MH;
static u32 rs = 1;
void rnd_seed(u32 s) { rs = s ? s : 1; }
u32 rnd32(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int rnd(int n) { return n <= 0 ? 0 : (int)(rnd32() % (u32)n); }

static int tile_solid(int t)
{
    switch (t) {
    case T_TREE: case T_PINE: case T_WATER0: case T_WATER1: case T_WALL: case T_WINDOW: case T_BED: case T_TABLE:
    case T_CRATE: case T_GRAVE: case T_CROSS: case T_FENCE: case T_ROCK: case T_BUSH: case T_FIRE0: case T_FIRE1:
    case T_CAR: case T_BOAT: case T_BRICK: case T_ALTAR:
    case T_SHORE0: case T_SHORE1: case T_STUMP: case T_LOG: case T_TENT: case T_LAMP: case T_SIGN:
    case T_DEADTREE: case T_STATUE: case T_WELL: case T_BARREL:
    case T_BIRCH: case T_BENCH: case T_GENERATOR: case T_CANOE: case T_TRASH: case T_TARGET: case T_FIREPLACE: case T_BRAMBLE:
        return 1;
    }
    return 0;
}
int tile_blocked(int tx, int ty) { if (tx < 0 || ty < 0 || tx >= map_w || ty >= map_h) return 1; return tile_solid(map[ty][tx]); }
int solid_at(float x, float y)
{
    int tx = (int)floorf(x / TS), ty = (int)floorf(y / TS);
    if (tx < 0 || ty < 0 || tx >= map_w || ty >= map_h) return 1;
    return tile_solid(map[ty][tx]);
}

static void fillr(int x, int y, int w, int h, int t)
{
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < map_w && j < map_h) map[j][i] = (u8)t;
}
static void setm(int x, int y, int t) { if (x >= 0 && y >= 0 && x < map_w && y < map_h) map[y][x] = (u8)t; }

static void cabin(int x, int y, int w, int h, int doorx, int wall, int floor)
{
    fillr(x, y, w, h, wall);
    fillr(x + 1, y + 1, w - 2, h - 2, floor);
    setm(doorx, y + h - 1, T_DOOR);
    if (wall == T_WALL) {
        setm(x + 2, y, T_WINDOW); setm(x + w - 3, y, T_WINDOW);
        setm(x, y + h / 2, T_WINDOW); setm(x + w - 1, y + h / 2, T_WINDOW);
        setm(x + 2, y + h - 1, T_WINDOW); setm(x + w - 3, y + h - 1, T_WINDOW);
    }
    if (floor == T_FLOOR) {
        setm(x + 1, y + 1, T_BED); setm(x + 2, y + 1, T_BED);
        setm(x + w - 3, y + 2, T_TABLE);
        setm(x + w - 2, y + 1, T_CRATE);
        if (w > 8) fillr(x + 3, y + h - 3, 3, 1, T_CARPET);
        if (w > 8) setm(x + 4, y + 1, T_FIREPLACE);
    }
    if (G.cab_n < 12) { G.cabx[G.cab_n] = x; G.caby[G.cab_n] = y; G.cabw[G.cab_n] = w; G.cabh[G.cab_n] = h; G.cab_n++; }
}


/* ---------------- decoracao ---------------- */
static int natural(int t)
{
    switch (t) {
    case T_GRASS: case T_GRASS2: case T_TREE: case T_PINE: case T_BUSH: case T_ROCK: case T_CROSS:
    case T_FLOWERS: case T_TALL: case T_LEAVES: case T_MUSH: case T_SAND: case T_GRAVE: case T_BIRCH: case T_ROCKS: case T_BRAMBLE:
        return 1;
    }
    return 0;
}
static int is_grass(int x, int y) { return x > 1 && y > 1 && x < map_w - 2 && y < map_h - 2 && (map[y][x] == T_GRASS || map[y][x] == T_GRASS2); }
static void deco(int x, int y, int t) { if (is_grass(x, y)) map[y][x] = (u8)t; }
static void prop(int x, int y, int t) { if (x > 1 && y > 1 && x < map_w - 2 && y < map_h - 2 && natural(map[y][x])) map[y][x] = (u8)t; }
static void patch(int t, int cx, int cy, int r, int dens)
{
    for (int y = cy - r; y <= cy + r; y++) for (int x = cx - r; x <= cx + r; x++)
        if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && rnd(100) < dens) deco(x, y, t);
}
static void patches(int t, int n, int r, int dens)
{
    for (int i = 0; i < n; i++) patch(t, 3 + rnd(map_w - 6), 3 + rnd(map_h - 6), r, dens);
}
static void scatter(int t, int n)
{
    for (int i = 0; i < n; i++) deco(3 + rnd(map_w - 6), 3 + rnd(map_h - 6), t);
}
/* troca arvores/pedras por algo andavel numa area (clareira) */
static void clear_area(int x, int y, int w, int h, int t)
{
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
        if (i > 1 && j > 1 && i < map_w - 2 && j < map_h - 2 && natural(map[j][i])) map[j][i] = (u8)t;
}

static u8 reach[MH][MW];
int map_reach(int tx, int ty) { return tx >= 0 && ty >= 0 && tx < map_w && ty < map_h && reach[ty][tx]; }
void map_calc_reach(int sx, int sy)
{
    static short q[MW * MH];
    memset(reach, 0, sizeof reach);
    int h = 0, t = 0;
    if (tile_blocked(sx, sy)) return;
    reach[sy][sx] = 1; q[t++] = (short)(sy * MW + sx);
    while (h < t) {
        int c = q[h++], x = c % MW, y = c / MW;
        static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int nx = x + dx[k], ny = y + dy[k];
            if (nx < 0 || ny < 0 || nx >= map_w || ny >= map_h || reach[ny][nx] || tile_blocked(nx, ny)) continue;
            reach[ny][nx] = 1; q[t++] = (short)(ny * MW + nx);
        }
    }
}

static void beach(const int *edge, int dock_y)
{
    for (int y = 2; y < map_h - 2; y++) {
        int e = edge[y];
        for (int k = 1; k <= 3; k++) {
            int x = e - k;
            if (x < 2) continue;
            if (k == 3 && rnd(2)) continue;
            if (natural(map[y][x]) && map[y][x] != T_GRAVE) map[y][x] = T_SAND;
        }
        if (e < map_w && map[y][e] == T_WATER0) map[y][e] = (rnd(3) ? T_SHORE0 : T_SHORE1);
    }
    if (dock_y > 0) {
        int e = edge[dock_y] > edge[dock_y + 1] ? edge[dock_y] : edge[dock_y + 1];
        for (int x = e - 1; x < e + 5; x++) { setm(x, dock_y, T_DOCK); setm(x, dock_y + 1, T_DOCK); }
    }
}

static void place_lamps_row(int y, int x0, int x1, int step)
{
    for (int x = x0; x < x1; x += step) deco(x, y, T_LAMP);
}

static void decor_camp(int stage, const int *edge)
{
    int pine = stage == 1;
    int fx = pine ? 20 : 18, fy = 33;
    if (!pine) {
        beach(edge, 28);
        patches(T_FLOWERS, 14, 3, 45);
        patches(T_TALL, 16, 3, 40);
        place_lamps_row(17, 9, 52, 9);
        place_lamps_row(38, 13, 52, 9);
        for (int y = 22; y < 36; y += 6) { deco(28, y, T_LAMP); deco(33, y + 3, T_LAMP); }
        /* poço no centro do acampamento */
        clear_area(26, 21, 2, 2, T_GRASS); prop(27, 21, T_WELL);
        prop(7, 17, T_SIGN); prop(8, 35, T_SIGN); prop(5, 34, T_BARREL);
    } else {
        beach(edge, 0);
        patches(T_LEAVES, 26, 4, 70);
        patches(T_TALL, 14, 3, 40);
        patches(T_MUSH, 10, 2, 35);
        patches(T_PUDDLE, 8, 1, 90);
        scatter(T_STUMP, 16); scatter(T_LOG, 12); scatter(T_DEADTREE, 10); scatter(T_MUSH, 20);
        place_lamps_row(17, 12, 44, 12);
        place_lamps_row(38, 16, 44, 12);
        prop(8, 35, T_SIGN); prop(7, 17, T_SIGN);
    }
    /* clareira da fogueira com toras e barracas */
    clear_area(fx - 5, fy - 1, 11, 3, T_GRASS);
    prop(fx - 2, fy, T_LOG); prop(fx + 2, fy, T_LOG);
    prop(fx, fy - 1, T_STUMP);
    prop(fx - 4, fy + 1, T_TENT); prop(fx + 4, fy + 1, T_TENT);
    prop(fx - 4, fy - 1, T_BARREL); prop(fx + 4, fy - 1, T_BARREL);
    if (!pine) {
        prop(fx - 3, fy + 1, T_BENCH); prop(fx + 3, fy + 1, T_BENCH);
        prop(fx - 3, fy - 2, T_BENCH); prop(fx + 3, fy - 2, T_BENCH);
        prop(38, 39, T_TARGET); prop(40, 39, T_TARGET);
        for (int y = 12; y < map_h - 8; y += 9) { int x = edge[y] - 2; if (x > 2 && map[y][x] == T_SAND) setm(x, y, T_CANOE); }
    } else {
        prop(fx - 3, fy + 1, T_BENCH); prop(fx + 3, fy + 1, T_BENCH);
    }
    /* barris junto das portas */
    for (int c = 0; c < G.cab_n; c++) {
        int dx = -1;
        for (int x = G.cabx[c]; x < G.cabx[c] + G.cabw[c]; x++) if (map[G.caby[c] + G.cabh[c] - 1][x] == T_DOOR) dx = x;
        if (dx < 0) continue;
        int by = G.caby[c] + G.cabh[c];
        deco(dx + 2, by, (c % 3 == 0) ? T_GENERATOR : T_BARREL);
        if (rnd(2)) deco(dx - 2, by, (c % 2) ? T_TRASH : T_CRATE);
        deco(dx + 3, by, T_BARREL);
        if (c % 2 == 0) deco(dx - 3, by + 1, T_BENCH);
    }
}

static void boss_map(void)
{
    map_w = 40; map_h = 32;
    for (int y = 0; y < map_h; y++) for (int x = 0; x < map_w; x++) map[y][x] = rnd(6) == 0 ? T_GRASS2 : T_GRASS;
    for (int x = 0; x < map_w; x++) { map[0][x] = T_FENCE; map[map_h - 1][x] = T_FENCE; }
    for (int y = 0; y < map_h; y++) { map[y][0] = T_FENCE; map[y][map_w - 1] = T_FENCE; }
    for (int y = 3; y < map_h - 3; y += 4)
        for (int x = 3; x < map_w - 3; x += 4) {
            if (x > 11 && x < 29 && y > 6 && y < 22) continue;
            if (rnd(10) < 7) setm(x + rnd(2), y + rnd(2), rnd(3) ? T_GRAVE : T_CROSS);
        }
    for (int i = 0; i < 18; i++) setm(2 + rnd(map_w - 4), 2 + rnd(map_h - 4), rnd(2) ? T_PINE : T_ROCK);
    cabin(14, 7, 12, 10, 20, T_BRICK, T_FLOOR2);
    fillr(15, 8, 10, 8, T_FLOOR2);
    setm(20, 9, T_ALTAR); setm(16, 9, T_BONES); setm(23, 14, T_BONES); setm(17, 14, T_BONES);
    setm(19, 16, T_DOOR); setm(20, 16, T_DOOR);
    fillr(19, 17, 3, 8, T_DIRT);
    setm(14 + 6, 16, T_DOOR); setm(21, 16, T_DOOR);
    /* abertura larga (2 tiles) */
    setm(19, 16, T_BRICK);
    G.fire_n = 0;
    int fx[4] = { 5, 34, 5, 34 }, fy[4] = { 5, 5, 26, 26 };
    for (int i = 0; i < 4; i++) { fillr(fx[i] - 1, fy[i] - 1, 3, 3, T_GRASS); setm(fx[i], fy[i], T_FIRE0); G.fire_x[G.fire_n] = fx[i]; G.fire_y[G.fire_n] = fy[i]; G.fire_n++; }
    fillr(19, 17, 4, 9, T_COBBLE);
    fillr(17, 25, 8, 1, T_COBBLE);
    for (int y = 18; y <= 24; y += 3) { prop(18, y, T_STATUE); prop(23, y, T_STATUE); }
    for (int y = 19; y <= 25; y += 3) { prop(18, y, T_LAMP); prop(23, y, T_LAMP); }
    prop(17, 12, T_LAMP); prop(26, 12, T_LAMP); prop(13, 17, T_STATUE); prop(26, 17, T_STATUE);
    patches(T_TALL, 14, 2, 45);
    patches(T_PUDDLE, 9, 1, 90);
    scatter(T_DEADTREE, 12); scatter(T_STUMP, 5);
    fillr(18, 26, 5, 4, T_GRASS);
    G.spawn_x = 20 * TS + 8; G.spawn_y = 27 * TS; G.jx = 20 * TS + 8; G.jy = 12 * TS;
    G.exit_x = -999; G.exit_y = -999;
    G.cab_n = 0;
}

void map_gen(int stage, int seed)
{
    rnd_seed(seed * 2654435761u + 77);
    G.cab_n = 0; G.fire_n = 0;
    map_w = MW; map_h = MH;
    if (stage == 2) { boss_map(); map_calc_reach(G.spawn_x / TS, G.spawn_y / TS); return; }
    int pine = stage == 1;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) map[y][x] = rnd(5) == 0 ? T_GRASS2 : T_GRASS;
    /* arvores aleatorias */
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        int r = rnd(100), d = pine ? 20 : 11;
        if (r < d) map[y][x] = pine ? (rnd(4) ? T_PINE : T_TREE) : (rnd(4) == 0 ? T_BIRCH : (rnd(3) ? T_TREE : T_PINE));
        else if (r < d + 3) map[y][x] = (pine && rnd(3) == 0) ? T_BRAMBLE : T_BUSH;
        else if (r < d + 5) map[y][x] = rnd(3) == 0 ? T_ROCKS : T_ROCK;
        else if (r < d + 6 && !pine) map[y][x] = T_CROSS;
    }
    for (int x = 0; x < MW; x++) for (int k = 0; k < 2; k++) { map[k][x] = pine ? T_PINE : T_TREE; map[MH - 1 - k][x] = pine ? T_PINE : T_TREE; }
    for (int y = 0; y < MH; y++) for (int k = 0; k < 2; k++) { map[y][k] = pine ? T_PINE : T_TREE; map[y][MW - 1 - k] = pine ? T_PINE : T_TREE; }
    /* lago */
    int edge[MH];
    for (int y = 0; y < MH; y++) {
        int base = stage == 0 ? 53 : 50;
        if (stage == 1) base += (y > 14 && y < 34) ? -3 + (int)(3 * sinf(y * 0.5f)) : 6;
        edge[y] = base + rnd(3);
        for (int x = edge[y]; x < MW; x++) map[y][x] = T_WATER0;
        if (edge[y] < MW) for (int k = 1; k <= 2; k++) if (edge[y] - k > 0 && rnd(2)) map[y][edge[y] - k] = T_GRASS;
    }
    /* estradas */
    int rx1 = stage == 0 ? 3 : 4, rx2 = stage == 0 ? 50 : 42;
    fillr(rx1 - 1, 17, rx2 - rx1 + 2, 4, T_GRASS);
    fillr(rx1 - 1, 35, rx2 - rx1 + 2, 4, T_GRASS);
    fillr(29, 17, 4, 22, T_GRASS);
    fillr(rx1, 18, rx2 - rx1, 2, T_DIRT);
    fillr(rx1, 36, rx2 - rx1, 2, T_DIRT);
    fillr(30, 18, 2, 20, T_DIRT);
    /* cabanas */
    static const int ax[2][6] = { { 6, 22, 38, 6, 22, 38 }, { 8, 32, 6, 26, 0, 0 } };
    static const int ay[2][6] = { { 6, 6, 6, 24, 24, 24 }, { 6, 6, 24, 24, 0, 0 } };
    int nc = stage == 0 ? 6 : 4;
    for (int i = 0; i < nc; i++) {
        int x = ax[stage][i], y = ay[stage][i], w = 10, h = 8;
        fillr(x - 2, y - 2, w + 4, h + 4, T_GRASS);
        int dx = x + 3 + rnd(4);
        int road = y < 20 ? 18 : 36;
        fillr(dx, y + h, 1, road - (y + h) + 1, T_DIRT);
        cabin(x, y, w, h, dx, T_WALL, T_FLOOR);
    }
    /* fogueira */
    int fx = stage == 1 ? 20 : 18, fy = 33;
    fillr(fx - 2, fy - 1, 5, 3, T_GRASS); setm(fx, fy, T_FIRE0);
    setm(fx - 2, fy, T_ROCK); setm(fx + 2, fy, T_ROCK);
    G.fire_x[G.fire_n] = fx; G.fire_y[G.fire_n] = fy; G.fire_n++;
    /* saida */
    if (stage == 0) {
        setm(2, 18, T_CAR); setm(2, 19, T_DIRT);
        G.exit_x = 2 * TS + 8; G.exit_y = 18 * TS + 8;
        G.spawn_x = 5 * TS + 8; G.spawn_y = 37 * TS; G.jx = 48 * TS; G.jy = 19 * TS;
    } else {
        int y = 26;
        fillr(36, y, edge[y] - 36, 1, T_DIRT);
        fillr(edge[y] - 8, y - 1, 8, 3, T_GRASS); fillr(edge[y] - 8, y, 8, 1, T_DIRT);
        for (int x = edge[y] - 1; x < edge[y] + 3; x++) setm(x, y, T_DOCK);
        setm(edge[y] + 3, y, T_BOAT);
        G.exit_x = (edge[y] + 3) * TS + 8; G.exit_y = y * TS + 8;
        G.spawn_x = 6 * TS + 8; G.spawn_y = 37 * TS; G.jx = 46 * TS; G.jy = 10 * TS;
    }
    decor_camp(stage, edge);
    /* garante espaco de spawn */
    fillr(G.spawn_x / TS - 1, G.spawn_y / TS - 2, 3, 3, T_DIRT);
    fillr(G.jx / TS - 1, G.jy / TS - 1, 3, 3, T_GRASS);
    map_calc_reach(G.spawn_x / TS, G.spawn_y / TS);
}
