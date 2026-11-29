# ISA differential oracle — real x86-32 vs our lifted C

The verification gap this closes: every other measurement in this repo proves
*that* something renders / boots / is called. None of them proves that the C our
lifter emits for an instruction means the same thing as the instruction.

This harness takes **one sequence of instruction bytes** and runs it twice:

| side | what | how |
|------|------|-----|
| oracle | the real x86-32 CPU of this VPS | `gcc -m32 -O0` builds a runner; the bytes are copied into an RWX page and called with a fully controlled register/flag/memory state |
| guest | our lifted C | `recomp/lift/lift.py::FnGen` turns the same bytes into a C function; `gcc -O1 -m64` builds it against `recomp/lift/runtime/rt.h` + `rt.c` |

Compared per case: `eax ecx edx ebx ebp esi` + `CF PF ZF SF OF` + the 128 bytes of
guest memory at `0x00A00000`. `esp`/`edi` are excluded: `edi` is the memory base
(same value on both sides) and `esp` is the host stack on the oracle side, a guest
buffer on the lifted side — no instruction in the corpus observes either.

Adapted from `nfsu2-web/tools/fuzzisa.py` (macOS: `clang -arch x86_64`, `otool`,
Rosetta). Here: `gcc -m32`, `objcopy`, `nm`, native execution. 32-bit mode means no
REX byte and no `r8+`, so the same bytes mean the same thing in both worlds.

## Run

```bash
./run.sh                 # gate run: 2000 cases, seed 12345 -> corpus/ results/
./run.sh test            # regression: the 12 stored cases vs tests/expected.*.txt
./run.sh 400 4242        # ad hoc: 400 cases with that seed (corpus/ is NOT touched)
ISA_ONLY='shld' ./run.sh 100 7     # only templates whose name matches
```

Only the gate run writes `corpus/cases.jsonl` and `results/`; an ad-hoc run leaves its detail in
`out/run_<seed>/` so a filtered run can never shrink the stored corpus.

`./run.sh` exits 0 only when ≥ `ISA_MIN_CHECKED` (default 1000) cases were executed
**on both sides** and every mismatch is a documented gap whose root cause is verified
by the tolerance in `KNOWN` (see below). Anything outside that tolerance fails as a
new defect. Not-liftable classes are listed with the reason and are never counted as
passed.

## What it covers

143 templates over the classes that matter in this project:

* `add/sub/adc/sbb/and/or/xor/cmp/test` — r32,r32 · m32,r32 · r32,m32 · imm32 · imm8 · r16 · r8 · m8
* `inc/dec/neg/not`, `shl/shr/sar/rol/ror/rcl/rcr` (imm, cl, r8, r16), `shld/shrd` (+ count 0 and count 1)
* `imul` (r,r · imm,r,r · m,r · edx:eax), `mul`, `div`/`idiv` (32, 16, 8), `cdq/cwde/cbw`
* `movzx/movsx` (m8, m16, reg), `mov`, `xchg`, `bswap`, `lea` (based/indexed/scale/disp32)
* `push/pop` (reg, mem, imm), `pushfd/popfd`, `lahf/sahf`
* `setcc` (16 conditions), `cmovcc`, `bt/bts/btr/btc`, `bsf/bsr`, `xadd`, `cmpxchg`
* x87: `fadds/fsubs/fmuls/fdivs/fsubrs/fdivrs`, `faddp…fdivp`, `fabs/fchs/fsqrt/frndint`,
  `fldcw`+`fistp` under all four rounding controls, `fildl/fstps`, `fxch/fcom`, `fld st(i)`,
  `fst/fxch st(i)`, double forms, and the excess-precision ops (`fsin/fcos/fptan/f2xm1/fyl2x`)

Every case body gets `pushfl; popfl` appended before it is both assembled and lifted.
Without it the lifter's flag liveness correctly decides the flags are dead at the end
of the fragment and elides their computation — measured here, that alone made the whole
flag comparison vacuous.

## Result (seed 12345, 2000 cases)

```
generated 2000 · executed on both sides 1979 · not liftable 16 · faulted (real CPU) 5
mismatches 6, all in 1 class, with a verified root cause (the AF gap below)
basic classes (arith/logic/shift/mov/mul/div/lea/setcc/push-pop/movzx/x87): 0 mismatch
shld/shrd (count 1, 31 and 0), xadd and cmpxchg register forms: 0 mismatch
```

D1 (`rt_shld`/`rt_shrd` flags) and D3 (`xadd`/`cmpxchg` register form) were fixed by card
`t_b2253d7c`; only the AF gap (D2, an owner design decision) remains documented.

`results/summary.tsv` has the per-class counts, `results/results.txt` every mismatch
with input state and diverging registers, `corpus/cases.jsonl` the corpus itself.

## Gaps this found in our own runtime/lifter

**D1 — `rt_shld`/`rt_shrd` never write `PF` (and never write `OF` for count 1). FIXED.**
`shld/shrd` now set `PF` from the low byte of the result and set `OF` when `count == 1`
(`MSB(dest) ^ MSB(result)`, which for SHRD is the same pair x86 documents as
`bit31 ^ bit30` of the result). For any other count `OF` is undefined and left untouched.
Before the fix: `shrdl $15,%ebx,%edx` → real `PF=1`, ours `0`; `shrdl $1,%esi,%esi` →
real `OF=1`, ours `0`. 9 sites in the current lifts use `shld/shrd`:
`0x8ae5ea`, `0x8ae98a` (exe), `0x8c236a`, `0x8c237c`, `0x8c238c`, `0x8c2449`, `0x8c245e`,
`0x8c2473` (exe, the `0x8c2…` block) and `0x1002a40a` (RendDX9). **In every one of them
the very next instruction is `shl/shr/sar/or`, which recomputes ZF/SF/PF/CF/OF** — so the
defect never explained a measured failure; it would have bitten the first `shld`/`shrd`
followed by `jp/jnp` (or `pushfd`) in any new/re-lifted module. The `KNOWN` tolerance for
this class is gone: any recurrence is now an unexplained mismatch and fails the gate.

