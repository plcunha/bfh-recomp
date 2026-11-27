# t_f3f2907e — conserto do relógio do guest (vclock_tick no swap chain + host_us sem tick)

Binário desta série: **`/tmp/bfh-clk`** (build incremental, `OUT=/tmp/bfh-clk`, objetos `/tmp/bfhrt4`;
só `win32.c` e `com.c` recompilaram). Referência intacta: `/tmp/bfh-ivx` (t_7b321ef6).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` **INTACTO** (conferido antes e depois).
1 writer (`flock /tmp/bfh_run.lock`), `SWFTICK=1` em todas as rodadas, nenhum `module_watch` novo
(`MODW_MAX=16` intacto). Script: `/tmp/run_clk.sh` (base `/tmp/run_ivx.sh` deste card, com `DTTRACE=1`).

---

## 0. Resultado em uma linha

**Consertado e medido sem `DTFIX`**: o login percorre `flowstate 1→…→100`, imprime
`### TEXT IS Done!` em `adv=25` e o filme passa para `CharacterSelection` em `adv≈502`, com
`fire = svc = adv` em todos os checkpoints (`fire=2998` em `svc=3000`). Causa: `vclock_tick()`
**só** existia no handler de `Present` do **device** (`com.c:5308`), e o BFH apresenta por
`IDirect3DSwapChain9::Present` — caminho que nunca chamava o tick. Resultado medido antes:
`base=0`, `real_base=0`, `dt≈1e-5 s` e `host_qpc=1,23 s` depois de ~77 s reais.

---

## 1. Quem deveria chamar `vclock_tick()` e por que o front end não passava por lá

`win32.c` tem **um único** chamador de `vclock_tick()` fora dos knobs: `com.c:5308`, dentro do
ramo `else if (MID(Present))` do dispatcher do **IDirect3DDevice9**. Mas o mesmo `com.c` tem um
segundo handler de `Present`, no ramo `iface == IF_SWAPCHAIN` (`com.c:6686`), com o comentário já
escrito de uma série anterior:

> `CARD D: this is the frame boundary the BFH renderer actually uses (IDirect3DSwapChain9::Present
> from CreateAdditionalSwapChain -- measured: 7 200 presents, device Present is never called).`

Ou seja: o caminho real de apresentação **já tinha** o tick do *game clock* (`com_frame_tick()`,
card F4) mas **não** o tick do *relógio virtual do harness*. Medições desta série confirmam:

* log de apresentação: só `com: IDirect3DSwapChain9::Present #N`; **0** chamadas de
  `IDirect3DDevice9::Present` em todas as rodadas (`grep -c` = 0 em CLK0..CLK3);
* `[dttrace] vclock: base=0 real_base=0` no binário de referência, com `creep` crescendo
  1 µs por leitura de QPC (CLK0, linha do `#500`: `dt=0.000010000`, `host_qpc=1.102350`
  depois de 25 s de execução).

Com `real_base=0` a conta de `host_us()` (`base + min(now - rb, MAXD) + creep`) fica **presa no
teto de 50 ms** para sempre; o único termo que anda é o `creep`. É exatamente o "50 ms + 1 µs por
leitura de QPC" do card.

## 2. Por que o conserto não pode ser só "chamar o tick no frame" (`VCLKTICK=1`)

O frame limiter do front end (`0x40facd..0x40fae6`) é `do { now = Timer::now(); } while (alvo > now)`
— ele **gira no QPC**. Foi medido no t_2d4474e4 que forçar `vclock_tick()` em `0x4c570c` (dentro do
frame, *antes* do próximo limiter) trava a rodada (~6 frames, `dt` 0,05–0,23). O tick tem de rodar
no **fim** do frame, onde o frame já foi apresentado — que é exatamente o `Present` do swap chain.

## 3. O conserto (2 arquivos, 6 hunks)

### `com.c` — o tick fecha o frame no swap chain (handler `IF_SWAPCHAIN`)

```c
            com_frame_tick();
            /* card t_f3f2907e: e o relogio VIRTUAL do harness, que fecha o
             * frame aqui (IDirect3DSwapChain9::Present e' o frame boundary real
             * desta build -- medido 4.800/4.800 frames). ... */
            { void vclock_tick(void); vclock_tick(); }
```

e no ramo do device o tick antigo passou a ser condicional, para um frame não ser fechado duas
vezes se algum dia os dois caminhos coexistirem:

```c
            if (!g_swap_present_seen){ void vclock_tick(void); vclock_tick(); }
```

### `win32.c` — `host_us()` anda mesmo antes do primeiro tick

Três partes:

1. **âncora**: a primeira leitura fixa `g_real_base` por CAS em vez de deixá-lo em 0 (sem isso o
   `now - rb` continua preso no teto e o único relógio é o `creep`);
2. **sem nenhum tick ainda não existe frame para limitar o passo**: `host_us()` devolve tempo real
   desde a âncora, **sem** o teto de 50 ms (o teto existe para o passo *por frame*; na fase de
   carga não há frame). Flag nova `g_vclock_ticked`;
3. **primeiro tick sem teto**: `vclock_tick()` grava o tempo decorrido inteiro em `g_vclock_base`
   na primeira vez e só a partir do segundo tick aplica `step > 50 ms → 50 ms`. Sem isso o primeiro
   tick faria o relógio **voltar** segundos (o guest já viu o valor do modo tempo-real) e o `dt` de
   um frame poderia sair negativo.

```c
    if (__builtin_expect(rb == 0, 0)){                 /* (1) */
        uint64_t z = 0;
        atomic_compare_exchange_strong(&g_real_base, &z, now);
        rb = atomic_load(&g_real_base);
    }
    if (__builtin_expect(!atomic_load(&g_vclock_ticked), 0)){   /* (2) */
        uint64_t d0 = (now > rb) ? (now - rb) : 0ull;
        return base + d0 + atomic_load(&g_vclock_creep);
    }
```

