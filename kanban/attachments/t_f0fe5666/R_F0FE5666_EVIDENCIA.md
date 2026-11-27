# t_f0fe5666 — por que o Present para (e o que isso faz com o `mat`)

Binário instrumentado: **`/tmp/bfh-presstop`** (incremental sobre `/tmp/bfhrt4`, o mesmo objeto-dir do
`/tmp/bfh-gate65`). `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` **INTACTO**.
Binário de referência, intocado, usado como CONTROLE: **`/tmp/bfh-gate65`**.
1 writer (`flock /tmp/bfh_run.lock`, `R_21E7315F_pair.sh`). `CENSUS=1` em todas as rodadas.

---

## 0. Resposta em cinco linhas

1. **Ninguém "para de chamar" o Present: o frame do front end não é mais re-entrado.** O login/join
   completo faz o **ActionScript do filme** chamar um método do host que executa o **carregamento do
   nível inteiro de forma síncrona** (`Game::loadLevel 0x4e8f5f` → `LevelManager::startLevel
   0x51415e`, que devolve `al=1`, → a passada de `.con`/objetos do nível). Enquanto essa chamada não
   retorna, `0x406eca` (o frame), `0x4c5728` (beginRender) e `0x4c5775` (endRender, quem chama
   EndFrame+Present) **não são chamados de novo** — medido: `frames`, `begin` e `end` congelam no
   mesmo instante que `presents`.
2. **É uma única thread, e é swap-chain:** em todas as batidas do heartbeat o histograma por thread sai
   `tid<T> sw=N dev=0`. O `IDirect3DDevice9::Present` **nunca** é usado nesta build, e não existe troca
   de thread apresentadora.
3. **Não é thread morta nem `beginRender` devolvendo 0:** nas rodadas em que o nível NÃO é carregado o
   laço fica saudável por 600 s (`frames == begin == end == presents`, `ret0=0` o tempo todo, presents
   até 12 240 / 15 120).
4. **O carregamento não retorna: ele degenera e mata o processo.** No caminho determinístico
   (`FORCEJOIN`, rótulo abaixo) a passada do nível vira uma **tempestade de faults página-a-página**
   (`addr` andando de 0x1000 em 0x1000: **27 000** no binário novo / **42 000** no `bfh-gate65`) e termina
   em **SIGSEGV em guest `0x100000000` (4 GB) com `eip=0x009252e1` (`sub_009252af+0x32`, o walker de
   container)**. Antes do crash aparece o alvo de chamada bogado: `setLocalPlayer(0x4f5290)` chamado com
   `arg=0x009252e1 / 0x00925348 / 0xffffffff` (endereços de RETORNO usados como ponteiro de função).
5. **`mat=0` é consequência e não pode ser re-medido:** não existe frame depois do congelamento. O
   último frame apresentado é a **tela de loading** (`present 800` do GATE3: draws=46, ui=45,
   tris=1240; nos controles: draws=11, ui=9, tris=298). Terrain/Camera exigem um frame pós-load, que
   hoje não existe.

---

## 1. Instrumentos (novos, OFF por padrão) e o que cada linha prova

| linha | onde | o que mede |
|---|---|---|
| `[pp] frame presents=.. begin=.. end=..` | wrapper de símbolo de `sub_00406eca` (chamado **DIRETO** em 0x410113/0x410275 → `objcopy --redefine-sym` no `build_f3d.sh`, corpo vira `sub_00406eca_lifted`) | o frame do front end é re-entrado? e quantos Present por frame |
| `[pp] beginRender / endRender #N` | `dispatch_patch` em `0x4c5728` / `0x4c5775` (slots de vtable do `MainMenuLogic`, alcançados por dispatch indireto) | o begin do render abre (`ret=1`)? o endRender (que chama EndFrame+Present no renderer) é alcançado? |
| `[pp] PRESENT FROZEN` | dentro do frame: 60 frames sem Present novo | congela e imprime a **pilha guest** no ponto em que o frame está |
| `[pp] HB t=..s` (2 s, thread host) | `com_present_total/swap/threads()` + `bfh_cpu_ptr()->eip` | série temporal: presents por thread (swap x device), frames, begin/end, EIP do guest; depois de congelar, 12 amostras de pilha guest |
| `[pp] LOAD entry/exit` | `bfh_easyweb.c` (wrappers de símbolo de `0x4e8f5f` e `0x51415e` que já existiam) | **quem** entra no carregamento e **se** ele retorna (`al`) |
| `[load] obj=.. pending=..` (`LOADDBG=1`) | `win32_ext.c` (instrumento do R55, ligado nesta rodada) | a fila do loader drena ou fica pendurada (não acionou: o site de spin 0x685543 não é o caminho deste load) |

