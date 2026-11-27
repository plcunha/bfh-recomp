# t_7b321ef6 — quem mata o serviço de timer do ActionScript em `adv=4`?

**Resposta medida: ninguém.** O serviço de intervalos do SwiffPlayer **roda em todo frame**
(4.800 de 4.800 chamadas de `movie::advance`, 1:1), **visita a entrada a cada frame**
(4.800 visitas = 4.800 chamadas) e **a entrada nunca é removida** (`clearInterval` = 0,
`setInterval` = 1). O que morre é o **vencimento** do intervalo: ele é de **30 ms** e o
`movie_time` do filme anda ~2,5 × 10⁻⁴ s/frame com o QPC do harness morto — 30 ms só
"chegam" a cada ~900–1.000 frames. O `adv=4` do card é **artefato do probe**: o contador
`g_nat4[]` imprimia só até a 3ª chamada (`if (g_nat4[i] <= 3)`), então 3 hits no log
significavam "o log para de imprimir", não "o poll para".

Com o `dt` corrigido (`DTFIX=0.04`) o mesmo binário faz o poll rodar **todo frame**, o
fluxo de login percorre `flowstate 1 → 2 → 3 → 4 → 5 → 6 → 100` e imprime `### TEXT IS Done!`
em `adv=22`, e o filme segue para `CharacterSelection` (`adv≈499`) — sem nenhum erro AVM1.

---

## 1. A função que itera o registro (item 1)

O registro de intervalos **não** é `[obj+0x2810]`. Ele é um **global**: `0x1014b76c` em RVA
= **`0x7064b76c`** em runtime.

| papel | endereço (runtime) | evidência estática |
|---|---|---|
| insere a entrada (`setInterval` 0x7058b6bd) | `0x7058d42b`, `ecx=0x7064b76c`, chave `&[0x7064b568]` (contador) | `mov ecx,0x1014b76c` em `0x1008b7d1` |
| procura id (`clearInterval` 0x7058b803) | `0x7058c9a8` | `mov ecx,0x1014b76c` em `0x1008b857` |
| apaga (`clearInterval`) | `0x7058d460` | idem |
| **itera (o serviço)** | **`0x7059887a`** | `mov ecx,0x1014b76c` em `0x1009888f` |
| begin / deref / incr / end-compare | `0x705985ef` / **`0x705980bd`** / `0x7059807d` / `0x705980e8` | chamados de dentro de `0x7059887a` |

`0x705980bd` (o `deref` do iterador) **só tem dois call sites em toda a DLL**, ambos dentro de
`0x7059887a`, com o **mesmo endereço de retorno `0x705988c3`** (o topo do laço; o lift duplica
o bloco): `src PUSH32(0x705988c3); sub_705980bd(c)` em `shard_0014.c:20529` e `:20545`.
Ou seja: **cada chamada do deref = uma entrada visitada** — é um contador limpo, sem
`module_watch` (que aqui daria 0 por artefato, como no card pai).

Quem chama o serviço: **`movie::advance 0x70598ae0`**, **uma vez por frame**, em três call
sites do lift: retorno `0x70598d3a` (×2, os dois ramos do profiler) e **`0x70598d4b`** (o ramo
`gate==0`, que é o nosso — medido: `gate[0x7064ac01]=0` em todas as amostras):

```
0x10098cb6  inc DWORD [0x1014ac04]          ; contador de frame do movie
0x10098ce9  je 0x10098d43 (gate [0x7064ac01]==0)
L_70598d20/2d: sub_7059887a(c)              ; ret 0x70598d3a (profiler on)
L_70598d43:    sub_7059887a(c)              ; ret 0x70598d4b (gate==0) <- o nosso
```

Condição de disparo, lida do corpo (e confirmada por medição):

```
dispara  se  (movie_time[this+0x24] - ent[0x38]) > ent[0x34]/1000.0
        ou   ent[0x38] == 0            ; primeiro disparo
  → ent[0x38] = movie_time
  → resolve o callback: [ent+0x10]->vt[0x28](&tipo, ent+0xc), exige tipo 5/6
  → invoca: [fn]->vt[0xc](frame...)  (observado: fnobj 0x1a293910, vt 0x705ea2f8, vt[0xc] 0x705712d3)
```

### Contagem (por assinatura, `SWFIVX=1`)

`/tmp/IVX3_client.log` — 4.800+ frames, **sem** DTFIX (relógio quebrado, o caso do card):

```
[ivsvc] resumo adv=4800 svc=4800 vis=4800 fire=5 fire_sem_fn=0 ascall=5 | setint=1 clrint=0 upd=4 state=4 err=4 complete=8 aslog=57
[swfiv]  call #4800 gate[0x7064ac01]=0 tick[0x7064ac04]=4799 ... movie_time[this+0x24]=1.205962
```

