/* Plataforma de teste no PC: roteiro de entradas + capturas PPM */
#include "game.h"
#include <unistd.h>
typedef struct { int a, b; u32 keys; } Hold;
typedef struct { int f; char path[200]; } Shot;
static Hold holds[4000]; static int nh = 0;
static int zr_a = -1, zr_b = -1; static u32 zr_s = 1;
static Shot shots[400]; static int ns = 0;
static int frame = 0, running = 1, maxf = 600;
static u32 prev = 0;
static char outdir[160] = ".";

static u32 parse_keys(const char *s)
{
    u32 k = 0;
    for (; *s; s++) switch (*s) {
        case 'U': k |= BTN_UP; break; case 'D': k |= BTN_DOWN; break; case 'L': k |= BTN_LEFT; break; case 'R': k |= BTN_RIGHT; break;
        case 'x': k |= BTN_X; break; case 'o': k |= BTN_O; break; case 'q': k |= BTN_SQ; break; case 't': k |= BTN_TRI; break;
        case 'l': k |= BTN_L; break; case 'r': k |= BTN_R; break; case 'S': k |= BTN_START; break; case 'E': k |= BTN_SEL; break;
    }
    return k;
}
int plat_running(void) { return running && frame < maxf; }
void plat_quit(void) { running = 0; }
void plat_poll(Input *in)
{
    u32 h = 0;
    for (int i = 0; i < nh; i++) if (frame >= holds[i].a && frame < holds[i].b) h |= holds[i].keys;
    if (frame >= zr_a && frame < zr_b) { if (frame % 7 == 0) { zr_s = zr_s * 1664525u + 1013904223u; } h |= (zr_s >> 8) & 0xFFF; h &= ~(BTN_START | BTN_SEL) | (((zr_s >> 20) & 15) == 0 ? (BTN_START|BTN_SEL) : 0); }
    in->held = h; in->pressed = h & ~prev; prev = h; in->ax = in->ay = 0;
}
static void save_ppm(const char *p)
{
    FILE *f = fopen(p, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) {
        u16 c = fb[i]; u8 rgb3[3] = { (u8)(((c >> 11) & 31) * 255 / 31), (u8)(((c >> 5) & 63) * 255 / 63), (u8)((c & 31) * 255 / 31) };
        fwrite(rgb3, 1, 3, f);
    }
    fclose(f);
}
void plat_present(void)
{
    for (int i = 0; i < ns; i++) if (shots[i].f == frame) { char p[300]; snprintf(p, sizeof p, "%s/%s", outdir, shots[i].path); save_ppm(p); }
    static int16_t buf[735 * 2]; static int peak = 0;
    audio_mix(buf, 735);
    for (int i = 0; i < 1470; i++) { int v = abs(buf[i]); if (v > peak) peak = v; }
    if (frame % 600 == 599) fprintf(stderr, "[f%d audio peak %d]\n", frame, peak);
    frame++;
}
static u8 savebuf[256]; static int savelen = 0;
int plat_save(const void *d, int n) { memcpy(savebuf, d, n); savelen = n; return 0; }
int plat_load(void *d, int n) { if (savelen != n) return -1; memcpy(d, savebuf, n); return 0; }

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "uso: host script outdir maxframes\n"); return 1; }
    FILE *f = fopen(argv[1], "r"); char line[300];
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == 'H') { char k[40] = ""; sscanf(line + 1, "%d %d %39s", &holds[nh].a, &holds[nh].b, k); holds[nh].keys = parse_keys(k); nh++; }
        else if (line[0] == 'Z') { sscanf(line + 1, "%d %d %u", &zr_a, &zr_b, &zr_s); }
        else if (line[0] == 'P') { sscanf(line + 1, "%d %199s", &shots[ns].f, shots[ns].path); ns++; }
    }
    snprintf(outdir, sizeof outdir, "%s", argv[2]); maxf = atoi(argv[3]);
    gfx_init(); audio_init(); app_init();
    Input in; memset(&in, 0, sizeof in);
    int slow = getenv("NET_ID") != NULL;
    while (plat_running()) { plat_poll(&in); app_frame(&in); plat_present(); if (slow) usleep(3000); }
    fprintf(stderr, "fim frame=%d\n", frame);
    return 0;
}
