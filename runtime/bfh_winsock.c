/* bfh_winsock.c -- WS2_32 / NETAPI32 for the BFH front end (card t_1842e036).
 *
 * Why this file exists.  After the Crypt* / WinHttp round (t_31f52e70) the front
 * end left the "Initializing EABackend" retry loop and entered its network /
 * thread phase: it calls WSAStartup, starts two guest threads (entry
 * 0x008ac090 and 0x008ab85a) and then waits on events with
 * WSAWaitForMultipleEvents.  The runtime had only a STUB winsock (bfh_stubs.c:
 * `return 0` for every ws2_32/netapi32 name), so every one of those calls was
 * reported UNIMPLEMENTED and answered 0 -- which for WSAWaitForMultipleEvents
 * means "index 0 is signaled", so the waiter thread spun on the first event and
 * never parked, and the arguments of every call leaked onto the guest stack
 * (the nargs of WSAResetEvent/WSAWaitForMultipleEvents were 0 in the table).
 *
 * What this implements, and with what honesty:
 *   - WSAStartup/WSACleanup: the real WSADATA (400 bytes) and a refcount.
 *   - Events (WSACreateEvent/WSASetEvent/WSAResetEvent/WSACloseEvent/
 *     WSAWaitForMultipleEvents): these are Windows EVENT objects, so they use
 *     the SAME object table as KERNEL32 CreateEventA/SetEvent/WaitForMultiple-
 *     Objects (win32_ext.c).  A handle created by one is usable by the other --
 *     which is what Windows does and what a Magma-style net thread built on
 *     CreateEventA + WSAWaitForMultipleEvents needs.  No wait logic is
 *     duplicated: win32_obj_wait_multi() (win32_ext.c) is the one wait loop,
 *     the same one WaitForMultipleObjects uses; bfh_winsock only validates
 *     that every handle really is an event (WSA_INVALID_HANDLE otherwise).
 *   - Sockets: real BSD sockets, non-blocking and FD_CLOEXEC, so the guest gets
 *     the truth: connect() to a port nobody listens on fails with
 *     WSAECONNREFUSED, recv() with no data returns WSAEWOULDBLOCK (the guest's
 *     select/WSAWait loop is what waits).  Nothing blocks with the guest lock
 *     held, so a guest thread can never wedge the others.
 *     bind() is restricted to 127.0.0.1 / 0.0.0.0 and says so: a recompiled
 *     front end has no business opening a listener to the outside world, and a
 *     refusal that is logged is better than a silent one.
 *   - Netbios: NCBENUM / NCBRESET / NCBASTAT with this host's adapter address;
 *     every other command is NRC_ILLCMD (honest: no NetBIOS transport here).
 *
 * Every import's argument count must be exact in the fix[] table of
 * win32_init: no ws2_32 call site pops (they are all __stdcall), so a wrong
 * count shifts the caller's frame -- the bug class of the previous rounds.
 */
#include "cpu.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#ifndef __wasm__
#include <linux/if_packet.h>     /* struct sockaddr_ll: the adapter address */
#endif

/* the KERNEL32 event objects (win32_ext.c): one event implementation for both
 * DLLs, as on Windows. */
uint32_t win32_ev_new(int manual, int initial);
int      win32_ev_set(CPU *c, uint32_t h);
int      win32_ev_reset(uint32_t h);
int      win32_ev_close(uint32_t h);
int      win32_ev_is(uint32_t h);
uint32_t win32_obj_wait_multi(CPU *c, uint32_t cnt, uint32_t parr, int waitall, uint32_t ms);

/* win32.c: per-thread last error (TEB+0x34, the WSAGetLastError slot). */
void     win32_set_last_error(CPU *c, uint32_t e);
uint32_t win32_get_last_error(CPU *c);
/* NETPUMP (card t_399ca3dd): a drenagem tambem entra pelo caminho de poll do
 * WS2_32 (recv/recvfrom/select/WSARecv*) -- e' o que da' latencia de ms,
 * independente do laco do servidor.  Definido na secao NETPUMP do fim. */
static void np_maybe_pump(CPU *c);
/* win32_ext.c: release/retake the guest lock around a host-side wait inside an
 * HLE call.  These are the EXPORTED pair: guest_yield_begin/end are file-static
 * there, and calling one of those from here left an undefined symbol that the
 * link turned into a zero .plt slot -- the SIGSEGV at address 0 the first R30
 * gate showed (the crash was inside this very call). */
void guest_wait_begin(void);
void guest_wait_end(void);

/* ---- Winsock 2 error codes (the subset that can come out of this layer) ---- */
#define WSAEINTR            10004
#define WSAEBADF            10009
#define WSAEACCES           10013
#define WSAEFAULT           10014
#define WSAEINVAL           10022
#define WSAEMFILE           10024
#define WSAEWOULDBLOCK      10035
#define WSAEINPROGRESS      10036
#define WSAEALREADY         10037
#define WSAENOTSOCK         10038
#define WSAEDESTADDRREQ     10039
#define WSAEMSGSIZE         10040
#define WSAEPROTOTYPE       10041
#define WSAENOPROTOOPT      10042
#define WSAEPROTONOSUPPORT  10043
#define WSAEOPNOTSUPP       10045
#define WSAEAFNOSUPPORT     10047
#define WSAEADDRINUSE       10048
#define WSAEADDRNOTAVAIL    10049
#define WSAENETDOWN         10050
#define WSAENETUNREACH      10051
#define WSAENETRESET        10052
#define WSAECONNABORTED     10053
#define WSAECONNRESET       10054
#define WSAENOBUFS          10055
#define WSAEISCONN          10056
#define WSAENOTCONN         10057
#define WSAESHUTDOWN        10058
#define WSAETIMEDOUT        10060
#define WSAECONNREFUSED     10061
#define WSAEHOSTDOWN        10064
#define WSAEHOSTUNREACH     10065
#define WSAHOST_NOT_FOUND   11001
#define WSATRY_AGAIN        11002
#define WSANO_RECOVERY      11003
#define WSANO_DATA          11004
#define WSASYSNOTREADY      10091
#define WSAVERNOTSUPPORTED  10092
#define WSAEINVALIDPROCTABLE 10094
#define WSA_INVALID_HANDLE  6
#define WSA_WAIT_TIMEOUT    0x102u
#define WSA_WAIT_FAILED     0xFFFFFFFFu

static uint32_t A(CPU *c, int i){ return MR32(c->esp + 4u * (uint32_t)i); }
static void set_err(CPU *c, int e){ win32_set_last_error(c, (uint32_t)e); }
static int  gok(uint32_t p, uint32_t n){
    if (!p) return 0;
    if (!n) return mem_is_committed(p);
    if ((uint64_t)p + n > 0x100000000ull) return 0;
    for (uint64_t a = p & ~0x3FFFull; a < (uint64_t)p + n; a += 0x4000ull)
        if (!mem_is_committed((uint32_t)a)) return 0;
    return 1;
}
static void ws_net_log(const char *fmt, ...){
    char b[512]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    fprintf(stderr, "[net] %s\n", b);
}
/* (card t_52fcc0f8) NETTS=1 -- linha do tempo com relogio de parede de TODA
 * operacao de socket (send/recv/select/connect/FIONBIO/closesocket), para
 * correlacionar com o log do fesl_poc.  Desligado o custo e' um if. */
static int netts_on(void){
    static int m = -1;
    if (m < 0){ const char *e = getenv("NETTS"); m = (e && *e) ? atoi(e) : 0; }
    return m;
}
static void ws_ts(const char *fmt, ...){
    static int n; if (!netts_on() || n > 600) return; n++;
    struct timeval tv; gettimeofday(&tv, 0);
    struct tm tm; localtime_r(&tv.tv_sec, &tm);
    char b[512]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    fprintf(stderr, "[netts %02d:%02d:%02d.%03d] %s\n", tm.tm_hour, tm.tm_min,
            tm.tm_sec, (int)(tv.tv_usec / 1000), b);
}
/* Candidatos a return address na pilha do guest (0x401000..0xd1d9af = .text do
 * exe).  Serve para saber QUEM chamou recv/closesocket quando o call e' direto
 * (call rel32 no lift vira chamada C e dispatch_patch nao o ve). */
static void ws_ts_stack(CPU *c, const char *tag){
    static int n; if (!netts_on() || n > 200) return; n++;
    char b[320]; int o = 0; b[0] = 0;
    for (int i = 0; i < 48 && o < 260; i++){
        uint32_t a = c->esp + 4u * (uint32_t)i;
        if (!mem_is_committed(a)) break;
        uint32_t v = MR32(a);
        if (v >= 0x401000u && v < 0x00d1d9afu)
            o += snprintf(b + o, sizeof b - (size_t)o, " %08x", v);
    }
    fprintf(stderr, "[netts] %s stack:%s\n", tag, b);
}
static int errno_to_wsa(int e){
    switch (e){
    case 0: return 0;
    case EINTR: return WSAEINTR;
    case EBADF: return WSAENOTSOCK;
    case EACCES: case EPERM: return WSAEACCES;
    case EFAULT: return WSAEFAULT;
    case EINVAL: return WSAEINVAL;
    case EMFILE: case ENFILE: return WSAEMFILE;
    case EAGAIN: case EINPROGRESS: return WSAEWOULDBLOCK;
    case EALREADY: return WSAEALREADY;
    case ENOTSOCK: return WSAENOTSOCK;
    case EDESTADDRREQ: return WSAEDESTADDRREQ;
    case EMSGSIZE: return WSAEMSGSIZE;
    case EPROTOTYPE: return WSAEPROTOTYPE;
    case ENOPROTOOPT: return WSAENOPROTOOPT;
    case EPROTONOSUPPORT: return WSAEPROTONOSUPPORT;
    case EOPNOTSUPP: return WSAEOPNOTSUPP;
    case EAFNOSUPPORT: return WSAEAFNOSUPPORT;
    case EADDRINUSE: return WSAEADDRINUSE;
    case EADDRNOTAVAIL: return WSAEADDRNOTAVAIL;
    case ENETDOWN: return WSAENETDOWN;
    case ENETUNREACH: return WSAENETUNREACH;
    case ENETRESET: return WSAENETRESET;
    case ECONNABORTED: return WSAECONNABORTED;
    case ECONNRESET: case EPIPE: return WSAECONNRESET;
    case ENOBUFS: return WSAENOBUFS;
    case EISCONN: return WSAEISCONN;
    case ENOTCONN: return WSAENOTCONN;
    case ESHUTDOWN: return WSAESHUTDOWN;
    case ETIMEDOUT: return WSAETIMEDOUT;
    case ECONNREFUSED: return WSAECONNREFUSED;
    case EHOSTDOWN: return WSAEHOSTDOWN;
    case EHOSTUNREACH: return WSAEHOSTUNREACH;
    default: return WSAENETDOWN;
    }
}

/* ======================================================================= */
/* lifecycle                                                                */
/* ======================================================================= */
static int g_startups;
static void write_wsadata(uint32_t p, uint16_t ver){
    mem_commit(p, 400);
    memset(g_mem + p, 0, 400);
    MR16(p + 0) = ver;              /* wVersion */
    MR16(p + 2) = 0x0202;           /* wHighVersion */
    snprintf((char *)g_mem + p + 4, 257, "BFH recompiled Winsock 2.2");
    snprintf((char *)g_mem + p + 4 + 257, 129, "Running");
    MR16(p + 390) = 0; MR16(p + 392) = 0; MR32(p + 396) = 0;
}
static uint32_t ws_startup(CPU *c){
    uint32_t req = A(c, 0) & 0xFFFF, p = A(c, 1);
    uint8_t maj = (uint8_t)req, min = (uint8_t)(req >> 8);
    if (!maj){ set_err(c, WSAVERNOTSUPPORTED); return WSAVERNOTSUPPORTED; }
    if (!gok(p, 400)){ set_err(c, WSAEFAULT); return WSAEFAULT; }
    uint16_t ver = (maj > 2 || (maj == 2 && min >= 2)) ? 0x0202 : (uint16_t)req;
    write_wsadata(p, ver);
    g_startups++;
    { static int n; if (n++ < 4)
        ws_net_log("WSAStartup(%u.%u) -> %u.%u  (startup #%d)", maj, min,
                   ver & 0xFF, ver >> 8, g_startups); }
    set_err(c, 0);
    return 0;
}

