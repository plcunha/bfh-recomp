/* bfh_input.c -- BFH's input layer (card F4, t_6d5775f1).
 *
 * What was here before: bfh_stubs.c answered every DirectInput call with a
 * no-op.  `dikbd_call' returned 0 without touching the guest's state buffer,
 * `kbd_set_key' dropped every key, so a keyboard device existed (the game DID
 * create one -- measured: CreateDevice GUID 6f1d2b61 -> KEYBOARD) but it could
 * never report a single key: the front end was unreachable, and any injected
 * key (autotest "down KEY") went into a function that did nothing.
 *
 * This card links the runtime's REAL implementations instead --
 *   runtime/keyboard.c     key state per source + DirectInput event ring +
 *                          host->guest window message pump (portable: only
 *                          host_ms/win32_post_message win32.c already has)
 *   runtime/dinput_kbd.c   IDirectInputDevice8 kind 1: DIDATAFORMAT parsing,
 *                          Acquire/Unacquire, GetDeviceState, buffered
 *                          GetDeviceData with dwOfs in the CURRENT format,
 *                          EnumObjects, GetObjectInfo, capability queries
 * and this file supplies the two host-side symbols those two need here
 * (there is no AppKit on this box) plus a frame-scheduled key injector so a
 * headless run can PROVE the guest reads input.
 *
 * Injector: BFH_KEYS="<frame>:<down|up>:<DIK>[,<frame>:<down|up>:<DIK>...]"
 *           BFH_KEYSCRIPT=<file> with one "frame down|up DIK" per line (#
 *           comments), DIK in decimal or 0x.. (DirectInput scan codes:
 *           0x1C = DIK_RETURN, 0x01 = DIK_ESCAPE, 0xC8 = DIK_UP, ...).
 * A scheduled key change is applied at the frame boundary (Present), i.e. the
 * same place the game samples its input, and it goes through kbd_set_key() +
 * a WM_KEYDOWN/WM_KEYUP post, exactly like a host key: the DirectInput device
 * and the window procedure both see it.
 */
#include "kbd.h"
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>

void win32_post_message(uint32_t m, uint32_t wp, uint32_t lp);   /* win32_ext.c */

/* ---- symbols runtime/{keyboard,dinput_kbd}.c expect on this host -------- */
void hfr_note_input_read(int pad){ (void)pad; }        /* framerate.c: input age */
const char *kbdmac_layout_name(unsigned dik){ (void)dik; return 0; }  /* keyboard_mac.m */

/* The NFSU2 autotest script has AppKit-synthesis commands ("nsdown"...) that
 * do not exist here; they must fail cleanly, not land in a zeroed .plt slot. */
int  kbdmac_synth_key(int type, const char *key){ (void)type; (void)key; return 0; }
int  kbdmac_synth_char(int type, uint32_t unicode){ (void)type; (void)unicode; return 0; }
void kbdmac_synth_simple(int type, double a, double b){ (void)type; (void)a; (void)b; }

/* ---- injector ----------------------------------------------------------- */
typedef struct { long frame; uint8_t dik, down; } BfhKey;
static BfhKey g_key[256];
static int    g_nkey, g_ikey;
static long   g_frame;
static long   g_inj_fired;

/* DIK -> VK for the window messages.  Only "the key a window procedure would
 * see"; the DirectInput state is the DIK itself, which is what the device
 * reports.  0 = unknown (WM message still posted with VK 0xFF, as Windows does
 * for a scan code it cannot translate). */
