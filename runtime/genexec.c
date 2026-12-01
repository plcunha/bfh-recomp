/* Run x86 code the guest GENERATES AT RUN TIME.
 *
 * The real blind spot of static recompilation: the game writes plain x86
 * to the heap and calls it there; we have no generated C counterpart for
 * those addresses.  NFSU2's material/render state pipeline uses this
 * heavily -- measured: more than 17,000 calls in one session, all through
 * `call [eax+8]` in sub_00725520.  A typical generated block:
 *
 *     push esi                       ; a heap address such as 0x105fdbe4
 *     mov  esi,[esp+8]               ; arg1 = material object
 *     push esi
 *     call sub_0071feef              ; a small, REGISTERED accessor in .text
 *     add  esi,0x14
 *     ...
 *     mov  [esi+0xa0],eax  ...  mov [esi+0x150],eax
 *
 * The call targets are real lifted functions, so we can hand them straight
 * to dispatch_indirect.  Swallowing these calls led to crashes at high
 * detail settings.
 *
 * DESIGN PRINCIPLE: when we see an unknown byte we do NOT SILENTLY GO ON.
 * We stop, restore esp and report -- better visible than running wrong.
 * Likewise every memory access goes through the commit check; instead of
 * crashing the host on a bad pointer we bail.                           */
/* card t_7bded549: o guard de esp de cpu.h (POP32/PUSH32) TAMBEM vale dentro
 * do interpretador, porque o caminho da HUD de score (0x945dbf) NAO e' liftado
 * -- ele roda aqui.  g_rdxesp_on (RDXESP=1) liga em tempo de execucao. */
#ifndef NFSU2_ESPCHK
#define NFSU2_ESPCHK 1
#endif
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef __wasm__
extern uint8_t *g_mem;
#endif
void dispatch_indirect(CPU *c, uint32_t addr);
int  mem_is_committed(uint32_t a);

uint64_t g_gen_calls = 0, g_gen_insns = 0, g_gen_bail = 0;
static uint32_t g_gen_bop = 0, g_gen_bpc = 0;
static uint32_t g_gen_bail_ops[16]; static int g_gen_bail_n = 0;

/* GENTRACE=1: report every opcode the interpreter cannot run, immediately
 * (the unlifted code in this exe is mostly compiler-generated static
 * initializers, and a silent bail makes their side effects vanish). */
static void gen_note_bail(uint32_t pc, uint32_t op){
    static int shown = 0;
    static uint32_t seen[64]; static int nseen = 0;
    if (!getenv("GENTRACE") || shown >= 200) return;
    for (int i = 0; i < nseen; i++) if (seen[i] == op) return;
    if (nseen < 64) seen[nseen++] = op;
    shown++;
    fprintf(stderr, "[gen] cannot execute op=0x%02x at 0x%08x  bytes:", op, pc);
    for (int q = 0; q < 8; q++) fprintf(stderr, " %02x", MR8(pc + q));
    fprintf(stderr, "\n");
    fflush(stderr);
}

#define BAIL(pc_,op_) do{ g_gen_bail++; g_gen_bop=(op_); g_gen_bpc=(pc_); gen_note_bail((pc_),(op_)); \
        { int _d=0; for(int _q=0;_q<g_gen_bail_n;_q++) if(g_gen_bail_ops[_q]==(op_)) _d=1; \
          if(!_d && g_gen_bail_n<16) g_gen_bail_ops[g_gen_bail_n++]=(op_); } \
        goto bail; }while(0)

/* commit-checked access; bail on failure */
#define CHK(a_,n_) do{ if(!mem_is_committed(a_) || !mem_is_committed((a_)+(n_)-1)) \
                         BAIL(pc, 0xFFFFFFFEu); }while(0)

typedef struct { int is_reg; int reg; uint32_t ea; int len; } Opnd;

/* FS/GS segment override (0x64 / 0x65).  The CRT's SEH epilog writes the
 * handler chain back with `mov fs:[0], ecx` (64 89 0d 00 00 00 00) and a
 * lifted function's switch may tail-call into .text, so the interpreter runs
 * that epilog.  Without the prefix the opcode 0x64 is unknown: the
 * interpreter bailed in the middle of the epilog, restored esp (undoing the
 * pops of ebx/esi/edi) and the caller's `this` (edi) came back 0 - the engine
 * init then wrote every member through a NULL this and its cleanup path made
 * a virtual call on address 0 (/GS, TerminateProcess 0xC0000409).  The
 * override only redirects an ABSOLUTE memory operand (mod=00 rm=101 or a SIB
 * with base=101), which is the only form the CRT uses (`fs:[0]`). */
static uint32_t g_seg_add;

/* Decode ModRM (+SIB +disp).  len = bytes consumed from the modrm on.    */
static Opnd modrm(CPU *c, uint32_t p, int *rf){
    Opnd o = {0,0,0,0};
    uint8_t m = MR8(p);
    int mod = m >> 6, rm = m & 7;
    *rf = (m >> 3) & 7;
    int len = 1; uint32_t base = 0;
    if (mod == 3){ o.is_reg = 1; o.reg = rm; o.len = 1; return o; }
    if (rm == 4){                                   /* SIB */
        uint8_t sib = MR8(p + 1); len++;
        int sc = sib >> 6, ix = (sib >> 3) & 7, bs = sib & 7;
        if (bs == 5 && mod == 0){ base = MR32(p + len) + g_seg_add; len += 4; }
        else base = c->r[bs];
        if (ix != 4) base += c->r[ix] << sc;
    } else if (rm == 5 && mod == 0){ base = MR32(p + 1) + g_seg_add; len += 4; }
    else base = c->r[rm];
    if      (mod == 1){ base += (uint32_t)(int32_t)(int8_t)MR8(p + len); len += 1; }
    else if (mod == 2){ base += MR32(p + len); len += 4; }
    o.ea = base; o.len = len; return o;
}

/* GENLOG=<file>: append every distinct address the interpreter is entered at.
 * Those are exactly the functions the lift does not have (the boot falls back
 * to the interpreter for them), so they are the seeds the next lift needs. */
static void gen_note_entry(uint32_t entry){
    static FILE *f = (FILE *)-1;
    static uint32_t tbl[1u << 17]; static int n = 0;
    if (f == (FILE *)-1){ const char *p = getenv("GENLOG"); f = (p && *p) ? fopen(p, "a") : 0; }
    if (!f) return;
    uint32_t h = (entry * 2654435761u) >> 15;          /* 17-bit open addressing */
    for (unsigned i = 0; i < (1u << 17); i++){
        uint32_t hh = (h + i) & ((1u << 17) - 1);
        if (tbl[hh] == entry) return;
        if (!tbl[hh]){ tbl[hh] = entry; n++; fprintf(f, "%08x\n", entry); fflush(f); return; }
    }
    (void)n;
}

