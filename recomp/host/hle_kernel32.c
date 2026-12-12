#define _GNU_SOURCE   /* FNM_CASEFOLD: Windows file searches are case-insensitive */
/* kernel32 for the portable host. Handles are small integers into a table, except file handles which are host
 * descriptors; the guest never inspects them, it only passes them back. */
#include "port.h"
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <fnmatch.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "rt_threads.h"

void port_host_path(const char* guest, char* out, size_t n);

/* ---- handles ---- */

typedef struct {
    int kind;           /* 1 file, 2 event, 3 mutex, 4 thread */
    int fd;
    rt_mutex_t mtx;
    rt_cond_t cv;
    int signaled;
    uint32_t owner;
    int count;
} Handle;

static Handle handles[256];
static int handle_count = 1;

/* Returns 0 when full (callers turn that into the API's own failure). Closed slots (kind 0) are reused: without that
   the table ran out after 255 opens and every later CreateFile "succeeded" with handle 0, leaking its fd. */
static uint32_t handle_new(int kind) {
    int i = 1;
    while (i < handle_count && handles[i].kind) i++;
    if (i >= 256) return 0;
    if (i == handle_count) handle_count++;
    Handle* h = &handles[i];
    memset(h, 0, sizeof *h);
    h->kind = kind;
    h->fd = -1;
    rt_mutex_init(&h->mtx);
    rt_cond_init(&h->cv);
    return (uint32_t)i;
}
static Handle* handle_get(uint32_t h) { return (h > 0 && h < (uint32_t)handle_count) ? &handles[h] : 0; }

static uint32_t next_thread_handle(void) { return handle_new(4); }

/* ---- files ---- */

static char g_cwd[512] = GUEST_WIN_ROOT;           /* guest-visible; port_host_path maps it to the real game root */


/* Windows paths are case-insensitive and the extracted game tree is a Linux filesystem, which is not. The client
   asks for "localization/strings.csv" while the package ships "Localization/strings.csv", so a literal open fails
   and the engine treats the archive as missing. Resolve component by component, matching case-insensitively only
   when the exact name is absent, so an exact match always wins. */
static int ci_equal(const char* a, const char* b) {
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == *b;
}
static int resolve_ci(const char* path, char* out, size_t n) {
    char cur[1024] = "";
    const char* p = path;
    while (*p) {
        const char* slash;
        size_t len;
        char comp[256], tmp[1200];
        while (*p == '/') { if (!cur[0]) snprintf(cur, sizeof cur, "/"); p++; }
        if (!*p) break;
        slash = strchr(p, '/');
        len = slash ? (size_t)(slash - p) : strlen(p);
        if (!len || len >= sizeof comp) return 0;
        memcpy(comp, p, len);
        comp[len] = 0;
        snprintf(tmp, sizeof tmp, "%s%s%s", cur, (cur[0] && cur[strlen(cur) - 1] == '/') ? "" : "/", comp);
        if (access(tmp, F_OK) == 0) {
            snprintf(cur, sizeof cur, "%s", tmp);
        } else {
            DIR* d = opendir(cur[0] ? cur : ".");
            struct dirent* e;
            int found = 0;
            if (!d) return 0;
            while ((e = readdir(d))) {
                if (!ci_equal(e->d_name, comp)) continue;
                snprintf(tmp, sizeof tmp, "%s%s%s", cur, (cur[0] && cur[strlen(cur) - 1] == '/') ? "" : "/", e->d_name);
                snprintf(cur, sizeof cur, "%s", tmp);
                found = 1;
                break;
            }
            closedir(d);
            if (!found) return 0;
        }
        p += len;
    }
    if (!cur[0]) return 0;
    snprintf(out, n, "%s", cur);
    return 1;
}

static uint32_t open_guest_file(const char* guest, uint32_t access, uint32_t disp, uint32_t fflags) {
    char host[1024];
    /* KERNEL32 semantics: "" is ERROR_PATH_NOT_FOUND; a directory opens only with FILE_FLAG_BACKUP_SEMANTICS, else
       ERROR_ACCESS_DENIED. Mapping both to a host directory fd made the client's probes "succeed" on a broken handle. */
    if (!guest[0]) { port_log("CreateFile FAILED \"\" (empty name)"); hle_set_last_error(3); return 0xFFFFFFFFu; }
    port_host_path(guest, host, sizeof host);
    int flags = 0;
    uint32_t gacc = access & 0xC0000000u;
    if (gacc == 0x80000000u) flags = O_RDONLY;
    else if (gacc == 0x40000000u) flags = O_WRONLY;
    else flags = O_RDWR;
    if (disp == 2) flags |= O_CREAT | O_TRUNC;       /* CREATE_ALWAYS */
    else if (disp == 4) flags |= O_CREAT;            /* OPEN_ALWAYS */
    int fd = open(host, flags, 0644);
    if (fd < 0) {
        /* Retry case-insensitively before declaring the file missing: the package's directory names are Windows-cased
           while the requests the engine makes are lower-cased in places. */
        char fixed[1024];
        if (flags == O_RDONLY && resolve_ci(host, fixed, sizeof fixed)) {
            snprintf(host, sizeof host, "%s", fixed);
            fd = open(host, flags, 0644);
        }
    }
    { struct stat st;
      if (fd >= 0 && !(fflags & 0x02000000u) && !fstat(fd, &st) && S_ISDIR(st.st_mode)) {
          close(fd);
          port_log("CreateFile FAILED \"%s\" (directory, no BACKUP_SEMANTICS)", guest);
          hle_set_last_error(5);
          return 0xFFFFFFFFu;
      } }
    if (fd < 0) {
        /* A failed open is worth a line of its own: the client stores INVALID_HANDLE_VALUE and only tests against
           zero in places, so the first failed open is usually the root of the next fault. */
        port_log("CreateFile FAILED \"%s\" -> %s (errno %d)", guest, host, errno);
        hle_set_last_error(2);
        return 0xFFFFFFFFu;
    }
    uint32_t h = handle_new(1);
    if (!h) {                                       /* table full: fail like KERNEL32, never hand out handle 0 */
        close(fd);
        port_log("CreateFile FAILED \"%s\" (handle table full)", guest);
        hle_set_last_error(4);                      /* ERROR_TOO_MANY_OPEN_FILES */
        return 0xFFFFFFFFu;
    }
    handles[h].fd = fd;
    port_note("CreateFile(\"%s\" -> %s) = handle %u", guest, host, h);
    return h;
}