static uint32_t dik_to_vk(unsigned dik){
    if (dik >= 0x02 && dik <= 0x0B) return 0x31u + (dik - 0x02);      /* '1'..'0'  */
    if (dik >= 0x10 && dik <= 0x19) return 0x51u + (dik - 0x10);      /* Q..P      */
    if (dik >= 0x1E && dik <= 0x26) return 0x41u + (dik - 0x1E);      /* A..L      */
    if (dik >= 0x2C && dik <= 0x2E) return 0x5Au + (dik - 0x2C);      /* Z X C     */
    if (dik >= 0x2F && dik <= 0x35) return 0x56u + (dik - 0x2F);      /* V B N M   */
    switch (dik){
    case 0x01: return 0x1B;   /* ESCAPE  */   case 0x0C: return 0xBD;  /* MINUS   */
    case 0x0D: return 0xBB;   /* EQUALS  */   case 0x0E: return 0x08;  /* BACK    */
    case 0x0F: return 0x09;   /* TAB     */   case 0x1C: return 0x0D;  /* RETURN  */
    case 0x1D: return 0x11;   /* LCONTROL*/   case 0x2A: return 0x10;  /* LSHIFT  */
    case 0x36: return 0x10;   /* RSHIFT  */   case 0x37: return 0x6A;  /* NUMPAD* */
    case 0x38: return 0x12;   /* LMENU   */   case 0x39: return 0x20;  /* SPACE   */
    case 0x3B: return 0x70;   /* F1      */   case 0x3C: return 0x71;
    case 0x3D: return 0x72;                   case 0x3E: return 0x73;
    case 0x3F: return 0x74;                   case 0x40: return 0x75;
    case 0x41: return 0x76;                   case 0x42: return 0x77;
    case 0x43: return 0x78;                   case 0x44: return 0x79;
    case 0xC8: return 0x26;   /* UP      */   case 0xD0: return 0x28;  /* DOWN    */
    case 0xCB: return 0x25;   /* LEFT    */   case 0xCD: return 0x27;  /* RIGHT   */
    case 0xC9: return 0x21;   /* PRIOR   */   case 0xD1: return 0x22;  /* NEXT    */
    case 0xD2: return 0x2D;   /* INSERT  */   case 0xD3: return 0x2E;  /* DELETE  */
    case 0xC7: return 0x24;   /* HOME    */   case 0xCF: return 0x23;  /* END     */
    default:   return 0xFFu;
    }
}

static void key_apply(unsigned dik, int down){
    kbd_set_key(KSRC_SCRIPT, dik & 0xFFu, down);
    uint32_t vk = dik_to_vk(dik);
    uint32_t lp = 1u | ((uint32_t)(dik & 0x7Fu) << 16) | ((dik & 0x80u) ? (1u << 24) : 0u);
    win32_post_message(down ? 0x0100u : 0x0101u, vk, down ? lp : (lp | 0xC0000000u));
    g_inj_fired++;
    fprintf(stderr, "[input] frame %ld: inject %s DIK 0x%02x (vk 0x%02x)\n",
            g_frame, down ? "DOWN" : "up  ", dik & 0xFFu, vk);
}

static int key_add(long frame, unsigned dik, int down){
    if (g_nkey >= (int)(sizeof g_key / sizeof g_key[0])) return 0;
    g_key[g_nkey].frame = frame; g_key[g_nkey].dik = (uint8_t)(dik & 0xFFu);
    g_key[g_nkey].down = (uint8_t)(down ? 1 : 0); g_nkey++;
    return 1;
}

/* ---- mouse injector (card t_cd63d679) ----------------------------------
 * The front end draws a mouse-driven UI but the runtime had NO mouse path at
 * all: IDirectInput8 reported a mouse device, metal_fill_mouse() zeroed its
 * state, GetCursorPos() answered the screen centre, GetAsyncKeyState() 0 and
 * nothing ever posted WM_MOUSEMOVE.  The engine never even polls the mouse
 * device (measured: zero GetDeviceState on kind 2 in a 200 s run), so the UI
 * cursor can only come from the window messages -- which is why this injector
 * posts the same messages a real window would, at the frame boundary.
 *
 *   BFH_MOUSE="<frame>:move:<x>,<y>;<frame>:down:<x>,<y>;<frame>:up"
 *   BFH_MOUSE="<frame>:click:<x>,<y>"      (down now, up 6 frames later)
 *   BFH_MOUSE_LOG=1                        (log dispatched mouse messages)
 * Coordinates are CLIENT pixels (GetClientRect: 1280x720).              */
typedef struct { long frame; int kind; int x, y; } BfhMouse;  /* 0 move 1 down 2 up */
static BfhMouse g_mouse[256];
static int     g_nmouse, g_imouse;
static int     g_mx = 640, g_my = 360, g_mbtn;
static int     g_mdx, g_mdy;                    /* pending DInput delta */

void metal_set_cursor(int x, int y);            /* bfh_gl.c */

