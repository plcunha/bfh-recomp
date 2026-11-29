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

```
$ cd tools/isa_oracle && ./run.sh
generated 2000 · executed on both sides 1948 · not liftable 47 · faulted (real CPU) 5
mismatches 29 — todas em 3 classes, todas com causa-raiz verificada
classes básicas (arith/logic/shift/mov/mul/div/lea/setcc/push-pop/movzx/x87): 0 mismatch
gate: PASS
```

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

**D1 — `rt_shld`/`rt_shrd` não escrevem `PF` (nem `OF` com count 1).**
`runtime/rt.c` seta só `cf/zf/sf`. Medido: `shrdl $15,%ebx,%edx` → real `PF=1`, nosso `0`;
`shrdl $1,%esi,%esi` → real `OF=1`, nosso `0`. 9 casos + 14 casos no corpus.
Os 9 sites de `shld/shrd` nos lifts atuais (`0x8ae5ea`, `0x8ae98a`, `0x8c236a`,
`0x8c237c`, `0x8c238c`, `0x8c2449`, `0x8c245e`, `0x8c2473` no exe e `0x1002a40a` no
RendDX9) têm `shl/shr/sar/or` imediatamente depois, que recalculam ZF/SF/PF/CF/OF. O
defeito **não** explica falha medida hoje — mas morde o primeiro `shld/shrd` seguido de
`jp/jnp`/`pushfd` em módulo novo.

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

**D3 — `xadd` com operandos registrador é liftado como RMW atômico no endereço 0.**
O emitter emite `_InterlockedExchangeAdd((volatile long*)(uintptr_t)(0u), …)`
independente do tipo de operando. Reportado como *não liftável* (com esse motivo),
nunca contado como passe. Não existe site de `xadd`/`cmpxchg` nos lifts atuais.

## Não liftável (fallback honesto — nunca contado como passe)

| classe | motivo | casos |
|---|---|---|
| `cmovcc` | `FnGen.lift()` não tem caso `cmov` → `rt_unimpl` | 16 |
| `xadd` (registrador) | D3 | 19 |
| `cmpxchg` (registrador) | `rt_unimpl: cmpxchg form` | 12 |

`fcmov*` **não** está nessa lista: a imagem já mostra `fcmovb/fcmovnb` baixado inline
(`if (!CF) { F2 = F1; }`).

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