static void hle_CreateFileA(CPU* c) {
    /* The doubling of a config path has to be traced from the caller: the client already holds the prefix before it
       ever reaches CreateFile, so the return address is the only thing that says where the join happened. */
    { extern void port_log(const char*, ...); const char* p_ = GSTR(ARG(0));
      if (p_ && strstr(p_, "serversettings")) port_log("PATH-A caller=%08x path='%s'", H32(c->esp), p_); }
    c->eax = open_guest_file(GSTR(ARG(0)), ARG(1), ARG(4), ARG(5)); }
static void hle_CreateFileW(CPU* c) {
    char tmp[512];
    uint32_t i = 0;
    const uint16_t* w = GWSTR(ARG(0));
    while (w[i] && i < 511) { tmp[i] = (char)w[i]; i++; }
    tmp[i] = 0;
    { extern void port_log(const char*, ...);
      if (strstr(tmp, "serversettings")) port_log("PATH-W caller=%08x path='%s'", H32(c->esp), tmp); }
    c->eax = open_guest_file(tmp, ARG(1), ARG(4), ARG(5)); }
static void hle_ReadFile(CPU* c) {
    Handle* h = handle_get(ARG(0));
    uint32_t n = 0;
    if (!h || h->fd < 0) { c->eax = 0; if (ARG(3)) H32(ARG(3)) = 0; return; }
    ssize_t r = read(h->fd, (void*)(uintptr_t)ARG(1), ARG(2));
    if (r < 0) r = 0;
    n = (uint32_t)r;
    if (ARG(3)) H32(ARG(3)) = n;
    if (n > 0x10000u) port_log("ReadFile handle %u: %u requested, %u returned (dst %08x, count@%08x)",
                               ARG(0), ARG(2), n, ARG(1), ARG(3));
    c->eax = 1;
}
static void hle_WriteFile(CPU* c) {
    Handle* h = handle_get(ARG(0));
    uint32_t n = 0;
    if (!h || h->fd < 0) { c->eax = 0; if (ARG(3)) H32(ARG(3)) = 0; return; }
    ssize_t r = write(h->fd, (void*)(uintptr_t)ARG(1), ARG(2));
    if (r < 0) r = 0;
    n = (uint32_t)r;
    if (ARG(3)) H32(ARG(3)) = n;
    c->eax = 1;
}
static void hle_SetFilePointer(CPU* c) {
    Handle* h = handle_get(ARG(0));
    if (!h || h->fd < 0) { c->eax = 0xFFFFFFFFu; return; }
    off_t r = lseek(h->fd, (off_t)(int32_t)ARG(1), (int)ARG(2));
    c->eax = (uint32_t)r;
}
static void hle_GetFileSize(CPU* c) {
    Handle* h = handle_get(ARG(0));
    if (!h || h->fd < 0) { c->eax = 0xFFFFFFFFu; return; }
    struct stat st;
    if (fstat(h->fd, &st)) { c->eax = 0xFFFFFFFFu; return; }
    if (ARG(1)) H32(ARG(1)) = (uint32_t)((uint64_t)st.st_size >> 32);
    c->eax = (uint32_t)st.st_size;
}
static void hle_GetOverlappedResult(CPU* c) { c->eax = 1; if (ARG(2)) H32(ARG(2)) = 0; }
static void hle_CloseHandle(CPU* c) {
    Handle* h = handle_get(ARG(0));
    if (h) {
        if (h->kind == 1 && h->fd >= 0) close(h->fd);
        h->kind = 0; h->fd = -1;
    }
    c->eax = 1;
}
static void hle_GetFullPathNameA(CPU* c) {
    char host[1024];
    port_host_path(GSTR(ARG(0)), host, sizeof host);
    snprintf(GSTR(ARG(1)), ARG(2), "%s", host);
    c->eax = (uint32_t)strlen(GSTR(ARG(1)));
}
static void hle_GetCurrentDirectoryA(CPU* c) {
    snprintf(GSTR(ARG(0)), ARG(1), "%s", g_cwd); c->eax = (uint32_t)strlen(GSTR(ARG(0)));
    { extern void port_log(const char*, ...); static int n_; if (n_++ < 8) port_log("GETCWD -> '%s'", g_cwd); } }
static void hle_GetCurrentDirectoryW(CPU* c) {
    uint32_t n = 0;
    while (g_cwd[n] && n < ARG(0) - 1) { GWSTR(ARG(1))[n] = (uint16_t)(unsigned char)g_cwd[n]; n++; }
    GWSTR(ARG(1))[n] = 0;
    c->eax = n;
}
static void hle_SetCurrentDirectoryA(CPU* c) {
    { extern void port_log(const char*, ...); static int n_; if (n_++ < 8) port_log("SETCWD '%s'", GSTR(ARG(0))); }
    snprintf(g_cwd, sizeof g_cwd, "%s", GSTR(ARG(0))); c->eax = 1; }
static void hle_GetModuleFileNameA(CPU* c) {
    /* The client builds its whole content path from this string, then substitutes @ROOT@ for it. Handing back the
       host path ("/root/..." ) gives it a root it cannot reason about; a Windows-style path keeps the arithmetic
       the client was written for. */
    /* The old BFH_WINPATH gate "did nothing" because the client never calls this API (0 hits, gdb). Answer with the
       same install dir GetCurrentDirectory reports anyway, so a Linux path can never reach the guest from here. */
    const char* name = ARG(0) ? hle_module_name(ARG(0)) : 0;
    snprintf(GSTR(ARG(1)), ARG(2), "%s", name ? name : GUEST_WIN_ROOT "\\bfheroes.exe");
    c->eax = (uint32_t)strlen(GSTR(ARG(1)));
}
static void hle_CreateDirectoryW(CPU* c) {
    char tmp[512]; uint32_t i = 0;
    while (GWSTR(ARG(0))[i] && i < 511) { tmp[i] = (char)GWSTR(ARG(0))[i]; i++; }
    tmp[i] = 0;
    char host[1024]; port_host_path(tmp, host, sizeof host);
    mkdir(host, 0755);
    c->eax = 1;
}
static void hle_DeleteFileW(CPU* c) { c->eax = 1; }
static void hle_MoveFileW(CPU* c) { c->eax = 1; }
static void hle_CopyFileW(CPU* c) { c->eax = 1; }
static void hle_GetDiskFreeSpaceExA(CPU* c) {
    uint64_t big = 100ull << 30;
    if (ARG(1)) *(uint64_t*)(uintptr_t)ARG(1) = big;
    if (ARG(2)) *(uint64_t*)(uintptr_t)ARG(2) = big;
    if (ARG(3)) *(uint64_t*)(uintptr_t)ARG(3) = big;
    c->eax = 1;
}

/* ---- directory search ---- */

typedef struct { DIR* d; char dir[512]; char pat[256]; } FindState;
static FindState find_states[8];
static int find_next;