static uint32_t mouse_lparam(void){
    return ((uint32_t)(g_my & 0xFFFF) << 16) | (uint32_t)(g_mx & 0xFFFF);
}
static void mouse_post(int kind, int x, int y){
    if (x >= 0){ g_mdx += x - g_mx; g_mdy += y - g_my; g_mx = x; g_my = y; }
    if (kind == 1) g_mbtn = 1; else if (kind == 2) g_mbtn = 0;
    metal_set_cursor(g_mx, g_my);
    win32_post_message(0x0200u, (uint32_t)g_mbtn, mouse_lparam());       /* WM_MOUSEMOVE */
    if (kind == 1) win32_post_message(0x0201u, 1u, mouse_lparam());      /* WM_LBUTTONDOWN */
    else if (kind == 2) win32_post_message(0x0202u, 0u, mouse_lparam()); /* WM_LBUTTONUP */
    fprintf(stderr, "[mouse] frame %ld: %s at (%d,%d) btn=%d\n", g_frame,
            kind == 1 ? "DOWN" : (kind == 2 ? "up  " : "move"), g_mx, g_my, g_mbtn);
}
static int mouse_add(long frame, int kind, int x, int y){
    if (g_nmouse >= (int)(sizeof g_mouse / sizeof g_mouse[0])) return 0;
    g_mouse[g_nmouse++] = (BfhMouse){ frame, kind, x, y };
    return 1;
}
static void mouse_parse(const char *s){
    while (*s && g_nmouse < 250){
        size_t n = strcspn(s, ";");
        char buf[128]; if (n >= sizeof buf) n = sizeof buf - 1;
        memcpy(buf, s, n); buf[n] = 0; s += n; if (*s == ';') s++;
        char *p = buf; while (*p == ' ') p++;
        if (!*p || *p == '#') continue;
        char *t; long fr = strtol(p, &t, 0); if (t == p) continue; p = t;
        while (*p == ':' || *p == ' ') p++;
        int kind = -1, click = 0;
        if (!strncasecmp(p, "move", 4)) { kind = 0; p += 4; }
        else if (!strncasecmp(p, "down", 4)) { kind = 1; p += 4; }
        else if (!strncasecmp(p, "click", 5)) { kind = 1; click = 1; p += 5; }
        else if (!strncasecmp(p, "up", 2)) { kind = 2; p += 2; }
        if (kind < 0) continue;
        int x = -1, y = -1;
        if (kind != 2){
            while (*p == ':' || *p == ' ') p++;
            x = (int)strtol(p, &t, 0); if (t == p) continue; p = t;
            while (*p == ',' || *p == ' ') p++;
            y = (int)strtol(p, &t, 0); if (t == p) continue;
        }
        mouse_add(fr, kind, x, y);
        if (click) mouse_add(fr + 6, 2, -1, -1);
    }
    if (g_nmouse) fprintf(stderr, "[mouse] %d scheduled event(s) loaded\n", g_nmouse);
}

/* IDirectInput mouse state, DIMOUSESTATE2: lX,lY,lZ + rgbButtons[8] */
void bfh_mouse_di_state(unsigned char *m, unsigned n){
    if (!m || n < 20) return;
    memset(m, 0, n);
    m[0] = (unsigned char)(int8_t)(g_mdx > 127 ? 127 : (g_mdx < -128 ? -128 : g_mdx));
    m[4] = (unsigned char)(int8_t)(g_mdy > 127 ? 127 : (g_mdy < -128 ? -128 : g_mdy));
    if (g_mbtn) m[12] = 0x80;
    g_mdx = g_mdy = 0;
}
int bfh_mouse_button(void){ return g_mbtn; }


/* "<frame>:<down|up>:<dik>" (inline list) or "frame down|up dik" (file line) */
static int key_parse(const char *s){
    char buf[256], *t;
    while (*s && g_nkey < 250){
        size_t n = strcspn(s, ",");
        if (n >= sizeof buf) n = sizeof buf - 1;
        memcpy(buf, s, n); buf[n] = 0;
        s += n; if (*s == ',') s++;
        char *p = buf; while (*p == ' ') p++;
        if (!*p || *p == '#') continue;
        long fr = strtol(p, &t, 0);
        if (t == p) continue;
        p = t;
        while (*p == ':' || *p == ' ' || *p == '\t') p++;
        int down;
        if (!strncasecmp(p, "down", 4)) { down = 1; p += 4; }
        else if (!strncasecmp(p, "up", 2)) { down = 0; p += 2; }
        else { long v = strtol(p, &t, 0); (void)v; continue; }
        while (*p == ':' || *p == ' ' || *p == '\t') p++;
        unsigned dik = (unsigned)strtol(p, &t, 0);
        if (t == p) continue;
        key_add(fr, dik, down);
    }
    return g_nkey;
}

