/* bfh_easyweb.c -- EasyWeb.dll's front-end core, HLE side (card t_b402c487).
 *
 * WHAT THE CLIENT ACTUALLY IMPORTS (measured, not assumed)
 * -------------------------------------------------------
 * RendDX9.dll imports exactly two names from EasyWeb.dll (objdump -p, the
 * "DLL Name: EasyWeb.dll" block: vma 0x46f6b6 -> createEasyWebCore, 0x46f6aa
 * -> setLogger), so the front end's browser is reached through those two.  The
 * call site is RendDX9 sub_700baaac (`HFE`'s EasyWeb wrapper init):
 *
 *   100baaac: push esi
 *   100baaad: push 0x1042f600        ; &the wrapper's own ILogger instance
 *   100baab4: call ds:0x1046ba4c     ; setLogger(ILogger*)
 *   100baaba: pop  ecx
 *   100baabb: call ds:0x1046ba48     ; createEasyWebCore()   -- NO arguments
 *   100baac1: mov  [esi+8],eax       ; the wrapper keeps the core pointer
 *   100baac6: setne al               ; success == core != 0
 *
 * setLogger in the real DLL (RVA 0x84fdf0) is one instruction past the
 * prologue: `mov eax,[esp+4]; mov ds:0x10a4c480,eax; ret` -- it stores the
 * pointer, nothing else.  createEasyWebCore (RVA 0x854e40) is
 * `push 0x34; call operator new; if (!p) return 0; ctor(p); return p`, and the
 * ctor at RVA 0x853b50 installs the vtable at RVA 0xa22b94 into the object.
 *
 * THE CONTRACT THIS FILE ANSWERS, READ FROM THAT VTABLE
 * -----------------------------------------------------
 * RVA 0xa22b94, eight entries (the next dword is the "en-US" literal the ctor
 * passes to WebKit, so the vtable really ends at +0x1c).  Argument counts are
 * the callee's own `ret N`, found at each method's epilogue:
 *
 *   +0x00 0x10010220  1 arg   scalar deleting dtor (ret 4)
 *   +0x04 0x108553d0  0 args  tail-jumps to 0x10854f50, which ends in `ret`
 *   +0x08 0x10854e60  3 args  the load/navigate entry (ret 0xc) -- the one the
 *                             wrapper's sub_700baacb calls as core->[+8]
 *   +0x0c 0x10854780  0 args  (ret, no operand)
 *   +0x10 0x10854870  2 args  (ret 8)
 *   +0x14 0x10854980  2 args  (ret 8)
 *   +0x18 0x100014a0  1 arg   second deleting dtor (ret 4)
 *   +0x1c 0x10010240  0 args  (ret)
 *
 * The original core is a WebKit embed (its own strings: "Destroying Web
 * Thread", "Releasing WebKit Client", "Binding ScriptObject").  Implementing
 * a browser is out of scope, and lying about it is worse than useless: every
 * method here answers with the *shape* of the real contract (right argument
 * count, right return register) and reports the honest outcome -- no page was
 * loaded, nothing was rendered.  When the front end asks for a URL it is
 * printed verbatim, because that URL is what decides whether a stub core can
 * ever satisfy it.
 *
 * Vtable bridge: the guest object's vtable lives in guest memory and its slots
 * hold 0xF1000000+slot; dispatch.c routes that range here.  This is the same
 * technique the rest of the runtime uses for IAT slots (0xF0000000+index), and
 * it means the *guest's own* `mov eax,[ecx]; call [eax+8]` finds a real body.
 *
 * Knobs:  EWLOG=1   every method call with its arguments (default: on for the
 *                   first call of each slot, then quiet)
 *         EWLOGCB=1 call the front end's ILogger through the pointer setLogger
 *                   stored, exactly as the real core does
 *         EWLOAD=<n> what slot 2 returns (default 0 = "no page")
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cpu.h"

#define EW_NVT 8

/* 0xF1000000 + slot, see dispatch.c */
#define EW_VT_MAGIC 0xF1000000u

extern uint32_t gheap_alloc(int heap, uint32_t n, int zero);
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);

static uint32_t g_logger;             /* ILogger* from setLogger() */
static uint32_t g_core;               /* the object handed to the front end */
static uint32_t g_vt;                 /* its vtable (guest) */
static int      g_ncore;              /* how many cores were created */
static int      g_logger_calls;

static const int ew_nargs[EW_NVT] = { 1, 0, 3, 0, 2, 2, 1, 0 };

static int ew_knob(const char *name, int dflt){
    const char *v = getenv(name);
    if (!v || !*v) return dflt;
    return atoi(v);
}

/* Print a guest argument the way it is most likely to be useful: as text when
 * it points at a printable string, as a std::string body when it has the MSVC9
 * layout (buf/size/reserve at +0x10/+0x14/+0x18), otherwise as an integer. */
static void ew_arg(char *out, size_t outn, uint32_t v){
    out[0] = 0;
    if (v && mem_is_committed(v)){
        char t[64]; size_t k = 0;
        while (k < sizeof t - 1u && mem_is_committed(v + (uint32_t)k) && MR8(v + k)){
            unsigned ch = MR8(v + k);
            if (ch < 32 || ch > 126) break;
            t[k++] = (char)ch;
        }
        t[k] = 0;
        if (k >= 3){ snprintf(out, outn, "0x%08x \"%s\"", v, t); return; }
        if (mem_is_committed(v + 0x1bu)){
            unsigned sz = MR32(v + 0x14u), res = MR32(v + 0x18u);
            if (sz < 512u && res >= 8u){
                uint32_t d = (res >= 16u) ? MR32(v + 4u) : v + 4u;
                char s[128]; size_t m = 0;
                while (m < sz && m < sizeof s - 1u && mem_is_committed(d + (uint32_t)m)){
                    unsigned ch = MR8(d + m);
                    if (ch < 32 || ch > 126) break;
                    s[m++] = (char)ch;
                }
                s[m] = 0;
                if (m >= 3){ snprintf(out, outn, "0x%08x std::string[%u] \"%s\"", v, sz, s); return; }
            }
        }
    }
    snprintf(out, outn, "0x%08x", v);
}

/* Call the ILogger the front end installed, the way the real core does:
 * `eax = [[logger]]; eax = [eax]; call eax` with (level, text) pushed.  The
 * logger lives in RendDX9 (0x7042f600 in the live run) and its vtable slot 0
 * is the sink.  Off by default: it runs guest code from inside an import. */
static void ew_log(int level, const char *text){
    if (!ew_knob("EWLOGCB", 0)) return;
    if (!g_logger || !mem_is_committed(g_logger)) return;
    uint32_t vt = MR32(g_logger);
    if (!vt || !mem_is_committed(vt)) return;
    uint32_t fn = MR32(vt);
    if (!fn || !mem_is_committed(fn)) return;
    uint32_t args[2]; args[0] = (uint32_t)level; args[1] = 0;
    /* the text has to live in guest memory: drop it in the scratch page */
    static uint32_t buf;
    if (!buf){ buf = gheap_alloc(1, 512, 1); }
    if (!buf) return;
    size_t n = strlen(text); if (n > 500) n = 500;
    mem_commit(buf, (uint32_t)n + 1u);
    memcpy(g_mem + buf, text, n); MR8(buf + n) = 0;
    args[1] = buf;
    if (g_logger_calls++ < 64) call_guest(0, fn, 2, args);
}

static void ew_build_vtable(void){
    if (g_vt) return;
    g_vt = gheap_alloc(1, (uint32_t)(EW_NVT * 4 + 8), 1);
    if (!g_vt){ fprintf(stderr, "[easyweb] no guest memory for the vtable\n"); return; }
    for (int i = 0; i < EW_NVT; i++) MR32(g_vt + 4u * (uint32_t)i) = EW_VT_MAGIC + (uint32_t)i;
}

/* --- the two imports ------------------------------------------------------ */
int easyweb_call(CPU *c, const char *dll, const char *name, uint32_t *out){
    if (!dll || strcmp(dll, "EasyWeb.dll")) return 0;

    if (!strcmp(name, "setLogger")){
        uint32_t cb = MR32(c->esp);
        g_logger = cb;
        g_logger_calls = 0;
        fprintf(stderr, "[easyweb] setLogger(0x%08x) -> stored (vtable 0x%08x, sink 0x%08x)"
                        " [from 0x%08x]\n",
                cb, mem_is_committed(cb) ? MR32(cb) : 0u,
                (mem_is_committed(cb) && MR32(cb) && mem_is_committed(MR32(cb))) ? MR32(MR32(cb)) : 0u,
                c->eip);
        ew_log(1, "EasyWeb logger attached");
        *out = cb;                       /* the real one returns what it stored */
        return 1;
    }

    if (!strcmp(name, "createEasyWebCore")){
        ew_build_vtable();
        if (!g_core) g_core = gheap_alloc(1, 0x34u, 1);   /* the real object is 0x34 bytes */
        if (g_core && g_vt) MR32(g_core) = g_vt;
        g_ncore++;
        fprintf(stderr, "[easyweb] createEasyWebCore() -> 0x%08x (vtable 0x%08x, %d slots,"
                        " no WebKit behind it) [from 0x%08x]\n",
                g_core, g_vt, EW_NVT, c->eip);
        *out = g_core;
        return 1;
    }

    /* Nothing else is imported from this DLL by either image; say so loudly
     * instead of silently answering 0. */
    fprintf(stderr, "[easyweb] %s!%s: not part of the measured import set, answering 0\n",
            dll, name);
    *out = 0;
    return 1;
}

/* --- the core object's virtual methods ----------------------------------- */
int easyweb_vcall(CPU *c, uint32_t slot){
    if (slot >= EW_NVT) return 0;
    uint32_t ret = MR32(c->esp);
    uint32_t a[3] = { MR32(c->esp + 4u), MR32(c->esp + 8u), MR32(c->esp + 12u) };
    uint32_t self = c->ecx;
    int n = ew_nargs[slot];
    int loud = ew_knob("EWLOG", 0);   /* first call of each slot is always printed */
    static int seen[EW_NVT];
    int first = !seen[slot]++;

    char s[3][128];
    for (int i = 0; i < 3; i++) ew_arg(s[i], sizeof s[i], a[i]);

    uint32_t r = 0;
    switch (slot){
    case 0:                                  /* scalar deleting destructor */
    case 6:
        r = self;                            /* the object is the owner's, not
                                              * freed here: the real dtor also
                                              * returns `this` (ret 4) */
        break;
    case 2:                                  /* load / navigate: 3 arguments */
        r = (uint32_t)ew_knob("EWLOAD", 0);  /* honest default: nothing loaded */
        if (loud || first)
            fprintf(stderr, "[easyweb] core[+0x08] load(this=0x%08x, a=%s, b=%s, c=%s) -> %u\n",
                    self, s[0], s[1], s[2], r);
        ew_log(1, "EasyWeb load requested: no page (HLE core has no WebKit)");
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        if (loud || first)
            fprintf(stderr, "[easyweb] core[+0x%02x] call(this=0x%08x%s%s%s) -> 0\n",
                    slot * 4, self,
                    (n > 0 && !mem_is_committed(a[0])) ? "" : "",
                    "", "");
        if (loud && (n > 0))
            fprintf(stderr, "[easyweb]    args: %s%s%s%s\n", s[0],
                    n > 1 ? " | " : "", n > 1 ? s[1] : "", n > 2 ? s[2] : "");
        break;
    }

    c->eax = r;
    c->eip = ret;
    c->esp += 4u + 4u * (uint32_t)n;         /* `ret n*4`: thiscall/stdcall */
    return 1;
}

/* --- EABackend error hook (measurement, card t_b402c487) ------------------
 * The client's *only* error path for the backend is
 *     sub_004b398b(this, code, std::string *msg)      (exe 0x4b398b)
 * which stores the code at this+0x10 and the message at this+0x20; the error
 * record that the front end serializes (keys error/session/ts/context/ext/code/
 * stack, built in sub_00489dc4) reads exactly those two fields.  It fires with
 * code 1002 ("Backend Error #%d") right after the Hello, and the reason string
 * is the one thing that decides the next step, so the lifted body is reached
 * through a wrapper that prints it.  build_f3d.sh renames the symbol with
 * objcopy: a DIRECT call site is a C call after the lift, so dispatch_patch
 * cannot see it.
 */