Arquivos tocados (nada em `python/bf2`): **novo** `pool_presstop.c`; 3 linhas em `com.c` (contador de
Present por thread + `com_present_total/swap/threads`); 2 chamadas em `main.c`; prints `PRESSTOP` em
`bfh_easyweb.c` (`0x4e8f5f`, `0x51415e`); `SRCS=` + o rename de `sub_00406eca` no `build_f3d.sh`.
`SRVDBG` **não** foi usado em nenhuma rodada de medida (é cunha de impressão; as rodadas de medida usam
só `PRESSTOP`/`LOADDBG`/`FORCEJOIN`).

---

## 2. Rodadas (todas `GLDUMP` em `/tmp/match_ppN`, PNGs anexados)

| rodada | binário | extras | duração | presents | faults | nível carrega? | desfecho |
|---|---|---|---|---|---|---|---|
| PP2 | bfh-presstop | FLOWEV NOTIFY FLOWDRIVE SLOGIN PRESSTOP **SRVDBG** | 600 s | **12 340** (não para) | 3 874 | **não** | timeout 124 |
| PP3 | bfh-presstop | idem PP2 + CIGATE CICLI WRFIELD ARCHDBG | 600 s | **15 000** (não para) | 3 556 | **não** | timeout 124 |
| PP4 | **bfh-gate65** | FLOWEV NOTIFY FLOWDRIVE SLOGIN (idêntico ao GATE3) | 600 s | **15 120** (não para) | 3 555 | **não** | timeout 124 |
| GATE3 (card pai) | bfh-gate65 | FLOWEV NOTIFY FLOWDRIVE SLOGIN | 280 s | **800 e para** | 432 | **SIM (natural)** | timeout 124 |
| PP7 | bfh-presstop | FLOWEV NOTIFY FLOWDRIVE SLOGIN PRESSTOP LOADDBG + **FORCEJOIN=1 FJAT=400 FJSRV=350** | ~240 s | **351 e para** (52 batidas) | **27 000** | **SIM (shim)** | **SIGSEGV rc=139** |
| PP8 (controle) | **bfh-gate65** | igual ao PP7, **sem** PRESSTOP/LOADDBG | 600 s | **340 e para** | **42 000** | **SIM (shim)** | timeout 124, tempestade |

O congelamento é **raro no caminho natural** (1 em 4 rodadas com a config do GATE3) e **determinístico
com `FORCEJOIN=1`** — um shim ROTULADO (intercepta `GSIsServer`→0 e chama o start-game `0x408d3b` uma
vez em `FORCEJOIN_AT`), que percorre o **mesmo** caminho de carregamento do nível. O **PP8** prova que o
desfecho (tempestade + crash) **não é da instrumentação**: o binário ORIGINAL, sem PRESSTOP, faz o
mesmo.

---

## 3. Medição 1 — o contador de Present por thread e o ponto onde ele cessa

PP7 (`FORCEJOIN`, tonga em present 351):

```
[pp] HB t= 68.0s presents=351 swap=351 frames=349 begin=348(ok=348 ret0=0) end=348 eip=0x004032bf | tid1944716 sw=351 dev=0
[pp] HB t= 70.0s presents=351 swap=351 frames=349 begin=348(ok=348 ret0=0) end=348 eip=0x00809596 | tid1944716 sw=351 dev=0
...
[pp] HB t=146.0s presents=351 swap=351 frames=349 begin=348(ok=348 ret0=0) end=348 eip=0x70141bcb | tid1944716 sw=351 dev=0
```

