/* Everything else the client imports: the remaining Win32 DLLs, the DICE allocator, the embedded Python, the
 * browser bridge and the shim modules. Each one logs what it was asked for; anything without an implementation
 * becomes a soft stub that returns 0, so one run reveals every gap instead of stopping at the first. */
#include <strings.h>
#include "port.h"
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>

/* ---- guest paths -> host paths. The game's own directory is the root; C:\foo\bar maps to <root>/foo/bar. ---- */

static char g_root[512];

const char* port_game_root(void) {
    if (!g_root[0]) {
        snprintf(g_root, sizeof g_root, "%s", g_guest_path);
        char* s = strrchr(g_root, '/');
        if (s) *s = 0;
    }
    return g_root;
}

void port_host_path(const char* guest, char* out, size_t n) {
    const char* p = guest;
    if ((p[0] == '\\' || p[0] == '/') && (p[1] == '\\' || p[1] == '/') && p[2] == '?' && (p[3] == '\\' || p[3] == '/'))
        p += 4;                               /* \\?\ long-path prefix: the lister (0x8389ce) uses it */
    size_t rl = strlen(GUEST_WIN_ROOT);
    if (!strncasecmp(p, GUEST_WIN_ROOT, rl) && (p[rl] == 0 || p[rl] == '\\' || p[rl] == '/')) p += rl;  /* the install dir */
    else if (p[0] && p[1] == ':') p += 2;     /* any other drive: drop the letter */
    while (*p == '\\' || *p == '/') p++;      /* and any leading separators */
    snprintf(out, n, "%s/%s", port_game_root(), p);
    for (char* q = out; *q; q++) if (*q == '\\') *q = '/';
}

/* ---- advapi32: registry and crypto ---- */

static void hle_RegOpenKeyA(CPU* c) { if (ARG(3)) H32(ARG(3)) = 0x8000; c->eax = 0; }
static void hle_RegOpenKeyExA(CPU* c) { if (ARG(4)) H32(ARG(4)) = 0x8000; c->eax = 0; }
static void hle_RegCloseKey(CPU* c) { c->eax = 0; }
static void hle_RegEnumKeyExA(CPU* c) { c->eax = 259; }
static void hle_RegQueryValueExA(CPU* c) { c->eax = 2; }
static void hle_CryptAcquireContextA(CPU* c) { if (ARG(4)) H32(ARG(4)) = 0x4000; c->eax = 1; }
static void hle_CryptReleaseContext(CPU* c) { c->eax = 1; }
static void hle_CryptGenRandom(CPU* c) {
    uint8_t* p = (uint8_t*)(uintptr_t)ARG(1);
    for (uint32_t i = 0; i < ARG(2); i++) p[i] = (uint8_t)(rand() & 0xFF);
    c->eax = 1;
}
static void hle_AllocateAndInitializeSid(CPU* c) { if (ARG(9)) H32(ARG(9)) = 0x5000; c->eax = 1; }
static void hle_FreeSid(CPU* c) { c->eax = 1; }
static void hle_CheckTokenMembership(CPU* c) { if (ARG(2)) H32(ARG(2)) = 1; c->eax = 1; }

/* ---- ws2_32: enough for the client to reach its first connect ---- */

static void hle_htons_(CPU* c) { c->eax = ((ARG(0) & 0xFF) << 8) | ((ARG(0) >> 8) & 0xFF); }
static void hle_ntohs_(CPU* c) { hle_htons_(c); }
static void hle_htonl_(CPU* c) { uint32_t v = ARG(0); c->eax = ((v & 0xFF) << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00) | (v >> 24); }
static void hle_ntohl_(CPU* c) { hle_htonl_(c); }
static void hle_inet_addr(CPU* c) { c->eax = 0x0100007Fu; }
static void hle_inet_ntoa(CPU* c) { static char b[16]; snprintf(b, sizeof b, "127.0.0.1"); c->eax = (uint32_t)(uintptr_t)b; }
/* ---- Winsock. The client's whole backend speaks TCP through this layer, so these cannot be stubs: a socket that
 * fails to open keeps the game offline and it exits instead of starting. Handles are small integers that map to real
 * file descriptors; every error is translated back to the WSA code the client expects. ---- */
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>

#define WSA_MAX_SOCK 128
static int g_sock[WSA_MAX_SOCK];
static int g_sock_init;
static int g_last_wsa;

#define WSAEWOULDBLOCK_ 10035
#define WSAEINPROGRESS_ 10036
#define WSAECONNRESET_ 10052
#define WSAENOTCONN_ 10057
#define WSAECONNREFUSED_ 10061
#define WSAETIMEDOUT_ 10060
#define WSAEADDRINUSE_ 10048
#define WSAEINVAL_ 10022

static int wsa_from_errno(int e) {
    switch (e) {
    case EAGAIN: return WSAEWOULDBLOCK_;   /* EWOULDBLOCK is EAGAIN on Linux */
    case EINPROGRESS: return WSAEINPROGRESS_;
    case ECONNRESET: case EPIPE: return WSAECONNRESET_;
    case ENOTCONN: return WSAENOTCONN_;
    case ECONNREFUSED: return WSAECONNREFUSED_;
    case ETIMEDOUT: return WSAETIMEDOUT_;
    case EADDRINUSE: return WSAEADDRINUSE_;
    case EINVAL: return WSAEINVAL_;
    default: return 10000 + e;
    }
}

static uint32_t wsa_sock_new(int fd) {
    if (!g_sock_init) { for (int i = 0; i < WSA_MAX_SOCK; i++) g_sock[i] = -1; g_sock_init = 1; }
    if (fd < 0) return 0xFFFFFFFFu;
    for (int i = 0; i < WSA_MAX_SOCK; i++)
        if (g_sock[i] < 0) { g_sock[i] = fd; return (uint32_t)(i + 1); }
    close(fd);
    return 0xFFFFFFFFu;
}

static int wsa_sock_get(uint32_t h) {
    if (!g_sock_init || h == 0 || h > WSA_MAX_SOCK) return -1;
    return g_sock[h - 1];
}

static void wsa_sock_free(uint32_t h) {
    if (!g_sock_init || h == 0 || h > WSA_MAX_SOCK) return;
    if (g_sock[h - 1] >= 0) close(g_sock[h - 1]);
    g_sock[h - 1] = -1;
}

static void hle_WSAStartup(CPU* c) {
    uint32_t w = ARG(1);
    if (w) { for (int i = 0; i < 400; i++) H8(w + (uint32_t)i) = 0; H16(w) = 0x0202; H16(w + 2) = 0x0202; }
    c->eax = 0;
}
static void hle_WSACleanup(CPU* c) { c->eax = 0; }
static void hle_WSAGetLastError(CPU* c) { c->eax = (uint32_t)g_last_wsa; }
static void hle_WSASetLastError(CPU* c) { g_last_wsa = (int)ARG(0); }

static void hle_socket2(CPU* c) {   /* exported as "socket" */
    int af = (int)ARG(0), type = (int)ARG(1), proto = (int)ARG(2);
    int fd = socket(af, type, proto);
    if (fd < 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    c->eax = wsa_sock_new(fd);
}
static void hle_closesocket2(CPU* c) { uint32_t h = ARG(0); wsa_sock_free(h); c->eax = 0; }

static void hle_connect(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa);
    uint32_t namelen = ARG(2);
    if (namelen > sizeof sa) namelen = sizeof sa;
    memcpy(&sa, (void*)(uintptr_t)ARG(1), namelen);
    { extern void port_log(const char*, ...);
      uint32_t ip = ntohl(sa.sin_addr.s_addr);
      port_log("NET-CONNECT %u.%u.%u.%u:%u (handle=%u)", (ip >> 24) & 0xffu, (ip >> 16) & 0xffu,
               (ip >> 8) & 0xffu, ip & 0xffu, (unsigned)ntohs(sa.sin_port), ARG(0)); }
    if (connect(fd, (struct sockaddr*)&sa, namelen) != 0) {
        g_last_wsa = wsa_from_errno(errno);
        if (g_last_wsa != WSAEWOULDBLOCK_) { c->eax = 0xFFFFFFFFu; return; }
    }
    c->eax = 0;
}

static void hle_bind(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa);
    uint32_t n = ARG(2); if (n > sizeof sa) n = sizeof sa;
    memcpy(&sa, (void*)(uintptr_t)ARG(1), n);
    if (bind(fd, (struct sockaddr*)&sa, n) != 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    c->eax = 0;
}

