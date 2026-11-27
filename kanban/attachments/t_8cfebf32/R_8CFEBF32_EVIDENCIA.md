# t_8cfebf32 — contador de frame do filme + quem dispara o poll do login (medido)

Binário desta série: **`/tmp/bfh-swffrm`** (incremental sobre `/tmp/bfhrt4`;
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` **INTACTO**, conferido antes e depois).
1 writer (`flock /tmp/bfh_run.lock`). Fonte nova: `pool_swfnat.c` (knobs novos, todos OFF por padrão:
`SWFFRM`, `SWFIV`, `SWFINT`, `SWFSPR`, `SWFNAT4`; reusa `SWFTICK`).

Rodadas: `SWF10` (200 s, contagem final), `SWF11` (160 s, fotografias de objeto).
Gate SWF10: `update=4000 advance=3999`, present 654, **host faults 1000** (baseline ~1508; < 5000), `rc=124`.
Gate SWF11: `update=2000 advance=1999`, faults dentro do baseline.

> **Lição de instrumentação (custou uma rodada):** com `RPROBE=1` o `pool_render_probe.c` ocupa
> **todos** os 16 slots de `module_watch` (`MODW_MAX`), e um `module_watch` posterior imprime
> `[rp] module_watch: table full` e **não instala** — o watch de `advance` fica em 0 e parece
> "o tick morreu". Nas rodadas válidas abaixo `RPROBE` foi desligado. `SWFNAT` (30 watches) também
> não cabe junto: use `SWFNAT4` (4 assinaturas).

---

## 0. Resultado em uma linha

**Nem `stop()` na timeline nem `setInterval` cancelado: o intervalo está registrado (1×
`setInterval`, 0× `clearInterval`) e VIVO, mas o relógio do filme está faminto — `player+0x448`
acumula só `1.000 → 1.195 s` em 4.000 frames (`~200 s` de parede), então o poll do login dispara
4 vezes em 4.000 frames e o flow congela em `state=3`.**

---

## 1. O contador de frame: onde ele NÃO está (e o que foi provado)

Fotografias completas de `0x00..0x1fc` de três objetos, em `adv=200` e `adv=2000` (`SWF11`):

| objeto | endereço | vt | dwords alterados |
|---|---|---|---|
| movie root (`[player+0x14]`) | `0x19f80470` | `0x7060985c` | **1**: `+0x24` (float de tempo `3f850460 → 3f9654cc`) |
| `[root+0x08]` | `0x195fd290` | `0x7060100c` | **0** |
| objeto avançado por frame `[0x7064b770]` | `0x19f804e0` | `0x70605e2c` | **0** |

Ou seja: **nenhum contador de frame incrementa nesses três níveis** — não existe `m_current_frame`
andando de 1..106. `0x195fd290` é o `movie_def` do SWF carregado, não um sprite vivo: guarda
`+0x70 = 15360.0` (60 fps em 16.16), `+0x74 = 60.0f`, `+0x78 = 106` (total de frames), `+0x18 = 106`,
`+0x90 = 0x70601004` (vtable de subobjeto). O `0x7060100c` é a classe cujo `vt[0x14] = 0x7057b45d`
itera display list e executa ações — **esse método recebeu 0 chamadas em 4.000 frames**
(watch instalado e confirmado no log; não há `call` direto a `sub_7057b45d` em nenhum shard, então
o 0 é real, não artefato de caminho direto).

Conclusão do item 1: **não foi possível "ler o frame onde para" porque não há frame avançando nesse
nível**; o estado do filme é byte-idêntico 1.800 frames depois. O que muda é só o tempo acumulado.

---

## 2. A decisão: timeline parada × timer morto

### 2.1 `updateIntervals (0x70598ae0)` NÃO é o subsistema de intervalos — é o profiler

Strings no `SwiffPlayer.dll` (VA `0x10109938`): `gcSweep\0gcMark\0\0display\0advance\0updateInput\0`
**`updateIntervals`**`\0\t%-8s\t%-4.4fms\t%d\t%-4.4fms\n\0`**`TIMERS ---`**`. É o bloco de medição de
tempo por seção do player, com `gate` em `[0x7064ac01]` = "profiling ligado?" (`0` neste host).

Medido (`SWF10`, watch em `0x70598ae0`):

```
[swfiv] call #1    gate=0 vec=0x19f83a80 cnt=1 cap=1 tick=0
[swfiv] call #2    gate=0 vec=0x1a8573f0 cnt=5 cap=5 tick=1
[swfiv] call #600  gate=0 ... tick=599
[swfiv] call #3000 gate=0 ... tick=2999
[swfnat4] contagem: ... | setint=1 clrint=0 spriteadv=0 iv=3999
```

`iv=3999` em 4.000 frames: **a função que o card mandou instrumentar roda em TODO frame** (é o
`vt[0x14]` do movie root `0x19f80470`, chamado por `player::advance`), e o `gate=0` significa
"profiling desligado", não "timer morto". Os 5 registros de `[0x7064b548]` são os cronômetros do
profiler (`total`, `display`, `advance`, …), não callbacks de `setInterval`.

### 2.2 O `setInterval` do ActionScript: registrado 1×, cancelado 0×

`SWFINT` observa as nativas do próprio player: `setInterval = 0x7058b6bd`, `clearInterval = 0x7058b803`
(endereços tirados do registro em `shard_0012.c`, onde `"setInterval"`→`0x7058b6bd` e
`"clearInterval"`→`0x7058b803`).

```
[swfint] setInterval #1 adv=1 esp=05fecbe0 args: [1ba88dd8] [00000003] [0000000b]
[swfint]   obj=0x1ba88dd8 [+0x2810]=0x1ba88cb0 box8: 70605e2c 70605f40 70605dec 70605f38 0 0 0 0
[swfint] adv=200  box8: ... +0x18 = 1
[swfint] adv=3000 box8: ... +0x18 = 1
```
Nenhuma linha `clearInterval`. **O intervalo é registrado uma vez (no frame 1) e nunca é cancelado** —
o container em `[obj+0x2810]` mantém a entrada até o fim.

### 2.3 O poll do login dispara 4× em 4.000 frames — e o culpado é o relógio do filme

`SWFNAT4` conta por assinatura (as 4 que o card pai viu):

```
[swfnat4] HIT 0/1/2/3  adv=2      (updateAccountLoginFlow, getAccountLoginFlowState,
                                   getAccountLoginFlowError, isAccountLoginFlowComplete)
[swfnat4] HIT 0/1/2/3  adv=20     (isAccountLoginFlowComplete #2 em adv=2)
[swfnat4] HIT 0/1/2/3  adv=901
[swfnat4] contagem: upd=4 state=4 err=4 complete=8 | setint=1 clrint=0 spriteadv=0 iv=3999
```

O poll **acontece** (não é `stop()`), mas em `adv=2, 20, 901` e mais uma vez: ~4 ciclos em 4.000
frames. A causa está no tempo que o host entrega:

```
[swftick] update #1 dt=1.000000 acum=1.000
[swftick] update #2 dt=0.020910 acum=1.021
[swftick] update #3 dt=0.000661 acum=1.022
[swftick] update #4 dt=0.000678 acum=1.022
[swftick] update #5 dt=0.000520 acum=1.023
[swftick] advance #300  accum=1.040
[swftick] advance #1200 accum=1.166
[swftick] advance #3600 accum=1.195
```

`[player+0x448]` (o tempo do filme, somado em `player::advance 0x70502ba3`) anda **0,195 s em 4.000
frames (~200 s de parede)** — ~1000× mais devagar que o relógio real. O `dt` entregue a
`MainMenuLogic::update 0x4c570c` é ~`0.0005–0.0007 s` por chamada enquanto as chamadas ocorrem a
~20 Hz: o delta é ~75× menor que o tempo real decorrido entre chamadas.

Como `setInterval` do player é alimentado por esse tempo (o callback só vence quando o acumulado
cruza o período), **o intervalo "vivo" vence ~4 vezes em 200 s** e o `StartupFlow` fica preso em
`flowstate: 3`. Não há `clearInterval`, não há `stop()` do AS no caminho: o que está morto é a
**base de tempo do filme**.

---

## 3. Quem deveria chamar `pollLoginStatus` de novo (estático, do SWF)

Ferramenta nova: `/tmp/avm1d.py` (disassembler AVM1 por fluxo de controle) + `/tmp/fnscan.py`.
O formato deste `.dfm` não é AVM1 "de livro" (medido, para não perder tempo de novo):

* 0x88 `ActionConstantPool` = **UI16 (bytes do blob) + UI16 (nº de strings) + strings null-terminated**
  (o "count que não bate" era o UI16 de bytes lido como count);
* 0x96 `ActionPush` = UI16 (bytes dos itens) + itens;
* 0x8E `DefineFunction2` = UI16 (**bytes do cabeçalho**, inclui o `codeSize`) + name/nparams/regs/flags +
  **`nparams` pares (reg, nome)** + codeSize + código (o bit 0x100 do flags não é usado);
* 0x87 `StoreRegister` = UI16 (registrador);
* tags: `code = w>>6`, `len = w&0x3F` (0x3F → UI32).

### 3.1 `StartupFlow` (sprite 868, `DoInitAction` em 673656, pool de 48 strings)

`beginLogin` (função definida em `code+0x3cd`), decodificada:

```
Push false " " " " "" r2 "WEST_Initialize_Game_State_1" "West_Initialize_Game_State_Header"
     "popup_login" 8 r2 "PopupHandler"
GetMember ; Push "showPopup" ; CallMethod ; Pop
Push 1 "pollLoginStatus" r1 3 r2 "updateManager1"
GetMember ; Push "registerCallback" ; CallMethod ; Pop
```

`pollLoginStatus` (função em `code+0x421`) começa com:

```
Push 0 "dice" ; GetVariable ; Push "bf2" ; GetMember ; Push "Backend" ; GetMember
     ; Push "updateAccountLoginFlow" ; CallMethod ; Pop
Push 0 "dice" ; GetVariable ; Push "bf2" ; GetMember ; Push "Backend" ; GetMember
     ; Push "getAccountLoginFlowState" ; CallMethod ; StoreRegister r1 …
```

O pool do sprite 868 **não contém** `setInterval`, `clearInterval`, `onEnterFrame` nem `stop`;
o sprite 868 tem **0 frames** (não tem frame script). Logo:

* **não** é frame script;
* **não** é `bf2.Backend.registerCallback` (o `registerCallback` do pool é chamado no
  `r2.updateManager1`, não no `Backend`);
* é **`updateManager1.registerCallback(pollLoginStatus, this, 3)`** → **`UpdateManager`** →
  **`setInterval` nativo**.

### 3.2 `UpdateManager` (sprite 337, `DoInitAction` em 856800, pool de 61 strings)

Pool: `resetInterval, setEnterCheck, …, clearOwnInterval, m_intervalId, update, setInterval,
clearInterval, …, registerCallback, m_freq, m_updateNum, unregisterCallback …`.

`resetInterval(nInterval)` (função em `blob+0x4b5`) decodificada:

```
r1.clearOwnInterval()                     ; 0x52 CallMethod "clearOwnInterval"
r1.m_intervalId = setInterval(r1.update, nInterval)
```
e `clearOwnInterval` (blob+0x50f) faz `clearInterval(r1.m_intervalId)`.

Confirmado no host: as nativas `setInterval 0x7058b6bd` / `clearInterval 0x7058b803` existem e
**foram chamadas** (1× e 0×).

---

## 4. Contagem por assinatura (gate SWF10, 200 s)

| assinatura | contagem |
|---|---|
| `player::advance` (0x70502ba3) | 3999 / 4000 frames |
| `movie_root vt[0x14]` (0x70598ae0, "updateIntervals"/profiler) | 3999 |
| `sprite_instance`-class advance 0x7057b45d | **0** |
| `setInterval` (0x7058b6bd) | **1** (adv=1) |
| `clearInterval` (0x7058b803) | **0** |
| `updateAccountLoginFlow` | 4 |
| `getAccountLoginFlowState` | 4 |
| `getAccountLoginFlowError` | 4 |
| `isAccountLoginFlowComplete` | 8 |
| `[player+0x448]` (tempo do filme) | 1.000 → 1.195 s |
| host faults | 1000 (baseline ~1508) |

---

## 5. O que fica aberto (e o próximo instrumento barato)

1. **De onde vem o `dt`**: o delta entregue a `MainMenuLogic::update 0x4c570c` é ~75× menor que o
   tempo real entre chamadas, e o acumulado do filme anda 0,195 s em 200 s. O próximo passo é achar
   o **call site** de `0x4c570c` (chamada por vtable) e a função que calcula o `dt` (provavelmente o
   timer do front end no exe) — é lá que o relógio do filme nasce errado.
2. **Por que `0x7057b45d` nunca é chamado**: o `vt[0x14]` da classe do `movie_def`
   (`0x7060100c`) não é invocado por ninguém. Se essa é a advance do display list, o SWF nunca
   avança frame nenhum; se é método de `movie_def`, o ponto fica em aberto. Custa um watch e um
   `nm`/`fntab` para decidir (já mapeado: `0x7060100c.vt[0x14] = 0x7057b45d`, zero `call` direto).
3. O `flowstate: 3` congelado é **consequência** de (1): o `setInterval` vence ~4× em 200 s.

---

## 6. Artefatos

* `SWF10_client.log` — rodada de 200 s com a contagem final (`setint=1 clrint=0 spriteadv=0 iv=3999`,
  `upd=4 state=4 err=4 complete=8`, faults 1000).
* `SWF11_client.log` — fotografias de objeto em `adv=200/2000` (diff: só `root+0x24`).
* `s868.dis`, `um.dis` — disassembly do `StartupFlow` e do `UpdateManager`.
* `pool_swfnat.c` — knobs `SWFFRM`/`SWFIV`/`SWFINT`/`SWFSPR`/`SWFNAT4` (OFF por padrão).
* `avm1d.py` — disassembler AVM1 com o formato real deste `.dfm`.