* **52 batidas (104 s) com `presents=351`**, depois o crash — o Present não "cai" devagar: ele para
  de uma vez, e **`frames` (349), `begin` (348) e `end` (348) param no mesmo instante**. Ou seja, o
  frame do front end **não é re-entrado**; não há "beginRender devolvendo 0" (`ret0=0` até o fim).
* **Um único `tid`, `dev=0`** em todas as batidas: todos os Present vêm do `IDirect3DSwapChain9::Present`
  da thread principal (o device `IDirect3DDevice9::Present` continua com **0** chamadas).
* O mesmo padrão no GATE3 natural: `present 800` é o último `[census]`; `frames/begin/end` não voltam.

## 4. Medição 2 — onde a thread está quando o Present para (a pilha)

Primeira amostra depois do congelamento (PP7):

```
[pp] HB FROZEN 1 beats (presents=351): amostra da pilha guest:
    guest stack trace (esp=0x05feb904):
      [ 0] +0x0020  return 0x005e13f4   (sub_005e1392 + 0x62)
      [ 1] +0x003c  return 0x0092ae5f   (sub_0092ae43 + 0x1c)
      [ 2] +0x0044  return 0x005d082f   (sub_005d0824 + 0xb)
      [ 3] +0x0058  return 0x705b9c03   (swiffplayer.dll sub_705b9c03)
      [ 4] +0x0068  return 0x7050b6b7   (swiffplayer.dll sub_70506064 + 0x5653)
      [ 5] +0x0074  return 0x7050b6b7   (swiffplayer.dll sub_70506064 + 0x5653)
      [ 6] +0x0078  return 0x00762f52   (sub_00762f1b + 0x37)
      [ 7] +0x007c  return 0x7056dbff   (swiffplayer.dll sub_7056db16 + 0xe9)
      ...
```

Acima do exe estão **quadros do SwiffPlayer = a máquina AVM1 executando o ActionScript do filme**;
embaixo, o exe (`0x5e1392`, `0x92ae43`, `0x5d0824`, `0x762f1b`) executando o carregamento. Durante o
congelamento as linhas `[script] vt+0x18 ... path="Objects/..."` continuam saindo **na mesma cadeia**
(`[5] sub_004b4077+0x13` = handler do EABackend → `[4] sub_00841265+0x18e` → console → `[0]
sub_0080c413+0x32` = loader): **1 164 `.con` distintos** carregados só na janela congelada do PP7
(1 252 no GATE3). O `eip` do guest muda a cada 2 s → **a thread está progredindo, não está em spin**.

## 5. Medição 3 — o carregamento entra e "termina" (mas o trabalho continua) e depois ele morre

```
[pp] LOAD entry: Game::loadLevel(0x4e8f5f) this=0x1c329c10 level="seaside_skirmish"
[pp] LOAD entry: LevelManager::startLevel(0x51415e) this=0x1d819870 level="Levels/seaside_skirmish/"
[pp] LOAD exit: startLevel -> eax=0x40445501 al=1
[pp] LOAD exit: Game::loadLevel -> al=1
```

`startLevel` **retorna sucesso** e o `loadLevel` também; o que continua depois disso é a passada dos
objetos/`.con` do nível (a mesma pilha), ainda **dentro da chamada vinda do filme** — o frame não volta
enquanto ela não termina. Ela não termina:

```
[fatal] SIGSEGV addr=0x79c4b3800000  g_mem=0x79c3b3800000 GSZ=0x100000000
[fatal] guest eip=0x009252e1 esp=0x05feea6c ebp=0x2adf6cd8
    guest stack trace (esp=0x05feea6c):
      [ 0] +0x0000  return 0x009252e1   (sub_009252af + 0x32)
      [ 1] +0x0004  return 0x00925348   (sub_009252af + 0x99)   (idem 0x925348 em vários níveis)
```

