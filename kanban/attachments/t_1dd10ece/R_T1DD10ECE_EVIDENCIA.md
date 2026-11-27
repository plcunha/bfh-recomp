# t_1dd10ece — [Terrain+0x1b0] NÃO chega NULL: quem chega nulo é o `esi` do chamador

Card pai: t_7dd7c259 (`R_T7DD7C259_EVIDENCIA.md`).
Instrumento herdado: `/tmp/bfh-map1` (md5 `d6eca9f55ff2952a11da9d5022f6e4ee`, MAP11),
`pool_mapwrap.c`, `R_T7DD7C259_pair.sh`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (não tocado).

---

## 1. Resposta à pergunta do card (medida, não inferida)

**O campo `[Terrain+0x1b0]` está sadio do começo ao fim.** O que chega 0 em
`0x101239da` é o `esi` do chamador, que é destruído no meio do corpo de
`sub_701238c9`.

Prova direta (rodada **TER1**, `MAPBAL=1 TERRDBG=1`):

```
[this2] sub_70126b50 #0 ret=0x70053417 this=0x2a555050 HEAP/STACK [this]=0x703738c4
[terr]  sub_70126b50 #0 this=0x2a555050 [this]=0x703738c4 (Terrain) [this+0x1b0]=0x2a56db00
[reg]   sub_701238c9 #0 ENTRY this=0x2a555050 esp=0x05feeae4 esi=0x2a555050 edi=0x7036eaa8
[bal]   sub_7000aa4c #3835 ret=0x701239e5 ecx(this)=0x00000000 esp 0x05feea9c->0x05feea9c
[terr]  sub_701238c9 #0 this=0x2a555050 [this]=0x703738c4 (Terrain) [this+0x1b0] in=0x2a56db00 out=0x2a56db00
```

* `this` é o Terrain (vtable `0x703738c4`), o campo vale `0x2a56db00` **na
  entrada e na saída** da função.
* Mesmo assim a leitura de `0x101239da` (`mov ecx,[esi+0x1b0]`) entrega
  `ecx=0` (o wrapper de `sub_7000aa4c` mede `ecx(this)=0x00000000` no retorno
  `0x701239e5`).

Conclusão: `MR32(c->esi+0x1b0)` só pode dar 0 se **`esi` não for o Terrain**
naquele exato instante. O `__SEH_epilog` (o `call 0x702161c9` de
`0x101239e5`, que roda no fim) restaura `esi` do slot salvo, então a perda
fica **mascarada na saída** (é por isso que `[terr] ... out` mostra tudo
certo) e o valor errado só aparece *durante* o corpo.

## 2. Quem destrói o `esi` (sonda cirúrgica dentro do corpo liftado)

Sonda `terr_p(c, "<chamado>", esi_esperado)` inserida **dentro** de
`sub_701238c9_lifted` (shard_0002.c), depois de *cada* chamada do corpo
(rodada **TER2**, `MAPBAL=1 TERRDBG=1`):

```
[terr2] sub_702160f1 esi=0x2a556c60 [esi]=0x703738c4 [esi+0x1b0]=0x2a56f710
[terr2] sub_7019220a esi=0x2a556c60 ...
[terr2] sub_70004548 esi=0x2a556c60 ...
[terr2] dispatch     esi=0x2a556c60 ...   (ctor do std::string)
[terr2] sub_70005c81 esi=0x2a556c60 ...   (find no map)
[terr2] dispatch     esi=0x2a556c60 ...   (dtor do std::string)
[terr2] sub_70004052 esi=0x2a556c60 ...
[terr2] sub_70009ee9 esi=0x2a556c60 ...
[terr2] sub_70008fb2 esi=0x2a556c60 ...
[terr2] sub_70003521 esi=0x2a556c60 ...   (setter 1)
[terr2] sub_70003521 esi=0x2a556c60 ...   (setter 2)
[terr2] sub_701c00bd esi=0x3fff0000  <<< ESI MUDOU
[terr2] sub_70003521 esi=0x3fff0000  <<< ESI MUDOU
...
```

**Único culpado: `sub_701c00bd` (0x101c00bd).** Entra com `esi=Terrain` e
volta com `esi=0x3fff0000` = `1.99999988f` (constante de FP da moldura).
Com `esi=0x3fff0000`, `MR32(esi+0x1b0)` lê memória não commitada (o pager
serve zeros), `ecx=0`, e aí `sub_7000aa4c` faz `[0+8]=0`, `[0]=0`,
`call [0+0x10c]` = **`call 0`** → `guest eip=0`, `esp=0xfffffffd`,
SIGSEGV em `g_mem+0x100000000`.

### Por que `sub_701c00bd` perde o registrador

Medido (rodada TER4, wrapper `CSREG`):

```
[cs] sub_701c00bd #0 ret=0x701239cf esp 0x05feea98->0x05feeaa0 (delta +8, esperado +8)
     esi 2a551b20->3fff0000  edi 2a58d660->701c0175  ebx 00000000->630fff23
```

O delta de `esp` está **certo** (+8 = `ret` + o argumento): a função não
"desbalanceia" a pilha. Quem erra é o **par SEH**: `sub_701c00bd` usa
`__SEH_prolog` (0x702160f1, que faz `push ebx; push esi; push edi`) e
`__SEH_epilog` (0x702161c9, que faz `pop ecx; pop edi; pop edi; pop esi;
pop ebx`). Os `pop` leem slots deslocados/sobrescritos e o guest volta com
`esi`/`edi`/`ebx` trocados — a mesma classe que o card pai viu como
"rotação de um slot", mas aqui **não** é o `esp` do chamador: é o par do
runtime.