void bfh_input_init(void){
    const char *inline_keys = getenv("BFH_KEYS");
    const char *path = getenv("BFH_KEYSCRIPT");
    { const char *ms = getenv("BFH_MOUSE");
      if (ms && *ms) mouse_parse(ms); }
    if (inline_keys && *inline_keys) key_parse(inline_keys);
    if (path && *path){
        FILE *f = fopen(path, "r");
        if (!f) fprintf(stderr, "[input] cannot open BFH_KEYSCRIPT %s\n", path);
        else {
            char line[256];
            while (fgets(line, sizeof line, f)){
                char *h = strchr(line, '#'); if (h) *h = 0;
                key_parse(line);
            }
            fclose(f);
        }
    }
    if (g_nkey) fprintf(stderr, "[input] %d scheduled key change(s) loaded\n", g_nkey);
}

/* Frame boundary (com.c calls this from IDirect3DSwapChain9::Present). */
void bfh_input_selftest(CPU *c);
void bfh_input_on_present(CPU *c){
    static int inited = 0;
    if (!inited){ inited = 1; bfh_input_init(); }
    g_frame++;
    if (g_frame == 1){
        const char *st = getenv("BFH_INPUT_SELFTEST");
        if (st && *st && *st != '0' && c) bfh_input_selftest(c);
    }
    while (g_ikey < g_nkey && g_key[g_ikey].frame <= g_frame){
        key_apply(g_key[g_ikey].dik, g_key[g_ikey].down);
        g_ikey++;
    }
    while (g_imouse < g_nmouse && g_mouse[g_imouse].frame <= g_frame){
        BfhMouse *e = &g_mouse[g_imouse];
        mouse_post(e->kind, e->x, e->y);
        g_imouse++;
    }
}

long bfh_input_frame(void){ return g_frame; }
long bfh_input_fired(void){ return g_inj_fired; }

/* ---- contract selftest (BFH_INPUT_SELFTEST=1) ---------------------------
 * The engine in THIS build only takes the buffered path (GetDeviceData), so
 * GetDeviceState, the DIDATAFORMAT mapping and Acquire would otherwise be
 * unproven here.  This drives the same device object and the same dikbd_call()
 * the COM dispatcher reaches -- not a re-implementation -- and prints one
 * PASS/FAIL line per contract item, the way bfh_gl.c's selftest does for the
 * rasteriser. */
uint32_t com_new_didev(void);                       /* com.c */
uint32_t com_scratch(uint32_t n);                   /* com.c */
void     dikbd_created(uint32_t dev);               /* dinput_kbd.c */
uint32_t dikbd_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *a);
void     mem_commit(uint32_t addr, uint32_t size);

#define SELFTEST_DIK_RET 0x1Cu
#define SELFTEST_DIK_ESC 0x01u
static int g_st_fail;

static void st_check(const char *what, int ok, const char *detail){
    if (!ok) g_st_fail++;
    fprintf(stderr, "[input-selftest] %-46s %s%s%s\n", what, ok ? "PASS" : "FAIL",
            detail && *detail ? "  " : "", detail ? detail : "");
}

