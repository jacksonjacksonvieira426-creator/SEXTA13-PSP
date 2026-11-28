/* Rede de teste no PC: UDP em loopback. NET_ID=1..4 define a "maquina". */
#include "game.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>

static int fd = -1, st = 0, myid = 1;
static u8 mymac[6];
int net_begin(void)
{
    const char *e = getenv("NET_ID"); myid = e ? atoi(e) : 1;
    memset(mymac, 0, 6); mymac[0] = 0x02; mymac[5] = (u8)myid;
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    int one = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(7000 + myid);
    if (bind(fd, (struct sockaddr *)&a, sizeof a) < 0) { st = -1; return -1; }
    fcntl(fd, F_SETFL, O_NONBLOCK);
    st = 1; return 0;
}
static int cnt = 0;
int net_status(void) { if (st == 1 && ++cnt > 30) st = 2; return st; }
const char *net_error(void) { return "BIND"; }
void net_end(void) { if (fd >= 0) close(fd); fd = -1; st = 0; cnt = 0; }
void net_mac(u8 m[6]) { memcpy(m, mymac, 6); }
int net_send(const void *d, int n)
{
    if (st != 2) return -1;
    u8 b[200]; memcpy(b, mymac, 6); memcpy(b + 6, d, n);
    for (int i = 1; i <= 4; i++) {
        if (i == myid) continue;
        struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(7000 + i);
        sendto(fd, b, n + 6, 0, (struct sockaddr *)&a, sizeof a);
    }
    return n;
}
int net_recv(void *buf, int max, u8 src[6])
{
    if (st != 2) return 0;
    u8 b[200]; int n = (int)recv(fd, b, sizeof b, 0);
    if (n <= 6) return 0;
    memcpy(src, b, 6); n -= 6; if (n > max) n = max; memcpy(buf, b + 6, n); return n;
}