/* Latin-1 copy of a guest wide string, bounded. Every W variant of a path API goes through this: the byte-string
 * helpers took the wide pattern as raw bytes, so L"mods/bfheroes/*.*" became "m" and the search never opened. */
static void w2a_bounded(const uint16_t* w, char* out, size_t n) {
    size_t i = 0;
    if (!n) return;
    for (; w && w[i] && i + 1 < n; i++) out[i] = (char)(w[i] & 0xFF);
    out[i] = 0;
}

static void find_fill_entry(uint32_t data, const char* dir, const char* name, int wide) {
    /* Real attributes and size: reporting every entry as a directory made the client's lister (0x8389ce) recurse into
       every file of the game root, and its record keeps isDir = (attrs >> 4) & 1. */
    char full[1200]; struct stat st;
    snprintf(full, sizeof full, "%s/%s", dir, name);
    int ok = name[0] && !stat(full, &st);
    memset((void*)(uintptr_t)data, 0, 44);         /* attrs, three FILETIMEs, size, reserved */
    H32(data + 0) = ok && S_ISDIR(st.st_mode) ? 0x10u : 0x80u;   /* DIRECTORY : NORMAL */
    if (ok && !S_ISDIR(st.st_mode)) { H32(data + 28) = (uint32_t)((uint64_t)st.st_size >> 32); H32(data + 32) = (uint32_t)st.st_size; }
    if (wide) {
        uint32_t i = 0;
        while (name[i] && i < 259) { GWSTR(data + 44)[i] = (uint16_t)(unsigned char)name[i]; i++; }
        GWSTR(data + 44)[i] = 0;
    } else {
        snprintf(GSTR(data + 44), 260, "%s", name);
    }
}

/* Next entry of a search that matches its pattern the way Windows does: case-insensitive, and "*.*" means everything. */
static struct dirent* find_read(FindState* f) {
    struct dirent* e;
    while ((e = readdir(f->d)))
        if (!f->pat[0] || !fnmatch(f->pat, e->d_name, FNM_CASEFOLD | FNM_NOESCAPE)) return e;
    return 0;
}
static void find_first(CPU* c, const char* pattern, uint32_t data, int wide) {
    char host[1024], fixed[1024];
    port_host_path(pattern, host, sizeof host);
    char* slash = strrchr(host, '/');
    const char* pat = slash ? slash + 1 : host;
    int slot = find_next++ & 7;
    FindState* f = &find_states[slot];
    /* shortcut: an empty pattern ("dir\") lists everything, as before; real Windows fails it. Tighten if a caller needs that. */
    snprintf(f->pat, sizeof f->pat, "%s", strcmp(pat, "*.*") ? pat : "*");
    if (slash) *slash = 0;
    if (f->d) closedir(f->d);
    f->d = opendir(host);
    if (!f->d && resolve_ci(host, fixed, sizeof fixed)) { snprintf(host, sizeof host, "%s", fixed); f->d = opendir(host); }
    snprintf(f->dir, sizeof f->dir, "%s", host);
    struct dirent* e = f->d ? find_read(f) : 0;
    if (!e) {                                     /* no such directory, or nothing matches: ERROR_FILE_NOT_FOUND */
        if (f->d) { closedir(f->d); f->d = 0; }
        hle_set_last_error(2); c->eax = 0xFFFFFFFFu; return;
    }
    c->eax = (uint32_t)(100 + slot);              /* find handles live in their own small range */
    find_fill_entry(data, host, e->d_name, wide);
}

static void hle_FindFirstFileA(CPU* c) { find_first(c, GSTR(ARG(0)), ARG(1), 0); }
static void hle_FindFirstFileW(CPU* c) {
    char pat[1024];
    w2a_bounded(GWSTR(ARG(0)), pat, sizeof pat);
    find_first(c, pat, ARG(1), 1);
}
static void find_next_entry(CPU* c, int wide) {
    int slot = (int)ARG(0) - 100;
    if (slot < 0 || slot > 7 || !find_states[slot].d) { hle_set_last_error(6); c->eax = 0; return; }
    struct dirent* e = find_read(&find_states[slot]);
    if (!e) { hle_set_last_error(18); c->eax = 0; return; }     /* ERROR_NO_MORE_FILES */
    find_fill_entry(ARG(1), find_states[slot].dir, e->d_name, wide);
    c->eax = 1;
}
static void hle_FindNextFileA(CPU* c) { find_next_entry(c, 0); }
static void hle_FindNextFileW(CPU* c) { find_next_entry(c, 1); }
static void hle_FindClose(CPU* c) {
    int slot = (int)ARG(0) - 100;
    if (slot >= 0 && slot <= 7 && find_states[slot].d) { closedir(find_states[slot].d); find_states[slot].d = 0; }
    c->eax = 1;
}
static void hle_FindFirstChangeNotificationA(CPU* c) { c->eax = 0xFFFFFFFFu; }
static void hle_FindNextChangeNotification(CPU* c) { c->eax = 0; }
static void hle_FindCloseChangeNotification(CPU* c) { c->eax = 1; }

/* ---- modules ---- */

static void hle_LoadLibraryA(CPU* c) {
    const char* name = GSTR(ARG(0));
    uint32_t h = hle_module_handle(name);
    if (!h) h = hle_module_handle(strrchr(name, '\\') ? strrchr(name, '\\') + 1 : name);
    if (h) { port_note("LoadLibraryA(\"%s\") = %08x (already mapped)", name, h); c->eax = h; return; }
    port_note("LoadLibraryA(\"%s\") = stub module", name);
    static uint32_t stub_base = 0x60000000u;
    /* base name: GetProcAddress matches HLE tables by DLL name, and the plugin loader passes ".\\RendDX9.dll" */
    hle_module_add(strrchr(name, '\\') ? strrchr(name, '\\') + 1 : name, stub_base, 0x1000);
    c->eax = stub_base;
    stub_base += 0x10000u;
}
static void hle_LoadLibraryExA(CPU* c) { hle_LoadLibraryA(c); }
static void hle_GetProcAddress(CPU* c) {
    const char* mod = hle_module_name(ARG(0));
    const char* name = (const char*)(uintptr_t)ARG(1);
    if (!name) { c->eax = 0; return; }
    if ((uint32_t)(uintptr_t)name < 0x10000u) { c->eax = 0; return; }
    uint32_t r = mod ? hle_proc_address(mod, name) : 0;
    port_note("GetProcAddress(%s, \"%s\") = %08x", mod ? mod : "?", name, r);
    c->eax = r;
}
static void hle_GetModuleHandleA(CPU* c) {
    const char* n = ARG(0) ? GSTR(ARG(0)) : 0;
    if (!n) { c->eax = g_image_base; return; }
    uint32_t h = hle_module_handle(n);
    if (!h) { const char* b = strrchr(n, '\\'); if (b) h = hle_module_handle(b + 1); }
    c->eax = h;
}
static void hle_FreeLibrary(CPU* c) { c->eax = 1; }