**D2 — the CPU struct has no `af` field, so `AF` is neither produced nor consumed.**
`rt.h` models `cf zf sf of pf df` only. Consequence: the flag word that `pushfd`
materializes lacks bit 4 (measured: real `0x855`, ours `0x845`), `lahf` does not
produce it, `sahf` does not consume it — and because the missing bit changes the byte
that a following `andl $0x8d5` examines, `PF` cascades as a *derived* difference.
`AF` is therefore excluded from the comparison mask (`F_MODELED`) everywhere, and the
oracle keeps one template (`pushf/popf mask AF`, `andl $0x8c5`) that must match 100% to
prove the rest of the flag word is exact.

Sites that could read the bit: none. The eight `pushfd` sites in the current lifts are
`0x8aecce`, `0x8af129`, `0x8af134` (exe), `0x10216b70`, `0x10216ca7`, `0x10216cb2`
(RendDX9), `0x10005496` (MemoryDll), `0x1000c2ef` (PCRegExp). Six of them store the word
straight into an SEH context record (`[0x11fc600]`, `[0x1046abe8]`, `[0x1015db78]`,
`[0x100148d8]`) where nothing inspects bit 4; the exe pair at `0x8af129/0x8af134` is the
CPUID ID-bit idiom (`xor eax,0x200000`, `push/popfd`, compare the two words) and the AF
bit is identical in both words, so it cancels.

**D3 — `xadd`/`cmpxchg` with register operands were lifted as an interlocked RMW on address 0. FIXED.**
`lift.py` routed both through `_InterlockedExchangeAdd`/`_InterlockedCompareExchange` regardless
of the operand kind, so the lifted code wrote the null page instead of the register and then
restored it. The register form is now a plain register operation (`cmpxchg`: compare against the
accumulator, conditional swap; `xadd`: `dest += src`, `src = old dest`), and only a memory
destination reaches the interlocked path (`xadd m32`, still lifted with the atomic intrinsic,
same 32-bit reach as before).

Measured detail that the emitter has to respect: with **both operands naming one register**
(`xaddl %ebp,%ebp`) the real x86-32 result is `dest + dest`, i.e. the destination store is the
one that survives. The register form therefore writes the source first and the destination last.

No `xadd`/`cmpxchg` site exists in the current lifts, so the defect was latent; both templates
are now executed and compared (19 + 12 cases, 0 mismatch) instead of being reported as
not liftable.

## Not liftable (honest fallback, never counted as passed)

| class | reason | cases |
|-------|--------|-------|
| `cmovcc` | `FnGen.lift()` has no `cmov` case → `rt_unimpl` | 16 |

The previous `xadd`/`cmpxchg` register-form rows are gone: those forms lift and match now. The
harness no longer special-cases "interlocked intrinsic + register-only operands" as *not
liftable* — a regression of that emitter bug now shows up as an ordinary mismatch and fails the
gate instead of being silently reclassified.

`fcmov*` is *not* in this list: the lifted image shows `fcmovb/fcmovnb` already lowered
inline (`if (!CF) { F2 = F1; }`).

## Flag masking — what the ISA leaves undefined

Masked out per class, because real hardware leaves them undefined and our value cannot
be "wrong": `OF|AF` on shifts/rotates, `SF|ZF|AF|PF` on 2-operand `imul`, all six on
`div/idiv`, `mul`, `shl`-family overflow, `bt*`, `bsf/bsr`, `xadd`, `cmpxchg`.
`AF` is masked everywhere (D2).

## Notes / limits

* x87 is modelled as `double`, not 80-bit. No mismatch appeared on `fadds…fdivrs`,
  `fistp` under four RC modes, `fld st(i)` or the double forms; the ops whose *whole
  point* is excess precision (`fsin/fcos/fptan/f2xm1/fyl2x`) compare registers and flags
  only — their memory result is excluded by `skipmem`, and that is stated per template.
* Cases that fault on the **real** CPU (divide error, unmapped access) are skipped by a
  `siglongjmp` handler on the oracle side and by the same mechanism on the guest side;
  they are counted as `faulted`, never as passes.
* The guest driver and the lifted bodies are compiled as **separate translation units**
  on purpose: with both in one file, `gcc -O1` folded the driver's loads of the CPU
  struct into the body's stores and the compared state came back scrambled (measured:
  `addl %ecx,%ebp` read `ebp` unchanged). Keep them separate.

## Files

```
fuzzisa32.py            templates, assemble (gcc -m32 + objcopy/nm), lift, oracle, guest, compare, gate
run.sh                  gate / regression / ad-hoc entry points
corpus/cases.jsonl      the corpus (2000 cases, self-contained: asm + initial state + masks)
results/                per-run log, mismatch detail, per-class summary
tests/regressions.jsonl 12 cases, one per basic class
tests/expected.*.txt    stored oracle and guest output for those 12 (regression baseline)
out/                    scratch build dir per run (oracle32, guest, guest.c, fuzz.s …)
```
