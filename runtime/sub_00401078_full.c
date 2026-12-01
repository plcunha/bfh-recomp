/* sub_00401078 — o "tick" do front end, COMPLETO (jump table resolvida).
 *
 * Por que este arquivo existe (card t_cd2ae44f, medido na r22):
 *   sub_00401078 é a função gigante (1732 insns, 210 blocos) que o front end
 *   chama a cada frame.  Lá dentro, em 0x41035d, há um switch de MSVC:
 *
 *       41035d  mov eax,[ebp+8]
 *       410360  add eax,-2
 *       410363  cmp eax,0x17
 *       410366  ja  0x410693            ; default
 *       41036c  jmp dword [eax*4+0x410a77]   ; 24 entradas de 4 bytes em .text
 *
 *   O lift que está em gen/all2/shard_0010.c foi gerado SEM JTSWITCH=1, então
 *   essa tabela virou um DISPATCH_TAIL: os 24 alvos (0x410373..0x41068c) não
 *   são blocos da função nem funções registradas em g_dtab.  Resultado medido:
 *
 *       [missing] chamada indireta a 0x004103b2 (dentro do .text, FORA do lift)
 *                 feita de 0xa8fd75cc
 *
 *   — o "caller" 0xa8fd75cc é lixo porque num tail dispatch NÃO existe endereço
 *   de retorno na pilha (a mensagem do dispatcher lê MR32(esp), que para um
 *   jump de switch é só o topo do frame do chamador).  O evento de menu que cai
 *   no case 0x4103b2 era simplesmente engolido: nada do front end acontecia,
 *   nenhum EndFrame/Present, e o MainMenuLogic seguia para o teardown.
 *
 * Este arquivo é o MESMO lift de sub_00401078 gerado com JTSWITCH=1
 * (`JTSWITCH=1 tools/lift.py bfheroes.exe 0x401078`), conferido por diff: os
 * 160 blocos que já existiam no shard são byte-idênticos; a única diferença são
 * os 52 blocos novos (os 24 cases + o corpo de cada um), ligados pelo `switch`
 * em 0x41036c.  O shard NÃO é tocado (md5 d2457f6388efbc8b42ff19f0c91ecee8):
 * o símbolo sub_00401078 do objeto /tmp/bfhobj4/shard_0010.o é renomeado para
 * sub_00401078_partial no build (build_f3d.sh), então os 4 call-sites diretos
 * (shard_0013/shard_0039, PUSH32(0x402488)) e a fntab passam a resolver aqui.
 */
#include "cpu.h"
#include "decls.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);

void sub_00401046(CPU *c);
void sub_00401078(CPU *c);
void sub_00406680(CPU *c);
void sub_004068b2(CPU *c);
void sub_00406a9e(CPU *c);
void sub_00406c35(CPU *c);
void sub_00406dba(CPU *c);
void sub_00406e02(CPU *c);
void sub_00406eca(CPU *c);
void sub_004074b4(CPU *c);
void sub_00407823(CPU *c);
void sub_00407b3a(CPU *c);
void sub_00408904(CPU *c);
void sub_00408981(CPU *c);
void sub_00408a43(CPU *c);
void sub_0040a2d6(CPU *c);
void sub_0040a301(CPU *c);
void sub_0040a615(CPU *c);
void sub_0040a959(CPU *c);
void sub_0040aa74(CPU *c);
void sub_0040abeb(CPU *c);
void sub_0040acff(CPU *c);
void sub_0040c058(CPU *c);
void sub_00411409(CPU *c);
void sub_00411500(CPU *c);
void sub_004121f8(CPU *c);
void sub_00412215(CPU *c);
void sub_004128d2(CPU *c);
void sub_00412b1a(CPU *c);
void sub_00414097(CPU *c);
void sub_00414b22(CPU *c);
void sub_00414f31(CPU *c);
void sub_00415de6(CPU *c);
void sub_0046659c(CPU *c);
void sub_0046dafe(CPU *c);
void sub_0046db82(CPU *c);
void sub_0046dbe5(CPU *c);
void sub_0046dc64(CPU *c);
void sub_0046dcd4(CPU *c);
void sub_0046dcea(CPU *c);
void sub_0046dd0e(CPU *c);
void sub_0046dd3d(CPU *c);
void sub_0046e2a4(CPU *c);
void sub_0046f002(CPU *c);
void sub_00470823(CPU *c);
void sub_00487f8b(CPU *c);
void sub_004882de(CPU *c);
void sub_004886b5(CPU *c);
void sub_0048fa83(CPU *c);
void sub_0048fbdb(CPU *c);
void sub_00491bc4(CPU *c);
void sub_00812620(CPU *c);
void sub_00859042(CPU *c);
void sub_00877cbc(CPU *c);
void sub_0087f910(CPU *c);
void sub_008a70b0(CPU *c);
void sub_008a7baf(CPU *c);
void sub_008adf18(CPU *c);
void sub_008adf27(CPU *c);
void sub_008ae610(CPU *c);

/* ===== sub_00401078  (2054 insns, 262 blocks) ===== */

/* PROBE t_99a31d03 (temporario, VTDBG=1): quem chama o dispatcher e com que
 * `this`.  A entrada faz `mov esi,ecx / call 0x401046 / mov ecx,[esi]`, ou
 * seja, o corpo (0x40f81b) roda com ecx/esi = *(this) -- e' esse ponteiro que
 * o case 0x410610 entrega como `this` de BF2Engine::startTutorial (0x40acff).
 * Imprimir os dois (o argumento da entrada e o *(this) do corpo) e' o que diz
 * qual dos dois objetos e' o engine. */
/* card t_4dbe79ac: o par de `esp` na janela 0x410082..0x41008b.
 *
 * O crash medido acontece dentro de sub_004886b5 (chamado em 0x41008e) com
 * c->esp = 0x10000004.  Entre 0x410082 e 0x41008b só existem `cmp` e `je` —
 * nenhum push/pop —, então o par (esp antes do call do renderFrame, esp depois
 * do retorno) separa "o renderFrame devolveu a pilha errada" de "a pilha já
 * estava quebrada antes".  `top` é o dword no topo da pilha no ponto medido
 * (para um stdcall saudável é o argumento/retorno esperado, não um ponteiro de
 * heap 0x1000xxxx).
 *
 * FPARLOG=<present>: liga a partir do present n.  Sem a variável, custo zero. */
static void fpar_probe(const char *tag, CPU *c, uint32_t esp_pre){
    static int fa = -1;
    extern unsigned long com_present_total(void);
    if (fa == -1){ const char *v = getenv("FPARLOG"); fa = v ? atoi(v) : 0; }
    if (fa <= 0) return;
    {
        unsigned long ps = com_present_total();
        static unsigned long n = 0;
        if (ps < (unsigned long)fa || n >= 240) return;
        n++;
        fprintf(stderr, "[fpar] %-8s presents=%lu esp_pre=%08x esp_post=%08x delta=%d "
                        "ebp=%08x [0x116e390]=%08x top=%08x\n",
                tag, ps, esp_pre, c->esp, (int)(esp_pre - c->esp), c->ebp,
                MR32(0x116e390u),
                mem_is_committed(c->esp) ? MR32(c->esp) : 0xdeadbeefu);
        fflush(stderr);
    }
}

static void vtdbg_dump(const char *tag, uint32_t o){
    if (!o || !mem_is_committed(o) || !mem_is_committed(o + 0x120u)){
        fprintf(stderr, "[vtdbg] %s ptr=0x%08x (fora do commit)\n", tag, o); return; }
    fprintf(stderr, "[vtdbg] %s ptr=0x%08x [0]=%08x [4]=%08x [8]=%08x [c]=%08x [10]=%08x "
                    "b48=%u b86=%u w118=%08x\n",
            tag, o, MR32(o), MR32(o+4u), MR32(o+8u), MR32(o+0xcu), MR32(o+0x10u),
            (unsigned)MR8(o+0x48u), (unsigned)MR8(o+0x86u), MR32(o+0x118u));
}
/* ===== VIEWPROBE (card t_6473688a) ======================================
 * O bloco de render do laco de frame so chega em 0x4882de (coleta de views) /
 * 0x4886b5 (submissao) se passar por CINCO guardas:
 *   0x40ff81  [engine+0x104] == 0
 *   0x40ff8e  0x46659c() == 0
 *   0x40ffa1  0x46dcd4([engine+0xf8]) != 0
 *   0x40ffb0  0x4068b2(engine) == 0
 *   0x40ffbc  byte [engine+0x86] != 0
 * VIEWPROBE=1 imprime cada guarda (primeiras 4 vezes por tag) e o estado do
 * gerenciador de views ([engine+0x1c]) nos pontos decisivos.  Sem isso nao se
 * sabe se o muro e' a lista vazia ou o caminho que nunca roda. */
