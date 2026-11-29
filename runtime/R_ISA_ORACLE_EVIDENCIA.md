# R_ISA_ORACLE — oráculo diferencial de ISA (x86-32 real vs C lifted)

Card: `t_f77d0719`. Ferramenta: `tools/isa_oracle/` (neste repo), resultados em
`tools/isa_oracle/results/`, corpus em `tools/isa_oracle/corpus/cases.jsonl`.

## O que é

Os mesmos bytes de instrução executados duas vezes e comparados:

* **oráculo** — CPU x86-32 real desta VPS (`gcc -m32 -O0`, página RWX, estado de
  registradores/flags/memória controlado, `call *g_code; ret`);
* **guest** — o C que o NOSSO lifter (`recomp/lift/lift.py::FnGen`) gera para os mesmos
  bytes, compilado `gcc -O1` contra `recomp/lift/runtime/rt.h` + `rt.c`.

Comparado por caso: `eax ecx edx ebx ebp esi` + `CF PF ZF SF OF` + 128 bytes em
`0x00A00000`. `esp`/`edi` ficam fora (edi é a base da memória, igual dos dois lados;
esp é a pilha do host no oráculo e um buffer guest no lifted).

Adaptado de `nfsu2-web/tools/fuzzisa.py` (macOS: `clang -arch x86_64`/`otool`/Rosetta)
para Linux/x86-32: `gcc -m32`, `objcopy`, `nm`, execução nativa.

## Resultado medido (2000 casos, seed 12345)

Depois do fix do card `t_b2253d7c`:

```
$ cd tools/isa_oracle && ./run.sh
generated 2000 · executed on both sides 1979 · not liftable 16 · faulted (real CPU) 5
mismatches 6 — uma classe (AF/D2), causa-raiz verificada
classes básicas (arith/logic/shift/mov/mul/div/lea/setcc/push-pop/movzx/x87): 0 mismatch
shld/shrd (count 0, 1, 31) · xadd · cmpxchg: 0 mismatch
gate: PASS
```

Baseline antes do fix (card `t_f77d0719`): 1948 executados, 47 não liftáveis, 29 mismatches
em 3 classes. Os 23 mismatches de `shld/shrd` e os 19+12 casos não liftáveis de
`xadd`/`cmpxchg` saíram com o fix abaixo.

143 templates: `add/sub/adc/sbb/and/or/xor/cmp/test` (r32·m32·r32,m32·imm32·imm8·r16·r8·m8),
`inc/dec/neg/not`, `shl/shr/sar/rol/ror/rcl/rcr`, `shld/shrd` (+ count 0 e count 1),
`imul/mul/div/idiv`, `cdq/cwde/cbw`, `movzx/movsx`, `mov/xchg/bswap/lea`,
`push/pop/pushfd/popfd/lahf/sahf`, `setcc` (16 cc), `cmovcc`, `bt*/bsf/bsr`, `xadd`,
`cmpxchg`, e x87 (`fadds…fdivrs`, `faddp…fdivp`, `fabs/fchs/fsqrt/frndint`,
`fldcw`+`fistp` nos 4 modos de arredondamento, `fildl`, `fxch/fcom`, `fld st(i)`,
formas double, e as ops de precisão excessiva).

Cada caso recebe `pushfl; popfl` no fim antes de ser montado **e** liftado. Sem isso o
lifter decide corretamente que as flags estão mortas no fim do fragmento e elide o
cálculo delas — medido aqui, isso sozinho tornava a comparação de flags vazia.

## Defeitos encontrados no NOSSO código (com evidência)

**D1 — `rt_shld`/`rt_shrd` não escrevem `PF` (nem `OF` com count 1). CORRIGIDO em `t_b2253d7c`.**
`runtime/rt.c` setava só `cf/zf/sf`. Agora `PF = PARITY((uint8_t)r)` e, quando `n == 1`,
`OF = MSB(d) ^ MSB(r)` (para SHRD é o mesmo par que o x86 documenta como `bit31 ^ bit30`
do resultado: `bit31(r)=s[0]`, `bit30(r)=d[31]`). Para os outros counts `OF` é indefinido e
fica intocado; `n == 0` continua barrado pelo `if (n)` do lifter (dest e flags intactos).
Antes do fix: `shrdl $15,%ebx,%edx` → real `PF=1`, nosso `0`; `shrdl $1,%esi,%esi` →
real `OF=1`, nosso `0`. 9 casos + 14 casos no corpus, hoje 0 mismatch.
Os 9 sites de `shld/shrd` nos lifts atuais (`0x8ae5ea`, `0x8ae98a`, `0x8c236a`,
`0x8c237c`, `0x8c238c`, `0x8c2449`, `0x8c245e`, `0x8c2473` no exe e `0x1002a40a` no
RendDX9) têm `shl/shr/sar/or` imediatamente depois, que recalculam ZF/SF/PF/CF/OF. O
defeito **não** explica falha medida hoje — mas mordia o primeiro `shld/shrd` seguido de
`jp/jnp`/`pushfd` em módulo novo. O template saiu do `KNOWN`: reincidência agora falha o gate.