/* ======================================================================= */
/* events -- these ARE the win32_ext.c EVENT objects                        */
/* ======================================================================= */
static uint32_t ws_create_event(CPU *c){
    uint32_t h = win32_ev_new(1, 0);          /* manual reset, not signaled */
    { static int n; if (n++ < 8) ws_net_log("WSACreateEvent() -> 0x%08x", h); }
    if (!h) set_err(c, WSAENOBUFS);
    return h;
}
static uint32_t ws_wait_events(CPU *c){
    uint32_t cnt = A(c, 0), parr = A(c, 1), waitall = A(c, 2), ms = A(c, 3);
    if (!cnt || cnt > 64){ set_err(c, WSAEINVAL); return WSA_WAIT_FAILED; }
    if (!gok(parr, 4u * cnt)){ set_err(c, WSAEFAULT); return WSA_WAIT_FAILED; }
    /* every handle must be one of our EVENT objects, as on Windows
     * (WSA_INVALID_HANDLE).  Measured before answering: the front end puts the
     * handles it built in its own list here, so a wrong answer from this
     * function is a spin, not a wait. */
    for (uint32_t i = 0; i < cnt; i++){
        uint32_t h = MR32(parr + 4u * i);
        if (!win32_ev_is(h)){
            static int n; if (n++ < 8)
                ws_net_log("WSAWaitForMultipleEvents: handle[%u]=0x%08x is not an event -> "
                           "WSA_WAIT_FAILED (WSA_INVALID_HANDLE)", i, h);
            set_err(c, WSA_INVALID_HANDLE);
            /* Throttle: the caller loops on a failed wait.  Windows would return
             * at once, so this is the honest answer with a bound on the spin. */
            { struct timespec ts = { 0, 20 * 1000 * 1000L };
              guest_wait_begin(); nanosleep(&ts, 0); guest_wait_end(); }
            return WSA_WAIT_FAILED;
        }
    }
    uint32_t r = win32_obj_wait_multi(c, cnt, parr, (int)waitall, ms);
    /* WSA_WAIT_EVENT_0 + index === index, and WSA_WAIT_TIMEOUT is WAIT_TIMEOUT */
    if (r == 0x102u || r == 0xFFFFFFFFu){ static int n; if (n++ < 6)
        ws_net_log("WSAWaitForMultipleEvents(%u, all=%u, %s) -> WSA_WAIT_TIMEOUT",
                   cnt, waitall, ms == 0xFFFFFFFFu ? "INFINITE" : "finite"); }
    return r;
}

/* ======================================================================= */
/* the SOCKET table (real BSD sockets, non-blocking)                        */
/* ======================================================================= */
#define NSOCK 128
#define SOCK_HBASE 0x5A0C0000u
typedef struct { int used; int fd; int type; } WsS;
static WsS g_s[NSOCK];
/* contadores observaveis do lado do HLE (card t_33933a91): o log so' mostra as
 * 8 primeiras chamadas, mas o knob NETCONN precisa do NUMERO exato. */
unsigned g_ws_socket_n, g_ws_bind_n, g_ws_sendto_n, g_ws_recvfrom_n;
/* (card t_f1923052) send()/recv() num socket JA' CONECTADO (o cliente B[2] usa
 * connect()+send(), nao sendto(): sem estes dois contadores a rodada parecia
 * "nada saiu" mesmo com sendto=0. */
unsigned g_ws_send_n, g_ws_recv_n;
static uint32_t sock_handle(int i){ return SOCK_HBASE + 4u * (uint32_t)i; }
static int sock_index(uint32_t h){
    if (h < SOCK_HBASE || ((h - SOCK_HBASE) & 3u)) return -1;
    uint32_t i = (h - SOCK_HBASE) >> 2;
    if (i >= NSOCK || !g_s[i].used) return -1;
    return (int)i;
}
static void sock_setup(int fd){
    int fl = fcntl(fd, F_GETFL); if (fl >= 0) fcntl(fd, F_SETFL, fl | O_NONBLOCK);
    fcntl(fd, F_SETFD, FD_CLOEXEC);
}
static int sock_free(void){
    for (int i = 1; i < NSOCK; i++) if (!g_s[i].used) return i;
    return -1;
}
/* guest sockaddr_in (Windows layout: family as a short, port and address in
 * network order) -> host.  Returns 0 on success, a WSA error otherwise. */
static int ga_to_host(uint32_t p, struct sockaddr_in *out, int *have){
    *have = 0;
    if (!p) return 0;                                    /* NULL is allowed */
    if (!gok(p, 16)) return WSAEFAULT;
    uint16_t fam = MR16(p);
    if (fam != 2 /* AF_INET */) return WSAEAFNOSUPPORT;
    memset(out, 0, sizeof *out);
    out->sin_family = AF_INET;
    out->sin_port = MR16(p + 2);                         /* already network order */
    out->sin_addr.s_addr = MR32(p + 4);
    *have = 1;
    return 0;
}
static void host_to_ga(uint32_t p, const struct sockaddr_in *in){
    if (!p || !gok(p, 16)) return;
    memset(g_mem + p, 0, 16);
    MR16(p) = 2;                                         /* AF_INET */
    MR16(p + 2) = in->sin_port;
    MR32(p + 4) = in->sin_addr.s_addr;
}
static int is_loop_or_any(uint32_t a){
    uint8_t *q = (uint8_t *)&a;
    return q[0] == 127 || a == 0;
}

