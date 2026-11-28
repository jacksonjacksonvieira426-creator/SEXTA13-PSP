/* Implementacao ad hoc (PSP) da API net_* */
#include "game.h"
#include <pspkernel.h>
#include <pspnet.h>
#include <pspnet_adhoc.h>
#include <pspnet_adhocctl.h>
#include <psputility.h>
#include <pspwlan.h>

#define PDP_PORT 0x1313
static int st = 0, pdp = -1, mods = 0, inited = 0;
static char errbuf[48];
static u8 mymac[6];
static u8 bcast[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

static int fail(const char *what, int code) { snprintf(errbuf, sizeof errbuf, "%s %08X", what, code); st = -1; return -1; }

int net_begin(void)
{
    int r;
    st = 1; errbuf[0] = 0; pdp = -1;
    if (!sceWlanGetSwitchState()) { snprintf(errbuf, sizeof errbuf, "WLAN DESLIGADO"); st = -1; return -1; }
    if (!mods) {
        if ((r = sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON)) < 0) return fail("MOD1", r);
        if ((r = sceUtilityLoadNetModule(PSP_NET_MODULE_ADHOC)) < 0) return fail("MOD2", r);
        mods = 1;
    }
    if ((r = sceNetInit(128 * 1024, 42, 4 * 1024, 42, 4 * 1024)) < 0) return fail("NETINIT", r);
    if ((r = sceNetAdhocInit()) < 0) return fail("ADHOC", r);
    struct productStruct prod; memset(&prod, 0, sizeof prod);
    prod.unknown = 0; memcpy(prod.product, "ULUS10013", 9);
    if ((r = sceNetAdhocctlInit(0x2000, 0x20, &prod)) < 0) return fail("CTL", r);
    inited = 1;
    if ((r = sceNetAdhocctlConnect("SEXTA13")) < 0) return fail("CONNECT", r);
    return 0;
}

int net_status(void)
{
    if (st == 1 && inited) {
        int s = 0;
        if (sceNetAdhocctlGetState(&s) >= 0 && s == 1) {
            sceWlanGetEtherAddr(mymac);
            int id = sceNetAdhocPdpCreate(mymac, PDP_PORT, 0x4000, 0);
            if (id < 0) return fail("PDP", id);
            pdp = id; st = 2;
        }
    }
    return st;
}
const char *net_error(void) { return errbuf; }

void net_end(void)
{
    if (pdp >= 0) { sceNetAdhocPdpDelete(pdp, 0); pdp = -1; }
    if (inited) {
        sceNetAdhocctlDisconnect(); sceNetAdhocctlTerm(); sceNetAdhocTerm(); sceNetTerm();
        inited = 0;
    }
    st = 0;
}

void net_mac(u8 mac[6]) { sceWlanGetEtherAddr(mymac); memcpy(mac, mymac, 6); }

int net_send(const void *d, int n)
{
    if (st != 2 || pdp < 0) return -1;
    return sceNetAdhocPdpSend(pdp, bcast, PDP_PORT, (void *)d, n, 0, 1);
}

int net_recv(void *buf, int max, u8 src[6])
{
    if (st != 2 || pdp < 0) return 0;
    unsigned short port = 0; int len = max;
    int r = sceNetAdhocPdpRecv(pdp, src, &port, buf, &len, 0, 1);
    if (r < 0 || len <= 0) return 0;
    return len;
}