/* ---- process / thread / time ---- */

static void hle_GetCurrentProcess(CPU* c) { c->eax = 0xFFFFFFFFu; }
static void hle_GetCurrentProcessId(CPU* c) { c->eax = 0x1234; }
static void hle_GetCurrentThread(CPU* c) { c->eax = 0xFFFFFFFEu; }
static void hle_GetCurrentThreadId(CPU* c) { c->eax = 0x1234; }
static void hle_GetTickCount(CPU* c) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    c->eax = (uint32_t)(ts.tv_sec * 1000ull + ts.tv_nsec / 1000000ull);
}
static void hle_GetTickCount64(CPU* c) { hle_GetTickCount(c); }
static void hle_QueryPerformanceFrequency(CPU* c) { *(uint64_t*)(uintptr_t)ARG(0) = 1000000000ull; c->eax = 1; }
static void hle_QueryPerformanceCounter(CPU* c) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    *(uint64_t*)(uintptr_t)ARG(0) = (uint64_t)ts.tv_sec * 1000000000ull + ts.tv_nsec;
    c->eax = 1;
}
static void hle_Sleep(CPU* c) { (void)c; }
static void hle_GetSystemTimeAsFileTime(CPU* c) {
    struct timeval tv;
    gettimeofday(&tv, 0);
    uint64_t t = ((uint64_t)tv.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)tv.tv_usec * 10ull;
    *(uint64_t*)(uintptr_t)ARG(0) = t;
}
static void hle_GetProcessTimes(CPU* c) { if (ARG(1)) *(uint64_t*)(uintptr_t)ARG(1) = 0; if (ARG(2)) *(uint64_t*)(uintptr_t)ARG(2) = 0; if (ARG(3)) *(uint64_t*)(uintptr_t)ARG(3) = 0; if (ARG(4)) *(uint64_t*)(uintptr_t)ARG(4) = 0; c->eax = 1; }
static void hle_GetThreadTimes(CPU* c) { hle_GetProcessTimes(c); }
static void hle_GetExitCodeProcess(CPU* c) { H32(ARG(1)) = 259; c->eax = 1; }
static void hle_GetExitCodeThread(CPU* c) { H32(ARG(1)) = 259; c->eax = 1; }
static void hle_TerminateThread(CPU* c) { port_note("TerminateThread(%u)", ARG(0)); c->eax = 1; }
static void hle_TerminateProcess(CPU* c) { port_note("TerminateProcess(%u, %u)", ARG(0), ARG(1)); c->eax = 1; }
static void hle_SetThreadPriority(CPU* c) { c->eax = 1; }
static void hle_SetPriorityClass(CPU* c) { c->eax = 1; }
static void hle_SetProcessWorkingSetSize(CPU* c) { c->eax = 1; }
static void hle_IsDebuggerPresent(CPU* c) { c->eax = 0; }
static void hle_OutputDebugStringA(CPU* c) { port_log("DBG: %s", GSTR(ARG(0))); }
static void hle_SetUnhandledExceptionFilter(CPU* c) { static uint32_t old; c->eax = old ? old : (old = guest_alloc(4, 4)); }
static void hle_UnhandledExceptionFilter(CPU* c) { c->eax = 1; }
static void hle_SetConsoleCtrlHandler(CPU* c) { c->eax = 1; }
static void hle_GetVersionExA(CPU* c) {
    uint32_t p = ARG(0);
    if (H32(p) >= 0x9C) { H32(p + 4) = 6; H32(p + 8) = 1; H32(p + 12) = 7601; H32(p + 16) = 2; H32(p + 20) = 0; snprintf(GSTR(p + 24), 128, "Service Pack 1"); }
    c->eax = 1;
}
static void hle_GetComputerNameA(CPU* c) { snprintf(GSTR(ARG(0)), ARG(1), "POOL-PC"); H32(ARG(1)) = 7; c->eax = 1; }
/* MEMORYSTATUS is 32 bytes: dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile,
   dwTotalVirtual, dwAvailVirtual. Writing past it lands on the caller's frame - the client passes the struct as a
   stack local, so an extra field silently destroys the saved ebp and the return address. */
static void hle_GlobalMemoryStatus(CPU* c) {
    uint32_t p = ARG(0);
    H32(p + 0) = 32;                    /* dwLength */
    H32(p + 4) = 50;                    /* dwMemoryLoad */
    H32(p + 8) = 0x80000000u;           /* dwTotalPhys   2 GB */
    H32(p + 12) = 0x40000000u;          /* dwAvailPhys   1 GB */
    H32(p + 16) = 0x80000000u;          /* dwTotalPageFile */
    H32(p + 20) = 0x40000000u;          /* dwAvailPageFile */
    H32(p + 24) = 0x7FFFFFFFu;          /* dwTotalVirtual */
    H32(p + 28) = 0x40000000u;          /* dwAvailVirtual */
}
static void hle_GlobalAlloc(CPU* c) { c->eax = guest_alloc(ARG(1) ? ARG(1) : 1, 16); }
static void hle_GlobalFree(CPU* c) { if (ARG(0)) guest_free(ARG(0)); c->eax = 0; }
static void hle_GlobalLock(CPU* c) { c->eax = ARG(0); }
static void hle_GlobalUnlock(CPU* c) { c->eax = 1; }
static void hle_LocalFree(CPU* c) { if (ARG(0)) guest_free(ARG(0)); c->eax = 0; }
static void hle_FormatMessageA(CPU* c) { snprintf(GSTR(ARG(4)), ARG(5) ? ARG(5) : 64, "error %u", ARG(1)); c->eax = (uint32_t)strlen(GSTR(ARG(4))); }
static void hle_GetLastError(CPU* c) { c->eax = hle_last_error(); }
static void hle_SetLastError(CPU* c) { hle_set_last_error(ARG(0)); }
static void hle_GetStartupInfoA(CPU* c) {
    uint32_t p = ARG(0);
    memset((void*)(uintptr_t)p, 0, 68);
    H32(p) = 68;
}
static void hle_GetStdHandle(CPU* c) { c->eax = ARG(0) == 0xFFFFFFF6u ? 0x100 : ARG(0) == 0xFFFFFFF5u ? 0x101 : 0x102; }
static void hle_AllocConsole(CPU* c) { c->eax = 1; }
static void hle_FreeConsole(CPU* c) { c->eax = 1; }
static void hle_WriteConsoleOutputCharacterA(CPU* c) { c->eax = ARG(2); }
static void hle_SetConsoleTitleA(CPU* c) { port_note("console title: %s", GSTR(ARG(0))); c->eax = 1; }
static void hle_SetConsoleCursorPosition(CPU* c) { c->eax = 1; }
static void hle_SetConsoleScreenBufferSize(CPU* c) { c->eax = 1; }
static void hle_SetConsoleWindowInfo(CPU* c) { c->eax = 1; }
static void hle_SetConsoleMode(CPU* c) { c->eax = 1; }
static void hle_ReadConsoleInputA(CPU* c) { H32(ARG(2)) = 0; c->eax = 1; }
static void hle_GetNumberFormatA(CPU* c) { snprintf(GSTR(ARG(4)), ARG(5), "%s", GSTR(ARG(1))); c->eax = (uint32_t)strlen(GSTR(ARG(4))); }
static void hle_GetDateFormatA(CPU* c) { snprintf(GSTR(ARG(5)), ARG(6), "2026-11-16"); c->eax = 10; }
static void hle_GetTimeFormatA(CPU* c) { snprintf(GSTR(ARG(5)), ARG(6), "12:00:00"); c->eax = 8; }
static void hle_GetLocaleInfoA(CPU* c) { if (ARG(2)) { snprintf(GSTR(ARG(2)), ARG(3), "en-US"); c->eax = 6; } else c->eax = 6; }