* `svc=4800` com `adv=4800` → **o serviço é chamado 1× por frame, para sempre** (0 chamadas
  depois de `adv=4`? Não: **4.796 chamadas** depois de `adv=4`).
* `vis=4800` → **1 entrada visitada por chamada**, do `adv=1` ao `adv=4800`: a entrada
  **não foi removida nem invalidada**.
* `fire=5` → só 5 vencimentos em 4.800 frames: `adv=1, 2, 20, 901, 3202`.
* `clrint=0` → ninguém cancelou o intervalo (e `setint=1`: uma única entrada no registro,
  `id=0xffffffff`, `tgt=0x1ba88dd8` = o `this` do `setInterval`).

A entrada, medida em `adv=7`:

```
[ivd] adv=7 ent=0x1ba8f454 id=4294967295 f4=0xb768f005 f8=0x00000000 tgt=0x1ba88dd8
      cb=0x1ba8e5b0 cbvt=0x705ec3dc argc=0 iv=30.0000 last=1.000000 mt=1.023289
      elapsed=0.023289 due=0
```

`iv=30.0` (ms) e `last` = `movie_time` do último disparo. `mt` anda 2,5 × 10⁻⁴ s/frame →
`elapsed` chega a 0,03 s a cada ~120 frames no papel, e na prática a cada ~900 (o `dt` do
front end despenca para 1 × 10⁻⁵ s/frame depois dos primeiros frames — medido no card pai).

Com **DTFIX=0.04** (`/tmp/IVX5_client.log`), mesmo binário, só o `dt` trocado:

```
[ivsvc] resumo adv=200  svc=200  vis=200  fire=200  ascall=200  | upd=22 state=22 err=22 complete=43 aslog=90
[ivsvc] resumo adv=1000 svc=1000 vis=1000 fire=1000 ascall=1000 | upd=22 state=22 err=22 complete=43 aslog=160
```

`svc = vis = fire = ascall = adv` em **todos** os checkpoints até 1.000 frames: o serviço
itera a entrada e dispara o callback **em todo frame**.

## 2. `[obj+0x2810]` não é o registro (correção do card)

Medido no `SWFIVX` (`/tmp/IVX6_client.log`), em `adv=1..100`:

```
[ivsvc] #1 adv=1 movie=0x19f80470 mvt=0x7060985c mt=0.000000 sub2810=0x00000000 ...
[ivd] adv=1 ent=0x1ba8f454 id=4294967295 tgt=0x1ba88dd8 tvt=0x00000000 t2810=0x1ba88cb0
      cb=0x1ba8e5b0 cbvt=0x705ec3dc argc=0 iv=30.0000 ...
```

* o objeto que o **serviço** recebe em `ecx` é `0x19f80470` (vt `0x7060985c`), e nele
  **`[+0x2810] = 0`**;
* a entrada do registro aponta para `tgt=0x1ba88dd8` (o objeto de script AVM1, vt `0` — é
  objeto de script, não classe C++), e `[tgt+0x2810] = 0x1ba88cb0` = `tgt - 0x128`, que é o
  **objeto do filme** que contém esse subobjeto (o card pai mediu nele as duas vtables
  `0x70605e2c` em `+0` e `0x70605dec` em `+8` — a mesma classe do objeto vivo em
  `[0x7064b770]=0x19f804e0`, vt `0x70605e2c`).

Ou seja: `[obj+0x2810]` é **ponteiro de volta para o objeto do filme** (e `+8` é o subobjeto
de serviço que o `setInterval` guarda como `chave`), **não** um container de entradas. O
registro de intervalos é o global `0x7064b76c` — é ele que o `setInterval` insere
(`0x7058d42b`), o `clearInterval` apaga (`0x7058c9a8`/`0x7058d460`) e o serviço itera.

## 3. Hipótese de exceção AVM1: **refutada** (item 3)

