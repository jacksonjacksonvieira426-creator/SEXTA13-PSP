/* Plataforma PSP: video 565 (2x), controles, audio, save */
#include "game.h"
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <pspge.h>
#include <psppower.h>

PSP_MODULE_INFO("SEXTA13", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);

#define BUFW 512
static int running = 1;
static u8 *vram_base;   /* endereco nao-cacheado p/ escrever */
static u8 *vram_phys;
static int cur = 0;
static u32 prev_btn = 0;
static char save_path[256] = "ms0:/PSP/GAME/SEXTA13/SAVE.DAT";

static int exit_cb(int a1, int a2, void *c) { (void)a1; (void)a2; (void)c; running = 0; return 0; }
static int cb_thread(SceSize args, void *argp)
{
    (void)args; (void)argp;
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}

int plat_running(void) { return running; }
void plat_quit(void) { running = 0; }

void plat_poll(Input *in)
{
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    u32 b = pad.Buttons, h = 0;
    if (b & PSP_CTRL_UP) h |= BTN_UP;
    if (b & PSP_CTRL_DOWN) h |= BTN_DOWN;
    if (b & PSP_CTRL_LEFT) h |= BTN_LEFT;
    if (b & PSP_CTRL_RIGHT) h |= BTN_RIGHT;
    if (b & PSP_CTRL_CROSS) h |= BTN_X;
    if (b & PSP_CTRL_CIRCLE) h |= BTN_O;
    if (b & PSP_CTRL_SQUARE) h |= BTN_SQ;
    if (b & PSP_CTRL_TRIANGLE) h |= BTN_TRI;
    if (b & PSP_CTRL_LTRIGGER) h |= BTN_L;
    if (b & PSP_CTRL_RTRIGGER) h |= BTN_R;
    if (b & PSP_CTRL_START) h |= BTN_START;
    if (b & PSP_CTRL_SELECT) h |= BTN_SEL;
    in->held = h; in->pressed = h & ~prev_btn; prev_btn = h;
    in->ax = ((int)pad.Lx - 128) * 100 / 128;
    in->ay = ((int)pad.Ly - 128) * 100 / 128;
}

void plat_present(void)
{
    u16 *dst = (u16 *)(vram_base + cur * BUFW * 272 * 2);
    for (int y = 0; y < SH; y++) {
        const u16 *s = fb + y * SW;
        u32 *d0 = (u32 *)(dst + (y * 2) * BUFW), *d1 = (u32 *)(dst + (y * 2 + 1) * BUFW);
        for (int x = 0; x < SW; x++) {
            u32 c = s[x];   /* PSP 565 e BGR: vermelho nos bits baixos */
            u32 p = ((c & 0xF800) >> 11) | (c & 0x07E0) | ((c & 0x001F) << 11);
            p |= p << 16; d0[x] = p; d1[x] = p;
        }
    }
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(vram_phys + cur * BUFW * 272 * 2, BUFW, PSP_DISPLAY_PIXEL_FORMAT_565, PSP_DISPLAY_SETBUF_NEXTFRAME);
    cur ^= 1;
}

static int audio_thread(SceSize args, void *argp)
{
    (void)args; (void)argp;
    int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 512, PSP_AUDIO_FORMAT_STEREO);
    static int16_t buf[512 * 2] __attribute__((aligned(64)));
    while (running) {
        audio_mix(buf, 512);
        sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, buf);
    }
    sceAudioChRelease(ch);
    return 0;
}

int plat_save(const void *d, int n)
{
    FILE *f = fopen(save_path, "wb"); if (!f) return -1;
    fwrite(d, 1, n, f); fclose(f); return 0;
}
int plat_load(void *d, int n)
{
    FILE *f = fopen(save_path, "rb"); if (!f) return -1;
    int r = (int)fread(d, 1, n, f); fclose(f); return r == n ? 0 : -1;
}

int main(int argc, char **argv)
{
    if (argc > 0 && argv[0]) {
        strncpy(save_path, argv[0], sizeof save_path - 16);
        char *sl = strrchr(save_path, '/');
        if (sl) strcpy(sl + 1, "SAVE.DAT");
    }
    int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, NULL);
    if (t >= 0) sceKernelStartThread(t, 0, NULL);
    scePowerSetClockFrequency(333, 333, 166);
    vram_phys = (u8 *)sceGeEdramGetAddr();
    vram_base = (u8 *)((u32)vram_phys | 0x40000000);
    sceDisplaySetMode(0, 480, 272);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    memset(vram_base, 0, BUFW * 272 * 2 * 2);
    gfx_init();
    audio_init();
    app_init();
    int at = sceKernelCreateThread("audio", audio_thread, 0x12, 0x4000, PSP_THREAD_ATTR_USER, NULL);
    if (at >= 0) sceKernelStartThread(at, 0, NULL);
    Input in; memset(&in, 0, sizeof in);
    while (running) {
        plat_poll(&in);
        app_frame(&in);
        plat_present();
    }
    mp_leave();
    sceKernelExitGame();
    return 0;
}