## 3. Correções implementadas e o que cada uma valeu

| knob | o que faz | medido |
|---|---|---|
| `CSREG=1` | restaura `esi/edi/ebx` no retorno de `sub_701c00bd` (contrato callee-saved do guest) | **fecha o caminho do Terrain**: `[terr2] sub_701c00bd esi=0x2a551b20` mantém o Terrain, o `mov ecx,[esi+0x1b0]` final pega o map real (`0x2a56a5d0`), `sub_701238c9` sai limpo e **não há `call 0` nesse caminho**. A rodada passa a morrer mais adiante, em outro ponto. |
| `SEHFIX2=1` | conserto **sem estado** do `__SEH_epilog`: o prolog empilha `cookie = [0x1043a3d8] ^ ebp`; o wrapper do epilog acha o cookie na pilha (`[esp+4+k]`, `k ∈ -8..+8`) e restaura de `[esp+8+k]=edi`, `[esp+12+k]=esi`, `[esp+16+k]=ebx` (ordem `push ebx; push esi; push edi`) | corrige a classe inteira, não um função (histograma de `k` no log) |
| `AA4NULL=1` | rede de segurança: `sub_7000aa4c` com `this` inválido vira no-op com log (em vez de `call [0+0x10c]` = `call 0`) | pegou a **outra** chamada nula do caminho: `ret=0x7012ca50 this=0x00000000 esi=0x3b480009` |
| `MAPBAL` | **neutralizado** (era um bug do instrumento) | medido: o corpo liftado de `sub_7000aa4c` termina em `pop esi; ret` → `POP32(c->eip); return`, ou seja **ele consome o endereço de retorno**: o delta natural de `esp` é **0**, não `+4`. O `+4` do MAPBAL empurrava o `esp` do chamador em cada uma das ~3837 chamadas. |

## 4. Resultado da rodada (critério de aceite: NÃO cumprido)

Duas rodadas completas com o binário `/tmp/bfh-ter6` (md5
`ca9ef6d3b526db5972b3549d39e34ab0`), `FORCEJOIN=1 FJAT=400 FJSRV=350
WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 TERRDBG=1 PRESSTOP=1 AA4NULL=1`:

| rodada | correções | presents | frames | faults | PNG | fim |
|---|---|---|---|---|---|---|
| TER7 | `CSREG=1` (+SEHFIX2 disponível) | **351** (congela em t≈163 s) | 349 (begin=348 end=348) | 376 | `f3a177d8cddae706bdef22ede7c9df42` | SIGSEGV, `guest eip=0 esp=0xfffffffd` |
| TER6 | só `SEHFIX2=1` | **351** (idem) | 349 | 390 | `f3a177d8…` | SIGSEGV igual |

* O `call 0` **do caminho do Terrain** desapareceu: com `CSREG=1` a sonda
  `[terr] sub_701238c9 … in=0x2a5653d0 out=0x2a5653d0  esi 2a54c920->2a54c920`
  mostra o corpo inteiro com o Terrain intacto e o `sub_7000aa4c` final
  recebendo o map real (não há mais `ecx=0` no retorno `0x701239e5`).
* **Mas a rodada não passa de 351 presents**, e o ponto de parada é o *mesmo*
  com e sem a correção: `frames` trava em 349 (`begin=348`, `end=348`) e o
  `eip` amostrado pelo heartbeat anda por endereços **do exe**
  (`0x00933804`, `0x009422b6`, `0x00499374`, `0x00499374`), não mais dentro de
  `sub_701238c9`. Depois de ~40 s nesse estado morre em outro `call 0`
  (`eip=0`, `esp=0xfffffffd`), que o `AA4NULL` não cobre (não passa por
  `sub_7000aa4c`).
* Ou seja: **o `call 0` do Terrain era sintoma, não a causa do muro de 351.**
  O muro é o frame 349 que nunca fecha (o front/render fica andando no exe) —
  é o próximo card, não este.

## 5. Instrumento (novo)

`pool_mapwrap.c` (md5 a preencher) — knobs acrescentados por este card:

* `TERRDBG=1` — `sub_70126b50`: `this`, `[this]`, `[this+0x1b0]` na entrada do
  método; `sub_701238c9`: campo e `esi` na entrada **e** na saída;
  `sub_7000aa4c`: `esi`, `[esi]`, `[esi+0x1b0]` quando o `this` é inválido.
* `terr_p()` — sonda inserida no corpo liftado de `sub_701238c9_lifted`
  (shard_0002.c) depois de cada chamada; é ela que nomeia `sub_701c00bd`.
* `CSREG=1` — restaura callee-saved no retorno de `sub_701c00bd`.
* `SEHFIX2=1` / `SEH2DBG=1` — conserto sem estado do `__SEH_epilog` + histograma.
* `AA4NULL=1` — no-op com log para `sub_7000aa4c` com `this` nulo.

Renomes **só na definição** (a armadilha do `objcopy --redefine-sym` segue
valendo): `shard_0002 sub_701238c9`, `shard_0001 sub_701c00bd`,
`shard_0015 sub_702160f1` (backups `.terr_bak`/`.defpristine`).