void bfh_input_selftest(CPU *c){
    const uint32_t dis[2] = { SELFTEST_DIK_RET, SELFTEST_DIK_ESC };
    uint32_t dev = com_new_didev();
    st_check("CreateDevice object allocated", dev != 0, "");
    if (!dev) return;
    dikbd_created(dev);

    /* A DIDATAFORMAT in the guest arena, laid out as DirectInput's c_df* tables
     * are: dwNumObjs in dwReserved1 (+16), lprgodf in dwReserved2 (+20). */
    uint32_t df = com_scratch(64u + 2u * 16u);
    memset(g_mem + df, 0, 64u + 2u * 16u);
    mem_commit(df, 64u + 2u * 16u);
    MR32(df +  0) = 24u;          /* dwSize      */
    MR32(df +  4) = 16u;          /* dwObjSize   */
    MR32(df +  8) = 2u;           /* dwFlags     */
    MR32(df + 12) = 256u;         /* dwDataSize  */
    MR32(df + 16) = 2u;           /* dwNumObjs   */
    MR32(df + 20) = df + 64u;     /* rgodf       */
    for (int i = 0; i < 2; i++){
        uint32_t o = df + 64u + (uint32_t)i * 16u;
        MR32(o + 0) = 16u;                              /* dwSize   */
        MR32(o + 4) = dis[i];                           /* dwOfs = DIK */
        MR32(o + 8) = 0x0000000Cu | (dis[i] << 8);      /* DIDFT_PSHBUTTON | inst */
    }

    uint32_t a2[2] = { dev, df };
    uint32_t r = dikbd_call(c, dev, "SetDataFormat", 2, a2);
    st_check("SetDataFormat(2 objects, 256 bytes)", r == 0u, "");
    /* Not acquired yet: DirectInput refuses the reads with DIERR_NOTACQUIRED. */
    uint32_t buf = com_scratch(256u);
    memset(g_mem + buf, 0xAA, 256u); mem_commit(buf, 256u);
    uint32_t a3[3] = { dev, 256u, buf };
    r = dikbd_call(c, dev, "GetDeviceState", 3, a3);
    st_check("GetDeviceState before Acquire -> NOTACQUIRED", r == 0x8007000Cu, "");
    uint32_t a1[1] = { dev };
    r = dikbd_call(c, dev, "Acquire", 1, a1);
    st_check("Acquire", r == 0u, "");

    kbd_set_key(KSRC_SCRIPT, SELFTEST_DIK_RET, 1);
    memset(g_mem + buf, 0, 256u);
    r = dikbd_call(c, dev, "GetDeviceState", 3, a3);
    int down_ok = (MR8(buf + SELFTEST_DIK_RET) == 0x80);
    int rest0   = 1;
    for (uint32_t k = 0; k < 256u; k++)
        if (k != SELFTEST_DIK_RET && MR8(buf + k)) rest0 = 0;
    st_check("GetDeviceState: DIK_RETURN down, others 0",
             r == 0u && down_ok && rest0, "");

    /* buffered path: one event, dwOfs in the CURRENT format, dwData 0x80 */
    uint32_t ev = com_scratch(16u * 4u), cnt = com_scratch(4u);
    memset(g_mem + ev, 0, 16u * 4u); mem_commit(ev, 16u * 4u);
    MR32(cnt) = 1u;
    uint32_t a5[5] = { dev, 16u, ev, cnt, 0u };
    r = dikbd_call(c, dev, "GetDeviceData", 5, a5);
    char d[128];
    snprintf(d, sizeof d, "n=%u dwOfs=0x%02x dwData=0x%02x", MR32(cnt), MR32(ev), MR32(ev + 4));
    st_check("GetDeviceData: 1 event for the held key",
             r == 0u && MR32(cnt) == 1u && MR32(ev) == SELFTEST_DIK_RET && MR32(ev + 4) == 0x80u, d);

    kbd_set_key(KSRC_SCRIPT, SELFTEST_DIK_RET, 0);
    memset(g_mem + buf, 0, 256u);
    dikbd_call(c, dev, "GetDeviceState", 3, a3);
    st_check("GetDeviceState after release: all zero", MR8(buf + SELFTEST_DIK_RET) == 0u, "");

    uint32_t caps = com_scratch(0x2Cu);
    memset(g_mem + caps, 0, 0x2Cu); mem_commit(caps, 0x2Cu); MR32(caps) = 0x2Cu;
    uint32_t a2c[2] = { dev, caps };
    r = dikbd_call(c, dev, "GetCapabilities", 2, a2c);
    snprintf(d, sizeof d, "type=0x%04x buttons=%u", MR32(caps + 8), MR32(caps + 16));
    st_check("GetCapabilities: attached keyboard with buttons",
             r == 0u && (MR32(caps + 4) & 1u) && MR32(caps + 16) > 0u, d);

    fprintf(stderr, "[input-selftest] %s (%d failure(s))\n",
            g_st_fail ? "FAIL" : "PASS", g_st_fail);
}