int run_generated(CPU *c, uint32_t entry){
    uint32_t pc = entry, esp0 = c->esp;
    /* card t_eb093bc6: a entrada do interpretador vem de dispatch_indirect com
     * um alvo que ja' e' lixo (medido: entry=0x1f7a0500 = 0x701f7a05<<4, o pc
     * do crash RendDX9).  GENENTRYBAD=1 nomeia QUEM chamou (return address
     * empurrado) e a cadeia host, so' quando o entry nao e' endereco de codigo
     * plausivel, entao custo zero fora do caso de interesse. */
    { static int on = -1; static unsigned long nb = 0;
      if (on < 0) on = getenv("GENENTRYBAD") ? 1 : 0;
      int plau = (entry >= 0x00401000u && entry < 0x00d219afu) || entry >= 0x70000000u;
      if (on && !plau && nb < 20){
          nb++;
          uint32_t ret = (c->esp >= 0x03000000u && c->esp < 0x80000000u) ? MR32(c->esp) : 0u;
          void *bt[24]; int n = backtrace(bt, 24);
          fprintf(stderr, "[genbad] #%lu entry=%08x ret=%08x esp=%08x ebp=%08x eax=%08x"
                          " ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x\n",
                  nb, entry, ret, c->esp, c->ebp, c->eax, c->ecx, c->edx, c->ebx, c->esi, c->edi);
          for (int i = 0; i < n && i < 16; i++) fprintf(stderr, "   [genbad-bt] %p\n", bt[i]);
          fflush(stderr); } }
    /* card t_4dbe79ac: com o join ativo o SIGSEGV cai dentro do interpretador
     * aqui (`push` em esp=0x10000004 -> escreve em guest 0x10000000, pagina nao
     * commitida), enquanto o laco do frame tem esp=0x05feeda4.  GENESP=1 loga a
     * ENTRADA do interpretador quando o esp salta (|delta| > 0x800) ou quando
     * nao e' pilha (0x10000000 = base do heap), com o backtrace do host. */
    { static int fw = -1; static uint32_t last = 0; static unsigned long nl = 0;
      if (fw < 0){ const char *v = getenv("GENESP"); fw = (v && *v) ? atoi(v) : 0; }
      if (fw && nl < 200){
          int bogus = (esp0 < 0x00400000u) || (esp0 >= 0x10000000u && esp0 < 0x58000000u) || esp0 >= 0x80000000u;
          (void)last;
          if (bogus){
              void *bt[20]; int n = backtrace(bt, 20);
              nl++;
              fprintf(stderr, "[genesp] entry=%08x esp=%08x prev=%08x%s eax=%08x ecx=%08x ebp=%08x%s\n",
                      entry, esp0, last, "", c->eax, c->ecx, c->ebp,
                      bogus ? "  <<< ESP NAO E' PILHA" : "");
              for (int i = 0; i < n && i < 14; i++)
                  fprintf(stderr, "     [genesp-bt] %p\n", bt[i]);
              fflush(stderr);
          }
          last = esp0;
      } }
    /* Everything the block may change must be undone when the interpreter
     * cannot finish: `bail` means "this call was not executed", so the client
     * (dispatch_indirect) swallows it and the caller keeps running.  Only esp
     * used to be restored, and that is not enough: the very first instructions
     * of a body are `push ebp; mov ebp,esp` (or the __EH_prolog helper's
     * `mov [eax],ebp; mov ebp,eax`), so a bail left the CALLER's frame pointer
     * pointing into the abandoned frame.  Measured on BFH: a vtable slot that
     * points four bytes into a function (0x4c6a03) bailed after its prologue,
     * App::init's ebp came back as 1 (a stack slot that held a boolean) and
     * the next std::string was built at address 0x4d -- SIGSEGV at
     * g_mem+0x100000000.  Save/restore the whole register file. */
    uint32_t r0[8]; for (int i = 0; i < 8; i++) r0[i] = c->r[i];
    uint32_t f0_cf = c->cf, f0_pf = c->pf, f0_af = c->af, f0_zf = c->zf,
             f0_sf = c->sf, f0_of = c->of, f0_df = c->df;
    g_gen_calls++;
    gen_note_entry(entry);
    /* GENENTRY=1 (card t_9035a196): quem chama codigo SEM corpo liftado, com o
     * endereco de retorno.  Foi assim que o laco do loader apareceu preso
     * dentro do interpretador (run_generated) e nao no laco liftado.
     * GENENTRY=2: so as entradas da thread do AUTOHOST/GUESTCALL. */
    { static int on = -1; static uint32_t seen[64]; static int ns = 0;
      extern __thread int tl_in_tutorial;
      if (on < 0){ const char *v = getenv("GENENTRY"); on = (v && *v) ? atoi(v) : 0; }
      if (on && !(on == 2 && !tl_in_tutorial)){
          int dup = 0; for (int i = 0; i < ns; i++) if (seen[i] == entry){ dup = 1; break; }
          if (!dup && ns < 64){ seen[ns++] = entry;
              fprintf(stderr, "[gen] entry 0x%08x from 0x%08x (esp=0x%08x) eax=0x%08x ecx=0x%08x\n",
                      entry, MR32(c->esp), c->esp, c->eax, c->ecx); } } }
    for (int budget = 0; budget < 200000; budget++){
        if (!mem_is_committed(pc)) BAIL(pc, 0xFFFFFFFFu);
        uint8_t op = MR8(pc);
        int osz16 = 0;
        g_seg_add = 0;
        while (op == 0x66 || op == 0x64 || op == 0x65){
            if (op == 0x66) osz16 = 1;                   /* operand size 16 */
            else g_seg_add = (op == 0x64) ? c->fs_base : c->gs_base;
            pc++; op = MR8(pc);
        }
        g_gen_insns++;
        /* card t_7bded549: primeira instrucao em que o esp NAO e' mais pilha,
         * com as 64 instrucoes (pc/op) que levaram ate' ela.  Foi assim que a
         * transicao esp=0x05feeaec -> heap no present do join ficou visivel
         * dentro do codigo interpretado do 0x945dbf. */
        /* card t_7bded549: watch de pc (RDXPC=0x945f96,...) -- nomeia o objeto
         * e a vtable no ponto exato do codigo INTERPRETADO da HUD de score. */
        { static int rw = -1; static uint32_t wpc[8]; static int wn; static unsigned long wcnt;
          if (rw < 0){ rw = 0; const char *e = getenv("RDXPC");
              while (e && *e && wn < 8){ wpc[wn++] = (uint32_t)strtoul(e, 0, 16);
                  e = strchr(e, ','); if (e) e++; } }
          if (rw && wn && wcnt < 40){ for (int i = 0; i < wn; i++) if (wpc[i] == pc){
              wcnt++;
              fprintf(stderr, "[rdxpc] #%lu pc=%08x entry=%08x esp=%08x ebp=%08x eax=%08x ebx=%08x"
                              " ecx=%08x edx=%08x esi=%08x edi=%08x\n",
                      wcnt, pc, entry, c->esp, c->ebp, c->eax, c->ebx, c->ecx, c->edx, c->esi, c->edi);
              fflush(stderr); break; } } }
        if (g_rdxesp_on){
            static uint32_t rp[64]; static uint8_t ro[64]; static int ri = 0, logged = 0;
            if (logged < 4 && !rdx_esp_ok(c->esp)){
                logged++;
                fprintf(stderr, "[genesp2] entry=%08x esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x"
                                " esi=%08x edi=%08x -- ultimas %d instrucoes do interpretador:\n",
                        entry, c->esp, c->ebp, c->eax, c->ecx, c->edx, c->esi, c->edi, 64);
                for (int i = 1; i <= 64; i++){
                    int k = (ri + i) & 63;
                    fprintf(stderr, "    [genesp2-path] pc=%08x op=%02x\n", rp[k], ro[k]);
                }
                fflush(stderr);
            }
            rp[ri] = pc; ro[ri] = (uint8_t)op; ri = (ri + 1) & 63;
        }
        int rf; Opnd o;
        uint32_t a, b, r;

        switch (op){
        /* ---- stack ---- */
        case 0x50: case 0x51: case 0x52: case 0x53:
        case 0x54: case 0x55: case 0x56: case 0x57:
            PUSH32(c->r[op-0x50]); pc++; continue;
        case 0x58: case 0x59: case 0x5A: case 0x5B:
        case 0x5C: case 0x5D: case 0x5E: case 0x5F:
            POP32(c->r[op-0x58]); pc++; continue;
        case 0x68: PUSH32(MR32(pc+1)); pc += 5; continue;                    /* push imm32 */
        case 0x6A: PUSH32((uint32_t)(int32_t)(int8_t)MR8(pc+1)); pc += 2; continue;
        case 0x9C: PUSH32(0x202u | (c->cf) | (c->pf<<2) | (c->zf<<6)
                          | (c->sf<<7) | (c->of<<11)); pc++; continue;       /* pushfd */
        case 0x9D: { uint32_t f; POP32(f);
                     c->cf=f&1; c->pf=(f>>2)&1; c->zf=(f>>6)&1;
                     c->sf=(f>>7)&1; c->of=(f>>11)&1; pc++; continue; }

        /* ---- mov ---- */
        case 0x8B: o = modrm(c,pc+1,&rf);
            if (o.is_reg) c->r[rf] = c->r[o.reg];
            else { CHK(o.ea,4); if (osz16) c->r[rf]=(c->r[rf]&0xFFFF0000u)|MR16(o.ea);
                   else c->r[rf]=MR32(o.ea); }
            pc += 1+o.len; continue;
        case 0x89: o = modrm(c,pc+1,&rf);
            if (o.is_reg){ if (osz16) c->r[o.reg]=(c->r[o.reg]&0xFFFF0000u)|(c->r[rf]&0xFFFFu);
                           else c->r[o.reg]=c->r[rf]; }
            else { CHK(o.ea,4); if (osz16) MR16(o.ea)=(uint16_t)c->r[rf]; else MR32(o.ea)=c->r[rf]; }
            pc += 1+o.len; continue;
        case 0x8A: o = modrm(c,pc+1,&rf);            /* mov r8, r/m8 */
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            if (rf<4) c->r[rf]=(c->r[rf]&~0xFFu)|a; else c->r[rf-4]=(c->r[rf-4]&~0xFF00u)|(a<<8);
            pc += 1+o.len; continue;
        case 0x88: o = modrm(c,pc+1,&rf);            /* mov r/m8, r8 */
            a = (rf<4)?(c->r[rf]&0xFFu):((c->r[rf-4]>>8)&0xFFu);
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|a;
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|(a<<8); }
            else { CHK(o.ea,1); MR8(o.ea)=(uint8_t)a; }
            pc += 1+o.len; continue;
        case 0xB0: case 0xB1: case 0xB2: case 0xB3:
        case 0xB4: case 0xB5: case 0xB6: case 0xB7: {                        /* mov r8, imm8 */
            int k = op-0xB0; a = MR8(pc+1);
            if (k<4) c->r[k]=(c->r[k]&~0xFFu)|a; else c->r[k-4]=(c->r[k-4]&~0xFF00u)|(a<<8);
            pc += 2; continue; }
        case 0xB8: case 0xB9: case 0xBA: case 0xBB:
        case 0xBC: case 0xBD: case 0xBE: case 0xBF:                          /* mov r32, imm32 */
            if (osz16){ c->r[op-0xB8]=(c->r[op-0xB8]&0xFFFF0000u)|MR16(pc+1); pc += 3; }
            else { c->r[op-0xB8] = MR32(pc+1); pc += 5; }
            continue;
        case 0xC6: o = modrm(c,pc+1,&rf); if (rf) BAIL(pc,op);
            a = MR8(pc+1+o.len);
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|a;
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|(a<<8); }
            else { CHK(o.ea,1); MR8(o.ea)=(uint8_t)a; }
            pc += 1+o.len+1; continue;
        case 0xC7: o = modrm(c,pc+1,&rf); if (rf) BAIL(pc,op);
            if (osz16){ a = MR16(pc+1+o.len);
                if (o.is_reg) c->r[o.reg]=(c->r[o.reg]&0xFFFF0000u)|a;
                else { CHK(o.ea,2); MR16(o.ea)=(uint16_t)a; }
                pc += 1+o.len+2; }
            else { a = MR32(pc+1+o.len);
                if (o.is_reg) c->r[o.reg]=a; else { CHK(o.ea,4); MR32(o.ea)=a; }
                pc += 1+o.len+4; }
            continue;
        case 0xA1: a = MR32(pc+1) + g_seg_add; CHK(a,4); c->eax = MR32(a); pc += 5; continue;
        case 0xA3: a = MR32(pc+1) + g_seg_add; CHK(a,4); MR32(a) = c->eax; pc += 5; continue;
        case 0x8D: o = modrm(c,pc+1,&rf); if (o.is_reg) BAIL(pc,op);
            c->r[rf] = o.ea - g_seg_add; pc += 1+o.len; continue;   /* lea: no segment base */

        /* ---- ALU: r/m32,r32 (op) and r32,r/m32 (op+2) ---- */
        case 0x01: case 0x09: case 0x11: case 0x19:
        case 0x21: case 0x29: case 0x31: case 0x39:
        case 0x03: case 0x0B: case 0x13: case 0x1B:
        case 0x23: case 0x2B: case 0x33: case 0x3B: {
            int dir = (op & 2) != 0;                 /* 1: dest register */
            int fn  = (op >> 3) & 7;
            o = modrm(c,pc+1,&rf);
            uint32_t rm = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            a = dir ? c->r[rf] : rm;
            b = dir ? rm       : c->r[rf];
            switch (fn){
            case 0: r=a+b; FLAGS_ADD(a,b,r,32); break;
            case 1: r=a|b; FLAGS_LOG(r,32); break;
            case 2: { uint32_t ci=c->cf; r=a+b+ci; FLAGS_ADC(a,b,r,ci,32); } break;
            case 3: { uint32_t ci=c->cf; r=a-b-ci; FLAGS_SBB(a,b,r,ci,32); } break;
            case 4: r=a&b; FLAGS_LOG(r,32); break;
            case 5: r=a-b; FLAGS_SUB(a,b,r,32); break;
            case 6: r=a^b; FLAGS_LOG(r,32); break;
            default: r=a-b; FLAGS_SUB(a,b,r,32); pc += 1+o.len; continue;  /* cmp: no write */
            }
            if (dir) c->r[rf]=r; else if (o.is_reg) c->r[o.reg]=r; else MR32(o.ea)=r;
            pc += 1+o.len; continue; }

        /* ---- group1: 0x83 sign-extended imm8, 0x81 imm32 ---- */
        case 0x81: case 0x83: {
            o = modrm(c,pc+1,&rf);
            int imm8 = (op == 0x83);
            b = imm8 ? (uint32_t)(int32_t)(int8_t)MR8(pc+1+o.len) : MR32(pc+1+o.len);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            switch (rf){
            case 0: r=a+b; FLAGS_ADD(a,b,r,32); break;
            case 1: r=a|b; FLAGS_LOG(r,32); break;
            case 2: { uint32_t ci=c->cf; r=a+b+ci; FLAGS_ADC(a,b,r,ci,32); } break;
            case 3: { uint32_t ci=c->cf; r=a-b-ci; FLAGS_SBB(a,b,r,ci,32); } break;
            case 4: r=a&b; FLAGS_LOG(r,32); break;
            case 5: r=a-b; FLAGS_SUB(a,b,r,32); break;
            case 6: r=a^b; FLAGS_LOG(r,32); break;
            default: r=a-b; FLAGS_SUB(a,b,r,32);                        /* cmp */
                     pc += 1+o.len+(imm8?1:4); continue;
            }
            if (o.is_reg) c->r[o.reg]=r; else MR32(o.ea)=r;
            pc += 1+o.len+(imm8?1:4); continue; }

        /* ---- test / inc / dec ---- */
        case 0x85: o = modrm(c,pc+1,&rf);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            r = a & c->r[rf]; FLAGS_LOG(r,32); pc += 1+o.len; continue;
        case 0xA9: r = c->eax & MR32(pc+1); FLAGS_LOG(r,32); pc += 5; continue;
        case 0x40: case 0x41: case 0x42: case 0x43:
        case 0x44: case 0x45: case 0x46: case 0x47:
            { uint32_t cf0=c->cf; a=c->r[op-0x40]; r=a+1; FLAGS_ADD(a,1u,r,32);
              c->cf=cf0; c->r[op-0x40]=r; } pc++; continue;
        case 0x48: case 0x49: case 0x4A: case 0x4B:
        case 0x4C: case 0x4D: case 0x4E: case 0x4F:
            { uint32_t cf0=c->cf; a=c->r[op-0x48]; r=a-1; FLAGS_SUB(a,1u,r,32);
              c->cf=cf0; c->r[op-0x48]=r; } pc++; continue;

        /* ---- shifts ---- */
        case 0xC1: case 0xD1: case 0xD3: {
            o = modrm(c,pc+1,&rf);
            int extra = (op==0xC1) ? 1 : 0;
            uint32_t sh = (op==0xC1) ? (MR8(pc+1+o.len)&31u)
                        : (op==0xD1) ? 1u : (c->ecx & 31u);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            switch (rf){
            case 4: case 6: r = sh ? (a << sh) : a; if(sh) c->cf=(a>>(32-sh))&1; break; /* shl */
            case 5: r = sh ? (a >> sh) : a;         if(sh) c->cf=(a>>(sh-1))&1; break;  /* shr */
            case 7: r = sh ? (uint32_t)((int32_t)a >> sh) : a;
                    if(sh) c->cf=((int32_t)a>>(sh-1))&1; break;                          /* sar */
            default: BAIL(pc,op);
            }
            if (sh){ c->zf=(r==0); c->sf=(r>>31)&1; c->pf=parity8(r); }
            if (o.is_reg) c->r[o.reg]=r; else MR32(o.ea)=r;
            pc += 1+o.len+extra; continue; }

        /* ---- group3 (0xF7) ---- */
        case 0xF7: {
            o = modrm(c,pc+1,&rf);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            switch (rf){
            case 0: r = a & MR32(pc+1+o.len); FLAGS_LOG(r,32);
                    pc += 1+o.len+4; continue;                                   /* test */
            case 2: r = ~a; break;                                               /* not  */
            case 3: r = 0u-a; FLAGS_SUB(0u,a,r,32); break;                       /* neg  */
            case 4: { uint64_t p=(uint64_t)c->eax*(uint64_t)a;                   /* mul  */
                      c->eax=(uint32_t)p; c->edx=(uint32_t)(p>>32);
                      c->cf=c->of=(c->edx!=0); pc += 1+o.len; continue; }
            case 5: { int64_t p=(int64_t)(int32_t)c->eax*(int64_t)(int32_t)a;    /* imul */
                      c->eax=(uint32_t)p; c->edx=(uint32_t)((uint64_t)p>>32);
                      c->cf=c->of=((int64_t)(int32_t)c->eax!=p); pc += 1+o.len; continue; }
            case 6: { if(!a) BAIL(pc,op);                                        /* div  */
                      uint64_t n=((uint64_t)c->edx<<32)|c->eax;
                      c->eax=(uint32_t)(n/a); c->edx=(uint32_t)(n%a);
                      pc += 1+o.len; continue; }
            case 7: { if(!a) BAIL(pc,op);                                        /* idiv */
                      int64_t n=(int64_t)(((uint64_t)c->edx<<32)|c->eax);
                      c->eax=(uint32_t)(n/(int32_t)a); c->edx=(uint32_t)(n%(int32_t)a);
                      pc += 1+o.len; continue; }
            default: BAIL(pc,op);
            }
            if (o.is_reg) c->r[o.reg]=r; else MR32(o.ea)=r;
            pc += 1+o.len; continue; }

        /* ---- imul imm ---- */
        case 0x69: case 0x6B: {
            o = modrm(c,pc+1,&rf);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            b = (op==0x6B) ? (uint32_t)(int32_t)(int8_t)MR8(pc+1+o.len) : MR32(pc+1+o.len);
            int64_t p = (int64_t)(int32_t)a * (int64_t)(int32_t)b;
            c->r[rf] = (uint32_t)p; c->cf = c->of = ((int64_t)(int32_t)(uint32_t)p != p);
            pc += 1+o.len+((op==0x6B)?1:4); continue; }

        /* ---- conditional jumps ---- */
        case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77:
        case 0x78: case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D: case 0x7E: case 0x7F: {
            int t; switch (op & 0xF){
            case 0x0:t=CC_O;break;  case 0x1:t=CC_NO;break; case 0x2:t=CC_B;break;  case 0x3:t=CC_AE;break;
            case 0x4:t=CC_E;break;  case 0x5:t=CC_NE;break; case 0x6:t=CC_BE;break; case 0x7:t=CC_A;break;
            case 0x8:t=CC_S;break;  case 0x9:t=CC_NS;break; case 0xA:t=CC_P;break;  case 0xB:t=CC_NP;break;
            case 0xC:t=CC_L;break;  case 0xD:t=CC_GE;break; case 0xE:t=CC_LE;break; default:t=CC_G;break; }
            pc += 2; if (t) pc += (uint32_t)(int32_t)(int8_t)MR8(pc-1);
            continue; }
        case 0xE9: pc += 5 + MR32(pc+1); continue;
        case 0xEB: pc += 2 + (uint32_t)(int32_t)(int8_t)MR8(pc+1); continue;

        /* ---- 0x0F two-byte ---- */
        case 0x0F: {
            uint8_t o2 = MR8(pc+1);
            if (o2 >= 0x80 && o2 <= 0x8F){                       /* jcc rel32 */
                int t; switch (o2 & 0xF){
                case 0x0:t=CC_O;break;  case 0x1:t=CC_NO;break; case 0x2:t=CC_B;break;  case 0x3:t=CC_AE;break;
                case 0x4:t=CC_E;break;  case 0x5:t=CC_NE;break; case 0x6:t=CC_BE;break; case 0x7:t=CC_A;break;
                case 0x8:t=CC_S;break;  case 0x9:t=CC_NS;break; case 0xA:t=CC_P;break;  case 0xB:t=CC_NP;break;
                case 0xC:t=CC_L;break;  case 0xD:t=CC_GE;break; case 0xE:t=CC_LE;break; default:t=CC_G;break; }
                uint32_t rel = MR32(pc+2); pc += 6; if (t) pc += rel; continue; }
            if (o2 >= 0x90 && o2 <= 0x9F){                       /* setcc r/m8 */
                int t; switch (o2 & 0xF){
                case 0x0:t=CC_O;break;  case 0x1:t=CC_NO;break; case 0x2:t=CC_B;break;  case 0x3:t=CC_AE;break;
                case 0x4:t=CC_E;break;  case 0x5:t=CC_NE;break; case 0x6:t=CC_BE;break; case 0x7:t=CC_A;break;
                case 0x8:t=CC_S;break;  case 0x9:t=CC_NS;break; case 0xA:t=CC_P;break;  case 0xB:t=CC_NP;break;
                case 0xC:t=CC_L;break;  case 0xD:t=CC_GE;break; case 0xE:t=CC_LE;break; default:t=CC_G;break; }
                o = modrm(c,pc+2,&rf);
                if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|(uint32_t)t;
                               else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|((uint32_t)t<<8); }
                else { CHK(o.ea,1); MR8(o.ea)=(uint8_t)t; }
                pc += 2+o.len; continue; }
            if (o2 == 0xB6 || o2 == 0xB7 || o2 == 0xBE || o2 == 0xBF){   /* movzx/movsx */
                int wide = (o2 & 1), sx = (o2 >= 0xBE);
                o = modrm(c,pc+2,&rf);
                if (o.is_reg) a = wide ? (c->r[o.reg]&0xFFFFu)
                                       : ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu));
                else { CHK(o.ea, wide?2:1); a = wide ? MR16(o.ea) : MR8(o.ea); }
                c->r[rf] = sx ? (wide ? (uint32_t)(int32_t)(int16_t)a
                                      : (uint32_t)(int32_t)(int8_t)a) : a;
                pc += 2+o.len; continue; }
            if (o2 == 0xAF){                                     /* imul r32, r/m32 */
                o = modrm(c,pc+2,&rf);
                a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
                int64_t p = (int64_t)(int32_t)c->r[rf] * (int64_t)(int32_t)a;
                c->r[rf] = (uint32_t)p; c->cf = c->of = ((int64_t)(int32_t)(uint32_t)p != p);
                pc += 2+o.len; continue; }
            if (o2 == 0x1F){ o = modrm(c,pc+2,&rf); pc += 2+o.len; continue; }   /* nop */
            BAIL(pc, 0x0F00u | o2); }

        /* ---- group5 (0xFF) ---- */
        case 0xFF: {
            o = modrm(c,pc+1,&rf);
            switch (rf){
            case 0: case 1: {                                    /* inc/dec r/m32 */
                a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
                uint32_t cf0=c->cf;
                if (rf==0){ r=a+1; FLAGS_ADD(a,1u,r,32); } else { r=a-1; FLAGS_SUB(a,1u,r,32); }
                c->cf=cf0;
                if (o.is_reg) c->r[o.reg]=r; else MR32(o.ea)=r;
                pc += 1+o.len; continue; }
            case 2: {                                            /* call r/m32 */
                uint32_t t = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
                uint32_t next = pc+1+o.len;
                PUSH32(next); dispatch_indirect(c, t); pc = next; continue; }   /* see below */
            case 4: {                                            /* jmp r/m32 */
                uint32_t t = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
                pc = t; continue; }
            case 6: {                                            /* push r/m32 */
                a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
                PUSH32(a); pc += 1+o.len; continue; }
            default: BAIL(pc,op);
            } }
        case 0x8F: o = modrm(c,pc+1,&rf); if (rf) BAIL(pc,op);   /* pop r/m32 */
            { uint32_t v; POP32(v);
              if (o.is_reg) c->r[o.reg]=v; else { CHK(o.ea,4); MR32(o.ea)=v; } }
            pc += 1+o.len; continue;

        /* ---- call / return ---- */
        case 0xE8: {
            uint32_t next = pc + 5, t = next + MR32(pc+1);
            PUSH32(next);
            dispatch_indirect(c, t);
            /* return point = the pushed address (NOT c->eip): with RETEIP=0 a
             * lifted ret does not write c->eip; the model already ignores modified
             * return addresses, and a lifted caller always continues at 'next'. */
            pc = next; continue; }
        case 0xC3: POP32(c->eip); return 1;
        case 0xC2: { uint16_t n = MR16(pc+1); POP32(c->eip); c->esp += n; return 1; }
        /* ---- 0x84 test r/m8, r8 ---- */
        case 0x84: o = modrm(c,pc+1,&rf);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            b = (rf<4)?(c->r[rf]&0xFFu):((c->r[rf-4]>>8)&0xFFu);
            r = a & b; FLAGS_LOG(r,8); pc += 1+o.len; continue;
        /* ---- 0x86/0x87 xchg ---- */
        case 0x86: o = modrm(c,pc+1,&rf);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            b = (rf<4)?(c->r[rf]&0xFFu):((c->r[rf-4]>>8)&0xFFu);
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|b;
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|(b<<8); }
            else { CHK(o.ea,1); MR8(o.ea)=(uint8_t)b; }
            if (rf<4) c->r[rf]=(c->r[rf]&~0xFFu)|a; else c->r[rf-4]=(c->r[rf-4]&~0xFF00u)|(a<<8);
            pc += 1+o.len; continue;
        case 0x87: o = modrm(c,pc+1,&rf);
            a = o.is_reg ? c->r[o.reg] : ({ CHK(o.ea,4); MR32(o.ea); });
            b = c->r[rf];
            if (o.is_reg) c->r[o.reg]=b; else { CHK(o.ea,4); MR32(o.ea)=b; }
            c->r[rf]=a; pc += 1+o.len; continue;
        case 0x90: case 0x91: case 0x92: case 0x93:
        case 0x94: case 0x95: case 0x96: case 0x97: {                /* xchg eax,r */
            if (op == 0x90){ pc++; continue; }
            a = c->eax; b = c->r[op-0x90]; c->eax = b; c->r[op-0x90] = a;
            pc++; continue; }
        /* ---- 0x80 group1, 8-bit, imm8 ---- */
        case 0x80: {
            o = modrm(c,pc+1,&rf);
            b = (uint32_t)MR8(pc+1+o.len);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            switch (rf){
            case 0: r=a+b; FLAGS_ADD(a,b,r,8); break;
            case 1: r=a|b; FLAGS_LOG(r,8); break;
            case 2: { uint32_t ci=c->cf; r=a+b+ci; FLAGS_ADC(a,b,r,ci,8); } break;
            case 3: { uint32_t ci=c->cf; r=a-b-ci; FLAGS_SBB(a,b,r,ci,8); } break;
            case 4: r=a&b; FLAGS_LOG(r,8); break;
            case 5: r=a-b; FLAGS_SUB(a,b,r,8); break;
            case 6: r=a^b; FLAGS_LOG(r,8); break;
            default: r=a-b; FLAGS_SUB(a,b,r,8); pc += 1+o.len+1; continue; }
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|(r&0xFFu);
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|((r&0xFFu)<<8); }
            else MR8(o.ea)=(uint8_t)r;
            pc += 1+o.len+1; continue; }
        /* ---- 0xF6 group3, 8-bit ---- */
        case 0xF6: {
            o = modrm(c,pc+1,&rf);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            switch (rf){
            case 0: r = a & (uint32_t)MR8(pc+1+o.len); FLAGS_LOG(r,8);
                    pc += 1+o.len+1; continue;                          /* test */
            case 2: r = (~a) & 0xFFu; break;                            /* not  */
            case 3: r = (0u - a) & 0xFFu; FLAGS_SUB(0u,a,r,8); break;   /* neg  */
            case 4: { uint32_t p=(uint32_t)(c->eax & 0xFFu)*a;          /* mul  */
                      c->eax=(c->eax&~0xFFFFu)|(p&0xFFFFu); c->cf=c->of=(p>0xFFu);
                      pc += 1+o.len; continue; }
            case 5: { int32_t p=(int32_t)(int8_t)(c->eax&0xFF)*(int32_t)(int8_t)a; /* imul */
                      c->eax=(c->eax&~0xFFFFu)|((uint32_t)p&0xFFFFu);
                      c->cf=c->of=((int32_t)(int8_t)(uint32_t)(p&0xFF)!=p);
                      pc += 1+o.len; continue; }
            default: BAIL(pc,op); }
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|(r&0xFFu);
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|((r&0xFFu)<<8); }
            else MR8(o.ea)=(uint8_t)r;
            pc += 1+o.len; continue; }
        /* ---- 0xFE inc/dec r/m8 ---- */
        case 0xFE: {
            o = modrm(c,pc+1,&rf);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            uint32_t cf0 = c->cf;
            if (rf == 0){ r=a+1; FLAGS_ADD(a,1u,r,8); } else { r=a-1; FLAGS_SUB(a,1u,r,8); }
            c->cf = cf0;
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|(r&0xFFu);
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|((r&0xFFu)<<8); }
            else MR8(o.ea)=(uint8_t)r;
            pc += 1+o.len; continue; }
        case 0xC0: case 0xD0: case 0xD2: {                              /* shifts, 8-bit */
            o = modrm(c,pc+1,&rf);
            int extra = (op==0xC0) ? 1 : 0;
            uint32_t sh = (op==0xC0) ? (MR8(pc+1+o.len)&31u)
                        : (op==0xD0) ? 1u : (c->ecx & 31u);
            a = o.is_reg ? ((o.reg<4)?(c->r[o.reg]&0xFFu):((c->r[o.reg-4]>>8)&0xFFu))
                         : ({ CHK(o.ea,1); (uint32_t)MR8(o.ea); });
            switch (rf){
            case 4: case 6: r = sh ? ((a << sh) & 0xFFu) : a; if(sh) c->cf=(a>>(8-sh))&1; break;
            case 5: r = sh ? (a >> sh) : a; if(sh) c->cf=(a>>(sh-1))&1; break;
            case 7: r = sh ? (uint32_t)(((int32_t)(int8_t)a) >> sh) & 0xFFu : a;
                    if(sh) c->cf=(((int32_t)(int8_t)a)>>(sh-1))&1; break;
            default: BAIL(pc,op); }
            if (sh){ c->zf=(r==0); c->sf=(r>>7)&1; c->pf=parity8(r); }
            if (o.is_reg){ if (o.reg<4) c->r[o.reg]=(c->r[o.reg]&~0xFFu)|(r&0xFFu);
                           else c->r[o.reg-4]=(c->r[o.reg-4]&~0xFF00u)|((r&0xFFu)<<8); }
            else MR8(o.ea)=(uint8_t)r;
            pc += 1+o.len+extra; continue; }
        case 0x9B: pc++; continue;                                       /* fwait */

        /* ---- x87 (0xD8..0xDF): the unlifted static initializers in this exe
         * are mostly float-constant copies (fld m32 / fstp m32); without them
         * those thunks bail out and their side effects (the settings
         * singleton!) never happen. ---- */
        case 0xD8: case 0xD9: case 0xDA: case 0xDB:
        case 0xDC: case 0xDD: case 0xDE: case 0xDF: {
            o = modrm(c,pc+1,&rf);
            int reg_form = o.is_reg;
            int sub = o.reg;                    /* reg field of the modrm */
            if (op == 0xD9 && reg_form){
                if (sub == 0){ double v = ST(o.reg-0); FPUSH(v); pc += 2; continue; }   /* fld st(i) */
                if (sub == 1){ double t = ST(0); ST(0) = ST(o.reg-0); ST(o.reg-0) = t; pc += 2; continue; } /* fxch */
                switch (MR8(pc+1)){
                case 0xD0: pc += 2; continue;                                     /* fnop   */
                case 0xE0: ST(0) = -ST(0); pc += 2; continue;                     /* fchs   */
                case 0xE1: ST(0) = (ST(0) < 0) ? -ST(0) : ST(0); pc += 2; continue;/* fabs  */
                case 0xE4: fcompare(c, ST(0), 0.0); pc += 2; continue;            /* ftst   */
                case 0xE8: FPUSH(1.0); pc += 2; continue;                         /* fld1   */
                case 0xEE: FPUSH(0.0); pc += 2; continue;                         /* fldz   */
                case 0xF6: c->top = (c->top + 1) & 7; pc += 2; continue;          /* fdecstp */
                case 0xF7: c->top = (c->top - 1) & 7; pc += 2; continue;          /* fincstp */
                default: BAIL(pc, op); }
            }
            if ((op == 0xDE || op == 0xDA) && reg_form){
                double s0 = ST(0), s1 = ST(1), res;
                switch (sub){
                case 0: case 1: case 4: case 5: case 6: case 7:
                    res = (sub==0) ? s1+s0 : (sub==1) ? s1*s0
                        : (sub==4) ? s1-s0 : (sub==5) ? s0-s1
                        : (sub==6) ? s1/s0 : s0/s1;
                    FPOP(); ST(0) = res;         /* faddp/fmulp/fsubp/fsubrp/fdivp/fdivrp */
                    pc += 2; continue;
                default: BAIL(pc, op); }
            }
            if (reg_form){ BAIL(pc, op); }
            switch (op){
            case 0xD9:
                switch (rf){
                case 0: { CHK(o.ea,4); float v; memcpy(&v, g_mem+o.ea, 4); FPUSH(v); }      /* fld m32  */
                        pc += 1+o.len; continue;
                case 2: { float v=(float)ST(0); CHK(o.ea,4); memcpy(g_mem+o.ea,&v,4); }     /* fst m32  */
                        pc += 1+o.len; continue;
                case 3: { float v=(float)ST(0); CHK(o.ea,4); memcpy(g_mem+o.ea,&v,4); FPOP(); }
                        pc += 1+o.len; continue;                                            /* fstp m32 */
                case 5: { CHK(o.ea,2); c->fcw = MR16(o.ea); } pc += 1+o.len; continue;      /* fldcw    */
                case 7: { CHK(o.ea,2); MR16(o.ea) = fsw_get(c); } pc += 1+o.len; continue;  /* fnstcw   */
                default: BAIL(pc, op); }
            case 0xDD:
                switch (rf){
                case 0: { CHK(o.ea,8); double v; memcpy(&v, g_mem+o.ea, 8); FPUSH(v); }     /* fld m64  */
                        pc += 1+o.len; continue;
                case 2: { double v=ST(0); CHK(o.ea,8); memcpy(g_mem+o.ea,&v,8); }
                        pc += 1+o.len; continue;                                            /* fst m64  */
                case 3: { double v=ST(0); CHK(o.ea,8); memcpy(g_mem+o.ea,&v,8); FPOP(); }
                        pc += 1+o.len; continue;                                            /* fstp m64 */
                case 7: c->eax = (c->eax & 0xFFFF0000u) | fsw_get(c); pc += 1+o.len; continue; /* fnstsw */
                default: BAIL(pc, op); }
            case 0xDB:
                switch (rf){
                case 0: { CHK(o.ea,4); int32_t v = (int32_t)MR32(o.ea); FPUSH((double)v); } /* fild m32 */
                        pc += 1+o.len; continue;
                case 2: { int32_t v=(int32_t)ST(0); CHK(o.ea,4); MR32(o.ea)=(uint32_t)v; }
                        pc += 1+o.len; continue;                                            /* fist m32 */
                case 3: { int32_t v=(int32_t)ST(0); CHK(o.ea,4); MR32(o.ea)=(uint32_t)v; FPOP(); }
                        pc += 1+o.len; continue;                                            /* fistp    */
                case 7: { CHK(o.ea,8); int64_t v=(int64_t)ST(0); memcpy(g_mem+o.ea,&v,8); FPOP(); }
                        pc += 1+o.len; continue;                                            /* fistp m64*/
                default: BAIL(pc, op); }
            case 0xDF:
                switch (rf){
                case 0: { CHK(o.ea,2); int16_t v=(int16_t)MR16(o.ea); FPUSH((double)v); }
                        pc += 1+o.len; continue;                                            /* fild m16 */
                case 2: { int16_t v=(int16_t)ST(0); CHK(o.ea,2); MR16(o.ea)=(uint16_t)v; }
                        pc += 1+o.len; continue;
                case 3: { int16_t v=(int16_t)ST(0); CHK(o.ea,2); MR16(o.ea)=(uint16_t)v; FPOP(); }
                        pc += 1+o.len; continue;                                            /* fistp m16*/
                case 5: { CHK(o.ea,8); int64_t v; memcpy(&v, g_mem+o.ea, 8); FPUSH((double)v); }
                        pc += 1+o.len; continue;                                            /* fild m64 */
                case 7: { CHK(o.ea,8); int64_t v=(int64_t)ST(0); memcpy(g_mem+o.ea,&v,8); FPOP(); }
                        pc += 1+o.len; continue;
                default: BAIL(pc, op); }
            case 0xD8: case 0xDC: {
                double m;
                if (op == 0xD8){ CHK(o.ea,4); float v; memcpy(&v,g_mem+o.ea,4); m = v; }
                else            { CHK(o.ea,8); memcpy(&m,g_mem+o.ea,8); }
                switch (rf){
                case 0: ST(0) = ST(0) + m; break;
                case 1: ST(0) = ST(0) * m; break;
                case 2: case 3: fcompare(c, ST(0), m); if (rf==3) FPOP(); break;
                case 4: ST(0) = ST(0) - m; break;
                case 5: ST(0) = m - ST(0); break;
                case 6: if (m == 0.0) BAIL(pc, op); ST(0) = ST(0) / m; break;
                default: if (ST(0) == 0.0) BAIL(pc, op); ST(0) = m / ST(0); break; }
                pc += 1+o.len; continue; }
            default: BAIL(pc, op);
            } }

        case 0x98: c->eax = (uint32_t)(int32_t)(int16_t)c->eax; pc++; continue;   /* cwde */
        case 0x99: c->edx = (c->eax & 0x80000000u) ? 0xFFFFFFFFu : 0u; pc++; continue; /* cdq */
        case 0x9E: { uint32_t ah = (c->eax >> 8) & 0xFFu;                         /* sahf */
                     c->cf=ah&1; c->pf=(ah>>2)&1; c->af=(ah>>4)&1;
                     c->zf=(ah>>6)&1; c->sf=(ah>>7)&1; pc++; continue; }
        case 0x9F: { uint32_t ah = (c->cf)|(1u<<1)|(c->pf<<2)|(c->af<<4)|(c->zf<<6)|(c->sf<<7);
                     c->eax = (c->eax & 0xFFFF00FFu) | (ah << 8); pc++; continue; }  /* lahf */
        case 0xC9: c->esp = c->ebp; POP32(c->ebp); pc++; continue;               /* leave */
        case 0xF0: pc++; continue;                                               /* lock  */
        case 0x64: case 0x65: {                                                  /* fs:/gs: */
            uint8_t nx = MR8(pc+1);
            uint32_t segbase = (op == 0x64) ? c->fs_base : c->gs_base;
            if (nx == 0xA1){ a = segbase + MR32(pc+2); CHK(a,4); c->eax = MR32(a); pc += 6; continue; }
            if (nx == 0xA3){ a = segbase + MR32(pc+2); CHK(a,4); MR32(a) = c->eax; pc += 6; continue; }
            BAIL(pc, op); }
        /* ---- string ops (rep movs/stos): inline memcpy/memset in CRT code ---- */
        case 0xF3: {
            uint8_t nx = MR8(pc+1);
            if (nx == 0xA4 || nx == 0xA5 || nx == 0xAA || nx == 0xAB){
                int dir = c->df ? -1 : 1;
                if (nx == 0xA4){ while (c->ecx){ CHK(c->esi,1); CHK(c->edi,1);
                        MR8(c->edi) = MR8(c->esi); c->esi += dir; c->edi += dir; c->ecx--; } }
                else if (nx == 0xA5){ while (c->ecx){ CHK(c->esi,4); CHK(c->edi,4);
                        MR32(c->edi) = MR32(c->esi); c->esi += 4*dir; c->edi += 4*dir; c->ecx--; } }
                else if (nx == 0xAA){ while (c->ecx){ CHK(c->edi,1);
                        MR8(c->edi) = (uint8_t)c->eax; c->edi += dir; c->ecx--; } }
                else { while (c->ecx){ CHK(c->edi,4);
                        MR32(c->edi) = c->eax; c->edi += 4*dir; c->ecx--; } }
                pc += 2; continue; }
            if (nx == 0xC3){ pc += 2; POP32(c->eip); return 1; }   /* rep ret */
            BAIL(pc, op); }
        case 0xA4: { int dir = c->df ? -1 : 1; CHK(c->esi,1); CHK(c->edi,1);
                     MR8(c->edi) = MR8(c->esi); c->esi += dir; c->edi += dir; pc++; continue; }
        case 0xA5: { int dir = c->df ? -1 : 1; CHK(c->esi,4); CHK(c->edi,4);
                     MR32(c->edi) = MR32(c->esi); c->esi += 4*dir; c->edi += 4*dir; pc++; continue; }
        case 0xAA: { int dir = c->df ? -1 : 1; CHK(c->edi,1);
                     MR8(c->edi) = (uint8_t)c->eax; c->edi += dir; pc++; continue; }
        case 0xAB: { int dir = c->df ? -1 : 1; CHK(c->edi,4);
                     MR32(c->edi) = c->eax; c->edi += 4*dir; pc++; continue; }

        default: BAIL(pc,op);
        }
    }
    BAIL(pc, 0xFFFFFFFDu);                 /* budget exceeded */
bail:
    c->esp = esp0;                         /* the caller's return address is on top again */
    for (int i = 0; i < 8; i++) c->r[i] = r0[i];   /* the call did not happen */
    c->cf = f0_cf; c->pf = f0_pf; c->af = f0_af; c->zf = f0_zf;
    c->sf = f0_sf; c->of = f0_of; c->df = f0_df;
    return 0;
}

void genexec_report(void){
    if (!g_gen_calls) return;
    fprintf(stderr, "  generated guest code: %llu calls, %llu instructions",
            (unsigned long long)g_gen_calls, (unsigned long long)g_gen_insns);
    if (g_gen_bail){
        fprintf(stderr, ", %llu FAILED (last: 0x%02x @0x%08x; seen:",
                (unsigned long long)g_gen_bail, g_gen_bop, g_gen_bpc);
        for (int i = 0; i < g_gen_bail_n; i++) fprintf(stderr, " %02x", g_gen_bail_ops[i]);
        fprintf(stderr, ")");
    }
    fprintf(stderr, "\n");
}