```c
      } else if (m && rb && now > rb){
          step = now - rb;
          ...
          if (step > 50000ull && atomic_load(&g_vclock_ticked)) step = 50000ull;   /* (3) */
      }
      ...
      atomic_store(&g_vclock_ticked, 1);
```

`DTFIX` continua sendo o experimento causal (knob separado, em `pool_swfnat.c`, intocado) —
rodada CLK3 o exercita com o binário consertado: `fire=1000` em `svc=1000`, `Done!` em `adv=24`,
`CharacterSelection` em `adv=501`. Ele deixou de ser *necessário*, não de funcionar.

Diferenças exatas: `win32.c.diff` (4 hunks) e `com.c.diff` (2 hunks), anexos.

## 4. Medições (A/B na mesma sessão, mesmo script, sem `DTFIX`)

| rodada | binário | frames | presents | `fire`/`svc` | `dt` (amostras `[dttrace]`) | `host_qpc` | `flowstate 100` | `CharacterSelection` | faults |
|---|---|---|---|---|---|---|---|---|---|
| **CLK0** (baseline) | `/tmp/bfh-ivx` | 2.200 | 2.220 | **4 / 2.200** | `1,0e-5` (`#500…#2000`) | 1,23 s em 77 s reais | não | não | 627 |
| **CLK1** | `/tmp/bfh-clk` | 1.600 | 1.740 | **1.598 / 1.600** | `0,0486` `#500` · `0,0490` `#1000` · `0,0462` `#1500` | 88,9 s em ~90 s reais | **sim (adv=24)** | **sim (adv=501)** | 657 |
| **CLK2** (300 s) | `/tmp/bfh-clk` | 3.200 | 3.240 | **3.198 / 3.200** | `0,0492` `#1500` · `0,0499` `#2500` · `0,0585` `#3000` | 237,0 s em 254 s reais (0,93×) | **sim (adv=25)** | **sim (adv=502)** | 1.049 |
| **CLK3** (`DTFIX=0.04`) | `/tmp/bfh-clk` | 1.000 | 1.020 | 1.000 / 1.000 | — | — | **sim (adv=24)** | **sim (adv=501)** | 394 |

Leituras diretas do aceite:

* `[ivsvc] resumo adv=3000 svc=3000 vis=3000 fire=2998 …` — **`fire = svc = adv`** (CLK2).
  No baseline: `adv=2200 svc=2200 vis=2200 fire=4`.
* `movie_time[this+0x24]` (knob `SWFIV`): `38,00 s` em `adv=600` (CLK1) e `135,37 s` em `adv=3000`
  (CLK2), contra `1,21 s` em `adv=4800` no baseline do t_7b321ef6.
* `### TEXT IS Done! count is 6` em `adv=25`; `checkAutoLogin` em `adv=437`;
  `CharacterSelection::showComponents` em `adv=502` — **sem `DTFIX`**.
* `[vclktick] #1 … step=26534160 base=26534160` → o primeiro tick absorve o tempo real de carga
  (26,5 s) sem fazer o relógio voltar; do `#201` em diante `step=46666/47750/50000` (teto).
* Frame limiter vivo: 3.240 presents em 3.200 advances (CLK2), `[gl] present=3240
  frame_ms_avg=83,43`; nenhum "PRESENT FROZEN" e `rc=124` (timeout do gate, como sempre).

**Divergência honesta do critério `dt médio 0,03–0,05`**: as amostras de regime estão na faixa
(0,046–0,050), mas a média da rodada inteira é `0,0695` (CLK2, `[dttrace] sum n=3000 avg=0.069477`)
porque há frames longos de troca de filme (0,08–0,30) e o frame 1 é o literal `fld1` = 1,0. Em
outras palavras: `dt` = 1/(fps do próprio guest), que agora é 12–16 fps porque **o limiter do
jogo voltou a esperar** (antes ele passava instantaneamente contra um relógio morto — CLK0 roda a
25 fps porque o tempo não anda). O valor não é mais `1e-5`: é tempo real, ~0,93× a parede.

## 5. Gates

| gate | resultado |
|---|---|
| host faults (baseline ~1.508; >5.000 invalida) | 394–1.049 em todas as rodadas |
| 1 writer | `flock -w 900 /tmp/bfh_run.lock` em todas |
| `python/bf2/__init__.py` | `612c22961dcc64fd13ed129175d6c4f7` antes e depois |
| `SWFTICK=1` | sempre |
| `RPROBE` com `MODW_MAX=16` | nenhum watch novo |
| `rc` | 124 (timeout do gate) em todas, sem SIGSEGV |
| AVM1 erros | 0 chamadas de `0x70587559` (o `[aslog]` vem todo de `0x705fc38c`, o `trace()`) |

## 6. O que fica aberto (fora deste card)

1. **Render/material**: `[census] present 1600: draws=37 … mat=0` continua igual ao t_f0fe5666 —
   agora que o front end anda, o próximo passo é o `mat=0`/`beginRender`, não o relógio.
2. **Caminho de corrida não medido**: o conserto mexe em `host_us()` (global) e tira o teto apenas
   na fase anterior ao primeiro tick. O `Present` do device continua tickando como antes, então a
   expectativa é neutra, mas uma rodada de corrida/carreira não foi feita nesta série.
3. `VCLKTICK=1` (knob do t_2d4474e4) **não deve ser usado**: com o tick no swap chain ele passaria a
   fechar o frame duas vezes (dentro do frame e no Present). Ficou como está, default OFF.