/* ---- interlocked ---- */

static void hle_InterlockedExchange(CPU* c) {
    volatile uint32_t* p = (volatile uint32_t*)(uintptr_t)ARG(0);
    uint32_t old = *p; *p = ARG(1); c->eax = old;
}
static void hle_InterlockedCompareExchange(CPU* c) {
    volatile uint32_t* p = (volatile uint32_t*)(uintptr_t)ARG(0);
    uint32_t old = *p;
    if (old == ARG(2)) *p = ARG(1);
    c->eax = old;
}
static void hle_InterlockedIncrement(CPU* c) { volatile uint32_t* p = (volatile uint32_t*)(uintptr_t)ARG(0); c->eax = ++*p; }
static void hle_InterlockedDecrement(CPU* c) { volatile uint32_t* p = (volatile uint32_t*)(uintptr_t)ARG(0); c->eax = --*p; }

/* ---- critical sections ---- */

static void hle_InitializeCriticalSection(CPU* c) {
    rt_mutex_init_recursive((rt_mutex_t*)(uintptr_t)ARG(0));
}
static void hle_EnterCriticalSection(CPU* c) { rt_mutex_lock((rt_mutex_t*)(uintptr_t)ARG(0)); }
static void hle_LeaveCriticalSection(CPU* c) { rt_mutex_unlock((rt_mutex_t*)(uintptr_t)ARG(0)); }
static void hle_DeleteCriticalSection(CPU* c) { rt_mutex_destroy((rt_mutex_t*)(uintptr_t)ARG(0)); }

/* ---- events / mutexes / waits ---- */

static void hle_CreateEventA(CPU* c) {
    uint32_t h = handle_new(2);
    if (!h) { hle_set_last_error(4); c->eax = 0; return; }   /* CreateEvent fails with NULL */
    handles[h].signaled = ARG(3) ? 1 : 0;
    c->eax = h;
}
static void hle_OpenEventA(CPU* c) { c->eax = 0; }
static void hle_SetEvent(CPU* c) {
    Handle* h = handle_get(ARG(0));
    if (h) { h->signaled = 1; rt_cond_broadcast(&h->cv); }
    c->eax = 1;
}
/* The client asks for its command line before anything else and refuses to run without "+sessionId" in it. */
extern uint32_t g_cmdline_a, g_cmdline_w;
static void hle_GetCommandLineA(CPU* c) { c->eax = g_cmdline_a; }
static void hle_GetCommandLineW(CPU* c) { c->eax = g_cmdline_w; }

static void hle_CreateMutexA(CPU* c) { c->eax = handle_new(3); }
static void hle_ReleaseMutex(CPU* c) { c->eax = 1; }
static void hle_ReleaseSemaphore(CPU* c) { if (ARG(2)) H32(ARG(2)) = 0; c->eax = 1; }
static void hle_WaitForSingleObject(CPU* c) {
    Handle* h = handle_get(ARG(0));
    uint32_t ms = ARG(1);
    if (!h) { c->eax = 0; return; }
    if (h->kind == 2) {
        if (!h->signaled) {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += ms == 0xFFFFFFFFu ? 1 : ms / 1000;
            rt_mutex_lock(&h->mtx);
            if (!h->signaled) rt_cond_timedwait(&h->cv, &h->mtx, &ts);
            rt_mutex_unlock(&h->mtx);
        }
        c->eax = h->signaled ? 0 : 258;
        return;
    }
    c->eax = 0;
}

/* ---- threads ---- */

typedef struct { uint32_t start, param, handle; } ThreadStart;
static ThreadStart thread_starts[16];
static int thread_start_n;

static void* thread_trampoline(void* arg) {
    ThreadStart* ts = arg;
    CPU c;
    memset(&c, 0, sizeof c);
    /* Each thread gets its own TEB so fs:[0x18] and the TLS array are private. */
    uint32_t teb = guest_alloc(0x20000, 0x10000);
    memset((void*)(uintptr_t)teb, 0, 0x20000);
    uint32_t stack = guest_alloc(GUEST_STACK_SIZE, 0x1000);
    uint32_t* t = (uint32_t*)(uintptr_t)teb;
    t[0x00 / 4] = 0xFFFFFFFFu;
    t[0x04 / 4] = stack + GUEST_STACK_SIZE;
    t[0x08 / 4] = stack;
    t[0x18 / 4] = teb;
    t[0x20 / 4] = 0x1234;
    t[0x24 / 4] = (uint32_t)(0x1000 + thread_start_n);
    t[0x2C / 4] = guest_alloc(0x100, 16);
    t[0x30 / 4] = GUEST_PEB;
    for (int i = 0; i < 8; i++) H32(t[0x2C / 4] + 4 * i) = guest_alloc(0x1000, 16);
    c.fs_base = teb;
    c.esp = stack + GUEST_STACK_SIZE - 0x1000;
    c.fcw = 0x027F;
    { uint32_t v = SENTINEL_BASE; c.esp -= 4; H32(c.esp) = v; }
    port_note("thread %u: calling start routine %08x(%08x)", ts->handle, ts->start, ts->param);
    guest_call(&c, ts->start, 1, ts->param);
    port_note("thread %u: start routine returned %08x", ts->handle, c.eax);
    return 0;
}

