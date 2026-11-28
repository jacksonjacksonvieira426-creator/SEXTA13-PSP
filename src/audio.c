/* Sintetizador chiptune: 2 pulsos + triangulo + ruido, tudo gerado em codigo (sem arquivos de audio). */
#include "game.h"

#define SR 44100
int g_music_vol = 70;

typedef struct { int steps_per_min; int loop; const char *lead, *arp, *bass, *drum; } Song;

static const Song SONGS[] = {
 /* NONE */ {0,0,"","","",""},
 /* TITLE */ {230,1,
   "E5 . . . D#5 . . . E5 . . . B4 . . . C5 . . . B4 . . . A4 . . . . . . -",
   "A3 C4 E4 C4 A3 C4 E4 C4 A3 C4 E4 C4 A3 C4 E4 C4 F3 A3 C4 A3 F3 A3 C4 A3 E3 G#3 B3 G#3 E3 G#3 B3 G#3",
   "A2 . . . . . A2 . A2 . . . . . E3 . F2 . . . . . F2 . E2 . . . . . . .",
   "k . h . k . h h k . h . k . h h k . h . k . h h k . h . k h h h"},
 /* STAGE */ {190,1,
   ". . . . . . . . E4 . . . . . . . . . . . . . . . D#4 . . . . . . . . . . . . . . . . . . . B3 . . . . . . . . . . . . . . .",
   "A3 . E4 . A3 . E4 . A3 . E4 . A3 . E4 . F3 . C4 . F3 . C4 . E3 . B3 . E3 . B3 .",
   "A1 . . . . . . . . . . . . . . . F1 . . . . . . . . . . . . . . . E1 . . . . . . . . . . . . . . . D#1 . . . . . . . . . . . . . . .",
   "k . . . . . . . k . . . . . . . k . . . . . . . k . . . . . . ."},
 /* CHASE */ {360,1,
   "E5 D#5 E5 D#5 E5 B4 D5 C5 A4 . . . . . . . C5 B4 C5 B4 C5 G4 B4 A4 G#4 . . . . . . .",
   "A3 A3 E4 A3 A3 E4 A3 E4 A3 A3 E4 A3 A3 E4 A3 E4",
   "A2 A2 A3 A2 A2 A3 A2 A3 A2 A2 A3 A2 A2 A3 A2 A3 F2 F2 F3 F2 F2 F3 F2 F3 E2 E2 E3 E2 E2 E3 E2 E3",
   "k h k h k h k h"},
 /* BOSS */ {330,1,
   "D5 . D5 C#5 D5 . F5 . E5 . D5 . C#5 . A4 . A#4 . A#4 A4 A#4 . D5 . C5 . A#4 . A4 . G4 .",
   "D3 F3 A3 F3 D3 F3 A3 F3 A#2 D3 F3 D3 A#2 D3 F3 D3",
   "D2 D2 D3 D2 D2 D2 F2 D2 A#1 A#1 A#2 A#1 A#1 A#1 C2 A#1",
   "k h h h k h k h"},
 /* WIN */ {260,0,
   "C5 . E5 . G5 . C6 . . . G5 . C6 . . . . .",
   "C4 E4 G4 E4 C4 E4 G4 E4 C4 E4 G4 E4 C4 E4 G4 E4",
   "C3 . . . G2 . . . C3 . . . C3 . . .",
   "k . h . k . h . k . h . k . . ."},
 /* OVER */ {150,0,
   "A4 . . . G#4 . . . G4 . . . F#4 . . . F4 . . . . . . . . . . . . . . .",
   "A2 . . . . . . . G#2 . . . . . . . G2 . . . . . . . F2 . . . . . . .",
   "A1 . . . . . . . . . . . . . . . F1 . . . . . . . . . . . . . . . .",
   ". . . . . . . . . . . . . . . ."},
 /* LOBBY */ {210,1,
   "A4 . C5 . E5 . C5 . A4 . C5 . E5 . G5 . F4 . A4 . C5 . A4 . F4 . E4 . G#4 . B4 .",
   "A2 . E3 . A2 . E3 . A2 . E3 . A2 . E3 . F2 . C3 . F2 . C3 . E2 . B2 . E2 . B2 .",
   "A2 . . . A2 . . . A2 . . . A2 . . . F2 . . . F2 . . . E2 . . . E2 . . .",
   "k . h . k . h . k . h . k . h h"},
};

typedef struct { int n; int note[96]; } Track;
typedef struct { Track t[4]; int sps; int loop; } Pat;
static Pat pat; static volatile int cur_song = 0, req_song = 0;
static int step, step_pos; static float ph[4]; static float env[4]; static int cur_note[4];
static unsigned lfsr = 0x7fff;