**D2 — falta `af` no struct da CPU.** `rt.h` modela `cf zf sf of pf df`. Consequência: a
palavra que o `pushfd` materializa não tem o bit 4 (medido: real `0x855`, nosso `0x845`),
`lahf` não produz e `sahf` não consome AF — e, como o bit muda o byte que um `andl $0x8d5`
seguinte examina, `PF` diverge por consequência. Por isso AF sai do mask de comparação
(`F_MODELED`) e existe o template `pushf/popf mask AF` (`andl $0x8c5`) que TEM que bater
100% para provar que o resto da palavra está exato. Nenhum site atual lê o bit 4. Os 8 `pushfd` dos lifts são `0x8aecce`, `0x8af129`,
`0x8af134` (exe), `0x10216b70`, `0x10216ca7`, `0x10216cb2` (RendDX9), `0x10005496`
(MemoryDll) e `0x1000c2ef` (PCRegExp): seis gravam a palavra direto num registro de
contexto SEH (`[0x11fc600]`, `[0x1046abe8]`, `[0x1015db78]`, `[0x100148d8]`) e o par
`0x8af129/0x8af134` é o idioma do bit-ID do CPUID, onde AF é igual nas duas palavras e
cancela na subtração.

**D3 — `xadd`/`cmpxchg` com operandos registrador era liftado como RMW atômico no endereço 0.
CORRIGIDO em `t_b2253d7c`.** O emitter emitia `_InterlockedExchangeAdd`/
`_InterlockedCompareExchange((...,)(uintptr_t)(0u), …)` independente do tipo de operando, então
gravava a página nula e restaurava o registrador errado. Agora a forma registrador é operação de
registrador pura:

* `cmpxchg r, r` — compara com o acumulador (`AL/AX/EAX` por tamanho), troca condicional; flags
  de `cmp acc, old`; `ZF=1` → dest = src, senão acc = old dest.
* `xadd r, r` — `src = old dest`, `dest = old dest + src`. **Detalhe medido**: quando os dois
  operandos são o MESMO registrador (`xaddl %ebp,%ebp`) o x86-32 real deixa `dest + dest`, ou seja
  o store do destino é o que sobrevive — por isso o emitter grava a origem primeiro e o destino
  por último. (A primeira versão gravava na ordem inversa e o oráculo pegou 5 casos:
  `#5 'xaddl %ebp, %ebp' ebp real 1d594510 != nosso 8eaca288`.)

Só destino em memória usa o intrínseco atômico (mesmo alcance de antes: 32 bits). Não existe site
de `xadd`/`cmpxchg` nos lifts atuais, então o defeito era latente; os 19+12 casos do corpus agora
executam e comparam (0 mismatch). O harness não classifica mais "intrínseco interlocked com
operandos só-registrador" como não liftável — uma regressão do emitter vira mismatch comum e
falha o gate.

## Não liftável (fallback honesto — nunca contado como passe)

| classe | motivo | casos |
|---|---|---|
| `cmovcc` | `FnGen.lift()` não tem caso `cmov` → `rt_unimpl` | 16 |

As linhas de `xadd`/`cmpxchg` registrador saíram: essas formas liftam e batem agora.

`fcmov*` **não** está nessa lista: a imagem já mostra `fcmovb/fcmovnb` baixado inline
(`if (!CF) { F2 = F1; }`).

## Fix aplicado (card `t_b2253d7c`)

```
recomp/lift/runtime/rt.c   rt_shld/rt_shrd: + PF do resultado, + OF quando count == 1
recomp/lift/lift.py        xadd/cmpxchg: forma registrador sem intrínseco atômico
                           (o caminho de memória continua com _Interlocked*)
tools/isa_oracle/fuzzisa32.py  KNOWN perde 'shld/shrd' e 'shld/shrd count 1';
                           o fallback "interlocked com operandos só-registrador = não liftável" saiu
tools/isa_oracle/run.sh    só a rodada de gate escreve corpus/ e results/ (ad hoc não encolhe o corpus)
```

`recomp/lift/` não é versionado neste snapshot (só `runtime/` flattened); o diff exato dos dois
arquivos está em `tools/isa_oracle/fix_t_b2253d7c.patch` (aplicado e re-verificado com `patch -p1`
sobre uma cópia pré-fix) e os dois arquivos corrigidos estão anexados ao card.

Gate depois do fix:

```
$ ./run.sh test     -> REGRESSION: PASS (12 casos, os dois lados idênticos ao baseline)
$ ./run.sh          -> gate: PASS · 2000 gerados, 1979 executados nos dois lados,
                       16 não liftáveis (só cmov), 5 fault, 6 mismatches (só o gap de AF)
                       corpus/cases.jsonl byte-idêntico ao commitado (nenhum drift)
```

Prova extra de que o fix não quebra os lifts existentes: `clang-16 -c -m32` dos dois arquivos
gerados que usam `rt_shld` (`lift/gen-exe-C/fn_008c0000.c`, `fn_008a8000.c`) continua OK — só o
corpo das funções mudou, a assinatura `rt_shld(CPU*,uint32_t,uint32_t,uint32_t)` não.

## Reprodutibilidade

```
cd tools/isa_oracle
./run.sh              # gate: 2000 casos, seed 12345 -> corpus/ results/ (exit 0 = PASS)
./run.sh test         # regressão: 12 casos fixos vs tests/expected.{oracle,guest}.txt
./run.sh 400 4242     # ad hoc
ISA_ONLY='shld' ./run.sh 100 7
```

`./run.sh` só sai 0 com ≥1000 casos executados nos dois lados e todo mismatch dentro da
tolerância documentada de `KNOWN` (bit exato por registrador, flags exatas por template).
Qualquer coisa fora disso falha como defeito novo. O corpus carrega os bytes montados e o
harness aborta com `corpus drift` se o assembler mudar de resultado.