static void hle_CreateThread(CPU* c) {
    uint32_t h = next_thread_handle();
    ThreadStart* ts = &thread_starts[thread_start_n++ & 15];
    ts->start = ARG(2);
    ts->param = ARG(3);
    ts->handle = h;
    port_note("CreateThread(start=%08x, param=%08x) = handle %u", ts->start, ts->param, h);
#if RT_HAS_THREADS
    pthread_t th;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 64u << 20);
    pthread_create(&th, &attr, thread_trampoline, ts);
    pthread_detach(th);
#else
    port_note("CreateThread: start routine %08x not run (single-threaded wasm host)", ts->start);
#endif
    if (ARG(5)) H32(ARG(5)) = h;
    c->eax = h;
}

/* ---- strings ---- */

static void hle_lstrlenW(CPU* c) { uint32_t n = 0; while (GWSTR(ARG(0))[n]) n++; c->eax = n; }
static void hle_lstrlenA(CPU* c) { c->eax = (uint32_t)strlen(GSTR(ARG(0))); }
/* Decodes the caller's bytes into UTF-16. Code page 65001 (the client also passes 0xFDE9, its internal alias) is
 * decoded as UTF-8; every other page stays a byte->wchar map, which is exact for the ASCII paths this client uses.
 * A negative cbMultiByte means "stop at the NUL"; an explicit count converts exactly that many bytes, embedded NULs
 * included, which is what Windows does and what callers that pass a length rely on. */
static uint32_t mb_to_w(uint32_t cp, const char* s, int cb, uint16_t* out, uint32_t cap) {
    int utf8 = (cp == 65001u || cp == 0xFDE9u);
    uint32_t n = 0, i = 0;
    for (;;) {
        uint32_t v;
        int extra;
        unsigned char b0;
        if (cb < 0) { if (!s[i]) break; } else if ((int)i >= cb) break;
        b0 = (unsigned char)s[i];
        if (!utf8 || b0 < 0x80u) { v = b0; extra = 0; }
        else if ((b0 & 0xE0u) == 0xC0u) { v = b0 & 0x1Fu; extra = 1; }
        else if ((b0 & 0xF0u) == 0xE0u) { v = b0 & 0x0Fu; extra = 2; }
        else if ((b0 & 0xF8u) == 0xF0u) { v = b0 & 0x07u; extra = 3; }
        else { v = 0xFFFDu; extra = 0; }
        i++;
        while (extra-- > 0) {
            unsigned char bx;
            if (cb < 0 ? !s[i] : ((int)i >= cb)) break;
            bx = (unsigned char)s[i];
            if ((bx & 0xC0u) != 0x80u) break;
            v = (v << 6) | (bx & 0x3Fu);
            i++;
        }
        if (v > 0xFFFFu) {
            v -= 0x10000u;
            if (n + 1 < cap) { out[n] = (uint16_t)(0xD800u + (v >> 10)); out[n + 1] = (uint16_t)(0xDC00u + (v & 0x3FFu)); }
            n += 2;
        } else {
            if (n < cap) out[n] = (uint16_t)v;
            n++;
        }
    }
    return n;
}
/* The inverse. Same rules: 65001 encodes UTF-8, an explicit count reads exactly that many units. */
static uint32_t w_to_mb(uint32_t cp, const uint16_t* w, int n, char* out, uint32_t cap) {
    int utf8 = (cp == 65001u || cp == 0xFDE9u);
    uint32_t o = 0;
    int i = 0;
    for (;;) {
        uint32_t v;
        if (n < 0) { if (!w[i]) break; } else if (i >= n) break;
        v = w[i++];
        if (utf8 && v >= 0xD800u && v < 0xDC00u && (n < 0 ? w[i] != 0 : i < n) && w[i] >= 0xDC00u && w[i] < 0xE000u) {
            v = 0x10000u + (((v - 0xD800u) << 10) | (w[i] - 0xDC00u));
            i++;
        }
        if (!utf8) { if (o < cap) out[o] = (char)(v & 0xFFu); o++; }
        else if (v < 0x80u) { if (o < cap) out[o] = (char)v; o++; }
        else if (v < 0x800u) { if (o + 1 < cap) { out[o] = (char)(0xC0u | (v >> 6)); out[o + 1] = (char)(0x80u | (v & 0x3Fu)); } o += 2; }
        else if (v < 0x10000u) { if (o + 2 < cap) { out[o] = (char)(0xE0u | (v >> 12)); out[o + 1] = (char)(0x80u | ((v >> 6) & 0x3Fu)); out[o + 2] = (char)(0x80u | (v & 0x3Fu)); } o += 3; }
        else { if (o + 3 < cap) { out[o] = (char)(0xF0u | (v >> 18)); out[o + 1] = (char)(0x80u | ((v >> 12) & 0x3Fu)); out[o + 2] = (char)(0x80u | ((v >> 6) & 0x3Fu)); out[o + 3] = (char)(0x80u | (v & 0x3Fu)); } o += 4; }
    }
    return o;
}
/* BOOL MultiByteToWideChar(UINT CodePage, DWORD flags, LPCSTR src, int cbMultiByte, LPWSTR dst, int cchWideChar)
 *
 * cchWideChar is a hard cap: the client passes small stack buffers and asks for a 64-byte prefix of a long path, so
 * writing the whole string overran the next heap block and broke the allocator chain. 0 means "tell me the size". */
static void hle_MultiByteToWideChar(CPU* c) {
    uint32_t cp = ARG(0);
    const char* s = GSTR(ARG(2));
    int cb = (int)ARG(3);
    uint32_t dst = ARG(4);
    int cch = (int)ARG(5);
    static uint16_t tmp[4096];
    uint32_t len = mb_to_w(cp, s, cb, tmp, 4096);
    int term = (cb < 0) || ((int)len < cb && s[len] == 0);
    if (!dst || cch <= 0) { c->eax = len + (uint32_t)term; return; }
    if ((int)(len + (uint32_t)term) > cch) {
        /* Real Windows fills as much of the caller's buffer as fits and then reports ERROR_INSUFFICIENT_BUFFER.
           The client depends on that partial copy: it probes the size, converts with -1 into a buffer one short,
           and uses the buffer regardless of the return value. Returning without writing left the path all-NUL,
           so every VFS lookup missed and the client never opened a file. */
        uint32_t n = (uint32_t)cch < len ? (uint32_t)cch : len;
        for (uint32_t q = 0; q < n; q++) GWSTR(dst)[q] = tmp[q];
        hle_set_last_error(122);
        c->eax = 0;
        return;
    }
    for (uint32_t q = 0; q < len; q++) GWSTR(dst)[q] = tmp[q];
    if (term) GWSTR(dst)[len] = 0;
    c->eax = len + (uint32_t)term;
}
/* int WideCharToMultiByte(UINT cp, DWORD flags, LPCWSTR src, int cchWideChar, LPSTR dst, int cbMultiByte,
 *                         LPCSTR def, LPBOOL used) */