static int parse_note(const char *t)
{
    static const int semi[7] = { 9, 11, 0, 2, 4, 5, 7 }; /* A B C D E F G */
    if (t[0] == '.') return -1;
    if (t[0] == '-') return -2;
    if (t[0] < 'A' || t[0] > 'G') return -1;
    int s = semi[t[0] - 'A'], i = 1;
    if (t[i] == '#') { s++; i++; }
    int o = t[i] - '0';
    return 12 * (o + 1) + s;
}
static void parse_track(Track *tr, const char *s, int drums)
{
    tr->n = 0;
    const char *p = s;
    while (*p && tr->n < 96) {
        while (*p == ' ') p++;
        if (!*p) break;
        char tok[8]; int k = 0;
        while (*p && *p != ' ' && k < 7) tok[k++] = *p++;
        tok[k] = 0;
        if (drums) tr->note[tr->n++] = tok[0] == 'k' ? 1 : tok[0] == 'h' ? 2 : 0;
        else tr->note[tr->n++] = parse_note(tok);
    }
}
static void load_song(int id)
{
    const Song *s = &SONGS[id];
    parse_track(&pat.t[0], s->lead, 0); parse_track(&pat.t[1], s->arp, 0);
    parse_track(&pat.t[2], s->bass, 0); parse_track(&pat.t[3], s->drum, 1);
    pat.sps = s->steps_per_min ? (SR * 60 / s->steps_per_min) : SR; pat.loop = s->loop;
    step = 0; step_pos = 0; for (int i = 0; i < 4; i++) { cur_note[i] = -2; env[i] = 0; }
    cur_song = id;
}

/* ---- sfx ---- */
typedef struct { float f0, f1; int ms; int type; float vol; } Seg;   /* type 0 pulse50 1 pulse25 2 noise 3 tri */
static const Seg S_BLIP[] = { {880,880,40,0,0.5f}, {0,0,0,0,0} };
static const Seg S_OK[] = { {660,660,50,0,0.5f}, {990,990,80,0,0.5f}, {0,0,0,0,0} };
static const Seg S_SLASH[] = { {3000,600,110,2,0.55f}, {0,0,0,0,0} };
static const Seg S_HIT[] = { {900,200,60,2,0.8f}, {160,70,120,1,0.7f}, {0,0,0,0,0} };
static const Seg S_HURT[] = { {500,120,260,1,0.7f}, {0,0,0,0,0} };
static const Seg S_PICK[] = { {523,523,50,0,0.5f}, {659,659,50,0,0.5f}, {784,784,50,0,0.5f}, {1047,1047,120,0,0.5f}, {0,0,0,0,0} };
static const Seg S_DEATH[] = { {440,60,700,1,0.7f}, {1200,100,300,2,0.5f}, {0,0,0,0,0} };
static const Seg S_KIKI[] = { {5200,4000,70,2,0.45f}, {0,0,60,2,0}, {5200,4000,70,2,0.45f}, {0,0,60,2,0}, {5200,4000,70,2,0.45f},
                              {0,0,160,2,0}, {900,700,170,2,0.5f}, {0,0,60,2,0}, {900,700,170,2,0.5f}, {0,0,60,2,0}, {900,700,260,2,0.5f}, {0,0,0,0,0} };
static const Seg S_HEART[] = { {70,55,80,3,0.9f}, {0,0,70,3,0}, {60,45,110,3,0.9f}, {0,0,0,0,0} };
static const Seg S_CLICK[] = { {1800,1800,12,2,0.5f}, {0,0,0,0,0} };
static const Seg S_DOOR[] = { {200,90,200,2,0.4f}, {0,0,0,0,0} };
static const Seg S_HEAL[] = { {440,440,60,3,0.8f}, {554,554,60,3,0.8f}, {659,659,60,3,0.8f}, {880,880,160,3,0.8f}, {0,0,0,0,0} };
static const Seg S_THUNDER[] = { {1500,150,900,2,0.8f}, {0,0,0,0,0} };
static const Seg S_ESC[] = { {523,523,90,0,0.5f}, {659,659,90,0,0.5f}, {784,784,90,0,0.5f}, {1047,1047,90,0,0.5f}, {784,784,90,0,0.5f}, {1047,1047,260,0,0.5f}, {0,0,0,0,0} };
static const Seg *SFXT[] = { S_BLIP, S_OK, S_SLASH, S_HIT, S_HURT, S_PICK, S_DEATH, S_KIKI, S_HEART, S_CLICK, S_DOOR, S_HEAL, S_THUNDER, S_ESC };
typedef struct { const Seg *seg; int idx, pos; float ph; float held; unsigned nclk; } SV;
static SV sv[4];
static volatile int q[16]; static volatile int qh = 0, qt = 0;

void audio_init(void) { load_song(0); }
void music(int song) { req_song = song; }
void sfx(int id) { int n = (qh + 1) & 15; if (n != qt) { q[qh] = id; qh = n; } }