void sub_004b398b_lifted(CPU *c);
void sub_004b398b(CPU *c){
    uint32_t code = MR32(c->esp + 4u), msg = MR32(c->esp + 8u), self = c->ecx;
    char txt[160]; txt[0] = 0;
    if (msg && mem_is_committed(msg)){
        /* MSVC9 std::string: _Bx at +4 (16 bytes), _Mysize +0x14, _Myres +0x18 */
        uint32_t sz = MR32(msg + 0x14u), cap = MR32(msg + 0x18u);
        if (cap <= 0x400u && sz <= cap){
            uint32_t src = (cap <= 15u) ? msg + 4u : MR32(msg + 4u);
            size_t k = 0;
            while (k < sz && k < sizeof txt - 1u && mem_is_committed(src + (uint32_t)k)){
                unsigned ch = MR8(src + k);
                txt[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
            }
            txt[k] = 0;
        }
        if (!txt[0]){                       /* maybe a plain C string */
            size_t k = 0;
            while (k < sizeof txt - 1u && mem_is_committed(msg + (uint32_t)k) && MR8(msg + k)){
                unsigned ch = MR8(msg + k);
                if (ch < 32 || ch > 126) break;
                txt[k++] = (char)ch;
            }
            txt[k] = 0;
        }
    }
    fprintf(stderr, "[backenderr] code=%u (0x%x) msg=\"%s\" this=0x%08x site=0x%08x\n",
            code, code, txt, self, MR32(c->esp));
    sub_004b398b_lifted(c);
}

/* --- Magma XML parse hook (measurement, card t_b402c487) -------------------
 * sub_0068809c(doc, src) parses the Magma response with TiXml and leaves a
 * numeric code in this+0x8: 0 none, 1 no client, 0x1770 no document, 0x1771
 * TiXml parse failed, 0x1773 no <success> element, 0x1774 root without text.
 * Its caller turns any non-zero code into "magma rejected request" (Backend
 * Error #1002), so this is the number that says WHICH check the authToken
 * response failed.
 */
void sub_0068809c_lifted(CPU *c);
void sub_0068809c(CPU *c){
    uint32_t self = c->ecx, src = MR32(c->esp + 4u);
    sub_0068809c_lifted(c);
    { static int on = -1;
      if (on < 0) on = getenv("MAGMADBG") ? 1 : 0;
      if (!on) return; }
    uint32_t ok  = c->eax;
    uint32_t err = (self && mem_is_committed(self + 11u)) ? MR32(self + 8u) : 0xFFFFFFFFu;
    static int shown = 0;
    if (shown++ >= 12) return;
    { extern uint32_t g_last_body_buf, g_last_body_len;
      if (g_last_body_buf && mem_is_committed(g_last_body_buf)){
          char t[260]; size_t k = 0;
          uint32_t lim = g_last_body_len < sizeof t - 1u ? g_last_body_len : (uint32_t)(sizeof t - 1u);
          for (; k < lim && mem_is_committed(g_last_body_buf + (uint32_t)k); k++){
              unsigned ch = MR8(g_last_body_buf + k);
              t[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
          }
          t[k] = 0;
          fprintf(stderr, "[magma]   read buffer 0x%08x (%u bytes) = \"%s\"\n",
                  g_last_body_buf, g_last_body_len, t); } }
    /* The body text: scan the src object's first words for a pointer to a
     * buffer that starts with '<' and print it -- this is the exact string
     * TiXml is asked to parse. */
    for (int i = 0; i < 16; i++){
        uint32_t v = (src && mem_is_committed(src + 4u * (uint32_t)i)) ? MR32(src + 4u * (uint32_t)i) : 0;
        if (!v || !mem_is_committed(v) || MR8(v) != '<') continue;
        char t[260]; size_t k = 0;
        while (k < sizeof t - 1u && mem_is_committed(v + (uint32_t)k) && MR8(v + k)){
            unsigned ch = MR8(v + k);
            t[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
        }
        t[k] = 0;
        fprintf(stderr, "[magma]   body[+0x%02x] = \"%s\"\n", 4 * i, t);
    }
    fprintf(stderr, "[magma] obj words: [-8]=%08x [-4]=%08x [+0]=%08x [+4]=%08x [+8]=%08x [+0x40]=%08x\n",
            mem_is_committed(self-8u)?MR32(self-8u):0xdeadbeef,
            mem_is_committed(self-4u)?MR32(self-4u):0xdeadbeef,
            mem_is_committed(self)?MR32(self):0xdeadbeef,
            mem_is_committed(self+4u)?MR32(self+4u):0xdeadbeef,
            mem_is_committed(self+8u)?MR32(self+8u):0xdeadbeef,
            mem_is_committed(self+0x40u)?MR32(self+0x40u):0xdeadbeef);
    fprintf(stderr, "[magma] parse(this=0x%08x src=0x%08x) -> %s code=%u (0x%x)%s\n",
            self, src, ok ? "OK" : "FAIL", err, err,
            err == 0x1771u ? "  <-- TiXml parse failed" :
            err == 0x1773u ? "  <-- no <success> element" :
            err == 0x1770u ? "  <-- no document" :
            err == 0x1774u ? "  <-- root has no text" : "");
}

/* --- TiXml hook (measurement, card t_b402c487) ----------------------------
 * sub_00785022 = TiXmlDocument::Parse(const char*), sub_007825da = the result
 * the caller reads (0 = no error).  Between them they say whether the Magma
 * body reaches the parser intact and what TiXml makes of it.
 */
void sub_00785022_lifted(CPU *c);
void sub_00785022(CPU *c){
    uint32_t text = MR32(c->esp + 4u);
    static int shown = 0;
    { static int on = -1;
      if (on < 0) on = getenv("MAGMADBG") ? 1 : 0;
      if (!on){ sub_00785022_lifted(c); return; } }
    if (shown++ < 60 && text && mem_is_committed(text)){
        char t[200]; size_t k = 0;
        while (k < sizeof t - 1u && mem_is_committed(text + (uint32_t)k) && MR8(text + k)){
            unsigned ch = MR8(text + k);
            t[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
        }
        t[k] = 0;
        fprintf(stderr, "[tixml] Parse(0x%08x) = \"%s\"\n", text, t);
    }
    sub_00785022_lifted(c);
}
void sub_007825da_lifted(CPU *c);
void sub_007825da(CPU *c){
    sub_007825da_lifted(c);
    { static int on = -1;
      if (on < 0) on = getenv("MAGMADBG") ? 1 : 0;
      if (!on) { static int shown0 = 0; shown0++; return; } }
    static int shown = 0;
    if (shown++ < 60) fprintf(stderr, "[tixml] result(this=0x%08x) -> 0x%08x\n", c->ecx, c->eax);
}

/* --- Magma token extraction hook (measurement, card t_b402c487) -----------
 * sub_00689ea5 = MagmaNewNucleusTokenResult: parses the response, then finds
 * the <token> element and assigns its text into the std::string at this+0x2c
 * (length at this+0x40).  Length 0 -> code 0x3f2 -> "magma rejected request".
 */
void sub_00689ea5_lifted(CPU *c);
void sub_00689ea5(CPU *c){
    uint32_t self = c->ecx;
    sub_00689ea5_lifted(c);
    { static int on = -1;
      if (on < 0) on = getenv("MAGMADBG") ? 1 : 0;
      if (!on) return; }
    static int shown = 0;
    if (shown++ >= 6) return;
    if (!self || !mem_is_committed(self + 0x44u)) return;
    uint32_t len = MR32(self + 0x40u), cap = MR32(self + 0x44u), err = MR32(self + 8u);
    uint32_t src = (cap >= 16u) ? MR32(self + 0x2cu) : self + 0x2cu;
    char t[160]; size_t k = 0;
    while (k < len && k < sizeof t - 1u && mem_is_committed(src + (uint32_t)k)){
        unsigned ch = MR8(src + k);
        t[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
    }
    t[k] = 0;
    fprintf(stderr, "[magma] token(this=0x%08x) len=%u cap=%u code=%u text=\"%s\"\n",
            self, len, cap, err, t);
}

/* --- TiXml root-name copy hook (measurement, card t_b402c487) -------------
 * sub_0066758c(wrapper, root) copies the root node's value string (root+0x24)
 * into wrapper+4.  The "success"/"error" checks compare exactly that string,
 * so an empty result here is what makes a valid <success> document fail.
 */
void sub_0066758c_lifted(CPU *c);
void sub_0066758c(CPU *c){
    uint32_t wrap = c->ecx, root = c->edx;
    sub_0066758c_lifted(c);
    { static int on = -1;
      if (on < 0) on = getenv("MAGMADBG") ? 1 : 0;
      if (!on) return; }
    static int shown = 0;
    if (shown++ >= 40) return;
    if (!wrap || !mem_is_committed(wrap + 0x1cu)) return;
    uint32_t len = MR32(wrap + 4u + 0x14u), cap = MR32(wrap + 4u + 0x18u);
    uint32_t src = (cap >= 16u) ? MR32(wrap + 8u) : wrap + 8u;
    char t[96]; size_t k = 0;
    while (k < len && k < sizeof t - 1u && mem_is_committed(src + (uint32_t)k)){
        unsigned ch = MR8(src + k);
        t[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
    }
    t[k] = 0;
    fprintf(stderr, "[tixml] rootname(wrapper=0x%08x root=0x%08x) len=%u cap=%u \"%s\"\n",
            wrap, root, len, cap, t);
    { char hx[3 * 40 + 1]; int o = 0;
      for (int i = 0; i < 40 && mem_is_committed(wrap + 4u + (uint32_t)i); i++)
          o += snprintf(hx + o, sizeof hx - (size_t)o, "%02x ", MR8(wrap + 4u + (uint32_t)i));
      fprintf(stderr, "[tixml]   wrapper+4 bytes: %s\n", hx);
      o = 0;
      for (int i = 0; i < 40 && root && mem_is_committed(root + 0x24u + (uint32_t)i); i++)
          o += snprintf(hx + o, sizeof hx - (size_t)o, "%02x ", MR8(root + 0x24u + (uint32_t)i));
      fprintf(stderr, "[tixml]   root+0x24 bytes: %s\n", hx); }
}

/* --- hostServer hook (card t_926a4937) ------------------------------------
 * 0x0040a615 e' o `hostServer(level, gamemode)` do BF2Engine.  O
 * startTutorial (0x40acff -> call em 0x40ad3b) DESCARTA o eax, entao o R56
 * nao sabia se ele falhou: aqui o simbolo e' renomeado para
 * sub_0040a615_lifted (objcopy no build_f3d.sh) e este wrapper imprime os
 * dois std::string de entrada e o valor de retorno.  Knob: HOSTDBG=1. */
void sub_0040a615_lifted(CPU *c);
static void bfh_dump_str(uint32_t s, char *out, size_t n){
    out[0] = 0;
    if (!s || !mem_is_committed(s)) return;
    uint32_t sz = MR32(s + 0x14u), cap = MR32(s + 0x18u);
    if (cap > 0x400u || sz > cap) return;
    uint32_t src = (cap >= 16u) ? MR32(s + 4u) : s + 4u;
    size_t k = 0;
    while (k < sz && k < n - 1u && mem_is_committed(src + (uint32_t)k)){
        unsigned ch = MR8(src + k);
        out[k++] = (ch >= 32 && ch < 127) ? (char)ch : '.';
    }
    out[k] = 0;
}
/* (card t_8aec2556) 32-byte dump of a guest std::string object + the decoded
 * fields under the layout msvcp_str.c implements (_Bx@+4, _Mysize@+0x14,
 * _Myres@+0x18).  Knob LEVELDBG=1.  Used to answer "o startLevel ve o nome?":
 * the same object is dumped on entry and on exit of 0x51415e, so a clobber of
 * the caller's scratch (the string sits at esp-0x1800 in fj_level_tick) shows
 * up as a difference between the two lines. */
void bfh_hex32(const char *tag, uint32_t s){
    if (!s || !mem_is_committed(s + 0x1fu)){
        fprintf(stderr, "[leveldbg] %s ss=0x%08x NAO comprometido\n", tag, s); fflush(stderr); return; }
    { char hex[3 * 32 + 1]; int o = 0;
      for (int i = 0; i < 32; i++)
          o += snprintf(hex + o, sizeof hex - (size_t)o, "%02x ",
                        mem_is_committed(s + (uint32_t)i) ? MR8(s + (uint32_t)i) : 0xffu);
      { uint32_t sz = MR32(s + 0x14u), cap = MR32(s + 0x18u);
        uint32_t dp = (cap >= 16u) ? MR32(s + 4u) : s + 4u;
        char t[80]; unsigned k = 0;
        if (sz <= 72u && sz <= cap)
            for (; k < sz && mem_is_committed(dp + k); k++){
                unsigned ch = MR8(dp + k);
                t[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
            }
        t[k] = 0;
        fprintf(stderr, "[leveldbg] %s ss=0x%08x bytes32: %s| size=%u cap=%u data=0x%08x text=\"%s\"\n",
                tag, s, hex, sz, cap, dp, t); } }
    fflush(stderr);
}
void sub_0040a615(CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("HOSTDBG") ? 1 : 0;
    uint32_t a1 = MR32(c->esp + 4u), a2 = MR32(c->esp + 8u), self = c->ecx;
    if (on){
        char t1[96], t2[96];
        bfh_dump_str(a1, t1, sizeof t1); bfh_dump_str(a2, t2, sizeof t2);
        fprintf(stderr, "[hostserver] this=0x%08x level=\"%s\"(0x%08x) mode=\"%s\"(0x%08x)\n",
                self, t1, a1, t2, a2);
        fflush(stderr);
    }
    sub_0040a615_lifted(c);
    if (on){ fprintf(stderr, "[hostserver] retornou eax=0x%08x\n", c->eax); fflush(stderr); }
}

/* --- probe do registro de entradas do gerenciador [0x11df160] -------------
 * (card t_b906c2d9) 0x008606df e' o slot vt+0x40 do objeto de vt 0xe78eb4:
 * recebe uma Key { std::string name @0; void *dest @0x1c; int id1 @0x20;
 * int id2 @0x24; int flags @0x28 } (os ids vem de [0xd3a700]=0x1d4c0 e
 * [0xd3a720]=0x1d8aa quando o nome e' "Game") e procura o id no vetor de
 * entradas em this+0x24 (elementos de 0x28: +4 = id, +8 = std::string nome).
 * Quando o id nao esta no vetor ele formata "Unknown ID %d" (0xe7899c) e o
 * destino fica NULL -- e' o que faz 0x408d3b devolver false.
 * Knob: ARCHDBG=1 (desligado por padrao).
 */
void sub_008606df_lifted(CPU *c);
static void bfh_arch_dump(CPU *c){
    uint32_t key = MR32(c->esp + 4u), self = c->ecx;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0u;
    char t[96];
    /* (card t_0454ff4b) o ENDERECO DE RETORNO e' a prova de qual call site
     * despachou o vt[0x40]: 0x408f25 = o bloco de criacao do "Game" em
     * 0x408f22 (precedente usado pelo card). */
    if (key && mem_is_committed(key)){
        bfh_dump_str(key, t, sizeof t);
        fprintf(stderr, "[arch] vt+0x40 ret=0x%08x this=0x%08x key=0x%08x name=\"%s\" "
                "dest=0x%08x id1=0x%08x id2=0x%08x id3=0x%08x flags=0x%08x\n",
                ret, self, key, t,
                key + 0x1cu <= 0xffffffffu && mem_is_committed(key + 0x1cu) ? MR32(key + 0x1cu) : 0u,
                mem_is_committed(key + 0x20u) ? MR32(key + 0x20u) : 0u,
                mem_is_committed(key + 0x24u) ? MR32(key + 0x24u) : 0u,
                mem_is_committed(key + 0x28u) ? MR32(key + 0x28u) : 0u,
                mem_is_committed(key + 0x2cu) ? MR32(key + 0x2cu) : 0u);
    }
    if (self && mem_is_committed(self + 0x28u)){
        uint32_t b = MR32(self + 0x24u), e = MR32(self + 0x28u), cap = MR32(self + 0x2cu);
        uint32_t n = (e > b) ? (e - b) / 0x28u : 0u;
        fprintf(stderr, "[arch]   vetor this+0x24: begin=0x%08x end=0x%08x cap=0x%08x -> %u entradas\n",
                b, e, cap, n);
        for (uint32_t i = 0; i < n && i < 160u; i++){
            uint32_t node = b + i * 0x28u;
            if (!mem_is_committed(node + 0x27u)) break;
            bfh_dump_str(node + 8u, t, sizeof t);
            fprintf(stderr, "[arch]     [%3u] id=0x%08x fn=0x%08x nome=\"%s\" val=0x%08x\n",
                    i, MR32(node + 4u), MR32(node + 0u), t, MR32(node + 0x24u));
        }
    }
    fflush(stderr);
}
void sub_008606df(CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("ARCHDBG") ? 1 : 0;
    uint32_t key = 0, dest = 0;
    if (on){
        key = MR32(c->esp + 4u);
        if (key && mem_is_committed(key + 0x1fu)) dest = MR32(key + 0x1cu);
        bfh_arch_dump(c);
    }
    sub_008606df_lifted(c);
    if (on){
        uint32_t obj = (dest && mem_is_committed(dest)) ? MR32(dest) : 0xffffffffu;
        fprintf(stderr, "[arch] retornou eax=0x%08x  [dest=0x%08x]=0x%08x\n",
                c->eax, dest, obj);
        if (obj != 0xffffffffu && obj && mem_is_committed(obj)){
            uint32_t vt = MR32(obj);
            fprintf(stderr, "[arch]   obj=0x%08x vt=0x%08x", obj, vt);
            if (vt && mem_is_committed(vt + 0x40u))
                fprintf(stderr, " vt+8=0x%08x vt+0xc=0x%08x vt+0x10=0x%08x vt+0x14=0x%08x vt+0x18=0x%08x",
                        MR32(vt + 8u), MR32(vt + 0xcu), MR32(vt + 0x10u),
                        MR32(vt + 0x14u), MR32(vt + 0x18u));
            fprintf(stderr, "\n");
        }
        fflush(stderr);
    }
}

/* (card t_b906c2d9) 0x00860386 = slot vt+0x30 do mesmo registro: acha a
 * entrada pelo id e chama a fn da entrada com (ecx=arg2, edx=arg3).  E' o
 * caminho que o Key "Game" usa com id2=0x1d8aa (dice.bf.gameServer) e
 * arg2=0x1d4c0.  Knob: ARCHDBG=1. */
void sub_00860386_lifted(CPU *c);
void sub_00860386(CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("ARCHDBG") ? 1 : 0;
    uint32_t a1 = MR32(c->esp + 4u), a2 = MR32(c->esp + 8u), a3 = MR32(c->esp + 0xcu);
    sub_00860386_lifted(c);
    if (on){
        fprintf(stderr, "[arch] vt+0x30 this=0x%08x id=0x%08x(=%u) arg2=0x%08x arg3=0x%08x -> eax=0x%08x\n",
                c->ecx, a1, a1, a2, a3, c->eax);
        fflush(stderr);
    }
}

/* --- degraus do start do servidor (card t_b906c2d9) ----------------------
 * 0x00408d3b e' chamado por hostServer 0x40a615 depois de carregar o modulo
 * "Game" (Key{Game,dest=0x116e390,0x1d4c0,0x1d8aa}); ele chama vt+0x14 do
 * objeto em [0x116e390] (0x004e9503, GameServer::init) e depois vt+0xc com
 * 0x1d4c1.  MEDIDO: o objeto "Game" e' criado (0x10611150, vt 0xd6bf44) --
 * contradiz o R57, que dizia [0x116e390]=0.  Knob: SRVDBG=1.
 */
static void bfh_mapparse(CPU *c);
void sub_00408d3b_lifted(CPU *c);
void sub_004e9503_lifted(CPU *c);
void sub_004f0345_lifted(CPU *c);
static int bfh_srv_on(void){ static int on = -1; if (on < 0) on = getenv("SRVDBG") ? 1 : 0; return on; }
void sub_004e9503(CPU *c){
    uint32_t self = c->ecx;
    sub_004e9503_lifted(c);
    if (bfh_srv_on())
        fprintf(stderr, "[srv] GameServer::init this=0x%08x -> al=%u (eax=0x%08x)\n",
                self, c->eax & 0xffu, c->eax), fflush(stderr);
}
void sub_004f0345(CPU *c){
    uint32_t self = c->ecx, id = MR32(c->esp + 4u);
    sub_004f0345_lifted(c);
    if (bfh_srv_on())
        fprintf(stderr, "[srv] gameserver vt+0xc this=0x%08x id=0x%08x -> eax=0x%08x\n", self, id, c->eax), fflush(stderr);
}
void sub_00452f30_lifted(CPU *c);
void sub_00452f30(CPU *c){
    uint32_t self = c->ecx, a1 = MR32(c->esp + 4u);
    sub_00452f30_lifted(c);
    if (bfh_srv_on())
    {
        uint32_t obj = c->eax;
        uint32_t nf = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0xffffffffu;
        fprintf(stderr, "[srv] 0x452f30 ecx=0x%08x arg1=0x%08x -> eax=0x%08x [0x116f628]=0x%08x",
                self, a1, obj, nf);
        if (obj && mem_is_committed(obj)){
            uint32_t vt = MR32(obj);
            fprintf(stderr, " vt=0x%08x", vt);
            if (vt && mem_is_committed(vt + 0x18u))
                fprintf(stderr, " vt+0x8=0x%08x vt+0x10=0x%08x vt+0x14=0x%08x vt+0x1c=0x%08x",
                        MR32(vt + 8u), MR32(vt + 0x10u), MR32(vt + 0x14u), MR32(vt + 0x1cu));
        }
        fprintf(stderr, "\n"); fflush(stderr);
    }
}
void sub_004e54c0_lifted(CPU *c);
/* (card t_718a8c90) Exporta a maplist para o gatilho do nivel no CLIENTE
 * (FORCELEVEL, win32_ext.c): a maplist e' a MESMA singleton ([0x117656c]) que o
 * GameServer::start usa, entao o `seaside_skirmish,gpm_tdm` do MAPADD serve
 * aos dois caminhos. */
void bfh_maplist_add_env(CPU *c);
int  bfh_maplist_count_now(void);
/* MAPFIX="cmd1;cmd2": injeta linhas de console pelo EXECUTOR REAL (0x80d9e1)
 * UMA vez, o mais cedo possivel -- antes do GameServer::start, que e' quem
 * exige a maplist nao vazia (0x4e5792).  E' assim que o jogo carrega o
 * maplist: `maplist.load` (le Settings/maplist.con) / `maplist.append`. */
static void bfh_mapfix_run(CPU *c){
    static int did = 0;
    const char *spec = getenv("MAPFIX");
    if (did || !spec || !*spec) return;
    did = 1;
    { extern void bfh_console_real(CPU *c, const char *cmd);
      char buf[512]; size_t n = 0;
      while (*spec && n < sizeof buf - 3){
          if (*spec == ';'){ buf[n++] = '\n'; buf[n] = 0;
                             fprintf(stderr, "[mapfix] exec(%s)", buf);
                             bfh_console_real(c, buf); n = 0; spec++; continue; }
          buf[n++] = *spec++;
      }
      if (n){ buf[n++] = '\n'; buf[n] = 0;
              fprintf(stderr, "[mapfix] exec(%s)", buf);
              bfh_console_real(c, buf); }
      fflush(stderr);
    }
}
/* DEBUG (card t_faec1773): quem tenta inserir/procurar mapa na maplist, com
 * que argumentos e com que resultado.  Knob: MAPADDDBG=1 (desligado). */
void sub_0048e15d_lifted(CPU *c);
void sub_0048d150_lifted(CPU *c);
static int bfh_mapdbg_on(void){ static int on = -1;
    if (on < 0){ const char *e = getenv("MAPADDDBG"); on = (e && e[0] != '0') ? 1 : 0; } return on; }
static uint32_t bfh_maplist_ptr(void){ return mem_is_committed(0x117656cu) ? MR32(0x117656cu) : 0u; }
static int bfh_maplist_count(void){ uint32_t ml = bfh_maplist_ptr();
    return (ml && mem_is_committed(ml + 0x3fu)) ? (int)MR32(ml + 0x3cu) : -1; }
void sub_0048e15d(CPU *c){
    uint32_t lv = MR32(c->esp + 4u), md = MR32(c->esp + 8u);
    uint32_t mp = MR32(c->esp + 0xcu), fl = MR32(c->esp + 0x10u);
    int on = bfh_mapdbg_on(), before = on ? bfh_maplist_count() : 0;
    sub_0048e15d_lifted(c);
    if (on){
        char a[64], b[64];
        bfh_dump_str(lv, a, sizeof a); bfh_dump_str(md, b, sizeof b);
        fprintf(stderr, "[mapadd] add(level=\"%s\" mode=\"%s\" max=%u flag=%u) -> al=%u count %d -> %d\n",
                a, b, mp, fl, c->eax & 0xffu, before, bfh_maplist_count());
        fflush(stderr);
    }
}
void sub_0048d150(CPU *c){
    uint32_t lv = MR32(c->esp + 4u), md = MR32(c->esp + 8u);
    int on = bfh_mapdbg_on();
    sub_0048d150_lifted(c);
    if (on){
        char a[64], b[64];
        bfh_dump_str(lv, a, sizeof a); bfh_dump_str(md, b, sizeof b);
        fprintf(stderr, "[mapadd] find(level=\"%s\" mode=\"%s\") -> al=%u\n", a, b, c->eax & 0xffu);
        fflush(stderr);
    }
}
/* MAPADD="level,mode[;level,mode...]": chama o MapList::add do PROPRIO engine
 * (0x48e15d, ret 0x10) com a maplist real ([0x117656c]) ANTES do
 * GameServer::start -- depois do scan de Levels (o registro do nivel ja' esta'
 * no ModInfo, que e' o que o find interno exige) e antes do 0x4e5792, que
 * aborta com "No maps in maplist" quando count == 0.
 * card t_faec1773.  Knob: MAPADD (desligado). */
static void bfh_mapadd_before_start(CPU *c){
    const char *spec = getenv("MAPADD");
    if (!spec || !*spec) return;
    { extern void bfh_str_build(uint32_t, const char *, uint32_t);
      extern void sub_0048e15d(CPU *c);
      uint32_t ml = bfh_maplist_ptr();
      char item[192];
      while (*spec){
          size_t n = 0;
          while (spec[n] && spec[n] != ';' && n < sizeof item - 1u) n++;
          memcpy(item, spec, n); item[n] = 0;
          spec += n; if (*spec == ';') spec++;
          { char lv[96] = {0}, md[96] = {0};
            const char *cm = strchr(item, ',');
            size_t ln = cm ? (size_t)(cm - item) : strlen(item);
            if (ln >= sizeof lv) ln = sizeof lv - 1u;
            memcpy(lv, item, ln); lv[ln] = 0;
            if (cm){ size_t k = 0; cm++; while (cm[k] && k < sizeof md - 1u){ md[k] = cm[k]; k++; } md[k] = 0; }
            { CPU save = *c;
              /* card t_3f91fbec: o rascunho tem de ficar BEM abaixo do esp que
               * o callee recebe -- add/find empilham >0x100 bytes e estavam
               * sobrescrevendo os dois std::string antes de 0x48f30f copia'-los
               * (o elemento entrava na maplist com level/mode vazios). */
              uint32_t base = (c->esp - 0x1200u) & ~0x0fu;
              uint32_t ls = base, ms = base + 0x30u, asp = base + 0x1000u;
              uint32_t before = (uint32_t)bfh_maplist_count(), ra, after;
              /* (card t_ecf4d30e) O 4o argumento de MapList::add (0x48e15d) e'
               * o FLAG que o proprio add usa como override de 0x48d051:
               *   0x48e195 mov al,[ebp+0x14] / 0x48e1a2 mov [esi+0x84],al
               *   0x48e1a8 call 0x48d051  -> 0x48d051 consulta
               *   [0x116e390]->QueryInterface(*0xd3a704) == id 0x1d4c1
               * O `Game` do servidor responde esse id com this+0xa8
               * (0x4f0345); o `GameClient` do CLIENTE nao (0x4f4a00 so' aceita
               * 1/0x1d4c0/0x1d4c2) -- MEDIDO no R141A: o find devolve 1 e o add
               * devolve 0 com count 0->0.  Passar flag=1 (knob MAPADDFLAG,
               * default 1) deixa o add entrar: e' o mesmo override que o
               * caminho de listen server usa.  MAPADDFLAG=0 volta ao antigo. */
              uint32_t addflag = 1u;
              { const char *f = getenv("MAPADDFLAG"); if (f && *f) addflag = (uint32_t)strtoul(f, 0, 0); }
              bfh_str_build(ls, lv, (uint32_t)strlen(lv));
              bfh_str_build(ms, md, (uint32_t)strlen(md));
              if (bfh_mapdbg_on()){
                  char a[96], b2[96];
                  bfh_dump_str(ls, a, sizeof a); bfh_dump_str(ms, b2, sizeof b2);
                  fprintf(stderr, "[mapadd] built level=\"%s\"(sz=%u cap=%u @0x%08x) mode=\"%s\"(sz=%u cap=%u @0x%08x)\n",
                          a, MR32(ls+0x14u), MR32(ls+0x18u), ls, b2, MR32(ms+0x14u), MR32(ms+0x18u), ms);
                  fflush(stderr);
              }
              c->esp = asp;
              PUSH32(addflag); PUSH32(0); PUSH32(ms); PUSH32(ls);
              PUSH32(0x004e577bu);
              c->ecx = ml;
              sub_0048e15d(c);
              ra = c->eax;
              *c = save;
              after = (uint32_t)bfh_maplist_count();
              fprintf(stderr, "[mapadd] pre-start append(\"%s\",\"%s\") maplist=0x%08x flag=%u -> al=%u count %u -> %u\n",
                      lv, md, ml, addflag, ra & 0xffu, before, after);
              fflush(stderr); }
          }
          if (!*spec) break;
      }
    }
}
void bfh_maplist_add_env(CPU *c){ bfh_mapadd_before_start(c); }
int  bfh_maplist_count_now(void){ return bfh_maplist_count(); }

void sub_004e54c0(CPU *c){
    uint32_t self = c->ecx;
    uint32_t port = MR32(c->esp + 4u), p2 = MR32(c->esp + 8u), p3 = MR32(c->esp + 0xcu);
    bfh_mapfix_run(c);
    bfh_mapadd_before_start(c);
    sub_004e54c0_lifted(c);
    if (bfh_srv_on()){
        fprintf(stderr, "[srv] GameServer::start(0x4e54c0) this=0x%08x portPtr=0x%08x portVal=%u arg2=0x%08x arg3=0x%08x maplist.count=%d -> al=%u eax=0x%08x\n",
                self, port, (port && mem_is_committed(port)) ? MR32(port) : 0xffffffffu, p2, p3,
                bfh_maplist_count(), c->eax & 0xffu, c->eax), fflush(stderr);
        { /* o "network server" que o start cria em this+0x2c (0x590 B, vt 0xe6a594,
             porta default 18567 em +0x458): existe? com que vtable? */
          uint32_t net = mem_is_committed(self + 0x2fu) ? MR32(self + 0x2cu) : 0u;
          fprintf(stderr, "[srv]   this+0x2c(netserver)=0x%08x this+0x6c=0x%08x", net,
                  mem_is_committed(self + 0x6fu) ? MR32(self + 0x6cu) : 0xffffffffu);
          if (net && mem_is_committed(net + 0x4bcu)){
              uint32_t nvt = MR32(net);
              fprintf(stderr, " vt=0x%08x vt+0xc=0x%08x vt+0x10=0x%08x port+0x458=%u",
                      nvt, mem_is_committed(nvt + 0xcu) ? MR32(nvt + 0xcu) : 0u,
                      mem_is_committed(nvt + 0x10u) ? MR32(nvt + 0x10u) : 0u, MR32(net + 0x458u));
          }
          fprintf(stderr, "\n"); fflush(stderr); }
    }
}
void sub_00408d3b(CPU *c){
    uint32_t self = c->ecx;
    if (bfh_srv_on()){
        uint32_t o = MR32(0x116f628u);
        if (o && mem_is_committed(o)){
            uint32_t vt = MR32(o);
            fprintf(stderr, "[srv] pre: [0x116f628]=0x%08x vt=0x%08x vt+0x8=0x%08x vt+0x10=0x%08x vt+0x14=0x%08x\n",
                    o, vt, MR32(vt + 8u), MR32(vt + 0x10u), MR32(vt + 0x14u));
        } else fprintf(stderr, "[srv] pre: [0x116f628]=0x%08x (nulo)\n", o);
        { uint32_t ml = mem_is_committed(0x117656cu) ? MR32(0x117656cu) : 0;
          fprintf(stderr, "[srv] pre: maplist=0x%08x count=%d\n", ml,
                  (ml && mem_is_committed(ml + 0x3fu)) ? (int)MR32(ml + 0x3cu) : -1); }
        fflush(stderr);
    }
    bfh_mapfix_run(c);   /* MAPFIX roda UMA vez, no 0x4e54c0 (ver acima) */
    /* (card t_3f91fbec) o MAPADD antigo que morava AQUI foi removido: ele
     * montava as std::string no rascunho c->esp-0x300 com esp=base+0x100, ou
     * seja 0x100 bytes acima do texto -- e o proprio add/find (que empilha
     * mais que isso) SOBRESCREVIA os dois strings antes de 0x48f30f copia'-los,
     * gravando um elemento com level/mode vazios (medido: built sz=16 ->
     * entryCtor leu sz=100592044).  O MAPADD bom e' bfh_mapadd_before_start(),
     * que roda dentro de 0x4e54c0 com 0x1000 bytes de folga. */
    bfh_mapparse(c);
    { /* SRVFORCE=ded: liga o flag "dedicated" (0x1174d99) que o +dedicated 1
         do jogo liga em 0x40f3fa.  Mede o efeito sem depender do parse de argv. */
      const char *force = getenv("SRVFORCE");
      if (force && strstr(force, "ded") && mem_is_committed(0x1174d99u)){
          fprintf(stderr, "[srv] SRVFORCE: [0x1174d99] %u -> 1\n", MR8(0x1174d99u));
          MR8(0x1174d99u) = 1;
      }
    }
    sub_00408d3b_lifted(c);
    if (bfh_srv_on())
        fprintf(stderr, "[srv] 0x408d3b start this=0x%08x -> al=%u (eax=0x%08x) game=[0x116e390]=0x%08x\n",
                self, c->eax & 0xffu, c->eax,
                (mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0xffffffffu)), fflush(stderr);
}

/* --- probes do "quem carrega o mapa" (card t_3f91fbec) --------------------
 * O caminho de sucesso do GameServer::start (0x4e583a) faz:
 *   maplist->advance()            0x48e0d1
 *   maplist->current(&str)        0x48dad6  (grava o nome do mapa corrente)
 *   if (str.size() != 0)  game->vt+0x20(&str)   = 0x4e8f5f   (size = +0x14)
 * Ou seja: se o nome do mapa corrente (nao o GSLoadLevel) vier VAZIO, o
 * start pula o loadLevel e devolve sucesso assim mesmo -- que e' o sintoma
 * medido (al=1 sem socket).  Estes 3 wrappers dizem onde o fio se rompe.
 * Knob: SRVDBG=1. */
void sub_0048dad6_lifted(CPU *c);
void sub_0048e0d1_lifted(CPU *c);
void sub_004e8f5f_lifted(CPU *c);
void sub_0048d676(CPU *c);
/* le o elemento idx da maplist (deque em maplist+0x20) chamando o accessor do
 * proprio engine, 0x48d676; devolve 0 quando nao ha elemento. */
static uint32_t bfh_maplist_elem(CPU *c, uint32_t ml, uint32_t idx){
    CPU save = *c; uint32_t base = (c->esp - 0x600u) & ~0x0fu, asp = base + 0x400u, elem;
    c->esp = asp;
    PUSH32(idx); PUSH32(0x004e577bu);
    c->ecx = ml;
    sub_0048d676(c);
    elem = c->eax;
    *c = save;
    return elem;
}
void sub_0048dad6(CPU *c){
    uint32_t ml = c->ecx, out = MR32(c->esp + 4u);
    uint32_t elem = 0, idx = 0;
    sub_0048dad6_lifted(c);
    if (bfh_srv_on()){
        char t[96], lv[96], md[96]; bfh_dump_str(out, t, sizeof t);
        if (ml && mem_is_committed(ml + 0x3fu)){
            idx = MR32(ml + 0x1cu);
            elem = bfh_maplist_elem(c, ml, idx);
            bfh_dump_str(elem, lv, sizeof lv);
            bfh_dump_str(elem + 0x1cu, md, sizeof md);
        } else lv[0] = md[0] = 0;
        fprintf(stderr, "[maplist] current(&0x%08x) maplist=0x%08x idx=%d flag85=%u count=%d -> \"%s\""
                        " (proxy=%08x ptr=%08x size=%u cap=%u)"
                        " | elem=0x%08x lvl=\"%s\"(size=%u cap=%u) mode=\"%s\" max=%u\n",
                out, ml, (int)idx, ml ? MR8(ml + 0x85u) : 0u, ml ? (int)MR32(ml + 0x3cu) : -1,
                t, MR32(out), MR32(out + 4u), MR32(out + 0x14u), MR32(out + 0x18u),
                elem, lv, elem ? MR32(elem + 0x14u) : 0u, elem ? MR32(elem + 0x18u) : 0u,
                md, elem ? (unsigned)(MR32(elem + 0x38u) & 0xffffu) : 0u);
        fflush(stderr);
    }
}
void sub_0048e0d1(CPU *c){
    uint32_t ml = c->ecx;
    int idx0 = (int)MR32(ml + 0x1cu), f0 = MR8(ml + 0x85u);
    sub_0048e0d1_lifted(c);
    if (bfh_srv_on()){
        fprintf(stderr, "[maplist] advance(0x48e0d1) maplist=0x%08x idx %d -> %d  flag85 %u -> %u  count=%d\n",
                ml, idx0, (int)MR32(ml + 0x1cu), f0, MR8(ml + 0x85u), (int)MR32(ml + 0x3cu));
        fflush(stderr);
    }
}
void sub_004e8f5f(CPU *c){
    uint32_t self = c->ecx, lv = MR32(c->esp + 4u);
    { extern void win32_load_enter(CPU *); win32_load_enter(c); }   /* card t_8c35fc50 */
    { static int pp = -1; if (pp < 0) pp = getenv("PRESSTOP") ? 1 : 0;
      if (pp){ char t[96]; bfh_dump_str(lv, t, sizeof t);
          fprintf(stderr, "[pp] LOAD entry: Game::loadLevel(0x4e8f5f) this=0x%08x level=\"%s\"\n",
                  self, t); { extern void guest_backtrace(CPU*, int); guest_backtrace(c, 10); } fflush(stderr); } }
    sub_004e8f5f_lifted(c);
    { extern void win32_load_exit(CPU *); win32_load_exit(c); }      /* card t_8c35fc50 */
    { static int pp = -1; if (pp < 0) pp = getenv("PRESSTOP") ? 1 : 0;
      if (pp){ fprintf(stderr, "[pp] LOAD exit: Game::loadLevel -> al=%u\n", c->eax & 0xffu);
               fflush(stderr); } }
    if (bfh_srv_on()){
        char t[96]; uint32_t ml = mem_is_committed(0x117656cu) ? MR32(0x117656cu) : 0u;
        bfh_dump_str(lv, t, sizeof t);
        fprintf(stderr, "[load] Game::loadLevel(0x4e8f5f) this=0x%08x level=\"%s\" -> al=%u  (maplist idx=%d)\n",
                self, t, c->eax & 0xffu, ml ? (int)MR32(ml + 0x1cu) : -1);
        fflush(stderr);
    }
}

/* 0x48f30f = MapList entry builder: __thiscall(ecx=temp(0x54), arg0=level
 * std::string*, arg1=mode std::string*, arg2=maxPlayers) -- copia os dois
 * std::string para temp+0 e temp+0x1c.  Se o elemento do deque nasce com os
 * dois VAZIOS e' aqui que se ve (entrada x saida).  Knob: MAPADDDBG=1. */
void sub_0048f30f_lifted(CPU *c);
void sub_0048f20f_lifted(CPU *c);
void sub_0048f30f(CPU *c){
    uint32_t temp = c->ecx, lv = MR32(c->esp + 4u), md = MR32(c->esp + 8u), mx = MR32(c->esp + 0xcu);
    int on = bfh_mapdbg_on();
    if (on){ static int n = 0; if (n < 40){
        char a[80], b[80];
        bfh_dump_str(lv, a, sizeof a); bfh_dump_str(md, b, sizeof b);
        fprintf(stderr, "[maplist] entryCtor(0x48f30f) temp=0x%08x level=\"%s\"(sz=%u cap=%u @0x%08x) mode=\"%s\"(sz=%u cap=%u @0x%08x) max=%u\n",
                temp, a, lv ? MR32(lv+0x14u) : 0u, lv ? MR32(lv+0x18u) : 0u, lv,
                b, md ? MR32(md+0x14u) : 0u, md ? MR32(md+0x18u) : 0u, md, mx);
        fflush(stderr); n++; } }
    sub_0048f30f_lifted(c);
    if (on){ static int n = 0; if (n < 40){
        char a[80], b[80]; uint32_t t = c->eax ? c->eax : temp;
        bfh_dump_str(t, a, sizeof a); bfh_dump_str(t + 0x1cu, b, sizeof b);
        fprintf(stderr, "[maplist]   entryCtor out=0x%08x level=\"%s\"(sz=%u) mode=\"%s\"(sz=%u) max=%u\n",
                t, a, MR32(t+0x14u), b, MR32(t+0x38u), MR32(t+0x38u) & 0xffffu);
        fflush(stderr); n++; } }
}
void sub_0048f20f(CPU *c){
    uint32_t dst = c->ecx, src = c->edx;
    int on = bfh_mapdbg_on();
    if (on){ static int n = 0; if (n < 40){
        char a[80], b[80];
        bfh_dump_str(src, a, sizeof a); bfh_dump_str(dst, b, sizeof b);
        fprintf(stderr, "[maplist] elemCopy(0x48f20f) dst=0x%08x src=0x%08x srcLvl=\"%s\"(sz=%u) dstBefore=\"%s\"(sz=%u)\n",
                dst, src, a, src ? MR32(src+0x14u) : 0u, b, dst ? MR32(dst+0x14u) : 0u);
        fflush(stderr); n++; } }
    sub_0048f20f_lifted(c);
    if (on){ static int n = 0; if (n < 40){
        char b[80]; bfh_dump_str(dst, b, sizeof b);
        fprintf(stderr, "[maplist]   elemCopy out dst=0x%08x lvl=\"%s\"(sz=%u cap=%u)\n",
                dst, b, dst ? MR32(dst+0x14u) : 0u, dst ? MR32(dst+0x18u) : 0u);
        fflush(stderr); n++; } }
}

/* 0x51415e = o vt+0x14 do objeto [0x116f628] (vt 0xd721b4), chamado por
 * Game::loadLevel 0x4e924d com o nome do nivel: e' o "start level" de
 * verdade.  loadLevel so segue para o caminho bom (0x4e92b4) se ele devolver
 * NAO-ZERO; hoje devolve 0 e o loadLevel aborta em 0x4e1a9e (que e' sempre
 * `xor al,al`).  Aqui se ve se ele sai pelos gates de entrada
 * ([ebx+0x50]/[ebx+0x220], 0x51490c).  Knob: SRVDBG=1. */
void sub_0051415e_lifted(CPU *c);
void bfh_hex32(const char *tag, uint32_t s);
/* (card t_5b4f909d) HOSTMODE=1: o startLevel escolhe a string passada como
 * v_arg1 do script por `[ebx]->vt+0x158` (0x514d8b..0x514d9c):
 *   al != 0 -> "host"  (0xd75b90)   al == 0 -> "client" (0xd75b98)
 * e TODAS as 53 chamadas `Object.create` do GamePlayObjects.con do gpm_tdm
 * estao sob `if v_arg1 == host` (medido no zip do nivel).  No cliente o engine
 * passa "client", entao o script NAO cria nada por desenho; o mundo do cliente
 * vem pela rede.  Este knob troca o slot vt+0x158 por um stub que devolve 1,
 * so' para medir a outra metade: com "host" o script cria as entidades? */
static void bfh_host_ret1(CPU *c){ uint32_t t; POP32(t); c->eip = t; c->eax = 1u; }
void sub_0051415e(CPU *c){
    uint32_t self = c->ecx, lv = MR32(c->esp + 4u);
    /* card t_f0fe5666: PRESSTOP marca QUEM entra no carregamento do nivel (o
     * present para porque ninguem volta a chamar o frame ate' isto retornar). */
    { static int pp = -1; if (pp < 0) pp = getenv("PRESSTOP") ? 1 : 0;
      if (pp){ char t[96]; bfh_dump_str(lv, t, sizeof t);
          fprintf(stderr, "[pp] LOAD entry: LevelManager::startLevel(0x51415e) this=0x%08x "
                          "level=\"%s\" -- a partir daqui o frame nao e' re-entrado. Pilha:\n", self, t);
          { extern void guest_backtrace(CPU*, int); guest_backtrace(c, 10); } fflush(stderr); } }
    { static int hm = -1; if (hm < 0) hm = getenv("HOSTMODE") ? 1 : 0;
      if (hm && self && mem_is_committed(self)){
          uint32_t vt = MR32(self);
          if (vt && mem_is_committed(vt + 0x158u)){
              uint32_t old = MR32(vt + 0x158u), cave = 0x0E001000u;
              void dispatch_patch(uint32_t, void (*)(CPU *));
              mem_commit(cave, 0x1000u);
              dispatch_patch(cave, bfh_host_ret1);
              MR32(vt + 0x158u) = cave;
              fprintf(stderr, "[hostmode] self=%08x vt=%08x vt+158: %08x -> %08x (ret 1)\n",
                      self, vt, old, cave); fflush(stderr);
          } } }
    { static int on = -1;                          /* card t_8aec2556 */
      if (on < 0) on = getenv("LEVELDBG") ? 1 : 0;
      if (on){ fprintf(stderr, "[leveldbg] startLevel ENTRADA this=0x%08x lv=0x%08x\n", self, lv);
               bfh_hex32("entrada", lv); } }
    int f50 = (self && mem_is_committed(self + 0x50u)) ? MR8(self + 0x50u) : -1;
    int f220 = (self && mem_is_committed(self + 0x220u)) ? MR8(self + 0x220u) : -1;
    int f9c = (self && mem_is_committed(self + 0x9cu)) ? MR8(self + 0x9cu) : -1;
    { /* SRVFORCE=ded aplicado TAMBEM aqui: o startLevel decide entre o caminho
         dedicado (0x51499f `call 0x46659c` = [0x1174d99]) e o caminho do
         front end/SwiffHost ANTES de o start do servidor (0x408d3b) rodar --
         sem isso a sonda de la chega tarde e o nivel cai no caminho de
         loading screen.  Knob: SRVFORCE=ded. */
      const char *force = getenv("SRVFORCE");
      if (force && strstr(force, "ded") && MR8(0x1174d99u) == 0){
          MR8(0x1174d99u) = 1;
          if (bfh_srv_on()){ fprintf(stderr, "[level] SRVFORCE: [0x1174d99] 0 -> 1 antes do startLevel\n"); fflush(stderr); }
      } }
    if (bfh_srv_on()){ fprintf(stderr, "[level] ded(0x1174d99)=%u\n", MR8(0x1174d99u)); fflush(stderr); }
    if (bfh_srv_on()){
        uint32_t con = mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0u;
        uint32_t cv = (con && mem_is_committed(con)) ? MR32(con) : 0u;
        fprintf(stderr, "[level] console(0x11df164)=0x%08x vt=0x%08x vt14=0x%08x vt14valid=%d\n",
                con, cv, (cv && mem_is_committed(cv + 0x14u)) ? MR32(cv + 0x14u) : 0u,
                (cv && mem_is_committed(cv + 0x14u) && MR32(cv + 0x14u) >= 0x401000u && MR32(cv + 0x14u) < 0xd1e9afu) ? 1 : 0);
        fflush(stderr);
    }
    sub_0051415e_lifted(c);
    { static int pp = -1; if (pp < 0) pp = getenv("PRESSTOP") ? 1 : 0;
      if (pp){ fprintf(stderr, "[pp] LOAD exit: startLevel -> eax=0x%08x al=%u\n",
                      c->eax, c->eax & 0xffu); fflush(stderr); } }
    { static int on = -1;                          /* card t_8aec2556 */
      if (on < 0) on = getenv("LEVELDBG") ? 1 : 0;
      if (on){ fprintf(stderr, "[leveldbg] startLevel SAIDA self=0x%08x\n", self);
               bfh_hex32("saida  ", lv); } }
    if (bfh_srv_on()){
        char t[96]; bfh_dump_str(lv, t, sizeof t);
        uint32_t vt = (self && mem_is_committed(self)) ? MR32(self) : 0u;
        fprintf(stderr, "[level] startLevel(0x51415e) this=0x%08x level=\"%s\" f50=%d f220=%d f9c=%d vt=0x%08x v374=0x%08x v380=0x%08x "
                "df15c=0x%08x df160=0x%08x df164=0x%08x -> al=%u\n",
                self, t, f50, f220, f9c, vt,
                (vt && mem_is_committed(vt + 0x374u)) ? MR32(vt + 0x374u) : 0u,
                (vt && mem_is_committed(vt + 0x380u)) ? MR32(vt + 0x380u) : 0u,
                mem_is_committed(0x11df15cu) ? MR32(0x11df15cu) : 0xffffffffu,
                mem_is_committed(0x11df160u) ? MR32(0x11df160u) : 0xffffffffu,
                mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0xffffffffu,
                c->eax & 0xffu);
        fflush(stderr);
    }
}

/* --- layout do FileManager (card t_ff5db702) ------------------------------
 * 0x804dc2 (vt+0x50 = FileManager::open) resolve o caminho em duas listas:
 *   this+0x0c  std::map<head> de PREFIXO/MOUNT POINT -> vetor de archives
 *              (size em this+0x10; 0x804a1b procura a chave e devolve o vetor)
 *   this+0x60  std::list<head> de SEARCH PATHS (no->+8 = std::string); o
 *              open junta (0x803ee4) e testa com [this+0x14]->vt+0x1c
 *   this+0x14  o objeto de filesystem (vt+0x1c = existe?, vt+0x2c = abre)
 *   this+0x6c/+0x6d  flags (0x803ec4 = vt+0x78 grava +0x6d)
 * Knob: FILEDBG=1.
 */
static void bfh_filemgr_dump(const char *tag, uint32_t self){
    if (!self || !mem_is_committed(self + 0x70u)){
        fprintf(stderr, "[file] %s this=0x%08x INVALIDO\n", tag, self); return; }
    uint32_t vt = MR32(self), maphead = MR32(self + 0xcu), mapsize = MR32(self + 0x10u);
    uint32_t fs = MR32(self + 0x14u), fsvt = (fs && mem_is_committed(fs)) ? MR32(fs) : 0u;
    uint32_t lhead = MR32(self + 0x60u);
    fprintf(stderr, "[file] %s this=0x%08x vt=0x%08x mapHead=0x%08x mapSize=%u fs=0x%08x fsVt=0x%08x "
            "listHead=0x%08x b6c=%02x b6d=%02x b6e=%02x b6f=%02x\n",
            tag, self, vt, maphead, mapsize, fs, fsvt, lhead,
            MR8(self + 0x6cu), MR8(self + 0x6du), MR8(self + 0x6eu), MR8(self + 0x6fu));
    if (lhead && mem_is_committed(lhead + 8u)){
        uint32_t n = MR32(lhead), i = 0;
        while (n && n != lhead && i < 12u && mem_is_committed(n + 0x20u)){
            char t[128]; bfh_dump_str(n + 8u, t, sizeof t);
            fprintf(stderr, "[file]   searchpath[%u] node=0x%08x path=\"%s\"\n", i, n, t);
            n = MR32(n); i++;
        }
        fprintf(stderr, "[file]   searchpaths=%u%s\n", i, (n && n != lhead) ? " (truncado)" : "");
    }
    /* vetor de archive handlers (this+0x1c..+0x20): e' o que o mount usa via
     * vt+0x74 (0x80461a) para criar o ZipArchive. Vazio = monta nada. */
    if (mem_is_committed(self + 0x24u)){
        uint32_t hb = MR32(self + 0x1cu), he = MR32(self + 0x20u);
        uint32_t hn = (he > hb) ? (he - hb) / 4u : 0u;
        fprintf(stderr, "[file]   handlers begin=0x%08x end=0x%08x -> %u\n", hb, he, hn);
        for (uint32_t i = 0; i < hn && i < 8u; i++){
            uint32_t o = hb + i * 4u;
            if (!mem_is_committed(o)) break;
            uint32_t p = MR32(o), vt = (p && mem_is_committed(p)) ? MR32(p) : 0u;
            fprintf(stderr, "[file]     handler[%u]=0x%08x vt=0x%08x extFn=0x%08x openFn=0x%08x\n",
                    i, p, vt,
                    (vt && mem_is_committed(vt + 0x14u)) ? MR32(vt + 0x14u) : 0u,
                    (vt && mem_is_committed(vt + 0x10u)) ? MR32(vt + 0x10u) : 0u);
        }
    }
    fflush(stderr);
}

/* 0x805922 = [0x11d99d0]->vt+0x7c do startLevel: o "mount archive"
 * (recebe o caminho "<dir>/server.zip", o prefixo e 1).  Se ele falhar, o
 * loadTemplates("Objects/") seguinte nao acha nada e o startLevel devolve 0.
 * Knob: SRVDBG=1. */
int g_bfh_in_mount;   /* definido mais abaixo; liga o dump do fs.exists */
void sub_00805922_lifted(CPU *c);
void sub_00805922(CPU *c){
    uint32_t self = c->ecx, p = MR32(c->esp + 4u), pre = MR32(c->esp + 8u), f = MR32(c->esp + 0xcu);
    /* MOUNTFIX=1: o mount se recusa quando FileManager+0x6d == 0, com a
     * mensagem "not supported in runtime" (FileManager.cpp:0x250).  Este knob
     * mede se esse flag e' o UNICO bloqueio do mount (o caminho bom imprimiria
     * "Loading Templates.." e leria Levels/<lvl>/server.zip). */
    { static int on = -1; if (on < 0) on = getenv("MOUNTFIX") ? 1 : 0;
      if (on && self && mem_is_committed(self + 0x6du) && MR8(self + 0x6d) == 0){
          MR8(self + 0x6d) = 1;
          fprintf(stderr, "[mount] MOUNTFIX: FileManager+0x6d 0 -> 1 (this=0x%08x)\n", self); fflush(stderr); } }
    { static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
      if (on) bfh_filemgr_dump("pre-mount", self); }
    g_bfh_in_mount = 1;
    sub_00805922_lifted(c);
    g_bfh_in_mount = 0;
    /* (card t_698a6c10) o zip que o engine acabou de montar passa a responder
     * TAMBEM na raiz do mod -- sem knob (ver fileio.c:pm_note_level_zip). */
    { extern int bfh_pack_add_level_root(const char *);
      char z[192];
      if (p){ bfh_dump_str(p, z, sizeof z); if (z[0]) bfh_pack_add_level_root(z); } }
    { static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
      if (on) bfh_filemgr_dump("pos-mount", self); }
    if (bfh_srv_on()){
        char a[160], b[80]; bfh_dump_str(p, a, sizeof a); bfh_dump_str(pre, b, sizeof b);
        fprintf(stderr, "[mount] archive(0x805922) this=0x%08x vt=0x%08x path=\"%s\" prefix=\"%s\" flag=%u -> al=%u (eax=0x%08x)\n",
                self, (self && mem_is_committed(self)) ? MR32(self) : 0u, a, b, f, c->eax & 0xffu, c->eax);
        fflush(stderr);
    }
}
/* 0x804dc2 = FileManager::open (vt+0x50).  args: [esp+4]=&out (std::string),
 * [esp+8]=&path (std::string), [esp+0xc]=flag.  flag != 0 pula o mapa de mount
 * points (this+0x0c) e vai direto na lista de search paths (this+0x60): junta
 * (0x803ee4), testa com [this+0x14]->vt+0x1c e devolve o caminho resolvido na
 * string de saida; sem hit devolve "" (size 0).  Knob: FILEDBG=1. */
/* (card t_33e73ec6) CADEIA POR EBP.  O guest_backtrace() de dispatch.c varre a
 * pilha LINEARMENTE procurando dwords que "parecem" endereco de codigo -- serve
 * para achar o call site, mas nao diz quem chamou quem: no R373A o frame [1] de
 * um open(".dds") saiu 0x7020c2bd, que e' o endereco de retorno de um rfind DENTRO
 * da mesma funcao (lixo de pilha), nao o chamador.  Aqui andamos a cadeia de EBP
 * (todo corpo MSVC9 deste binario faz push ebp/mov ebp,esp), que da' os chamadores
 * REAIS -- e' o que nomeia quem monta o nome do asset. */
uint32_t module_nearest_fn(uint32_t addr, const char **mod);   /* module.c */
static void bfh_bt_fp(CPU *c, int maxn, uint32_t extra_ra){
    uint32_t bp = c->ebp, sp = c->esp;
    fprintf(stderr, "    cadeia EBP (ebp=0x%08x esp=0x%08x):\n", bp, sp);
    { const char *mn = 0; uint32_t mf = module_nearest_fn(extra_ra, &mn);
      if (extra_ra - DISPATCH_TEXT_BASE < DISPATCH_TEXT_SIZE)
          fprintf(stderr, "      [%2d] ret 0x%08x   (exe sub_%08x ?)\n", 0, extra_ra, extra_ra);
      else if (mf)
          fprintf(stderr, "      [%2d] ret 0x%08x   (%s sub_%08x + 0x%x)\n", 0, extra_ra, mn, mf, extra_ra - mf);
      else
          fprintf(stderr, "      [%2d] ret 0x%08x\n", 0, extra_ra); }
    for (int i = 1; i <= maxn; i++){
        if (bp <= sp || bp > sp + 0x20000u || (bp & 3u)) break;
        if (!mem_is_committed(bp) || !mem_is_committed(bp + 4u)) break;
        uint32_t nb = MR32(bp), ra = MR32(bp + 4u);
        if (!ra) break;
        { const char *mn = 0; uint32_t mf = module_nearest_fn(ra, &mn);
          if (ra - DISPATCH_TEXT_BASE < DISPATCH_TEXT_SIZE)
              fprintf(stderr, "      [%2d] ret 0x%08x   (exe sub_%08x + 0x%x)\n",
                      i, ra, ra, 0);
          else if (mf)
              fprintf(stderr, "      [%2d] ret 0x%08x   (%s sub_%08x + 0x%x)\n", i, ra, mn, mf, ra - mf);
          else
              fprintf(stderr, "      [%2d] ret 0x%08x   (fora de modulo)\n", i, ra); }
        if (nb <= bp) break;
        bp = nb;
    }
    fflush(stderr);
}
int g_bfh_in_mount = 0;
/* (card t_33e73ec6) 0x70005f83 = `TextureManager::getTexture(name, dir, u,v,w,h,..)`
 * do RendDX9 (corpo fundido: comeca em 0x70038380, `ret 0x1c`; o NOME entra como
 * std::string POR VALOR, 0x1c bytes na area de argumentos).
 *
 * RESULTADO MEDIDO (R373A..R379A, ver R380_EVIDENCIA.md): o nome chega COMPLETO
 * (54 chars, `Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,`, medido no
 * str_assign: n=54 em 0x70034e29 e na copia por valor em 0x70034eff).  Quem joga
 * o nome fora e' o PROPRIO engine: no caminho "nao esta no mapa"
 * (0x10038445..0x100384e6) ele so' monta `nome + "_" + <sufixo> + ".dds"` quando
 * o sufixo (`[this+0xfc]`, _Mysize em `[this+0x110]`) NAO e' vazio; com sufixo
 * vazio chama o resolvedor 0x7000289c com a string VAZIA -> `".dds"`/`".tga"`.
 * E o sufixo e' vazio por configuracao: `texturemanager.customTextureSuffix ""`
 * no `InitLogic.con` de todo nivel.  Ou seja: nao ha' basename perdido.
 *
 * Para re-medir: `objcopy --redefine-sym sub_70005f83=sub_70005f83_lifted` no
 * /tmp/rdxobj/shard_0008.o (ou RDXOBJ privado) e compilar com
 * -DBFH_GETTEXTURE_PROBE.  Sem isso o wrapper nao existe e o link fica igual ao
 * de todos os outros workers.  Knob: TEXDBG=1. */
#ifdef BFH_GETTEXTURE_PROBE
void sub_70005f83_lifted(CPU *c);
void sub_70005f83(CPU *c){
    { static int on = -1;
      if (on < 0) on = getenv("TEXDBG") ? 1 : 0;
      if (on){
          uint32_t name = MR32(c->esp + 4u);      /* arg1 = std::string por valor */
          uint32_t sz = 0, res = 0, dp = 0;
          char t[160]; t[0] = 0;
          if (name && mem_is_committed(name + 0x18u)){
              sz = MR32(name + 0x14u); res = MR32(name + 0x18u);
              if (res <= 0x1000u && sz < 150u){
                  dp = (res <= 15u) ? name + 4u : MR32(name + 4u);
                  if (dp && mem_is_committed(dp)){
                      uint32_t i;
                      for (i = 0; i < sz; i++){
                          uint8_t ch = mem_is_committed(dp + i) ? MR8(dp + i) : 0;
                          t[i] = (ch >= 32 && ch < 127) ? (char)ch : '?';
                      }
                      t[i] = 0;
                  } else t[0] = 0;
              } else snprintf(t, sizeof t, "<sz=%u res=%u>", sz, res);
          }
          fprintf(stderr, "[tex] getTexture(arg1=%08x sz=%u) = \"%s\" ret@%08x\n",
                  name, sz, t, MR32(c->esp));
          { /* (card t_33e73ec6) [this+0x110] escolhe o caminho que MONTA o nome
             * (0x10038463: se ==0 pula a construcao e o resolvedor recebe a
             * string VAZIA).  +0xfc e' a string que entra no sufixo "_"+s+"". */
            uint32_t th = c->ecx, fl = 0, fsz = 0, fcap = 0;
            char ft[80]; ft[0] = 0;
            if (th && mem_is_committed(th + 0x110u)) fl = MR32(th + 0x110u);
            if (th && mem_is_committed(th + 0xfc + 0x18u)){
                fsz = MR32(th + 0xfc + 0x14u); fcap = MR32(th + 0xfc + 0x18u);
                uint32_t dp2 = (fcap <= 15u) ? th + 0xfc + 4u : MR32(th + 0xfc + 4u);
                if (fsz < 60u && dp2 && mem_is_committed(dp2)){
                    uint32_t i2; for (i2 = 0; i2 < fsz; i2++){
                        uint8_t ch = mem_is_committed(dp2 + i2) ? MR8(dp2 + i2) : 0;
                        ft[i2] = (ch >= 32 && ch < 127) ? (char)ch : '?'; }
                    ft[i2] = 0; } }
            fprintf(stderr, "[tex]   this=%08x [this+0x110]=%u [+0xfc] sz=%u cap=%u \"%s\"\n",
                    th, fl, fsz, fcap, ft); }
          fflush(stderr);
      } }
    sub_70005f83_lifted(c);
}
#endif /* BFH_GETTEXTURE_PROBE */
/* (card t_698a6c10) 0x804abf = FileManager::vt+0x18.  O OldConsole abre o
 * script .con por AQUI (0x81f407 -> vt+0x1c8? nao: vt+0x18(path,2,0,2)), e nao
 * pelo vt+0x50 (open, que serve dados).  Sem este wrapper, "o script nao abre"
 * e "abriu e nao executou" sao indistinguiveis -- e o eax daqui e' o proprio
 * `setne al` que o console devolve.  Knob: SCRDBG=1. */
void sub_00804abf_lifted(CPU *c);
char g_bfh_cur_con[192];   /* card t_5e62cfe8: ultimo .con aberto */
void sub_00804abf(CPU *c){
    /* (card t_5b4f909d) O 1o argumento NAO esta em [esp]: a convencao do lift e'
     * a mesma dos outros wrappers deste arquivo ([esp] = endereco de retorno,
     * [esp+4] = arg1 -- ver sub_00805922/sub_00804dc2).  O wrapper do card
     * anterior lia [esp] e por isso media "3011 chamadas com o 1o argumento
     * vazio": estava lendo o proprio endereco de retorno como ponteiro de
     * std::string. */
    uint32_t self = c->ecx, path = MR32(c->esp + 4u), ret = MR32(c->esp);
    sub_00804abf_lifted(c);
    { static int on = -1; if (on < 0) on = getenv("SCRDBG") ? 1 : 0;
      char t[192]; t[0] = 0; if (path) bfh_dump_str(path, t, sizeof t);
      if (strstr(t, ".con"))
          snprintf(g_bfh_cur_con, sizeof g_bfh_cur_con, "%s", t);
      if (on || strstr(t, ".con")){
          fprintf(stderr, "[script] vt+0x18 this=0x%08x path=\"%s\" -> 0x%08x ret=%08x\n",
                  self, t, c->eax, ret), fflush(stderr);
          /* (card t_33e73ec6) comparacao do caminho que FUNCIONA: o .mesh do
           * nivel chega aqui com nome completo (Levels\...\dirtroadNN_compiled
           * .mesh).  A cadeia EBP nomeia quem o pede -- e' o par de referencia
           * para o ".dds" que sai sem basename. */
          if (strstr(t, ".mesh") && getenv("OPENBT")){
              fprintf(stderr, "[script] cadeia do .mesh (referencia):\n");
              bfh_bt_fp(c, 10, ret); }
          if (strstr(t, ".con")){ extern void guest_backtrace(CPU*, int);
              fprintf(stderr, "[script] cadeia do .con:\n"); guest_backtrace(c, 10); fflush(stderr); }
          /* (card t_5b4f909d) O objeto devolvido por vt+0x18 e' a "entrada de
           * arquivo" que o console le: 0x81f01d -> [obj]->vt+0x38 (tamanho) e
           * 0x81effa -> [obj]->vt+0x10 (leitura).  Se esses slots nao tiverem
           * corpo liftado, o tamanho volta 0 e o console descarta o script SEM
           * erro visivel.  Imprime o vt e os slots para GTRACE/dispatch.
           * (card t_5b4f909d) O gate `mem_is_committed(c->eax)` escondia tudo:
           * medido que HEAPSCAN ve objetos vivos no mesmo heap (NetSocket=2,
           * NetClient=1) mas este objeto nao sai no bitmap -- entao o dump do
           * vt/slots tem de ser por leitura guardada, nao por pagina. */
          if (strstr(t, ".con") && c->eax){
              extern void (*guest_fn_at_addr(uint32_t))(void *);
              uint32_t o = c->eax, ovt = 0, f4 = 0, f8 = 0, fc = 0, f10 = 0, f14 = 0, f38 = 0;
              if (mem_is_committed(o)) ovt = MR32(o);
              if (mem_is_committed(o + 0xcu)) { f4 = MR32(o + 4u); f8 = MR32(o + 8u); fc = MR32(o + 0xcu); }
              if (ovt && mem_is_committed(ovt + 0x10u)) f10 = MR32(ovt + 0x10u);
              if (ovt && mem_is_committed(ovt + 0x14u)) f14 = MR32(ovt + 0x14u);
              if (ovt && mem_is_committed(ovt + 0x38u)) f38 = MR32(ovt + 0x38u);
              fprintf(stderr, "[script]   obj=%08x committed=%d vt=%08x +4=%08x +8=%08x +c=%08x"
                              " | vt+10=%08x(%s) vt+14=%08x vt+38=%08x(%s)\n",
                      o, mem_is_committed(o) ? 1 : 0, ovt, f4, f8, fc,
                      f10, (f10 && guest_fn_at_addr(f10)) ? "lift" : "NO",
                      f14, f38, (f38 && guest_fn_at_addr(f38)) ? "lift" : "NO");
              fflush(stderr);
              /* (card t_5b4f909d) A vtable do Console nomeia o resto da cadeia:
               * 0x80c9f7 chama vt+0x8 com o buffer do script (8 args) e
               * 0x808d80 usa vt+0x94/vt+0x98.  Imprime os slots UMA vez. */
              if (strstr(t, "GamePlayObjects.con")){
                  static int once;
                  uint32_t cs = mem_is_committed(0x112fe80u) ? MR32(0x112fe80u) : 0u;
                  if (!once && cs && mem_is_committed(cs)){
                      uint32_t cvt = MR32(cs);
                      once = 1;
                      fprintf(stderr, "[console] obj=%08x vt=%08x", cs, cvt);
                      for (uint32_t k = 0; k <= 0x40u; k += 4u)
                          fprintf(stderr, " [%02x]=%08x", k,
                                  (cvt && mem_is_committed(cvt + k)) ? MR32(cvt + k) : 0u);
                      fprintf(stderr, "\n[console] ");
                      for (uint32_t k = 0x90u; k <= 0xa0u; k += 4u)
                          fprintf(stderr, " [%02x]=%08x", k,
                                  (cvt && mem_is_committed(cvt + k)) ? MR32(cvt + k) : 0u);
                      fprintf(stderr, "\n"); fflush(stderr);
                  } }
          }
      } }
}
/* (card t_5b4f909d) 0x80d9e1 = Console::vt+0x8 = EXECUTOR do texto de script.
 * A cadeia medida: 0x515072 -> [0x112fe80]->vt+0x24 (0x80c2c1) -> abre o .con
 * (FileManager::vt+0x18, 73639 bytes lidos) -> 0x80c9f7 chama vt+0x8 com o
 * BUFFER do texto -> aqui: istringstream (0x12b9538) + laco de getline em
 * 0x80de28.  Sem esta probe, "o script foi lido mas nao executado" e "executou
 * e nao criou nada" sao indistinguiveis.  Knob: EXECDBG=1 (1 = uma linha por
 * chamada com o inicio do texto; 2 = idem + argumentos crus). */
void sub_0080d9e1_lifted(CPU *c);
static void bfh_script_text(uint32_t p, char *out, size_t on){
    out[0] = 0;
    if (!p || !on) return;
    uint32_t d = p, n = 0;
    /* o console passa um std::string* (ctor em 0x12b9538 e'
     * basic_istringstream(const basic_string&, int)); MSVC9: _Bx em +4
     * (ponteiro qdo _Myres>15, senao o proprio buffer), _Mysize em +0x14,
     * _Myres em +0x18.  Um .con de nivel tem 73 KB, entao o teto de _Myres
     * nao pode ser pequeno. */
    if (mem_is_committed(p + 0x18u)){
        uint32_t sz = MR32(p + 0x14u), res = MR32(p + 0x18u);
        if (res <= 0x400000u && sz <= res){
            d = (res <= 15u) ? p + 4u : MR32(p + 4u);
            n = sz;
        }
    }
    if (!n){
        if (!mem_is_committed(d)) return;
        while (n + 1u < on && mem_is_committed(d + n) && MR8(d + n) && MR8(d + n) != 0x0a) n++;
    }
    if (n >= on) n = (uint32_t)on - 1u;
    if (!mem_is_committed(d)) { out[0] = 0; return; }
    for (uint32_t i = 0; i < n; i++){
        uint8_t ch = MR8(d + i);
        out[i] = (ch >= 32 && ch < 127) ? (char)ch : ' ';
    }
    out[n] = 0;
}
/* o executor: imprime as 3 primeiras linhas de cada um dos 4 primeiros
 * scripts (e um contador global), para casar com o texto do .con no zip. */
void sub_0080d9e1(CPU *c){
    uint32_t a1 = MR32(c->esp + 4u);
    { static int on = -1, n = 0;
      if (on < 0) on = getenv("EXECDBG") ? atoi(getenv("EXECDBG")) : 0;
      n++;
      if (on && n <= 6){
          char t[200];
          bfh_script_text(a1, t, sizeof t);
          fprintf(stderr, "[exec] #%d Console::executeBuffer a1=%08x a2=%08x a3=%u a4=%u a5=%u txt=\"%s\"\n",
                  n, a1, MR32(c->esp + 8u), MR32(c->esp + 0xcu), MR32(c->esp + 0x10u),
                  MR32(c->esp + 0x14u), t);
          fflush(stderr);
      } else if (on > 1){
          fprintf(stderr, "[exec] #%d a1=%08x a2=%08x a3=%u a4=%u\n", n, a1,
                  MR32(c->esp + 8u), MR32(c->esp + 0xcu), MR32(c->esp + 0x10u));
          fflush(stderr);
      }
      sub_0080d9e1_lifted(c);
      if (on) { fprintf(stderr, "[exec] #%d -> eax=%08x\n", n, c->eax); fflush(stderr); }
    }
}
/* (card t_97049c84) 0x809514 = o SPLITTER DE ARGUMENTOS do Console:
 * `int Console::splitArgs(istream *is, std::string *argEnd, std::string *args,
 *                         int argsMax, std::string *errOut, int mode)`.
 * Ele faz `*is >> std::ws` (0x80957c) e depois le' char a char com
 * `istream::get()`, montando um token por argumento (aspas duplas agrupam).
 * Devolve o NUMERO de argumentos, ou **-1** quando um token sai vazio
 * (0x8095f8 -> 0x8096f8 -> 0x809722 `or eax,-1`) -- e 0x80a45a traduz isso em
 * `return 2` em 0x80aa67 (`jl 0x80a801`), sem mensagem e ANTES do lookup do
 * registro de comandos.  Knob SDBG=1. */
void sub_00809514_lifted(CPU *c);
/* (card t_a1092b67) OTRK=1: traco por BLOCO do splitter de argumentos.  O corpo
 * liftado esta em gen/all2/shard_0001.c (sub_00809514) e cada label chama
 * bfh_otrk() -- e' o unico jeito de ver QUAL ramo o guest toma (o `.o` guardado
 * em /tmp/bfhobj4 e' recompilado a partir desse .c).  Despeja o estado que o
 * codigo consulta: flag em -0x2d (aspas), contador em -0x34, _Mysize do token
 * atual ([ebx+0x14]), o byte de estado do istream ([[esi]+4]+esi+8) e o cursor
 * da side table do HLE. */
void bfh_otrk(const char *lab, CPU *c){
    static int on = -1; static long n;
    if (on < 0) on = getenv("OTRK") ? atoi(getenv("OTRK")) : 0;
    if (!on) return;
    { long max = 4000; const char *e = getenv("OTRKMAX"); if (e) max = atol(e);
      if (n++ > max) return; }
    {
        uint32_t ebx = c->ebx, esi = c->esi, tok = 0xdeadbeefu, st = 0xdeadbeefu;
        int flag = -1, pos = -1, tn = -1;
        if (ebx && mem_is_committed(ebx + 0x17u)) tok = MR32(ebx + 0x14u);
        if (esi && mem_is_committed(esi + 0xbu)){
            uint32_t o = MR32(MR32(esi) + 4u) + esi + 8u;
            if (mem_is_committed(o)) st = MR8(o);
            { extern uint32_t ms_ss_probe(uint32_t, char*, int); extern int ms_ss_tn(uint32_t);
              char tmp[8]; pos = (int)ms_ss_probe(esi, tmp, 1); tn = ms_ss_tn(esi); }
        }
        if (mem_is_committed(c->ebp + 0xffffffd3u)) flag = MR8(c->ebp + 0xffffffd3u);
        fprintf(stderr, "[otrk] %-12s eax=%08x flag=%d cnt=%u token=%u state=%02x pos=%d/%d ebx=%08x\n",
                lab, c->eax, flag, MR32(c->ebp + 0xffffffccu), tok,
                (st == 0xdeadbeefu) ? 0xeeu : st, pos, tn, ebx);
        fflush(stderr);
    }
}
void sub_00809514(CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("SDBG") ? atoi(getenv("SDBG")) : 0;
    if (!on){ sub_00809514_lifted(c); return; }
    {
        uint32_t is = MR32(c->esp + 4u), pend = MR32(c->esp + 8u);
        uint32_t pargs = MR32(c->esp + 0xcu), nmax = MR32(c->esp + 0x10u);
        uint32_t perr = MR32(c->esp + 0x14u), mode = MR32(c->esp + 0x18u);
        char msg[200];
        extern uint32_t ms_ss_probe(uint32_t, char*, int);
        char pre[100], post[100];
        uint32_t p0 = 0xFFFFFFFFu, p1 = 0xFFFFFFFFu;
        msg[0] = 0;
        /* (card t_a1092b67) NOTA: o errText TEM de ser lido DEPOIS do corpo --
         * este wrapper lia antes e portanto imprimia sempre "" (foi por isso que
         * R367 concluiu "caminho silencioso 0x8095f8": falso, o splitter estava
         * em 0x809707 "no closing '\"'"). */
        if (on > 1) p0 = ms_ss_probe(is, pre, sizeof pre);
        sub_00809514_lifted(c);
        if (perr) bfh_dump_str(perr, msg, sizeof msg);
        if (on > 1 || (on == 1 && (int)c->eax < 0)){
            fprintf(stderr, "[split] is=%08x argEnd=%08x args=%08x max=%u err=%08x m=%u -> %d"
                            " (errText=\"%s\")", is, pend, pargs, nmax, perr, mode,
                    (int)c->eax, msg);
            if (on > 1){
                p1 = ms_ss_probe(is, post, sizeof post);
                fprintf(stderr, " pos=%d->%d from=\"%s\" to=\"%s\"", (int)p0, (int)p1, pre, post);
            }
            if ((int)c->eax > 0 && pargs){
                for (int k = 0; k < (int)c->eax && k < 4; k++){
                    char a[80]; a[0] = 0;
                    bfh_dump_str(pargs + (uint32_t)k * 0x1cu, a, sizeof a);
                    fprintf(stderr, " a[%d]=\"%s\"", k, a);
                }
            }
            fprintf(stderr, "\n");
            fflush(stderr);
        }
    }
}

/* (card t_97049c84) 0x863cc4 = o LOOKUP do registro de comandos do console:
 * `ConsoleCommandManager::find(std::string *out, std::string *name)` chamado de
 * 0x80b210 com ecx = [0x113199c] (o objeto estatico em 0x11df1d0, ctor
 * sub_00863ff6 via o thunk de init sub_00cf6ac0).
 *
 * O instrumento que o card pedia -- `GTRACE=0080a45a` -- nao pode funcionar
 * (call site DIRETO em 0x80dbba) e o knob DCON que ja existia imprime o
 * `ebp+8` ANTES do __SEH_prolog4, isto e, o frame do CHAMADOR: por isso ele
 * mostra `lookup "" . ""` para tudo.  Aqui os argumentos sao lidos da PILHA
 * (esp+4/esp+8) antes do corpo, e o resultado (eax) depois.
 *
 * Dentro da funcao: key = *arg0 + *arg1 (0x863be2 = operator+), e o std::map
 * fica em this+0xc (_Myhead em +0x10, _Mysize em +0x14; node de 0x30 B com
 * key em +0xc e value em +0x28).  O caminho de erro e' "Unknown object or
 * method!" quando o find devolve 0.
 *
 * Knob FINDDBG: 1 = uma linha por lookup (ecx, arg0, arg1, retorno);
 * 2 = idem + despeja as primeiras 60 chaves do mapa (uma vez). */
void sub_00863cc4_lifted(CPU *c);
static void bfh_map_keys(uint32_t reg, int maxn){
    if (!reg || !mem_is_committed(reg + 0x17u)) return;
    uint32_t head = MR32(reg + 0x10u), sz = MR32(reg + 0x14u);
    fprintf(stderr, "[find] mapa: _Myhead=%08x _Mysize=%u\n", head, sz);
    if (!head || !mem_is_committed(head + 0x2fu)) return;
    /* in-order a partir da RAIZ (_Myhead->_Left = [head]), nao do proprio head */
    uint32_t st[64]; int sp = 0;
    uint32_t n = MR32(head);
    int shown = 0;
    while ((n && n != head) || sp){
        while (n && n != head && mem_is_committed(n) && !MR8(n + 0x2du)){
            if (sp < 64) st[sp++] = n;
            n = MR32(n);
        }
        if (!sp) break;
        n = st[--sp];
        {
            uint32_t s = MR32(n + 0x20u), cap = MR32(n + 0x24u);
            uint32_t p = (cap >= 0x10u) ? MR32(n + 0x10u) : n + 0x10u;
            char b[80]; unsigned k = 0;
            if (s > 60u) s = 60u;
            for (; k < s && mem_is_committed(p + k); k++){
                unsigned ch = MR8(p + k);
                b[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
            }
            b[k] = 0;
            fprintf(stderr, "[find]   key[%d] = \"%s\"  val=%08x\n", shown, b,
                    (mem_is_committed(n + 0x2bu)) ? MR32(n + 0x28u) : 0u);
            shown++;
        }
        if (shown >= maxn) break;
        n = MR32(n + 8u);
        if (n && mem_is_committed(n) && MR8(n + 0x2du)) n = 0;
    }
    fflush(stderr);
}
void sub_00863cc4(CPU *c){
    static int on = -1, dumped = 0;
    if (on < 0) on = getenv("FINDDBG") ? atoi(getenv("FINDDBG")) : 0;
    if (!on){ sub_00863cc4_lifted(c); return; }
    {
        uint32_t reg = c->ecx;
        uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u);
        char s0[160], s1[160];
        s0[0] = s1[0] = 0;
        if (a0) bfh_dump_str(a0, s0, sizeof s0);
        if (a1) bfh_dump_str(a1, s1, sizeof s1);
        sub_00863cc4_lifted(c);
        fprintf(stderr, "[find] reg=%08x \"%s\" + \"%s\" -> %08x\n", reg, s0, s1, c->eax);
        fflush(stderr);
        if (on > 1 && !dumped){ dumped = 1; bfh_map_keys(reg, 60); }
    }
}

/* (card t_97049c84) 0x80a45a = Console::execLine(this=ecx, std::string *line,
 * void *scope, int mode) -> int, `ret 0xc`.  E' o RESOLVEDOR de UMA linha:
 *  - 0x80a45a..0x80a4b3: hook [console+0x908] (se existir e devolver != 0, sai
 *    com 1 sem interpretar nada);
 *  - monta 4 istringstreams e tokeniza; compara o 1o token por _stricmp
 *    (0x85924a, corpo liftado) contra as palavras-chave do interpretador em
 *    0xe6265c..0xe62b6c: rem/beginRem/endRem/beginNoExecution/endNoExecution/
 *    if/elseIf/else/endIf/while/endWhile/return/quit/exit/var/const/echo/run/
 *    include/->;
 *  - para qualquer outro nome: caminho do COMANDO REGISTRADO (0x80b42b ->
 *    [arg1]->vt+4 -> objeto -> [obj]->vt+0x18 (ativo?) -> push [obj+8] (nome)
 *    -> 0x83a12a(registro global 0x11ddb9c) -> handler -> [handler]->vt+0xc(...)).
 *
 * O call site (0x80dbba) e' DIRETO (`e8 9b c8 ff ff`), entao GTRACE e
 * dispatch_patch NAO veem esta funcao -- o card pedia `GTRACE=0080a45a`, que
 * nunca dispararia.  O corpo liftado (shard_0017.o) e' renomeado para
 * sub_0080a45a_lifted por build_f3d.sh e este wrapper ocupa o simbolo, de modo
 * que o call direto E a entrada da fntab passam por aqui.
 *
 * Knob LINEDBG: 0 = off (pass-through puro); 1 = toda linha; 2 = so' as que
 * contem LINEDBG_F=<substr>.  LINEDBG_MAX limita o numero de linhas impressas
 * (default 4000); o total de chamadas e' impresso no fim do processo em
 * qualquer nivel >= 1. */
void sub_0080a45a_lifted(CPU *c);
/* ---------- init de execLine: ultima linha (card t_ae9d8615) ---------- */
/* O estouro de pilha do interpretador acontece no meio de UMA linha .con; o
 * LINEDBG imprime a linha ANTES do corpo, entao "a ultima [line] impressa" e'
 * exatamente a linha que estava sendo executada.  Guardamos o texto num global
 * (nao estatico) para o probe de recursao poder reporta-lo. */
char g_bfh_lastline[200];
/* (card t_5e62cfe8) Profundidade da recursao de Console::execLine e o ultimo
 * .con aberto pelo FileManager (0x804abf) -- o par que nomeia "de qual .con e
 * de qual linha saiu a chamada indireta".  Lidos pelo probe XLINETGT em
 * win32_ext.c; o wrapper de execLine incrementa ANTES do corpo e decrementa
 * depois, inclusive no caminho sem LINEDBG. */
volatile int g_bfh_exline_depth = 0;
static unsigned long g_line_calls;
static unsigned long g_line_ret[8];
static void bfh_line_census(void){
    fprintf(stderr, "[line] total de execLine: %lu  ret[0]=%lu ret[1]=%lu ret[2]=%lu "
                    "ret[3]=%lu ret[4]=%lu ret[5+]=%lu\n",
            g_line_calls, g_line_ret[0], g_line_ret[1], g_line_ret[2], g_line_ret[3],
            g_line_ret[4],
            g_line_ret[5] + g_line_ret[6] + g_line_ret[7]);
    fflush(stderr);
}
void sub_0080a45a(CPU *c){
    static int on = -1, maxn = 0;
    static const char *flt = 0;
    static unsigned long shown = 0, counted = 0;
    if (on < 0){
        on = getenv("LINEDBG") ? atoi(getenv("LINEDBG")) : 0;
        flt = getenv("LINEDBG_F");
        { const char *v = getenv("LINEDBG_MAX"); maxn = (v && *v) ? atoi(v) : 4000; }
        if (on > 0) atexit(bfh_line_census);
    }
    g_bfh_exline_depth++;
    if (!on){ sub_0080a45a_lifted(c); g_bfh_exline_depth--; return; }
    {
        /* REGDBG=1 (card t_97049c84): o estado do REGISTRO de comandos do
         * console em dois pontos -- o objeto estatico em 0x11df1d0 (o
         * `ConsoleCommandManager`, cujo ctor e' sub_00863ff6 chamado pelo
         * thunk de init estatico sub_00cf6ac0) e o Console em si
         * ([0x112fe80] = 0x11dbd10, campos +0x8b4/+0x8b8 = pilha de escopos).
         * Se MR32(0x11df1d0) == 0 o ctor NUNCA rodou e nenhum comando pode
         * resolver ("Unknown object or method!"). */
        static int rd = -1;
        if (rd < 0) rd = getenv("REGDBG") ? atoi(getenv("REGDBG")) : 0;
        if (rd){
            static int n = 0;
            if (n < (rd > 1 ? 400 : 1)){
                uint32_t reg = mem_is_committed(0x113199cu) ? MR32(0x113199cu) : 0;
                fprintf(stderr, "[reg] #%d registry[0x113199c]=%08x vt=%08x",
                        n, reg, (reg && mem_is_committed(reg)) ? MR32(reg) : 0u);
                if (reg && mem_is_committed(reg + 0x2fu))
                    for (int k = 4; k <= 0x2c; k += 4)
                        fprintf(stderr, " +%x=%08x", k, MR32(reg + (uint32_t)k));
                { uint32_t cst = mem_is_committed(0x112fe80u) ? MR32(0x112fe80u) : 0;
                  fprintf(stderr, " | console=%08x vt=%08x", cst,
                          (cst && mem_is_committed(cst)) ? MR32(cst) : 0u);
                  if (cst && mem_is_committed(cst + 0x8bbu)){
                      uint32_t s4 = MR32(cst + 0x8b4u), s8 = MR32(cst + 0x8b8u);
                      fprintf(stderr, " +8b4=%08x +8b8=%08x", s4, s8);
                      if (s4 && mem_is_committed(s4 + 8u))
                          fprintf(stderr, " [+8b4]: +84=%d +80=%d +90=%u +8e=%u",
                                  (int)MR32(s4 + 0x84u), (int)MR32(s4 + 0x80u),
                                  (unsigned)MR8(s4 + 0x90u), (unsigned)MR8(s4 + 0x8eu));
                  } }
                fprintf(stderr, "\n"); fflush(stderr);
                n++;
            }
        }
    }
    {
        uint32_t self = c->ecx;
        uint32_t saved_esp = c->esp;              /* E: base da moldura do corpo */
        uint32_t ss = MR32(c->esp + 4u);          /* arg0: std::string *line */
        uint32_t sc = MR32(c->esp + 8u);          /* arg1: escopo/comando      */
        uint32_t md = MR32(c->esp + 0xcu);        /* arg2: 1/2/8               */
        char t[200]; t[0] = 0;
        if (ss) bfh_dump_str(ss, t, sizeof t);
        if (t[0] && sizeof g_bfh_lastline > 1)
            snprintf(g_bfh_lastline, sizeof g_bfh_lastline, "%s", t);
        counted++;
        int show = (on > 1) ? (flt && *flt ? (strstr(t, flt) != 0) : 1) : 1;
        show = show && (shown < (unsigned long)maxn);
        if (show){
            uint32_t sz = (ss && mem_is_committed(ss + 0x18u)) ? MR32(ss + 0x14u) : 0u;
            uint32_t cp = (ss && mem_is_committed(ss + 0x18u)) ? MR32(ss + 0x18u) : 0u;
            fprintf(stderr, "[line] #%lu this=%08x ss=%08x sz=%u cap=%u sc=%08x m=%u \"%s\"",
                    counted, self, ss, sz, cp, sc, md, t);
            fflush(stderr);
        }
        sub_0080a45a_lifted(c);
        g_bfh_exline_depth--;
        g_line_calls++;
        { uint32_t r = c->eax; g_line_ret[r < 8u ? r : 7u]++; }
        if (show){
            fprintf(stderr, " -> eax=%08x\n", c->eax);
            fflush(stderr);
            shown++;
        }
        /* Muitos caminhos de erro fazem `operator=(msg)` DENTRO de um dos
         * std::string do chamador (edi = arg0 em 0x80aac4/0x80af95/0x80b123;
         * `mov -0x10(ebp),ecx` = arg1 em 0x80b176).  Logo, depois do corpo, o
         * texto original foi SUBSTITUIDO pela mensagem de erro -- e' o jeito
         * mais barato de nomear a saida. */
        if (show && on >= 3){
            char t2[200], s2[200];
            t2[0] = s2[0] = 0;
            if (ss) bfh_dump_str(ss, t2, sizeof t2);
            if (sc) bfh_dump_str(sc, s2, sizeof s2);
            fprintf(stderr, "[line]   pos: arg0=\"%s\" arg1=\"%s\"\n", t2, s2);
            fflush(stderr);
        }
        /* LINEDBG>=3: estado do parser DEPOIS do corpo (ver acima: os strings
         * locais ja' foram destruidos pelo epilogo, entao NAO da' para ler
         * token/escopo/nome daqui -- ficou so' o dump de arg0/arg1, que sao
         * do CHAMADOR e sobrevivem). */
        (void)saved_esp;
    }
}

/* (card t_5b4f909d) 0x80c2c1 = Console::vt+0x24 = loadScript(path, metodo, ...).
 * MEDIDO: numa rodada cliente o 2o argumento chega "client" (o chamador em
 * 0x514d8b..0x514da1 escolhe entre 0xd75b90 "host" e 0xd75b98 "client" pelo
 * retorno de [levelmgr]->vt+0x158) e TODOS os 62 `Object.create` do
 * GamePlayObjects.con estao dentro de `if v_arg1 == host` -- o proprio script
 * os pula, por projeto.  Knob FORCEHOST=1 (so GameModes/; 2 = todo .con)
 * reescreve o argumento para "host" para medir a cadeia de entidades inteira.
 * Default DESLIGADO: sem a variavel, nada muda. */
void sub_0080c2c1_lifted(CPU *c);
void sub_0080c2c1(CPU *c){
    /* os argumentos TEM de ser lidos ANTES do corpo: o `ret N` do callee
     * (0x80c2c1 termina em `ret $0x20`) anda com esp, e depois da chamada
     * [esp+4] ja' nao e' o arg1 (medido: OBJSCAN nunca disparava). */
    uint32_t arg1 = MR32(c->esp + 4u);
    /* (card t_8d23372f) SKIPINC=<substr>: NAO executa o script cujo caminho
     * contenha <substr>, devolvendo como se o arquivo nao existisse (eax=0).
     * Medido: a cauda do nivel morre dentro do leitor de uma linha destes
     * include (`ObjectTemplate.AnimationSystem3p <path>`), com o comprimento
     * da linha corrompido (270 MB) em 0x80c549 -> 0x81f01d -> new.  Os
     * AnimationSystem*.inc so' definem animacoes (nao criam objetos nem
     * templates de render), entao pular e' o caminho cirurgico.
     * A funcao REAL termina em `ret 0x28` (0x80c4e1): emulamos o epilogo. */
    { static int si = -1; static const char *sf = 0;
      if (si < 0) { sf = getenv("SKIPINC"); si = (sf && *sf) ? 1 : 0; }
      if (si && arg1 && mem_is_committed(arg1)) {
          char sp[176]; sp[0] = 0;
          bfh_dump_str(arg1, sp, sizeof sp);
          if (strstr(sp, sf)) {
              static long nskip;
              nskip++;
              if (nskip <= 400)
                  fprintf(stderr, "[skipinc] #%ld \"%s\"\n", nskip, sp);
              c->eax = 0;
              POP32(c->eip);
              c->esp += 0x28u;
              fflush(stderr);
              return;
          } } }
    { static int on = -1; if (on < 0) on = getenv("FORCEHOST") ? atoi(getenv("FORCEHOST")) : 0;
      if (on){
          uint32_t s1 = arg1, s2 = MR32(c->esp + 8u);
          char p[176]; p[0] = 0; if (s1) bfh_dump_str(s1, p, sizeof p);
          int want = (on > 1) ? (strstr(p, ".con") != 0)
                              : (strstr(p, "GameModes/") != 0);
          if (want && s2 && mem_is_committed(s2 + 0x1cu)){
              char m[32]; m[0] = 0; bfh_dump_str(s2, m, sizeof m);
              if (!strcmp(m, "client")){
                  uint32_t res = MR32(s2 + 0x18u);
                  uint32_t d = (res <= 15u) ? s2 + 4u : MR32(s2 + 4u);
                  if (d && mem_is_committed(d + 4u)){
                      MR8(d + 0u) = 'h'; MR8(d + 1u) = 'o'; MR8(d + 2u) = 's';
                      MR8(d + 3u) = 't'; MR8(d + 4u) = 0;
                      MR32(s2 + 0x14u) = 4;
                      fprintf(stderr, "[forcehost] v_arg1 client -> host em \"%s\"\n", p);
                      fflush(stderr);
                  }
              }
          } }
    }
    /* (card t_8d23372f) SCRIPTDBG=1: entrada/saida de loadScript com
     * profundidade de aninhamento + ultima linha do console.  E' o caminho do
     * RETORNO do include (0x80c2c1 e' chamado de 0x80c6fa/0x80ca64, os mesmos
     * call sites de 0x839d22) -- mede se o unwind de flags/AnimationSystem.inc
     * entra em laco/recursao. */
    { static int sd = -1; static int depth;
      static char cur[192];
      if (sd < 0) sd = getenv("SCRIPTDBG") ? atoi(getenv("SCRIPTDBG")) : 0;
      if (sd && arg1) {
          char p[176]; p[0] = 0;
          if (mem_is_committed(arg1)) bfh_dump_str(arg1, p, sizeof p);
          if (sd > 1 || strstr(p, ".inc")) {
              snprintf(cur, sizeof cur, "%s", p);
              fprintf(stderr, "[script] ENTER depth=%d path=\"%s\" ultima=\"%s\"\n",
                      depth, cur, g_bfh_lastline);
              fflush(stderr);
              depth++;
              sub_0080c2c1_lifted(c);
              depth--;
              fprintf(stderr, "[script] EXIT  depth=%d path=\"%s\" ultima=\"%s\"\n",
                      depth, cur, g_bfh_lastline);
              fflush(stderr);
              return;
          } }
    }
    sub_0080c2c1_lifted(c);
    /* (card t_5b4f909d) OBJSCAN=1: depois de executar o GamePlayObjects.con,
     * procura na heap do guest o NOME de um dos objetos do nivel
     * ("WEST_CPNAME_SS_16_").  Isso responde a pergunta que a HEAPSCAN nao
     * responde -- "o Object.create criou alguma coisa?" -- sem depender de
     * saber a vtable certa: se o objeto existe, ele carrega o nome; e os
     * dwords antes do acerto nomeiam a vtable/struct. */
    { static int on = -1; if (on < 0) on = getenv("OBJSCAN") ? 1 : 0;
      if (on > 0){
          uint32_t s1 = arg1;
          char p[176]; p[0] = 0; if (s1) bfh_dump_str(s1, p, sizeof p);
          if (strstr(p, "GamePlayObjects.con")){
              const char *pat = "WEST_CPNAME_SS_16_";
              uint32_t plen = 19u, lo = 0x01000000u, hi = 0x18000000u, hits = 0;
              { const char *a = getenv("OBJSCAN_LO");
                if (a && *a) lo = (uint32_t)strtoul(a, 0, 16);
                a = getenv("OBJSCAN_HI");
                if (a && *a) hi = (uint32_t)strtoul(a, 0, 16); }
              fprintf(stderr, "[objscan] varrendo %08x..%08x por \"%s\"\n", lo, hi, pat);
              for (uint32_t pg = lo; pg < hi; pg += 0x4000u){
                  if (!mem_is_committed(pg)) continue;
                  for (uint32_t o = 0; o < 0x4000u; o += 4u){
                      uint32_t a = pg + o;
                      if (!mem_is_committed(a + plen)) continue;
                      if (memcmp(g_mem + a, pat, plen)) continue;
                      if (hits < 10){
                          char nm[48]; uint32_t k;
                          for (k = 0; k < sizeof nm - 1u && mem_is_committed(a + k) &&
                                      MR8(a + k) >= 32 && MR8(a + k) < 127; k++)
                              nm[k] = (char)MR8(a + k);
                          nm[k] = 0;
                          fprintf(stderr, "[objscan] hit #%u @%08x \"%s\"", hits, a, nm);
                          for (int b = 1; b <= 4; b++){
                              uint32_t q = a - (uint32_t)b * 4u;
                              if (mem_is_committed(q) && MR32(q) >= 0xd00000u && MR32(q) < 0x1100000u)
                                  fprintf(stderr, " [-%x]=vt?%08x", b * 4, MR32(q));
                          }
                          fprintf(stderr, "\n"); fflush(stderr);
                      }
                      hits++;
                  }
              }
              fprintf(stderr, "[objscan] total de acertos: %u\n", hits); fflush(stderr);
          } }
    }
}
void sub_00804dc2_lifted(CPU *c);
void sub_00804dc2(CPU *c){
    static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
    uint32_t self = c->ecx, out = MR32(c->esp + 4u), path = MR32(c->esp + 8u), flag = MR32(c->esp + 0xcu);
    if (on){
        char t[192]; bfh_dump_str(path, t, sizeof t);
        fprintf(stderr, "[file] open() this=0x%08x path=\"%s\" flag=%u ret=%08x\n", self, t, flag, MR32(c->esp)); fflush(stderr);
        /* (card t_5b4f909d) criterio do card: o open do GamePlayObjects tem de vir
         * do laco 0x5147aa..0x514819 (e nao da sonda FMDBG).  A cadeia inteira
         * nomeia o call site; `ret=` acima e' so o chamador DIRETO do open. */
        if (strstr(t, "GamePlayObjects.con")){
            extern void guest_backtrace(CPU*, int);
            fprintf(stderr, "[file] open() do laco -- cadeia (procura 0x514819):\n");
            guest_backtrace(c, 14); fflush(stderr); }
        /* (card t_6237ddee) OPENBT=1: um pedido de open() cujo "caminho" nao tem
         * nem '/' nem '.', e' quase sempre um std::string malformado sendo lido
         * como caminho (o R321A abriu "16", "32", "48", "64", "128" = os _Myres
         * 15/31/47/63/127 + 1).  A cadeia que pediu isso nomeia o passo perdido
         * do loader. */
        { static int bt = -1; if (bt < 0) bt = getenv("OPENBT") ? 1 : 0;
          if (bt && t[0] && !strchr(t, '/') && !strchr(t, '.') && strlen(t) < 12){
              extern void guest_backtrace(CPU*, int);
              fprintf(stderr, "[file] open() sem path (\"%s\") -- cadeia:\n", t);
              guest_backtrace(c, 12); fflush(stderr); }
          /* (card t_33e73ec6) OPENBT=1 para "SO EXTENSAO": o loader de textura
           * pede path=".dds"/".tga" = nome do asset VAZIO + extensao.  O filtro
           * acima exige ausencia de '.', entao estes pedidos nunca geravam
           * cadeia (foi por isso que R366A mediu 1488 sem saber de onde vinham).
           * Aqui a cadeia nomeia quem MONTA o nome; o layout do std::string
           * (obj/size/cap/data) separa "string vazia legitima" de "campo
           * zerado/`buffer nao construido". */
          if (bt && t[0] == '.' && !strchr(t, '/') && strlen(t) < 12){
              extern void guest_backtrace(CPU*, int);
              uint32_t sz = 0, cap = 0, dp = 0;
              if (path && mem_is_committed(path + 0x18u)){
                  sz = MR32(path + 0x14u); cap = MR32(path + 0x18u); dp = MR32(path + 4u); }
              fprintf(stderr, "[file] open() SO EXTENSAO (\"%s\") obj=%08x size=%u cap=%u data=%08x -- cadeia:\n",
                      t, path, sz, cap, dp);
              guest_backtrace(c, 6);
              bfh_bt_fp(c, 12, MR32(c->esp)); fflush(stderr); } }
    }
    sub_00804dc2_lifted(c);
    if (on){
        char t[224]; uint32_t sz = 0;
        if (out && mem_is_committed(out + 0x18u)) sz = MR32(out + 0x14u);
        bfh_dump_str(out, t, sizeof t);
        fprintf(stderr, "[file] open() -> al=%u outSize=%u out=\"%s\"\n", c->eax & 0xffu, sz, t); fflush(stderr);
    }
}

/* 0x836b38 = [this+0x14]->vt+0x1c do FileManager: o teste "este caminho existe"
 * que o open faz em cada search path.  So imprime dentro do mount (FILEDBG=1). */
void sub_00836b38_lifted(CPU *c);
void sub_00836b38(CPU *c){
    static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
    int show = on && g_bfh_in_mount;
    if (show){
        char t[192]; bfh_dump_str(MR32(c->esp + 4u), t, sizeof t);
        fprintf(stderr, "[file] fs.exists(\"%s\")\n", t); fflush(stderr);
    }
    sub_00836b38_lifted(c);
    if (show){ fprintf(stderr, "[file] fs.exists -> %u\n", c->eax & 0xffu); fflush(stderr); }
}

/* 0x80461a = FileManager vt+0x74: para cada archive handler (this+0x1c..+0x20)
 * testa a extensao do caminho contra o tipo do handler (vt+0x14) e chama
 * vt+0x10(fs, caminho, flag) para criar o archive.  Devolve o archive ou 0.
 * 0x8418a2 = ZipArchiveHandler vt+0x10 ("cria ZipArchive"): new(0x88) + ctor
 * 0x841817 + 0x841499(obj, fs, path, flag).  Knob: FILEDBG=1. */
void sub_0080461a_lifted(CPU *c);
void sub_0080461a(CPU *c){
    static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
    uint32_t self = c->ecx, p = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u);
    if (on && g_bfh_in_mount){
        char t[160]; bfh_dump_str(p, t, sizeof t);
        uint32_t sz = (p && mem_is_committed(p + 0x18u)) ? MR32(p + 0x14u) : 0u;
        uint32_t res = (p && mem_is_committed(p + 0x18u)) ? MR32(p + 0x18u) : 0u;
        uint32_t dp = (p && mem_is_committed(p + 4u)) ? MR32(p + 4u) : 0u;
        fprintf(stderr, "[file] handlerTry IN this=0x%08x obj=0x%08x sz=%u res=%u dataPtr=0x%08x committed=%d path=\"%s\" a1=%u\n",
                self, p, sz, res, dp, (dp && mem_is_committed(dp)) ? 1 : 0, t, a1); fflush(stderr);
    }
    sub_0080461a_lifted(c);
    if (on && g_bfh_in_mount){
        char t[160]; bfh_dump_str(p, t, sizeof t);
        fprintf(stderr, "[file] handlerTry(0x80461a) this=0x%08x path=\"%s\" a1=%u -> 0x%08x\n",
                self, t, a1, c->eax); fflush(stderr);
    }
}
void sub_008418a2_lifted(CPU *c);
void sub_008418a2(CPU *c){
    static int on = -1; if (on < 0) on = getenv("FILEDBG") ? 1 : 0;
    uint32_t self = c->ecx, p = MR32(c->esp + 4u), fs = MR32(c->esp + 8u), fl = MR32(c->esp + 0xcu);
    if (on && g_bfh_in_mount){
        char t[160]; bfh_dump_str(p, t, sizeof t);
        fprintf(stderr, "[file] zipHandlerOpen(0x8418a2) this=0x%08x fs=0x%08x path=\"%s\" flag=%u\n",
                self, fs, t, fl); fflush(stderr);
    }
    sub_008418a2_lifted(c);
    if (on && g_bfh_in_mount){
        uint32_t a = c->eax, vt = (a && mem_is_committed(a)) ? MR32(a) : 0u;
        fprintf(stderr, "[file] zipHandlerOpen -> 0x%08x vt=0x%08x\n", a, vt); fflush(stderr);
    }
}

/* 0x515578 = LevelManager vt+0x374: loadTemplates("Objects/") -- imprime
 * "Loading Templates..".  E' ele que devolve 0 e aborta o startLevel
 * (0x514bae..0x514bba).  Knob: SRVDBG=1. */
void sub_00515578_lifted(CPU *c);
void sub_00515578(CPU *c){
    uint32_t self = c->ecx, a0 = MR32(c->esp + 4u);
    { static int on = -1;                          /* card t_8aec2556 */
      if (on < 0) on = getenv("LTDBG") ? 1 : 0;
      if (on){
          char t[96]; bfh_dump_str(a0, t, sizeof t);
          fprintf(stderr, "[leveldbg] loadTemplates ENTRADA(0x515578) this=0x%08x dir=\"%s\""
                          " f50=%d f220=%d f9c=%d inObj=%d\n",
                  self, t,
                  (self && mem_is_committed(self + 0x50u)) ? MR8(self + 0x50u) : -1,
                  (self && mem_is_committed(self + 0x220u)) ? MR8(self + 0x220u) : -1,
                  (self && mem_is_committed(self + 0x9cu)) ? MR8(self + 0x9cu) : -1,
                  g_bfh_in_mount);
          fflush(stderr); } }
    sub_00515578_lifted(c);
    if (bfh_srv_on()){
        char t[96]; bfh_dump_str(a0, t, sizeof t);
        fprintf(stderr, "[level] loadTemplates(0x515578) this=0x%08x dir=\"%s\" -> al=%u\n",
                self, t, c->eax & 0xffu);
        fflush(stderr);
    }
}

/* --- probe do parser do .desc de nivel (card t_a0cd461c) -------------------
 * 0x004aed8b e' chamado UMA vez por nivel, de 0x4af7bc, depois de o scan de
 * `Levels\*` achar o diretorio:
 *      f(this=ModInfo, mod, path, rec)
 *        ecx = this  (ModInfo; tem o vetor de NOMES de modo em +0x10c,
 *                     dados em +0x110/+0x114, elementos de 0x1c)
 *        arg0@esp+4  = mod  (dono do vetor de niveis: container em +0xfc,
 *                            dados em +0x100/+0x104, elementos de 0xa4)
 *        arg1@esp+8  = std::string* com "…/Levels/<lvl>/Info/<lvl>.desc"
 *        arg2@esp+0xc= o registro de 0xa4 que esta' sendo preenchido:
 *             +0x00 nome do nivel      +0x1c <name>     +0x38 <briefing>
 *             +0x54 <locid>            +0x70 <music>
 *             +0x8c container de MODOS: begin em +0x90, end em +0x94,
 *                  cap em +0x98, entradas de 0x2c (std::string do modo em +0
 *                  + maptypes)
 *             +0x9c <gsid> (int)       +0xa0 <plasma> (byte)
 * O `MapList::find` 0x48d150 percorre exatamente begin/end de +0x90.
 * Knob: DESC=1 (entrada/saida por nivel), DESC=2 (+ cada insert de modo).
 */
void sub_004aed8b_lifted(CPU *c);
void sub_004b1570_lifted(CPU *c);
static void bfh_mapadd2(CPU *c, uint32_t rec, int ok);
static int bfh_desc_on(void){ static int on = -1; if (on < 0){ const char *e = getenv("DESC"); int v = e ? atoi(e) : 0; on = v > 0 ? v : (e ? 1 : 0); } return on; }
static void bfh_desc_fields(const char *tag, uint32_t rec){
    if (!rec || !mem_is_committed(rec + 0xa3u)){ fprintf(stderr, "[desc] %s rec=0x%08x (nao comprometido)\n", tag, rec); return; }
    { char f[5][80];
      static const uint32_t off[5] = { 0x00u, 0x1cu, 0x38u, 0x54u, 0x70u };
      for (int i = 0; i < 5; i++) bfh_dump_str(rec + off[i], f[i], sizeof f[i]);
      fprintf(stderr, "[desc] %s rec=0x%08x f: nivel=\"%s\" name=\"%s\" briefing=\"%s\" f54=\"%s\" music=\"%s\"\n",
              tag, rec, f[0], f[1], f[2], f[3], f[4]); }
    uint32_t b = MR32(rec + 0x90u), e = MR32(rec + 0x94u), cap = MR32(rec + 0x98u);
    uint32_t n = (e > b) ? (e - b) / 0x2cu : 0u;
    fprintf(stderr, "[desc] %s rec=0x%08x modes begin=0x%08x end=0x%08x cap=0x%08x n=%u gsid=%d plasma=%u\n",
            tag, rec, b, e, cap, n, (int)MR32(rec + 0x9cu), MR8(rec + 0xa0u));
    for (uint32_t i = 0; i < n && i < 6u; i++){
        char s[64]; bfh_dump_str(b + i * 0x2cu, s, sizeof s);
        fprintf(stderr, "[desc]      mode[%u]=\"%s\"\n", i, s);
    }
    fflush(stderr);
}
void sub_004aed8b(CPU *c){
    uint32_t mod = MR32(c->esp + 4u), path = MR32(c->esp + 8u), rec = MR32(c->esp + 0xcu);
    uint32_t self = c->ecx;
    int on = bfh_desc_on();
    if (on){
        char p[200], nm[96];
        bfh_dump_str(path, p, sizeof p);
        bfh_dump_str(rec ? rec + 0x1cu : 0u, nm, sizeof nm);
        fprintf(stderr, "[desc] enter this=0x%08x mod=0x%08x rec=0x%08x path=\"%s\" <name>=\"%s\"\n",
                self, mod, rec, p, nm);
        if (self && mem_is_committed(self + 0x117u)){
            uint32_t nb = MR32(self + 0x110u), ne = MR32(self + 0x114u);
            fprintf(stderr, "[desc]   this+0x10c vetor de nomes: begin=0x%08x end=0x%08x n=%u\n",
                    nb, ne, (ne > nb) ? (ne - nb) / 0x1cu : 0u);
        }
        bfh_desc_fields("pre ", rec);
    }
    { static int rc = -1;
      if (rc < 0){ const char *e = getenv("REGCHK"); rc = (e && e[0] != '0') ? 1 : 0; }
      if (rc){
          uint32_t r0[4] = { c->ebx, c->esi, c->edi, c->ebp };
          sub_004aed8b_lifted(c);
          if (r0[0] != c->ebx || r0[1] != c->esi || r0[2] != c->edi || r0[3] != c->ebp){
              fprintf(stderr, "[regchk] parser do .desc NAO preservou: ebx %08x->%08x esi %08x->%08x edi %08x->%08x ebp %08x->%08x\n",
                      r0[0], c->ebx, r0[1], c->esi, r0[2], c->edi, r0[3], c->ebp);
              fflush(stderr);
          }
      } else sub_004aed8b_lifted(c);
    }
    bfh_mapadd2(c, rec, (c->eax & 0xffu) != 0);
    if (on){
        fprintf(stderr, "[desc] ret al=%u\n", c->eax & 0xffu);
        bfh_desc_fields("post", rec);
        if (self && mem_is_committed(self + 0x117u)){
            uint32_t nb = MR32(self + 0x110u), ne = MR32(self + 0x114u);
            fprintf(stderr, "[desc]   this+0x10c vetor de nomes: begin=0x%08x end=0x%08x n=%u\n",
                    nb, ne, (ne > nb) ? (ne - nb) / 0x1cu : 0u);
        }
        fflush(stderr);
    }
}
/* --- FIX: TiXmlBase::ReadName (0x0078464b) para no '>' e no '/' ------------
 * O ReadName do jogo aceita um caractere de nome enquanto
 *   isalnum(c) || c=='_' || c=='-' || c=='.' || c==':'
 * (primeiro caractere: isalpha(c) || c=='_'), e a tabela de ctype que o
 * runtime serve ao bfheroes.exe (MSVCR90, ver win32_ext.c: w32_ctype_mask)
 * marca TODO caractere de pontuacao com o bit ALNUM.  Consequencia medida:
 * `<map>` vira o nome "map>", `<name>` vira "name>", `<modes>` vira "modes>"
 * -- e como o parser do .desc compara o nome do no' com literais
 * ("name", "briefing", "locid", "music", "modes", "mode", "maptype") via
 * _stricmp, NADA casa: o registro do mapa fica sem nome/briefing e, o que
 * importa aqui, sem NENHUM modo (rec+0x90/0x94 = 0), que e' a lista que o
 * MapList::find (0x48d150) percorre.
 * A correcao NAO mexe na tabela de ctype (o scanner de nomes de arquivo do
 * engine depende dela -- ver o comentario de w32_ctype_mask): ela reimplementa
 * SO' ReadName com as classes ASCII corretas, igual ao original: nome vazio
 * quando p==0 ou o 1o caractere nao e' letra/'_', e o nome termina em qualquer
 * caractere fora de [A-Za-z0-9_ . : -] (>=0x7f segue aceito, como no guest).
 * DEFAULT: DESLIGADO -- a correcao que vale e' a de win32_ext.c (isalnum/
 * isalpha respondendo certo SO' nos sites do ReadName).  XMLNAMEFIX=1 liga
 * esta reimplementacao completa, para comparar as duas. */
void sub_0078464b_lifted(CPU *c);
void sub_0078464b(CPU *c){
    static int off = -1;
    if (off < 0){ const char *e = getenv("XMLNAMEFIX"); off = !(e && e[0] != '0'); }
    if (off){ sub_0078464b_lifted(c); return; }
    {
        extern void bfh_str_build(uint32_t, const char *, uint32_t);
        uint32_t p = c->ecx, name = c->edx;
        char buf[192]; uint32_t n = 0;
        if (name) bfh_str_build(name, 0, 0);
        if (!p || !mem_is_committed(p)){ c->eax = 0; return; }
        { unsigned ch = MR8(p);
          int first_ok = (ch >= 0x7fu) || (ch == '_') ||
                         (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
          if (!ch || !first_ok){ c->eax = 0; return; } }
        while (mem_is_committed(p + n) && n < sizeof buf - 1u){
            unsigned ch = MR8(p + n);
            int ok = (ch >= 0x7fu) || (ch == '_') || (ch == '-') || (ch == '.') ||
                     (ch == ':') || (ch >= '0' && ch <= '9') ||
                     (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
            if (!ok) break;
            buf[n++] = (char)ch;
        }
        buf[n] = 0;
        if (name) bfh_str_build(name, buf, n);
        c->eax = p + n;
    }
}

/* --- GUARD do slot de vtable NULO do gerenciador de strings ----------------
 * Card t_faec1773.  Com READNAMEFIX=1 o parser do .desc chega ao handler do
 * <name> (0x4af005):
 *
 *   4af005  mov eax,ds:0x12a1d68     ; gerenciador de strings/localizacao
 *   4af00a  mov esi,[eax]            ; vtable dele   (= 0x3c quando e' nulo)
 *   4af011  call [eax_node+4]        ; texto do elemento (WEST_LEVELNAME_...)
 *   4af01a  push eax                 ; arg1 = texto
 *   4af01b  lea eax,[ebp-0x60]; push eax   ; arg0 = std::string de saida
 *   4af01f  call [esi+0x3c]          ; = 0x94dc0d  (__thiscall, ret 8)
 *   4af021  ...
 *
 * [0x12a1d68] so' e' criado em 0x410c63 (mov [0x12a1d68],eax), DEPOIS do scan
 * de Levels -- e o scan roda com ele = 0.  O dispatcher engole o call, mas o
 * callee real e' __thiscall(out std::string*, const char*) com ret 8
 * (0x94dc0d termina em `mov eax,edi; ret 8`), entao 8 bytes de argumento
 * ficam na pilha e o chamador volta com esp deslocado -> o scan de Levels
 * degenera no laco Levels/Info/.desc.
 *
 * 0x94dc0d tem caminho PROPRIO para o caso sem traducao: se o lookup da
 * localizacao ([0x11d99f8]->vt+0x18) volta vazio ele faz 0x401032(out,txt)
 * (assign do texto cru).  Este guard emula exatamente esse caminho -- poe o
 * texto cru no std::string de saida, devolve o ponteiro dele em eax (o callee
 * faz `mov eax,edi`) e popa os 8 bytes do ret 8.  Nao toca em nenhum global.
 * Knob: STRGUARD=1 (desligado por padrao; o baseline nao muda). */
int bfh_null_slot_guard(CPU *c, uint32_t target){
    static int on = -1;
    if (on < 0){ const char *e = getenv("STRGUARD"); on = (e && e[0] != '0') ? 1 : 0; }
    if (!on || target != 0u) return 0;
    {
        uint32_t ret = MR32(c->esp);
        /* CustomizationManager::init (0x47752a) usa o GeometryTemplateManager
         * [0x1175464] (registro 0x4736ea) ANTES de ele existir: vt+0x64 e
         * vt+0x68 sao __thiscall(nome) com UM argumento empilhado e o
         * dispatcher engole os dois calls -> 8 bytes ficam na pilha (isto ja'
         * acontece no baseline, que sobrevive por sorte).  Emular como no-op e
         * popar os 4 bytes de cada um mantem a pilha do chamador. */
        if (ret == 0x00477569u || ret == 0x00477607u){
            fprintf(stderr, "[strguard] GeometryTemplateManager [0x1175464]=0 -> no-op no vt+0x%x (pop 4)\n",
                    ret == 0x00477569u ? 0x64 : 0x68);
            fflush(stderr);
            c->eax = 0u;
            { uint32_t _r; POP32(_r); c->eip = _r; }
            c->esp += 4u;
            return 1;
        }
        if (ret != 0x004af021u) return 0;        /* so' o handler do <name> */
        {
            extern void bfh_wstr_build(uint32_t, uint32_t);
            uint32_t dst = MR32(c->esp + 4u), src = MR32(c->esp + 8u);
            char buf[192]; uint32_t n = 0;
            if (src && mem_is_committed(src))
                while (n < sizeof buf - 1u && mem_is_committed(src + 2u + 2u*n)){
                    unsigned ch = MR16(src + 2u*n);
                    if (!ch) break;
                    buf[n++] = (ch >= 32 && ch < 127) ? (char)ch : '?';
                }
            buf[n] = 0;
            if (dst && mem_is_committed(dst + 0x1bu)) bfh_wstr_build(dst, src);
            fprintf(stderr, "[strguard] <name>: [0x12a1d68]=0 -> wstring(out=0x%08x, txt %s) + pop 8 (ret 8 de 0x94dc0d)\n",
                    dst, buf);
            fflush(stderr);
            c->eax = dst;                        /* 0x94dc0d: mov eax,edi */
            { uint32_t _r; POP32(_r); c->eip = _r; }   /* consume o retorno (o
                                              * dispatcher generico faz POP32(c->eip);
                                              * sem isto o chamador volta com esp-4) */
            c->esp += 8u;                        /* ret 8 */
            return 1;
        }
    }
}

/* MAPPARSE=level,gamemode: chama o parser do .desc (0x4aed8b) POR FORA,
 * com a pilha emprestada, para o nivel pedido -- this/mod/path sao os mesmos
 * da chamada corrente --, despeja os MODOS do registro e em seguida roda o
 * append (0x48e15d) e o find (0x48d150) do maplist do proprio engine.  E' o
 * gate do card medido sem depender de o scan de Levels chegar ao nivel nem do
 * degrau 0x408d3b.  Knob: MAPPARSE (desligado). */
void sub_004b1356(CPU *c);
int g_readname_fix_force = 0;
/* forca as classes ASCII do ReadName (win32_ext.c) so' durante esta chamada */
extern int g_readname_fix_force;
static void bfh_mapparse(CPU *c){
    static int on = -1; static char want_lv[64], want_md[64];
    if (on < 0){
        const char *e = getenv("MAPPARSE");
        on = (e && *e) ? 1 : 0;
        if (on){
            const char *cm = strchr(e, ',');
            size_t n = cm ? (size_t)(cm - e) : strlen(e);
            if (n >= sizeof want_lv) n = sizeof want_lv - 1;
            memcpy(want_lv, e, n); want_lv[n] = 0;
            if (cm){ strncpy(want_md, cm + 1, sizeof want_md - 1); want_md[sizeof want_md - 1] = 0; }
        }
    }
    if (!on) return;
    {
        extern void bfh_str_build(uint32_t, const char *, uint32_t);
        extern void sub_0048e15d(CPU *);
        extern void sub_0048d150(CPU *);
        CPU save = *c;
        uint32_t base = (c->esp - 0x1800u) & ~0x0fu;
        uint32_t rec = base + 0x1200u, asp = base + 0x1000u;
        uint32_t ls = base + 0x100u, ms = base + 0x130u, pth = base + 0x160u, nstr = base + 0x1a0u;
        uint32_t reg, rvt, fn48, mi, mod;
        uint32_t ok = 0, ra = 0, found = 0, before = 0, after = 0, ml;
        reg = mem_is_committed(0x11df160u) ? MR32(0x11df160u) : 0;
        rvt = reg ? MR32(reg) : 0;
        fn48 = (rvt && mem_is_committed(rvt + 0x48u)) ? MR32(rvt + 0x48u) : 0;
        if (!reg || !fn48){ fprintf(stderr, "[mapparse] sem registro de modulos\n"); return; }
        bfh_str_build(nstr, "ModInfo", 7);
        c->esp = asp;
        PUSH32(nstr); PUSH32(0x004e577bu);
        c->ecx = reg;
        DISPATCH_CALL(c, fn48);
        mi = c->eax;
        *c = save;
        if (!mi || !mem_is_committed(mi + 0x0fu)){ fprintf(stderr, "[mapparse] ModInfo nulo\n"); return; }
        mod = MR32(mi + 0x0cu);
        bfh_str_build(pth, "@ROOT@/mods/bfheroes/Levels/", 28);
        fprintf(stderr, "[mapparse] ModInfo=0x%08x mod=0x%08x\n", mi, mod);
        /* registro: ctor 0x4b1356 + nome do nivel no offset 0 */
        c->esp = asp; PUSH32(0x004af7c1u);
        c->ecx = rec; sub_004b1356(c);
        *c = save;
        bfh_str_build(rec, want_lv, (uint32_t)strlen(want_lv));
        c->esp = asp;
        PUSH32(rec); PUSH32(pth); PUSH32(mod);
        PUSH32(0x004af7c1u);
        c->ecx = mi;
        g_readname_fix_force = 1;
        sub_004aed8b_lifted(c);
        g_readname_fix_force = 0;
        ok = c->eax & 0xffu;
        *c = save;
        fprintf(stderr, "[mapparse] parse(\"%s\") -> al=%u\n", want_lv, ok);
        bfh_desc_fields("parsed", rec);
        ml = mem_is_committed(0x117656cu) ? MR32(0x117656cu) : 0;
        before = (ml && mem_is_committed(ml + 0x3fu)) ? MR32(ml + 0x3cu) : 0xffffffffu;
        bfh_str_build(ls, want_lv, (uint32_t)strlen(want_lv));
        bfh_str_build(ms, want_md, (uint32_t)strlen(want_md));
        c->esp = asp;
        PUSH32(0); PUSH32(0); PUSH32(ms); PUSH32(ls);
        PUSH32(0x004e577bu);
        c->ecx = ml;
        sub_0048e15d(c);
        ra = c->eax;
        *c = save;
        after = (ml && mem_is_committed(ml + 0x3fu)) ? MR32(ml + 0x3cu) : 0xffffffffu;
        c->esp = asp;
        PUSH32(ms); PUSH32(ls);
        PUSH32(0x004e577bu);
        c->ecx = ml;
        sub_0048d150(c);
        found = c->eax;
        *c = save;
        fprintf(stderr, "[mapparse] append(\"%s\",\"%s\") -> eax=0x%08x count %u -> %u ; find -> 0x%08x\n",
                want_lv, want_md, ra, before, after, found);
        fflush(stderr);
    }
}

/* MAPADD2="level,gamemode": o mesmo teste do MAPADD (append 0x48e15d + find
 * 0x48d150 pelo proprio engine), mas disparado no INSTANTE em que o parser do
 * .desc termina o nivel pedido -- antes de qualquer start de servidor e sem
 * depender do degrau 0x408d3b.  Prova que a lista de MODOS do MapInfo ja'
 * basta para o maplist aceitar (level, mode).  Knob: MAPADD2 (desligado). */
static void bfh_mapadd2(CPU *c, uint32_t rec, int ok){
    static int on = -1; static char want_lv[64], want_md[64];
    if (on < 0){
        const char *e = getenv("MAPADD2");
        on = (e && *e) ? 1 : 0;
        if (on){
            const char *cm = strchr(e, ',');
            size_t n = cm ? (size_t)(cm - e) : strlen(e);
            if (n >= sizeof want_lv) n = sizeof want_lv - 1;
            memcpy(want_lv, e, n); want_lv[n] = 0;
            if (cm){ strncpy(want_md, cm + 1, sizeof want_md - 1); want_md[sizeof want_md - 1] = 0; }
        }
    }
    if (!on || !ok || !rec) return;
    {
        char lv[64];
        bfh_dump_str(rec, lv, sizeof lv);
        if (strcmp(lv, want_lv)) return;
    }
    {
        extern void bfh_str_build(uint32_t, const char *, uint32_t);
        extern void sub_0048e15d(CPU *);
        extern void sub_0048d150(CPU *);
        uint32_t ml = mem_is_committed(0x117656cu) ? MR32(0x117656cu) : 0;
        if (!ml) { fprintf(stderr, "[mapadd2] maplist nulo\n"); return; }
        {
            uint32_t before = (ml && mem_is_committed(ml + 0x3fu)) ? MR32(ml + 0x3cu) : 0xffffffffu;
            CPU save = *c;
            uint32_t base = (c->esp - 0x300u) & ~0x0fu;
            uint32_t ls = base, ms = base + 0x30u, asp = base + 0x100u;
            uint32_t ra, found, after;
            bfh_str_build(ls, want_lv, (uint32_t)strlen(want_lv));
            bfh_str_build(ms, want_md, (uint32_t)strlen(want_md));
            c->esp = asp;
            PUSH32(0); PUSH32(0); PUSH32(ms); PUSH32(ls);
            PUSH32(0x004e577bu);
            c->ecx = ml;
            sub_0048e15d(c);
            ra = c->eax;
            *c = save;
            after = (ml && mem_is_committed(ml + 0x3fu)) ? MR32(ml + 0x3cu) : 0xffffffffu;
            c->esp = asp;
            PUSH32(ms); PUSH32(ls);
            PUSH32(0x004e577bu);
            c->ecx = ml;
            sub_0048d150(c);
            found = c->eax;
            *c = save;
            fprintf(stderr, "[mapadd2] append(\"%s\",\"%s\") -> eax=0x%08x count %u -> %u ; find -> 0x%08x\n",
                    want_lv, want_md, ra, before, after, found);
            fflush(stderr);
        }
    }
}

/* 0x0085924a(a=ecx, b=edx) = _stricmp: e' o comparador que o parser do
 * .desc usa para casar o nome do no' com "name"/"briefing"/"locid"/"music"/
 * "modes"/"mode"/"maptype"/"gsid"/"plasma".  Logar os dois lados mostra o que
 * o DOM entrega como nome do elemento.  Knob: DESC>=3. */
void sub_0085924a_lifted(CPU *c);
static void bfh_cstr(uint32_t p, char *out, size_t n){
    out[0] = 0;
    if (!p || !mem_is_committed(p)) return;
    size_t k = 0;
    while (k < n - 1u && mem_is_committed(p + (uint32_t)k)){
        unsigned ch = MR8(p + k);
        if (!ch) break;
        out[k++] = (ch >= 32 && ch < 127) ? (char)ch : '?';
    }
    out[k] = 0;
}
void sub_0085924a(CPU *c){
    uint32_t a = c->ecx, b = c->edx;
    sub_0085924a_lifted(c);
    if (bfh_desc_on() >= 3){
        char x[40], y[40];
        bfh_cstr(a, x, sizeof x); bfh_cstr(b, y, sizeof y);
        if (x[0] && y[0] && strlen(x) < 24 && strlen(y) < 24)
            fprintf(stderr, "[desc] stricmp(\"%s\", \"%s\") = %d\n", x, y, (int)c->eax);
        fflush(stderr);
    }
}
/* 0x006677bd(doc*, const std::string& path) = carrega o arquivo para a
 * memoria e alimenta o TiXmlDocument: e' a prova de QUAL caminho o parser do
 * .desc realmente abre.  Knob: DESC>=2. */
void sub_006677bd_lifted(CPU *c);
void sub_006677bd(CPU *c){
    uint32_t path = MR32(c->esp + 4u), self = c->ecx;
    char p[220];
    sub_006677bd_lifted(c);
    if (bfh_desc_on() >= 2){
        bfh_dump_str(path, p, sizeof p);
        fprintf(stderr, "[desc] loadfile ecx=0x%08x path=\"%s\" -> al=%u\n", self, p, c->eax & 0xffu);
        fflush(stderr);
    }
}
/* 0x004b1570 e' o insert(container, &ModeEntry): o parser o chama em 0x4af49d
 * com container = rec+0x8c e o ModeEntry montado na pilha (std::string do modo
 * no offset 0).  Serve para provar se a entrada e' inserida e em QUAL objeto. */
void sub_004b1570(CPU *c){
    uint32_t box = c->ecx, val = MR32(c->esp + 4u);
    uint32_t nb = 0, ne = 0;
    if (box && mem_is_committed(box + 0xbu)){ nb = MR32(box + 4u); ne = MR32(box + 8u); }
    sub_004b1570_lifted(c);
    if (bfh_desc_on() >= 2){
        char s[64], t[64];
        bfh_dump_str(val, s, sizeof s);
        bfh_dump_str(val ? val + 0x1cu : 0u, t, sizeof t);
        uint32_t ab = (box && mem_is_committed(box + 0xbu)) ? MR32(box + 4u) : 0u;
        uint32_t ae = (box && mem_is_committed(box + 0xbu)) ? MR32(box + 8u) : 0u;
        fprintf(stderr, "[desc] insert box=0x%08x n %u->%u val=0x%08x mode=\"%s\" maptype0=\"%s\"\n",
                box, (ne > nb) ? (ne - nb) / 0x2cu : 0u, (ae > ab) ? (ae - ab) / 0x2cu : 0u, val, s, t);
        fflush(stderr);
    }
}