static void hle_WideCharToMultiByte(CPU* c) {
    uint32_t cp = ARG(0);
    const uint16_t* w = GWSTR(ARG(2));
    int n = (int)ARG(3);
    uint32_t dst = ARG(4);
    int cb = (int)ARG(5);                 /* cbMultiByte. ARG(6) is lpDefaultChar (NULL): reading it made every call a
                                             size query, so FUN_00859b0a's names came back as all-NUL buffers */
    static char tmp[4096];
    uint32_t len = w_to_mb(cp, w, n, tmp, 4096);
    int term = (n < 0) || ((int)len < n && w[len] == 0);
    if (!dst || cb <= 0) { c->eax = len + (uint32_t)term; return; }
    if ((int)(len + (uint32_t)term) > cb) {
        /* Same contract as MultiByteToWideChar: truncate into what fits, then ERROR_INSUFFICIENT_BUFFER. */
        uint32_t kk = (uint32_t)cb < len ? (uint32_t)cb : len;
        for (uint32_t q = 0; q < kk; q++) GSTR(dst)[q] = tmp[q];
        hle_set_last_error(122);
        c->eax = 0;
        return;
    }
    for (uint32_t q = 0; q < len; q++) GSTR(dst)[q] = tmp[q];
    if (term) GSTR(dst)[len] = 0;
    c->eax = len + (uint32_t)term;
}
static void hle_SystemTimeToTzSpecificLocalTime(CPU* c) {
    uint32_t in = ARG(1), out = ARG(2);
    for (int i = 0; i < 8; i++) *(uint16_t*)(uintptr_t)(out + 2 * i) = *(uint16_t*)(uintptr_t)(in + 2 * i);
    c->eax = 1;
}
static void hle_FileTimeToSystemTime(CPU* c) {
    uint64_t ft = *(uint64_t*)(uintptr_t)ARG(0);
    uint32_t out = ARG(1);
    time_t t = (time_t)(ft / 10000000ull) - 11644473600ull;
    struct tm* g = gmtime(&t);
    if (g) {
        *(uint16_t*)(uintptr_t)(out + 0) = (uint16_t)(g->tm_year + 1900);
        *(uint16_t*)(uintptr_t)(out + 2) = (uint16_t)(g->tm_mon + 1);
        *(uint16_t*)(uintptr_t)(out + 6) = (uint16_t)g->tm_mday;
        *(uint16_t*)(uintptr_t)(out + 8) = (uint16_t)g->tm_hour;
        *(uint16_t*)(uintptr_t)(out + 10) = (uint16_t)g->tm_min;
        *(uint16_t*)(uintptr_t)(out + 12) = (uint16_t)g->tm_sec;
    }
    c->eax = 1;
}