static uint32_t ws_socket(CPU *c){
    int af = (int)A(c, 0), type = (int)A(c, 1), proto = (int)A(c, 2);
    int i = sock_free();
    if (i < 0){ set_err(c, WSAEMFILE); return 0xFFFFFFFFu; }
    if (af != 2 && af != 0){ set_err(c, WSAEAFNOSUPPORT); return 0xFFFFFFFFu; }
    int ht = (type == 1) ? SOCK_STREAM : (type == 2) ? SOCK_DGRAM : -1;
    if (ht < 0){ set_err(c, WSAEPROTOTYPE); return 0xFFFFFFFFu; }
    g_ws_socket_n++;
    int fd = socket(AF_INET, ht, proto == 6 ? IPPROTO_TCP : proto == 17 ? IPPROTO_UDP : 0);
    if (fd < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    sock_setup(fd);
    g_s[i].used = 1; g_s[i].fd = fd; g_s[i].type = ht;
    { static int n; if (n++ < 8) ws_net_log("socket(af=%d, type=%d, proto=%d) -> 0x%08x (fd %d)"
                                            " [ret=0x%08x]",
                                            af, type, proto, sock_handle(i), fd, MR32(c->esp - 4u)); }
    return sock_handle(i);
}
static uint32_t ws_closesocket(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    ws_ts("closesocket h=0x%08x fd=%d ret=0x%08x", A(c,0), g_s[i].fd, MR32(c->esp - 4u));
    ws_ts_stack(c, "closesocket");
    close(g_s[i].fd);
    g_s[i].used = 0; g_s[i].fd = -1;
    set_err(c, 0);
    return 0;
}
static uint32_t ws_bind(CPU *c){
    int i = sock_index(A(c, 0));
    { static int n; if (n++ < 6) ws_net_log("bind(h=0x%08x, addr=0x%08x, len=%u)", A(c,0), A(c,1), A(c,2)); }
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    struct sockaddr_in sa; int have = 0;
    int e = ga_to_host(A(c, 1), &sa, &have);
    if (e){ set_err(c, e); return 0xFFFFFFFFu; }
    if (!have || !is_loop_or_any(sa.sin_addr.s_addr)){
        ws_net_log("bind() to a non-loopback address refused: a recompiled front end "
                   "opens no listener to the outside world (WSAEADDRNOTAVAIL)");
        set_err(c, WSAEADDRNOTAVAIL); return 0xFFFFFFFFu;
    }
    { char b[24]; struct in_addr a4 = sa.sin_addr;
      snprintf(b, sizeof b, "%s:%u", inet_ntoa(a4), ntohs(sa.sin_port));
      g_ws_bind_n++;
      if (bind(g_s[i].fd, (struct sockaddr *)&sa, sizeof sa) < 0){
          int we = errno_to_wsa(errno);
          set_err(c, we);
          { static int n; if (n++ < 8) ws_net_log("bind(%s) -> WSA %d (%s)", b, we, strerror(errno)); }
          return 0xFFFFFFFFu; }
      { static int n; if (n++ < 8) ws_net_log("bind(%s) -> bound", b); } }
    set_err(c, 0); return 0;
}
static uint32_t ws_connect(CPU *c){
    int i = sock_index(A(c, 0));
    { static int n; if (n++ < 8) ws_net_log("connect(h=0x%08x, addr=0x%08x, len=%u) sock=%s"
                                            " [ret=0x%08x]",
                                            A(c,0), A(c,1), A(c,2), i < 0 ? "BOGUS" : "ok",
                                            MR32(c->esp - 4u)); }
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    struct sockaddr_in sa; int have = 0;
    int e = ga_to_host(A(c, 1), &sa, &have);
    if (e){ set_err(c, e); return 0xFFFFFFFFu; }
    if (!have){ set_err(c, WSAEFAULT); return 0xFFFFFFFFu; }
    { char b[24]; struct in_addr a4 = sa.sin_addr;
      snprintf(b, sizeof b, "%s:%u", inet_ntoa(a4), ntohs(sa.sin_port));
      if (connect(g_s[i].fd, (struct sockaddr *)&sa, sizeof sa) < 0){
          if (errno == EINPROGRESS){          /* non-blocking: the guest polls SO_ERROR */
              ws_ts("connect(%s) fd=%d -> EINPROGRESS/WSAEWOULDBLOCK", b, g_s[i].fd);
              set_err(c, WSAEWOULDBLOCK); return 0xFFFFFFFFu; }
          { int we = errno_to_wsa(errno); set_err(c, we);
            ws_ts("connect(%s) fd=%d -> WSA %d (%s)", b, g_s[i].fd, we, strerror(errno));
            { static int n; if (n++ < 8) ws_net_log("connect(%s) -> WSA %d", b, we); }
            return 0xFFFFFFFFu; } }
      ws_ts("connect(%s) fd=%d -> connected", b, g_s[i].fd);
      { static int n; if (n++ < 8) ws_net_log("connect(%s) -> connected [ret=0x%08x]", b,
                                              MR32(c->esp - 4u)); } }
    set_err(c, 0); return 0;
}
static uint32_t ws_send_recv(CPU *c, int is_send){
    int i = sock_index(A(c, 0));
    if (is_send) g_ws_send_n++; else g_ws_recv_n++;
    uint32_t buf = A(c, 1), len = A(c, 2), r;
    if (i < 0){
        set_err(c, WSAENOTSOCK);
        { static int n; if (n++ < 12) ws_net_log("%s(h=0x%08x) -> INVALID SOCKET (WSAENOTSOCK)", is_send?"send":"recv", A(c,0)); }
        return 0xFFFFFFFFu;
    }
    if (len && !gok(buf, len)){
        set_err(c, WSAEFAULT);
        { static int n; if (n++ < 12) ws_net_log("%s(h=0x%08x buf=0x%08x len=%u) -> WSAEFAULT", is_send?"send":"recv", A(c,0), buf, len); }
        return 0xFFFFFFFFu;
    }
    /* Measured (R30k): the Magma client reaches its backend through this
     * socket -- connect(127.0.0.1:18270) returns EINPROGRESS (the guest is
     * told WSAEWOULDBLOCK, as Windows answers a non-blocking connect), the
     * guest's select() then reports it writable and the peer answers the FESL
     * session. */
    ssize_t n = is_send ? send(g_s[i].fd, g_mem + buf, len, 0)
                        : recv(g_s[i].fd, g_mem + buf, len, 0);
    if (n < 0){
        int we = errno_to_wsa(errno);
        set_err(c, we); r = 0xFFFFFFFFu;
        ws_ts("%s h=0x%08x fd=%d len=%u -> ERR WSA %d (%s) ret=0x%08x",
              is_send?"send":"recv", A(c,0), g_s[i].fd, len, we, strerror(errno), MR32(c->esp - 4u));
        ws_ts_stack(c, is_send?"send-err":"recv-err");
        { static int k; if (k++ < 12)
            ws_net_log("%s(h=0x%08x buf=0x%08x len=%u) -> SOCKET_ERROR, WSA %d (%s)",
                       is_send?"send":"recv", A(c,0), buf, len, we, strerror(errno)); } }
    else {
        set_err(c, 0); r = (uint32_t)n;
        ws_ts("%s h=0x%08x fd=%d len=%u -> %u bytes ret=0x%08x",
              is_send?"send":"recv", A(c,0), g_s[i].fd, len, r, MR32(c->esp - 4u));
        { static int k; if (k++ < 12)
            ws_net_log("%s(h=0x%08x buf=0x%08x len=%u) -> %u bytes [ret=0x%08x]",
                       is_send?"send":"recv", A(c,0), buf, len, r, MR32(c->esp - 4u)); } }
    return r;
}
static uint32_t ws_listen(CPU *c){
    int i = sock_index(A(c, 0));
    { static int n; if (n++ < 6) ws_net_log("listen(h=0x%08x, backlog=%d) sock=%s", A(c,0), (int)A(c,1), i < 0 ? "BOGUS" : "ok"); }
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    if (listen(g_s[i].fd, (int)A(c, 1)) < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    set_err(c, 0); return 0;
}
static uint32_t ws_accept(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    struct sockaddr_in sa; socklen_t sl = sizeof sa;
    int fd = accept(g_s[i].fd, (struct sockaddr *)&sa, &sl);
    if (fd < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    int j = sock_free();
    if (j < 0){ close(fd); set_err(c, WSAEMFILE); return 0xFFFFFFFFu; }
    sock_setup(fd);
    g_s[j].used = 1; g_s[j].fd = fd; g_s[j].type = g_s[i].type;
    host_to_ga(A(c, 1), &sa);
    { uint32_t pl = A(c, 2); if (pl && gok(pl, 4)) MR32(pl) = 16; }
    set_err(c, 0); return sock_handle(j);
}
static uint32_t ws_shutdown(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    int how = (int)A(c, 1);
    int hh = how == 0 ? SHUT_RD : how == 1 ? SHUT_WR : SHUT_RDWR;
    if (shutdown(g_s[i].fd, hh) < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    set_err(c, 0); return 0;
}
static uint32_t ws_getsockopt_(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    int level = (int)A(c, 1), opt = (int)A(c, 2);
    uint32_t val = A(c, 3), plen = A(c, 4);
    int v = 0; socklen_t l = sizeof v;
    if (level == SOL_SOCKET && opt == SO_ERROR){
        if (getsockopt(g_s[i].fd, SOL_SOCKET, SO_ERROR, &v, &l) < 0){
            set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
        ws_ts("getsockopt(SO_ERROR) fd=%d -> %d", g_s[i].fd, v);
    } else if (level == SOL_SOCKET && opt == SO_TYPE){
        v = g_s[i].type;
    } else if (level == IPPROTO_TCP && opt == TCP_NODELAY){
        if (getsockopt(g_s[i].fd, IPPROTO_TCP, TCP_NODELAY, &v, &l) < 0) v = 0;
    } else v = 0;
    if (val && gok(val, 4)) MR32(val) = (uint32_t)v;
    if (plen && gok(plen, 4)) MR32(plen) = 4;
    set_err(c, 0); return 0;
}
static uint32_t ws_setsockopt_(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    int level = (int)A(c, 1), opt = (int)A(c, 2);
    uint32_t val = A(c, 3);
    int v = (val && gok(val, 4)) ? (int)MR32(val) : 0;
    if (level == SOL_SOCKET && opt == SO_REUSEADDR) setsockopt(g_s[i].fd, SOL_SOCKET, SO_REUSEADDR, &v, sizeof v);
    else if (level == IPPROTO_TCP && opt == TCP_NODELAY) setsockopt(g_s[i].fd, IPPROTO_TCP, TCP_NODELAY, &v, sizeof v);
    /* every other option is accepted and not modelled: Windows accepts them too */
    set_err(c, 0); return 0;
}
static uint32_t ws_ioctlsocket_(CPU *c){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    uint32_t cmd = A(c, 1), arg = A(c, 2);
    if (cmd == 0x8004667Eu /* FIONBIO */){
        int on = (arg && gok(arg, 4)) ? (int)MR32(arg) : 0;
        int fl = fcntl(g_s[i].fd, F_GETFL);
        if (fl >= 0) fcntl(g_s[i].fd, F_SETFL, on ? (fl | O_NONBLOCK) : (fl & ~O_NONBLOCK));
        ws_ts("ioctlsocket(FIONBIO=%d) fd=%d h=0x%08x", on, g_s[i].fd, A(c,0));
        set_err(c, 0); return 0;
    }
    if (cmd == 0x4004667Fu /* FIONREAD */){
        int avail = 0;
#ifdef FIONREAD
        if (ioctl(g_s[i].fd, FIONREAD, &avail) < 0) avail = 0;
#endif
        if (arg && gok(arg, 4)) MR32(arg) = (uint32_t)avail;
        set_err(c, 0); return 0;
    }
    set_err(c, WSAEINVAL); return 0xFFFFFFFFu;
}
/* card t_78954595: WSAIoctl.  O call site que cai no stub (exe 0x8ad1a3,
 * 9 argumentos stdcall) pede SIO_ROUTING_INTERFACE_QUERY (0xC8000014): "qual
 * endereco LOCAL o kernel usaria para falar com este peer".  A resposta real
 * vem de um UDP socket conectado (connect() em UDP so' escolhe a rota, nao
 * envia pacote) + getsockname().  Devolver 0 sem escrever nada (o stub) fazia
 * o chamador tratar o buffer zerado como 0.0.0.0. */
static uint32_t ws_wsaioctl_(CPU *c){
    int i = sock_index(A(c, 0));
    uint32_t code = A(c, 1), in = A(c, 2), inl = A(c, 3);
    uint32_t out = A(c, 4), outl = A(c, 5), pret = A(c, 6);
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    if (code == 0xC8000014u){                       /* SIO_ROUTING_INTERFACE_QUERY */
        struct sockaddr_in peer; int have = 0;
        int e = ga_to_host(in, &peer, &have);
        if (e){ set_err(c, e); return 0xFFFFFFFFu; }
        if (!out || outl < 16u || !gok(out, 16)){
            if (pret && gok(pret, 4)) MR32(pret) = 16;
            set_err(c, WSAEFAULT); return 0xFFFFFFFFu; }
        { struct sockaddr_in loc; socklen_t ll = sizeof loc;
          uint32_t ip = 0x0100007Fu;                /* 127.0.0.1: fallback honesto */
          int fd = socket(AF_INET, SOCK_DGRAM, 0);
          if (fd >= 0){
              if (have && connect(fd, (struct sockaddr *)&peer, sizeof peer) == 0
                  && getsockname(fd, (struct sockaddr *)&loc, &ll) == 0)
                  ip = loc.sin_addr.s_addr;
              close(fd); }
          MR32(out)      = 2u;                      /* AF_INET */
          MR32(out + 4u) = ip;
          MR32(out + 8u) = 0u;
          MR32(out + 12u) = 0u; }
        if (pret && gok(pret, 4)) MR32(pret) = 16;
        set_err(c, 0); return 0;
    }
    if (code == 0x8004667Eu){                       /* FIONBIO */
        int on = (in && gok(in, 4)) ? (int)MR32(in) : 0;
        int fl = fcntl(g_s[i].fd, F_GETFL);
        if (fl >= 0) fcntl(g_s[i].fd, F_SETFL, on ? (fl | O_NONBLOCK) : (fl & ~O_NONBLOCK));
        if (pret && gok(pret, 4)) MR32(pret) = 0;
        set_err(c, 0); return 0;
    }
    if (code == 0x4004667Fu){                       /* FIONREAD */
        if (!out || !gok(out, 4)){ set_err(c, WSAEFAULT); return 0xFFFFFFFFu; }
        { int avail = 0;
#ifdef FIONREAD
          if (ioctl(g_s[i].fd, FIONREAD, &avail) < 0) avail = 0;
#endif
          MR32(out) = (uint32_t)avail; }
        if (pret && gok(pret, 4)) MR32(pret) = 4;
        set_err(c, 0); return 0;
    }
    if (code == 0x9800000Cu){                       /* SIO_UDP_CONNRESET */
        if (pret && gok(pret, 4)) MR32(pret) = 0;
        set_err(c, 0); return 0; }
    { static uint32_t seen[8]; static int ns; int k;
      for (k = 0; k < ns && seen[k] != code; k++) {}
      if (k == ns && ns < 8){
          seen[ns++] = code;
          ws_net_log("WSAIoctl(0x%08x) nao suportado -> WSAEOPNOTSUPP", code); } }
    set_err(c, WSAEOPNOTSUPP); return 0xFFFFFFFFu;
}
static uint32_t ws_getname_(CPU *c, int peer){
    int i = sock_index(A(c, 0));
    if (i < 0){ set_err(c, WSAENOTSOCK); return 0xFFFFFFFFu; }
    struct sockaddr_in sa; socklen_t sl = sizeof sa;
    int r = peer ? getpeername(g_s[i].fd, (struct sockaddr *)&sa, &sl)
                 : getsockname(g_s[i].fd, (struct sockaddr *)&sa, &sl);
    if (r < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    host_to_ga(A(c, 1), &sa);
    { uint32_t pl = A(c, 2); if (pl && gok(pl, 4)) MR32(pl) = 16; }
    set_err(c, 0); return 0;
}
static uint32_t ws_select_(CPU *c){
    /* select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
     *        const struct timeval *timeout).  A(c,0) is nfds -- NOT a set. */
    uint32_t pset[3] = { A(c, 1), A(c, 2), A(c, 3) }, pt = A(c, 4);
    struct pollfd pf[192]; uint32_t fam_of[192]; uint32_t hnd[192]; int n = 0;
    for (int f = 0; f < 3; f++){
        uint32_t set = pset[f];
        if (!set || !gok(set, 4)) continue;
        uint32_t cnt = MR32(set);
        if (cnt > 64) cnt = 64;
        if (!gok(set, 4u * (cnt + 1u))) continue;
        for (uint32_t k = 0; k < cnt && n < 192; k++){
            uint32_t h = MR32(set + 4u * (k + 1u));
            int i = sock_index(h);
            if (i < 0) continue;
            pf[n].fd = g_s[i].fd;
            pf[n].events = f == 0 ? POLLIN : f == 1 ? POLLOUT : POLLPRI;
            pf[n].revents = 0;
            fam_of[n] = (uint32_t)f; hnd[n] = h; n++;
        }
    }
    int64_t ms = -1;
    if (pt && gok(pt, 8)){
        int64_t s = (int64_t)MR32(pt), us = (int64_t)MR32(pt + 4);
        ms = s * 1000 + us / 1000;
        if (ms < 0) ms = 0;
        /* A wait a thread can be shut down in: the guest asks for 0 here, and a
         * wild timeval (a pointer read as one) must not park a thread for an
         * hour. */
        if (ms > 60000) ms = 60000;
    }
    { static int k; if (k++ < 12)
        ws_net_log("select(rd=0x%08x[%u] wr=0x%08x[%u] ex=0x%08x[%u] tmo=%lld ms) -> %d fds",
                   pset[0], pset[0] && gok(pset[0],4) ? MR32(pset[0]) : 0u,
                   pset[1], pset[1] && gok(pset[1],4) ? MR32(pset[1]) : 0u,
                   pset[2], pset[2] && gok(pset[2],4) ? MR32(pset[2]) : 0u,
                   (long long)ms, n); }
    int r = 0;
    if (n){
        guest_wait_begin();
        r = poll(pf, (nfds_t)n, (int)ms);
        guest_wait_end();
        if (r < 0){ set_err(c, errno_to_wsa(errno)); return 0xFFFFFFFFu; }
    }
    { char bb[256]; int o = 0; bb[0] = 0;
      for (int i = 0; i < n && o < 200; i++)
          o += snprintf(bb + o, sizeof bb - o, " fd%d=%s%s", pf[i].fd,
                        pf[i].revents & POLLIN ? "IN" : "",
                        pf[i].revents & POLLOUT ? "OUT" : "");
      ws_ts("select n=%d tmo=%lld -> %d [%s ]", n, (long long)ms, r, bb); }
    /* The guest fd_sets are compacted in place to the sockets that are ready:
     * entry j is written at or before its old position, so no entry is lost. */
    uint32_t wr[3] = { 1, 1, 1 };
    for (int i = 0; i < n; i++){
        uint32_t f = fam_of[i];
        uint32_t set = pset[f];
        short want = f == 0 ? POLLIN : f == 1 ? POLLOUT : POLLPRI;
        if (!set) continue;
        if (pf[i].revents & (want | POLLERR | POLLHUP)){
            MR32(set + 4u * wr[f]) = hnd[i];
            wr[f]++;
        }
    }
    for (int f = 0; f < 3; f++) if (pset[f] && gok(pset[f], 4)) MR32(pset[f]) = wr[f] - 1u;
    { static int k; if (k++ < 12)
        ws_net_log("select -> %d ready (now %u/%u/%u)", r, wr[0]-1u, wr[1]-1u, wr[2]-1u); }
    set_err(c, 0);
    return (uint32_t)r;
}

/* ======================================================================= */
/* name resolution / byte order                                             */
/* ======================================================================= */
static uint32_t ws_gethostbyname(CPU *c){
    uint32_t nm = A(c, 0);
    static uint32_t ho; static uint32_t addrslot;
    if (!nm || !mem_is_committed(nm)){ set_err(c, WSAHOST_NOT_FOUND); return 0; }
    const char *name = (const char *)(g_mem + nm);
    struct addrinfo hints, *res = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(name, 0, &hints, &res) != 0 || !res){
        static int n; if (n++ < 8) ws_net_log("gethostbyname(\"%s\") -> not found", name);
        set_err(c, WSAHOST_NOT_FOUND); return 0; }
    if (!ho){ ho = 0x0F033000u; mem_commit(ho, 64); addrslot = 0x0F033100u; mem_commit(addrslot, 16); }
    struct sockaddr_in *sa = (struct sockaddr_in *)res->ai_addr;
    MR32(addrslot) = sa->sin_addr.s_addr;
    /* hostent: h_name, h_aliases, h_addrtype, h_length, h_addr_list */
    MR32(ho + 0)  = nm;
    MR32(ho + 4)  = 0;                       /* h_aliases: none */
    MR16(ho + 8)  = 2;                       /* AF_INET */
    MR16(ho + 10) = 4;
    MR32(ho + 12) = addrslot;
    freeaddrinfo(res);
    set_err(c, 0);
    return ho;
}
static uint32_t ws_gethostname_(CPU *c){
    uint32_t p = A(c, 0), len = A(c, 1);
    char h[256] = "bfh"; gethostname(h, sizeof h); h[sizeof h - 1] = 0;
    size_t n = strlen(h);
    if (!p || !len || !gok(p, (uint32_t)len)){ set_err(c, WSAEFAULT); return WSAEFAULT; }
    if (n >= len) n = len - 1;
    memcpy(g_mem + p, h, n); MR8(p + n) = 0;
    set_err(c, 0); return 0;
}
static uint32_t ws_inet_addr_(CPU *c){
    uint32_t p = A(c, 0);
    if (!p || !mem_is_committed(p)) return 0xFFFFFFFFu;      /* INADDR_NONE */
    struct in_addr a;
    if (inet_aton((const char *)(g_mem + p), &a) == 0) return 0xFFFFFFFFu;
    return a.s_addr;
}
static uint32_t ws_inet_ntoa_(CPU *c){
    static uint32_t buf; if (!buf){ buf = 0x0F033200u; mem_commit(buf, 32); }
    struct in_addr a; a.s_addr = A(c, 0);
    snprintf((char *)(g_mem + buf), 32, "%s", inet_ntoa(a));
    return buf;
}

/* ======================================================================= */
/* netapi32!Netbios -- the adapter identity, no NetBIOS transport           */
/* ======================================================================= */
#define NRC_GOODRET 0x00
#define NRC_BUFLEN  0x01
#define NRC_ILLCMD  0x03
#define NRC_INCOMP  0x06
#define NRC_BRIDGE  0x23
static void adapter_mac(uint8_t m[6]){
    static int done; static uint8_t got[6];
    if (done){ memcpy(m, got, 6); return; }
    memset(m, 0, 6);
#ifndef __wasm__
    { struct ifaddrs *ifa = 0;
      if (getifaddrs(&ifa) == 0){
          for (struct ifaddrs *i = ifa; i; i = i->ifa_next){
              if (!i->ifa_addr || i->ifa_addr->sa_family != AF_PACKET) continue;
              if (!strcmp(i->ifa_name, "lo")) continue;
              struct sockaddr_ll *ll = (struct sockaddr_ll *)i->ifa_addr;
              if (ll->sll_halen != 6) continue;
              memcpy(m, ll->sll_addr, 6);
              break; }
          freeifaddrs(ifa); } }
#endif
    if (!m[0] && !m[1] && !m[2] && !m[3] && !m[4] && !m[5]){     /* no adapter: a
        locally administered address, as a host without a NIC reports */
        m[0] = 0x02; m[1] = 0x00; m[2] = 0x00; m[3] = 0x00; m[4] = 0x00; m[5] = 0x01;
    }
    memcpy(got, m, 6); done = 1;
}
static uint32_t ws_netbios(CPU *c){
    uint32_t ncb = A(c, 0);
    if (!gok(ncb, 64)) return NRC_BUFLEN;
    uint8_t cmd = MR8(ncb) & 0x7F, lana = MR8(ncb + 0x30);
    uint32_t buf = MR32(ncb + 4); uint16_t blen = MR16(ncb + 8);
    uint8_t rc = NRC_GOODRET;
    switch (cmd){
    case 0x32:                                            /* NCBRESET */
        rc = lana == 0 ? NRC_GOODRET : NRC_BRIDGE; break;
    case 0x33: {                                          /* NCBASTAT */
        if (lana != 0){ rc = NRC_BRIDGE; break; }
        if (MR8(ncb + 0xA) != '*'){ rc = 0x05; break; }   /* remote: NRC_CMDTMO */
        uint8_t as[60]; memset(as, 0, sizeof as);
        adapter_mac(as);
        as[6] = 3; as[8] = 0xFE;                          /* rev_major 3, ethernet */
        uint16_t w[] = { 255, 255, 255, 0, 1464, 0, 64, 64, 1700, 0 };
        for (int i = 0; i < 10; i++){ as[40 + 2 * i] = (uint8_t)w[i]; as[41 + 2 * i] = (uint8_t)(w[i] >> 8); }
        uint32_t n = blen < 60 ? blen : 60;
        if (n && (!gok(buf, n) || !gok(buf, 2))){ rc = NRC_BUFLEN; break; }
        if (n) memcpy(g_mem + buf, as, n);
        MR16(ncb + 8) = (uint16_t)n;
        rc = n < 60 ? NRC_INCOMP : NRC_GOODRET;
        break; }
    case 0x37:                                            /* NCBENUM */
        if (blen < 2 || !gok(buf, 2)){ rc = NRC_BUFLEN; break; }
        MR8(buf) = 1; MR8(buf + 1) = 0; MR16(ncb + 8) = 2; break;
    default:
        { static int said; if (said++ < 8) ws_net_log("Netbios command 0x%02x -> NRC_ILLCMD", cmd); }
        rc = NRC_ILLCMD; break;
    }
    MR8(ncb + 1) = rc; MR8(ncb + 0x31) = rc;
    return rc;
}

/* ======================================================================= */
/* dispatch (win32.c win32_call)                                            */
/* ======================================================================= */
int winsock_call(CPU *c, const char *dll, const char *n, uint32_t *out){
    int ws = !strncasecmp(dll, "ws2_32", 6) || !strncasecmp(dll, "wsock32", 7);
    int nb = !strncasecmp(dll, "netapi32", 8);
    if (!ws && !nb) return 0;
    /* NETPUMP: o front end passa a vida em recvfrom/select nos proprios sockets;
     * cada uma dessas chamadas e' um ponto de drenagem do listener (rate
     * limited dentro de np_maybe_pump).  Sem o knob: np_mode() sai na hora. */
    if (ws && n[0] != 'h' && n[0] != 'n' && n[0] != 'i'){
        if (!strcmp(n, "recvfrom") || !strcmp(n, "recv") || !strcmp(n, "select") ||
            !strcmp(n, "WSARecv") || !strcmp(n, "WSARecvFrom"))
            np_maybe_pump(c);
    }
    if (nb){
        if (strcmp(n, "Netbios")) return 0;
        *out = ws_netbios(c); return 1;
    }
    uint32_t r;
    switch (n[0]){
    case 'W':
        if (!strcmp(n, "WSAGetLastError")) r = win32_get_last_error(c);
        else if (!strcmp(n, "WSASetLastError")){ set_err(c, (int)A(c, 0)); r = 0; }
        else if (!strcmp(n, "WSAStartup")) r = ws_startup(c);
        else if (!strcmp(n, "WSACleanup")){
            if (g_startups > 0) g_startups--;
            set_err(c, 0); r = 0; }
        else if (!strcmp(n, "WSACreateEvent")) r = ws_create_event(c);
        else if (!strcmp(n, "WSASetEvent")) r = win32_ev_set(c, A(c, 0)) ? 1u : 0u;
        else if (!strcmp(n, "WSAResetEvent")) r = win32_ev_reset(A(c, 0)) ? 1u : 0u;
        else if (!strcmp(n, "WSACloseEvent")) r = win32_ev_close(A(c, 0)) ? 1u : 0u;
        else if (!strcmp(n, "WSAWaitForMultipleEvents")) r = ws_wait_events(c);
        else if (!strcmp(n, "WSAGetOverlappedResult")){
            /* no overlapped I/O is ever started: WSA_IO_INCOMPLETE */
            ws_ts("WSAGetOverlappedResult h=0x%08x wait=%u -> WSA_IO_INCOMPLETE ret=0x%08x",
                  A(c, 0), A(c, 2), MR32(c->esp - 4u));
            ws_ts_stack(c, "WSAGetOverlappedResult");
            set_err(c, 996 /* WSA_IO_INCOMPLETE */); r = 0; }
        else if (!strcmp(n, "WSAIoctl")) r = ws_wsaioctl_(c);
        else if (!strcmp(n, "WSARecv")){
            /* (s, WSABUF*, count, &received, &flags, ov, completion) : done
             * synchronously on the first buffer */
            int i = sock_index(A(c, 0));
            if (i < 0){ set_err(c, WSAENOTSOCK); r = 0xFFFFFFFFu; }
            else {
                uint32_t bufs = A(c, 1), prev_ = A(c, 3), pflags = A(c, 4);
                uint32_t pbuf = (bufs && gok(bufs, 8)) ? MR32(bufs) : 0;
                uint32_t plen = (bufs && gok(bufs, 8)) ? MR32(bufs + 4) : 0;
                ssize_t got = (pbuf && plen && gok(pbuf, plen))
                              ? recv(g_s[i].fd, g_mem + pbuf, plen, 0) : 0;
                if (got < 0){ set_err(c, errno_to_wsa(errno)); r = 0xFFFFFFFFu; }
                else { if (prev_ && gok(prev_, 4)) MR32(prev_) = (uint32_t)got;
                       if (pflags && gok(pflags, 4)) MR32(pflags) = 0;
                       set_err(c, 0); r = 0; }
                ws_ts("WSARecv fd=%d len=%u ov=0x%08x -> %d err=%d ret=0x%08x",
                      g_s[i].fd, plen, A(c, 5), (int)got,
                      (int)((mem_is_committed(0x11fc3a4u)) ? MR32(0x11fc3a4u) : 0u),
                      MR32(c->esp - 4u));
                ws_ts_stack(c, "WSARecv"); } }
        else if (!strcmp(n, "WSARecvFrom")){
            int i = sock_index(A(c, 0));
            if (i < 0){ set_err(c, WSAENOTSOCK); r = 0xFFFFFFFFu; }
            else {
                uint32_t bufs = A(c, 1), prev_ = A(c, 3), pflags = A(c, 4);
                uint32_t from = A(c, 5), pfromlen = A(c, 6);
                uint32_t pbuf = (bufs && gok(bufs, 8)) ? MR32(bufs) : 0;
                uint32_t plen = (bufs && gok(bufs, 8)) ? MR32(bufs + 4) : 0;
                struct sockaddr_in sa; socklen_t sl = sizeof sa;
                ssize_t got = (pbuf && plen && gok(pbuf, plen))
                              ? recvfrom(g_s[i].fd, g_mem + pbuf, plen, 0,
                                         (struct sockaddr *)&sa, &sl) : 0;
                if (got < 0){ set_err(c, errno_to_wsa(errno)); r = 0xFFFFFFFFu; }
                else { if (prev_ && gok(prev_, 4)) MR32(prev_) = (uint32_t)got;
                       if (pflags && gok(pflags, 4)) MR32(pflags) = 0;
                       host_to_ga(from, &sa);
                       if (pfromlen && gok(pfromlen, 4)) MR32(pfromlen) = 16;
                       set_err(c, 0); r = 0; } } }
        else return 0;
        break;
    case 'h': case 'n':
        if (!strcmp(n, "htons") || !strcmp(n, "ntohs")){ uint32_t v = A(c, 0) & 0xFFFF; r = (v >> 8 | v << 8) & 0xFFFF; }
        else if (!strcmp(n, "htonl") || !strcmp(n, "ntohl")) r = __builtin_bswap32(A(c, 0));
        else return 0;
        break;
    case 's':
        if (!strcmp(n, "socket")) r = ws_socket(c);
        else if (!strcmp(n, "send")) r = ws_send_recv(c, 1);
        else if (!strcmp(n, "sendto")){
            int i = sock_index(A(c, 0));
            uint32_t buf = A(c, 1), len = A(c, 2), to = A(c, 4);
            if (i < 0){ set_err(c, WSAENOTSOCK); r = 0xFFFFFFFFu; }
            else if (len && !gok(buf, len)){ set_err(c, WSAEFAULT); r = 0xFFFFFFFFu; }
            else {
                struct sockaddr_in sa; int have = 0;
                int e = ga_to_host(to, &sa, &have);
                if (e){ set_err(c, e); r = 0xFFFFFFFFu; }
                else {
                       char b[24] = "(none)";
                       if (have){ struct in_addr a4 = sa.sin_addr;
                           snprintf(b, sizeof b, "%s:%u", inet_ntoa(a4), ntohs(sa.sin_port)); }
                       g_ws_sendto_n++;
                       ssize_t got = sendto(g_s[i].fd, g_mem + buf, len, 0,
                                            have ? (struct sockaddr *)&sa : 0, sizeof sa);
                       if (got < 0){
                           int we = errno_to_wsa(errno); set_err(c, we); r = 0xFFFFFFFFu;
                           { static int n; if (n++ < 8) ws_net_log("sendto(h=0x%08x len=%u to %s) -> WSA %d (%s)",
                                                                   A(c,0), len, b, we, strerror(errno)); } }
                       else {
                           set_err(c, 0); r = (uint32_t)got;
                           /* A sendto() on a TCP socket performs the implicit connect (Linux):
                            * this is how the Magma client reached the POC's FESL mock. */
                           { static int n; if (n++ < 8) ws_net_log("sendto(h=0x%08x len=%u to %s) -> %u bytes",
                                                                   A(c,0), len, b, r); } } } } }
        else if (!strcmp(n, "select")) r = ws_select_(c);
        else if (!strcmp(n, "setsockopt")) r = ws_setsockopt_(c);
        else if (!strcmp(n, "shutdown")) r = ws_shutdown(c);
        else return 0;
        break;
    case 'r':
        if (!strcmp(n, "recv")) r = ws_send_recv(c, 0);
        else if (!strcmp(n, "recvfrom")){
            int i = sock_index(A(c, 0));
            uint32_t buf = A(c, 1), len = A(c, 2), from = A(c, 4), pfromlen = A(c, 5);
            if (i < 0){ set_err(c, WSAENOTSOCK); r = 0xFFFFFFFFu; }
            else if (len && !gok(buf, len)){ set_err(c, WSAEFAULT); r = 0xFFFFFFFFu; }
            else {
                struct sockaddr_in sa; socklen_t sl = sizeof sa;
                g_ws_recvfrom_n++;
                ssize_t got = recvfrom(g_s[i].fd, g_mem + buf, len, 0, (struct sockaddr *)&sa, &sl);
                if (got < 0){ set_err(c, errno_to_wsa(errno)); r = 0xFFFFFFFFu; }
                else { host_to_ga(from, &sa);
                       if (pfromlen && gok(pfromlen, 4)) MR32(pfromlen) = 16;
                       set_err(c, 0); r = (uint32_t)got; } } }
        else return 0;
        break;
    case 'b':
        if (!strcmp(n, "bind")) r = ws_bind(c); else return 0; break;
    case 'c':
        if (!strcmp(n, "closesocket")) r = ws_closesocket(c);
        else if (!strcmp(n, "connect")) r = ws_connect(c);
        else return 0;
        break;
    case 'i':
        if (!strcmp(n, "ioctlsocket")) r = ws_ioctlsocket_(c);
        else if (!strcmp(n, "inet_addr")) r = ws_inet_addr_(c);
        else if (!strcmp(n, "inet_ntoa")) r = ws_inet_ntoa_(c);
        else return 0;
        break;
    case 'g':
        if (!strcmp(n, "gethostbyname")) r = ws_gethostbyname(c);
        else if (!strcmp(n, "gethostname")) r = ws_gethostname_(c);
        else if (!strcmp(n, "getsockname")) r = ws_getname_(c, 0);
        else if (!strcmp(n, "getpeername")) r = ws_getname_(c, 1);
        else if (!strcmp(n, "getsockopt")) r = ws_getsockopt_(c);
        else return 0;
        break;
    case 'l':
        if (!strcmp(n, "listen")) r = ws_listen(c); else return 0; break;
    case 'a':
        if (!strcmp(n, "accept")) r = ws_accept(c); else return 0; break;
    default: return 0;
    }
    *out = r;
    return 1;
}

void winsock_report(void){
    int live = 0;
    for (int i = 1; i < NSOCK; i++) if (g_s[i].used) live++;
    if (live || g_startups)
        fprintf(stderr, "  winsock           : %d startup(s) still open, %d socket(s) still open\n",
                g_startups, live);
}

/* ======================================================================= */
/* WS2SELFTEST=1 (called from win32_init): every call the front end's net   */
/* threads make, driven through the real handlers with the argument count    */
/* READ FROM THE IMPORT TABLE -- a fix[] entry that is missing or wrong       */
/* shows up here as FAIL instead of as a drifted guest frame later.          */
/* ======================================================================= */
int win32_import_nargs(const char *dll, const char *name);
int winsock_selftest(CPU *c){
    int fails = 0;
    uint32_t base = 0x0F414000u, sp = base + 0x800u;
    mem_commit(base, 0x3000); memset(g_mem + base, 0, 0x3000);
    mem_commit(0x00c00000u, 0x1000);                 /* fs_base: the last-error slot */
    uint32_t save_esp = c->esp;

    /* --- 1. the table: nargs must be the Windows stdcall count --- */
    static const struct { const char *dll, *n; int want; } tab[] = {
        {"WS2_32.dll","WSAStartup",2}, {"WS2_32.dll","WSACleanup",0},
        {"WS2_32.dll","WSAGetLastError",0}, {"WS2_32.dll","WSASetLastError",1},
        {"WS2_32.dll","WSACreateEvent",0}, {"WS2_32.dll","WSASetEvent",1},
        {"WS2_32.dll","WSAResetEvent",1}, {"WS2_32.dll","WSACloseEvent",1},
        {"WS2_32.dll","WSAWaitForMultipleEvents",5},
        {"WS2_32.dll","WSAGetOverlappedResult",5},
        {"WS2_32.dll","WSARecv",7}, {"WS2_32.dll","WSARecvFrom",9},
        {"WS2_32.dll","socket",3}, {"WS2_32.dll","connect",3},
        {"WS2_32.dll","select",5}, {"NETAPI32.dll","Netbios",1} };
    for (unsigned k = 0; k < sizeof tab / sizeof tab[0]; k++){
        int a = win32_import_nargs(tab[k].dll, tab[k].n);
        int ok = a == tab[k].want; fails += !ok;
        fprintf(stderr, "[ws2sel] table %-24.24s nargs=%d (want %d)  %s\n",
                tab[k].n, a, tab[k].want, ok ? "OK" : "FAIL");
    }

    /* One call exactly as the dispatcher makes it: args at c->esp (arg0 first,
     * the return address already popped), then the table's 4*nargs cleanup. */
    uint32_t a[8];
    #define WS2CALL(nm, na, pop_out) do {                                   \
        memset(a, 0, sizeof a);                                             \
        for (int _i = 0; _i < (na); _i++) a[_i] = MR32(sp + 4u*(uint32_t)_i); \
        c->esp = sp;                                                        \
        if (!winsock_call(c, "WS2_32.dll", (nm), &c->eax)) c->eax = 0xDEADBEEFu; \
        int _tn = win32_import_nargs("WS2_32.dll", (nm));                    \
        c->esp = sp + (uint32_t)(_tn > 0 ? 4*_tn : 0);                       \
        *(pop_out) = _tn > 0 ? 4*_tn : 0; } while (0)

    /* --- 2. WSAStartup: WSADATA filled, returns 0, pops 8 --- */
    { uint32_t wsa = base + 0x100u;
      memset(g_mem + sp, 0, 24);
      MR32(sp + 0) = 2u; MR32(sp + 4) = wsa;
      int pop = 0; WS2CALL("WSAStartup", 2, &pop);
      int ok = c->eax == 0 && pop == 8 && MR16(wsa) != 0 && MR16(wsa + 2) == 0x0202;
      fails += !ok;
      fprintf(stderr, "[ws2sel] WSAStartup -> %u wVersion=0x%04x wHigh=0x%04x esp+=%d  %s\n",
              c->eax, MR16(wsa), MR16(wsa + 2), pop, ok ? "OK" : "FAIL"); }

    /* --- 3. events: create, wait (timeout), set, wait (index 0), reset, close --- */
    uint32_t ev = 0;
    { int pop = 0; WS2CALL("WSACreateEvent", 0, &pop);
      ev = c->eax;
      int ok = ev && pop == 0; fails += !ok;
      fprintf(stderr, "[ws2sel] WSACreateEvent -> 0x%08x esp+=%d  %s\n", ev, pop, ok ? "OK" : "FAIL"); }
    { uint32_t arr = base + 0x200u;
      MR32(arr) = ev;
      int pop = 0;
      memset(g_mem + sp, 0, 24);
      MR32(sp + 0) = 1u; MR32(sp + 4) = arr; MR32(sp + 8) = 0u; MR32(sp + 12) = 0u; MR32(sp + 16) = 0u;
      c->esp = sp;
      if (!winsock_call(c, "WS2_32.dll", "WSAWaitForMultipleEvents", &c->eax)) c->eax = 0xDEADBEEFu;
      int tn = win32_import_nargs("WS2_32.dll", "WSAWaitForMultipleEvents");
      c->esp = sp + (uint32_t)(tn > 0 ? 4*tn : 0); pop = tn > 0 ? 4*tn : 0;
      int ok = c->eax == 0x102u && pop == 20; fails += !ok;
      fprintf(stderr, "[ws2sel] WSAWaitForMultipleEvents(none signaled) -> 0x%x (WSA_WAIT_TIMEOUT) esp+=%d  %s\n",
              c->eax, pop, ok ? "OK" : "FAIL"); }
    { int pop = 0;
      MR32(sp) = ev;
      WS2CALL("WSASetEvent", 1, &pop);
      int ok = c->eax == 1u && pop == 4; fails += !ok;
      fprintf(stderr, "[ws2sel] WSASetEvent -> %u esp+=%d  %s\n", c->eax, pop, ok ? "OK" : "FAIL"); }
    { uint32_t arr = base + 0x200u; int pop = 0;
      memset(g_mem + sp, 0, 24);
      MR32(sp + 0) = 1u; MR32(sp + 4) = arr; MR32(sp + 8) = 0u; MR32(sp + 12) = 0u; MR32(sp + 16) = 0u;
      c->esp = sp;
      if (!winsock_call(c, "WS2_32.dll", "WSAWaitForMultipleEvents", &c->eax)) c->eax = 0xDEADBEEFu;
      int tn = win32_import_nargs("WS2_32.dll", "WSAWaitForMultipleEvents");
      c->esp = sp + (uint32_t)(tn > 0 ? 4*tn : 0); pop = tn > 0 ? 4*tn : 0;
      int ok = c->eax == 0u && pop == 20; fails += !ok;   /* WSA_WAIT_EVENT_0 + 0 */
      fprintf(stderr, "[ws2sel] WSAWaitForMultipleEvents(signaled) -> 0x%x (index 0) esp+=%d  %s\n",
              c->eax, pop, ok ? "OK" : "FAIL"); }
    { int pop = 0;
      MR32(sp) = ev;
      WS2CALL("WSAResetEvent", 1, &pop);
      int ok = c->eax == 1u && pop == 4; fails += !ok;
      fprintf(stderr, "[ws2sel] WSAResetEvent -> %u esp+=%d  %s\n", c->eax, pop, ok ? "OK" : "FAIL"); }
    { int pop = 0;
      MR32(sp) = ev;
      WS2CALL("WSACloseEvent", 1, &pop);
      int ok = c->eax == 1u && pop == 4; fails += !ok;
      fprintf(stderr, "[ws2sel] WSACloseEvent -> %u esp+=%d  %s\n", c->eax, pop, ok ? "OK" : "FAIL"); }

    /* --- 4. a handle that is not ours must be WSA_WAIT_FAILED + WSA_INVALID_HANDLE --- */
    { uint32_t arr = base + 0x200u, pop = 0;
      MR32(arr) = 0x11111111u;
      memset(g_mem + sp, 0, 24);
      MR32(sp + 0) = 1u; MR32(sp + 4) = arr; MR32(sp + 8) = 0u; MR32(sp + 12) = 0u; MR32(sp + 16) = 0u;
      c->esp = sp;
      if (!winsock_call(c, "WS2_32.dll", "WSAWaitForMultipleEvents", &c->eax)) c->eax = 0xDEADBEEFu;
      int tn = win32_import_nargs("WS2_32.dll", "WSAWaitForMultipleEvents");
      c->esp = sp + (uint32_t)(tn > 0 ? 4*tn : 0); pop = tn > 0 ? 4*tn : 0;
      uint32_t le = win32_get_last_error(c);
      int ok = c->eax == 0xFFFFFFFFu && le == 6u && pop == 20; fails += !ok;
      fprintf(stderr, "[ws2sel] WSAWaitForMultipleEvents(bogus handle) -> 0x%x last_error=%u (WSA_INVALID_HANDLE)  %s\n",
              c->eax, le, ok ? "OK" : "FAIL"); }

    /* --- 5. WSASetLastError/WSAGetLastError on the TEB slot --- */
    { int p1 = 0, p2 = 0;
      memset(g_mem + sp, 0, 24); MR32(sp) = 1234u;
      WS2CALL("WSASetLastError", 1, &p1);
      WS2CALL("WSAGetLastError", 0, &p2);
      int ok = c->eax == 1234u && p1 == 4 && p2 == 0; fails += !ok;
      fprintf(stderr, "[ws2sel] Set/GetLastError -> %u esp+=%d/%d  %s\n", c->eax, p1, p2, ok ? "OK" : "FAIL"); }

    /* --- 6. Netbios NCBENUM: one LANA, NRC_GOODRET --- */
    { uint32_t ncb = base + 0x400u, buf = base + 0x500u;
      memset(g_mem + ncb, 0, 64);
      MR8(ncb + 0x00) = 0x37; MR8(ncb + 0x30) = 0x00;
      MR32(ncb + 0x04) = buf; MR16(ncb + 0x08) = 8;
      memset(g_mem + sp, 0, 8);
      MR32(sp + 0) = ncb;                    /* arg0 = NCB*, at c->esp+0 */
      c->esp = sp;
      if (!winsock_call(c, "NETAPI32.dll", "Netbios", &c->eax)) c->eax = 0xDEADBEEFu;
      int tn = win32_import_nargs("NETAPI32.dll", "Netbios");
      c->esp = sp + (uint32_t)(tn > 0 ? 4*tn : 0);
      int ok = c->eax == 0u && MR8(buf) == 1 && MR8(ncb + 1) == 0 && tn == 1;
      fails += !ok;
      fprintf(stderr, "[ws2sel] Netbios(NCBENUM) -> %u num_lana=%u esp+=%d  %s\n",
              c->eax, MR8(buf), tn > 0 ? 4*tn : 0, ok ? "OK" : "FAIL"); }

    /* --- 7. WSACleanup closes the startup the selftest opened --- */
    { int pop = 0; WS2CALL("WSACleanup", 0, &pop);
      int ok = c->eax == 0u && pop == 0; fails += !ok;
      fprintf(stderr, "[ws2sel] WSACleanup -> %u esp+=%d  %s\n", c->eax, pop, ok ? "OK" : "FAIL"); }
    #undef WS2CALL

    c->esp = save_esp;
    fprintf(stderr, "[ws2sel] %s (%d failure%s)\n", fails ? "FAIL" : "PASS",
            fails, fails == 1 ? "" : "s");
    return fails;
}

/* ======================================================================= */
/* NETLISTEN=<1|2> -- a transporte do servidor (card t_e0195801)            */
/* ======================================================================= */
/* O buraco medido no R64: o slot +0x10 da vtable do network server
 * (vt=0x00e6a594) aponta para 0x00826ee5, que no executavel original e' um
 * stub de 6 bytes (`6a 09 58 c2 0c 00` = push 9; pop eax; ret 0xc).  Ele e'
 * chamado UMA vez, de 0x4e5615 dentro de GameServer::start, com
 * (ecx = network server, a1 = &settings, a2 = porta 18567, a3 = dedicated) e
 * o retorno e' descartado (a proxima instrucao e' 0x4e5618).  Ou seja: o
 * "begin listening" do servidor dedicado foi removido deste build de cliente
 * -- o jogo acha que subiu e nunca abre socket de escuta.
 *
 * Este HLE devolve a implementacao que falta SEM tocar no lift: cria o socket
 * UDP real no host, liga em 0.0.0.0:<porta>, adota o fd na mesma tabela de
 * sockets que o HLE do WS2_32 usa (para que sendto/recvfrom/select do guest,
 * se chegarem, enderecem o mesmo socket) e -- no modo 2 -- constroi o objeto
 * de transporte do proprio engine (0x64 B, vtable 0x00e6e060, ctor 0x00831423)
 * com o descritor de socket em +0x14 e o endereco local em +0x38, exatamente
 * como 0x008317d8 o deixa depois do bind, e o instala em netserver+0x45c.
 *
 * Custo quando NETLISTEN esta desligado: um getenv cacheado em netlisten_install
 * e nada mais (o patch so e' registrado quando a variavel existe).
 */
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);   /* com.c */

static int nl_mode(void){
    static int m = -1;
    if (m < 0){ const char *e = getenv("NETLISTEN"); m = (e && *e) ? atoi(e) : 0; }
    return m;
}

/* NETPUMP (card t_399ca3dd): o pump e' definido no fim do arquivo e precisa
 * dos tres valores que o nl_stub mediu (netserver, handle do guest, objeto). */
static void nl_record(uint32_t ns, uint32_t handle, uint32_t obj);

/* adota um fd ja criado no host na tabela de SOCKET do HLE (bfh_winsock.c)
 * e devolve o handle que o guest usa.  Existe para que o socket do listener e
 * os sockets do guest sejam os MESMOS objetos: sendto/recvfrom/select do jogo
 * continuam funcionando sem uma segunda tabela. */
static uint32_t ws_sock_adopt(int fd, int type){
    int i = sock_free();
    if (i < 0) return 0xFFFFFFFFu;
    sock_setup(fd);
    g_s[i].used = 1; g_s[i].fd = fd; g_s[i].type = type;
    return sock_handle(i);
}

/* socket(AF_INET, SOCK_DGRAM) + bind(addr:port).  addr em ordem de rede
 * (0 = INADDR_ANY).  Devolve o handle do guest ou 0xFFFFFFFF; `why` sempre sai
 * preenchido para o log de evidencia. */
static uint32_t nl_bind_udp(uint32_t port, uint32_t addr, char *why, size_t on){
    int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0){ snprintf(why, on, "socket(): %s", strerror(errno)); return 0xFFFFFFFFu; }
    { int one = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); }
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = addr;
    if (bind(fd, (struct sockaddr *)&sa, sizeof sa) < 0){
        int e = errno; close(fd);
        snprintf(why, on, "bind(%s:%u): %s", inet_ntoa(sa.sin_addr), port, strerror(e));
        return 0xFFFFFFFFu;
    }
    uint32_t h = ws_sock_adopt(fd, SOCK_DGRAM);
    if (h == 0xFFFFFFFFu){ close(fd); snprintf(why, on, "socket table full"); return h; }
    snprintf(why, on, "udp %s:%u (host fd %d, guest handle 0x%08x)",
             inet_ntoa(sa.sin_addr), port, fd, h);
    return h;
}

/* O objeto de transporte do engine.  Reproduz o que 0x00831423 (ctor) deixa
 * no bloco de 0x64 B e depois o que 0x008317d8 grava quando o bind da certo:
 *   +0x00 vtable 0x00e6e060   +0x14 SOCKET (o ctor poe -1)
 *   +0x18 sockaddr remoto (len 16 em +0x28)
 *   +0x38 sockaddr local  (len 16 em +0x48)  <- e' este que vai para o bind
 *   +0x54 flag "conectado"    +0x58 float do ctor   +0x5c contador
 *   +0x60 porta (0x8318e4 grava o port do sockaddr ligado)
 * A memoria vem do operador new do proprio jogo (0x0040329c), nao de um
 * rascunho do runtime: se o engine um dia destruir o objeto, o free e' dele. */
static uint32_t nl_make_transport(CPU *c, uint32_t handle, uint32_t port){
    uint32_t sz = 0x64u;
    uint32_t obj = call_guest(c, 0x0040329cu, 1, &sz);
    if (!obj || !gok(obj, 0x68u)) return 0;
    memset(g_mem + obj, 0, 0x64);
    MR32(obj + 0x00) = 0x00e6e060u;          /* vtable do transporte UDP do exe */
    MR32(obj + 0x14) = 0xFFFFFFFFu;
    MR8 (obj + 0x28) = 0x10;                 /* len do bloco remoto */
    MR8 (obj + 0x48) = 0x10;                 /* len do bloco local  */
    MR32(obj + 0x58) = MR32(0x00d2b0dcu);    /* constante float do ctor */
    MR32(obj + 0x14) = handle;               /* 0x83181d: this+0x14 = socket() */
    MR16(obj + 0x38) = 2;                    /* AF_INET */
    MR16(obj + 0x3a) = (uint16_t)((port >> 8) | ((port & 0xFFu) << 8));  /* htons */
    MR32(obj + 0x3c) = 0;                    /* 0.0.0.0 */
    MR32(obj + 0x60) = port;
    return obj;
}

/* o substituto de 0x00826ee5: __thiscall (ecx = network server),
 * 3 argumentos, `ret 0xc` -- a assinatura do stub que ele cobre. */
static void nl_stub(CPU *c){
    uint32_t self = c->ecx;
    uint32_t a1 = MR32(c->esp + 4u), port = MR32(c->esp + 8u), ded = MR32(c->esp + 0xcu);
    uint32_t ret;
    POP32(ret); c->eip = ret;                 /* devolve como o stub faria... */
    c->esp += 12u;                            /* ...e popa os 3 argumentos (stdcall) */
    if (!self || !gok(self + 0x45cu, 4)){
        fprintf(stderr, "[netlisten] 0x826ee5 chamado sem network server valido (ecx=0x%08x)\n", self);
        c->eax = 9; return;
    }
    uint32_t cfgPort = MR32(self + 0x458u);
    if (!port) port = cfgPort;
    uint32_t addr = 0;                               /* INADDR_ANY, como o dedicado */
    { const char *e = getenv("NETLISTEN_ADDR");
      if (e && *e){ struct in_addr a4; if (inet_aton(e, &a4)) addr = a4.s_addr; } }
    char why[128] = "not attempted";
    uint32_t h = (nl_mode() >= 1) ? nl_bind_udp(port, addr, why, sizeof why) : 0xFFFFFFFFu;
    uint32_t obj = 0;
    if (h != 0xFFFFFFFFu && nl_mode() >= 2) obj = nl_make_transport(c, h, port);
    if (obj) MR32(self + 0x45cu) = obj;
    nl_record(self, h, obj);                 /* NETPUMP: o pump precisa destes 3 valores */
    fprintf(stderr, "[netlisten] vt+0x10 (0x826ee5) self=0x%08x portPtr=0x%08x port=%u"
            " (cfg %u) dedicated=%u -> %s\n",
            self, a1, port, cfgPort, ded, why);
    if (obj)
        fprintf(stderr, "[netlisten] transporte do engine: vtable=0x00e6e060 socket=0x%08x "
                "local=+0x38 porta(ntohs)=%u objeto=0x%08x em netserver+0x45c\n",
                MR32(obj + 0x14), ntohs((uint16_t)MR16(obj + 0x3a)), obj);
    c->eax = (h == 0xFFFFFFFFu) ? 9u : 0u;    /* 0 = "listening", como o dedicado */
}

static void np_install(void);          /* definido na secao NETPUMP, no fim do arquivo */

void netlisten_install(void){
    if (!nl_mode()){ np_install(); return; }   /* NETPUMP sem NETLISTEN: avisa e nao instala */
    void dispatch_patch(uint32_t, void (*)(CPU *));
    dispatch_patch(0x00826ee5u, nl_stub);
    fprintf(stderr, "[netlisten] NETLISTEN=%d: 0x826ee5 (vt+0x10 do network server, "
            "stub push9/ret0xc) substituido pelo bind UDP real\n", nl_mode());
    np_install();
}

/* ======================================================================= */
/* NETPUMP=<1|0> -- o pump do transporte (card t_399ca3dd)                  */
/* ======================================================================= */
/* Medido no R65: com NETLISTEN=2 o listener existe e RECEBE (Recv-Q sobe),
 * mas o transporte fica inerte -- `vt+0x0c` (0x831734, recv) e `vt+0x08`
 * (0x831671, send) nao tem um unico call site no .text, so os slots
 * 0xe6e068/0xe6e06c da vtable 0x00e6e060.  O que falta e' o laco que bombeia.
 * Este HLE instala esse laco:
 *
 *  - PONTO DE CHAMADA: o laco do servidor entrega, a cada iteracao,
 *    `gameserver vt+0xc` (0x4f0345) com id 0x1d4c1/0x1d4c2 (medido:
 *    ~76 ids/s em /tmp/R65_gate.log).  O wrapper np_tick roda o pump antes do
 *    corpo original, na thread do guest e com o GIL na mao -- por isso pode
 *    usar call_guest (que salva e restaura a CPU inteira).
 *  - RECV do PROPRIO engine: call_guest(0x831734) com ecx = objeto de
 *    transporte.  Ele faz recvfrom(socket +0x14, buf, len, 0, &this->0x38,
 *    &len16): o endereco de ORIGEM fica em +0x38, que e' exatamente para onde
 *    o send do engine manda quando +0x34 == 0.
 *  - O socket do listener ja' e' O_NONBLOCK (sock_setup, no topo deste
 *    arquivo), entao recv sem datagrama devolve -1/WSAEWOULDBLOCK -> 0x830fd6
 *    (WSAGetLastError + WSASetLastError(0)) e o recv do engine devolve 0: o
 *    frame nao trava.
 *  - SEND do PROPRIO engine: call_guest(0x831671) com (buf, len) depois que o
 *    recv deixou a origem em +0x38 -> o datagrama volta para quem mandou pelo
 *    sendto do jogo, e o contador de pacotes do objeto (+0x5c) sobe.
 *
 * Knobs (todos desligados por padrao):
 *   NETPUMP=1             liga o pump (exige NETLISTEN=2)
 *   NETPUMP_REPLY=0       nao responde (so' drena e registra)
 *   NETPUMP_BURST=<n>     datagramas drenados por chamada (default 16)
 *   NETPUMP_LOG=<n>       loga os n primeiros datagramas (default 32)
 *   NETPROTO=1            camada de mensagem (R67): interpreta o payload e
 *                         mantem estado de sessao por peer em vez do eco
 *   NETPROTO_LOG=<n>      loga as n primeiras mensagens da camada (default 32)
 */
static int np_mode(void){
    static int m = -1;
    if (m < 0){ const char *e = getenv("NETPUMP"); m = (e && *e) ? atoi(e) : 0; }
    return m;
}
/* knobs lidos UMA vez (o pump roda ~500x/s: getenv no caminho quente nao) */
static int g_np_burst = -1, g_np_logn = -1, g_np_reply = -1, g_np_diag = -1;
static int np_get(const char *var, int def){
    const char *e = getenv(var);
    return (e && *e) ? atoi(e) : def;
}
#define np_burst() (g_np_burst >= 0 ? g_np_burst : (g_np_burst = np_get("NETPUMP_BURST", 16)))
#define np_logn()  (g_np_logn  >= 0 ? g_np_logn  : (g_np_logn  = np_get("NETPUMP_LOG",   32)))
#define np_reply() (g_np_reply >= 0 ? g_np_reply : (g_np_reply = np_get("NETPUMP_REPLY",  1)))
#define np_diag()  (g_np_diag  >= 0 ? g_np_diag  : (g_np_diag  = np_get("NETPUMP_DIAG",   0)))
/* NETPROTO (card t_43343c2f): camada de mensagem.  Desligada por padrao: sem
 * NETPROTO o pump responde o eco do R66, byte a byte, como antes. */
static int g_np_proto = -1, g_np_protolog = -1;
#define np_proto()    (g_np_proto    >= 0 ? g_np_proto    : (g_np_proto    = np_get("NETPROTO", 0)))
#define np_protolog() (g_np_protolog >= 0 ? g_np_protolog : (g_np_protolog = np_get("NETPROTO_LOG", 32)))
#define NP_RXMAX     1024u
#define NP_MAXPEERS  24
/* NETPROTO (card t_43343c2f): o estado de sessao de cada peer.  O pump do R66
 * so' contava pacotes; a camada de mensagem precisa de estado por peer. */
enum { NPP_NEW = 0, NPP_CHALLENGED = 1, NPP_ESTABLISHED = 2, NPP_CLOSED = 3 };
typedef struct {
    uint32_t ip, port, pkts, bytes; uint64_t first_ns, last_ns;
    /* NETPROTO */
    uint32_t state, sess, challenge, seq_last, bad, tx_msg, rx_msg[8];
} np_peer;
static np_peer  g_np_peer[NP_MAXPEERS];
static int      g_np_npeer;
static uint32_t g_np_ns, g_np_obj, g_np_handle, g_np_buf;
static int      g_np_busy, g_np_pkts, g_np_reply_n, g_np_calls, g_np_rx_fail;
static uint64_t np_now_ns(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
/* carimbo em ms de relogio de parede (CLOCK_REALTIME) -- assim o log do pump e
 * o do cliente (python) ficam na MESMA base de tempo e a latencia sai da conta. */
static int np_ms(void){
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    return (int)((uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull);
}
/* fila do socket do listener, do ponto de vista do kernel (FIONREAD) */
static int np_avail(uint32_t handle){
    int i = sock_index(handle), avail = -1;
    if (i >= 0 && ioctl(g_s[i].fd, FIONREAD, &avail) < 0) avail = -2;
    return avail;
}
static void nl_record(uint32_t ns, uint32_t handle, uint32_t obj){
    g_np_ns = ns; g_np_handle = handle; g_np_obj = obj;
}
static int g_npp_evict;
static np_peer *np_peer_for(uint32_t ip, uint32_t port){
    for (int i = 0; i < g_np_npeer; i++)
        if (g_np_peer[i].ip == ip && g_np_peer[i].port == port) return &g_np_peer[i];
    if (g_np_npeer < NP_MAXPEERS){
        np_peer *p = &g_np_peer[g_np_npeer++];
        memset(p, 0, sizeof *p);
        p->ip = ip; p->port = port; p->first_ns = np_now_ns();
        return p;
    }
    /* tabela cheia (fuzz/rajada): reaproveita um slot -- primeiro um peer ja'
     * fechado, senao o mais antigo.  Sem isso, peer novo em tabela cheia ficava
     * sem estado e sem resposta (medido no R67: 0/200 na rajada apos o fuzz). */
    int victim = 0;
    for (int i = 0; i < g_np_npeer; i++)
        if (g_np_peer[i].state == NPP_CLOSED){ victim = i; break; }
    if (g_np_peer[victim].state != NPP_CLOSED)
        for (int i = 1; i < g_np_npeer; i++)
            if (g_np_peer[i].last_ns < g_np_peer[victim].last_ns) victim = i;
    np_peer *p = &g_np_peer[victim];
    memset(p, 0, sizeof *p);
    p->ip = ip; p->port = port; p->first_ns = np_now_ns();
    g_npp_evict++;
    return p;
}
/* ======================================================================= */
/* NETPROTO -- a camada de mensagem do 18567 (card t_43343c2f)              */
/* ======================================================================= */
/* O R66 terminou com o pump respondendo todo datagrama com um eco cru: o
 * transporte funciona, mas nada interpreta o payload.  Esta camada interpreta,
 * por peer, com estado de sessao.  Formato NPP/1 (ver R67_EVIDENCIA.md §3):
 *
 *   PAYLOAD = bit stream MSB-first; os primeiros campos:
 *     4 bits  classe da mensagem  0 HELLO  1 CHALLENGE  2 RESPONSE  3 DATA
 *                                 4 ACK    5 BYE       6..15 reservado
 *     4 bits  flags               bit0 = "quero resposta"
 *    16 bits  sequencia           por peer
 *
 *   HELLO    -> o servidor responde CHALLENGE {4b classe=1, 4b flags=1,
 *               16b seq, 32b challenge, 16b sessao}; o peer fica CHALLENGED.
 *   RESPONSE -> tem de devolver o mesmo challenge (32b) + 32b do cliente;
 *               resposta ACK {16b seq, 16b sessao}; o peer fica ESTABLISHED.
 *   DATA     -> so' de peer ESTABLISHED; resposta ACK {16b seq, 16b sequencia}
 *               quando o bit0 das flags esta' ligado.
 *   BYE      -> peer fechado, sem resposta.
 *
 * Por que este formato: o *framing* (identificador de 4 bits no comeco) e' o do
 * bit stream do proprio engine (convencao BF2/2142 medida nas capturas do
 * bf2_sniff) e o par challenge/resposta segue a ordem em que o exe registra os
 * eventos de rede (0x46848d: ChallengeEvent e' o primeiro, ChallengeResponseEvent
 * o segundo).  O que esta' provado e' a moldura e o estado; o *significado* de
 * cada mensagem do BFH continua fechado enquanto o cliente nao falar 18567
 * (R67_EVIDENCIA.md §5: o caminho de join do cliente existe e esta' morto).
 *
 * Knobs: NETPROTO=1 liga; NETPROTO_LOG=<n> (default 32); desligado por padrao.
 */
#define NPP_HDR_BITS 24u
#define NPP_MAXFRAME 128u
#define NPP_HELLO     0u
#define NPP_CHALLENGE 1u
#define NPP_RESPONSE  2u
#define NPP_DATA      3u
#define NPP_ACK       4u
#define NPP_BYE       5u
static uint32_t g_npp_tx;                 /* buffer de envio no heap do engine */
static int      g_npp_reply_n, g_npp_bad;
static const char *npp_class(uint32_t c){
    switch (c){
    case NPP_HELLO: return "HELLO";   case NPP_CHALLENGE: return "CHALLENGE";
    case NPP_RESPONSE: return "RESPONSE"; case NPP_DATA: return "DATA";
    case NPP_ACK: return "ACK";       case NPP_BYE: return "BYE";
    default: return "?";
    }
}
typedef struct { const unsigned char *d; uint32_t nbits, pos; } npp_rd;
static int npp_get(npp_rd *r, int n, uint32_t *out){
    uint32_t v = 0;
    if (r->pos + (uint32_t)n > r->nbits) return 0;
    for (int i = 0; i < n; i++){
        uint32_t p = r->pos + (uint32_t)i;
        v = (v << 1) | ((r->d[p >> 3] >> (7 - (p & 7u))) & 1u);
    }
    r->pos += (uint32_t)n;
    *out = v;
    return 1;
}
typedef struct { unsigned char *d; uint32_t nbits, cap; } npp_wr;
static void npp_put(npp_wr *w, int n, uint32_t v){
    for (int i = n - 1; i >= 0; i--){
        uint32_t p = w->nbits;
        if ((p >> 3) >= w->cap) return;
        if ((v >> i) & 1u) w->d[p >> 3] |=  (unsigned char)(0x80u >> (p & 7u));
        else               w->d[p >> 3] &= (unsigned char)~(0x80u >> (p & 7u));
        w->nbits++;
    }
}
/* envio pela MESMA porta do engine: vt+0x08 (0x831671), destino em +0x38 (a
 * origem que o recv acabou de gravar).  Buf do guest: operator new do jogo. */
static int npp_send(CPU *c, const unsigned char *buf, uint32_t len){
    if (!g_npp_tx){
        uint32_t sz = 0x800u;
        g_npp_tx = call_guest(c, 0x0040329cu, 1, &sz);
        if (!g_npp_tx || !gok(g_npp_tx, 0x800u)){ g_npp_tx = 0; return -1; }
        fprintf(stderr, "[netproto] buffer de envio no heap do engine: 0x%08x (0x800 B)\n", g_npp_tx);
    }
    if (len > 0x800u) return -1;
    for (uint32_t i = 0; i < len; i++) MR8(g_npp_tx + i) = buf[i];
    CPU save = *c;
    uint32_t args[2] = { g_npp_tx, len };
    c->esp = ((c->esp - 0x3000u) & ~0x0fu) + 0x2000u;
    c->ecx = g_np_obj;
    uint32_t ok = call_guest(c, 0x00831671u, 2, args);
    *c = save;
    g_np_reply_n++; g_npp_reply_n++;
    return (int)ok;
}
static uint32_t npp_mix(uint32_t sess, uint32_t seq, uint32_t ip, uint32_t port){
    uint32_t h = 0x811c9dc5u ^ sess ^ (seq * 2654435761u);
    h = (h ^ ip) * 16777619u;
    h = (h ^ (port * 40503u)) * 16777619u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h ? h : 0x1u;
}
/* resposta CHALLENGE: classe=1, flags=1, 16b seq do servidor, 32b challenge, 16b sessao */
static void npp_send_challenge(CPU *c, np_peer *p){
    unsigned char f[NPP_MAXFRAME]; memset(f, 0, sizeof f);
    npp_wr w = { f, 0, NPP_MAXFRAME };
    uint32_t seq = p->tx_msg & 0xFFFFu;
    npp_put(&w, 4, NPP_CHALLENGE); npp_put(&w, 4, 1);
    npp_put(&w, 16, seq); npp_put(&w, 32, p->challenge); npp_put(&w, 16, p->sess);
    uint32_t len = (w.nbits + 7u) / 8u;
    int ok = npp_send(c, f, len);
    p->tx_msg++;
    int logn = np_protolog();
    if (g_npp_reply_n <= logn || (g_npp_reply_n % 100) == 0)
        fprintf(stderr, "[netproto] t=%dms tx CHALLENGE %u B seq=%u -> %u.%u.%u.%u:%u sess=%u challenge=0x%08x send=%d\n",
                np_ms(), len, seq, p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu,
                p->port, p->sess, p->challenge, ok);
}
/* resposta ACK: classe=4, flags=0, 16b seq do servidor, 16b valor (sessao ou seq) */
static void npp_send_ack(CPU *c, np_peer *p, uint32_t val){
    unsigned char f[NPP_MAXFRAME]; memset(f, 0, sizeof f);
    npp_wr w = { f, 0, NPP_MAXFRAME };
    uint32_t seq = p->tx_msg & 0xFFFFu;
    npp_put(&w, 4, NPP_ACK); npp_put(&w, 4, 0);
    npp_put(&w, 16, seq); npp_put(&w, 16, val);
    uint32_t len = (w.nbits + 7u) / 8u;
    int ok = npp_send(c, f, len);
    p->tx_msg++;
    int logn = np_protolog();
    if (g_npp_reply_n <= logn || (g_npp_reply_n % 100) == 0)
        fprintf(stderr, "[netproto] t=%dms tx ACK %u B seq=%u -> %u.%u.%u.%u:%u val=0x%04x send=%d\n",
                np_ms(), len, seq, p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu,
                p->port, val, ok);
}
/* interpreta um datagrama de um peer.  Devolve 1 se respondeu. */
static int npp_handle(CPU *c, np_peer *p, uint32_t len){
    npp_rd r = { (const unsigned char *)(g_mem + g_np_buf), len * 8u, 0 };
    uint32_t cls = 0xFFu, flags = 0, seq = 0;
    int logn = np_protolog();
    if (len < (NPP_HDR_BITS / 8u) || !npp_get(&r, 4, &cls) || !npp_get(&r, 4, &flags) || !npp_get(&r, 16, &seq)){
        p->bad++; g_npp_bad++;
        if (g_npp_bad <= logn) fprintf(stderr, "[netproto] t=%dms DESCARTE %u B de %u.%u.%u.%u:%u (curto demais para o cabecalho)\n",
            np_ms(), len, p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu, p->port);
        return 0;
    }
    if (cls < 8u) p->rx_msg[cls]++;
    p->seq_last = seq;
    if (g_np_pkts <= logn || (g_np_pkts % 100) == 0)
        fprintf(stderr, "[netproto] t=%dms rx %s (classe %u flags 0x%x seq %u) %u B de %u.%u.%u.%u:%u estado=%u\n",
                np_ms(), npp_class(cls), cls, flags, seq, len,
                p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu, p->port, p->state);
    switch (cls){
    case NPP_HELLO:
        /* so' um peer NOVO (ou fechado) ganha sessao nova: um HELLO repetido do
         * mesmo peer devolve o MESMO challenge (medido no R67: sem isso, 200
         * HELLOs do mesmo socket criavam 200 sessoes diferentes). */
        if (p->state == NPP_NEW || p->state == NPP_CLOSED){
            p->sess = (uint32_t)(((p->ip ^ (p->port << 16)) ^ (uint32_t)np_now_ns()) & 0xFFFFu);
            if (!p->sess) p->sess = 1;
            p->challenge = npp_mix(p->sess, seq, p->ip, p->port);
            p->state = NPP_CHALLENGED;
        }
        npp_send_challenge(c, p);
        return 1;
    case NPP_RESPONSE: {
        uint32_t ch = 0, key = 0;
        if (p->state == NPP_CHALLENGED && npp_get(&r, 32, &ch) && npp_get(&r, 32, &key) && ch == p->challenge){
            p->state = NPP_ESTABLISHED;
            npp_send_ack(c, p, p->sess);
            return 1;
        }
        p->bad++; g_npp_bad++;
        if (g_npp_bad <= logn) fprintf(stderr, "[netproto] t=%dms RESPONSE recusada (estado=%u challenge=0x%08x != 0x%08x) de %u.%u.%u.%u:%u\n",
            np_ms(), p->state, ch, p->challenge,
            p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu, p->port);
        return 0;
    }
    case NPP_DATA:
        if (p->state == NPP_ESTABLISHED){ if (flags & 1u){ npp_send_ack(c, p, seq); return 1; } return 0; }
        p->bad++; g_npp_bad++;
        return 0;
    case NPP_BYE:
        p->state = NPP_CLOSED;
        return 0;
    default:
        p->bad++; g_npp_bad++;
        if (g_npp_bad <= logn) fprintf(stderr, "[netproto] t=%dms classe %u desconhecida de %u.%u.%u.%u:%u (%u B)\n",
            np_ms(), cls, p->ip & 0xFFu, (p->ip >> 8) & 0xFFu, (p->ip >> 16) & 0xFFu, (p->ip >> 24) & 0xFFu, p->port, len);
        return 0;
    }
}
/* o datagrama chegou: registra o peer e responde pelo send do engine.
 * roda com o GIL na mao (dentro do wrapper do gameserver vt+0xc). */
static void np_deliver(CPU *c, uint32_t len){
    uint32_t ip = MR32(g_np_obj + 0x3cu), port = MR16(g_np_obj + 0x3au);   /* porta em ordem de rede */
    uint32_t porth = (uint32_t)((port >> 8) | ((port & 0xFFu) << 8));
    np_peer *p = np_peer_for(ip, porth);
    int fresh = (p && p->pkts == 0);
    uint64_t now = np_now_ns();
    char hex[3 * 24 + 4]; int hn = 0; hex[0] = 0;
    uint32_t m = len < 24u ? len : 24u;
    for (uint32_t i = 0; i < m; i++)
        hn += snprintf(hex + hn, sizeof hex - (size_t)hn, "%02x", MR8(g_np_buf + i));
    g_np_pkts++;
    if (p){ p->pkts++; p->bytes += len; p->last_ns = now; }
    int logn = np_logn();
    if (g_np_pkts <= logn || (g_np_pkts % 100) == 0)
        fprintf(stderr, "[netpump] t=%dms rx #%d %u B de %u.%u.%u.%u:%u%s hex %s%s\n",
                np_ms(), g_np_pkts, len, ip & 0xFFu, (ip >> 8) & 0xFFu, (ip >> 16) & 0xFFu, (ip >> 24) & 0xFFu,
                porth, fresh ? " (peer novo)" : "", hex, len > m ? "..." : "");
    if (!np_reply()) return;
    if (np_proto() && p){ npp_handle(c, p, len); return; }     /* camada de mensagem */
    { /* R66: resposta pelo send do engine: vt+0x08 (0x831671), destino +0x38 (a origem) */
      uint32_t before = MR32(g_np_obj + 0x5cu), after, ok;
      CPU save = *c;
      uint32_t args[2] = { g_np_buf, len };
      c->esp = ((c->esp - 0x3000u) & ~0x0fu) + 0x2000u;   /* folga para o callee */
      c->ecx = g_np_obj;                                  /* __thiscall: this */
      ok = call_guest(c, 0x00831671u, 2, args);           /* vt+0x08 = send/sendto */
      *c = save;
      after = MR32(g_np_obj + 0x5cu);
      g_np_reply_n++;
      if (g_np_reply_n <= logn || (g_np_reply_n % 100) == 0)
          fprintf(stderr, "[netpump] tx echo %u B -> %u.%u.%u.%u:%u send=%u contador+0x5c %u->%u\n",
                  len, ip & 0xFFu, (ip >> 8) & 0xFFu, (ip >> 16) & 0xFFu, (ip >> 24) & 0xFFu,
                  porth, ok, before, after);
    }
}
/* drena o socket com o recv do proprio engine (vt+0x0c = 0x831734). */
static void np_pump(CPU *c){
    if (!g_np_obj || g_np_busy) return;
    if (!gok(g_np_obj, 0x64u)) return;
    if (!g_np_buf){                       /* buffer do guest: operator new do jogo */
        uint32_t sz = 0x800u;
        g_np_buf = call_guest(c, 0x0040329cu, 1, &sz);
        if (!g_np_buf || !gok(g_np_buf, 0x800u)){ g_np_buf = 0; g_np_rx_fail++; return; }
        fprintf(stderr, "[netpump] buffer de datagrama no heap do engine: 0x%08x (0x800 B)\n", g_np_buf);
    }
    g_np_busy = 1;
    int burst = np_burst();
    if (burst <= 0) burst = 16;
    int diag = np_diag();                     /* NETPUMP_DIAG=<n>: n primeiras chamadas */
    if (g_np_calls <= diag){
        int si = sock_index(g_np_handle);
        fprintf(stderr, "[netpump] t=%dms chamada #%d: handle=0x%08x slot=%d fd=%d fila(FIONREAD)=%d"
                " obj=0x%08x\n", np_ms(), g_np_calls, g_np_handle, si,
                si >= 0 ? g_s[si].fd : -1, np_avail(g_np_handle), g_np_obj);
    }
    for (int i = 0; i < burst; i++){
        CPU save = *c;
        uint32_t args[2] = { g_np_buf, NP_RXMAX };
        uint32_t got;
        c->esp = ((c->esp - 0x3000u) & ~0x0fu) + 0x2000u;
        c->ecx = g_np_obj;
        got = call_guest(c, 0x00831734u, 2, args);          /* vt+0x0c = recv/recvfrom */
        *c = save;
        if (g_np_calls <= diag)
            fprintf(stderr, "[netpump] t=%dms recv -> %u B (fila depois: %d)\n",
                    np_ms(), got, np_avail(g_np_handle));
        if (!got || got > NP_RXMAX) break;                  /* 0 = sem datagrama (WSAEWOULDBLOCK) */
        np_deliver(c, got);
    }
    g_np_busy = 0;
}
/* drenagem a partir do caminho de poll do WS2_32: no maximo ~1 a cada 2 ms
 * (o front end faz milhares de recvfrom/s; um syscall extra por drenagem e'
 * barato, mas nao precisa ser um por chamada do guest). */
static void np_maybe_pump(CPU *c){
    static int last = 0;
    if (!np_mode() || !g_np_obj || g_np_busy) return;
    int now = np_ms();
    if (last && now - last < 2 && now >= last) return;
    last = now;
    np_pump(c);
}
/* o gancho: `gameserver vt+0xc` e' chamado a cada iteracao do laco do servidor
 * (ids 0x1d4c1/0x1d4c2).  O pump roda ANTES do corpo, que continua sendo o do
 * motor (sub_004f0345, que por sua vez chama o corpo liftado). */
extern void sub_004f0345(CPU *c);
static void np_tick(CPU *c){
    if (np_mode() && !g_np_busy){
        g_np_calls++;
        np_pump(c);
        if ((g_np_calls % 200) == 0){
            int est = 0;
            for (int i = 0; i < g_np_npeer; i++) if (g_np_peer[i].state == NPP_ESTABLISHED) est++;
            if (np_proto())
                fprintf(stderr, "[netpump] hb t=%dms chamadas=%d busy=%d datagramas=%d respostas=%d peers=%d"
                        " fila=%d proto=on estabelecidos=%d invalidos=%d evictados=%d\n",
                        np_ms(), g_np_calls, g_np_busy, g_np_pkts, g_np_reply_n, g_np_npeer,
                        np_avail(g_np_handle), est, g_npp_bad, g_npp_evict);
            else
                fprintf(stderr, "[netpump] hb t=%dms chamadas=%d busy=%d datagramas=%d respostas=%d peers=%d fila=%d\n",
                        np_ms(), g_np_calls, g_np_busy, g_np_pkts, g_np_reply_n, g_np_npeer,
                        np_avail(g_np_handle));
        }
    }
    sub_004f0345(c);
}
static void np_install(void){
    if (!np_mode()) return;
    void dispatch_patch(uint32_t, void (*)(CPU *));
    if (nl_mode() < 2){
        fprintf(stderr, "[netpump] NETPUMP=%d pede NETLISTEN=2 (sem o objeto de transporte nao ha'"
                " o que bombear): pump NAO instalado\n", np_mode());
        return;
    }
    dispatch_patch(0x004f0345u, np_tick);
    fprintf(stderr, "[netpump] NETPUMP=%d: pump no gameserver vt+0xc (0x4f0345) --"
            " recv do engine (0x831734, vt+0x0c) -> peer -> send do engine (0x831671, vt+0x08)%s\n",
            np_mode(), np_proto() ? "  NETPROTO=1: camada de mensagem (HELLO/CHALLENGE/RESPONSE/DATA/ACK)" : " (eco)");
}