static void hle_listen(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    if (listen(fd, (int)ARG(1)) != 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    c->eax = 0;
}

static void hle_accept(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    struct sockaddr_in sa; socklen_t sl = sizeof sa;
    int nfd = accept(fd, (struct sockaddr*)&sa, &sl);
    if (nfd < 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    if (ARG(1)) memcpy((void*)(uintptr_t)ARG(1), &sa, sl < 16u ? sl : 16u);
    if (ARG(2)) H32(ARG(2)) = (uint32_t)sl;
    c->eax = wsa_sock_new(nfd);
}

static void hle_send(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    ssize_t n = send(fd, (void*)(uintptr_t)ARG(1), (size_t)ARG(2), 0);
    if (n < 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    c->eax = (uint32_t)n;
}

static void hle_recv(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    ssize_t n = recv(fd, (void*)(uintptr_t)ARG(1), (size_t)ARG(2), 0);
    if (n == 0) { c->eax = 0; return; }                     /* orderly shutdown: 0 bytes, not an error */
    if (n < 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    c->eax = (uint32_t)n;
}

static void hle_shutdown_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    shutdown(fd, (int)ARG(1));
    c->eax = 0;
}

static void hle_setsockopt_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    int v = 0; uint32_t n = ARG(4);
    if (ARG(3) && n >= 4) v = (int)H32(ARG(3));
    if (setsockopt(fd, (int)ARG(1), (int)ARG(2), &v, sizeof v) != 0) {
        g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return;
    }
    c->eax = 0;
}

static void hle_getsockopt_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    int v = 0; socklen_t n = sizeof v;
    if (getsockopt(fd, (int)ARG(1), (int)ARG(2), &v, &n) != 0) {
        g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return;
    }
    if (ARG(3)) H32(ARG(3)) = (uint32_t)v;
    if (ARG(4)) H32(ARG(4)) = (uint32_t)n;
    c->eax = 0;
}

static void hle_getpeername_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    struct sockaddr_in sa; socklen_t sl = sizeof sa;
    if (getpeername(fd, (struct sockaddr*)&sa, &sl) != 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    if (ARG(1)) memcpy((void*)(uintptr_t)ARG(1), &sa, 16);
    if (ARG(2)) H32(ARG(2)) = 16;
    c->eax = 0;
}

static void hle_getsockname_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    struct sockaddr_in sa; socklen_t sl = sizeof sa;
    if (getsockname(fd, (struct sockaddr*)&sa, &sl) != 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    if (ARG(1)) memcpy((void*)(uintptr_t)ARG(1), &sa, 16);
    if (ARG(2)) H32(ARG(2)) = 16;
    c->eax = 0;
}

/* Windows fd_set is a count followed by socket values; Linux uses a bitmask. select has to translate both ways. */
static void hle_select_(CPU* c) {
    uint32_t rp = ARG(1), wp = ARG(2), ep = ARG(3), tp = ARG(4);
    fd_set rf, wf, ef; FD_ZERO(&rf); FD_ZERO(&wf); FD_ZERO(&ef);
    int maxfd = -1;
    uint32_t sets[3] = { rp, wp, ep };
    fd_set* dst[3] = { &rf, &wf, &ef };
    for (int s = 0; s < 3; s++) {
        if (!sets[s]) continue;
        uint32_t cnt = H32(sets[s]);
        for (uint32_t i = 0; i < cnt && i < 64u; i++) {
            uint32_t h = H32(sets[s] + 4u + 4u * i);
            int fd = wsa_sock_get(h);
            if (fd < 0) continue;
            FD_SET(fd, dst[s]);
            if (fd > maxfd) maxfd = fd;
        }
    }
    struct timeval tv, *tvp = NULL;
    if (tp) { tv.tv_sec = (long)H32(tp); tv.tv_usec = (long)H32(tp + 4u); tvp = &tv; }
    int r = select(maxfd + 1, &rf, &wf, &ef, tvp);
    if (r < 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
    for (int s = 0; s < 3; s++) {
        if (!sets[s]) continue;
        uint32_t cnt = H32(sets[s]); uint32_t out = 0;
        for (uint32_t i = 0; i < cnt && i < 64u; i++) {
            uint32_t h = H32(sets[s] + 4u + 4u * i);
            int fd = wsa_sock_get(h);
            if (fd >= 0 && FD_ISSET(fd, dst[s])) H32(sets[s] + 4u + 4u * out++) = h;
        }
        H32(sets[s]) = out;
    }
    c->eax = (uint32_t)r;
}

static void hle_ioctlsocket_(CPU* c) {
    int fd = wsa_sock_get(ARG(0));
    if (fd < 0) { g_last_wsa = 10038; c->eax = 0xFFFFFFFFu; return; }
    long cmd = (long)ARG(1);
    if (cmd == 0x8004667EL) {                       /* FIONBIO */
        int nb = (ARG(2) && H32(ARG(2))) ? 1 : 0;
        int fl = fcntl(fd, F_GETFL, 0);
        if (nb) fl |= O_NONBLOCK; else fl &= ~O_NONBLOCK;
        fcntl(fd, F_SETFL, fl);
        c->eax = 0; return;
    }
    if (cmd == 0x4004667FL) {                       /* FIONREAD */
        int avail = 0;
        if (ioctl(fd, FIONREAD, &avail) != 0) { g_last_wsa = wsa_from_errno(errno); c->eax = 0xFFFFFFFFu; return; }
        if (ARG(2)) H32(ARG(2)) = (uint32_t)avail;
        c->eax = 0; return;
    }
    c->eax = 0;
}

/* Any hostname resolves to loopback: the backend this build talks to is the one running next to it. */
static void hle_gethostbyname_(CPU* c) {
    static uint32_t hostent_g, name_g, alias_g, addr_g, list_g;
    const char* name = GSTR(ARG(0));
    if (!hostent_g) {
        hostent_g = guest_alloc(20, 4);
        alias_g = guest_alloc(8, 4);
        addr_g = guest_alloc(4, 4);
        list_g = guest_alloc(8, 4);
    }
    size_t nl = strlen(name ? name : "localhost");
    name_g = guest_alloc((uint32_t)nl + 1u, 4);
    memcpy((void*)(uintptr_t)name_g, name ? name : "localhost", nl + 1u);
    H32(addr_g) = 0x0100007Fu;                       /* 127.0.0.1 in network order */
    H32(list_g) = addr_g; H32(list_g + 4u) = 0;
    H32(alias_g) = 0; H32(alias_g + 4u) = 0;
    H32(hostent_g) = name_g;
    H32(hostent_g + 4u) = alias_g;
    H16(hostent_g + 8u) = 2;                         /* AF_INET  */
    H16(hostent_g + 10u) = 4;                        /* h_length */
    H32(hostent_g + 12u) = list_g;
    c->eax = hostent_g;
}

static void hle_gethostname_(CPU* c) { snprintf(GSTR(ARG(0)), ARG(1), "pool-pc"); c->eax = 0; }

/* ---- WSA events: the client waits on socket readiness through events, so they have to be real ---- */
typedef struct { uint32_t ev; uint32_t sock; } WsaEv;
static WsaEv g_ev[128];
static int g_ev_n;

static void hle_WSACreateEvent_(CPU* c) {
    static uint32_t next = 0x3000;
    c->eax = next++;
}
static void hle_WSACloseEvent_(CPU* c) {
    uint32_t e = ARG(0);
    for (int i = 0; i < g_ev_n; i++)
        if (g_ev[i].ev == e) { g_ev[i] = g_ev[--g_ev_n]; break; }
    c->eax = 1;
}
static void hle_WSAEventSelect_(CPU* c) {
    uint32_t s = ARG(0), e = ARG(1);
    for (int i = 0; i < g_ev_n; i++)
        if (g_ev[i].sock == s) { g_ev[i].ev = e; c->eax = 0; return; }
    if (g_ev_n < 128) { g_ev[g_ev_n].sock = s; g_ev[g_ev_n].ev = e; g_ev_n++; }
    c->eax = 0;
}
static void hle_WSAWaitForMultipleEvents_(CPU* c) {
    uint32_t count = ARG(0), arr = ARG(1), all = ARG(2), timeout = ARG(3);
    if (count > 64u) count = 64u;
    int evs[64]; uint32_t hs[64];
    for (uint32_t i = 0; i < count; i++) { hs[i] = H32(arr + 4u * i); evs[i] = wsa_sock_get(hs[i]); }
    fd_set rf, wf, ef; FD_ZERO(&rf); FD_ZERO(&wf); FD_ZERO(&ef);
    int maxfd = -1;
    for (uint32_t i = 0; i < count; i++) {
        int fd = -1;
        for (int k = 0; k < g_ev_n; k++) if (g_ev[k].ev == hs[i]) { fd = wsa_sock_get(g_ev[k].sock); break; }
        if (fd < 0) { evs[i] = -1; continue; }
        evs[i] = fd; FD_SET(fd, &rf); FD_SET(fd, &wf); FD_SET(fd, &ef);
        if (fd > maxfd) maxfd = fd;
    }
    if (maxfd < 0) { c->eax = 258; return; }         /* nothing registered: WAIT_TIMEOUT */
    struct timeval tv, *tvp = NULL;
    if (timeout != 0xFFFFFFFFu) { tv.tv_sec = (long)(timeout / 1000u); tv.tv_usec = (long)((timeout % 1000u) * 1000u); tvp = &tv; }
    int r = select(maxfd + 1, &rf, &wf, &ef, tvp);
    (void)all;
    if (r <= 0) { c->eax = 258; return; }
    for (uint32_t i = 0; i < count; i++) {
        if (evs[i] >= 0 && (FD_ISSET(evs[i], &rf) || FD_ISSET(evs[i], &wf) || FD_ISSET(evs[i], &ef))) {
            c->eax = i;                               /* WSA_WAIT_EVENT_0 + index */
            return;
        }
    }
    c->eax = 258;
}
static void hle_WSAResetEvent_(CPU* c) { c->eax = 1; }
static void hle_WSASetEvent_(CPU* c) { c->eax = 1; }
static void hle_WSAGetOverlappedResult_(CPU* c) { c->eax = 0; }

/* ---- gdi32 / gdiplus / ole32 / shell32 ---- */

static void hle_CreateSolidBrush(CPU* c) { c->eax = 0x4000; }
static void hle_CreateRoundRectRgn(CPU* c) { c->eax = 0x4001; }
static void hle_GdiplusStartup(CPU* c) { if (ARG(0)) H32(ARG(0)) = 0x5000; c->eax = 0; }
static void hle_GdiplusShutdown(CPU* c) { (void)c; }
static void hle_GdipAlloc(CPU* c) { c->eax = guest_alloc(ARG(0), 16); }
static void hle_GdipFree(CPU* c) { if (ARG(0)) guest_free(ARG(0)); }
static void hle_GdipCreateBitmapFromStream(CPU* c) { if (ARG(1)) H32(ARG(1)) = 0x6000; c->eax = 0; }
static void hle_GdipCloneImage(CPU* c) { if (ARG(1)) H32(ARG(1)) = 0x6001; c->eax = 0; }
static void hle_GdipDisposeImage(CPU* c) { c->eax = 0; }
static void hle_GdipGetImageWidth(CPU* c) { H32(ARG(1)) = 64; c->eax = 0; }
static void hle_GdipGetImageHeight(CPU* c) { H32(ARG(1)) = 64; c->eax = 0; }
static void hle_GdipCreateFromHDC(CPU* c) { if (ARG(1)) H32(ARG(1)) = 0x6002; c->eax = 0; }
static void hle_GdipDeleteGraphics(CPU* c) { c->eax = 0; }
static void hle_GdipDrawImageRectI(CPU* c) { c->eax = 0; }
static void hle_CreateStreamOnHGlobal(CPU* c);
static void hle_ShellExecuteA(CPU* c) { port_note("ShellExecuteA(\"%s\")", GSTR(ARG(2))); c->eax = 42; }
static void hle_ShellExecuteExA(CPU* c) { c->eax = 1; }
static void hle_SHFileOperationW(CPU* c) { c->eax = 0; }
static void hle_SHGetFolderPathW(CPU* c) { GWSTR(ARG(4))[0] = 0; c->eax = 0; }
static void hle_GetProxyForUrl(CPU* c) { c->eax = 0; }

/* ---- winhttp: the client only resolves a proxy at startup ---- */

static void hle_WinHttpOpen(CPU* c) { c->eax = 0x8000; }
static void hle_WinHttpConnect(CPU* c) { c->eax = 0x8001; }
static void hle_WinHttpOpenRequest(CPU* c) { c->eax = 0x8002; }
static void hle_WinHttpSendRequest(CPU* c) { c->eax = 1; }
static void hle_WinHttpReceiveResponse(CPU* c) { c->eax = 1; }
static void hle_WinHttpReadData(CPU* c) { H32(ARG(2)) = 0; c->eax = 1; }
static void hle_WinHttpCloseHandle(CPU* c) { c->eax = 1; }
static void hle_WinHttpSetOption(CPU* c) { c->eax = 1; }
static void hle_WinHttpSetTimeouts(CPU* c) { c->eax = 1; }
static void hle_WinHttpAddRequestHeaders(CPU* c) { c->eax = 1; }
static void hle_WinHttpCrackUrl(CPU* c) { c->eax = 0; }

/* ---- misc ---- */

static void hle_MiniDumpWriteDump(CPU* c) { c->eax = 0; }
static void hle_CryptProtectData(CPU* c) { c->eax = 0; }
static void hle_GetAdaptersInfo(CPU* c) { c->eax = 1; }
static void hle_Netbios(CPU* c) { c->eax = 0; }

/* ---- dice MemoryDll: the instrumented allocator. Straight malloc with the bookkeeping counters ---- */

static uint32_t mem_alloc_count;
static void hle_bf_malloc(CPU* c) { mem_alloc_count++; c->eax = guest_alloc(ARG(0) ? ARG(0) : 1, 16); }
static void hle_bf_free(CPU* c) { if (ARG(0)) guest_free(ARG(0)); }
static void hle_addMemoryName(CPU* c) { c->eax = 1; }
static void hle_memory_update_modules(CPU* c) { (void)c; }
static void hle_get_accumulated_allocation_call_count(CPU* c) { c->eax = (uint32_t)mem_alloc_count; }
static void hle_get_total_allocation_call_count(CPU* c) { c->eax = (uint32_t)mem_alloc_count; }
static void hle_get_accumulated_bytes_allocated(CPU* c) { c->eax = 0; c->edx = 0; }
static void hle_get_total_bytes_allocated(CPU* c) { c->eax = 0; }
static void hle_histogramCurrentUsedMemory(CPU* c) { c->eax = 0; }
static void hle_set_max_alloc_size(CPU* c) { (void)c; }
static void hle_nextVisualFrame(CPU* c) { (void)c; }
static void hle_nextPhysicFrame(CPU* c) { (void)c; }
static void hle_register_err_callback(CPU* c) { (void)c; }
static void hle_getCrashLocation(CPU* c) { c->eax = 0; }
static void hle_getStatus(CPU* c) { c->eax = 0; }

/* ---- dice_py: the embedded CPython 2.3.4. The host has no interpreter yet, so every entry point answers the way
 * CPython answers before Py_Initialize: nothing is initialized and imports fail. The engine's Python host checks
 * these results, and the boot log shows exactly how far it gets. ---- */

static void hle_Py_Initialize(CPU* c) { (void)c; port_note("Py_Initialize() called (no interpreter in the host)"); }
static void hle_Py_Finalize(CPU* c) { (void)c; }
static void hle_Py_IsInitialized(CPU* c) { c->eax = 0; }
static void hle_PyRun_SimpleString(CPU* c) { port_note("PyRun_SimpleString(\"%s\")", GSTR(ARG(0))); c->eax = -1; }
static void hle_PyImport_ImportModule(CPU* c) { port_note("PyImport_ImportModule(\"%s\") -> NULL", GSTR(ARG(0))); c->eax = 0; }
static void hle_PyErr_Occurred(CPU* c) { c->eax = 0; }
static void hle_PyErr_Clear(CPU* c) { (void)c; }
static void hle_PyErr_Print(CPU* c) { (void)c; }
static void hle_PyErr_SetString(CPU* c) { (void)c; }
static void hle_PyErr_Format(CPU* c) { (void)c; }
static void hle_PyObject_CallObject(CPU* c) { c->eax = 0; }
static void hle_PyObject_CallFunction(CPU* c) { c->eax = 0; }
static void hle_PyObject_CallMethod(CPU* c) { c->eax = 0; }
static void hle_PyCallable_Check(CPU* c) { c->eax = 0; }
static void hle_PyDict_New(CPU* c) { c->eax = 0; }
static void hle_PyDict_GetItemString(CPU* c) { c->eax = 0; }
static void hle_PyModule_GetDict(CPU* c) { c->eax = 0; }
static void hle_PyObject_GetAttrString(CPU* c) { c->eax = 0; }
static void hle_PyObject_SetAttrString(CPU* c) { c->eax = 0; }
static void hle_PyTuple_New(CPU* c) { c->eax = 0; }
static void hle_PyTuple_SetItem(CPU* c) { c->eax = -1; }
static void hle_PyTuple_GetItem(CPU* c) { c->eax = 0; }
static void hle_PyTuple_Size(CPU* c) { c->eax = 0; }
static void hle_PyInt_FromLong(CPU* c) { c->eax = 0; }
static void hle_PyInt_AsLong(CPU* c) { c->eax = 0; }
static void hle_PyLong_FromLongLong(CPU* c) { c->eax = 0; }
static void hle_PyFloat_FromDouble(CPU* c) { c->eax = 0; }
static void hle_PyFloat_AsDouble(CPU* c) { double v = 0; memcpy(&v, (void*)(uintptr_t)(c->esp + 4), 8); FPUSH(0.0); }
static void hle_PyString_FromString(CPU* c) { c->eax = 0; }
static void hle_PyString_AsString(CPU* c) { c->eax = 0; }
static void hle_PyBool_FromLong(CPU* c) { c->eax = 0; }
static void hle_PyClass_New(CPU* c) { c->eax = 0; }
static void hle_PyMethod_New(CPU* c) { c->eax = 0; }
static void hle_PyCFunction_NewEx(CPU* c) { c->eax = 0; }
static void hle_PyCObject_AsVoidPtr(CPU* c) { c->eax = 0; }
static void hle_PyCObject_FromVoidPtr(CPU* c) { c->eax = 0; }
static void hle_PyType_IsSubtype(CPU* c) { c->eax = 0; }
static void hle_Py_InitModule4(CPU* c) { c->eax = 0; }

static uint32_t py_none[8], py_types[16], py_flags;

/* ---- EasyWeb: the embedded browser. The client's store and tutorial use it; the game enters a match without it,
 * so the bridge is a stub and the boot log records what it was asked for. ---- */

static void hle_EasyWeb_Stub(CPU* c) { c->eax = 0; }

/* ---- engine plugin DLLs: RECONNAISSANCE stubs, not a renderer ----
 * The exe loads .\RendDX9.dll and calls initDll(serviceLocator); the real DLL registers "Renderer" and
 * "GeometryTemplateManager". Without them 0x47752a calls through NULL twice and the frame shifts (ESTADO round 5).
 * Each service here is a zeroed object whose vtable slots are trampolines to UNIMPLEMENTED names
 * ("RendDX9.dll!Renderer::vslot_064"): the generic stub path returns 0, recovers the argument count from the stack
 * and logs; BFH_DBG_STUBCALLS=1 logs every call. That log is the inventory the renderer decision needs. */
/* Exact argument counts learned from call sites (thiscall: the callee pops them). Every other slot defaults to 0,
   i.e. pop only the return address. The generic stub path's guess (scan for a return address) miscounted both ways
   on thiscall methods: Renderer::vslot_01c() from 0x473734 and SoundEngine::vslot_01c(1.0f) from 0x4cee66 each
   ended in RET-GARBAGE. */
static const struct { const char* cls; uint32_t off; uint8_t argc; } vslot_argc[] = {
    { "GeometryTemplateManager", 0x64, 1 },      /* push eax; call [edx+0x64]  @0x477565 */
    { "GeometryTemplateManager", 0x68, 1 },      /* push eax; call [edx+0x68]  @0x477603 */
    { "Renderer", 0x1c, 0 },                     /* call [eax+0x1c], no push   @0x473734 */
};
/* The slot is named by the caller's own instruction: call [reg+disp8] is FF 5x d8, call [reg+disp32] is FF 9x d32. */
static void hle_vslot_generic(CPU* c) {
    uint32_t from = H32(c->esp), off = 0xFFFFFFFFu;
    if (H8(from - 3) == 0xFF && (H8(from - 2) & 0xF8) == 0x50) off = H8(from - 1);
    else if (H8(from - 6) == 0xFF && (H8(from - 5) & 0xF8) == 0x90) off = H32(from - 4);
    if (getenv("BFH_DBG_STUBCALLS"))
        port_log("VCALL this=%08x slot=+0x%x from %08x args %08x %08x %08x", c->ecx, off, from,
                 H32(c->esp + 4), H32(c->esp + 8), H32(c->esp + 12));
    c->eax = 0;
}
static uint32_t stub_object(const char* dll, const char* cls) {
    enum { SLOTS = 128 };
    Hle* tab = calloc(SLOTS, sizeof *tab);              /* registered for the life of the process */
    uint32_t vt = guest_alloc(SLOTS * 4u, 16), obj = guest_alloc(0x400, 16);   /* guest_alloc zero-fills */
    for (uint32_t i = 0; i < SLOTS; i++) {
        char* nm = malloc(64);
        snprintf(nm, 64, "%s::vslot_%03x", cls, i * 4u);
        tab[i].dll = dll; tab[i].name = nm; tab[i].argc = 0; tab[i].fn = hle_vslot_generic;
        for (size_t k = 0; k < sizeof vslot_argc / sizeof vslot_argc[0]; k++)
            if (!strcmp(vslot_argc[k].cls, cls) && vslot_argc[k].off == i * 4u) tab[i].argc = vslot_argc[k].argc;
    }
    hle_register(tab, SLOTS);
    for (uint32_t i = 0; i < SLOTS; i++) H32(vt + 4u * i) = hle_trampoline(dll, tab[i].name);
    H32(obj) = vt;
    return obj;
}

/* ---- D3D9 HLE (reconnaissance → native-first device; rendering is a no-op until the WebGPU backend) ----
 * COM objects: a guest object whose first dword is a vtable of trampolines. Methods are __stdcall with
 * `this` in ecx; the callee pops the stack args. Generic slots return S_OK (0) and log under
 * BFH_DBG_STUBCALLS. Specific slots below give the engine enough to create a device and run its loop. */
typedef struct { uint32_t off; HleFn fn; uint8_t argc; } ComSlot;
static void hle_com_generic(CPU* c) {
    uint32_t from = H32(c->esp), off = 0xFFFFFFFFu;
    if (H8(from - 3) == 0xFF && (H8(from - 2) & 0xF8) == 0x50) off = H8(from - 1);
    else if (H8(from - 6) == 0xFF && (H8(from - 5) & 0xF8) == 0x90) off = H32(from - 4);
    if (getenv("BFH_DBG_STUBCALLS"))
        port_log("D3D9CALL this=%08x slot=+0x%x from %08x args %08x %08x %08x %08x", c->ecx, off, from,
                 H32(c->esp + 4), H32(c->esp + 8), H32(c->esp + 12), H32(c->esp + 16));
    c->eax = 0;   /* S_OK */
}
static uint32_t com_object(const char* dll, const char* cls, const ComSlot* ov, int nov) {
    enum { SLOTS = 256 };
    Hle* tab = calloc(SLOTS, sizeof *tab);
    uint32_t vt = guest_alloc(SLOTS * 4u, 16), obj = guest_alloc(0x400, 16);
    for (uint32_t i = 0; i < SLOTS; i++) {
        char* nm = malloc(80);
        snprintf(nm, 80, "%s::vslot_%03x", cls, i * 4u);
        tab[i].dll = dll; tab[i].name = nm; tab[i].argc = 0; tab[i].fn = hle_com_generic;
        for (int k = 0; k < nov; k++)
            if (ov[k].off == i * 4u) { tab[i].fn = ov[k].fn; tab[i].argc = ov[k].argc; }
    }
    hle_register(tab, SLOTS);
    for (uint32_t i = 0; i < SLOTS; i++) H32(vt + 4u * i) = hle_trampoline(dll, tab[i].name);
    H32(obj) = vt;
    return obj;
}
/* IUnknown (COM is __stdcall: `this` = first stack arg = ARG0; real args start at ARG1) */
static void hle_com_qi(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("COM QI this=%08x riid=%08x ppv=%08x", ARG(0), ARG(1), ARG(2)); if (ARG(2)) H32(ARG(2)) = ARG(0); c->eax = 0; }
static void hle_com_ref(CPU* c) { c->eax = 1; }                                      /* AddRef/Release */
/* IDirect3D9 (__stdcall: this=ARG0) */
static void hle_d3d9_adaptercount(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("D3D9 GetAdapterCount -> 1"); c->eax = 1; }
static void hle_d3d9_displaymode(CPU* c) {   /* GetAdapterDisplayMode(this, Adapter, D3DDISPLAYMODE*) */
    uint32_t m = ARG(2);
    if (getenv("BFH_DBG_STUBCALLS")) port_log("D3D9 GetAdapterDisplayMode mode=%08x", m);
    if (m) { H32(m + 0) = 1024; H32(m + 4) = 768; H32(m + 8) = 60; H32(m + 12) = 22; /* D3DFMT_X8R8G8B8 */ }
    c->eax = 0;
}
static void hle_d3d9_devcaps(CPU* c) {       /* GetDeviceCaps(this, Adapter, D3DCAPS9*) — real D3DCAPS9 offsets + DX9 3.0 shaders */
    uint32_t cp = ARG(2);
    if (getenv("BFH_DBG_STUBCALLS")) port_log("D3D9 GetDeviceCaps adapter=%u caps=%08x", ARG(1), cp);
    if (cp) {
        memset(GSTR(cp), 0, 0x160);
        H32(cp + 0x00) = 1;                  /* DeviceType = D3DDEVTYPE_HAL */
        H32(cp + 0x08) = 0x00020000;         /* Caps */
        H32(cp + 0x0c) = 0x00000001;         /* Caps2 */
        H32(cp + 0x58) = 4096;               /* MaxTextureWidth */
        H32(cp + 0x5c) = 4096;               /* MaxTextureHeight */
        H32(cp + 0x60) = 4096;               /* MaxVolumeExtent */
        H32(cp + 0x64) = 0x000000ff;         /* MaxTextureRepeat */
        H32(cp + 0x100) = 8;                 /* MaxActiveLights */
        H32(cp + 0x104) = 4;                 /* MaxUserClipPlanes */
        H32(cp + 0x108) = 4;                 /* MaxVertexBlendMatrices */
        H32(cp + 0x11c) = 16;                /* MaxStreams */
        H32(cp + 0x120) = 0xFFFE0300;        /* VertexShaderVersion = 3.0 */
        H32(cp + 0x124) = 256;               /* MaxVertexShaderConst */
        H32(cp + 0x128) = 0xFFFF0300;        /* PixelShaderVersion = 3.0 */
        H32(cp + 0x130) = 8;                 /* MaxTextureBlendStages */
        H32(cp + 0x134) = 8;                 /* MaxSimultaneousTextures */
    }
    c->eax = 0;
}
static uint32_t g_d3d9_device, g_d3d9_surface, g_d3d9_swapchain;
/* --- IDirect3DSurface9 --- */
static void hle_surf_getdesc(CPU* c) {   /* GetDesc(D3DSURFACE_DESC*) — Format/Type/Usage/Pool/W/H */
    uint32_t d = ARG(1);
    if (d) { memset(GSTR(d), 0, 32);
        H32(d+0)=22; H32(d+4)=1; H32(d+8)=1; H32(d+12)=1; H32(d+24)=1024; H32(d+28)=768; }
    c->eax = 0;
}
static void hle_surf_getdevice(CPU* c) { if (ARG(1)) H32(ARG(1)) = g_d3d9_device; c->eax = 0; }
static void hle_surf_unlock(CPU* c) { c->eax = 0; }
/* --- IDirect3DSwapChain9 --- */
static void hle_sc_present(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("SC Present"); c->eax = 0; }
static void hle_sc_getbb(CPU* c) {       /* GetBackBuffer(BackBuffer, Type, ppSurface) */
    if (!g_d3d9_surface) {
        static const ComSlot s_ov[] = {
            {0x00,hle_com_qi,3},{0x04,hle_com_ref,1},{0x08,hle_com_ref,1},
            {0x0c,hle_surf_getdevice,2},{0x20,hle_surf_getdesc,2},{0x24,hle_com_generic,4},{0x28,hle_surf_unlock,1},
        };
        g_d3d9_surface = com_object("d3d9.dll","IDirect3DSurface9",s_ov,7);
    }
    if (ARG(2)) H32(ARG(2)) = g_d3d9_surface;
    if (getenv("BFH_DBG_STUBCALLS")) port_log("SC GetBackBuffer -> surf %08x", g_d3d9_surface);
    c->eax = 0;
}
static void hle_sc_getdevice(CPU* c) { if (ARG(1)) H32(ARG(1)) = g_d3d9_device; c->eax=0; }
static void hle_sc_getdm(CPU* c) { uint32_t m=ARG(1); if(m){H32(m+0)=1024;H32(m+4)=768;H32(m+8)=60;H32(m+12)=22;} c->eax=0; }
static void hle_dev_getswapchain(CPU* c) {  /* GetSwapChain(Adapter, ppSwapChain) */
    if (!g_d3d9_swapchain) {
        static const ComSlot sc_ov[] = {
            {0x00,hle_com_qi,3},{0x04,hle_com_ref,1},{0x08,hle_com_ref,1},
            {0x0c,hle_sc_present,5},{0x10,hle_sc_getbb,4},{0x18,hle_sc_getdm,2},{0x1c,hle_sc_getdevice,2},
        };
        g_d3d9_swapchain = com_object("d3d9.dll","IDirect3DSwapChain9",sc_ov,8);
    }
    if (ARG(2)) H32(ARG(2)) = g_d3d9_swapchain;
    if (getenv("BFH_DBG_STUBCALLS")) port_log("Device GetSwapChain -> sc %08x", g_d3d9_swapchain);
    c->eax = 0;
}
static void hle_d3d9_createdevice(CPU* c) {  /* CreateDevice(this,Adapter,Type,hWnd,Flags,pPP,ppDevice) */
    if (!g_d3d9_device) {
        static const ComSlot dev_ov[] = {
            { 0x00, hle_com_qi, 3 }, { 0x04, hle_com_ref, 1 }, { 0x08, hle_com_ref, 1 },
            { 0x38, hle_dev_getswapchain, 3 },   /* GetSwapChain(Adapter,ppSwapChain) */
        };
        g_d3d9_device = com_object("d3d9.dll", "IDirect3DDevice9", dev_ov, 4);
    }
    uint32_t ppdev = ARG(6);
    if (ppdev) H32(ppdev) = g_d3d9_device;
    port_note("D3D9 CreateDevice -> device %08x (hwnd %08x) ppdev=%08x", g_d3d9_device, ARG(3), ppdev);
    c->eax = 0;
}
static const ComSlot d3d9_ov[] = {
    { 0x00, hle_com_qi, 3 }, { 0x04, hle_com_ref, 1 }, { 0x08, hle_com_ref, 1 },
    { 0x0c, hle_com_generic, 1 },        /* TestCooperativeLevel(this) */
    { 0x10, hle_d3d9_adaptercount, 1 },  /* GetAdapterCount(this) */
    { 0x14, hle_com_generic, 4 },        /* GetAdapterIdentifier(this,Adapter,Flags,pIdent) */
    { 0x18, hle_com_generic, 3 },        /* GetAdapterModeCount(this,Adapter,Format) */
    { 0x1c, hle_com_generic, 5 },        /* EnumAdapterModes(this,Adapter,Format,Mode,pMode) */
    { 0x20, hle_d3d9_displaymode, 3 },   /* GetAdapterDisplayMode(this,Adapter,pMode) */
    { 0x24, hle_com_generic, 6 },        /* CheckDeviceType */
    { 0x28, hle_com_generic, 7 },        /* CheckDeviceFormat */
    { 0x2c, hle_com_generic, 7 },        /* CheckDeviceMultiSampleType */
    { 0x30, hle_com_generic, 6 },        /* CheckDepthStencilMatch */
    { 0x34, hle_com_generic, 5 },        /* CheckDeviceFormatConversion */
    { 0x38, hle_d3d9_devcaps, 3 },       /* GetDeviceCaps(this,Adapter,pCaps) */
    { 0x3c, hle_com_generic, 2 },        /* GetAdapterMonitor(this,Adapter) */
    { 0x40, hle_d3d9_createdevice, 7 },  /* CreateDevice */
};
/* IStream (ole32 CreateStreamOnHGlobal) — a REAL COM object, not a fake 0x7000 pointer.
 * Empty in-memory stream: reads return 0 bytes, writes accepted, stat reports size 0. */
static uint32_t g_istream;
static void hle_istream_read(CPU* c) {   /* Read(pv, cb, pcbRead) */
    uint32_t pv = ARG(1), cb = ARG(2), pcb = ARG(3);
    if (pv) memset(GSTR(pv), 0, cb < 0x10000u ? cb : 0x10000u);
    if (pcb) H32(pcb) = 0;
    c->eax = 0;
}
static void hle_istream_write(CPU* c) { if (ARG(3)) H32(ARG(3)) = ARG(2); c->eax = 0; }   /* Write(pv,cb,pcbWritten) */
static void hle_istream_seek(CPU* c)  { if (ARG(3)) H32(ARG(3)) = 0; c->eax = 0; }          /* Seek(move,origin,pNewPos) */
static void hle_istream_stat(CPU* c)  { if (ARG(1)) memset(GSTR(ARG(1)), 0, 0x48); c->eax = 0; }  /* Stat(STATSTG*,flags) */
static void hle_istream_ok(CPU* c)    { c->eax = 0; }
static void hle_istream_clone(CPU* c) { if (ARG(1)) H32(ARG(1)) = g_istream; c->eax = 0; }  /* Clone(ppstm) */
static void hle_CreateStreamOnHGlobal(CPU* c) {  /* CreateStreamOnHGlobal(hGlobal, fDeleteOnRelease, ppstm) */
    if (!g_istream) {
        static const ComSlot ist_ov[] = {
            {0x00,hle_com_qi,3},{0x04,hle_com_ref,1},{0x08,hle_com_ref,1},
            {0x0c,hle_istream_read,4},{0x10,hle_istream_write,4},{0x14,hle_istream_seek,4},
            {0x18,hle_istream_ok,2},{0x1c,hle_istream_ok,5},{0x20,hle_istream_ok,2},{0x24,hle_istream_ok,1},
            {0x28,hle_istream_ok,4},{0x2c,hle_istream_ok,4},{0x30,hle_istream_stat,3},{0x34,hle_istream_clone,2},
        };
        g_istream = com_object("ole32.dll","IStream",ist_ov,15);
    }
    if (ARG(2)) H32(ARG(2)) = g_istream;
    c->eax = 0;
}
/* A std::string (28 bytes: chars or pointer at +4, size +0x14, capacity +0x18) built in place. */
static void put_std_string(uint32_t s, const char* z) {
    uint32_t n = (uint32_t)strlen(z);
    if (n < 16u) { memcpy(GSTR(s + 4), z, n + 1); H32(s + 0x18) = 15; }
    else { uint32_t b = guest_alloc(n + 1, 16); memcpy(GSTR(b), z, n + 1); H32(s + 4) = b; H32(s + 0x18) = n; }
    H32(s + 0x14) = n;
}
/* Register a named service the way the exe registers hWndBf2TempSlt (0x473343): a 0x2c entry {name, ptr, 0, 0, 4}
   handed to locator->vslot 0x40; get(name) later returns *ptr. */
static void register_service(CPU* c, uint32_t locator, const char* name, uint32_t obj) {
    uint32_t var = guest_alloc(4, 4), e = guest_alloc(0x2c, 16);
    H32(var) = obj;
    put_std_string(e, name);
    H32(e + 0x1c) = var; H32(e + 0x20) = 0; H32(e + 0x24) = 0; H32(e + 0x28) = 4;
    uint32_t fn = H32(H32(locator) + 0x40);
    Reg saved[8]; memcpy(saved, c->r, sizeof saved);
    c->r[1].d = locator;                                    /* thiscall */
    guest_call_args(c, fn, 1, &e);
    memcpy(c->r, saved, sizeof saved);                      /* an HLE leaves the caller's registers alone */
    port_note("RendDX9 HLE: registered service \"%s\" = %08x (via %08x)", name, obj, var);
}
static void hle_RendDX9_initDll(CPU* c) {
    uint32_t locator = ARG(0);
    /* Reconnaissance only: with the stub services the engine reaches DirectInput and init returns false (ESTADO
       round 6). Default off keeps the verified behaviour; false makes the loader drop the module as before. */
    if (!getenv("BFH_PLUGIN_HLE")) { c->eax = 0; return; }
    register_service(c, locator, "Renderer", stub_object("RendDX9.dll", "Renderer"));
    register_service(c, locator, "GeometryTemplateManager", stub_object("RendDX9.dll", "GeometryTemplateManager"));
    c->eax = 1;                                             /* the loader keeps the module only on a true result */
}
static void hle_RendDX9_deinitDll(CPU* c) { c->eax = 1; }
/* DirectInput8Create(hinst, version, riid, ppvOut, punkOuter): stdcall, 5 args. As an unimplemented stub its argument
   count was guessed wrong (RET-GARBAGE right after the call from 0x84e61d). Fail it the way a machine without
   DirectInput would, with *ppvOut = NULL, until input is actually provided. */
static void hle_DirectInput8Create(CPU* c) { if (ARG(3)) H32(ARG(3)) = 0; c->eax = 0x80004005u; }   /* E_FAIL */

/* D3D9 reconnaissance: Direct3DCreate9(SDKVersion) returns a stub IDirect3D9 COM object whose vtable slots
 * are logged generic stubs (BFH_DBG_STUBCALLS=1). This inventories which D3D9 methods the recompiled
 * renderer calls and with what args — the input to the real D3D9 HLE decision. NOT a renderer. */
static void hle_Direct3DCreate9(CPU* c) { c->eax = com_object("d3d9.dll", "IDirect3D9", d3d9_ov, (int)(sizeof d3d9_ov / sizeof d3d9_ov[0])); if (getenv("BFH_DBG_STUBCALLS")) port_log("Direct3DCreate9(sdk=%u) -> obj %08x", ARG(0), c->eax); }

/* ---- DXDiag (DirectX version detection) ---------------------------------------------------------
   The renderer calls CoCreateInstance(CLSID_DXDiagProvider) and reads the DirectX version from its
   container tree to decide whether DX9c is present; without this the read fails and it shows
   "DirectX 9.0c or higher is required". These stubs answer Initialize / GetRootContainer /
   GetChildContainer / GetProp and advertise version 9.0c (4.09.0000.0904). */
static uint32_t dxdiag_make_container(void);
static void dxdiag_prov_init(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("DXDiag Initialize"); c->eax = 0; }
static void dxdiag_prov_getroot(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("DXDiag GetRootContainer ARG1(out)=%08x", ARG(1)); if (ARG(1)) H32(ARG(1)) = dxdiag_make_container(); c->eax = 0; }
static void dxdiag_cont_getnumchild(CPU* c) { if (ARG(1)) H32(ARG(1)) = 0; c->eax = 0; }
static void dxdiag_cont_enumchild(CPU* c) { c->eax = 0x80004005u; }
static void dxdiag_cont_getchild(CPU* c) { if (getenv("BFH_DBG_STUBCALLS")) port_log("DXDiag GetChildContainer ARG2(out)=%08x", ARG(2)); if (ARG(2)) H32(ARG(2)) = dxdiag_make_container(); c->eax = 0; }
static void dxdiag_cont_getnumprops(CPU* c) { if (ARG(1)) H32(ARG(1)) = 0; c->eax = 0; }
static void dxdiag_cont_enumprops(CPU* c) { c->eax = 0x80004005u; }
static void dxdiag_cont_getprop(CPU* c) {
    uint32_t name = ARG(1), pv = ARG(2);
    if (getenv("BFH_DBG_STUBCALLS")) port_log("DXDiag GetProp name=%08x var=%08x", name, pv);
    if (pv) {
        memset(GSTR(pv), 0, 16);
        if (name == 0x22d188cu) {   /* this prop is read as a BSTR (cmp word == 8) */
            static const char ver[] = "4.09.0000.0904";          /* DirectX 9.0c */
            int n = (int)sizeof ver;
            uint32_t bstr = guest_alloc((uint32_t)(n * 2), 4);
            for (int i = 0; i < n; i++) { GSTR(bstr + (uint32_t)i * 2u)[0] = ver[i]; GSTR(bstr + (uint32_t)i * 2u)[1] = 0; }
            H32(pv + 0) = 8;        /* vt = VT_BSTR */
            H32(pv + 8) = bstr;
        } else {                    /* others are read as VT_UI4 (cmp word == 0x13) */
            H32(pv + 0) = 0x13;     /* vt = VT_UI4 */
            H32(pv + 8) = 0x00090003u;
        }
    }
    c->eax = 0;
}
static const ComSlot dxdiag_prov_ov[] = {
    { 0x00, hle_com_qi, 3 }, { 0x04, hle_com_ref, 1 }, { 0x08, hle_com_ref, 1 },
    { 0x0c, dxdiag_prov_init, 2 },       /* Initialize(this, pInitParams) */
    { 0x10, dxdiag_prov_getroot, 2 },    /* GetRootContainer(this, ppContainer) */
};
static const ComSlot dxdiag_cont_ov[] = {
    { 0x00, hle_com_qi, 3 }, { 0x04, hle_com_ref, 1 }, { 0x08, hle_com_ref, 1 },
    { 0x0c, dxdiag_cont_getnumchild, 2 },   /* GetNumberOfChildContainers(this, pdw) */
    { 0x10, dxdiag_cont_enumchild, 5 },     /* EnumChildContainerNames(this, i, name, cch, &cchOut) */
    { 0x14, dxdiag_cont_getchild, 3 },      /* GetChildContainer(this, name, ppContainer) */
    { 0x18, dxdiag_cont_getnumprops, 2 },   /* GetNumberOfProps(this, pdw) */
    { 0x1c, dxdiag_cont_enumprops, 5 },     /* EnumPropNames(this, i, name, cch, &cchOut) */
    { 0x20, dxdiag_cont_getprop, 3 },       /* GetProp(this, name, pvar) */
};
static uint32_t dxdiag_make_container(void) {
    uint32_t o = com_object("dxdiag.dll", "IDxDiagContainer", dxdiag_cont_ov, (int)(sizeof dxdiag_cont_ov / sizeof dxdiag_cont_ov[0]));
    if (getenv("BFH_DBG_STUBCALLS")) port_log("DXDiag container obj=%08x vtable=%08x slot5=%08x", o, o ? H32(o) : 0, o ? H32(H32(o) + 0x14) : 0);
    return o;
}
static void hle_CoInitialize(CPU* c) { c->eax = 0; }        /* S_OK */
static void hle_CoUninitialize(CPU* c) { c->eax = 0; }
static void hle_VariantInit(CPU* c) { if (ARG(0)) memset(GSTR(ARG(0)), 0, 16); c->eax = 0; }
static void hle_VariantClear(CPU* c) { if (ARG(0)) memset(GSTR(ARG(0)), 0, 16); c->eax = 0; }
static void hle_CoCreateInstance(CPU* c) {
    /* CoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv) — 5 args, none a `this` */
    uint32_t clsid_ptr = ARG(0), ppv = ARG(4);
    uint32_t d1 = clsid_ptr ? H32(clsid_ptr) : 0;
    if (getenv("BFH_DBG_STUBCALLS")) port_log("CoCreateInstance clsid.Data1=%08x", d1);
    if (ppv) {
        if (d1 == 0xa65b8071u)   /* CLSID_DXDiagProvider {a65b8071-9a5b-491d-a446-1ca7aab2a945} */
            H32(ppv) = com_object("dxdiag.dll", "IDxDiagProvider", dxdiag_prov_ov, (int)(sizeof dxdiag_prov_ov / sizeof dxdiag_prov_ov[0]));
        else
            H32(ppv) = 0;
    }
    c->eax = 0;   /* S_OK */
}

static const Hle misc[] = {
    { "ole32.dll", "CoInitialize", 1, hle_CoInitialize },
    { "ole32.dll", "CoUninitialize", 0, hle_CoUninitialize },
    { "ole32.dll", "CoCreateInstance", 5, hle_CoCreateInstance },
    { "OLEAUT32.dll", "VariantInit", 1, hle_VariantInit },
    { "OLEAUT32.dll", "VariantClear", 1, hle_VariantClear },
    { "ADVAPI32.dll", "RegOpenKeyA", 3, hle_RegOpenKeyA },
    { "ADVAPI32.dll", "RegOpenKeyExA", 5, hle_RegOpenKeyExA },
    { "ADVAPI32.dll", "RegCloseKey", 1, hle_RegCloseKey },
    { "ADVAPI32.dll", "RegEnumKeyExA", 8, hle_RegEnumKeyExA },
    { "ADVAPI32.dll", "RegQueryValueExA", 6, hle_RegQueryValueExA },
    { "ADVAPI32.dll", "CryptAcquireContextA", 5, hle_CryptAcquireContextA },
    { "ADVAPI32.dll", "CryptReleaseContext", 2, hle_CryptReleaseContext },
    { "ADVAPI32.dll", "CryptGenRandom", 3, hle_CryptGenRandom },
    { "ADVAPI32.dll", "AllocateAndInitializeSid", 11, hle_AllocateAndInitializeSid },
    { "ADVAPI32.dll", "FreeSid", 1, hle_FreeSid },
    { "ADVAPI32.dll", "CheckTokenMembership", 3, hle_CheckTokenMembership },
    { "WS2_32.dll", "WSAStartup", 2, hle_WSAStartup },
    { "WS2_32.dll", "WSACleanup", 0, hle_WSACleanup },
    { "WS2_32.dll", "WSAGetLastError", 0, hle_WSAGetLastError },
    { "WS2_32.dll", "WSASetLastError", 1, hle_WSASetLastError },
    { "WS2_32.dll", "htons", 1, hle_htons_ },
    { "WS2_32.dll", "ntohs", 1, hle_ntohs_ },
    { "WS2_32.dll", "htonl", 1, hle_htonl_ },
    { "WS2_32.dll", "ntohl", 1, hle_ntohl_ },
    { "WS2_32.dll", "inet_addr", 1, hle_inet_addr },
    { "WS2_32.dll", "inet_ntoa", 1, hle_inet_ntoa },
    { "WS2_32.dll", "socket", 3, hle_socket2 },
    { "WS2_32.dll", "closesocket", 1, hle_closesocket2 },
    { "WS2_32.dll", "gethostbyname", 1, hle_gethostbyname_ },
    { "WS2_32.dll", "gethostname", 2, hle_gethostname_ },
    { "WS2_32.dll", "select", 5, hle_select_ },
    { "WS2_32.dll", "ioctlsocket", 3, hle_ioctlsocket_ },
    { "WS2_32.dll", "WSACreateEvent", 0, hle_WSACreateEvent_ },
    { "WS2_32.dll", "WSACloseEvent", 1, hle_WSACloseEvent_ },
    { "WS2_32.dll", "WSAEventSelect", 3, hle_WSAEventSelect_ },
    { "WS2_32.dll", "WSAWaitForMultipleEvents", 5, hle_WSAWaitForMultipleEvents_ },
    { "WS2_32.dll", "WSAResetEvent", 1, hle_WSAResetEvent_ },
    { "WS2_32.dll", "WSASetEvent", 1, hle_WSASetEvent_ },
    { "WS2_32.dll", "WSAGetOverlappedResult", 5, hle_WSAGetOverlappedResult_ },
    { "WS2_32.dll", "connect", 3, hle_connect },
    { "WS2_32.dll", "bind", 3, hle_bind },
    { "WS2_32.dll", "listen", 2, hle_listen },
    { "WS2_32.dll", "accept", 3, hle_accept },
    { "WS2_32.dll", "send", 4, hle_send },
    { "WS2_32.dll", "recv", 4, hle_recv },
    { "WS2_32.dll", "shutdown", 2, hle_shutdown_ },
    { "WS2_32.dll", "setsockopt", 5, hle_setsockopt_ },
    { "WS2_32.dll", "getsockopt", 5, hle_getsockopt_ },
    { "WS2_32.dll", "getpeername", 3, hle_getpeername_ },
    { "WS2_32.dll", "getsockname", 3, hle_getsockname_ },
    { "GDI32.dll", "CreateSolidBrush", 1, hle_CreateSolidBrush },
    { "GDI32.dll", "CreateRoundRectRgn", 6, hle_CreateRoundRectRgn },
    { "gdiplus.dll", "GdiplusStartup", 3, hle_GdiplusStartup },
    { "gdiplus.dll", "GdiplusShutdown", 1, hle_GdiplusShutdown },
    { "gdiplus.dll", "GdipAlloc", 1, hle_GdipAlloc },
    { "gdiplus.dll", "GdipFree", 1, hle_GdipFree },
    { "gdiplus.dll", "GdipCreateBitmapFromStream", 2, hle_GdipCreateBitmapFromStream },
    { "gdiplus.dll", "GdipCreateBitmapFromStreamICM", 2, hle_GdipCreateBitmapFromStream },
    { "gdiplus.dll", "GdipCloneImage", 2, hle_GdipCloneImage },
    { "gdiplus.dll", "GdipDisposeImage", 1, hle_GdipDisposeImage },
    { "gdiplus.dll", "GdipGetImageWidth", 2, hle_GdipGetImageWidth },
    { "gdiplus.dll", "GdipGetImageHeight", 2, hle_GdipGetImageHeight },
    { "gdiplus.dll", "GdipCreateFromHDC", 2, hle_GdipCreateFromHDC },
    { "gdiplus.dll", "GdipDeleteGraphics", 1, hle_GdipDeleteGraphics },
    { "gdiplus.dll", "GdipDrawImageRectI", 6, hle_GdipDrawImageRectI },
    { "ole32.dll", "CreateStreamOnHGlobal", 3, hle_CreateStreamOnHGlobal },
    { "SHELL32.dll", "ShellExecuteA", 6, hle_ShellExecuteA },
    { "SHELL32.dll", "ShellExecuteExA", 1, hle_ShellExecuteExA },
    { "SHELL32.dll", "SHFileOperationW", 1, hle_SHFileOperationW },
    { "SHELL32.dll", "SHGetFolderPathW", 5, hle_SHGetFolderPathW },
    { "WINHTTP.dll", "WinHttpOpen", 5, hle_WinHttpOpen },
    { "WINHTTP.dll", "WinHttpConnect", 4, hle_WinHttpConnect },
    { "WINHTTP.dll", "WinHttpOpenRequest", 7, hle_WinHttpOpenRequest },
    { "WINHTTP.dll", "WinHttpSendRequest", 7, hle_WinHttpSendRequest },
    { "WINHTTP.dll", "WinHttpReceiveResponse", 2, hle_WinHttpReceiveResponse },
    { "WINHTTP.dll", "WinHttpReadData", 4, hle_WinHttpReadData },
    { "WINHTTP.dll", "WinHttpCloseHandle", 1, hle_WinHttpCloseHandle },
    { "WINHTTP.dll", "WinHttpSetOption", 4, hle_WinHttpSetOption },
    { "WINHTTP.dll", "WinHttpSetTimeouts", 5, hle_WinHttpSetTimeouts },
    { "WINHTTP.dll", "WinHttpAddRequestHeaders", 4, hle_WinHttpAddRequestHeaders },
    { "WINHTTP.dll", "WinHttpCrackUrl", 4, hle_WinHttpCrackUrl },
    { "dbghelp.dll", "MiniDumpWriteDump", 7, hle_MiniDumpWriteDump },
    { "CRYPT32.dll", "CryptProtectData", 7, hle_CryptProtectData },
    { "IPHLPAPI.DLL", "GetAdaptersInfo", 2, hle_GetAdaptersInfo },
    { "NETAPI32.dll", "Netbios", 1, hle_Netbios },
    { "MemoryDll.dll", "?bf_malloc@memory@hfe@dice@@YAPAXIH@Z", CDECL_ARGS, hle_bf_malloc },
    { "MemoryDll.dll", "?bf_free@memory@hfe@dice@@YAXPAX@Z", CDECL_ARGS, hle_bf_free },
    { "MemoryDll.dll", "?addMemoryName@memory@hfe@dice@@YAHPBD@Z", CDECL_ARGS, hle_addMemoryName },
    { "MemoryDll.dll", "?memory_update_modules@memory@hfe@dice@@YAXPBD@Z", CDECL_ARGS, hle_memory_update_modules },
    { "MemoryDll.dll", "?get_accumulated_allocation_call_count@memory@hfe@dice@@YAHXZ", CDECL_ARGS, hle_get_accumulated_allocation_call_count },
    { "MemoryDll.dll", "?get_total_allocation_call_count@memory@hfe@dice@@YAHXZ", CDECL_ARGS, hle_get_total_allocation_call_count },
    { "MemoryDll.dll", "?get_accumulated_bytes_allocated@memory@hfe@dice@@YA_JXZ", CDECL_ARGS, hle_get_accumulated_bytes_allocated },
    { "MemoryDll.dll", "?get_total_bytes_allocated@memory@hfe@dice@@YAHXZ", CDECL_ARGS, hle_get_total_bytes_allocated },
    { "MemoryDll.dll", "?histogramCurrentUsedMemory@memory@hfe@dice@@YAIXZ", CDECL_ARGS, hle_histogramCurrentUsedMemory },
    { "MemoryDll.dll", "?set_max_alloc_size@memory@hfe@dice@@YAXI@Z", CDECL_ARGS, hle_set_max_alloc_size },
    { "MemoryDll.dll", "?nextVisualFrame@memory@hfe@dice@@YAXXZ", CDECL_ARGS, hle_nextVisualFrame },
    { "MemoryDll.dll", "?nextPhysicFrame@memory@hfe@dice@@YAXXZ", CDECL_ARGS, hle_nextPhysicFrame },
    { "MemoryDll.dll", "?register_err_callback@memory@hfe@dice@@YAXP6AX_NPBD@Z@Z", CDECL_ARGS, hle_register_err_callback },
    { "MemoryDll.dll", "?getCrashLocation@memory@hfe@dice@@YAPAXXZ", CDECL_ARGS, hle_getCrashLocation },
    { "MemoryDll.dll", "?getStatus@memory@hfe@dice@@YAPADPBD@Z", CDECL_ARGS, hle_getStatus },
    { "dice_py.dll", "Py_Initialize", CDECL_ARGS, hle_Py_Initialize },
    { "dice_py.dll", "Py_Finalize", CDECL_ARGS, hle_Py_Finalize },
    { "dice_py.dll", "Py_IsInitialized", CDECL_ARGS, hle_Py_IsInitialized },
    { "dice_py.dll", "PyRun_SimpleString", CDECL_ARGS, hle_PyRun_SimpleString },
    { "dice_py.dll", "PyImport_ImportModule", CDECL_ARGS, hle_PyImport_ImportModule },
    { "dice_py.dll", "PyErr_Occurred", CDECL_ARGS, hle_PyErr_Occurred },
    { "dice_py.dll", "PyErr_Clear", CDECL_ARGS, hle_PyErr_Clear },
    { "dice_py.dll", "PyErr_Print", CDECL_ARGS, hle_PyErr_Print },
    { "dice_py.dll", "PyErr_SetString", CDECL_ARGS, hle_PyErr_SetString },
    { "dice_py.dll", "PyErr_Format", CDECL_ARGS, hle_PyErr_Format },
    { "dice_py.dll", "PyObject_CallObject", CDECL_ARGS, hle_PyObject_CallObject },
    { "dice_py.dll", "PyObject_CallFunction", CDECL_ARGS, hle_PyObject_CallFunction },
    { "dice_py.dll", "PyObject_CallMethod", CDECL_ARGS, hle_PyObject_CallMethod },
    { "dice_py.dll", "PyCallable_Check", CDECL_ARGS, hle_PyCallable_Check },
    { "dice_py.dll", "PyDict_New", CDECL_ARGS, hle_PyDict_New },
    { "dice_py.dll", "PyDict_GetItemString", CDECL_ARGS, hle_PyDict_GetItemString },
    { "dice_py.dll", "PyModule_GetDict", CDECL_ARGS, hle_PyModule_GetDict },
    { "dice_py.dll", "PyObject_GetAttrString", CDECL_ARGS, hle_PyObject_GetAttrString },
    { "dice_py.dll", "PyObject_SetAttrString", CDECL_ARGS, hle_PyObject_SetAttrString },
    { "dice_py.dll", "PyTuple_New", CDECL_ARGS, hle_PyTuple_New },
    { "dice_py.dll", "PyTuple_SetItem", CDECL_ARGS, hle_PyTuple_SetItem },
    { "dice_py.dll", "PyTuple_GetItem", CDECL_ARGS, hle_PyTuple_GetItem },
    { "dice_py.dll", "PyTuple_Size", CDECL_ARGS, hle_PyTuple_Size },
    { "dice_py.dll", "PyInt_FromLong", CDECL_ARGS, hle_PyInt_FromLong },
    { "dice_py.dll", "PyInt_AsLong", CDECL_ARGS, hle_PyInt_AsLong },
    { "dice_py.dll", "PyLong_FromLongLong", CDECL_ARGS, hle_PyLong_FromLongLong },
    { "dice_py.dll", "PyFloat_FromDouble", CDECL_ARGS, hle_PyFloat_FromDouble },
    { "dice_py.dll", "PyFloat_AsDouble", CDECL_ARGS, hle_PyFloat_AsDouble },
    { "dice_py.dll", "PyString_FromString", CDECL_ARGS, hle_PyString_FromString },
    { "dice_py.dll", "PyString_AsString", CDECL_ARGS, hle_PyString_AsString },
    { "dice_py.dll", "PyBool_FromLong", CDECL_ARGS, hle_PyBool_FromLong },
    { "dice_py.dll", "PyClass_New", CDECL_ARGS, hle_PyClass_New },
    { "dice_py.dll", "PyMethod_New", CDECL_ARGS, hle_PyMethod_New },
    { "dice_py.dll", "PyCFunction_NewEx", CDECL_ARGS, hle_PyCFunction_NewEx },
    { "dice_py.dll", "PyCObject_AsVoidPtr", CDECL_ARGS, hle_PyCObject_AsVoidPtr },
    { "dice_py.dll", "PyCObject_FromVoidPtr", CDECL_ARGS, hle_PyCObject_FromVoidPtr },
    { "dice_py.dll", "PyType_IsSubtype", CDECL_ARGS, hle_PyType_IsSubtype },
    { "dice_py.dll", "Py_InitModule4", CDECL_ARGS, hle_Py_InitModule4 },
    { "EasyWeb.dll", "__stub", CDECL_ARGS, hle_EasyWeb_Stub },
    { "RendDX9.dll", "initDll", CDECL_ARGS, hle_RendDX9_initDll },
    { "DINPUT8.dll", "DirectInput8Create", 5, hle_DirectInput8Create },
    { "d3d9.dll", "Direct3DCreate9", 1, hle_Direct3DCreate9 },
    { "RendDX9.dll", "deinitDll", CDECL_ARGS, hle_RendDX9_deinitDll },
};

static const HleData misc_data[] = {
    { "dice_py.dll", "_Py_NoneStruct", py_none, sizeof py_none },
    { "dice_py.dll", "PyExc_RuntimeError", py_types, 4 },
    { "dice_py.dll", "PyInt_Type", py_types + 1, 4 },
    { "dice_py.dll", "PyFloat_Type", py_types + 2, 4 },
    { "dice_py.dll", "PyString_Type", py_types + 3, 4 },
    { "dice_py.dll", "PyTuple_Type", py_types + 4, 4 },
    { "dice_py.dll", "PyCObject_Type", py_types + 5, 4 },
    { "dice_py.dll", "Py_VerboseFlag", &py_flags, 4 },
    { "dice_py.dll", "Py_NoSiteFlag", &py_flags, 4 },
};

void hle_misc_register(void) {
    hle_register(misc, (int)(sizeof misc / sizeof misc[0]));
    hle_register_data(misc_data, (int)(sizeof misc_data / sizeof misc_data[0]));
}

/* ---- winsock self-test: exercises the real handlers the client will use, through guest memory, so the layer is
 * proven before the game reaches it. Run with BFH_NET_SELFTEST=1. ---- */
uint32_t net_selftest(void) {
    uint32_t st = guest_alloc(512, 4);          /* fake stack, args live here exactly like a real call */
    if (!st) return 0;
    CPU* c = (CPU*)calloc(1, sizeof(CPU));
    if (!c) return 0;
    uint32_t sa = guest_alloc(16, 4);           /* sockaddr_in */
    uint32_t sa2 = guest_alloc(16, 4);
    uint32_t lenp = guest_alloc(4, 4);
    uint32_t buf = guest_alloc(16, 4);
    memset((void*)(uintptr_t)sa, 0, 16);
    memset((void*)(uintptr_t)sa2, 0, 16);
    memset((void*)(uintptr_t)buf, 0, 16);
    H16(sa) = 2;                                 /* AF_INET */
    H16(sa + 2) = 0;                             /* let the kernel pick the port */
    H32(sa + 4) = 0x0100007Fu;                   /* 127.0.0.1 */

    c->esp = st;
    H32(st + 4) = 0x0202; H32(st + 8) = 0;      /* WSAStartup */
    hle_WSAStartup(c);
    if (c->eax != 0) { port_log("NET-SELFTEST FAIL wsa_startup"); return 0; }

    uint32_t lis, cli, acc;
    H32(st + 4) = 2; H32(st + 8) = 1; H32(st + 12) = 0;   /* socket(AF_INET, SOCK_STREAM, 0) */
    c->esp = st; hle_socket2(c); lis = c->eax;
    if (lis == 0xFFFFFFFFu) { port_log("NET-SELFTEST FAIL socket(listener) wsa=%d", (int)c->eax); return 0; }

    H32(st + 4) = lis; H32(st + 8) = sa; H32(st + 12) = 16;
    c->esp = st; hle_bind(c);
    if (c->eax != 0) { port_log("NET-SELFTEST FAIL bind"); return 0; }

    H32(st + 4) = lis; H32(st + 8) = 1;
    c->esp = st; hle_listen(c);
    if (c->eax != 0) { port_log("NET-SELFTEST FAIL listen"); return 0; }

    H32(st + 4) = lis; H32(st + 8) = sa2; H32(st + 12) = lenp;
    c->esp = st; hle_getsockname_(c);
    if (c->eax != 0) { port_log("NET-SELFTEST FAIL getsockname"); return 0; }
    unsigned port = ((unsigned)H8(sa2 + 2) << 8) | (unsigned)H8(sa2 + 3);
    if (!port) { port_log("NET-SELFTEST FAIL no port from getsockname"); return 0; }

    H32(st + 4) = 2; H32(st + 8) = 1; H32(st + 12) = 0;
    c->esp = st; hle_socket2(c); cli = c->eax;
    if (cli == 0xFFFFFFFFu) { port_log("NET-SELFTEST FAIL socket(client)"); return 0; }

    H32(st + 4) = cli; H32(st + 8) = sa2; H32(st + 12) = 16;
    c->esp = st; hle_connect(c);
    if (c->eax != 0) { port_log("NET-SELFTEST FAIL connect port=%u", port); return 0; }

    H32(st + 4) = lis; H32(st + 8) = 0; H32(st + 12) = 0;
    c->esp = st; hle_accept(c); acc = c->eax;
    if (acc == 0xFFFFFFFFu) { port_log("NET-SELFTEST FAIL accept"); return 0; }

    H32(st + 4) = cli; H32(st + 8) = buf; H32(st + 12) = 4; H32(st + 16) = 0;
    memcpy((void*)(uintptr_t)buf, "PING", 5);
    c->esp = st; hle_send(c);
    if (c->eax != 4) { port_log("NET-SELFTEST FAIL send ret=%d", (int)c->eax); return 0; }

    memset((void*)(uintptr_t)buf, 0, 8);
    H32(st + 4) = acc; H32(st + 8) = buf; H32(st + 12) = 4; H32(st + 16) = 0;
    c->esp = st; hle_recv(c);
    if (c->eax != 4) { port_log("NET-SELFTEST FAIL recv ret=%d", (int)c->eax); return 0; }
    if (memcmp((void*)(uintptr_t)buf, "PING", 4) != 0) { port_log("NET-SELFTEST FAIL payload mismatch"); return 0; }

    H32(st + 4) = cli; c->esp = st; hle_closesocket2(c);
    H32(st + 4) = acc; c->esp = st; hle_closesocket2(c);
    H32(st + 4) = lis; c->esp = st; hle_closesocket2(c);
    free(c);
    port_log("NET-SELFTEST ok port=%u (socket/bind/listen/getsockname/connect/accept/send/recv)", port);
    return 1u;
}