static const Hle k32[] = {
    { "KERNEL32.dll", "CreateFileA", 7, hle_CreateFileA },
    { "KERNEL32.dll", "CreateFileW", 7, hle_CreateFileW },
    { "KERNEL32.dll", "ReadFile", 5, hle_ReadFile },
    { "KERNEL32.dll", "WriteFile", 5, hle_WriteFile },
    { "KERNEL32.dll", "SetFilePointer", 4, hle_SetFilePointer },
    { "KERNEL32.dll", "GetFileSize", 2, hle_GetFileSize },
    { "KERNEL32.dll", "GetOverlappedResult", 4, hle_GetOverlappedResult },
    { "KERNEL32.dll", "CloseHandle", 1, hle_CloseHandle },
    { "KERNEL32.dll", "GetFullPathNameA", 4, hle_GetFullPathNameA },
    { "KERNEL32.dll", "GetCurrentDirectoryA", 2, hle_GetCurrentDirectoryA },
    { "KERNEL32.dll", "GetCurrentDirectoryW", 2, hle_GetCurrentDirectoryW },
    { "KERNEL32.dll", "GetModuleFileNameA", 3, hle_GetModuleFileNameA },
    { "KERNEL32.dll", "CreateDirectoryW", 2, hle_CreateDirectoryW },
    { "KERNEL32.dll", "DeleteFileW", 1, hle_DeleteFileW },
    { "KERNEL32.dll", "MoveFileW", 2, hle_MoveFileW },
    { "KERNEL32.dll", "CopyFileW", 3, hle_CopyFileW },
    { "KERNEL32.dll", "GetDiskFreeSpaceExA", 4, hle_GetDiskFreeSpaceExA },
    { "KERNEL32.dll", "FindFirstFileA", 2, hle_FindFirstFileA },
    { "KERNEL32.dll", "FindFirstFileW", 2, hle_FindFirstFileW },
    { "KERNEL32.dll", "FindNextFileA", 2, hle_FindNextFileA },
    { "KERNEL32.dll", "FindNextFileW", 2, hle_FindNextFileW },
    { "KERNEL32.dll", "FindClose", 1, hle_FindClose },
    { "KERNEL32.dll", "FindFirstChangeNotificationA", 3, hle_FindFirstChangeNotificationA },
    { "KERNEL32.dll", "FindNextChangeNotification", 1, hle_FindNextChangeNotification },
    { "KERNEL32.dll", "FindCloseChangeNotification", 1, hle_FindCloseChangeNotification },
    { "KERNEL32.dll", "LoadLibraryA", 1, hle_LoadLibraryA },
    { "KERNEL32.dll", "LoadLibraryExA", 3, hle_LoadLibraryExA },
    { "KERNEL32.dll", "GetProcAddress", 2, hle_GetProcAddress },
    { "KERNEL32.dll", "GetModuleHandleA", 1, hle_GetModuleHandleA },
    { "KERNEL32.dll", "GetCommandLineA", 0, hle_GetCommandLineA },
    { "KERNEL32.dll", "GetCommandLineW", 0, hle_GetCommandLineW },
    { "KERNEL32.dll", "FreeLibrary", 1, hle_FreeLibrary },
    { "KERNEL32.dll", "GetCurrentProcess", 0, hle_GetCurrentProcess },
    { "KERNEL32.dll", "GetCurrentProcessId", 0, hle_GetCurrentProcessId },
    { "KERNEL32.dll", "GetCurrentThread", 0, hle_GetCurrentThread },
    { "KERNEL32.dll", "GetCurrentThreadId", 0, hle_GetCurrentThreadId },
    { "KERNEL32.dll", "GetTickCount", 0, hle_GetTickCount },
    { "KERNEL32.dll", "GetTickCount64", 0, hle_GetTickCount64 },
    { "KERNEL32.dll", "QueryPerformanceFrequency", 1, hle_QueryPerformanceFrequency },
    { "KERNEL32.dll", "QueryPerformanceCounter", 1, hle_QueryPerformanceCounter },
    { "KERNEL32.dll", "Sleep", 1, hle_Sleep },
    { "KERNEL32.dll", "GetSystemTimeAsFileTime", 1, hle_GetSystemTimeAsFileTime },
    { "KERNEL32.dll", "GetProcessTimes", 5, hle_GetProcessTimes },
    { "KERNEL32.dll", "GetThreadTimes", 5, hle_GetThreadTimes },
    { "KERNEL32.dll", "GetExitCodeProcess", 2, hle_GetExitCodeProcess },
    { "KERNEL32.dll", "GetExitCodeThread", 2, hle_GetExitCodeThread },
    { "KERNEL32.dll", "TerminateThread", 2, hle_TerminateThread },
    { "KERNEL32.dll", "TerminateProcess", 2, hle_TerminateProcess },
    { "KERNEL32.dll", "SetThreadPriority", 2, hle_SetThreadPriority },
    { "KERNEL32.dll", "SetPriorityClass", 2, hle_SetPriorityClass },
    { "KERNEL32.dll", "SetProcessWorkingSetSize", 3, hle_SetProcessWorkingSetSize },
    { "KERNEL32.dll", "IsDebuggerPresent", 0, hle_IsDebuggerPresent },
    { "KERNEL32.dll", "OutputDebugStringA", 1, hle_OutputDebugStringA },
    { "KERNEL32.dll", "SetUnhandledExceptionFilter", 1, hle_SetUnhandledExceptionFilter },
    { "KERNEL32.dll", "UnhandledExceptionFilter", 1, hle_UnhandledExceptionFilter },
    { "KERNEL32.dll", "SetConsoleCtrlHandler", 2, hle_SetConsoleCtrlHandler },
    { "KERNEL32.dll", "GetVersionExA", 1, hle_GetVersionExA },
    { "KERNEL32.dll", "GetComputerNameA", 2, hle_GetComputerNameA },
    { "KERNEL32.dll", "GlobalMemoryStatus", 1, hle_GlobalMemoryStatus },
    { "KERNEL32.dll", "GlobalAlloc", 2, hle_GlobalAlloc },
    { "KERNEL32.dll", "GlobalFree", 1, hle_GlobalFree },
    { "KERNEL32.dll", "GlobalLock", 1, hle_GlobalLock },
    { "KERNEL32.dll", "GlobalUnlock", 1, hle_GlobalUnlock },
    { "KERNEL32.dll", "LocalFree", 1, hle_LocalFree },
    { "KERNEL32.dll", "FormatMessageA", 7, hle_FormatMessageA },
    { "KERNEL32.dll", "GetLastError", 0, hle_GetLastError },
    { "KERNEL32.dll", "SetLastError", 1, hle_SetLastError },
    { "KERNEL32.dll", "GetStartupInfoA", 1, hle_GetStartupInfoA },
    { "KERNEL32.dll", "GetStdHandle", 1, hle_GetStdHandle },
    { "KERNEL32.dll", "AllocConsole", 0, hle_AllocConsole },
    { "KERNEL32.dll", "FreeConsole", 0, hle_FreeConsole },
    { "KERNEL32.dll", "WriteConsoleOutputCharacterA", 5, hle_WriteConsoleOutputCharacterA },
    { "KERNEL32.dll", "SetConsoleTitleA", 1, hle_SetConsoleTitleA },
    { "KERNEL32.dll", "SetConsoleCursorPosition", 2, hle_SetConsoleCursorPosition },
    { "KERNEL32.dll", "SetConsoleScreenBufferSize", 2, hle_SetConsoleScreenBufferSize },
    { "KERNEL32.dll", "SetConsoleWindowInfo", 3, hle_SetConsoleWindowInfo },
    { "KERNEL32.dll", "SetConsoleMode", 2, hle_SetConsoleMode },
    { "KERNEL32.dll", "ReadConsoleInputA", 3, hle_ReadConsoleInputA },
    { "KERNEL32.dll", "GetNumberFormatA", 6, hle_GetNumberFormatA },
    { "KERNEL32.dll", "GetDateFormatA", 6, hle_GetDateFormatA },
    { "KERNEL32.dll", "GetTimeFormatA", 6, hle_GetTimeFormatA },
    { "KERNEL32.dll", "GetLocaleInfoA", 4, hle_GetLocaleInfoA },
    { "KERNEL32.dll", "InterlockedExchange", 2, hle_InterlockedExchange },
    { "KERNEL32.dll", "InterlockedCompareExchange", 3, hle_InterlockedCompareExchange },
    { "KERNEL32.dll", "InterlockedIncrement", 1, hle_InterlockedIncrement },
    { "KERNEL32.dll", "InterlockedDecrement", 1, hle_InterlockedDecrement },
    { "KERNEL32.dll", "InitializeCriticalSection", 1, hle_InitializeCriticalSection },
    { "KERNEL32.dll", "EnterCriticalSection", 1, hle_EnterCriticalSection },
    { "KERNEL32.dll", "LeaveCriticalSection", 1, hle_LeaveCriticalSection },
    { "KERNEL32.dll", "DeleteCriticalSection", 1, hle_DeleteCriticalSection },
    { "KERNEL32.dll", "CreateEventA", 4, hle_CreateEventA },
    { "KERNEL32.dll", "OpenEventA", 3, hle_OpenEventA },
    { "KERNEL32.dll", "SetEvent", 1, hle_SetEvent },
    { "KERNEL32.dll", "CreateMutexA", 3, hle_CreateMutexA },
    { "KERNEL32.dll", "ReleaseMutex", 1, hle_ReleaseMutex },
    { "KERNEL32.dll", "ReleaseSemaphore", 3, hle_ReleaseSemaphore },
    { "KERNEL32.dll", "WaitForSingleObject", 2, hle_WaitForSingleObject },
    { "KERNEL32.dll", "CreateThread", 6, hle_CreateThread },
    { "KERNEL32.dll", "lstrlenW", 1, hle_lstrlenW },
    { "KERNEL32.dll", "lstrlenA", 1, hle_lstrlenA },
    { "KERNEL32.dll", "MultiByteToWideChar", 6, hle_MultiByteToWideChar },
    { "KERNEL32.dll", "WideCharToMultiByte", 8, hle_WideCharToMultiByte },
    { "KERNEL32.dll", "SystemTimeToTzSpecificLocalTime", 3, hle_SystemTimeToTzSpecificLocalTime },
    { "KERNEL32.dll", "FileTimeToSystemTime", 2, hle_FileTimeToSystemTime },
};

void hle_kernel32_register(void) { hle_register(k32, (int)(sizeof k32 / sizeof k32[0])); }