O player tem **dois** formatadores de log que fazem tail-call para o callback do host em
`[0x7064b444]`: `0x70587526` (printf-like) e `0x70587559` (string). É por aí que todo
diagnóstico/erro sai — inclusive o erro do próprio VM ("invalid path; neither string nor
object", string `0x100fd708`, chamada em `0x1006d6f7`).

Instrumentei as **duas** funções (rename + wrapper, contagem + `fmt`):

```
[aslog] fmt: 160   [aslog] str: 0      (rodada com DTFIX, 160 mensagens)
[aslog] fmt: 57    [aslog] str: 0      (rodada baseline)
ret=0x705fc38c: 160/160               (um único chamador: o trace() do filme)
```

* **zero** mensagens pelo caminho de erro (`0x70587559`);
* **zero** ocorrências de "error/invalid/fail/exception" nos 160 textos do filme;
* e o AVM1 claramente continua executando: 1.500+ invocações do callback
  (`AS-CALL #1500 adv=1500`) e traces em `adv=434` e `adv=499` (`checkAutoLogin`,
  `CharacterSelection::showComponents`).

Não há exceção AVM1 entre `adv=4` e `adv=20` — nem em nenhum ponto da rodada.

## 4. Consequência: o que "reativa" o serviço? (item 4)

Nada precisa reativar: o serviço **nunca parou**. O que o alimenta é
`movie_time[movie+0x24] += dt` (`0x70598d5c`), e o `dt` vem do QPC morto do harness
(card `t_2d4474e4`). Sem `dt`, o intervalo de 30 ms nunca vence e o poll parece morto —
embora esteja sendo chamado 1× por frame.

Prova causal, mesmo binário, só trocando o `dt` (`DTFIX=0.04`):

```
[ivsvc] resumo adv=200 svc=200 vis=200 fire=200 fire_sem_fn=0 ascall=200 | setint=1 clrint=0 upd=22 state=22 err=22 complete=43 aslog=90
[aslog] adv=2  flowstate: 1 / TEXT IS Initializing... count is 0
[aslog] adv=3  flowstate: 2 / TEXT IS Connecting... count is 1
[aslog] adv=11 flowstate: 3 / TEXT IS Logging in account... count is 2
[aslog] adv=16 flowstate: 4 / TEXT IS Retrieving soldiers list... count is 3
[aslog] adv=19 flowstate: 5 / TEXT IS Downloading soldiers data... count is 4
[aslog] adv=20 flowstate: 6 / TEXT IS Waiting for soldiers data... count is 5
[aslog] adv=22 flowstate: 100 / TEXT IS Done! count is 6
[aslog] adv=434 checkAutoLogin / "soldier should go to character selection"
[aslog] adv=499 CharacterSelection::showComponents / "Number of soldiers: 1"
```

Ou seja: **o bloco de login do front end funciona**; ele estava faminto de tempo, não morto.
O que o "reativa" é o relógio (`host_us`/QPC do guest), que é card próprio — `DTFIX` prova o
efeito, não é o conserto.

Depois de `flowstate 100` o callback continua sendo invocado **todo frame** (`AS-CALL` até
`adv=1500+`), mas para de chamar os 4 nativos (`upd/state/err` param em 22 hits, `complete`
em 43): o próprio script do filme passa a retornar cedo. `clearInterval` **não** é chamado
(`clrint=0`) — a entrada fica no registro até o fim da rodada.

## 5. Por que o card pai mediu "3×"

`pool_swfnat.c` imprimia `[swfnat4] HIT` só enquanto `g_nat4[i] <= 3`:

```c
if (g_nat4[i] <= 3) fprintf(stderr, "[swfnat4] HIT %d #%ld adv=%ld\n", ...);
```

* **Com `DTFIX`** (o `GATE1` do card pai): o poll roda em todo frame, então os 3 primeiros
  hits caem em `adv=2,3,4` e o log **para de imprimir exatamente no `adv=4`** — que virou a
  premissa do card. O contador real nessa rodada é `upd=22 / complete=43` (medido aqui em
  `IVX4`/`IVX5`, mesma config). Não há morte nenhuma em `adv=4`.
* **Sem `DTFIX`** (o `DT3` do card pai): só 4 hits em 4.800 frames (`adv=2, 20, 901, 3202`),
  porque o intervalo de 30 ms quase nunca vence com `movie_time` andando 2,5 × 10⁻⁴ s/frame.
  Aqui o poll de fato *estagna* — mas por fome de relógio, não por serviço morto.

O probe foi corrigido neste card: imprime até 400 hits e depois 1 a cada 500.

## Como reproduzir

```bash
# knob novo: SWFIVX=1 (liga 5 wrappers); SWFTICK=1 sempre
cd /root/bfh-work/bfh-runtime && OUT=/tmp/bfh-ivx ./build_f3d.sh
TAG=IVX5 DTFIX=0.04 CLIT=150 bash /tmp/run_ivx.sh      # relógio consertado
TAG=IVX3           CLIT=200 bash /tmp/run_ivx.sh       # baseline (QPC morto)
grep -E 'ivsvc|ivd|aslog' /tmp/IVX*_client.log
```

Binário: `/tmp/bfh-ivx` (595.617.968 B). Host faults: 1.000 no ponto amostrado (baseline
~1.508, limite 5.000). Sem `RPROBE`, um writer (`flock /tmp/bfh_run.lock`),
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto.