static float ftab[128]; static int ftab_ok;
static float fr(int m) { if (!ftab_ok) { for (int i = 0; i < 128; i++) ftab[i] = 440.0f * powf(2.0f, (i - 69) / 12.0f); ftab_ok = 1; } return ftab[m & 127]; }

void audio_mix(int16_t *out, int frames)
{
    if (req_song != cur_song) load_song(req_song);
    while (qt != qh) {
        int id = q[qt]; qt = (qt + 1) & 15;
        int best = 0;
        for (int i = 0; i < 4; i++) if (!sv[i].seg) { best = i; break; }
        sv[best].seg = SFXT[id]; sv[best].idx = 0; sv[best].pos = 0; sv[best].ph = 0; sv[best].held = 0; sv[best].nclk = 0x7fff;
    }
    float mv = g_music_vol / 100.0f * 0.22f;
    for (int n = 0; n < frames; n++) {
        float mix = 0;
        if (cur_song && pat.sps) {
            if (step_pos == 0) {
                for (int c = 0; c < 4; c++) {
                    Track *t = &pat.t[c]; if (!t->n) continue;
                    int idx = step % t->n; int v = t->note[idx];
                    if (!pat.loop && step >= t->n && c < 3) { cur_note[c] = -2; continue; }
                    if (v >= 0) { cur_note[c] = v; env[c] = 1.0f; if (c == 3) env[c] = 1.0f; }
                    else if (v == -2) cur_note[c] = -2;
                }
            }
            for (int c = 0; c < 3; c++) {
                if (cur_note[c] < 0) continue;
                float f = fr(cur_note[c]); ph[c] += f / SR; if (ph[c] >= 1) ph[c] -= 1;
                float s, e = env[c];
                if (c == 0) { s = ph[c] < 0.5 ? 1 : -1; s *= 0.8f * (0.55f + 0.45f * e); }
                else if (c == 1) { s = ph[c] < 0.25 ? 1 : -1; s *= 0.45f * e; }
                else { s = (ph[c] < 0.5 ? ph[c] * 4 - 1 : 3 - ph[c] * 4); s *= 1.1f; }
                mix += s;
                env[c] *= (c == 1) ? 0.99985f : 0.99995f;
            }
            if (cur_note[3] > 0) {
                if (!(n & 1)) { unsigned b = ((lfsr ^ (lfsr >> 1)) & 1); lfsr = (lfsr >> 1) | (b << 14); }
                int hat = cur_note[3] == 2;
                float e = env[3]; env[3] *= hat ? 0.9985f : 0.9992f;
                float s = (lfsr & 1) ? 1.f : -1.f;
                if (!hat && ((n >> 3) & 1)) s *= 0.5f;
                mix += s * e * (hat ? 0.18f : 0.38f);
            }
            if (++step_pos >= pat.sps) {
                step_pos = 0; step++;
                if (!pat.loop) {
                    int mx = 0; for (int c = 0; c < 3; c++) if (pat.t[c].n > mx) mx = pat.t[c].n;
                    if (step >= mx) { cur_song = 0; for (int c = 0; c < 4; c++) cur_note[c] = -2; req_song = 0; }
                }
            }
        }
        mix *= mv;
        for (int i = 0; i < 4; i++) {
            SV *v = &sv[i]; if (!v->seg) continue;
            const Seg *s = &v->seg[v->idx];
            if (s->ms == 0) { v->seg = 0; continue; }
            int len = s->ms * SR / 1000; float t = (float)v->pos / len;
            float f = s->f0 + (s->f1 - s->f0) * t, a = s->vol * (1 - t * 0.4f), o = 0;
            if (s->vol > 0) {
                if (s->type == 2) {
                    v->ph += f / SR; if (v->ph >= 1) { v->ph -= 1; unsigned b = ((v->nclk ^ (v->nclk >> 1)) & 1); v->nclk = (v->nclk >> 1) | (b << 14); }
                    o = (v->nclk & 1) ? 1.f : -1.f;
                } else {
                    v->ph += f / SR; if (v->ph >= 1) v->ph -= 1;
                    if (s->type == 0) o = v->ph < 0.5 ? 1.f : -1.f;
                    else if (s->type == 1) o = v->ph < 0.25 ? 1.f : -1.f;
                    else o = (float)(v->ph < 0.5 ? v->ph * 4 - 1 : 3 - v->ph * 4);
                }
                mix += o * a * 0.28f;
            }
            if (++v->pos >= len) { v->idx++; v->pos = 0; }
        }
        if (mix > 1) mix = 1;
        if (mix < -1) mix = -1;
        int16_t sm = (int16_t)(mix * 26000);
        out[n * 2] = sm; out[n * 2 + 1] = sm;
    }
}
