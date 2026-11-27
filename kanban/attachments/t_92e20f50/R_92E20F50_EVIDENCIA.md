# t_92e20f50 — o ActionScript do SwiffPlayer: quem chama os nativos do login e quem dispara o frame

Binário desta série: **`/tmp/bfh-swfnat`** (`OUT=/tmp/bfh-swfnat RT=/tmp/bfhrt4 ./build_f3d.sh`,
incremental sobre o `/tmp/bfh-gate65` do card pai; fonte nova `pool_swfnat.c`, um wrap de init em
`pool_local_probe.c`). `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**).
1 writer (`flock /tmp/bfh_run.lock`). Rodadas: `/tmp/SWF1_client.log` (gate65, só medida),
`/tmp/SWF2_client.log` (`SWFTICK=1 SWFNAT=1 TXTT=1`, 200 s), `/tmp/SWF3_client.log`
(`SWFTICK=1 TXTT=1`, 125 s).

---

## 0. Resultado em uma linha (e a correção da premissa do card pai)

**O filme NÃO está parado: o tick do SWF roda 1:1 com o frame do app (3999 de 4000), e o
ActionScript CHAMA os nativos do login — 4 deles, 2 a 4 vezes cada, nos primeiros frames.**
Depois disso o script do filme **para de chamar** (e para de emitir qualquer `trace()`), enquanto o
host continua renderizando até `present 2000`. O `0 chamadas em 200s` do card pai é **artefato de
watch não instalado**, reproduzido nesta série (`SWF1`: `[flowev] watch: sem corpo ainda (nil)`
×400 porque o módulo SwiffPlayer ainda não estava mapeado — `module_fn_at` devolve 0 enquanto
`m->idx` é nulo).

---

## 1. O tick do SWF: achado, identificado e medido

### 1.1 Estático — o host chama `player->vt[0x24](dt)` uma vez por frame

`bfheroes.exe 0x4c570c` (`MainMenuLogic::update`, alcançada por vtable, sem `call` direto):

```
4c570c: push ebp / mov ebp,esp
4c570f: mov ecx,[ecx+0xc]        ; ecx = [MainMenuLogic+0xc] = objeto SwiffPlayer
4c5712: fld QWORD [ebp+8]        ; dt (double) do frame
4c5721: call [eax+0x24]          ; <== player->vt[0x24](float dt)  = player::advance
```

`0x4c5728` (o mesmo objeto, `vt[0x290]/0x7c`) é o começo do render — por isso o tick e o render
são vizinhos no mesmo laço.

### 1.2 Medido — o slot 0x24 é `0x70502ba3` e roda em TODO frame

`SWFTICK=1` ocupa o símbolo `0x4c570c`; na 1ª chamada lê `this+0xc`, a vtable e o slot:

```
[swftick] MainMenuLogic::update #1 this=0x19630430 player=0x19630770 vt=0x705eb6c4 vt[0x24](advance)=0x70502ba3
[swftick] update #1 dt=1.000000 acum=1.000
[swftick] update #2 dt=0.021132 acum=1.021
[swftick] update #3 dt=0.000667 ...
[swftick] update=2000 advance=1999      <- 1 advance por frame do app
[swftick] update=4000 advance=3999
```

Body do slot (`0x70502ba3` → `0x1000ff32`), lido no PE:

```
esi = player
if (![esi+0x14]) return;                       ; [esi+0x14] = movie root
if ([esi+0x48]) [esi+0x48]->vt[0x28]();        ; som/timer do host
[esi+0x448] += dt;                             ; acumulador de tempo do player
[esi+0xc]->vt[0xe4](acum, dt);                 ; hook do host (RendDX9/UI)
[esi+0x14]->vt[0x3c](0,0,[esi+0x18],[esi+0x1c]);
[esi+0x14]->vt[0x14](dt);                      ; <<< AVANCO DA TIMELINE do filme
[esi+0x14]->vt[0x30]()->[0] -> [esi+0xc]->vt[0xc0](frame)
```

Ou seja: **a função que dispara o frame do SWF é `player::advance` = `0x70502ba3`**, chamada de
`0x4c5721` dentro de `MainMenuLogic::update 0x4c570c`; por dentro ela chama
`movie_root->vt[0x14](dt)`. Medido: root = `0x1a008b00` estável, `[player+0x448]` acumulando.

### 1.3 O que o root mostra (SWF3, dwords 0x00..0x60 a cada 300 advances)

```
advance #300 .. #1800: 7060985c 706098cc 19685110 00000000 00000000 00000400 00000300 3f800000 ff999999 3f85993b ...
```
Só o float em `+0x24` cresce (é tempo acumulado); `+0x14/+0x18 = 1024/768` são o palco. **Não há
contador de frame incrementando nesse nível** — o contador vive no sprite raiz, um nível abaixo
(`[root+0x08]=0x19685110`), que é o próximo instrumento (ver §5).

---

## 2. O ActionScript chama os nativos — e para

### 2.1 `SWFNAT=1`: 30 nativos do bloco de login vigiados (contador por assinatura)

```
[swfnat] watches instalados: 30/30 (try=1)
[swfnat] HIT updateAccountLoginFlow     #1
[swfnat]   flow[0x7064a2cc]=0x1a040f60 state=0 err=0
[swfnat] HIT getAccountLoginFlowState   #1  -> state=1
[swfnat] HIT getAccountLoginFlowError   #1
[swfnat] HIT isAccountLoginFlowComplete #1 / #2
[swfnat] HIT updateAccountLoginFlow     #2
[swfnat] HIT getAccountLoginFlowState   #2
[swfnat] HIT getAccountLoginFlowError   #2
[swfnat] HIT isAccountLoginFlowComplete #3 / #4
[swfnat] historico: 4/30 nativos chamados        <- e nada mais até o fim (4000 frames)
```

Contagem final da rodada SWF2: `updateAccountLoginFlow` 2, `getAccountLoginFlowState` 2,
`getAccountLoginFlowError` 2, `isAccountLoginFlowComplete` 4. Os outros 26 (incl. `loginSoldier`,
`isLoggedInAccount`, `getSoldierCount`, `downloadLoginData`) **0**.

### 2.2 O `trace()` do filme prova a mesma coisa por outro caminho (`TXTT=1`)

```
[txt] "flowstate: 1."  "### TEXT IS Initializing... count is 0."
[txt] "flowstate: 2."  "### TEXT IS Connecting... count is 1."
[txt] "flowstate: 3."  "### TEXT IS Logging in account... count is 2."
... e nenhuma linha de trace do filme depois disso em 200 s
```

O `flowstate: N` **não** vem de um poll contínuo: é o contador interno do próprio script
(`mPreviousState`, `-- not the same as the last!`), impresso uma vez por transição. O script anda
1→2→3 e congela; as chamadas de nativo do §2.1 acontecem exatamente nesse trecho.

### 2.3 Por que o card pai viu "0 chamadas" — reproduzido

Na rodada SWF1 (binário do card pai, `/tmp/bfh-gate65`, `FLOWEV=1`):

```
[flowev] init: flowev=1 ...
[flowev] watch: sem corpo ainda (upd=(nil) flow=(nil)) try=1..400
[module] swiffplayer.dll mapped at 0x70500000-0x70663000   <- mapeado DEPOIS das 400 tentativas
```

`module_fn_at()` devolve 0 enquanto `m->idx` é nulo, e `m->idx` só existe depois do map. O
`lp_fe_try_watch` desiste em 400 tentativas (chamadas de `vt[0x54]`, que correm a ~2 kHz) — o
módulo sobe segundos depois. Resultado: watch nunca instalado, 0 hits, e a conclusão "o ActionScript
nunca chama os próprios nativos" **não se sustenta**. `SWFNAT` instala a partir do tick de frame
(`0x4c570c`, que só roda com o player já vivo) e por isso pega as chamadas.

---

## 3. O nativo e o registro: tabela nome→thunk (estática, 379 entradas)

O objeto global do ActionScript é construído por `0x1004dd62` (thunk `0x70504ba1`, guardado em
`[0x1014a2cc]` = `0x7064a2cc`). Cada nativo é `mov [ebp-0x44], <thunk>` + `push "<nome>"` +
`call 0x1007e965(obj, name, method_info)`; o `method_info` é `{nargs=5, ..., fn em +0x18}`.
Bloco de login (offsets de runtime):

| nativo | thunk |
|---|---|
| updateAccountLoginFlow | 0x70502798 |
| getAccountLoginFlowState | 0x7050157d |
| getLoginState | 0x705045b6 |
| getAccountLoginFlowError | 0x7050346d |
| isAccountLoginFlowComplete | 0x70503616 |
| isConnected / isLoggedInAccount / isLoggedInSoldier | 0x7050123a / 0x705043f4 / 0x70501a78 |
| isSoldierListReady / downloadLoginData / isLoginDataReady | 0x70503d46 / 0x70501a46 / 0x7050310c |
| getSoldierCount / getSoldierName / loginSoldier | 0x70504b1f / 0x70503805 / 0x70501979 |

(extração automática completa em `/tmp/nat_table.txt`; o script que a gerou está no §6.)

Todos os thunks `0x7050xxxx` são `jmp rel32` para o corpo em `0x7054xxxx`; o lift do módulo
resolve o alias e o `module_watch` na entrada do thunk funciona (medido: 30/30 instalados).

---

## 4. O filme: `.dfm` = SWF 7 com XOR de 4 bytes (0x0badf00d) — agora legível

A rotina de decriptação está em `0x1001000c`:

```
mov bl,[edi+0x100eb5fc]   ; key[(base+i)&3], key = 0B AD F0 0D
xor [ecx],bl
```

`mainMenu_west.dfm` (1.135.645 B) XOR-ado com o ciclo `0B AD F0 0D` vira **`FWS` v7**, 1.135.645 B,
**60 fps, 106 frames**, 2252 `ExportAssets`, 570 `DefineSprite`, 296 `DoInitAction`,
14 `DoAction`, 522.961 B de bytecode AVM1. Artefato: **`/tmp/mainMenu_west.swf`** (anexo).

O pool do sprite 868 (o `StartupFlow`) contém, na ordem:
`beginLogin, pollLoginStatus, updateManager1, registerCallback, bf2.Backend, updateAccountLoginFlow,
getAccountLoginFlowState, "flowstate: ", mPreviousState, "-- not the same as the last!",
getAccountLoginFlowError, ErrorHandler, ErrAccountLogin, showCriticalError,
isAccountLoginFlowComplete, mLoadComplete, showNoPopup, AfterLogin, gotoAndPlay, resetComplete,
resetStartupFlow, resetLoginStatusCount, STNone, STInit, STConnect, STLoginAccount, STListSoldiers,
STDownloadSoldiersData, STWaitForSoldiersData, STFinished, ASSetPropFlags`.

Ou seja: existe uma classe `dice.holders.West.StartupFlow` com uma enumeração de estados
(`STInit=1 ... STFinished=7`), um `pollLoginStatus` e um `registerCallback` no `bf2.Backend` —
o poll é **o** caminho que deveria chamar `updateAccountLoginFlow` repetidamente. Ele roda nos
primeiros frames e depois para.

Nota de leitura do bytecode (para o próximo card): neste arquivo o `ActionPush` (0x96) é
**comprimento UI16 + itens** (não `count`), e o `ActionConstantPool` (0x88) declara um count que não
bate com o número real de strings (ex.: sprite 868 diz 709, tem 49) — as strings terminam onde o
código começa (`96 02 00 08 00 1c`, `Push "0"; GetVariable`). O parser pronto está em
`/tmp/avm1c.py`.

---

## 5. Onde a cadeia para (o que ficou nomeado)

1. **Não para no host**: `player::advance 0x70502ba3` roda 1:1 com o frame do app; root != 0;
   `movie_root->vt[0x14](dt)` é chamado sem condição que falhe. Render segue até `present 2000`
   (`SWF3`, PNGs 900/1400/2000 = `1cfe5fed…`, o congelamento conhecido, alheio a este card).
2. **Para no lado AS**: depois de `flowstate: 3` o filme não emite mais `trace()` e não chama mais
   nenhum dos 30 nativos — nem os de poll (`getAccountLoginFlowState`), nem os de conta
   (`isLoggedInAccount`). É o comportamento de um `stop()` na timeline: o palco continua desenhado,
   o script daquele frame não repete.
3. **Instrumento que falta (próximo card, barato)**: dump dos dwords de `[root+0x08]` (sprite raiz)
   para ler o contador de frame e provar em que frame o `stop()` acontece; e watch em
   `0x70598ae0`-família (`updateIntervals`, `setInterval`) para decidir entre "timeline parada" e
   "timer do player morto". Se for setInterval, o driver natural é
   `setInterval(pollLoginStatus, N)` e o gate do subsistema de timers é o primeiro suspeito.

---

## 6. Instrumentos novos (OFF por padrão)

| knob | arquivo | o que mede |
|---|---|---|
| `SWFTICK=1` | `pool_swfnat.c` (ocupa `sub_004c570c`) | contador do frame do app, `player`, vtable, `vt[0x24]` (advance) + watch do advance, dwords do root, `dt` |
| `SWFNAT=1` | idem | contador por nativo dos 30 do bloco de login (tabela acima), com estado do flow na 1ª chamada e histograma a cada 2000 frames |

Extração da tabela nome→thunk (reproduzível):
`python3 - <<'EOF'` varrendo `.text` de `SwiffPlayer.dll` por `c7 45 bc <imm32>` seguido de
`68 <string .rdata>` — 379 pares; a lista do bloco de login está literal em `pool_swfnat.c`
(`g_sn_tab`).

---

## 7. Gates desta série

| rodada | bin | parâmetros | present | host faults | resultado |
|---|---|---|---|---|---|
| SWF1 | /tmp/bfh-gate65 | `FLOWEV=1 TXTT=1`, 200 s | 2000 | **1085** | reproduz o artefato do watch não instalado |
| SWF2 | /tmp/bfh-swfnat | `SWFTICK=1 SWFNAT=1 TXTT=1`, 200 s | 2000 | **1047** | advance 3999/4000; 4 nativos, 10 chamadas |
| SWF3 | /tmp/bfh-swfnat | `SWFTICK=1 TXTT=1`, 125 s | 2000 | **574** | advance 1999/2000; root estável; trace para em flowstate 3 |

Baseline do card: ~1508; >5000 invalida. Todas as rodadas abaixo do baseline; `rc=124` (timeout do
gate), sem SIGSEGV.
