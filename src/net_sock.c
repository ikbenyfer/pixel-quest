/* Plain non-blocking TCP sockets for the desktop builds (Windows + Linux).
   Kept in its own file so the Windows headers never meet the game code.
   The browser build does not use this file: it talks WebSocket from JavaScript (see net.c). */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define SOCK_BAD INVALID_SOCKET
#define sock_close closesocket
static int sock_wouldblock(void) { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS; }
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
typedef int sock_t;
#define SOCK_BAD (-1)
#define sock_close close
static int sock_wouldblock(void) { return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS; }
#endif
#include <stdio.h>
#include <string.h>
#ifdef __SWITCH__
#include <switch.h>
#endif

#define NS_MAX 4
static sock_t ns_s[NS_MAX];
static int ns_used[NS_MAX], ns_open_ok[NS_MAX], ns_init_done;

static void ns_init(void) {
    if (ns_init_done) return;
    ns_init_done = 1;
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
#ifdef __SWITCH__
    socketInitializeDefault();
#endif
}

/* starts connecting; returns a handle (>= 0) or -1 */
int ns_open(const char *host, int port) {
    ns_init();
    int h = -1;
    for (int i = 0; i < NS_MAX; i++) if (!ns_used[i]) { h = i; break; }
    if (h < 0) return -1;
    char ps[16]; snprintf(ps, sizeof ps, "%d", port);
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) return -1;
    sock_t s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == SOCK_BAD) { freeaddrinfo(res); return -1; }
#ifdef _WIN32
    u_long nb = 1; ioctlsocket(s, FIONBIO, &nb);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
    int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);
    if (r != 0 && !sock_wouldblock()) { sock_close(s); return -1; }
    ns_s[h] = s; ns_used[h] = 1; ns_open_ok[h] = r == 0;
    return h;
}
/* 0 still connecting, 1 connected, -1 failed */
int ns_status(int h) {
    if (h < 0 || h >= NS_MAX || !ns_used[h]) return -1;
    if (ns_open_ok[h]) return 1;
    fd_set wf, ef; FD_ZERO(&wf); FD_ZERO(&ef); FD_SET(ns_s[h], &wf); FD_SET(ns_s[h], &ef);
    struct timeval tv = {0, 0};
    int r = select((int)ns_s[h] + 1, NULL, &wf, &ef, &tv);
    if (r < 0) return -1;
    if (r == 0) return 0;
    if (FD_ISSET(ns_s[h], &ef)) return -1;
    int err = 0; socklen_t len = sizeof err;
    getsockopt(ns_s[h], SOL_SOCKET, SO_ERROR, (char *)&err, &len);
    if (err) return -1;
    ns_open_ok[h] = 1;
    return 1;
}
/* sends everything (small packets); returns 1 ok, 0 error */
int ns_send(int h, const void *p, int n) {
    if (h < 0 || h >= NS_MAX || !ns_used[h]) return 0;
    const char *c = (const char *)p;
    int tries = 0;
    while (n > 0) {
        int r = (int)send(ns_s[h], c, n, 0);
        if (r > 0) { c += r; n -= r; continue; }
        if (r < 0 && sock_wouldblock() && tries++ < 2000) {
            fd_set wf; FD_ZERO(&wf); FD_SET(ns_s[h], &wf);
            struct timeval tv = {0, 2000};
            select((int)ns_s[h] + 1, NULL, &wf, NULL, &tv);
            continue;
        }
        return 0;
    }
    return 1;
}
/* > 0 bytes read, 0 nothing yet, -1 closed / error */
int ns_recv(int h, void *p, int max) {
    if (h < 0 || h >= NS_MAX || !ns_used[h]) return -1;
    int r = (int)recv(ns_s[h], (char *)p, max, 0);
    if (r > 0) return r;
    if (r == 0) return -1;
    return sock_wouldblock() ? 0 : -1;
}
void ns_close(int h) {
    if (h < 0 || h >= NS_MAX || !ns_used[h]) return;
    sock_close(ns_s[h]); ns_used[h] = 0; ns_open_ok[h] = 0;
}