`addr = g_mem + 0x100000000` = **guest 0x100000000 (4 GB, o primeiro endereço fora da janela guest)**;
`eip=0x009252e1` é `sub_009252af+0x32`, o **walker de container** (percorre `[ecx+0x98]..[ecx+0x9c]`
chamando `vt+0x38`/`vt+0x40` de cada elemento). Antes disso o próprio log mostra o alvo bogado (PP8,
binário original):

```
[lp] **setLocalPlayer(0x4f5290) CALLED** #1 this=0x100a7990 arg=0x00925348 ret=0x009252e1
[lp] **setLocalPlayer(0x4f5290) CALLED** #2 this=0x100a7990 arg=0xffffffff ret=0x009252e1
[lp] **setLocalPlayer(0x4f5290) CALLED** #17 this=0x100a7990 arg=0x009252e1 ret=0x009252e1
```

i.e. **endereços de retorno (`0x009252e1`/`0x00925348`) viraram ponteiro de função/argumento** — é a
fonte da caminhada que estoura os 4 GB. A "fault silencioso na thread" da pergunta existe e é esta:
**tempestade de faults recuperada pelo pager** (`addr` step 0x1000; PP7: 27 000, PP8: 42 000, e o censo de rips do
`[faulttotal]` mostra 2 rips concentrando tudo), não um fault que mata a thread na hora.

## 6. Medição 4 — os controles (o que NÃO é a causa)

PP3 (600 s, login completo, sem entrar no load):

```
[pp] HB t=488.2s presents=12131 swap=12131 frames=12131 begin=12130(ok=12130 ret0=0) end=12130 eip=0x7001e2fe | tid1923201 sw=12131 dev=0
```

`frames == begin == end == presents` e `ret0=0` em **todas** as batidas: o laço de frame, o beginRender
e o endRender seguem saudáveis; o Present só para quando o load começa. PP4 (binário original, 600 s)
vai a **15 120 presents** sem parar (faults 3 555, abaixo de 5 000). Logo: não é `player+0x14 == 0`, não é `0x4c5728` devolvendo 0,
não é thread morta, não é Present pelo device.

## 7. Sobre o `mat` e o PNG

* Não há frame depois do congelamento ⇒ **`mat`/`xform` não podem ser re-medidos** depois do load; o
  `[census] mat=0` do último frame é a **tela de loading/UI** (GATE3: draws=46, ui=45, tris=1240).
* **Achado lateral que o gate precisa saber**: nos controles de 600 s o PNG `frame_2000` sai
  `2693ba32…` — md5 **novo** (fora da lista de excluídos) —, mas a diferença é **598 px numa região de
  61×13 em (532,297)**, texto; o resto do frame é idêntico ao `1cfe5fed…` e o censo daquele frame é
  `draws=11 ui=9 mat=0`. Ou seja: **"md5 novo" pode ser cumprido por mudança de texto, sem Terrain nem
  Camera** — o item (b) precisa de `mat≠0`/`xform≠0`, não de md5.

---

## 8. O que fica aberto (card seguinte, com endereço)

1. **O crash do carregamento**: `setLocalPlayer(0x4f5290)` recebendo `0x009252e1`/`0x00925348` como
   argumento (endereços de retorno usados como ponteiro) → `sub_009252af` (walker de container) →
   `addr = g_mem + 0x100000000`. A pergunta é "quem chama 0x4f5290 por ponteiro, e por que o alvo é o
   endereço de retorno de `sub_009252af`" — provável vtable/`dispatch` corrompido na pilha do load.
2. **Por que o congelamento natural é raro** (1/4): nas rodadas sem load o join nunca completa; com
   `FORCEJOIN` completa sempre. Medir a condição de corrida (mensagem do servidor × estado do front end)
   é o caminho para reproduzir sem shim.
3. `LOADDBG` não acionou (o loader deste caminho não é o laço `Sleep(10)` de `0x68550c`) — se o card
   seguinte quiser a fila do loader, o ponto de medida é outro (a passada dos `.con` já instrumentada
   em `bfh_easyweb.c` dá a taxa).