static int vp_on(void){
    static int on = -1;
    if (on < 0){ const char *e = getenv("VIEWPROBE"); on = (e && *e && *e != '0'); }
    return on;
}
static void vp1(const char *tag, unsigned v){
    if (!vp_on()) return;
    static const char *seen[32]; static int cnt[32], n = 0; int i;
    for (i = 0; i < n; i++) if (seen[i] == tag) break;
    if (i == n){ if (n >= 32) return; seen[n] = tag; cnt[n] = 0; n++; }
    cnt[i]++;
    /* card t_e45b2718: as primeiras 4 de cada tag MAIS 1 a cada 2000, para
     * ver o ESTADO das guardas depois do join (nao so' na partida). */
    { if (cnt[i] > 4 && (cnt[i] % 2000) != 0) return;
      extern unsigned long com_present_total(void);
      fprintf(stderr, "[vp] %-24s = 0x%08x (%u) n=%d presents=%lu\n",
              tag, v, v, cnt[i], com_present_total());
      fflush(stderr); }
}
static void vpm(CPU *c, const char *tag){
    (void)c;
    if (!vp_on()) return;
    static int n = 0;
    n++;
    if (n > 300 && (n % 200)) {
        /* nunca esconder o caso interessante: lista/registro nao vazios */
        uint32_t eng0 = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
        uint32_t mgr0 = (eng0 && mem_is_committed(eng0+0x1cu)) ? MR32(eng0+0x1cu) : 0u;
        uint32_t b=0,e=0,b2=0,e2=0;
        if (mgr0 && mem_is_committed(mgr0+0x28u)){ b=MR32(mgr0+0x10u); e=MR32(mgr0+0x14u); b2=MR32(mgr0+0x20u); e2=MR32(mgr0+0x24u); }
        if (e <= b && e2 <= b2) return;
    }
    { uint32_t eng = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
      uint32_t mgr = (eng && mem_is_committed(eng+0x1cu)) ? MR32(eng+0x1cu) : 0u;
      uint32_t b10=0,e14=0,b20=0,e24=0,c28=0;
      if (mgr && mem_is_committed(mgr+0x28u)){
          b10 = MR32(mgr+0x10u); e14 = MR32(mgr+0x14u);
          b20 = MR32(mgr+0x20u); e24 = MR32(mgr+0x24u); c28 = MR32(mgr+0x28u);
      }
      fprintf(stderr, "[vpm] %-12s #%d eng=%08x mgr=%08x m0=%u"
                      " reg=[%08x..%08x) n=%d | list=[%08x..%08x) cap=%08x n=%d"
                      " | id1=%08x id2=%08x b10fb6c8=%u\n",
              tag, n, eng, mgr, (mgr && mem_is_committed(mgr)) ? MR8(mgr) : 0u,
              b10, e14, (int)((e14 - b10) >> 2), b20, e24, c28,
              (int)((e24 - b20) / 0x90u),
              mem_is_committed(0xe995fcu) ? MR32(0xe995fcu) : 0u,
              mem_is_committed(0xe99650u) ? MR32(0xe99650u) : 0u,
              mem_is_committed(0x10fb6c8u) ? MR8(0x10fb6c8u) : 0u);
      /* (card t_6473688a) o objeto de view do jogo: e' [ClientGameLogic+0xb8],
       * o mesmo que 0x945dbf testa antes de chamar vt+0x48.  Se estiver
       * preenchido, e' candidato natural a registro em mgr+0x10. */
      { uint32_t cgl = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
        uint32_t b = (cgl && mem_is_committed(cgl+0xb8u)) ? MR32(cgl+0xb8u) : 0u;
        uint32_t bvt = (b && mem_is_committed(b)) ? MR32(b) : 0u;
        fprintf(stderr, "[vpm]   cgl=%08x +428=%u +b8=%08x vt=%08x", cgl,
                (cgl && mem_is_committed(cgl+0x428u)) ? (unsigned)MR8(cgl+0x428u) : 0u,
                b, bvt);
        if (bvt && mem_is_committed(bvt+0xecu))
            fprintf(stderr, " | b8vt: +34=%08x +54=%08x +78=%08x +80=%08x +d8=%08x +e4=%08x +e8=%08x +ec=%08x",
                    mem_is_committed(bvt+0x34u) ? MR32(bvt+0x34u) : 0u,
                    mem_is_committed(bvt+0x54u) ? MR32(bvt+0x54u) : 0u,
                    mem_is_committed(bvt+0x78u) ? MR32(bvt+0x78u) : 0u,
                    mem_is_committed(bvt+0x80u) ? MR32(bvt+0x80u) : 0u,
                    mem_is_committed(bvt+0xd8u) ? MR32(bvt+0xd8u) : 0u,
                    mem_is_committed(bvt+0xe4u) ? MR32(bvt+0xe4u) : 0u,
                    mem_is_committed(bvt+0xe8u) ? MR32(bvt+0xe8u) : 0u,
                    mem_is_committed(bvt+0xecu) ? MR32(bvt+0xecu) : 0u);
        if (b && mem_is_committed(b+0x40u))
            fprintf(stderr, " | b8: +18=%08x +24=%08x +34=%08x +38=%08x +40=%08x",
                    mem_is_committed(b+0x18u) ? MR32(b+0x18u) : 0u,
                    mem_is_committed(b+0x24u) ? MR32(b+0x24u) : 0u,
                    mem_is_committed(b+0x34u) ? MR32(b+0x34u) : 0u,
                    mem_is_committed(b+0x38u) ? MR32(b+0x38u) : 0u,
                    MR32(b+0x40u));
        fprintf(stderr, "\n"); }
      for (int k = 0; k < 4; k++){
          uint32_t pa = b10 + 4u*(uint32_t)k;
          if (!b10 || pa + 3u >= e14 || !mem_is_committed(pa)) break;
          { uint32_t o = MR32(pa);
            uint32_t vt = (o && mem_is_committed(o)) ? MR32(o) : 0u;
            fprintf(stderr, "[vpm]   reg[%d] obj=%08x vt=%08x +18=%08x +24=%08x"
                            " +34=%08x +38=%08x +40=%08x\n", k, o, vt,
                    (o && mem_is_committed(o+0x18u)) ? MR32(o+0x18u) : 0u,
                    (o && mem_is_committed(o+0x24u)) ? MR32(o+0x24u) : 0u,
                    (o && mem_is_committed(o+0x34u)) ? MR32(o+0x34u) : 0u,
                    (o && mem_is_committed(o+0x38u)) ? MR32(o+0x38u) : 0u,
                    (o && mem_is_committed(o+0x40u)) ? MR32(o+0x40u) : 0u); }
      }
    }
    fflush(stderr);
}
void sub_00401078(CPU *restrict c) {
    { static int on = -1, n = 0;
      if (on < 0) on = getenv("VTDBG") ? 1 : 0;
      if (on && n < 6){ n++;
        uint32_t ret = mem_is_committed(c->esp) ? MR32(c->esp) : 0;
        fprintf(stderr, "[vtdbg] enter 401078 ecx(this)=0x%08x esi=0x%08x eax=0x%08x ret=0x%08x\n",
                c->ecx, c->esi, c->eax, ret);
        vtdbg_dump("arg-this", c->ecx); } }
    goto L_00401078;
L_00401078:; /* --- block --- */
    /* 00401078  jmp 0x401d3f */
    goto L_00401d3f;
L_00401d3f:; /* --- block --- */
    /* 00401d3f  push esi */
    PUSH32(c->esi);
    /* 00401d40  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 00401d42  call 0x401046 */
    PUSH32(0x401d47u); sub_00401046(c);
    /* 00401d47  mov ecx, dword ptr [esi] */
    c->ecx = (uint32_t)(MR32(c->esi));
    /* 00401d49  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00401d4a  jmp 0x40f81b */
    goto L_0040f81b;
L_0040f81b:; /* --- block --- */
    /* 0040f81b  push ebp */
    PUSH32(c->ebp);
    /* 0040f81c  sub esp, 0x70 */
    { uint32_t _a=c->esp,_b=0x70u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x04u); c->esp = (uint32_t)(_r); }
    /* 0040f81f  lea ebp, [esp - 4] */
    c->ebp = (uint32_t)((c->esp+0xfffffffcu));
    /* 0040f823  mov eax, dword ptr [0x1135bd0] */
    c->eax = (uint32_t)(MR32(0x1135bd0u));
    /* 0040f828  xor eax, ebp */
    { uint32_t _r=(c->eax) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0040f82a  mov dword ptr [ebp + 0x70], eax */
    MR32(c->ebp+0x70u) = (c->eax);
    /* 0040f82d  push 0x4c */
    PUSH32(0x4cu);
    /* 0040f82f  mov eax, 0xba266b */
    c->eax = (uint32_t)(0xba266bu);
    /* 0040f834  call 0x8adf27 */
    PUSH32(0x40f839u); sub_008adf27(c);
    /* 0040f839  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* PROBE t_99a31d03: e' ESTE esi que vira `this` no case 0x410610 */
    { static int on = -1, n = 0;
      if (on < 0) on = getenv("VTDBG") ? 1 : 0;
      if (on && n < 6){ n++; vtdbg_dump("body-esi", c->esi); } }
    /* PROBE t_e45b2718 (JPROBE=1): estado do laço de frame do front end */
    { extern void jp_enter(CPU*, uint32_t); jp_enter(c, c->esi); }
    /* AUTOHOST=1: chama BF2Engine::startTutorial com este `this` (ver win32_ext.c).
     * Devolve 1 enquanto o call roda: o dispatcher devolve TRUE ao inves de sair
     * pelo flag [esi+0x48], para o laco de frame (0x402476) continuar e o engine
     * nao ser destruido no teardown. */
    { static int on = -1;
      if (on < 0) on = (getenv("AUTOHOST") || getenv("RCREAL") || getenv("RCCMD") || getenv("RCEXEC") || getenv("CMDMAP") || getenv("FORCEJOIN")) ? 1 : 0;
      if (on){ extern int win32_engine_hook(CPU*, uint32_t);
               if (win32_engine_hook(c, c->esi)){ c->eax = 1u; goto L_00410a5a; } } }
    /* 0040f83b  cmp byte ptr [esi + 0x48], 0 */
    { uint32_t _a=MR8(c->esi+0x48u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 0040f83f  je 0x40f848 */
    if(CC_E) goto L_0040f848;
    goto L_0040f841;
L_0040f841:; /* --- block --- */
    /* PROBE t_e45b2718: early-out do laço ([esi+0x48] != 0) */
    { extern void jp_bail48(CPU*, uint32_t); jp_bail48(c, c->esi); }
    /* 0040f841  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x04u); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040f843  jmp 0x410a5a */
    goto L_00410a5a;
L_0040f848:; /* --- block --- */
    /* 0040f848  cmp byte ptr [esi + 0x86], 0 */
    { uint32_t _a=MR8(c->esi+0x86u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0040f84f  jne 0x40f859 */
    if(CC_NE) goto L_0040f859;
    goto L_0040f851;
L_0040f851:; /* --- block --- */
    /* PROBE t_e45b2718: [esi+0x86]==0 => Sleep(100) antes de qualquer tick */
    { extern void jp_sleep86(CPU*, uint32_t); jp_sleep86(c, c->esi); }
    /* 0040f851  push 0x64 */
    PUSH32(0x64u);
    /* 0040f853  call dword ptr [0x12b9304] */
    { uint32_t _ct = MR32(0x12b9304u); PUSH32(0x40f859u); DISPATCH_CALL(c, _ct); }
    /* 0040f859  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040f85f  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f861  je 0x40f874 */
    if(CC_E) goto L_0040f874;
    goto L_0040f863;
L_0040f859:; /* --- block --- */
    /* 0040f859  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040f85f  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f861  je 0x40f874 */
    if(CC_E) goto L_0040f874;
    goto L_0040f863;
L_0040f863:; /* --- block --- */
    /* 0040f863  cmp dword ptr [esi + 0x118], 0 */
    { uint32_t _a=MR32(c->esi+0x118u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f86a  je 0x40f874 */
    if(CC_E) goto L_0040f874;
    goto L_0040f86c;
L_0040f86c:; /* --- block --- */
    /* 0040f86c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f86e  call dword ptr [eax + 0x88] */
    { uint32_t _ct = MR32(c->eax+0x88u); PUSH32(0x40f874u); DISPATCH_CALL(c, _ct); }
    /* 0040f874  call 0x411409 */
    PUSH32(0x40f879u); sub_00411409(c);
    /* 0040f879  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f87b  je 0x40f88d */
    if(CC_E) goto L_0040f88d;
    goto L_0040f87d;
L_0040f874:; /* --- block --- */
    /* 0040f874  call 0x411409 */
    PUSH32(0x40f879u); sub_00411409(c);
    /* 0040f879  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f87b  je 0x40f88d */
    if(CC_E) goto L_0040f88d;
    goto L_0040f87d;
L_0040f87d:; /* --- block --- */
    /* 0040f87d  call 0x411409 */
    PUSH32(0x40f882u); sub_00411409(c);
    /* 0040f882  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0040f884  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0040f886  call dword ptr [edx + 0x74] */
    { uint32_t _ct = MR32(c->edx+0x74u); PUSH32(0x40f889u); DISPATCH_CALL(c, _ct); }
    /* 0040f889  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0040f88b  jne 0x40f8a3 */
    if(CC_NE) goto L_0040f8a3;
    goto L_0040f88d;
L_0040f88d:; /* --- block --- */
    /* 0040f88d  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0040f893  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f895  je 0x40f8b0 */
    if(CC_E) goto L_0040f8b0;
    goto L_0040f897;
L_0040f897:; /* --- block --- */
    /* 0040f897  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f899  call dword ptr [eax + 0x130] */
    { uint32_t _ct = MR32(c->eax+0x130u); PUSH32(0x40f89fu); DISPATCH_CALL(c, _ct); }
    /* 0040f89f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040f8a1  je 0x40f8b0 */
    if(CC_E) goto L_0040f8b0;
    goto L_0040f8a3;
L_0040f8a3:; /* --- block --- */
    /* 0040f8a3  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040f8a5  inc ebx */
    { uint32_t _a=c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ebx = (uint32_t)(_r); }
    /* 0040f8a6  push ebx */
    PUSH32(c->ebx);
    /* 0040f8a7  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040f8a9  call 0x407b3a */
    PUSH32(0x40f8aeu); sub_00407b3a(c);
    /* 0040f8ae  jmp 0x40f8b3 */
    goto L_0040f8b3;
L_0040f8b0:; /* --- block --- */
    /* 0040f8b0  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040f8b2  inc ebx */
    { uint32_t _a=c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ebx = (uint32_t)(_r); }
    /* 0040f8b3  push dword ptr [esi + 0x14] */
    PUSH32(MR32(c->esi+0x14u));
    /* 0040f8b6  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040f8bc  push dword ptr [esi + 0x18] */
    PUSH32(MR32(c->esi+0x18u));
    /* 0040f8bf  call 0x46dafe */
    PUSH32(0x40f8c4u); sub_0046dafe(c);
    /* 0040f8c4  mov eax, dword ptr [esi + 0xa8] */
    c->eax = (uint32_t)(MR32(c->esi+0xa8u));
    /* 0040f8ca  mov dword ptr [ebp + 0x28], eax */
    MR32(c->ebp+0x28u) = (c->eax);
    /* 0040f8cd  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f8cf  je 0x40f8da */
    if(CC_E) goto L_0040f8da;
    goto L_0040f8d1;
L_0040f8b3:; /* --- block --- */
    /* 0040f8b3  push dword ptr [esi + 0x14] */
    PUSH32(MR32(c->esi+0x14u));
    /* 0040f8b6  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040f8bc  push dword ptr [esi + 0x18] */
    PUSH32(MR32(c->esi+0x18u));
    /* 0040f8bf  call 0x46dafe */
    PUSH32(0x40f8c4u); sub_0046dafe(c);
    /* 0040f8c4  mov eax, dword ptr [esi + 0xa8] */
    c->eax = (uint32_t)(MR32(c->esi+0xa8u));
    /* 0040f8ca  mov dword ptr [ebp + 0x28], eax */
    MR32(c->ebp+0x28u) = (c->eax);
    /* 0040f8cd  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f8cf  je 0x40f8da */
    if(CC_E) goto L_0040f8da;
    goto L_0040f8d1;
L_0040f8d1:; /* --- block --- */
    /* 0040f8d1  fild dword ptr [ebp + 0x28] */
    FPUSH((double)(int32_t)MR32(c->ebp+0x28u));
    /* 0040f8d4  fld1  */
    FPUSH(1.0);
    /* 0040f8d6  fdivrp st(1) */
    { double _d=ST(1), _s=ST(0); ST(1)=x87_r2(_d,_s,_s / _d); }
    FPOP();
    /* 0040f8d8  jmp 0x40f8dc */
    goto L_0040f8dc;
L_0040f8da:; /* --- block --- */
    /* 0040f8da  fldz  */
    FPUSH(0.0);
    /* 0040f8dc  push ecx */
    PUSH32(c->ecx);
    /* 0040f8dd  push ecx */
    PUSH32(c->ecx);
    /* 0040f8de  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040f8e4  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0040f8e7  call 0x46dd0e */
    PUSH32(0x40f8ecu); sub_0046dd0e(c);
    /* 0040f8ec  fstp qword ptr [ebp + 0x24] */
    MRF64(c->ebp+0x24u) = ST(0);
    FPOP();
    /* 0040f8ef  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040f8f5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f8f7  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40f8fau); DISPATCH_CALL(c, _ct); }
    /* 0040f8fa  fstp qword ptr [ebp + 0x34] */
    MRF64(c->ebp+0x34u) = ST(0);
    FPOP();
    /* 0040f8fd  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040f900  mov ecx, dword ptr [0x11d99f4] */
    c->ecx = (uint32_t)(MR32(0x11d99f4u));
    /* 0040f906  fsub qword ptr [0x115cda8] */
    { double _d=ST(0), _s=(MRF64(0x115cda8u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040f90c  fstp qword ptr [ebp - 0x14] */
    MRF64(c->ebp+0xffffffecu) = ST(0);
    FPOP();
    /* 0040f90f  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040f912  fstp qword ptr [ebp - 0x1c] */
    MRF64(c->ebp+0xffffffe4u) = ST(0);
    FPOP();
    /* 0040f915  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f917  je 0x40f9dd */
    if(CC_E) goto L_0040f9dd;
    goto L_0040f91d;
L_0040f8dc:; /* --- block --- */
    /* 0040f8dc  push ecx */
    PUSH32(c->ecx);
    /* 0040f8dd  push ecx */
    PUSH32(c->ecx);
    /* 0040f8de  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040f8e4  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0040f8e7  call 0x46dd0e */
    PUSH32(0x40f8ecu); sub_0046dd0e(c);
    /* 0040f8ec  fstp qword ptr [ebp + 0x24] */
    MRF64(c->ebp+0x24u) = ST(0);
    FPOP();
    /* 0040f8ef  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040f8f5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f8f7  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40f8fau); DISPATCH_CALL(c, _ct); }
    /* 0040f8fa  fstp qword ptr [ebp + 0x34] */
    MRF64(c->ebp+0x34u) = ST(0);
    FPOP();
    /* 0040f8fd  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040f900  mov ecx, dword ptr [0x11d99f4] */
    c->ecx = (uint32_t)(MR32(0x11d99f4u));
    /* 0040f906  fsub qword ptr [0x115cda8] */
    { double _d=ST(0), _s=(MRF64(0x115cda8u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040f90c  fstp qword ptr [ebp - 0x14] */
    MRF64(c->ebp+0xffffffecu) = ST(0);
    FPOP();
    /* 0040f90f  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040f912  fstp qword ptr [ebp - 0x1c] */
    MRF64(c->ebp+0xffffffe4u) = ST(0);
    FPOP();
    /* 0040f915  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f917  je 0x40f9dd */
    if(CC_E) goto L_0040f9dd;
    goto L_0040f91d;
L_0040f91d:; /* --- block --- */
    /* 0040f91d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f91f  call dword ptr [eax + 0x4c] */
    { uint32_t _ct = MR32(c->eax+0x4cu); PUSH32(0x40f922u); DISPATCH_CALL(c, _ct); }
    /* 0040f922  mov dword ptr [ebp + 0x40], eax */
    MR32(c->ebp+0x40u) = (c->eax);
    /* 0040f925  fild dword ptr [ebp + 0x40] */
    FPUSH((double)(int32_t)MR32(c->ebp+0x40u));
    /* 0040f928  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x30u); }
    /* 0040f92a  jge 0x40f932 */
    if(CC_GE) goto L_0040f932;
    goto L_0040f92c;
L_0040f92c:; /* --- block --- */
    /* 0040f92c  fadd qword ptr [0xd2b188] */
    { double _d=ST(0), _s=(MRF64(0xd2b188u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0040f932  mov eax, dword ptr [0x115ca98] */
    c->eax = (uint32_t)(MR32(0x115ca98u));
    /* 0040f937  fmul qword ptr [ebp + 0x24] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0x24u)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0040f93a  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040f93c  mov dword ptr [ebp + 0x40], eax */
    MR32(c->ebp+0x40u) = (c->eax);
    /* 0040f93f  fild dword ptr [ebp + 0x40] */
    FPUSH((double)(int32_t)MR32(c->ebp+0x40u));
    /* 0040f942  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x30u); }
    /* 0040f944  jge 0x40f94c */
    if(CC_GE) goto L_0040f94c;
    goto L_0040f946;
L_0040f932:; /* --- block --- */
    /* 0040f932  mov eax, dword ptr [0x115ca98] */
    c->eax = (uint32_t)(MR32(0x115ca98u));
    /* 0040f937  fmul qword ptr [ebp + 0x24] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0x24u)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0040f93a  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040f93c  mov dword ptr [ebp + 0x40], eax */
    MR32(c->ebp+0x40u) = (c->eax);
    /* 0040f93f  fild dword ptr [ebp + 0x40] */
    FPUSH((double)(int32_t)MR32(c->ebp+0x40u));
    /* 0040f942  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x30u); }
    /* 0040f944  jge 0x40f94c */
    if(CC_GE) goto L_0040f94c;
    goto L_0040f946;
L_0040f946:; /* --- block --- */
    /* 0040f946  fadd qword ptr [0xd2b188] */
    { double _d=ST(0), _s=(MRF64(0xd2b188u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0040f94c  fcompp  */
    fcompare(c, ST(0), ST(1));
    FPOP();
    FPOP();
    /* 0040f94e  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0040f950  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x02u); }
    /* 0040f953  jp 0x40f9dd */
    if(CC_P) goto L_0040f9dd;
    goto L_0040f959;
L_0040f94c:; /* --- block --- */
    /* 0040f94c  fcompp  */
    fcompare(c, ST(0), ST(1));
    FPOP();
    FPOP();
    /* 0040f94e  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0040f950  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x02u); }
    /* 0040f953  jp 0x40f9dd */
    if(CC_P) goto L_0040f9dd;
    goto L_0040f959;
L_0040f959:; /* --- block --- */
    /* 0040f959  cmp byte ptr [esi + 0x87], 0 */
    { uint32_t _a=MR8(c->esi+0x87u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 0040f960  je 0x40f97d */
    if(CC_E) goto L_0040f97d;
    goto L_0040f962;
L_0040f962:; /* --- block --- */
    /* 0040f962  mov ecx, dword ptr [esi + 0x104] */
    c->ecx = (uint32_t)(MR32(c->esi+0x104u));
    /* 0040f968  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f96a  je 0x40fa08 */
    if(CC_E) goto L_0040fa08;
    goto L_0040f970;
L_0040f970:; /* --- block --- */
    /* 0040f970  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f972  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x40f975u); DISPATCH_CALL(c, _ct); }
    /* 0040f975  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f977  je 0x40fa08 */
    if(CC_E) goto L_0040fa08;
    goto L_0040f97d;
L_0040f97d:; /* --- block --- */
    /* 0040f97d  lea edi, [esi + 0x104] */
    c->edi = (uint32_t)((c->esi+0x104u));
    /* 0040f983  mov ecx, dword ptr [edi] */
    c->ecx = (uint32_t)(MR32(c->edi));
    /* 0040f985  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f987  je 0x40f991 */
    if(CC_E) goto L_0040f991;
    goto L_0040f989;
L_0040f989:; /* --- block --- */
    /* 0040f989  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f98b  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x40f98eu); DISPATCH_CALL(c, _ct); }
    /* 0040f98e  and dword ptr [edi], 0 */
    { uint32_t _r=(MR32(c->edi)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->edi) = (_r); }
    /* 0040f991  lea edi, [esi + 0x108] */
    c->edi = (uint32_t)((c->esi+0x108u));
    /* 0040f997  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0040f999  call 0x414b22 */
    PUSH32(0x40f99eu); sub_00414b22(c);
    /* 0040f99e  lea eax, [ebp + 0x3c] */
    c->eax = (uint32_t)((c->ebp+0x3cu));
    /* 0040f9a1  push eax */
    PUSH32(c->eax);
    /* 0040f9a2  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9a5  mov dword ptr [ebp + 0x3c], 0xd2852c */
    MR32(c->ebp+0x3cu) = (0xd2852cu);
    /* 0040f9ac  mov dword ptr [ebp + 0x40], ebx */
    MR32(c->ebp+0x40u) = (c->ebx);
    /* 0040f9af  call 0x4121f8 */
    PUSH32(0x40f9b4u); sub_004121f8(c);
    /* 0040f9b4  mov eax, dword ptr [edi + 4] */
    c->eax = (uint32_t)(MR32(c->edi+0x4u));
    /* 0040f9b7  and dword ptr [ebp - 4], 0 */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040f9bb  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9be  push ecx */
    PUSH32(c->ecx);
    /* 0040f9bf  push eax */
    PUSH32(c->eax);
    /* 0040f9c0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0040f9c2  call 0x414097 */
    PUSH32(0x40f9c7u); sub_00414097(c);
    /* 0040f9c7  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040f9cb  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9ce  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f9d4u); DISPATCH_CALL(c, _ct); }
    /* 0040f9d4  mov byte ptr [esi + 0x87], 1 */
    MR8(c->esi+0x87u) = (0x1u);
    /* 0040f9db  jmp 0x40fa08 */
    goto L_0040fa08;
L_0040f991:; /* --- block --- */
    /* 0040f991  lea edi, [esi + 0x108] */
    c->edi = (uint32_t)((c->esi+0x108u));
    /* 0040f997  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0040f999  call 0x414b22 */
    PUSH32(0x40f99eu); sub_00414b22(c);
    /* 0040f99e  lea eax, [ebp + 0x3c] */
    c->eax = (uint32_t)((c->ebp+0x3cu));
    /* 0040f9a1  push eax */
    PUSH32(c->eax);
    /* 0040f9a2  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9a5  mov dword ptr [ebp + 0x3c], 0xd2852c */
    MR32(c->ebp+0x3cu) = (0xd2852cu);
    /* 0040f9ac  mov dword ptr [ebp + 0x40], ebx */
    MR32(c->ebp+0x40u) = (c->ebx);
    /* 0040f9af  call 0x4121f8 */
    PUSH32(0x40f9b4u); sub_004121f8(c);
    /* 0040f9b4  mov eax, dword ptr [edi + 4] */
    c->eax = (uint32_t)(MR32(c->edi+0x4u));
    /* 0040f9b7  and dword ptr [ebp - 4], 0 */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040f9bb  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9be  push ecx */
    PUSH32(c->ecx);
    /* 0040f9bf  push eax */
    PUSH32(c->eax);
    /* 0040f9c0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0040f9c2  call 0x414097 */
    PUSH32(0x40f9c7u); sub_00414097(c);
    /* 0040f9c7  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040f9cb  lea ecx, [ebp - 0x3c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc4u));
    /* 0040f9ce  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f9d4u); DISPATCH_CALL(c, _ct); }
    /* 0040f9d4  mov byte ptr [esi + 0x87], 1 */
    MR8(c->esi+0x87u) = (0x1u);
    /* 0040f9db  jmp 0x40fa08 */
    goto L_0040fa08;
L_0040f9dd:; /* --- block --- */
    /* 0040f9dd  cmp byte ptr [esi + 0x87], 0 */
    { uint32_t _a=MR8(c->esi+0x87u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0040f9e4  je 0x40fa08 */
    if(CC_E) goto L_0040fa08;
    goto L_0040f9e6;
L_0040f9e6:; /* --- block --- */
    /* 0040f9e6  lea edi, [esi + 0x104] */
    c->edi = (uint32_t)((c->esi+0x104u));
    /* 0040f9ec  mov ecx, dword ptr [edi] */
    c->ecx = (uint32_t)(MR32(c->edi));
    /* 0040f9ee  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040f9f0  je 0x40fa01 */
    if(CC_E) goto L_0040fa01;
    goto L_0040f9f2;
L_0040f9f2:; /* --- block --- */
    /* 0040f9f2  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f9f4  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x40f9f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f9f7  and dword ptr [edi], 0 */
    { uint32_t _r=(MR32(c->edi)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->edi) = (_r); }
    /* 0040f9fa  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040f9fc  call 0x40abeb */
    PUSH32(0x40fa01u); sub_0040abeb(c);
    /* 0040fa01  mov byte ptr [esi + 0x87], 0 */
    MR8(c->esi+0x87u) = (0x0u);
    /* 0040fa08  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fa0e  call 0x46dcea */
    PUSH32(0x40fa13u); sub_0046dcea(c);
    /* 0040fa13  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa15  je 0x40fae8 */
    if(CC_E) goto L_0040fae8;
    goto L_0040fa1b;
L_0040fa01:; /* --- block --- */
    /* 0040fa01  mov byte ptr [esi + 0x87], 0 */
    MR8(c->esi+0x87u) = (0x0u);
    /* 0040fa08  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fa0e  call 0x46dcea */
    PUSH32(0x40fa13u); sub_0046dcea(c);
    /* 0040fa13  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa15  je 0x40fae8 */
    if(CC_E) goto L_0040fae8;
    goto L_0040fa1b;
L_0040fa08:; /* --- block --- */
    /* 0040fa08  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fa0e  call 0x46dcea */
    PUSH32(0x40fa13u); sub_0046dcea(c);
    /* 0040fa13  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa15  je 0x40fae8 */
    if(CC_E) goto L_0040fae8;
    goto L_0040fa1b;
L_0040fa1b:; /* --- block --- */
    /* 0040fa1b  call 0x46659c */
    PUSH32(0x40fa20u); sub_0046659c(c);
    /* 0040fa20  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa22  je 0x40fa38 */
    if(CC_E) goto L_0040fa38;
    goto L_0040fa24;
L_0040fa24:; /* --- block --- */
    /* 0040fa24  fld1  */
    FPUSH(1.0);
    /* 0040fa26  mov eax, dword ptr [0x115ca94] */
    c->eax = (uint32_t)(MR32(0x115ca94u));
    /* 0040fa2b  fcomp dword ptr [eax] */
    fcompare(c, ST(0), (double)MRF32(c->eax));
    FPOP();
    /* 0040fa2d  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0040fa2f  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa32  jp 0x40fae8 */
    if(CC_P) goto L_0040fae8;
    goto L_0040fa38;
L_0040fa38:; /* --- block --- */
    /* 0040fa38  fld qword ptr [ebp + 0x24] */
    FPUSH(MRF64(c->ebp+0x24u));
    /* 0040fa3b  push 0xd28554 */
    PUSH32(0xd28554u);
    /* 0040fa40  fsub qword ptr [ebp - 0x14] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0xffffffecu)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040fa43  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040fa46  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 0040fa4a  fstp qword ptr [ebp + 0x3c] */
    MRF64(c->ebp+0x3cu) = ST(0);
    FPOP();
    /* 0040fa4d  fld qword ptr [ebp + 0x3c] */
    FPUSH(MRF64(c->ebp+0x3cu));
    /* 0040fa50  fadd qword ptr [ebp + 0x34] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0x34u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0040fa53  fstp qword ptr [ebp + 0x24] */
    MRF64(c->ebp+0x24u) = ST(0);
    FPOP();
    /* 0040fa56  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40fa5cu); DISPATCH_CALL(c, _ct); }
    /* 0040fa5c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040fa62  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fa64  lea edx, [ebp + 0x4b] */
    c->edx = (uint32_t)((c->ebp+0x4bu));
    /* 0040fa67  push edx */
    PUSH32(c->edx);
    /* 0040fa68  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 0040fa6b  push edx */
    PUSH32(c->edx);
    /* 0040fa6c  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 0040fa6f  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x40fa72u); DISPATCH_CALL(c, _ct); }
    /* 0040fa72  mov bl, byte ptr [eax] */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 0040fa74  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040fa78  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040fa7b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40fa81u); DISPATCH_CALL(c, _ct); }
    /* 0040fa81  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fa83  je 0x40fa95 */
    if(CC_E) goto L_0040fa95;
    goto L_0040fa85;
L_0040fa85:; /* --- block --- */
    /* 0040fa85  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fa8b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fa8d  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40fa90u); DISPATCH_CALL(c, _ct); }
    /* 0040fa90  fstp qword ptr [ebp + 0x34] */
    MRF64(c->ebp+0x34u) = ST(0);
    FPOP();
    /* 0040fa93  jmp 0x40fae8 */
    goto L_0040fae8;
L_0040fa95:; /* --- block --- */
    /* PROBE t_e45b2718: gate do tick do frame ([esi+0x8c] == 1 => tick) */
    { extern void jp_gate8c(CPU*, uint32_t, unsigned);
      jp_gate8c(c, c->esi, mem_is_committed(c->esi+0x8cu) ? (unsigned)MR8(c->esi+0x8cu) : 0u); }
    /* 0040fa95  cmp dword ptr [esi + 0x8c], 1 */
    { uint32_t _a=MR32(c->esi+0x8cu),_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040fa9c  jne 0x40fadb */
    if(CC_NE) goto L_0040fadb;
    goto L_0040fa9e;
L_0040fa9e:; /* --- block --- */
    /* 0040fa9e  fldz  */
    FPUSH(0.0);
    /* 0040faa0  sub esp, 0x10 */
    { uint32_t _a=c->esp,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040faa3  fstp qword ptr [esp + 8] */
    MRF64(c->esp+0x8u) = ST(0);
    FPOP();
    /* 0040faa7  fld qword ptr [ebp + 0x3c] */
    FPUSH(MRF64(c->ebp+0x3cu));
    /* 0040faaa  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0040faad  call 0x412215 */
    PUSH32(0x40fab2u); sub_00412215(c);
    /* 0040fab2  fmul qword ptr [0xd2b180] */
    { double _d=ST(0), _s=(MRF64(0xd2b180u)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0040fab8  mov edi, dword ptr [0x11df2c0] */
    c->edi = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fabe  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 0040fac0  call 0x8ae610 */
    PUSH32(0x40fac5u); sub_008ae610(c);
    /* 0040fac5  push eax */
    PUSH32(c->eax);
    /* 0040fac6  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0040fac8  call dword ptr [ebx + 0x1c] */
    { uint32_t _ct = MR32(c->ebx+0x1cu); PUSH32(0x40facbu); DISPATCH_CALL(c, _ct); }
    /* 0040facb  jmp 0x40fae8 */
    goto L_0040fae8;
L_0040facd:; /* --- block --- */
    /* PROBE t_e45b2718: busy-wait de frame rate + heartbeat de 2 s */
    { extern void jp_spin(CPU*); extern void jp_hb(CPU*, uint32_t);
      jp_spin(c); jp_hb(c, c->esi); }
    /* 0040facd  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fad3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fad5  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40fad8u); DISPATCH_CALL(c, _ct); }
    /* 0040fad8  fstp qword ptr [ebp + 0x34] */
    MRF64(c->ebp+0x34u) = ST(0);
    FPOP();
    /* 0040fadb  fld qword ptr [ebp + 0x24] */
    FPUSH(MRF64(c->ebp+0x24u));
    /* 0040fade  fcomp qword ptr [ebp + 0x34] */
    fcompare(c, ST(0), MRF64(c->ebp+0x34u));
    FPOP();
    /* 0040fae1  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0040fae3  test ah, 0x41 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x41u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fae6  je 0x40facd */
    if(CC_E) goto L_0040facd;
    goto L_0040fae8;
L_0040fadb:; /* --- block --- */
    /* 0040fadb  fld qword ptr [ebp + 0x24] */
    FPUSH(MRF64(c->ebp+0x24u));
    /* 0040fade  fcomp qword ptr [ebp + 0x34] */
    fcompare(c, ST(0), MRF64(c->ebp+0x34u));
    FPOP();
    /* 0040fae1  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0040fae3  test ah, 0x41 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x41u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fae6  je 0x40facd */
    if(CC_E) goto L_0040facd;
    goto L_0040fae8;
L_0040fae8:; /* --- block --- */
    /* 0040fae8  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040faeb  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040faee  fsub qword ptr [0x115cda8] */
    { double _d=ST(0), _s=(MRF64(0x115cda8u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040faf4  fstp qword ptr [ebp - 0x14] */
    MRF64(c->ebp+0xffffffecu) = ST(0);
    FPOP();
    /* 0040faf7  fld qword ptr [ebp - 0x14] */
    FPUSH(MRF64(c->ebp+0xffffffecu));
    /* 0040fafa  fstp dword ptr [ebp + 0x28] */
    MRF32(c->ebp+0x28u) = (float)ST(0);
    FPOP();
    /* 0040fafd  fld dword ptr [0xd2b17c] */
    FPUSH((double)MRF32(0xd2b17cu));
    /* 0040fb03  fstp dword ptr [esp + 8] */
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    /* 0040fb07  fld dword ptr [0xd2b178] */
    FPUSH((double)MRF32(0xd2b178u));
    /* 0040fb0d  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 0040fb11  fld dword ptr [ebp + 0x28] */
    FPUSH((double)MRF32(c->ebp+0x28u));
    /* 0040fb14  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fb17  call 0x406680 */
    PUSH32(0x40fb1cu); sub_00406680(c);
    /* 0040fb1c  fstp dword ptr [esi + 0x38] */
    MRF32(c->esi+0x38u) = (float)ST(0);
    FPOP();
    /* 0040fb1f  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fb25  fld qword ptr [ebp + 0x34] */
    FPUSH(MRF64(c->ebp+0x34u));
    /* 0040fb28  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fb2a  fstp qword ptr [0x115cda8] */
    MRF64(0x115cda8u) = ST(0);
    FPOP();
    /* 0040fb30  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fb33u); DISPATCH_CALL(c, _ct); }
    /* 0040fb33  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fb39  fstp dword ptr [ebp + 0x38] */
    MRF32(c->ebp+0x38u) = (float)ST(0);
    FPOP();
    /* 0040fb3c  call 0x46dd3d */
    PUSH32(0x40fb41u); sub_0046dd3d(c);
    /* 0040fb41  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fb43  jne 0x40fb50 */
    if(CC_NE) goto L_0040fb50;
    goto L_0040fb45;
L_0040fb45:; /* --- block --- */
    /* 0040fb45  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fb4b  call 0x859042 */
    PUSH32(0x40fb50u); sub_00859042(c);
    /* 0040fb50  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fb56  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fb58  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fb5bu); DISPATCH_CALL(c, _ct); }
    /* 0040fb5b  fstp dword ptr [ebp + 0x44] */
    MRF32(c->ebp+0x44u) = (float)ST(0);
    FPOP();
    /* 0040fb5e  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb61  mov eax, dword ptr [esi + 0x3c] */
    c->eax = (uint32_t)(MR32(c->esi+0x3cu));
    /* 0040fb64  fsub dword ptr [ebp + 0x38] */
    { double _d=ST(0), _s=((double)MRF32(c->ebp+0x38u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040fb67  lea edi, [esi + 0x24] */
    c->edi = (uint32_t)((c->esi+0x24u));
    /* 0040fb6a  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 0040fb6d  fstp dword ptr [ebp + 0x44] */
    MRF32(c->ebp+0x44u) = (float)ST(0);
    FPOP();
    /* 0040fb70  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb73  fstp dword ptr [edi] */
    MRF32(c->edi) = (float)ST(0);
    FPOP();
    /* 0040fb75  mov ecx, dword ptr [esi + 0x30] */
    c->ecx = (uint32_t)(MR32(c->esi+0x30u));
    /* 0040fb78  sub ecx, dword ptr [esi + 0x2c] */
    { uint32_t _a=c->ecx,_b=MR32(c->esi+0x2cu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0040fb7b  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb7e  sar ecx, 2 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x2u)&31u; if(_s){ uint32_t _cf=((uint32_t)((int32_t)_v >> (_s - 1u)) & 1u); uint32_t _r=(uint32_t)((int32_t)_v >> _s); uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=0u; c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0040fb81  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0040fb82  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 0040fb83  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0040fb85  mov eax, dword ptr [esi + 0x2c] */
    c->eax = (uint32_t)(MR32(c->esi+0x2cu));
    /* 0040fb88  mov dword ptr [esi + 0x3c], edx */
    MR32(c->esi+0x3cu) = (c->edx);
    /* 0040fb8b  fstp dword ptr [eax + edx*4] */
    MRF32(c->eax+c->edx*4) = (float)ST(0);
    FPOP();
    /* 0040fb8e  fld dword ptr [0xd2b17c] */
    FPUSH((double)MRF32(0xd2b17cu));
    /* 0040fb94  fstp dword ptr [esp + 8] */
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    /* 0040fb98  fld dword ptr [0xd2b178] */
    FPUSH((double)MRF32(0xd2b178u));
    /* 0040fb9e  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 0040fba2  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040fba4  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fba7  call 0x406680 */
    PUSH32(0x40fbacu); sub_00406680(c);
    /* 0040fbac  fstp dword ptr [edi] */
    MRF32(c->edi) = (float)ST(0);
    FPOP();
    /* 0040fbae  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fbb4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fbb6  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x40fbb9u); DISPATCH_CALL(c, _ct); }
    /* 0040fbb9  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fbbf  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040fbc1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fbc3  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040fbc5  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040fbc7  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040fbc9  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fbccu); DISPATCH_CALL(c, _ct); }
    /* 0040fbcc  push ecx */
    PUSH32(c->ecx);
    /* 0040fbcd  push ecx */
    PUSH32(c->ecx);
    /* 0040fbce  mov ecx, dword ptr [esi + 0xac] */
    c->ecx = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fbd4  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0040fbd7  call 0x812620 */
    PUSH32(0x40fbdcu); sub_00812620(c);
    /* 0040fbdc  mov dword ptr [ebp + 0x20], eax */
    MR32(c->ebp+0x20u) = (c->eax);
    /* 0040fbdf  mov dword ptr [ebp + 0x2c], eax */
    MR32(c->ebp+0x2cu) = (c->eax);
    /* 0040fbe2  mov eax, dword ptr [esi + 0xac] */
    c->eax = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fbe8  fld dword ptr [eax] */
    FPUSH((double)MRF32(c->eax));
    /* 0040fbea  fstp dword ptr [ebp + 0x1c] */
    MRF32(c->ebp+0x1cu) = (float)ST(0);
    FPOP();
    /* 0040fbed  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0040fbf0  fstp dword ptr [esi + 0xb0] */
    MRF32(c->esi+0xb0u) = (float)ST(0);
    FPOP();
    /* 0040fbf6  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fbfd  je 0x40fc18 */
    if(CC_E) goto L_0040fc18;
    goto L_0040fbff;
L_0040fb50:; /* --- block --- */
    /* 0040fb50  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fb56  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fb58  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fb5bu); DISPATCH_CALL(c, _ct); }
    /* 0040fb5b  fstp dword ptr [ebp + 0x44] */
    MRF32(c->ebp+0x44u) = (float)ST(0);
    FPOP();
    /* 0040fb5e  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb61  mov eax, dword ptr [esi + 0x3c] */
    c->eax = (uint32_t)(MR32(c->esi+0x3cu));
    /* 0040fb64  fsub dword ptr [ebp + 0x38] */
    { double _d=ST(0), _s=((double)MRF32(c->ebp+0x38u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0040fb67  lea edi, [esi + 0x24] */
    c->edi = (uint32_t)((c->esi+0x24u));
    /* 0040fb6a  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 0040fb6d  fstp dword ptr [ebp + 0x44] */
    MRF32(c->ebp+0x44u) = (float)ST(0);
    FPOP();
    /* 0040fb70  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb73  fstp dword ptr [edi] */
    MRF32(c->edi) = (float)ST(0);
    FPOP();
    /* 0040fb75  mov ecx, dword ptr [esi + 0x30] */
    c->ecx = (uint32_t)(MR32(c->esi+0x30u));
    /* 0040fb78  sub ecx, dword ptr [esi + 0x2c] */
    { uint32_t _a=c->ecx,_b=MR32(c->esi+0x2cu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0040fb7b  fld dword ptr [ebp + 0x44] */
    FPUSH((double)MRF32(c->ebp+0x44u));
    /* 0040fb7e  sar ecx, 2 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x2u)&31u; if(_s){ uint32_t _cf=((uint32_t)((int32_t)_v >> (_s - 1u)) & 1u); uint32_t _r=(uint32_t)((int32_t)_v >> _s); uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=0u; c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0040fb81  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0040fb82  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 0040fb83  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0040fb85  mov eax, dword ptr [esi + 0x2c] */
    c->eax = (uint32_t)(MR32(c->esi+0x2cu));
    /* 0040fb88  mov dword ptr [esi + 0x3c], edx */
    MR32(c->esi+0x3cu) = (c->edx);
    /* 0040fb8b  fstp dword ptr [eax + edx*4] */
    MRF32(c->eax+c->edx*4) = (float)ST(0);
    FPOP();
    /* 0040fb8e  fld dword ptr [0xd2b17c] */
    FPUSH((double)MRF32(0xd2b17cu));
    /* 0040fb94  fstp dword ptr [esp + 8] */
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    /* 0040fb98  fld dword ptr [0xd2b178] */
    FPUSH((double)MRF32(0xd2b178u));
    /* 0040fb9e  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 0040fba2  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040fba4  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fba7  call 0x406680 */
    PUSH32(0x40fbacu); sub_00406680(c);
    /* 0040fbac  fstp dword ptr [edi] */
    MRF32(c->edi) = (float)ST(0);
    FPOP();
    /* 0040fbae  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fbb4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fbb6  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x40fbb9u); DISPATCH_CALL(c, _ct); }
    /* 0040fbb9  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fbbf  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040fbc1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fbc3  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040fbc5  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040fbc7  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040fbc9  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fbccu); DISPATCH_CALL(c, _ct); }
    /* 0040fbcc  push ecx */
    PUSH32(c->ecx);
    /* 0040fbcd  push ecx */
    PUSH32(c->ecx);
    /* 0040fbce  mov ecx, dword ptr [esi + 0xac] */
    c->ecx = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fbd4  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0040fbd7  call 0x812620 */
    PUSH32(0x40fbdcu); sub_00812620(c);
    /* 0040fbdc  mov dword ptr [ebp + 0x20], eax */
    MR32(c->ebp+0x20u) = (c->eax);
    /* 0040fbdf  mov dword ptr [ebp + 0x2c], eax */
    MR32(c->ebp+0x2cu) = (c->eax);
    /* 0040fbe2  mov eax, dword ptr [esi + 0xac] */
    c->eax = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fbe8  fld dword ptr [eax] */
    FPUSH((double)MRF32(c->eax));
    /* 0040fbea  fstp dword ptr [ebp + 0x1c] */
    MRF32(c->ebp+0x1cu) = (float)ST(0);
    FPOP();
    /* 0040fbed  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0040fbf0  fstp dword ptr [esi + 0xb0] */
    MRF32(c->esi+0xb0u) = (float)ST(0);
    FPOP();
    /* 0040fbf6  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fbfd  je 0x40fc18 */
    if(CC_E) goto L_0040fc18;
    goto L_0040fbff;
L_0040fbff:; /* --- block --- */
    /* 0040fbff  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fc05  push eax */
    PUSH32(c->eax);
    /* 0040fc06  lea eax, [ebp + 0x1c] */
    c->eax = (uint32_t)((c->ebp+0x1cu));
    /* 0040fc09  push eax */
    PUSH32(c->eax);
    /* 0040fc0a  lea eax, [ebp + 0x2c] */
    c->eax = (uint32_t)((c->ebp+0x2cu));
    /* 0040fc0d  push eax */
    PUSH32(c->eax);
    /* 0040fc0e  lea eax, [ebp + 0x20] */
    c->eax = (uint32_t)((c->ebp+0x20u));
    /* 0040fc11  push eax */
    PUSH32(c->eax);
    /* 0040fc12  push edi */
    PUSH32(c->edi);
    /* 0040fc13  call 0x46dbe5 */
    PUSH32(0x40fc18u); sub_0046dbe5(c);
    /* 0040fc18  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fc1f  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc21;
L_0040fc18:; /* --- block --- */
    /* 0040fc18  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fc1f  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc21;
L_0040fc21:; /* --- block --- */
    /* 0040fc21  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fc28  je 0x40fc44 */
    if(CC_E) goto L_0040fc44;
    goto L_0040fc2a;
L_0040fc2a:; /* --- block --- */
    /* 0040fc2a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fc2c  call 0x4068b2 */
    PUSH32(0x40fc31u); sub_004068b2(c);
    /* 0040fc31  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fc33  jne 0x40fc44 */
    if(CC_NE) goto L_0040fc44;
    goto L_0040fc35;
L_0040fc35:; /* --- block --- */
    /* 0040fc35  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0040fc38  push ecx */
    PUSH32(c->ecx);
    /* 0040fc39  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fc3c  push dword ptr [ebp + 0x2c] */
    PUSH32(MR32(c->ebp+0x2cu));
    /* 0040fc3f  call 0x406a9e */
    PUSH32(0x40fc44u); sub_00406a9e(c);
    /* 0040fc44  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040fc4b  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc4d;
L_0040fc44:; /* --- block --- */
    /* 0040fc44  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040fc4b  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc4d;
L_0040fc4d:; /* --- block --- */
    /* 0040fc4d  mov edx, dword ptr [0x116e390] */
    c->edx = (uint32_t)(MR32(0x116e390u));
    /* 0040fc53  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040fc55  je 0x40fc78 */
    if(CC_E) goto L_0040fc78;
    goto L_0040fc57;
L_0040fc57:; /* --- block --- */
    /* 0040fc57  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fc59  call 0x4068b2 */
    PUSH32(0x40fc5eu); sub_004068b2(c);
    /* 0040fc5e  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fc60  jne 0x40fc78 */
    if(CC_NE) goto L_0040fc78;
    goto L_0040fc62;
L_0040fc62:; /* --- block --- */
    /* 0040fc62  mov eax, dword ptr [edx] */
    c->eax = (uint32_t)(MR32(c->edx));
    /* 0040fc64  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 0040fc66  call dword ptr [eax + 0xec] */
    { uint32_t _ct = MR32(c->eax+0xecu); PUSH32(0x40fc6cu); DISPATCH_CALL(c, _ct); }
    /* 0040fc6c  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fc72  push eax */
    PUSH32(c->eax);
    /* 0040fc73  call 0x46dc64 */
    PUSH32(0x40fc78u); sub_0046dc64(c);
    /* 0040fc78  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fc7f  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc81;
L_0040fc78:; /* --- block --- */
    /* 0040fc78  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fc7f  jne 0x40fc88 */
    if(CC_NE) goto L_0040fc88;
    goto L_0040fc81;
L_0040fc81:; /* --- block --- */
    /* 0040fc81  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fc83  call 0x40abeb */
    PUSH32(0x40fc88u); sub_0040abeb(c);
    /* 0040fc88  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fc8f  je 0x40fca9 */
    if(CC_E) goto L_0040fca9;
    goto L_0040fc91;
L_0040fc88:; /* --- block --- */
    /* 0040fc88  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fc8f  je 0x40fca9 */
    if(CC_E) goto L_0040fca9;
    goto L_0040fc91;
L_0040fc91:; /* --- block --- */
    /* 0040fc91  mov edx, dword ptr [esi + 0x124] */
    c->edx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0040fc97  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fc99  call 0x4068b2 */
    PUSH32(0x40fc9eu); sub_004068b2(c);
    /* 0040fc9e  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0040fca1  push eax */
    PUSH32(c->eax);
    /* 0040fca2  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 0040fca4  call 0x412b1a */
    PUSH32(0x40fca9u); sub_00412b1a(c);
    /* 0040fca9  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fcab  call 0x4068b2 */
    PUSH32(0x40fcb0u); sub_004068b2(c);
    /* 0040fcb0  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0040fcb2  jne 0x40fcde */
    if(CC_NE) goto L_0040fcde;
    goto L_0040fcb4;
L_0040fca9:; /* --- block --- */
    /* 0040fca9  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fcab  call 0x4068b2 */
    PUSH32(0x40fcb0u); sub_004068b2(c);
    /* 0040fcb0  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0040fcb2  jne 0x40fcde */
    if(CC_NE) goto L_0040fcde;
    goto L_0040fcb4;
L_0040fcb4:; /* --- block --- */
    /* 0040fcb4  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 0040fcba  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040fcbc  je 0x40fcca */
    if(CC_E) goto L_0040fcca;
    goto L_0040fcbe;
L_0040fcbe:; /* --- block --- */
    /* 0040fcbe  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fcc0  call dword ptr [eax + 0x188] */
    { uint32_t _ct = MR32(c->eax+0x188u); PUSH32(0x40fcc6u); DISPATCH_CALL(c, _ct); }
    /* 0040fcc6  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fcc8  jne 0x40fcde */
    if(CC_NE) goto L_0040fcde;
    goto L_0040fcca;
L_0040fcca:; /* --- block --- */
    /* 0040fcca  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fcd0  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fcd2  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x40fcd5u); DISPATCH_CALL(c, _ct); }
    /* 0040fcd5  cmp eax, 0x64 */
    { uint32_t _a=c->eax,_b=0x64u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040fcd8  jne 0x40fcde */
    if(CC_NE) goto L_0040fcde;
    goto L_0040fcda;
L_0040fcda:; /* --- block --- */
    /* 0040fcda  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040fcdc  jmp 0x40fce1 */
    goto L_0040fce1;
L_0040fcde:; /* --- block --- */
    /* 0040fcde  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x01u); c->eax = (uint32_t)(_r); }
    /* 0040fce0  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0040fce1  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 0040fce7  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 0040fce9  push eax */
    PUSH32(c->eax);
    /* 0040fcea  push 2 */
    PUSH32(0x2u);
    /* 0040fcec  call dword ptr [edx + 0xc4] */
    { uint32_t _ct = MR32(c->edx+0xc4u); PUSH32(0x40fcf2u); DISPATCH_CALL(c, _ct); }
    /* 0040fcf2  call 0x46659c */
    PUSH32(0x40fcf7u); sub_0046659c(c);
    /* 0040fcf7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fcf9  jne 0x40fd0a */
    if(CC_NE) goto L_0040fd0a;
    goto L_0040fcfb;
L_0040fce1:; /* --- block --- */
    /* 0040fce1  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 0040fce7  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 0040fce9  push eax */
    PUSH32(c->eax);
    /* 0040fcea  push 2 */
    PUSH32(0x2u);
    /* 0040fcec  call dword ptr [edx + 0xc4] */
    { uint32_t _ct = MR32(c->edx+0xc4u); PUSH32(0x40fcf2u); DISPATCH_CALL(c, _ct); }
    /* 0040fcf2  call 0x46659c */
    PUSH32(0x40fcf7u); sub_0046659c(c);
    /* 0040fcf7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fcf9  jne 0x40fd0a */
    if(CC_NE) goto L_0040fd0a;
    goto L_0040fcfb;
L_0040fcfb:; /* --- block --- */
    /* 0040fcfb  cmp dword ptr [ebp + 0x20], 0 */
    { uint32_t _a=MR32(c->ebp+0x20u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fcff  jle 0x40fd0a */
    if(CC_LE) goto L_0040fd0a;
    goto L_0040fd01;
L_0040fd01:; /* --- block --- */
    /* 0040fd01  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fd08  je 0x40fd1c */
    if(CC_E) goto L_0040fd1c;
    goto L_0040fd0a;
L_0040fd0a:; /* --- block --- */
    /* 0040fd0a  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 0040fd10  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fd12  call dword ptr [eax + 0xdc] */
    { uint32_t _ct = MR32(c->eax+0xdcu); PUSH32(0x40fd18u); DISPATCH_CALL(c, _ct); }
    /* 0040fd18  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fd1a  je 0x40fd2a */
    if(CC_E) goto L_0040fd2a;
    goto L_0040fd1c;
L_0040fd1c:; /* --- block --- */
    /* 0040fd1c  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 0040fd22  push dword ptr [ebp + 0x20] */
    PUSH32(MR32(c->ebp+0x20u));
    /* 0040fd25  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fd27  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40fd2au); DISPATCH_CALL(c, _ct); }
    /* 0040fd2a  call 0x46659c */
    PUSH32(0x40fd2fu); sub_0046659c(c);
    /* 0040fd2f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fd31  jne 0x40fdbd */
    if(CC_NE) goto L_0040fdbd;
    goto L_0040fd37;
L_0040fd2a:; /* --- block --- */
    /* 0040fd2a  call 0x46659c */
    PUSH32(0x40fd2fu); sub_0046659c(c);
    /* 0040fd2f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fd31  jne 0x40fdbd */
    if(CC_NE) goto L_0040fdbd;
    goto L_0040fd37;
L_0040fd37:; /* --- block --- */
    /* 0040fd37  push 0xd28560 */
    PUSH32(0xd28560u);
    /* 0040fd3c  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040fd3f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40fd45u); DISPATCH_CALL(c, _ct); }
    /* 0040fd45  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 0040fd4b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fd4d  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 0040fd50  push edx */
    PUSH32(c->edx);
    /* 0040fd51  mov dword ptr [ebp - 4], 2 */
    MR32(c->ebp+0xfffffffcu) = (0x2u);
    /* 0040fd58  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x40fd5bu); DISPATCH_CALL(c, _ct); }
    /* 0040fd5b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040fd5f  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040fd62  mov dword ptr [ebp + 0x44], eax */
    MR32(c->ebp+0x44u) = (c->eax);
    /* 0040fd65  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40fd6bu); DISPATCH_CALL(c, _ct); }
    /* 0040fd6b  cmp dword ptr [ebp + 0x44], 0 */
    { uint32_t _a=MR32(c->ebp+0x44u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fd6f  je 0x40fd8b */
    if(CC_E) goto L_0040fd8b;
    goto L_0040fd71;
L_0040fd71:; /* --- block --- */
    /* 0040fd71  mov ecx, dword ptr [ebp + 0x44] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x44u));
    /* 0040fd74  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fd76  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fd79u); DISPATCH_CALL(c, _ct); }
    /* 0040fd79  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fd7b  je 0x40fd8b */
    if(CC_E) goto L_0040fd8b;
    goto L_0040fd7d;
L_0040fd7d:; /* --- block --- */
    /* 0040fd7d  mov ecx, dword ptr [ebp + 0x44] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x44u));
    /* 0040fd80  fldz  */
    FPUSH(0.0);
    /* 0040fd82  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fd84  push ecx */
    PUSH32(c->ecx);
    /* 0040fd85  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fd88  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x40fd8bu); DISPATCH_CALL(c, _ct); }
    /* 0040fd8b  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0040fd8d  cmp dword ptr [0x116e390], eax */
    { uint32_t _a=MR32(0x116e390u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fd93  je 0x40fdbd */
    if(CC_E) goto L_0040fdbd;
    goto L_0040fd95;
L_0040fd8b:; /* --- block --- */
    /* 0040fd8b  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0040fd8d  cmp dword ptr [0x116e390], eax */
    { uint32_t _a=MR32(0x116e390u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fd93  je 0x40fdbd */
    if(CC_E) goto L_0040fdbd;
    goto L_0040fd95;
L_0040fd95:; /* --- block --- */
    /* 0040fd95  cmp dword ptr [0x116f628], eax */
    { uint32_t _a=MR32(0x116f628u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fd9b  je 0x40fdbd */
    if(CC_E) goto L_0040fdbd;
    goto L_0040fd9d;
L_0040fd9d:; /* --- block --- */
    /* 0040fd9d  cmp dword ptr [ebp + 0x2c], eax */
    { uint32_t _a=MR32(c->ebp+0x2cu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fda0  jle 0x40fdbd */
    if(CC_LE) goto L_0040fdbd;
    goto L_0040fda2;
L_0040fda2:; /* --- block --- */
    /* 0040fda2  fild dword ptr [ebp + 0x2c] */
    FPUSH((double)(int32_t)MR32(c->ebp+0x2cu));
    /* 0040fda5  mov ecx, dword ptr [0x115cdb4] */
    c->ecx = (uint32_t)(MR32(0x115cdb4u));
    /* 0040fdab  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fdad  push ecx */
    PUSH32(c->ecx);
    /* 0040fdae  fmul dword ptr [ebp + 0x1c] */
    { double _d=ST(0), _s=((double)MRF32(c->ebp+0x1cu)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0040fdb1  fstp dword ptr [ebp + 0x38] */
    MRF32(c->ebp+0x38u) = (float)ST(0);
    FPOP();
    /* 0040fdb4  fld dword ptr [ebp + 0x38] */
    FPUSH((double)MRF32(c->ebp+0x38u));
    /* 0040fdb7  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fdba  call dword ptr [eax + 0x60] */
    { uint32_t _ct = MR32(c->eax+0x60u); PUSH32(0x40fdbdu); DISPATCH_CALL(c, _ct); }
    /* 0040fdbd  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fdc4  jne 0x40fe35 */
    if(CC_NE) goto L_0040fe35;
    goto L_0040fdc6;
L_0040fdbd:; /* --- block --- */
    /* 0040fdbd  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fdc4  jne 0x40fe35 */
    if(CC_NE) goto L_0040fe35;
    goto L_0040fdc6;
L_0040fdc6:; /* --- block --- */
    /* 0040fdc6  cmp dword ptr [ebp + 0x20], 0 */
    { uint32_t _a=MR32(c->ebp+0x20u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x38u); }
    /* 0040fdca  jle 0x40fe35 */
    if(CC_LE) goto L_0040fe35;
    goto L_0040fdcc;
L_0040fdcc:; /* --- block --- */
    /* 0040fdcc  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fdd3  je 0x40fe35 */
    if(CC_E) goto L_0040fe35;
    goto L_0040fdd5;
L_0040fdd5:; /* --- block --- */
    /* 0040fdd5  cmp dword ptr [0x116f628], 0 */
    { uint32_t _a=MR32(0x116f628u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fddc  je 0x40fe35 */
    if(CC_E) goto L_0040fe35;
    goto L_0040fdde;
L_0040fdde:; /* --- block --- */
    /* 0040fdde  call 0x46659c */
    PUSH32(0x40fde3u); sub_0046659c(c);
    /* 0040fde3  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fde5  jne 0x40fe01 */
    if(CC_NE) goto L_0040fe01;
    goto L_0040fde7;
L_0040fde7:; /* --- block --- */
    /* 0040fde7  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040fded  call 0x46dcd4 */
    PUSH32(0x40fdf2u); sub_0046dcd4(c);
    /* 0040fdf2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fdf4  je 0x40fe01 */
    if(CC_E) goto L_0040fe01;
    goto L_0040fdf6;
L_0040fdf6:; /* --- block --- */
    /* 0040fdf6  push dword ptr [ebp + 0x20] */
    PUSH32(MR32(c->ebp+0x20u));
    /* 0040fdf9  mov ecx, dword ptr [esi + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x1cu));
    /* 0040fdfc  call 0x487f8b */
    PUSH32(0x40fe01u); sub_00487f8b(c);
    /* 0040fe01  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fe03  jne 0x40fe35 */
    if(CC_NE) goto L_0040fe35;
    goto L_0040fe05;
L_0040fe01:; /* --- block --- */
    /* 0040fe01  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fe03  jne 0x40fe35 */
    if(CC_NE) goto L_0040fe35;
    goto L_0040fe05;
L_0040fe05:; /* --- block --- */
    /* 0040fe05  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0040fe0b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe0d  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x40fe10u); DISPATCH_CALL(c, _ct); }
    /* 0040fe10  fld dword ptr [0xd2b174] */
    FPUSH((double)MRF32(0xd2b174u));
    /* 0040fe16  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0040fe1c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe1e  push ecx */
    PUSH32(c->ecx);
    /* 0040fe1f  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fe22  push dword ptr [ebp + 0x20] */
    PUSH32(MR32(c->ebp+0x20u));
    /* 0040fe25  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x40fe28u); DISPATCH_CALL(c, _ct); }
    /* 0040fe28  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fe2a  jne 0x40fe35 */
    if(CC_NE) goto L_0040fe35;
    goto L_0040fe2c;
L_0040fe2c:; /* --- block --- */
    /* 0040fe2c  push 1 */
    PUSH32(0x1u);
    /* 0040fe2e  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040fe30  call 0x407b3a */
    PUSH32(0x40fe35u); sub_00407b3a(c);
    /* 0040fe35  cmp dword ptr [ebp + 0x2c], 0 */
    { uint32_t _a=MR32(c->ebp+0x2cu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fe39  jle 0x40fe57 */
    if(CC_LE) goto L_0040fe57;
    goto L_0040fe3b;
L_0040fe35:; /* --- block --- */
    /* 0040fe35  cmp dword ptr [ebp + 0x2c], 0 */
    { uint32_t _a=MR32(c->ebp+0x2cu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fe39  jle 0x40fe57 */
    if(CC_LE) goto L_0040fe57;
    goto L_0040fe3b;
L_0040fe3b:; /* --- block --- */
    /* 0040fe3b  call 0x48fa83 */
    PUSH32(0x40fe40u); sub_0048fa83(c);
    /* 0040fe40  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0040fe42  call 0x48fbdb */
    PUSH32(0x40fe47u); sub_0048fbdb(c);
    /* 0040fe47  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fe49  je 0x40fe57 */
    if(CC_E) goto L_0040fe57;
    goto L_0040fe4b;
L_0040fe4b:; /* --- block --- */
    /* 0040fe4b  call 0x48fa83 */
    PUSH32(0x40fe50u); sub_0048fa83(c);
    /* 0040fe50  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0040fe52  call 0x491bc4 */
    PUSH32(0x40fe57u); sub_00491bc4(c);
    /* 0040fe57  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040fe5d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe5f  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x40fe62u); DISPATCH_CALL(c, _ct); }
    /* 0040fe62  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040fe64  mov ecx, dword ptr [0x11df168] */
    c->ecx = (uint32_t)(MR32(0x11df168u));
    /* 0040fe6a  mov dword ptr [ebp + 0x40], eax */
    MR32(c->ebp+0x40u) = (c->eax);
    /* 0040fe6d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe6f  push ecx */
    PUSH32(c->ecx);
    /* 0040fe70  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fe73  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x40fe76u); DISPATCH_CALL(c, _ct); }
    /* 0040fe76  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fe7d  jne 0x40ff76 */
    if(CC_NE) goto L_0040ff76;
    goto L_0040fe83;
L_0040fe57:; /* --- block --- */
    /* 0040fe57  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040fe5d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe5f  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x40fe62u); DISPATCH_CALL(c, _ct); }
    /* 0040fe62  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040fe64  mov ecx, dword ptr [0x11df168] */
    c->ecx = (uint32_t)(MR32(0x11df168u));
    /* 0040fe6a  mov dword ptr [ebp + 0x40], eax */
    MR32(c->ebp+0x40u) = (c->eax);
    /* 0040fe6d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fe6f  push ecx */
    PUSH32(c->ecx);
    /* 0040fe70  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040fe73  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x40fe76u); DISPATCH_CALL(c, _ct); }
    /* 0040fe76  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0040fe7d  jne 0x40ff76 */
    if(CC_NE) goto L_0040ff76;
    goto L_0040fe83;
L_0040fe83:; /* --- block --- */
    /* 0040fe83  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040fe8a  je 0x40ff76 */
    if(CC_E) goto L_0040ff76;
    goto L_0040fe90;
L_0040fe90:; /* --- block --- */
    /* 0040fe90  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fe92  jne 0x40ff76 */
    if(CC_NE) goto L_0040ff76;
    goto L_0040fe98;
L_0040fe98:; /* --- block --- */
    /* 0040fe98  mov ecx, dword ptr [0x11fd0ac] */
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    /* 0040fe9e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fea0  call dword ptr [eax + 0xac] */
    { uint32_t _ct = MR32(c->eax+0xacu); PUSH32(0x40fea6u); DISPATCH_CALL(c, _ct); }
    /* 0040fea6  cmp dword ptr [0x11e4b48], 0 */
    { uint32_t _a=MR32(0x11e4b48u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040fead  je 0x40ff36 */
    if(CC_E) goto L_0040ff36;
    goto L_0040feb3;
L_0040feb3:; /* --- block --- */
    /* 0040feb3  cmp dword ptr [esi + 0x18], 0 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040feb7  fldz  */
    FPUSH(0.0);
    /* 0040feb9  fst dword ptr [ebp + 0x10] */
    MRF32(c->ebp+0x10u) = (float)ST(0);
    /* 0040febc  mov byte ptr [ebp + 0x44], bl */
    MR8(c->ebp+0x44u) = ((uint8_t)c->ebx);
    /* 0040febf  fst dword ptr [ebp + 0x14] */
    MRF32(c->ebp+0x14u) = (float)ST(0);
    /* 0040fec2  fst dword ptr [ebp + 0x18] */
    MRF32(c->ebp+0x18u) = (float)ST(0);
    /* 0040fec5  fst dword ptr [ebp + 0x30] */
    MRF32(c->ebp+0x30u) = (float)ST(0);
    /* 0040fec8  fst dword ptr [ebp + 0x34] */
    MRF32(c->ebp+0x34u) = (float)ST(0);
    /* 0040fecb  fstp dword ptr [ebp + 0x38] */
    MRF32(c->ebp+0x38u) = (float)ST(0);
    FPOP();
    /* 0040fece  je 0x40ff1a */
    if(CC_E) goto L_0040ff1a;
    goto L_0040fed0;
L_0040fed0:; /* --- block --- */
    /* 0040fed0  mov ecx, dword ptr [0x116f628] */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    /* 0040fed6  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040fed8  je 0x40ff1a */
    if(CC_E) goto L_0040ff1a;
    goto L_0040feda;
L_0040feda:; /* --- block --- */
    /* 0040feda  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040fedc  call dword ptr [eax + 0x158] */
    { uint32_t _ct = MR32(c->eax+0x158u); PUSH32(0x40fee2u); DISPATCH_CALL(c, _ct); }
    /* 0040fee2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040fee4  jne 0x40ff1a */
    if(CC_NE) goto L_0040ff1a;
    goto L_0040fee6;
L_0040fee6:; /* --- block --- */
    /* 0040fee6  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 0040fee9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040feeb  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x40feeeu); DISPATCH_CALL(c, _ct); }
    /* 0040feee  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040fef0  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0040fef2  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0040fef4  call dword ptr [eax + 0x64] */
    { uint32_t _ct = MR32(c->eax+0x64u); PUSH32(0x40fef7u); DISPATCH_CALL(c, _ct); }
    /* 0040fef7  add eax, 0x30 */
    { uint32_t _a=c->eax,_b=0x30u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0040fefa  push eax */
    PUSH32(c->eax);
    /* 0040fefb  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 0040fefe  call 0x4128d2 */
    PUSH32(0x40ff03u); sub_004128d2(c);
    /* 0040ff03  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0040ff05  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0040ff07  call dword ptr [eax + 0x64] */
    { uint32_t _ct = MR32(c->eax+0x64u); PUSH32(0x40ff0au); DISPATCH_CALL(c, _ct); }
    /* 0040ff0a  add eax, 0x20 */
    { uint32_t _a=c->eax,_b=0x20u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0040ff0d  push eax */
    PUSH32(c->eax);
    /* 0040ff0e  lea ecx, [ebp + 0x30] */
    c->ecx = (uint32_t)((c->ebp+0x30u));
    /* 0040ff11  call 0x4128d2 */
    PUSH32(0x40ff16u); sub_004128d2(c);
    /* 0040ff16  mov byte ptr [ebp + 0x44], 1 */
    MR8(c->ebp+0x44u) = (0x1u);
    /* 0040ff1a  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff1c  push ecx */
    PUSH32(c->ecx);
    /* 0040ff1d  mov ecx, dword ptr [0x11e4b48] */
    c->ecx = (uint32_t)(MR32(0x11e4b48u));
    /* 0040ff23  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff26  lea eax, [ebp + 0x30] */
    c->eax = (uint32_t)((c->ebp+0x30u));
    /* 0040ff29  push eax */
    PUSH32(c->eax);
    /* 0040ff2a  lea eax, [ebp + 0x10] */
    c->eax = (uint32_t)((c->ebp+0x10u));
    /* 0040ff2d  push eax */
    PUSH32(c->eax);
    /* 0040ff2e  push dword ptr [ebp + 0x44] */
    PUSH32(MR32(c->ebp+0x44u));
    /* 0040ff31  call 0x87f910 */
    PUSH32(0x40ff36u); sub_0087f910(c);
    /* 0040ff36  mov ecx, dword ptr [0x11fd0ac] */
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    /* 0040ff3c  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff3e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff40  push ecx */
    PUSH32(c->ecx);
    /* 0040ff41  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff44  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x40ff47u); DISPATCH_CALL(c, _ct); }
    /* 0040ff47  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040ff4d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff4f  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40ff52u); DISPATCH_CALL(c, _ct); }
    /* 0040ff52  mov dword ptr [ebp + 0x38], eax */
    MR32(c->ebp+0x38u) = (c->eax);
    /* 0040ff55  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0040ff58  mov ebx, dword ptr [eax] */
    c->ebx = (uint32_t)(MR32(c->eax));
    /* 0040ff5a  cmp ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ff5c  je 0x40ff76 */
    if(CC_E) goto L_0040ff76;
    goto L_0040ff5e;
L_0040ff1a:; /* --- block --- */
    /* 0040ff1a  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff1c  push ecx */
    PUSH32(c->ecx);
    /* 0040ff1d  mov ecx, dword ptr [0x11e4b48] */
    c->ecx = (uint32_t)(MR32(0x11e4b48u));
    /* 0040ff23  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff26  lea eax, [ebp + 0x30] */
    c->eax = (uint32_t)((c->ebp+0x30u));
    /* 0040ff29  push eax */
    PUSH32(c->eax);
    /* 0040ff2a  lea eax, [ebp + 0x10] */
    c->eax = (uint32_t)((c->ebp+0x10u));
    /* 0040ff2d  push eax */
    PUSH32(c->eax);
    /* 0040ff2e  push dword ptr [ebp + 0x44] */
    PUSH32(MR32(c->ebp+0x44u));
    /* 0040ff31  call 0x87f910 */
    PUSH32(0x40ff36u); sub_0087f910(c);
    /* 0040ff36  mov ecx, dword ptr [0x11fd0ac] */
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    /* 0040ff3c  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff3e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff40  push ecx */
    PUSH32(c->ecx);
    /* 0040ff41  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff44  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x40ff47u); DISPATCH_CALL(c, _ct); }
    /* 0040ff47  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040ff4d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff4f  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40ff52u); DISPATCH_CALL(c, _ct); }
    /* 0040ff52  mov dword ptr [ebp + 0x38], eax */
    MR32(c->ebp+0x38u) = (c->eax);
    /* 0040ff55  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0040ff58  mov ebx, dword ptr [eax] */
    c->ebx = (uint32_t)(MR32(c->eax));
    /* 0040ff5a  cmp ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ff5c  je 0x40ff76 */
    if(CC_E) goto L_0040ff76;
    goto L_0040ff5e;
L_0040ff36:; /* --- block --- */
    /* 0040ff36  mov ecx, dword ptr [0x11fd0ac] */
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    /* 0040ff3c  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff3e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff40  push ecx */
    PUSH32(c->ecx);
    /* 0040ff41  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff44  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x40ff47u); DISPATCH_CALL(c, _ct); }
    /* 0040ff47  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0040ff4d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff4f  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40ff52u); DISPATCH_CALL(c, _ct); }
    /* 0040ff52  mov dword ptr [ebp + 0x38], eax */
    MR32(c->ebp+0x38u) = (c->eax);
    /* 0040ff55  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0040ff58  mov ebx, dword ptr [eax] */
    c->ebx = (uint32_t)(MR32(c->eax));
    /* 0040ff5a  cmp ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ff5c  je 0x40ff76 */
    if(CC_E) goto L_0040ff76;
    goto L_0040ff5e;
L_0040ff5e:; /* --- block --- */
    /* 0040ff5e  mov ecx, dword ptr [ebx + 8] */
    c->ecx = (uint32_t)(MR32(c->ebx+0x8u));
    /* 0040ff61  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 0040ff63  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ff65  push ecx */
    PUSH32(c->ecx);
    /* 0040ff66  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0040ff69  call dword ptr [eax + 0x38] */
    { uint32_t _ct = MR32(c->eax+0x38u); PUSH32(0x40ff6cu); DISPATCH_CALL(c, _ct); }
    /* 0040ff6c  mov ebx, dword ptr [ebx] */
    c->ebx = (uint32_t)(MR32(c->ebx));
    /* 0040ff6e  mov eax, dword ptr [ebp + 0x38] */
    c->eax = (uint32_t)(MR32(c->ebp+0x38u));
    /* 0040ff71  cmp ebx, dword ptr [eax + 4] */
    { uint32_t _a=c->ebx,_b=MR32(c->eax+0x4u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ff74  jne 0x40ff5e */
    if(CC_NE) goto L_0040ff5e;
    goto L_0040ff76;
L_0040ff76:; /* --- block --- */
    vpm(c, "ff76");
    vp1("40ff81 e104", MR32(c->esi+0x104u));
    /* 0040ff76  cmp dword ptr [esi + 0x104], 0 */
    { uint32_t _a=MR32(c->esi+0x104u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ff7d  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 0040ff81  jne 0x4100a0 */
    if(CC_NE) goto L_004100a0;
    goto L_0040ff87;
L_0040ff87:; /* --- block --- */
    /* 0040ff87  call 0x46659c */
    PUSH32(0x40ff8cu); sub_0046659c(c);
    vp1("40ff8e ret(46659c)", c->eax & 0xffu);
    /* 0040ff8c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040ff8e  jne 0x4100a0 */
    if(CC_NE) goto L_004100a0;
    goto L_0040ff94;
L_0040ff94:; /* --- block --- */
    /* 0040ff94  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0040ff9a  call 0x46dcd4 */
    PUSH32(0x40ff9fu); sub_0046dcd4(c);
    vp1("40ffa1 ret(46dcd4)", c->eax & 0xffu);
    /* 0040ff9f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040ffa1  je 0x4100a0 */
    if(CC_E) goto L_004100a0;
    goto L_0040ffa7;
L_0040ffa7:; /* --- block --- */
    /* 0040ffa7  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040ffa9  call 0x4068b2 */
    PUSH32(0x40ffaeu); sub_004068b2(c);
    vp1("40ffb0 ret(4068b2)", c->eax & 0xffu);
    /* 0040ffae  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0040ffb0  jne 0x4100a0 */
    if(CC_NE) goto L_004100a0;
    goto L_0040ffb6;
L_0040ffb6:; /* --- block --- */
    vp1("40ffb6 b86", MR8(c->esi+0x86u));
    /* 0040ffb6  cmp byte ptr [esi + 0x86], al */
    { uint32_t _a=MR8(c->esi+0x86u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 0040ffbc  je 0x4100a0 */
    if(CC_E) goto L_004100a0;
    goto L_0040ffc2;
L_0040ffc2:; /* --- block --- */
    vpm(c, "REACH-ffc2");
    /* 0040ffc2  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0040ffc4  cmp dword ptr [0x116e390], ebx */
    { uint32_t _a=MR32(0x116e390u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ffca  je 0x41005d */
    if(CC_E) goto L_0041005d;
    goto L_0040ffd0;
L_0040ffd0:; /* --- block --- */
    /* 0040ffd0  mov ecx, dword ptr [ebp + 0x40] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x40u));
    /* 0040ffd3  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ffd5  je 0x40ffe4 */
    if(CC_E) goto L_0040ffe4;
    goto L_0040ffd7;
L_0040ffd7:; /* --- block --- */
    /* 0040ffd7  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ffd9  push ebx */
    PUSH32(c->ebx);
    /* 0040ffda  call dword ptr [eax + 0x1e8] */
    { uint32_t _ct = MR32(c->eax+0x1e8u); PUSH32(0x40ffe0u); DISPATCH_CALL(c, _ct); }
    /* 0040ffe0  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040ffe2  jmp 0x40ffe6 */
    goto L_0040ffe6;
L_0040ffe4:; /* --- block --- */
    /* 0040ffe4  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0040ffe6  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ffe8  je 0x40fff3 */
    if(CC_E) goto L_0040fff3;
    goto L_0040ffea;
L_0040ffe6:; /* --- block --- */
    /* 0040ffe6  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ffe8  je 0x40fff3 */
    if(CC_E) goto L_0040fff3;
    goto L_0040ffea;
L_0040ffea:; /* --- block --- */
    /* 0040ffea  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0040ffec  push 1 */
    PUSH32(0x1u);
    /* 0040ffee  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0040fff0  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40fff3u); DISPATCH_CALL(c, _ct); }
    /* 0040fff3  mov eax, dword ptr [esi + 0xac] */
    c->eax = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fff9  fld qword ptr [eax + 0x10] */
    FPUSH(MRF64(c->eax+0x10u));
    /* 0040fffc  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 00410002  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410004  fstp dword ptr [ebp + 0x40] */
    MRF32(c->ebp+0x40u) = (float)ST(0);
    FPOP();
    /* 00410007  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x41000au); DISPATCH_CALL(c, _ct); }
    /* 0041000a  fstp dword ptr [ebp + 0x38] */
    MRF32(c->ebp+0x38u) = (float)ST(0);
    FPOP();
    /* 0041000d  fld dword ptr [ebp + 0x40] */
    FPUSH((double)MRF32(c->ebp+0x40u));
    /* 00410010  push ecx */
    PUSH32(c->ecx);
    /* 00410011  push ecx */
    PUSH32(c->ecx);
    /* 00410012  mov ecx, dword ptr [esi + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x1cu));
    /* 00410015  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 00410019  fld dword ptr [ebp + 0x38] */
    FPUSH((double)MRF32(c->ebp+0x38u));
    /* 0041001c  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041001f  call 0x4882de */
    vpm(c, "pre-collect");
    PUSH32(0x410024u); sub_004882de(c);
    vp1("after-4882de", c->eax);
    /* (card t_6473688a) VIEWPUSH=<hex>|cgl: injeta UM registro de view na lista
     * de 0x90 B logo depois da coleta (que a limpa) e antes de 0x4886b5 (que a
     * submete).  0x4880dd(this=mgr, obj, float) e' o "push" do jogo; `cgl` usa
     * [ClientGameLogic+0xb8] (a view do jogo).  Serve para provar/derrubar a
     * hipotese de que, com um registro valido, o resto do pipeline de mundo
     * funciona (SetTransform(PROJECTION) != 0). */
    { static int vp_p = -2;
      if (vp_p == -2){ const char *e = getenv("VIEWPUSH"); vp_p = (e && *e) ? 1 : 0; }
      if (vp_p){
          const char *e = getenv("VIEWPUSH");
          uint32_t mgr = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
          mgr = (mgr && mem_is_committed(mgr + 0x1cu)) ? MR32(mgr + 0x1cu) : 0u;
          uint32_t obj = 0;
          if (e && (e[0] == 'c' || e[0] == 'C')){
              uint32_t cgl = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
              if (cgl && mem_is_committed(cgl + 0xb8u)) obj = MR32(cgl + 0xb8u);
          } else if (e && (e[0] == 'u' || e[0] == 'U')){
              /* (card t_d0c61f18) VIEWPUSH=ui: o ultimo objeto que ocupou
               * [0x115cdc8] (a "view" de UI que o VIEWNULL zerou) -- objeto
               * real com vtable, serve de prova do pipeline. */
              extern uint32_t g_bfh_last_uiview;
              obj = g_bfh_last_uiview;
          } else obj = (uint32_t)strtoul(e, 0, 0);
          { static int np = 0;
            uint32_t b20 = (mgr && mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x20u) : 0u;
            uint32_t e24 = (mgr && mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x24u) : 0u;
            if (np < 8 || (np % 120) == 0)
                fprintf(stderr, "[viewpush] #%d mgr=%08x obj=%08x vt=%08x"
                                " obj:+18=%08x +24=%08x +34=%08x +38=%08x +40=%08x list n(antes)=%d\n",
                        np, mgr, obj, (obj && mem_is_committed(obj)) ? MR32(obj) : 0u,
                        (obj && mem_is_committed(obj+0x18u)) ? MR32(obj+0x18u) : 0u,
                        (obj && mem_is_committed(obj+0x24u)) ? MR32(obj+0x24u) : 0u,
                        (obj && mem_is_committed(obj+0x34u)) ? MR32(obj+0x34u) : 0u,
                        (obj && mem_is_committed(obj+0x38u)) ? MR32(obj+0x38u) : 0u,
                        (obj && mem_is_committed(obj+0x40u)) ? MR32(obj+0x40u) : 0u,
                        (int)((e24 - b20) / 0x90u));
            np++;
            if (obj && mgr && mem_is_committed(obj)){
                extern uint32_t bfh_gcall(CPU*, uint32_t, uint32_t, const uint32_t*, int);
                uint32_t fa[2]; fa[0] = obj; { float f = 0.016f; uint32_t fb; memcpy(&fb, &f, 4); fa[1] = fb; }
                uint32_t rr = bfh_gcall(c, 0x004880ddu, mgr, fa, 2);
                b20 = MR32(mgr+0x20u); e24 = (mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x24u) : 0u;
                if (np <= 8 || (np % 120) == 0)
                    fprintf(stderr, "[viewpush] #%d 0x4880dd -> eax=%08x list n(depois)=%d\n",
                            np-1, rr, (int)((e24 - b20) / 0x90u));
            }
            fflush(stderr); } } }
    vpm(c, "post-collect");
    /* 00410024  mov eax, dword ptr [esi + 0x1c] */
    c->eax = (uint32_t)(MR32(c->esi+0x1cu));
    /* 00410027  fld dword ptr [eax + 8] */
    FPUSH((double)MRF32(c->eax+0x8u));
    /* 0041002a  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410030  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410032  fstp dword ptr [ebp + 0x40] */
    MRF32(c->ebp+0x40u) = (float)ST(0);
    FPOP();
    /* 00410035  call dword ptr [eax + 0xec] */
    { uint32_t _ct = MR32(c->eax+0xecu); PUSH32(0x41003bu); DISPATCH_CALL(c, _ct); }
    vp1("after-gc-ec", c->eax);
    /* 0041003b  fld dword ptr [ebp + 0x40] */
    FPUSH((double)MRF32(c->ebp+0x40u));
    /* 0041003e  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 00410044  push eax */
    PUSH32(c->eax);
    /* 00410045  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410048  fstp dword ptr [esp + 8] */
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    /* 0041004c  fld dword ptr [ebp + 0x28] */
    FPUSH((double)MRF32(c->ebp+0x28u));
    /* 0041004f  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 00410053  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 00410055  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 00410058  call 0x46db82 */
    PUSH32(0x41005du); sub_0046db82(c);
    vp1("after-46db82", c->eax);
    /* 0041005d  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410060  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410062  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410065u); DISPATCH_CALL(c, _ct); }
    /* 00410065  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 00410067  mov eax, dword ptr [esi + 0xf8] */
    c->eax = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0041006d  mov eax, dword ptr [eax + 8] */
    c->eax = (uint32_t)(MR32(c->eax+0x8u));
    /* 00410070  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410073  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 00410075  push eax */
    PUSH32(c->eax);
    /* 00410076  push ecx */
    PUSH32(c->ecx);
    /* 00410077  push ecx */
    PUSH32(c->ecx);
    /* 00410078  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0041007b  mov byte ptr [ebp + 0x4b], 1 */
    MR8(c->ebp+0x4bu) = (0x1u);
    /* 0041007f  call dword ptr [edx + 0x1c] */
    { extern void jp_render(CPU*, uint32_t, uint32_t);
      jp_render(c, mem_is_committed(c->esi+0x18u) ? MR32(c->esi+0x18u) : 0u, MR32(c->edx+0x1cu)); }
    { uint32_t _ct = MR32(c->edx+0x1cu), _sp = c->esp; PUSH32(0x410082u); DISPATCH_CALL(c, _ct);
      fpar_probe("A-410058", c, _sp); }
    vp1("after-renderFrame", c->eax);
    /* 00410082  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410089  je 0x410093 */
    if(CC_E) goto L_00410093;
    goto L_0041008b;
L_0040fff3:; /* --- block --- */
    /* 0040fff3  mov eax, dword ptr [esi + 0xac] */
    c->eax = (uint32_t)(MR32(c->esi+0xacu));
    /* 0040fff9  fld qword ptr [eax + 0x10] */
    FPUSH(MRF64(c->eax+0x10u));
    /* 0040fffc  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 00410002  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410004  fstp dword ptr [ebp + 0x40] */
    MRF32(c->ebp+0x40u) = (float)ST(0);
    FPOP();
    /* 00410007  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x41000au); DISPATCH_CALL(c, _ct); }
    /* 0041000a  fstp dword ptr [ebp + 0x38] */
    MRF32(c->ebp+0x38u) = (float)ST(0);
    FPOP();
    /* 0041000d  fld dword ptr [ebp + 0x40] */
    FPUSH((double)MRF32(c->ebp+0x40u));
    /* 00410010  push ecx */
    PUSH32(c->ecx);
    /* 00410011  push ecx */
    PUSH32(c->ecx);
    /* 00410012  mov ecx, dword ptr [esi + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x1cu));
    /* 00410015  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 00410019  fld dword ptr [ebp + 0x38] */
    FPUSH((double)MRF32(c->ebp+0x38u));
    /* 0041001c  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041001f  call 0x4882de */
    vpm(c, "pre-collect");
    PUSH32(0x410024u); sub_004882de(c);
    vp1("after-4882de", c->eax);
    /* (card t_6473688a) VIEWPUSH=<hex>|cgl: injeta UM registro de view na lista
     * de 0x90 B logo depois da coleta (que a limpa) e antes de 0x4886b5 (que a
     * submete).  0x4880dd(this=mgr, obj, float) e' o "push" do jogo; `cgl` usa
     * [ClientGameLogic+0xb8] (a view do jogo).  Serve para provar/derrubar a
     * hipotese de que, com um registro valido, o resto do pipeline de mundo
     * funciona (SetTransform(PROJECTION) != 0). */
    { static int vp_p = -2;
      if (vp_p == -2){ const char *e = getenv("VIEWPUSH"); vp_p = (e && *e) ? 1 : 0; }
      if (vp_p){
          const char *e = getenv("VIEWPUSH");
          uint32_t mgr = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
          mgr = (mgr && mem_is_committed(mgr + 0x1cu)) ? MR32(mgr + 0x1cu) : 0u;
          uint32_t obj = 0;
          if (e && (e[0] == 'c' || e[0] == 'C')){
              uint32_t cgl = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
              if (cgl && mem_is_committed(cgl + 0xb8u)) obj = MR32(cgl + 0xb8u);
          } else if (e && (e[0] == 'u' || e[0] == 'U')){
              /* (card t_d0c61f18) VIEWPUSH=ui: o ultimo objeto que ocupou
               * [0x115cdc8] (a "view" de UI que o VIEWNULL zerou) -- objeto
               * real com vtable, serve de prova do pipeline. */
              extern uint32_t g_bfh_last_uiview;
              obj = g_bfh_last_uiview;
          } else obj = (uint32_t)strtoul(e, 0, 0);
          { static int np = 0;
            uint32_t b20 = (mgr && mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x20u) : 0u;
            uint32_t e24 = (mgr && mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x24u) : 0u;
            if (np < 8 || (np % 120) == 0)
                fprintf(stderr, "[viewpush] #%d mgr=%08x obj=%08x vt=%08x"
                                " obj:+18=%08x +24=%08x +34=%08x +38=%08x +40=%08x list n(antes)=%d\n",
                        np, mgr, obj, (obj && mem_is_committed(obj)) ? MR32(obj) : 0u,
                        (obj && mem_is_committed(obj+0x18u)) ? MR32(obj+0x18u) : 0u,
                        (obj && mem_is_committed(obj+0x24u)) ? MR32(obj+0x24u) : 0u,
                        (obj && mem_is_committed(obj+0x34u)) ? MR32(obj+0x34u) : 0u,
                        (obj && mem_is_committed(obj+0x38u)) ? MR32(obj+0x38u) : 0u,
                        (obj && mem_is_committed(obj+0x40u)) ? MR32(obj+0x40u) : 0u,
                        (int)((e24 - b20) / 0x90u));
            np++;
            if (obj && mgr && mem_is_committed(obj)){
                extern uint32_t bfh_gcall(CPU*, uint32_t, uint32_t, const uint32_t*, int);
                uint32_t fa[2]; fa[0] = obj; { float f = 0.016f; uint32_t fb; memcpy(&fb, &f, 4); fa[1] = fb; }
                uint32_t rr = bfh_gcall(c, 0x004880ddu, mgr, fa, 2);
                b20 = MR32(mgr+0x20u); e24 = (mem_is_committed(mgr+0x24u)) ? MR32(mgr+0x24u) : 0u;
                if (np <= 8 || (np % 120) == 0)
                    fprintf(stderr, "[viewpush] #%d 0x4880dd -> eax=%08x list n(depois)=%d\n",
                            np-1, rr, (int)((e24 - b20) / 0x90u));
            }
            fflush(stderr); } } }
    vpm(c, "post-collect");
    /* 00410024  mov eax, dword ptr [esi + 0x1c] */
    c->eax = (uint32_t)(MR32(c->esi+0x1cu));
    /* 00410027  fld dword ptr [eax + 8] */
    FPUSH((double)MRF32(c->eax+0x8u));
    /* 0041002a  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410030  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410032  fstp dword ptr [ebp + 0x40] */
    MRF32(c->ebp+0x40u) = (float)ST(0);
    FPOP();
    /* 00410035  call dword ptr [eax + 0xec] */
    { uint32_t _ct = MR32(c->eax+0xecu); PUSH32(0x41003bu); DISPATCH_CALL(c, _ct); }
    vp1("after-gc-ec", c->eax);
    /* 0041003b  fld dword ptr [ebp + 0x40] */
    FPUSH((double)MRF32(c->ebp+0x40u));
    /* 0041003e  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 00410044  push eax */
    PUSH32(c->eax);
    /* 00410045  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410048  fstp dword ptr [esp + 8] */
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    /* 0041004c  fld dword ptr [ebp + 0x28] */
    FPUSH((double)MRF32(c->ebp+0x28u));
    /* 0041004f  fstp dword ptr [esp + 4] */
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    /* 00410053  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 00410055  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 00410058  call 0x46db82 */
    PUSH32(0x41005du); sub_0046db82(c);
    vp1("after-46db82", c->eax);
    /* 0041005d  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410060  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410062  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410065u); DISPATCH_CALL(c, _ct); }
    /* 00410065  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 00410067  mov eax, dword ptr [esi + 0xf8] */
    c->eax = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0041006d  mov eax, dword ptr [eax + 8] */
    c->eax = (uint32_t)(MR32(c->eax+0x8u));
    /* 00410070  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410073  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 00410075  push eax */
    PUSH32(c->eax);
    /* 00410076  push ecx */
    PUSH32(c->ecx);
    /* 00410077  push ecx */
    PUSH32(c->ecx);
    /* 00410078  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0041007b  mov byte ptr [ebp + 0x4b], 1 */
    MR8(c->ebp+0x4bu) = (0x1u);
    /* 0041007f  call dword ptr [edx + 0x1c] */
    { extern void jp_render(CPU*, uint32_t, uint32_t);
      jp_render(c, mem_is_committed(c->esi+0x18u) ? MR32(c->esi+0x18u) : 0u, MR32(c->edx+0x1cu)); }
    { uint32_t _ct = MR32(c->edx+0x1cu), _sp = c->esp; PUSH32(0x410082u); DISPATCH_CALL(c, _ct);
      fpar_probe("B-41005d", c, _sp); }
    vp1("after-renderFrame", c->eax);
    /* 00410082  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410089  je 0x410093 */
    if(CC_E) goto L_00410093;
    goto L_0041008b;
L_0041005d:; /* --- block --- */
    vpm(c, "at-41005d");
    /* 0041005d  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410060  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410062  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410065u); DISPATCH_CALL(c, _ct); }
    /* 00410065  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 00410067  mov eax, dword ptr [esi + 0xf8] */
    c->eax = (uint32_t)(MR32(c->esi+0xf8u));
    /* 0041006d  mov eax, dword ptr [eax + 8] */
    c->eax = (uint32_t)(MR32(c->eax+0x8u));
    /* 00410070  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 00410073  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 00410075  push eax */
    PUSH32(c->eax);
    /* 00410076  push ecx */
    PUSH32(c->ecx);
    /* 00410077  push ecx */
    PUSH32(c->ecx);
    /* 00410078  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 0041007b  mov byte ptr [ebp + 0x4b], 1 */
    MR8(c->ebp+0x4bu) = (0x1u);
    /* 0041007f  call dword ptr [edx + 0x1c] */
    { extern void jp_render(CPU*, uint32_t, uint32_t);
      jp_render(c, mem_is_committed(c->esi+0x18u) ? MR32(c->esi+0x18u) : 0u, MR32(c->edx+0x1cu)); }
    { uint32_t _ct = MR32(c->edx+0x1cu), _sp = c->esp; PUSH32(0x410082u); DISPATCH_CALL(c, _ct);
      fpar_probe("C-41005d2", c, _sp); }
    vp1("after-renderFrame", c->eax);
    /* 00410082  cmp dword ptr [0x116e390], 0 */
    { uint32_t _a=MR32(0x116e390u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410089  je 0x410093 */
    if(CC_E) goto L_00410093;
    goto L_0041008b;
L_0041008b:; /* --- block --- */
    fpar_probe("L-41008b", c, c->esp);
    vpm(c, "at-4886b5");
    /* 0041008b  mov ecx, dword ptr [esi + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x1cu));
    /* 0041008e  call 0x4886b5 */
    PUSH32(0x410093u); sub_004886b5(c);
    /* 00410093  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410095  je 0x4100a0 */
    if(CC_E) goto L_004100a0;
    goto L_00410097;
L_00410093:; /* --- block --- */
    /* 00410093  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410095  je 0x4100a0 */
    if(CC_E) goto L_004100a0;
    goto L_00410097;
L_00410097:; /* --- block --- */
    /* 00410097  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 00410099  push 0 */
    PUSH32(0x0u);
    /* 0041009b  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0041009d  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x4100a0u); DISPATCH_CALL(c, _ct); }
    /* 004100a0  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 004100a2  call 0x46659c */
    PUSH32(0x4100a7u); sub_0046659c(c);
    /* 004100a7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004100a9  jne 0x4100bf */
    if(CC_NE) goto L_004100bf;
    goto L_004100ab;
L_004100a0:; /* --- block --- */
    /* 004100a0  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 004100a2  call 0x46659c */
    PUSH32(0x4100a7u); sub_0046659c(c);
    /* 004100a7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004100a9  jne 0x4100bf */
    if(CC_NE) goto L_004100bf;
    goto L_004100ab;
L_004100ab:; /* --- block --- */
    /* 004100ab  cmp byte ptr [ebp + 0x4b], al */
    { uint32_t _a=MR8(c->ebp+0x4bu),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004100ae  jne 0x4100bf */
    if(CC_NE) goto L_004100bf;
    goto L_004100b0;
L_004100b0:; /* --- block --- */
    /* 004100b0  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 004100b3  fld dword ptr [edi] */
    FPUSH((double)MRF32(c->edi));
    /* 004100b5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004100b7  push ecx */
    PUSH32(c->ecx);
    /* 004100b8  push ecx */
    PUSH32(c->ecx);
    /* 004100b9  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 004100bc  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x4100bfu); DISPATCH_CALL(c, _ct); }
    /* 004100bf  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 004100c2  call 0x470823 */
    PUSH32(0x4100c7u); sub_00470823(c);
    /* 004100c7  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 004100cd  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004100cf  je 0x4100d9 */
    if(CC_E) goto L_004100d9;
    goto L_004100d1;
L_004100bf:; /* --- block --- */
    /* 004100bf  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 004100c2  call 0x470823 */
    PUSH32(0x4100c7u); sub_00470823(c);
    /* 004100c7  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 004100cd  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004100cf  je 0x4100d9 */
    if(CC_E) goto L_004100d9;
    goto L_004100d1;
L_004100d1:; /* --- block --- */
    /* 004100d1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004100d3  call dword ptr [eax + 0x480] */
    { uint32_t _ct = MR32(c->eax+0x480u); PUSH32(0x4100d9u); DISPATCH_CALL(c, _ct); }
    /* 004100d9  cmp byte ptr [esi + 0x84], 0 */
    { uint32_t _a=MR8(c->esi+0x84u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 004100e0  je 0x41011f */
    if(CC_E) goto L_0041011f;
    goto L_004100e2;
L_004100d9:; /* --- block --- */
    /* 004100d9  cmp byte ptr [esi + 0x84], 0 */
    { uint32_t _a=MR8(c->esi+0x84u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 004100e0  je 0x41011f */
    if(CC_E) goto L_0041011f;
    goto L_004100e2;
L_004100e2:; /* --- block --- */
    /* 004100e2  cmp dword ptr [0x115cdc8], ebx */
    { uint32_t _a=MR32(0x115cdc8u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 004100e8  jne 0x41011f */
    if(CC_NE) goto L_0041011f;
    goto L_004100ea;
L_004100ea:; /* --- block --- */
    /* 004100ea  cmp byte ptr [0x10f1474], 0 */
    { uint32_t _a=MR8(0x10f1474u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004100f1  je 0x41011f */
    if(CC_E) goto L_0041011f;
    goto L_004100f3;
L_004100f3:; /* --- block --- */
    /* 004100f3  push ebx */
    PUSH32(c->ebx);
    /* 004100f4  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004100f6  call 0x4074b4 */
    PUSH32(0x4100fbu); sub_004074b4(c);
    /* 004100fb  fld1  */
    FPUSH(1.0);
    /* 004100fd  push ebx */
    PUSH32(c->ebx);
    /* 004100fe  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410101  fstp qword ptr [esp + 4] */
    MRF64(c->esp+0x4u) = ST(0);
    FPOP();
    /* 00410105  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410107  fld1  */
    FPUSH(1.0);
    /* 00410109  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041010c  push 1 */
    PUSH32(0x1u);
    /* 0041010e  call 0x406eca */
    PUSH32(0x410113u); sub_00406eca(c);
    /* 00410113  mov byte ptr [0x10f1474], 0 */
    MR8(0x10f1474u) = (0x0u);
    /* 0041011a  jmp 0x410275 */
    goto L_00410275;
L_0041011f:; /* --- block --- */
    /* 0041011f  cmp dword ptr [esi + 0x104], ebx */
    { uint32_t _a=MR32(c->esi+0x104u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410125  je 0x410223 */
    if(CC_E) goto L_00410223;
    goto L_0041012b;
L_0041012b:; /* --- block --- */
    /* 0041012b  cmp byte ptr [0x10f1473], 0 */
    { uint32_t _a=MR8(0x10f1473u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00410132  mov eax, dword ptr [0x11d99cc] */
    c->eax = (uint32_t)(MR32(0x11d99ccu));
    /* 00410137  mov dword ptr [0x11d99c4], ebx */
    MR32(0x11d99c4u) = (c->ebx);
    /* 0041013d  mov dword ptr [0x11d99c8], eax */
    MR32(0x11d99c8u) = (c->eax);
    /* 00410142  je 0x410152 */
    if(CC_E) goto L_00410152;
    goto L_00410144;
L_00410144:; /* --- block --- */
    /* 00410144  push ebx */
    PUSH32(c->ebx);
    /* 00410145  call dword ptr [0x12b9ba0] */
    { uint32_t _ct = MR32(0x12b9ba0u); PUSH32(0x41014bu); DISPATCH_CALL(c, _ct); }
    /* 0041014b  mov byte ptr [0x10f1473], 0 */
    MR8(0x10f1473u) = (0x0u);
    /* 00410152  cmp dword ptr [esi + 0x114], 1 */
    { uint32_t _a=MR32(c->esi+0x114u),_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 00410159  mov byte ptr [esi + 0xb4], 1 */
    MR8(c->esi+0xb4u) = (0x1u);
    /* 00410160  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 00410163  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410165  jne 0x410173 */
    if(CC_NE) goto L_00410173;
    goto L_00410167;
L_00410152:; /* --- block --- */
    /* 00410152  cmp dword ptr [esi + 0x114], 1 */
    { uint32_t _a=MR32(c->esi+0x114u),_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 00410159  mov byte ptr [esi + 0xb4], 1 */
    MR8(c->esi+0xb4u) = (0x1u);
    /* 00410160  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 00410163  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410165  jne 0x410173 */
    if(CC_NE) goto L_00410173;
    goto L_00410167;
L_00410167:; /* --- block --- */
    /* 00410167  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0041016a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041016c  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x41016fu); DISPATCH_CALL(c, _ct); }
    /* 0041016f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410171  je 0x41017e */
    if(CC_E) goto L_0041017e;
    goto L_00410173;
L_00410173:; /* --- block --- */
    /* 00410173  mov ecx, dword ptr [esi + 0x104] */
    c->ecx = (uint32_t)(MR32(c->esi+0x104u));
    /* 00410179  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041017b  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x41017eu); DISPATCH_CALL(c, _ct); }
    /* 0041017e  mov ecx, dword ptr [0x11d99d8] */
    c->ecx = (uint32_t)(MR32(0x11d99d8u));
    /* 00410184  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410186  push 2 */
    PUSH32(0x2u);
    /* 00410188  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x41018bu); DISPATCH_CALL(c, _ct); }
    /* 0041018b  fld dword ptr [0xd2b170] */
    FPUSH((double)MRF32(0xd2b170u));
    /* 00410191  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 00410193  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410195  push ecx */
    PUSH32(c->ecx);
    /* 00410196  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410198  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041019b  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x41019eu); DISPATCH_CALL(c, _ct); }
    /* 0041019e  fld dword ptr [0xd2b0ec] */
    FPUSH((double)MRF32(0xd2b0ecu));
    /* 004101a4  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004101a6  push ecx */
    PUSH32(c->ecx);
    /* 004101a7  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004101a9  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004101ac  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x4101afu); DISPATCH_CALL(c, _ct); }
    /* 004101af  cmp byte ptr [esi + 0x87], 0 */
    { uint32_t _a=MR8(c->esi+0x87u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004101b6  je 0x4101e4 */
    if(CC_E) goto L_004101e4;
    goto L_004101b8;
L_0041017e:; /* --- block --- */
    /* 0041017e  mov ecx, dword ptr [0x11d99d8] */
    c->ecx = (uint32_t)(MR32(0x11d99d8u));
    /* 00410184  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410186  push 2 */
    PUSH32(0x2u);
    /* 00410188  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x41018bu); DISPATCH_CALL(c, _ct); }
    /* 0041018b  fld dword ptr [0xd2b170] */
    FPUSH((double)MRF32(0xd2b170u));
    /* 00410191  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 00410193  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410195  push ecx */
    PUSH32(c->ecx);
    /* 00410196  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410198  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041019b  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x41019eu); DISPATCH_CALL(c, _ct); }
    /* 0041019e  fld dword ptr [0xd2b0ec] */
    FPUSH((double)MRF32(0xd2b0ecu));
    /* 004101a4  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004101a6  push ecx */
    PUSH32(c->ecx);
    /* 004101a7  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004101a9  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004101ac  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x4101afu); DISPATCH_CALL(c, _ct); }
    /* 004101af  cmp byte ptr [esi + 0x87], 0 */
    { uint32_t _a=MR8(c->esi+0x87u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004101b6  je 0x4101e4 */
    if(CC_E) goto L_004101e4;
    goto L_004101b8;
L_004101b8:; /* --- block --- */
    /* 004101b8  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 004101ba  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004101bc  push ebx */
    PUSH32(c->ebx);
    /* 004101bd  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004101bf  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4101c2u); DISPATCH_CALL(c, _ct); }
    /* 004101c2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004101c4  jne 0x4101d4 */
    if(CC_NE) goto L_004101d4;
    goto L_004101c6;
L_004101ba:; /* --- block --- */
    /* 004101ba  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004101bc  push ebx */
    PUSH32(c->ebx);
    /* 004101bd  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004101bf  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4101c2u); DISPATCH_CALL(c, _ct); }
    /* 004101c2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004101c4  jne 0x4101d4 */
    if(CC_NE) goto L_004101d4;
    goto L_004101c6;
L_004101c6:; /* --- block --- */
    /* 004101c6  inc ebx */
    { uint32_t _a=c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->ebx = (uint32_t)(_r); }
    /* 004101c7  cmp ebx, 0xff */
    { uint32_t _a=c->ebx,_b=0xffu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004101cd  jb 0x4101ba */
    if(CC_B) goto L_004101ba;
    goto L_004101cf;
L_004101cf:; /* --- block --- */
    /* 004101cf  jmp 0x410275 */
    goto L_00410275;
L_004101d4:; /* --- block --- */
    /* 004101d4  mov ecx, dword ptr [0x11d99f4] */
    c->ecx = (uint32_t)(MR32(0x11d99f4u));
    /* 004101da  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004101dc  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4101dfu); DISPATCH_CALL(c, _ct); }
    /* 004101df  jmp 0x410275 */
    goto L_00410275;
L_004101e4:; /* --- block --- */
    /* 004101e4  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004101e6  push 1 */
    PUSH32(0x1u);
    /* 004101e8  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004101ea  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4101edu); DISPATCH_CALL(c, _ct); }
    /* 004101ed  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004101ef  je 0x4101f5 */
    if(CC_E) goto L_004101f5;
    goto L_004101f1;
L_004101f1:; /* --- block --- */
    /* 004101f1  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004101f3  jne 0x410204 */
    if(CC_NE) goto L_00410204;
    goto L_004101f5;
L_004101f5:; /* --- block --- */
    /* 004101f5  mov ecx, dword ptr [esi + 0x104] */
    c->ecx = (uint32_t)(MR32(c->esi+0x104u));
    /* 004101fb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004101fd  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x410200u); DISPATCH_CALL(c, _ct); }
    /* 00410200  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410202  je 0x410275 */
    if(CC_E) goto L_00410275;
    goto L_00410204;
L_00410204:; /* --- block --- */
    /* 00410204  mov ecx, dword ptr [esi + 0x104] */
    c->ecx = (uint32_t)(MR32(c->esi+0x104u));
    /* 0041020a  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0041020c  je 0x410213 */
    if(CC_E) goto L_00410213;
    goto L_0041020e;
L_0041020e:; /* --- block --- */
    /* 0041020e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410210  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x410213u); DISPATCH_CALL(c, _ct); }
    /* 00410213  and dword ptr [esi + 0x104], 0 */
    { uint32_t _r=(MR32(c->esi+0x104u)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->esi+0x104u) = (_r); }
    /* 0041021a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041021c  call 0x40abeb */
    PUSH32(0x410221u); sub_0040abeb(c);
    /* 00410221  jmp 0x410275 */
    goto L_00410275;
L_00410213:; /* --- block --- */
    /* 00410213  and dword ptr [esi + 0x104], 0 */
    { uint32_t _r=(MR32(c->esi+0x104u)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->esi+0x104u) = (_r); }
    /* 0041021a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041021c  call 0x40abeb */
    PUSH32(0x410221u); sub_0040abeb(c);
    /* 00410221  jmp 0x410275 */
    goto L_00410275;
L_00410223:; /* --- block --- */
    /* 00410223  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410225  call 0x4068b2 */
    PUSH32(0x41022au); sub_004068b2(c);
    /* 0041022a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041022c  je 0x410275 */
    if(CC_E) goto L_00410275;
    goto L_0041022e;
L_0041022e:; /* --- block --- */
    /* 0041022e  cmp byte ptr [esi + 0x86], 0 */
    { uint32_t _a=MR8(c->esi+0x86u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00410235  je 0x410275 */
    if(CC_E) goto L_00410275;
    goto L_00410237;
L_00410237:; /* --- block --- */
    /* 00410237  cmp byte ptr [esi + 0xb4], 0 */
    { uint32_t _a=MR8(c->esi+0xb4u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0041023e  je 0x410259 */
    if(CC_E) goto L_00410259;
    goto L_00410240;
L_00410240:; /* --- block --- */
    /* 00410240  mov edi, dword ptr [0x12b9ba0] */
    c->edi = (uint32_t)(MR32(0x12b9ba0u));
    /* 00410246  push 1 */
    PUSH32(0x1u);
    /* 00410248  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x41024au); DISPATCH_CALL(c, _ct); }
    /* 0041024a  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041024d  jne 0x410252 */
    if(CC_NE) goto L_00410252;
    goto L_0041024f;
L_0041024f:; /* --- block --- */
    /* 0041024f  push ebx */
    PUSH32(c->ebx);
    /* 00410250  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x410252u); DISPATCH_CALL(c, _ct); }
    /* 00410252  mov byte ptr [esi + 0xb4], 0 */
    MR8(c->esi+0xb4u) = (0x0u);
    /* 00410259  fld qword ptr [ebp - 0x14] */
    FPUSH(MRF64(c->ebp+0xffffffecu));
    /* 0041025c  push 1 */
    PUSH32(0x1u);
    /* 0041025e  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410261  fstp qword ptr [esp + 4] */
    MRF64(c->esp+0x4u) = ST(0);
    FPOP();
    /* 00410265  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410267  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0041026a  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041026d  push dword ptr [ebp + 0x2c] */
    PUSH32(MR32(c->ebp+0x2cu));
    /* 00410270  call 0x406eca */
    PUSH32(0x410275u); sub_00406eca(c);
    /* 00410275  call 0x46659c */
    PUSH32(0x41027au); sub_0046659c(c);
    /* 0041027a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041027c  jne 0x41069f */
    if(CC_NE) goto L_0041069f;
    goto L_00410282;
L_00410252:; /* --- block --- */
    /* 00410252  mov byte ptr [esi + 0xb4], 0 */
    MR8(c->esi+0xb4u) = (0x0u);
    /* 00410259  fld qword ptr [ebp - 0x14] */
    FPUSH(MRF64(c->ebp+0xffffffecu));
    /* 0041025c  push 1 */
    PUSH32(0x1u);
    /* 0041025e  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410261  fstp qword ptr [esp + 4] */
    MRF64(c->esp+0x4u) = ST(0);
    FPOP();
    /* 00410265  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410267  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0041026a  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041026d  push dword ptr [ebp + 0x2c] */
    PUSH32(MR32(c->ebp+0x2cu));
    /* 00410270  call 0x406eca */
    PUSH32(0x410275u); sub_00406eca(c);
    /* 00410275  call 0x46659c */
    PUSH32(0x41027au); sub_0046659c(c);
    /* 0041027a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041027c  jne 0x41069f */
    if(CC_NE) goto L_0041069f;
    goto L_00410282;
L_00410259:; /* --- block --- */
    /* 00410259  fld qword ptr [ebp - 0x14] */
    FPUSH(MRF64(c->ebp+0xffffffecu));
    /* 0041025c  push 1 */
    PUSH32(0x1u);
    /* 0041025e  sub esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00410261  fstp qword ptr [esp + 4] */
    MRF64(c->esp+0x4u) = ST(0);
    FPOP();
    /* 00410265  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410267  fld dword ptr [ebp + 0x1c] */
    FPUSH((double)MRF32(c->ebp+0x1cu));
    /* 0041026a  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0041026d  push dword ptr [ebp + 0x2c] */
    PUSH32(MR32(c->ebp+0x2cu));
    /* 00410270  call 0x406eca */
    PUSH32(0x410275u); sub_00406eca(c);
    /* 00410275  call 0x46659c */
    PUSH32(0x41027au); sub_0046659c(c);
    /* 0041027a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041027c  jne 0x41069f */
    if(CC_NE) goto L_0041069f;
    goto L_00410282;
L_00410275:; /* --- block --- */
    /* 00410275  call 0x46659c */
    PUSH32(0x41027au); sub_0046659c(c);
    /* 0041027a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041027c  jne 0x41069f */
    if(CC_NE) goto L_0041069f;
    goto L_00410282;
L_00410282:; /* --- block --- */
    /* 00410282  push 0xd285dc */
    PUSH32(0xd285dcu);
    /* 00410287  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041028a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x410290u); DISPATCH_CALL(c, _ct); }
    /* 00410290  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 00410296  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410298  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041029b  push edx */
    PUSH32(c->edx);
    /* 0041029c  mov dword ptr [ebp - 4], 6 */
    MR32(c->ebp+0xfffffffcu) = (0x6u);
    /* 004102a3  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4102a6u); DISPATCH_CALL(c, _ct); }
    /* 004102a6  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004102aa  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 004102ad  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004102af  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4102b5u); DISPATCH_CALL(c, _ct); }
    /* 004102b5  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 004102b7  je 0x41069f */
    if(CC_E) goto L_0041069f;
    goto L_004102bd;
L_004102bd:; /* --- block --- */
    /* 004102bd  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004102bf  lea ecx, [ebp + 0x28] */
    c->ecx = (uint32_t)((c->ebp+0x28u));
    /* 004102c2  push ecx */
    PUSH32(c->ecx);
    /* 004102c3  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 004102c5  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004102c7  mov dword ptr [ebp + 0x28], ebx */
    MR32(c->ebp+0x28u) = (c->ebx);
    /* 004102ca  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x4102cdu); DISPATCH_CALL(c, _ct); }
    /* 004102cd  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004102cf  je 0x410338 */
    if(CC_E) goto L_00410338;
    goto L_004102d1;
L_004102d1:; /* --- block --- */
    /* 004102d1  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004102d3  call 0x4068b2 */
    PUSH32(0x4102d8u); sub_004068b2(c);
    /* 004102d8  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004102da  je 0x410338 */
    if(CC_E) goto L_00410338;
    goto L_004102dc;
L_004102dc:; /* --- block --- */
    /* 004102dc  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 004102e2  fldz  */
    FPUSH(0.0);
    /* 004102e4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004102e6  push ecx */
    PUSH32(c->ecx);
    /* 004102e7  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004102ea  push ebx */
    PUSH32(c->ebx);
    /* 004102eb  push 0xf */
    PUSH32(0xfu);
    /* 004102ed  push 5 */
    PUSH32(0x5u);
    /* 004102ef  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x4102f2u); DISPATCH_CALL(c, _ct); }
    /* 004102f2  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004102f4  push 1 */
    PUSH32(0x1u);
    /* 004102f6  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004102f8  call dword ptr [eax + 0x2cc] */
    { uint32_t _ct = MR32(c->eax+0x2ccu); PUSH32(0x4102feu); DISPATCH_CALL(c, _ct); }
    /* 004102fe  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410300  push 1 */
    PUSH32(0x1u);
    /* 00410302  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410304  call dword ptr [eax + 0x284] */
    { uint32_t _ct = MR32(c->eax+0x284u); PUSH32(0x41030au); DISPATCH_CALL(c, _ct); }
    /* 0041030a  mov ecx, dword ptr [0x115cdc8] */
    c->ecx = (uint32_t)(MR32(0x115cdc8u));
    /* 00410310  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410312  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410315u); DISPATCH_CALL(c, _ct); }
    /* 00410315  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 00410317  push ebx */
    PUSH32(c->ebx);
    /* 00410318  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0041031a  call dword ptr [edx + 0xdc] */
    { uint32_t _ct = MR32(c->edx+0xdcu); PUSH32(0x410320u); DISPATCH_CALL(c, _ct); }
    /* 00410320  mov ecx, dword ptr [0x115cdc8] */
    c->ecx = (uint32_t)(MR32(0x115cdc8u));
    /* 00410326  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410328  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x41032bu); DISPATCH_CALL(c, _ct); }
    /* 0041032b  push dword ptr [ebp + 0x28] */
    PUSH32(MR32(c->ebp+0x28u));
    /* 0041032e  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 00410330  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00410332  call dword ptr [edx + 0xcc] */
    { uint32_t _ct = MR32(c->edx+0xccu); PUSH32(0x410338u); DISPATCH_CALL(c, _ct); }
    /* 00410338  lea ecx, [ebp + 0xc] */
    c->ecx = (uint32_t)((c->ebp+0xcu));
    /* 0041033b  mov dword ptr [ebp + 8], ebx */
    MR32(c->ebp+0x8u) = (c->ebx);
    /* 0041033e  call 0x414f31 */
    PUSH32(0x410343u); sub_00414f31(c);
    /* 00410343  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410345  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 00410348  push ecx */
    PUSH32(c->ecx);
    /* 00410349  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0041034b  mov dword ptr [ebp - 4], 0xa */
    MR32(c->ebp+0xfffffffcu) = (0xau);
    /* 00410352  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x410355u); DISPATCH_CALL(c, _ct); }
    /* 00410355  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 00410357  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_0041035d;
L_00410338:; /* --- block --- */
    /* 00410338  lea ecx, [ebp + 0xc] */
    c->ecx = (uint32_t)((c->ebp+0xcu));
    /* 0041033b  mov dword ptr [ebp + 8], ebx */
    MR32(c->ebp+0x8u) = (c->ebx);
    /* 0041033e  call 0x414f31 */
    PUSH32(0x410343u); sub_00414f31(c);
    /* 00410343  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410345  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 00410348  push ecx */
    PUSH32(c->ecx);
    /* 00410349  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0041034b  mov dword ptr [ebp - 4], 0xa */
    MR32(c->ebp+0xfffffffcu) = (0xau);
    /* 00410352  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x410355u); DISPATCH_CALL(c, _ct); }
    /* 00410355  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 00410357  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_0041035d;
L_0041035d:; /* --- block --- */
    /* PROBE t_e45b2718: id de evento que chega no switch de 24 casos */
    { extern void jp_switch(CPU*, unsigned);
      jp_switch(c, mem_is_committed(c->ebp+8u) ? (unsigned)MR32(c->ebp+8u) : 0u); }
    /* 0041035d  mov eax, dword ptr [ebp + 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0x8u));
    /* 00410360  add eax, -2 */
    { uint32_t _a=c->eax,_b=0xfffffffeu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00410363  cmp eax, 0x17 */
    { uint32_t _a=c->eax,_b=0x17u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410366  ja 0x410693 */
    if(CC_A) goto L_00410693;
    goto L_0041036c;
L_0041036c:; /* --- block --- */
    /* 0041036c  jmp dword ptr [eax*4 + 0x410a77] */
    switch (c->eax) {   /* jump table 0x410a77 */
    case 0u: if (MR32(0x410a77u) == 0x410373u) goto L_00410373; break;
    case 1u: if (MR32(0x410a7bu) == 0x41037fu) goto L_0041037f; break;
    case 2u: if (MR32(0x410a7fu) == 0x41038fu) goto L_0041038f; break;
    case 3u: if (MR32(0x410a83u) == 0x4103a3u) goto L_004103a3; break;
    case 4u: if (MR32(0x410a87u) == 0x4103b2u) goto L_004103b2; break;
    case 5u: if (MR32(0x410a8bu) == 0x4103c5u) goto L_004103c5; break;
    case 6u: if (MR32(0x410a8fu) == 0x4103d8u) goto L_004103d8; break;
    case 7u: if (MR32(0x410a93u) == 0x4103ecu) goto L_004103ec; break;
    case 8u: if (MR32(0x410a97u) == 0x410401u) goto L_00410401; break;
    case 9u: if (MR32(0x410a9bu) == 0x41040du) goto L_0041040d; break;
    case 10u: if (MR32(0x410a9fu) == 0x41043eu) goto L_0041043e; break;
    case 11u: if (MR32(0x410aa3u) == 0x41044du) goto L_0041044d; break;
    case 12u: if (MR32(0x410aa7u) == 0x41045du) goto L_0041045d; break;
    case 13u: if (MR32(0x410aabu) == 0x410518u) goto L_00410518; break;
    case 14u: if (MR32(0x410aafu) == 0x410564u) goto L_00410564; break;
    case 15u: if (MR32(0x410ab3u) == 0x410604u) goto L_00410604; break;
    case 16u: if (MR32(0x410ab7u) == 0x410610u) goto L_00410610; break;
    case 17u: if (MR32(0x410abbu) == 0x410619u) goto L_00410619; break;
    case 18u: if (MR32(0x410abfu) == 0x410506u) goto L_00410506; break;
    case 19u: if (MR32(0x410ac3u) == 0x410622u) goto L_00410622; break;
    case 20u: if (MR32(0x410ac7u) == 0x41062bu) goto L_0041062b; break;
    case 21u: if (MR32(0x410acbu) == 0x410666u) goto L_00410666; break;
    case 22u: if (MR32(0x410acfu) == 0x41063cu) goto L_0041063c; break;
    case 23u: if (MR32(0x410ad3u) == 0x41068cu) goto L_0041068c; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x410a77u));   /* indirect tail call */
L_00410373:; /* --- block --- */
    /* 00410373  push ebx */
    PUSH32(c->ebx);
    /* 00410374  call dword ptr [0x12b9b9c] */
    { uint32_t _ct = MR32(0x12b9b9cu); PUSH32(0x41037au); DISPATCH_CALL(c, _ct); }
    /* 0041037a  jmp 0x410693 */
    goto L_00410693;
L_0041037f:; /* --- block --- */
    /* 0041037f  push ebx */
    PUSH32(c->ebx);
    /* 00410380  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 00410383  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410385  call 0x40a301 */
    PUSH32(0x41038au); sub_0040a301(c);
    /* 0041038a  jmp 0x410693 */
    goto L_00410693;
L_0041038f:; /* --- block --- */
    /* 0041038f  mov eax, dword ptr [ebp + 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0x10u));
    /* 00410392  lea ecx, [eax + 0x1c] */
    c->ecx = (uint32_t)((c->eax+0x1cu));
    /* 00410395  push ecx */
    PUSH32(c->ecx);
    /* 00410396  push eax */
    PUSH32(c->eax);
    /* 00410397  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410399  call 0x40a615 */
    PUSH32(0x41039eu); sub_0040a615(c);
    /* 0041039e  jmp 0x410693 */
    goto L_00410693;
L_004103a3:; /* --- block --- */
    /* 004103a3  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 004103a6  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004103a8  call 0x40c058 */
    PUSH32(0x4103adu); sub_0040c058(c);
    /* 004103ad  jmp 0x410693 */
    goto L_00410693;
L_004103b2:; /* --- block --- */
    /* 004103b2  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 004103b8  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 004103bb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004103bd  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x4103c0u); DISPATCH_CALL(c, _ct); }
    /* 004103c0  jmp 0x410693 */
    goto L_00410693;
L_004103c5:; /* --- block --- */
    /* 004103c5  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 004103cb  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 004103ce  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004103d0  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4103d3u); DISPATCH_CALL(c, _ct); }
    /* 004103d3  jmp 0x410693 */
    goto L_00410693;
L_004103d8:; /* --- block --- */
    /* 004103d8  mov eax, dword ptr [ebp + 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0x10u));
    /* 004103db  lea ecx, [eax + 0x1c] */
    c->ecx = (uint32_t)((c->eax+0x1cu));
    /* 004103de  push ecx */
    PUSH32(c->ecx);
    /* 004103df  push eax */
    PUSH32(c->eax);
    /* 004103e0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004103e2  call 0x40aa74 */
    PUSH32(0x4103e7u); sub_0040aa74(c);
    /* 004103e7  jmp 0x410693 */
    goto L_00410693;
L_004103ec:; /* --- block --- */
    /* 004103ec  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004103ee  call 0x406c35 */
    PUSH32(0x4103f3u); sub_00406c35(c);
    /* 004103f3  push 1 */
    PUSH32(0x1u);
    /* 004103f5  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004103f7  call 0x407b3a */
    PUSH32(0x4103fcu); sub_00407b3a(c);
    /* 004103fc  jmp 0x410693 */
    goto L_00410693;
L_00410401:; /* --- block --- */
    /* 00410401  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410403  call 0x406c35 */
    PUSH32(0x410408u); sub_00406c35(c);
    /* 00410408  jmp 0x410693 */
    goto L_00410693;
L_0041040d:; /* --- block --- */
    /* 0041040d  mov eax, dword ptr [ebp + 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0x10u));
    /* 00410410  cmp dword ptr [eax + 0x34], 0x10 */
    { uint32_t _a=MR32(c->eax+0x34u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410414  jb 0x41041b */
    if(CC_B) goto L_0041041b;
    goto L_00410416;
L_00410416:; /* --- block --- */
    /* 00410416  mov ecx, dword ptr [eax + 0x20] */
    c->ecx = (uint32_t)(MR32(c->eax+0x20u));
    /* 00410419  jmp 0x41041e */
    goto L_0041041e;
L_0041041b:; /* --- block --- */
    /* 0041041b  lea ecx, [eax + 0x20] */
    c->ecx = (uint32_t)((c->eax+0x20u));
    /* 0041041e  push ecx */
    PUSH32(c->ecx);
    /* 0041041f  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 00410421  call dword ptr [0x12b98c0] */
    { uint32_t _ct = MR32(0x12b98c0u); PUSH32(0x410427u); DISPATCH_CALL(c, _ct); }
    /* 00410427  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410429  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0041042c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0041042d  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 00410430  push eax */
    PUSH32(c->eax);
    /* 00410431  push edi */
    PUSH32(c->edi);
    /* 00410432  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410434  call 0x406dba */
    PUSH32(0x410439u); sub_00406dba(c);
    /* 00410439  jmp 0x410693 */
    goto L_00410693;
L_0041041e:; /* --- block --- */
    /* 0041041e  push ecx */
    PUSH32(c->ecx);
    /* 0041041f  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 00410421  call dword ptr [0x12b98c0] */
    { uint32_t _ct = MR32(0x12b98c0u); PUSH32(0x410427u); DISPATCH_CALL(c, _ct); }
    /* 00410427  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410429  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0041042c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0041042d  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 00410430  push eax */
    PUSH32(c->eax);
    /* 00410431  push edi */
    PUSH32(c->edi);
    /* 00410432  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410434  call 0x406dba */
    PUSH32(0x410439u); sub_00406dba(c);
    /* 00410439  jmp 0x410693 */
    goto L_00410693;
L_0041043e:; /* --- block --- */
    /* 0041043e  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 00410441  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410443  call 0x408981 */
    PUSH32(0x410448u); sub_00408981(c);
    /* 00410448  jmp 0x410693 */
    goto L_00410693;
L_0041044d:; /* --- block --- */
    /* 0041044d  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 00410450  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410452  push ebx */
    PUSH32(c->ebx);
    /* 00410453  call 0x40a959 */
    PUSH32(0x410458u); sub_0040a959(c);
    /* 00410458  jmp 0x410693 */
    goto L_00410693;
L_0041045d:; /* --- block --- */
    /* 0041045d  mov eax, dword ptr [ebp + 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0x14u));
    /* 00410460  sub eax, dword ptr [ebp + 0x10] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0x10u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x04u); c->eax = (uint32_t)(_r); }
    /* 00410463  push 0x1c */
    PUSH32(0x1cu);
    /* 00410465  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 00410466  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00410467  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 00410469  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0041046b  je 0x410485 */
    if(CC_E) goto L_00410485;
    goto L_0041046d;
L_0041046d:; /* --- block --- */
    /* 0041046d  push 0xd2866c */
    PUSH32(0xd2866cu);
    /* 00410472  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 00410475  call dword ptr [0x12b95cc] */
    { uint32_t _ct = MR32(0x12b95ccu); PUSH32(0x41047bu); DISPATCH_CALL(c, _ct); }
    /* 0041047b  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0041047c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0041047d  mov byte ptr [ebp + 0x44], 0 */
    MR8(c->ebp+0x44u) = (0x0u);
    /* 00410481  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410483  je 0x410489 */
    if(CC_E) goto L_00410489;
    goto L_00410485;
L_00410485:; /* --- block --- */
    /* 00410485  mov byte ptr [ebp + 0x44], 1 */
    MR8(c->ebp+0x44u) = (0x1u);
    /* 00410489  push 0xd28674 */
    PUSH32(0xd28674u);
    /* 0041048e  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 00410491  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x410497u); DISPATCH_CALL(c, _ct); }
    /* 00410497  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 0041049d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041049f  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004104a2  push edx */
    PUSH32(c->edx);
    /* 004104a3  mov byte ptr [ebp - 4], 0x32 */
    MR8(c->ebp+0xfffffffcu) = (0x32u);
    /* 004104a7  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4104aau); DISPATCH_CALL(c, _ct); }
    /* 004104aa  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004104ad  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004104af  mov byte ptr [ebp - 4], 0xa */
    MR8(c->ebp+0xfffffffcu) = (0xau);
    /* 004104b3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4104b9u); DISPATCH_CALL(c, _ct); }
    /* 004104b9  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004104bb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004104bd  call dword ptr [eax + 0x3c] */
    { uint32_t _ct = MR32(c->eax+0x3cu); PUSH32(0x4104c0u); DISPATCH_CALL(c, _ct); }
    /* 004104c0  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004104c2  je 0x4104cd */
    if(CC_E) goto L_004104cd;
    goto L_004104c4;
L_00410489:; /* --- block --- */
    /* 00410489  push 0xd28674 */
    PUSH32(0xd28674u);
    /* 0041048e  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 00410491  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x410497u); DISPATCH_CALL(c, _ct); }
    /* 00410497  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 0041049d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041049f  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004104a2  push edx */
    PUSH32(c->edx);
    /* 004104a3  mov byte ptr [ebp - 4], 0x32 */
    MR8(c->ebp+0xfffffffcu) = (0x32u);
    /* 004104a7  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4104aau); DISPATCH_CALL(c, _ct); }
    /* 004104aa  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004104ad  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004104af  mov byte ptr [ebp - 4], 0xa */
    MR8(c->ebp+0xfffffffcu) = (0xau);
    /* 004104b3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4104b9u); DISPATCH_CALL(c, _ct); }
    /* 004104b9  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004104bb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004104bd  call dword ptr [eax + 0x3c] */
    { uint32_t _ct = MR32(c->eax+0x3cu); PUSH32(0x4104c0u); DISPATCH_CALL(c, _ct); }
    /* 004104c0  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004104c2  je 0x4104cd */
    if(CC_E) goto L_004104cd;
    goto L_004104c4;
L_004104c4:; /* --- block --- */
    /* 004104c4  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004104c6  push -1 */
    PUSH32(0xffffffffu);
    /* 004104c8  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004104ca  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x4104cdu); DISPATCH_CALL(c, _ct); }
    /* 004104cd  push dword ptr [ebp + 0x44] */
    PUSH32(MR32(c->ebp+0x44u));
    /* 004104d0  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004104d2  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004104d4  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x4104d7u); DISPATCH_CALL(c, _ct); }
    /* 004104d7  lea edi, [esi + 0x85] */
    c->edi = (uint32_t)((c->esi+0x85u));
    /* 004104dd  push ebx */
    PUSH32(c->ebx);
    /* 004104de  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004104e0  mov byte ptr [edi], 1 */
    MR8(c->edi) = (0x1u);
    /* 004104e3  call 0x407b3a */
    PUSH32(0x4104e8u); sub_00407b3a(c);
    /* 004104e8  mov byte ptr [edi], 0 */
    MR8(c->edi) = (0x0u);
    /* 004104eb  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 004104f1  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004104f3  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_004104f9;
L_004104cd:; /* --- block --- */
    /* 004104cd  push dword ptr [ebp + 0x44] */
    PUSH32(MR32(c->ebp+0x44u));
    /* 004104d0  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004104d2  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004104d4  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x4104d7u); DISPATCH_CALL(c, _ct); }
    /* 004104d7  lea edi, [esi + 0x85] */
    c->edi = (uint32_t)((c->esi+0x85u));
    /* 004104dd  push ebx */
    PUSH32(c->ebx);
    /* 004104de  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004104e0  mov byte ptr [edi], 1 */
    MR8(c->edi) = (0x1u);
    /* 004104e3  call 0x407b3a */
    PUSH32(0x4104e8u); sub_00407b3a(c);
    /* 004104e8  mov byte ptr [edi], 0 */
    MR8(c->edi) = (0x0u);
    /* 004104eb  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 004104f1  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004104f3  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_004104f9;
L_004104eb:; /* --- block --- */
    /* 004104eb  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 004104f1  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004104f3  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_004104f9;
L_004104f9:; /* --- block --- */
    /* 004104f9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004104fb  call dword ptr [eax + 0x4b0] */
    { uint32_t _ct = MR32(c->eax+0x4b0u); PUSH32(0x410501u); DISPATCH_CALL(c, _ct); }
    /* 00410501  jmp 0x410693 */
    goto L_00410693;
L_00410506:; /* --- block --- */
    /* 00410506  push 1 */
    PUSH32(0x1u);
    /* 00410508  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041050a  mov byte ptr [esi + 0x85], 0 */
    MR8(c->esi+0x85u) = (0x0u);
    /* 00410511  call 0x407b3a */
    PUSH32(0x410516u); sub_00407b3a(c);
    /* 00410516  jmp 0x4104eb */
    goto L_004104eb;
L_00410518:; /* --- block --- */
    /* 00410518  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 0041051a  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0041051c  call dword ptr [eax + 0x230] */
    { uint32_t _ct = MR32(c->eax+0x230u); PUSH32(0x410522u); DISPATCH_CALL(c, _ct); }
    /* 00410522  push ebx */
    PUSH32(c->ebx);
    /* 00410523  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410525  call 0x407b3a */
    PUSH32(0x41052au); sub_00407b3a(c);
    /* 0041052a  push ebx */
    PUSH32(c->ebx);
    /* 0041052b  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041052d  call 0x4074b4 */
    PUSH32(0x410532u); sub_004074b4(c);
    /* 00410532  push ebx */
    PUSH32(c->ebx);
    /* 00410533  push dword ptr [ebp + 0x10] */
    PUSH32(MR32(c->ebp+0x10u));
    /* 00410536  lea ecx, [ebp + 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0x4cu));
    /* 00410539  push 1 */
    PUSH32(0x1u);
    /* 0041053b  call 0x411500 */
    PUSH32(0x410540u); sub_00411500(c);
    /* 00410540  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410542  lea ecx, [ebp + 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0x4cu));
    /* 00410545  push ecx */
    PUSH32(c->ecx);
    /* 00410546  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410548  mov byte ptr [ebp - 4], 0x39 */
    MR8(c->ebp+0xfffffffcu) = (0x39u);
    /* 0041054c  call dword ptr [eax + 0x1d4] */
    { uint32_t _ct = MR32(c->eax+0x1d4u); PUSH32(0x410552u); DISPATCH_CALL(c, _ct); }
    /* 00410552  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 00410555  mov byte ptr [ebp - 4], 0xa */
    MR8(c->ebp+0xfffffffcu) = (0xau);
    /* 00410559  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x41055fu); DISPATCH_CALL(c, _ct); }
    /* 0041055f  jmp 0x410693 */
    goto L_00410693;
L_00410564:; /* --- block --- */
    /* 00410564  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410566  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410568  call dword ptr [eax + 0x380] */
    { uint32_t _ct = MR32(c->eax+0x380u); PUSH32(0x41056eu); DISPATCH_CALL(c, _ct); }
    /* 0041056e  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410570  jne 0x41059e */
    if(CC_NE) goto L_0041059e;
    goto L_00410572;
L_00410572:; /* --- block --- */
    /* 00410572  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410578  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041057a  je 0x410589 */
    if(CC_E) goto L_00410589;
    goto L_0041057c;
L_0041057c:; /* --- block --- */
    /* 0041057c  push dword ptr [0xd3a708] */
    PUSH32(MR32(0xd3a708u));
    /* 00410582  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410584  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x410587u); DISPATCH_CALL(c, _ct); }
    /* 00410587  jmp 0x41058b */
    goto L_0041058b;
L_00410589:; /* --- block --- */
    /* 00410589  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0041058b  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041058d  je 0x41059e */
    if(CC_E) goto L_0041059e;
    goto L_0041058f;
L_0041058b:; /* --- block --- */
    /* 0041058b  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041058d  je 0x41059e */
    if(CC_E) goto L_0041059e;
    goto L_0041058f;
L_0041058f:; /* --- block --- */
    /* 0041058f  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 00410591  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00410593  call dword ptr [edx + 0x6c] */
    { uint32_t _ct = MR32(c->edx+0x6cu); PUSH32(0x410596u); DISPATCH_CALL(c, _ct); }
    /* 00410596  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410598  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_0041059e;
L_0041059e:; /* --- block --- */
    /* 0041059e  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 004105a4  fldz  */
    FPUSH(0.0);
    /* 004105a6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004105a8  push ecx */
    PUSH32(c->ecx);
    /* 004105a9  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004105ac  push ebx */
    PUSH32(c->ebx);
    /* 004105ad  push 5 */
    PUSH32(0x5u);
    /* 004105af  push 0xa */
    PUSH32(0xau);
    /* 004105b1  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x4105b4u); DISPATCH_CALL(c, _ct); }
    /* 004105b4  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004105b6  push ebx */
    PUSH32(c->ebx);
    /* 004105b7  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004105b9  call dword ptr [eax + 0xe4] */
    { uint32_t _ct = MR32(c->eax+0xe4u); PUSH32(0x4105bfu); DISPATCH_CALL(c, _ct); }
    /* 004105bf  mov eax, dword ptr [ebp + 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0x14u));
    /* 004105c2  mov ecx, dword ptr [ebp + 0x10] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x10u));
    /* 004105c5  sub eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x04u); c->eax = (uint32_t)(_r); }
    /* 004105c7  push 0x1c */
    PUSH32(0x1cu);
    /* 004105c9  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 004105ca  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 004105cb  idiv ebx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ebx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 004105cd  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0du); }
    /* 004105cf  jbe 0x410693 */
    if(CC_BE) goto L_00410693;
    goto L_004105d5;
L_004105d5:; /* --- block --- */
    /* 004105d5  cmp dword ptr [ecx + 0x18], 0x10 */
    { uint32_t _a=MR32(c->ecx+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004105d9  jb 0x4105e0 */
    if(CC_B) goto L_004105e0;
    goto L_004105db;
L_004105db:; /* --- block --- */
    /* 004105db  mov ecx, dword ptr [ecx + 4] */
    c->ecx = (uint32_t)(MR32(c->ecx+0x4u));
    /* 004105de  jmp 0x4105e3 */
    goto L_004105e3;
L_004105e0:; /* --- block --- */
    /* 004105e0  add ecx, 4 */
    { uint32_t _a=c->ecx,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004105e3  push ecx */
    PUSH32(c->ecx);
    /* 004105e4  call dword ptr [0x12b98c0] */
    { uint32_t _ct = MR32(0x12b98c0u); PUSH32(0x4105eau); DISPATCH_CALL(c, _ct); }
    /* 004105ea  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004105eb  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004105ed  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_004105f3;
L_004105e3:; /* --- block --- */
    /* 004105e3  push ecx */
    PUSH32(c->ecx);
    /* 004105e4  call dword ptr [0x12b98c0] */
    { uint32_t _ct = MR32(0x12b98c0u); PUSH32(0x4105eau); DISPATCH_CALL(c, _ct); }
    /* 004105ea  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004105eb  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004105ed  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_004105f3;
L_004105f3:; /* --- block --- */
    /* 004105f3  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004105f5  push 1 */
    PUSH32(0x1u);
    /* 004105f7  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004105f9  call dword ptr [eax + 0x360] */
    { uint32_t _ct = MR32(c->eax+0x360u); PUSH32(0x4105ffu); DISPATCH_CALL(c, _ct); }
    /* 004105ff  jmp 0x410693 */
    goto L_00410693;
L_00410604:; /* --- block --- */
    /* 00410604  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410606  call 0x40a2d6 */
    PUSH32(0x41060bu); sub_0040a2d6(c);
    /* 0041060b  jmp 0x410693 */
    goto L_00410693;
L_00410610:; /* --- block --- */
    /* 00410610  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410612  call 0x40acff */
    PUSH32(0x410617u); sub_0040acff(c);
    /* 00410617  jmp 0x410693 */
    goto L_00410693;
L_00410619:; /* --- block --- */
    /* 00410619  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041061b  call 0x407823 */
    PUSH32(0x410620u); sub_00407823(c);
    /* 00410620  jmp 0x410693 */
    goto L_00410693;
L_00410622:; /* --- block --- */
    /* 00410622  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410624  call 0x408904 */
    PUSH32(0x410629u); sub_00408904(c);
    /* 00410629  jmp 0x410693 */
    goto L_00410693;
L_0041062b:; /* --- block --- */
    /* 0041062b  mov eax, dword ptr [ebp + 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0x10u));
    /* 0041062e  lea ecx, [eax + 0x1c] */
    c->ecx = (uint32_t)((c->eax+0x1cu));
    /* 00410631  push ecx */
    PUSH32(c->ecx);
    /* 00410632  push eax */
    PUSH32(c->eax);
    /* 00410633  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00410635  call 0x408a43 */
    PUSH32(0x41063au); sub_00408a43(c);
    /* 0041063a  jmp 0x410693 */
    goto L_00410693;
L_0041063c:; /* --- block --- */
    /* 0041063c  mov ecx, dword ptr [0x115cdc8] */
    c->ecx = (uint32_t)(MR32(0x115cdc8u));
    /* 00410642  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410644  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_00410646;
L_00410646:; /* --- block --- */
    /* 00410646  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410648  call dword ptr [eax + 0x10] */
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x41064bu); DISPATCH_CALL(c, _ct); }
    /* 0041064b  cmp eax, dword ptr [0xd3a744] */
    { uint32_t _a=c->eax,_b=MR32(0xd3a744u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 00410651  jne 0x410693 */
    if(CC_NE) goto L_00410693;
    goto L_00410653;
L_00410653:; /* --- block --- */
    /* 00410653  mov ecx, dword ptr [esi + 0xfc] */
    c->ecx = (uint32_t)(MR32(c->esi+0xfcu));
    /* 00410659  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041065b  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_0041065d;
L_0041065d:; /* --- block --- */
    /* 0041065d  push ebx */
    PUSH32(c->ebx);
    /* 0041065e  push ebx */
    PUSH32(c->ebx);
    /* 0041065f  call 0x877cbc */
    PUSH32(0x410664u); sub_00877cbc(c);
    /* 00410664  jmp 0x410693 */
    goto L_00410693;
L_0041065f:; /* --- block --- */
    /* 0041065f  call 0x877cbc */
    PUSH32(0x410664u); sub_00877cbc(c);
    /* 00410664  jmp 0x410693 */
    goto L_00410693;
L_00410666:; /* --- block --- */
    /* 00410666  mov ecx, dword ptr [0x115cdc8] */
    c->ecx = (uint32_t)(MR32(0x115cdc8u));
    /* 0041066c  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041066e  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_00410670;
L_00410670:; /* --- block --- */
    /* 00410670  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410672  call dword ptr [eax + 0x10] */
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x410675u); DISPATCH_CALL(c, _ct); }
    /* 00410675  cmp eax, dword ptr [0xd3a744] */
    { uint32_t _a=c->eax,_b=MR32(0xd3a744u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0041067b  jne 0x410693 */
    if(CC_NE) goto L_00410693;
    goto L_0041067d;
L_0041067d:; /* --- block --- */
    /* 0041067d  mov ecx, dword ptr [esi + 0xfc] */
    c->ecx = (uint32_t)(MR32(c->esi+0xfcu));
    /* 00410683  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410685  je 0x410693 */
    if(CC_E) goto L_00410693;
    goto L_00410687;
L_00410687:; /* --- block --- */
    /* 00410687  push ebx */
    PUSH32(c->ebx);
    /* 00410688  push 1 */
    PUSH32(0x1u);
    /* 0041068a  jmp 0x41065f */
    goto L_0041065f;
L_0041068c:; /* --- block --- */
    /* 0041068c  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0041068e  call 0x406e02 */
    PUSH32(0x410693u); sub_00406e02(c);
    /* 00410693  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410697  lea ecx, [ebp + 0xc] */
    c->ecx = (uint32_t)((c->ebp+0xcu));
    /* 0041069a  call 0x415de6 */
    PUSH32(0x41069fu); sub_00415de6(c);
    /* 0041069f  mov eax, dword ptr [esi + 0x8c] */
    c->eax = (uint32_t)(MR32(c->esi+0x8cu));
    /* 004106a5  cmp eax, dword ptr [esi + 0x90] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x90u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004106ab  jne 0x4106b9 */
    if(CC_NE) goto L_004106b9;
    goto L_004106ad;
L_00410693:; /* --- block --- */
    /* 00410693  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410697  lea ecx, [ebp + 0xc] */
    c->ecx = (uint32_t)((c->ebp+0xcu));
    /* 0041069a  call 0x415de6 */
    PUSH32(0x41069fu); sub_00415de6(c);
    /* 0041069f  mov eax, dword ptr [esi + 0x8c] */
    c->eax = (uint32_t)(MR32(c->esi+0x8cu));
    /* 004106a5  cmp eax, dword ptr [esi + 0x90] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x90u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004106ab  jne 0x4106b9 */
    if(CC_NE) goto L_004106b9;
    goto L_004106ad;
L_0041069f:; /* --- block --- */
    /* 0041069f  mov eax, dword ptr [esi + 0x8c] */
    c->eax = (uint32_t)(MR32(c->esi+0x8cu));
    /* 004106a5  cmp eax, dword ptr [esi + 0x90] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x90u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004106ab  jne 0x4106b9 */
    if(CC_NE) goto L_004106b9;
    goto L_004106ad;
L_004106ad:; /* --- block --- */
    /* 004106ad  mov byte ptr [esi + 0x98], 0 */
    MR8(c->esi+0x98u) = (0x0u);
    /* 004106b4  jmp 0x410897 */
    goto L_00410897;
L_004106b9:; /* --- block --- */
    /* 004106b9  cmp byte ptr [esi + 0x98], 0 */
    { uint32_t _a=MR8(c->esi+0x98u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004106c0  je 0x4106d0 */
    if(CC_E) goto L_004106d0;
    goto L_004106c2;
L_004106c2:; /* --- block --- */
    /* 004106c2  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004106c4  je 0x4106d0 */
    if(CC_E) goto L_004106d0;
    goto L_004106c6;
L_004106c6:; /* --- block --- */
    /* 004106c6  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 004106c9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004106cb  push 0 */
    PUSH32(0x0u);
    /* 004106cd  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x4106d0u); DISPATCH_CALL(c, _ct); }
    /* 004106d0  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 004106d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004106d5  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4106d8u); DISPATCH_CALL(c, _ct); }
    /* 004106d8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004106da  je 0x410897 */
    if(CC_E) goto L_00410897;
    goto L_004106e0;
L_004106d0:; /* --- block --- */
    /* 004106d0  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 004106d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004106d5  call dword ptr [eax + 0x34] */
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x4106d8u); DISPATCH_CALL(c, _ct); }
    /* 004106d8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004106da  je 0x410897 */
    if(CC_E) goto L_00410897;
    goto L_004106e0;
L_004106e0:; /* --- block --- */
    /* 004106e0  push eax */
    PUSH32(c->eax);
    /* 004106e1  call dword ptr [0x12b9b8c] */
    { uint32_t _ct = MR32(0x12b9b8cu); PUSH32(0x4106e7u); DISPATCH_CALL(c, _ct); }
    /* 004106e7  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004106e9  jne 0x410897 */
    if(CC_NE) goto L_00410897;
    goto L_004106ef;
L_004106ef:; /* --- block --- */
    /* 004106ef  push 0xd2901c */
    PUSH32(0xd2901cu);
    /* 004106f4  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004106f7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4106fdu); DISPATCH_CALL(c, _ct); }
    /* 004106fd  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 00410703  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410705  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 00410708  push edx */
    PUSH32(c->edx);
    /* 00410709  mov dword ptr [ebp - 4], 0x49 */
    MR32(c->ebp+0xfffffffcu) = (0x49u);
    /* 00410710  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x410713u); DISPATCH_CALL(c, _ct); }
    /* 00410713  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410717  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041071a  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0041071c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410722u); DISPATCH_CALL(c, _ct); }
    /* 00410722  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00410724  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410726  je 0x410897 */
    if(CC_E) goto L_00410897;
    goto L_0041072c;
L_0041072c:; /* --- block --- */
    /* 0041072c  mov eax, dword ptr [esi + 0x90] */
    c->eax = (uint32_t)(MR32(c->esi+0x90u));
    /* 00410732  push 0xd28f6c */
    PUSH32(0xd28f6cu);
    /* 00410737  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041073a  mov dword ptr [esi + 0x8c], eax */
    MR32(c->esi+0x8cu) = (c->eax);
    /* 00410740  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x410746u); DISPATCH_CALL(c, _ct); }
    /* 00410746  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 0041074c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041074e  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 00410751  push edx */
    PUSH32(c->edx);
    /* 00410752  mov dword ptr [ebp - 4], 0x4a */
    MR32(c->ebp+0xfffffffcu) = (0x4au);
    /* 00410759  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x41075cu); DISPATCH_CALL(c, _ct); }
    /* 0041075c  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410760  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 00410763  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410769u); DISPATCH_CALL(c, _ct); }
    /* 00410769  mov eax, dword ptr [esi + 0x90] */
    c->eax = (uint32_t)(MR32(c->esi+0x90u));
    /* 0041076f  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00410772  jne 0x4107e8 */
    if(CC_NE) goto L_004107e8;
    goto L_00410774;
L_00410774:; /* --- block --- */
    /* 00410774  cmp byte ptr [esi + 0x89], bl */
    { uint32_t _a=MR8(c->esi+0x89u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0041077a  je 0x41078a */
    if(CC_E) goto L_0041078a;
    goto L_0041077c;
L_0041077c:; /* --- block --- */
    /* 0041077c  push ebx */
    PUSH32(c->ebx);
    /* 0041077d  push eax */
    PUSH32(c->eax);
    /* 0041077e  push ebx */
    PUSH32(c->ebx);
    /* 0041077f  push 0x101d */
    PUSH32(0x101du);
    /* 00410784  call dword ptr [0x12b9b68] */
    { uint32_t _ct = MR32(0x12b9b68u); PUSH32(0x41078au); DISPATCH_CALL(c, _ct); }
    /* 0041078a  mov eax, dword ptr [0x117546c] */
    c->eax = (uint32_t)(MR32(0x117546cu));
    /* 0041078f  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410791  je 0x4107b9 */
    if(CC_E) goto L_004107b9;
    goto L_00410793;
L_0041078a:; /* --- block --- */
    /* 0041078a  mov eax, dword ptr [0x117546c] */
    c->eax = (uint32_t)(MR32(0x117546cu));
    /* 0041078f  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410791  je 0x4107b9 */
    if(CC_E) goto L_004107b9;
    goto L_00410793;
L_00410793:; /* --- block --- */
    /* 00410793  mov ecx, dword ptr [eax + 0x10] */
    c->ecx = (uint32_t)(MR32(c->eax+0x10u));
    /* 00410796  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00410798  je 0x4107b9 */
    if(CC_E) goto L_004107b9;
    goto L_0041079a;
L_0041079a:; /* --- block --- */
    /* 0041079a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041079c  call dword ptr [eax + 0x80] */
    { uint32_t _ct = MR32(c->eax+0x80u); PUSH32(0x4107a2u); DISPATCH_CALL(c, _ct); }
    /* 004107a2  mov edx, dword ptr [edi] */
    c->edx = (uint32_t)(MR32(c->edi));
    /* 004107a4  push eax */
    PUSH32(c->eax);
    /* 004107a5  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107a7  call dword ptr [edx + 0x3c] */
    { uint32_t _ct = MR32(c->edx+0x3cu); PUSH32(0x4107aau); DISPATCH_CALL(c, _ct); }
    /* 004107aa  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107ac  push ebx */
    PUSH32(c->ebx);
    /* 004107ad  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107af  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x4107b2u); DISPATCH_CALL(c, _ct); }
    /* 004107b2  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107b4  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107b6  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x4107b9u); DISPATCH_CALL(c, _ct); }
    /* 004107b9  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 004107bb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107bd  call dword ptr [ebx + 0x100] */
    { uint32_t _ct = MR32(c->ebx+0x100u); PUSH32(0x4107c3u); DISPATCH_CALL(c, _ct); }
    /* 004107c3  push eax */
    PUSH32(c->eax);
    /* 004107c4  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107c6  call dword ptr [ebx + 0x48] */
    { uint32_t _ct = MR32(c->ebx+0x48u); PUSH32(0x4107c9u); DISPATCH_CALL(c, _ct); }
    /* 004107c9  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107cb  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 004107ce  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 004107d0  mov dword ptr [ebp + 0x40], esp */
    MR32(c->ebp+0x40u) = (c->esp);
    /* 004107d3  push ecx */
    PUSH32(c->ecx);
    /* 004107d4  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107d6  call dword ptr [eax + 0x98] */
    { uint32_t _ct = MR32(c->eax+0x98u); PUSH32(0x4107dcu); DISPATCH_CALL(c, _ct); }
    /* 004107dc  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107de  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107e0  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x4107e3u); DISPATCH_CALL(c, _ct); }
    /* 004107e3  jmp 0x410897 */
    goto L_00410897;
L_004107b9:; /* --- block --- */
    /* 004107b9  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 004107bb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107bd  call dword ptr [ebx + 0x100] */
    { uint32_t _ct = MR32(c->ebx+0x100u); PUSH32(0x4107c3u); DISPATCH_CALL(c, _ct); }
    /* 004107c3  push eax */
    PUSH32(c->eax);
    /* 004107c4  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107c6  call dword ptr [ebx + 0x48] */
    { uint32_t _ct = MR32(c->ebx+0x48u); PUSH32(0x4107c9u); DISPATCH_CALL(c, _ct); }
    /* 004107c9  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107cb  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 004107ce  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 004107d0  mov dword ptr [ebp + 0x40], esp */
    MR32(c->ebp+0x40u) = (c->esp);
    /* 004107d3  push ecx */
    PUSH32(c->ecx);
    /* 004107d4  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107d6  call dword ptr [eax + 0x98] */
    { uint32_t _ct = MR32(c->eax+0x98u); PUSH32(0x4107dcu); DISPATCH_CALL(c, _ct); }
    /* 004107dc  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004107de  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004107e0  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x4107e3u); DISPATCH_CALL(c, _ct); }
    /* 004107e3  jmp 0x410897 */
    goto L_00410897;
L_004107e8:; /* --- block --- */
    /* 004107e8  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004107eb  jne 0x410897 */
    if(CC_NE) goto L_00410897;
    goto L_004107f1;
L_004107f1:; /* --- block --- */
    /* 004107f1  cmp byte ptr [esi + 0x89], 0 */
    { uint32_t _a=MR8(c->esi+0x89u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004107f8  je 0x410808 */
    if(CC_E) goto L_00410808;
    goto L_004107fa;
L_004107fa:; /* --- block --- */
    /* 004107fa  push ebx */
    PUSH32(c->ebx);
    /* 004107fb  push ebx */
    PUSH32(c->ebx);
    /* 004107fc  push ebx */
    PUSH32(c->ebx);
    /* 004107fd  push 0x101d */
    PUSH32(0x101du);
    /* 00410802  call dword ptr [0x12b9b68] */
    { uint32_t _ct = MR32(0x12b9b68u); PUSH32(0x410808u); DISPATCH_CALL(c, _ct); }
    /* 00410808  push 0xd262ee */
    PUSH32(0xd262eeu);
    /* 0041080d  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 00410810  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 00410814  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x41081au); DISPATCH_CALL(c, _ct); }
    /* 0041081a  push 0xd290dc */
    PUSH32(0xd290dcu);
    /* 0041081f  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 00410822  mov dword ptr [ebp - 4], 0x4e */
    MR32(c->ebp+0xfffffffcu) = (0x4eu);
    /* 00410829  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x41082fu); DISPATCH_CALL(c, _ct); }
    /* 0041082f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 00410835  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410837  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 0041083a  push edx */
    PUSH32(c->edx);
    /* 0041083b  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041083e  push edx */
    PUSH32(c->edx);
    /* 0041083f  mov byte ptr [ebp - 4], 0x4f */
    MR8(c->ebp+0xfffffffcu) = (0x4fu);
    /* 00410843  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x410846u); DISPATCH_CALL(c, _ct); }
    /* 00410846  cmp dword ptr [eax + 0x14], 0 */
    { uint32_t _a=MR32(c->eax+0x14u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041084a  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041084d  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 00410850  mov byte ptr [ebp - 4], 0x4e */
    MR8(c->ebp+0xfffffffcu) = (0x4eu);
    /* 00410854  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x41085au); DISPATCH_CALL(c, _ct); }
    /* 0041085a  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0041085e  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 00410861  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410867u); DISPATCH_CALL(c, _ct); }
    /* 00410867  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410869  je 0x41086f */
    if(CC_E) goto L_0041086f;
    goto L_0041086b;
L_00410808:; /* --- block --- */
    /* 00410808  push 0xd262ee */
    PUSH32(0xd262eeu);
    /* 0041080d  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 00410810  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 00410814  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x41081au); DISPATCH_CALL(c, _ct); }
    /* 0041081a  push 0xd290dc */
    PUSH32(0xd290dcu);
    /* 0041081f  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 00410822  mov dword ptr [ebp - 4], 0x4e */
    MR32(c->ebp+0xfffffffcu) = (0x4eu);
    /* 00410829  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x41082fu); DISPATCH_CALL(c, _ct); }
    /* 0041082f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 00410835  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410837  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 0041083a  push edx */
    PUSH32(c->edx);
    /* 0041083b  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041083e  push edx */
    PUSH32(c->edx);
    /* 0041083f  mov byte ptr [ebp - 4], 0x4f */
    MR8(c->ebp+0xfffffffcu) = (0x4fu);
    /* 00410843  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x410846u); DISPATCH_CALL(c, _ct); }
    /* 00410846  cmp dword ptr [eax + 0x14], 0 */
    { uint32_t _a=MR32(c->eax+0x14u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0041084a  lea ecx, [ebp - 0x58] */
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0041084d  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 00410850  mov byte ptr [ebp - 4], 0x4e */
    MR8(c->ebp+0xfffffffcu) = (0x4eu);
    /* 00410854  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x41085au); DISPATCH_CALL(c, _ct); }
    /* 0041085a  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0041085e  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 00410861  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410867u); DISPATCH_CALL(c, _ct); }
    /* 00410867  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410869  je 0x41086f */
    if(CC_E) goto L_0041086f;
    goto L_0041086b;
L_0041086b:; /* --- block --- */
    /* 0041086b  mov byte ptr [ebp + 0x4b], 1 */
    MR8(c->ebp+0x4bu) = (0x1u);
    /* 0041086f  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410871  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410873  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x410876u); DISPATCH_CALL(c, _ct); }
    /* 00410876  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410878  je 0x410887 */
    if(CC_E) goto L_00410887;
    goto L_0041087a;
L_0041086f:; /* --- block --- */
    /* 0041086f  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410871  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410873  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x410876u); DISPATCH_CALL(c, _ct); }
    /* 00410876  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410878  je 0x410887 */
    if(CC_E) goto L_00410887;
    goto L_0041087a;
L_0041087a:; /* --- block --- */
    /* 0041087a  cmp byte ptr [ebp + 0x4b], 0 */
    { uint32_t _a=MR8(c->ebp+0x4bu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0041087e  jne 0x410887 */
    if(CC_NE) goto L_00410887;
    goto L_00410880;
L_00410880:; /* --- block --- */
    /* 00410880  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410882  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410884  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x410887u); DISPATCH_CALL(c, _ct); }
    /* 00410887  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410889  push 1 */
    PUSH32(0x1u);
    /* 0041088b  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0041088d  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x410890u); DISPATCH_CALL(c, _ct); }
    /* 00410890  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410892  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410894  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410897u); DISPATCH_CALL(c, _ct); }
    /* 00410897  push 0xd287d4 */
    PUSH32(0xd287d4u);
    /* 0041089c  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041089f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4108a5u); DISPATCH_CALL(c, _ct); }
    /* 004108a5  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 004108ab  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004108ad  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108b0  push edx */
    PUSH32(c->edx);
    /* 004108b1  mov dword ptr [ebp - 4], 0x59 */
    MR32(c->ebp+0xfffffffcu) = (0x59u);
    /* 004108b8  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4108bbu); DISPATCH_CALL(c, _ct); }
    /* 004108bb  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004108bf  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108c2  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004108c4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4108cau); DISPATCH_CALL(c, _ct); }
    /* 004108ca  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004108cc  je 0x4108d5 */
    if(CC_E) goto L_004108d5;
    goto L_004108ce;
L_00410887:; /* --- block --- */
    /* 00410887  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410889  push 1 */
    PUSH32(0x1u);
    /* 0041088b  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0041088d  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x410890u); DISPATCH_CALL(c, _ct); }
    /* 00410890  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 00410892  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00410894  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x410897u); DISPATCH_CALL(c, _ct); }
    /* 00410897  push 0xd287d4 */
    PUSH32(0xd287d4u);
    /* 0041089c  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041089f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4108a5u); DISPATCH_CALL(c, _ct); }
    /* 004108a5  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 004108ab  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004108ad  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108b0  push edx */
    PUSH32(c->edx);
    /* 004108b1  mov dword ptr [ebp - 4], 0x59 */
    MR32(c->ebp+0xfffffffcu) = (0x59u);
    /* 004108b8  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4108bbu); DISPATCH_CALL(c, _ct); }
    /* 004108bb  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004108bf  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108c2  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004108c4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4108cau); DISPATCH_CALL(c, _ct); }
    /* 004108ca  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004108cc  je 0x4108d5 */
    if(CC_E) goto L_004108d5;
    goto L_004108ce;
L_00410897:; /* --- block --- */
    /* 00410897  push 0xd287d4 */
    PUSH32(0xd287d4u);
    /* 0041089c  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041089f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4108a5u); DISPATCH_CALL(c, _ct); }
    /* 004108a5  mov ecx, dword ptr [0x11df160] */
    c->ecx = (uint32_t)(MR32(0x11df160u));
    /* 004108ab  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004108ad  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108b0  push edx */
    PUSH32(c->edx);
    /* 004108b1  mov dword ptr [ebp - 4], 0x59 */
    MR32(c->ebp+0xfffffffcu) = (0x59u);
    /* 004108b8  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4108bbu); DISPATCH_CALL(c, _ct); }
    /* 004108bb  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004108bf  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108c2  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004108c4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4108cau); DISPATCH_CALL(c, _ct); }
    /* 004108ca  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004108cc  je 0x4108d5 */
    if(CC_E) goto L_004108d5;
    goto L_004108ce;
L_004108ce:; /* --- block --- */
    /* 004108ce  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 004108d0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004108d2  call dword ptr [eax + 0x48] */
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x4108d5u); DISPATCH_CALL(c, _ct); }
    /* 004108d5  push 0xd2871c */
    PUSH32(0xd2871cu);
    /* 004108da  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108dd  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 004108e1  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4108e7u); DISPATCH_CALL(c, _ct); }
    /* 004108e7  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 004108ed  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004108ef  lea edx, [ebp + 0x4b] */
    c->edx = (uint32_t)((c->ebp+0x4bu));
    /* 004108f2  push edx */
    PUSH32(c->edx);
    /* 004108f3  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108f6  push edx */
    PUSH32(c->edx);
    /* 004108f7  mov dword ptr [ebp - 4], 0x5a */
    MR32(c->ebp+0xfffffffcu) = (0x5au);
    /* 004108fe  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x410901u); DISPATCH_CALL(c, _ct); }
    /* 00410901  mov bl, byte ptr [eax] */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00410903  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410907  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041090a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410910u); DISPATCH_CALL(c, _ct); }
    /* 00410910  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410912  je 0x41092a */
    if(CC_E) goto L_0041092a;
    goto L_00410914;
L_004108d5:; /* --- block --- */
    /* 004108d5  push 0xd2871c */
    PUSH32(0xd2871cu);
    /* 004108da  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108dd  mov byte ptr [ebp + 0x4b], 0 */
    MR8(c->ebp+0x4bu) = (0x0u);
    /* 004108e1  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4108e7u); DISPATCH_CALL(c, _ct); }
    /* 004108e7  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 004108ed  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004108ef  lea edx, [ebp + 0x4b] */
    c->edx = (uint32_t)((c->ebp+0x4bu));
    /* 004108f2  push edx */
    PUSH32(c->edx);
    /* 004108f3  lea edx, [ebp - 0x38] */
    c->edx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004108f6  push edx */
    PUSH32(c->edx);
    /* 004108f7  mov dword ptr [ebp - 4], 0x5a */
    MR32(c->ebp+0xfffffffcu) = (0x5au);
    /* 004108fe  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x410901u); DISPATCH_CALL(c, _ct); }
    /* 00410901  mov bl, byte ptr [eax] */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00410903  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00410907  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0041090a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x410910u); DISPATCH_CALL(c, _ct); }
    /* 00410910  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410912  je 0x41092a */
    if(CC_E) goto L_0041092a;
    goto L_00410914;
L_00410914:; /* --- block --- */
    /* 00410914  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 0041091a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041091c  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x41091fu); DISPATCH_CALL(c, _ct); }
    /* 0041091f  mov ecx, dword ptr [0x11d99d4] */
    c->ecx = (uint32_t)(MR32(0x11d99d4u));
    /* 00410925  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410927  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x41092au); DISPATCH_CALL(c, _ct); }
    /* 0041092a  mov ecx, dword ptr [0x11df1c8] */
    c->ecx = (uint32_t)(MR32(0x11df1c8u));
    /* 00410930  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410932  je 0x410939 */
    if(CC_E) goto L_00410939;
    goto L_00410934;
L_0041092a:; /* --- block --- */
    /* 0041092a  mov ecx, dword ptr [0x11df1c8] */
    c->ecx = (uint32_t)(MR32(0x11df1c8u));
    /* 00410930  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410932  je 0x410939 */
    if(CC_E) goto L_00410939;
    goto L_00410934;
L_00410934:; /* --- block --- */
    /* 00410934  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410936  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x410939u); DISPATCH_CALL(c, _ct); }
    /* 00410939  mov ecx, dword ptr [esi + 0x20] */
    c->ecx = (uint32_t)(MR32(c->esi+0x20u));
    /* 0041093c  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0041093e  je 0x410947 */
    if(CC_E) goto L_00410947;
    goto L_00410940;
L_00410939:; /* --- block --- */
    /* 00410939  mov ecx, dword ptr [esi + 0x20] */
    c->ecx = (uint32_t)(MR32(c->esi+0x20u));
    /* 0041093c  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0041093e  je 0x410947 */
    if(CC_E) goto L_00410947;
    goto L_00410940;
L_00410940:; /* --- block --- */
    /* 00410940  push 0 */
    PUSH32(0x0u);
    /* 00410942  call 0x46f002 */
    PUSH32(0x410947u); sub_0046f002(c);
    /* 00410947  call 0x46659c */
    PUSH32(0x41094cu); sub_0046659c(c);
    /* 0041094c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041094e  je 0x4109e6 */
    if(CC_E) goto L_004109e6;
    goto L_00410954;
L_00410947:; /* --- block --- */
    /* 00410947  call 0x46659c */
    PUSH32(0x41094cu); sub_0046659c(c);
    /* 0041094c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041094e  je 0x4109e6 */
    if(CC_E) goto L_004109e6;
    goto L_00410954;
L_00410954:; /* --- block --- */
    /* 00410954  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0041095a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0041095c  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x41095fu); DISPATCH_CALL(c, _ct); }
    /* 0041095f  fsub qword ptr [ebp - 0x1c] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0xffffffe4u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 00410962  mov eax, dword ptr [0x115ca94] */
    c->eax = (uint32_t)(MR32(0x115ca94u));
    /* 00410967  fsubr qword ptr [0xd2b168] */
    { double _d=ST(0), _s=(MRF64(0xd2b168u)); ST(0)=x87_r2(_d,_s,_s - _d); }
    /* 0041096d  fsub dword ptr [eax] */
    { double _d=ST(0), _s=((double)MRF32(c->eax)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 0041096f  fstp qword ptr [ebp + 0x3c] */
    MRF64(c->ebp+0x3cu) = ST(0);
    FPOP();
    /* 00410972  fldz  */
    FPUSH(0.0);
    /* 00410974  fcomp qword ptr [ebp + 0x3c] */
    fcompare(c, ST(0), MRF64(c->ebp+0x3cu));
    FPOP();
    /* 00410977  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 00410979  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0041097c  jp 0x4109fc */
    if(CC_P) goto L_004109fc;
    goto L_0041097e;
L_0041097e:; /* --- block --- */
    /* 0041097e  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 00410984  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410986  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x410989u); DISPATCH_CALL(c, _ct); }
    /* 00410989  fstp qword ptr [ebp - 0x1c] */
    MRF64(c->ebp+0xffffffe4u) = ST(0);
    FPOP();
    /* 0041098c  fld qword ptr [ebp + 0x3c] */
    FPUSH(MRF64(c->ebp+0x3cu));
    /* 0041098f  mov edi, dword ptr [0x11df2c0] */
    c->edi = (uint32_t)(MR32(0x11df2c0u));
    /* 00410995  fmul qword ptr [0xd2b180] */
    { double _d=ST(0), _s=(MRF64(0xd2b180u)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0041099b  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 0041099d  call 0x8ae610 */
    PUSH32(0x4109a2u); sub_008ae610(c);
    /* 004109a2  push eax */
    PUSH32(c->eax);
    /* 004109a3  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004109a5  call dword ptr [ebx + 0x1c] */
    { uint32_t _ct = MR32(c->ebx+0x1cu); PUSH32(0x4109a8u); DISPATCH_CALL(c, _ct); }
    /* 004109a8  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 004109ae  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004109b0  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x4109b3u); DISPATCH_CALL(c, _ct); }
    /* 004109b3  fsub qword ptr [ebp - 0x1c] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0xffffffe4u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 004109b6  fldz  */
    FPUSH(0.0);
    /* 004109b8  fcom st(1) */
    fcompare(c, ST(0), ST(1));
    /* 004109ba  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 004109bc  test ah, 0x41 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x41u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004109bf  je 0x4109e0 */
    if(CC_E) goto L_004109e0;
    goto L_004109c1;
L_0041098c:; /* --- block --- */
    /* 0041098c  fld qword ptr [ebp + 0x3c] */
    FPUSH(MRF64(c->ebp+0x3cu));
    /* 0041098f  mov edi, dword ptr [0x11df2c0] */
    c->edi = (uint32_t)(MR32(0x11df2c0u));
    /* 00410995  fmul qword ptr [0xd2b180] */
    { double _d=ST(0), _s=(MRF64(0xd2b180u)); ST(0)=x87_r2(_d,_s,_d * _s); }
    /* 0041099b  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 0041099d  call 0x8ae610 */
    PUSH32(0x4109a2u); sub_008ae610(c);
    /* 004109a2  push eax */
    PUSH32(c->eax);
    /* 004109a3  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004109a5  call dword ptr [ebx + 0x1c] */
    { uint32_t _ct = MR32(c->ebx+0x1cu); PUSH32(0x4109a8u); DISPATCH_CALL(c, _ct); }
    /* 004109a8  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 004109ae  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004109b0  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x4109b3u); DISPATCH_CALL(c, _ct); }
    /* 004109b3  fsub qword ptr [ebp - 0x1c] */
    { double _d=ST(0), _s=(MRF64(c->ebp+0xffffffe4u)); ST(0)=x87_r2(_d,_s,_d - _s); }
    /* 004109b6  fldz  */
    FPUSH(0.0);
    /* 004109b8  fcom st(1) */
    fcompare(c, ST(0), ST(1));
    /* 004109ba  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 004109bc  test ah, 0x41 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x41u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004109bf  je 0x4109e0 */
    if(CC_E) goto L_004109e0;
    goto L_004109c1;
L_004109c1:; /* --- block --- */
    /* 004109c1  fld qword ptr [ebp + 0x3c] */
    FPUSH(MRF64(c->ebp+0x3cu));
    /* 004109c4  mov eax, dword ptr [0x115ca94] */
    c->eax = (uint32_t)(MR32(0x115ca94u));
    /* 004109c9  fsubrp st(2) */
    { double _d=ST(2), _s=ST(0); ST(2)=x87_r2(_d,_s,_s - _d); }
    FPOP();
    /* 004109cb  fld dword ptr [eax] */
    FPUSH((double)MRF32(c->eax));
    /* 004109cd  fsubp st(2) */
    { double _d=ST(2), _s=ST(0); ST(2)=x87_r2(_d,_s,_d - _s); }
    FPOP();
    /* 004109cf  fxch st(1) */
    { double _t=ST(0); ST(0)=ST(1); ST(1)=_t; }
    /* 004109d1  fstp qword ptr [ebp + 0x3c] */
    MRF64(c->ebp+0x3cu) = ST(0);
    FPOP();
    /* 004109d4  fcomp qword ptr [ebp + 0x3c] */
    fcompare(c, ST(0), MRF64(c->ebp+0x3cu));
    FPOP();
    /* 004109d7  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 004109d9  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004109dc  jnp 0x41098c */
    if(CC_NP) goto L_0041098c;
    goto L_004109de;
L_004109de:; /* --- block --- */
    /* 004109de  jmp 0x4109fc */
    goto L_004109fc;
L_004109e0:; /* --- block --- */
    /* 004109e0  fstp st(0) */
    ST(0) = ST(0);
    FPOP();
    /* 004109e2  fstp st(0) */
    ST(0) = ST(0);
    FPOP();
    /* 004109e4  jmp 0x4109fc */
    goto L_004109fc;
L_004109e6:; /* --- block --- */
    /* 004109e6  cmp byte ptr [esi + 0xa4], 0 */
    { uint32_t _a=MR8(c->esi+0xa4u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004109ed  je 0x4109fc */
    if(CC_E) goto L_004109fc;
    goto L_004109ef;
L_004109ef:; /* --- block --- */
    /* 004109ef  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 004109f5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004109f7  push 0 */
    PUSH32(0x0u);
    /* 004109f9  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x4109fcu); DISPATCH_CALL(c, _ct); }
    /* 004109fc  call dword ptr [0x12b9a00] */
    { uint32_t _ct = MR32(0x12b9a00u); PUSH32(0x410a02u); DISPATCH_CALL(c, _ct); }
    /* 00410a02  movzx eax, byte ptr [esi + 0x48] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->esi+0x48u)));
    /* 00410a06  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 00410a0c  push eax */
    PUSH32(c->eax);
    /* 00410a0d  push dword ptr [esi + 0x18] */
    PUSH32(MR32(c->esi+0x18u));
    /* 00410a10  call 0x46e2a4 */
    PUSH32(0x410a15u); sub_0046e2a4(c);
    /* 00410a15  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 00410a17  je 0x410a1d */
    if(CC_E) goto L_00410a1d;
    goto L_00410a19;
L_004109fc:; /* --- block --- */
    /* 004109fc  call dword ptr [0x12b9a00] */
    { uint32_t _ct = MR32(0x12b9a00u); PUSH32(0x410a02u); DISPATCH_CALL(c, _ct); }
    /* 00410a02  movzx eax, byte ptr [esi + 0x48] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->esi+0x48u)));
    /* 00410a06  mov ecx, dword ptr [esi + 0xf8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xf8u));
    /* 00410a0c  push eax */
    PUSH32(c->eax);
    /* 00410a0d  push dword ptr [esi + 0x18] */
    PUSH32(MR32(c->esi+0x18u));
    /* 00410a10  call 0x46e2a4 */
    PUSH32(0x410a15u); sub_0046e2a4(c);
    /* 00410a15  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 00410a17  je 0x410a1d */
    if(CC_E) goto L_00410a1d;
    goto L_00410a19;
L_00410a19:; /* --- block --- */
    /* 00410a19  mov byte ptr [esi + 0x48], 1 */
    MR8(c->esi+0x48u) = (0x1u);
    /* 00410a1d  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410a23  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410a25  je 0x410a52 */
    if(CC_E) goto L_00410a52;
    goto L_00410a27;
L_00410a1d:; /* --- block --- */
    /* 00410a1d  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410a23  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410a25  je 0x410a52 */
    if(CC_E) goto L_00410a52;
    goto L_00410a27;
L_00410a27:; /* --- block --- */
    /* 00410a27  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410a29  call dword ptr [eax + 0x12c] */
    { uint32_t _ct = MR32(c->eax+0x12cu); PUSH32(0x410a2fu); DISPATCH_CALL(c, _ct); }
    /* 00410a2f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00410a31  je 0x410a52 */
    if(CC_E) goto L_00410a52;
    goto L_00410a33;
L_00410a33:; /* --- block --- */
    /* 00410a33  call 0x8a70b0 */
    PUSH32(0x410a38u); sub_008a70b0(c);
    /* 00410a38  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 00410a3e  push dword ptr [0xd3a704] */
    PUSH32(MR32(0xd3a704u));
    /* 00410a44  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00410a46  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x410a49u); DISPATCH_CALL(c, _ct); }
    /* 00410a49  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00410a4b  je 0x410a52 */
    if(CC_E) goto L_00410a52;
    goto L_00410a4d;
L_00410a4d:; /* --- block --- */
    /* 00410a4d  call 0x8a7baf */
    PUSH32(0x410a52u); sub_008a7baf(c);
    /* 00410a52  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00410a54  cmp byte ptr [esi + 0x48], al */
    { uint32_t _a=MR8(c->esi+0x48u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 00410a57  sete al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 00410a5a  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00410a5d  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 00410a64  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00410a65  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 00410a66  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00410a67  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00410a68  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 00410a6b  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 00410a6d  call 0x8adf18 */
    PUSH32(0x410a72u); sub_008adf18(c);
    /* 00410a72  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 00410a75  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 00410a76  ret  */
    POP32(c->eip); return;
L_00410a52:; /* --- block --- */
    /* 00410a52  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00410a54  cmp byte ptr [esi + 0x48], al */
    { uint32_t _a=MR8(c->esi+0x48u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 00410a57  sete al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 00410a5a  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00410a5d  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 00410a64  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00410a65  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 00410a66  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00410a67  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00410a68  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 00410a6b  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 00410a6d  call 0x8adf18 */
    PUSH32(0x410a72u); sub_008adf18(c);
    /* 00410a72  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 00410a75  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 00410a76  ret  */
    POP32(c->eip); return;
L_00410a5a:; /* --- block --- */
    /* 00410a5a  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00410a5d  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 00410a64  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00410a65  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 00410a66  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00410a67  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00410a68  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 00410a6b  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 00410a6d  call 0x8adf18 */
    PUSH32(0x410a72u); sub_008adf18(c);
    /* 00410a72  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 00410a75  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 00410a76  ret  */
    POP32(c->eip); return;
}
