# R200 — o `[ui-space]` não era projeção do jogo: era o NOSSO fallback, e o número era o RUN inteiro

Card **t_a7f21738**. Rodadas: **R200A** (gate instrumentado), **R201A** (backtrace do draw em `present 900`
+ teclado roteirizado), **R202A** (clique do mouse no "OK" em 960), **R203A** (o mesmo clique em 1200).
Binário de medida **`/tmp/bfh-r200` / `r201`** (md5 `b74a3198a037dc0532ad5f8b5b5154b3` o primeiro);
gate **`/tmp/bfh-crt`** intocado (**`aef767ff4f507665567ddd2e9dd87597`**);
`python/bf2/__init__.py` intocado (**`612c22961dcc64fd13ed129175d6c4f7`**).
Nenhum shard/chunk instrumentado, nenhum patch na imagem do guest: só `com.c` e `bfh_gl.c`.

---

## 0. Resultado em cinco linhas

1. **A premissa do card está errada em um ponto que muda o diagnóstico.** O `[ui-space]` não lê projeção
   nenhuma: ele é o **nosso fallback de função fixa** (`com.c: draw_up`, `GLUIORTHO`) e `g_ui_draws`
   **nunca era zerado no present** — "16292 draws in ui space" era o **run inteiro**. O frame tem
   **15 draws / 596 tris**, dos quais **13** caem no fallback 1/16 px (não 16292).
2. **O jogo não envia transform NENHUM.** Medido por frame, em 1440 frames:
   `SetTransform(VIEW)=0`, `(PROJECTION)=0`, `(WORLD)=0`, `SetVertexShaderConstantF=0`,
   `ID3DXEffect::SetMatrix*=0`, `SetVector*=0`. Não há matriz para colar: **não existe** `SetTransform(PROJECTION)`.
3. **Quem escolhe UI × mundo é `prog && nel`** no `draw_up` do HLE. Nesta build o VS **está bound**
   (`vs=1, prog=yes`) mas **`nel=0`** em 100% dos draws (stride 16, só POSITION): o programa é o **stub vazio**
   do `D3DXCompileShader` do HLE (`0xFFFE0300, END`), então nenhum elemento da declaração mapeia para um
   registrador de entrada e **todo** draw cai na função fixa — inclusive os de mundo, se existissem.
4. **A cadeia do frame, medida (`BTAT=900`)**: `DrawPrimitiveUP ← RendDX9 sub_7018c493 ← sub_7018cc72 ←
   sub_7018cdab (SwiffRender) ← SwiffPlayer sub_705871b8 ← … ← exe sub_00406eca (front end)`. O frame é
   **100% SwiffPlayer (UI Flash)**; nada mais é submetido (rt=0, sem geometria de mundo).
5. **O muro do mundo agora tem endereço e gatilho**: a transição para o jogo. Ela **só acontece se o "OK"
   for clicado** — e aí é no frame do clique (2/2: R202A parou em 960, R203A em 1200): grava os `.con`,
   carrega o HUD ingame (`Ingame/Scoreboard/Optionbar/option_active0.tga`) e **o laço de frame morre ali**.
   Sem clique não há transição nenhuma: o laço apenas morre em `present ~1440` na enxurrada de faults.

**Gate: FAIL** (§6). O card pedia imagem não-UI; o que a medição mostra é que o mundo não é submetido
*nunca* — não é matriz de projeção errada.

---

## 1. Correção da medição do card (o número era do run, não do frame)

`com.c`, antes:

```c
static void com_ui_space_report(unsigned present){
    if (g_ui_draws == 0 || g_ui_max[0] < -1e29f) return;
    fprintf(stderr, "  [ui-space] present %u: %lu draws in ui space, ...", present, g_ui_draws, ...);
    g_ui_draws_last = g_ui_draws;          /* <-- e g_ui_draws nunca voltava a 0 */
}
```

Igual ao `g_tris` do R160: o contador **acumulava desde o boot** e a linha era impressa como se fosse do
frame. Prova aritmética com os números do próprio card: `16292 / 17994 = 90,5%` dos draws do run, e
`13 / 15 = 86,7%` dos draws *de um frame* — mesma proporção, ordem de grandeza diferente.

Conserto (R200): `com_census_frame()` reporta e **zera** a cada `Present` do swap chain
(`com_census_reset()`), e `bfh_gl.c` ganhou `g_tris_frame` (`metal_tris_frame()`), que é o que a linha
`[gl] present N: X draws, Y tris` agora imprime. Medido:

```
[gl] present 400: 12 draws, 376 tris, PNG written (1280x720)
[gl] present 900: 15 draws, 596 tris, PNG written (1280x720)
[gl] present 1400: 15 draws, 596 tris, PNG written (1280x720)
[census] present 1400: draws=15 shader=0 ff=15 ui=13 lines=0 rt=0 tris=596 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
[ui-space] present 1400: 13 draws in ui space, raw x=[-0.5 20479.5] y=[-1.0 15359.5] -> |x|max/1280=16.000 |y|max/720=21.333
```

**Um frame = 15 draws, 596 tris, 13 deles no grid 1/16 px.** O `16.000` de `|x|max/1280` é a assinatura do
grid do rasterizador Flash, não de uma projeção ortográfica que o jogo tenha setado.

---

## 2. Item 1 do card — quem escolhe UI × mundo

A decisão está em **`com.c: draw_up()`** e é uma só linha:

```c
const VSProg *prog = (g_cur_vs && g_cur_vs < MAXVS) ? g_vsprog[g_cur_vs] : 0;
...
if (prog && nel && stride && stride <= 256u && g_gpuvs && !lines){   /* caminho de shader */
...
if (prog && nel){   /* vs_run / constantes */   } else {            /* função fixa */
    ... if (mm > 1.5f) { uiunit = 16; ... }                          /* o fallback 1/16 px */
}
```

`nel` é o número de elementos da **declaração de vértice** que mapeiam para um registrador de entrada do
programa (`vs_input_reg`). Medido no fluxo real, por frame:

```
[census]   first ui draw: vs=0x00000001(prog=yes) decl=0x30001d10 ps=1 site=0x7001e428
[census]   ff draw: prog=yes nel=0 stride=16 lines=0
```

`prog=yes` (**o VS existe e tem programa registrado**) mas **`nel=0`** ⇒ o galho de shader nunca é tomado.
A causa do `nel=0` é o próprio HLE: `D3DXCompileShader`/compilação de efeito devolve
`{ 0xFFFE0300, 0x0000FFFF }` = `vs_3_0` + `END`, um programa **sem nenhum `dcl_`**, então não há registrador
de entrada para casar com a declaração. O comentário que estava no `draw_up` ("o WorldView do efeito não
chega aqui") descrevia o sintoma; a causa é esta, e ela é **anterior** à matriz.

Ou seja: **nesta build o caminho de shader é inalcançável por construção**. Todo draw — UI *e* mundo — passa
pela função fixa, e a função fixa só sabe desenhar o grid 1/16 px (fallback) ou o clip space dos quads que
já vêm prontos.

---

## 3. Item 1 do card — a matriz de projeção por frame (medida)

Quatro instrumentos novos, todos por frame, em `com.c` (o estado que o HLE **descartava**):

| o que | onde | medido em 1440 frames |
|---|---|---|
| `SetTransform(VIEW)` | `MID(SetTransform)`, ty=2 | **0 chamadas** |
| `SetTransform(PROJECTION)` | ty=3 | **0 chamadas** |
| `SetTransform(WORLD)` | ty=256..259 | **0 chamadas** |
| `SetVertexShaderConstantF` | `com.c` device | **0 chamadas** (`vsc=0`, `mat=0` em todo frame) |
| `ID3DXEffect::SetMatrix*` (slots 38/40/42/44/46/48) | `fx_call` | **0 chamadas** |
| `ID3DXEffect::SetVector*` (34/36) | `fx_call` | **0 chamadas** |

`[census] present N: … | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0` em **todos** os frames
reportados (1,2,3, 20, 40, … 1420). Não há 16 floats de `SetTransform(PROJECTION)` para colar porque a
chamada não existe nesta cena: o renderer nunca declara câmera nem projeção ao device.

Consequência direta para o card: **"projeção ortográfica 16×" não é estado do jogo** — é o `GLUIORTHO`
(`uw = uiunit*bb_w`) que o HLE sintetiza. Desligá-lo (`GLUIORTHO=0`) não mostra mundo nenhum; some a UI.

---

## 4. Item 2 do card — quem submete o frame (cadeia medida, não inferida)

`BTAT=<present>` (novo) imprime `guest_backtrace` no primeiro draw de fallback daquele frame. Em
`present 900`:

```
[census]   ff draw: prog=yes nel=0 stride=16 lines=0
  guest stack trace (esp=0x05feeb60):
    [ 0] 0x7018c4f8  (renddx9.dll sub_7018c493 + 0x65)     <- RendDX9 drawPrimitiveUP
    [ 1] 0x7018cda4  (renddx9.dll sub_7018cc72 + 0x132)
    [ 2] 0x7018cfe6  (renddx9.dll sub_7018cdab + 0x23b)     <- SwiffRender (batch)
    [ 3] 0x7058723c  (swiffplayer.dll sub_705871b8 + 0x84)  <- SwiffPlayer::render
    [ 4] 0x705d1c29  (swiffplayer.dll)
    [ 5] 0x7057f3f1  (swiffplayer.dll)
    [ 7] 0x70580739  (swiffplayer.dll)
    [18] 0x00406f12  (sub_00406eca + 0x48)                  <- o exe: frame do FRONT END
    [19] 0x00410275  [20] 0x00810c75 ...
```

E o funil no device (`COMWHO=1`), o mesmo em todas as rodadas:

```
[comwho] BeginScene    from 0x7001e4ce
[comwho] DrawPrimitive from 0x7001e428     <- FUN_1001e3fc: DrawPrimitiveUP + contador
[comwho] EndScene      from 0x7001e273
[comwho] Present       from 0x7001e2fe
```

**Quem decide UI × mundo, no jogo, é o estado do front end**: quem chama `SwiffPlayer::render` é
`sub_00406eca`, o frame do **front end**. Não existe, nesta rodada, nenhum outro produtor de geometria —
nem `DrawIndexedPrimitive`, nem `rt=0` (nenhum passe em render target): `[census] … rt=0` em todo frame.
O `Game::loadLevel`/render de mundo **não é chamado e não é cortado por matriz**: ele não é alcançado.

---

## 5. O muro do mundo: a transição para o jogo mata o laço de frame (gatilho medido)

O diálogo do frame 900/1400 é o "OK" do front end (§6). Roteirizando input (`BFH_MOUSE`, `BFH_KEYS`) o
gatilho ficou visível **e reprodutível**:

| rodada | clique do mouse | último present | o que acontece no frame do clique |
|---|---|---|---|
| R200A | nenhum | **1400** (morre ~1440) | — |
| R201A | nenhum (só teclado em 960/1000/1060) | **1400** | teclado **não** adianta a transição |
| R202A | `960:click:813,491` | **960** | grava `Soldiers/Default.con` + `mods/bfheroes/*.con`, carrega `Ingame/Scoreboard/Optionbar/option_active0.tga`, **para de apresentar** |
| R203A | `1204:click:813,491` | **1200** | idem, no frame do clique |

Duas de duas: **o frame em que o "OK" é clicado é o último frame apresentado**. Depois dele vem a
enxurrada de `[fatal] host fault` com a assinatura já conhecida do R180/R160
(`rdi=0x69a9a4 rsi=0x6991e5` — 254 916 ocorrências em R203A; `rdi=0x0 rsi=0x0` 411 432).

E os dois fins **não são o mesmo**: em R200A (sem clique) os `.con` **não** são escritos e o HUD ingame
**não** é carregado — o laço só morre em `present ~1440` na tempestade de faults. Ou seja, a transição para
o jogo não é automática: ela é **o callback do "OK"**, e é ali que o render de mundo começaria. Isso dá ao
próximo card um gatilho determinístico (clicar em `present 500`, por exemplo) em vez de esperar o acidente
de 1440.

**O caminho da morte, medido (R204A, `FAULTMARK=20000`, clique em 920):**

```
0x006991e5  (this do destrutor de container, = CÓDIGO: 0x6991ad+0x38)
 ← 0x00699ab7 (sub_006999f6  — o formatador com a deriva do manipulador, R180)
 ← 0x0069b120 (sub_0069b118  — deleting destructor)
 ← 0x004f260b (sub_004f2565  — GameClient::shutdown)
 ← 0x004f2ac9 (sub_004f29fb)
 ← 0x705d1c29 (swiffplayer.dll)          <- a AÇÃO DO FLASH (o clique no "OK")
 ← 0x008b990e (sub_008b98e9) ← 0x008b9971 (sub_008b9957)
guest eip=00699aad esi=006991e5 edi=f687a377 eax=d12ecfff  (fault addr = 0x7af7f44ecfff)
bytes em ecx=006991e5: 83 61 10 00 c3 … (código de sub_006990dc)
```

Ou seja: **o "OK" do diálogo é uma ação Flash que chama o shutdown do GameClient** (`0x4f2565`), e é o
destrutor de container corrompido do R180 (`this=0x6991e5`) que consome o laço. É o mesmo muro do R160,
agora com o gatilho e a cadeia de chamada nomeados.

Leitura: o "OK" não é um erro — é o **passo de entrada no jogo** (salvar settings + carregar HUD ingame).
É exatamente ali que o render de mundo começaria, e é ali que o cliente morre. O muro do mundo, portanto,
não está no renderizador: está na **transição** (`GameClient::shutdown` do R160 / frame corrompido do R180
— a mesma família, ainda com `rsi=0x6991e5` nesta rodada, mesmo com `MANIPARG=1 OPSAVEREG=1`).

---

## 6. Gate — FAIL, com o porquê medido

```
/tmp/match21/frame_0400.png  md5 f3a177d8cddae706bdef22ede7c9df42  1308719 B
/tmp/match21/frame_0900.png  md5 b787881f5900e17fe7f7ae8518ff1d82    63342 B
/tmp/match21/frame_1400.png  md5 b787881f5900e17fe7f7ae8518ff1d82    63342 B
/tmp/match22/frame_0400.png  md5 f3a177d8cddae706bdef22ede7c9df42   (idêntico)
/tmp/match22/frame_0900/1400 md5 b787881f5900e17fe7f7ae8518ff1d82   (idênticos)
```

Nenhum PNG novo: os md5 são os mesmos do card. O que o frame 1400 contém (verificado por visão no PNG):
fundo preto, um painel vermelho com a arte de dois personagens (nenhum texto, nenhum widget dentro dele)
e a palavra **"OK"** em (≈813, 491). É uma tela do **front end**, sem mensagem — o texto do diálogo não é
desenhado. `[ui-space]` continua reportando `raw x=[-0.5 20479.5]`, agora **por frame** (13 draws).

Por que o PASS é impossível neste card, medido e não suposto: (a) a geometria de mundo nunca é submetida
(§4), (b) mesmo que fosse, todo draw cai na função fixa com o grid 1/16 px porque **nenhum programa de
vértice real existe no HLE** (§2), e (c) a cena que introduziria o mundo (a transição) mata o laço de frame
no frame em que começa (§5).

---

## 7. O que ficou implementado (não é conserto de render; é conserto de MEDIÇÃO) e como reproduzir

`com.c`
* `com_census_frame(present)` + `com_census_reset()`: uma linha por frame com draws por caminho
  (`shader/ff/ui/lines/rt`), `tris` do frame, `vsc/mat`, `fx mat/vec`, `xform V/P/W`; as matrizes
  (SetTransform, constantes, efeito) impressas quando existirem. `CENSUS=0` desliga a linha.
* captura de `SetTransform` (VIEW/PROJECTION/WORLD) com **caller** (`c->eip`) — antes: `r=0`, nada guardado.
* contadores de `SetVertexShaderConstantF` (total e "forma de matriz", `sr==0 && n>=4`) com a matriz.
* contadores de `ID3DXEffect::SetMatrix*/SetVector*` com nome do parâmetro e a matriz.
* `BTAT=<present>`: `guest_backtrace` no primeiro draw de fallback daquele frame (nomeia o produtor).
* snapshot `prog/nel/stride/lines` do primeiro draw de fallback do frame (a razão do caminho UI).

`bfh_gl.c`
* `g_tris_frame` + `metal_tris_frame()`: a linha `[gl] present N: X draws, Y tris` imprime o **frame**,
  não o acumulado (o `g_tris` cumulativo continua existindo para `com_report`).

Reproduzir (script pronto `R201_pair.sh`, `BIN=`/`TAG=`/`BTAT=`/`BFH_MOUSE=`/`BFH_KEYS=`):

```bash
cd /root/bfh-work/bfh-runtime && TAG=R203A BTAT=900 BFH_MOUSE="1204:click:813,491" nice -n 19 ./R201_pair.sh
# servidor: MAPA=4 MAPB=4 python3 R100_server.py 18567 230 0x5A
# cliente : READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_QUIT=0
#           NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1
#           MANIPARG=1 OPSAVEREG=1 CENSUS=1 FXVEC=1 COMWHO=1
#           DRAWSEQ=1400 GLDUMP=400,900,1400,2000 GLDUMPDIR=/tmp/match21
```

| log | o que tem |
|---|---|
| `/tmp/R200A_client.log` | censo por frame + `[ui-space]` por frame + `[gl] present … tris` por frame |
| `/tmp/R201A_client.log` | idem + o `guest_backtrace` do draw (SwiffPlayer → front end) + teclado (não muda nada) |
| `/tmp/R202A_client.log` | clique em 960 → presents param em 960 |
| `/tmp/R203A_client.log` | clique em 1204 → presents param em 1200 (reprodutibilidade) |

Invariantes mantidos: `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `MANIPARG=1`, `OPSAVEREG=1`, sem `NETMAXP`,
`pkill -9 -x exe` entre rodadas, `nice -n 19`, 1 writer, `/tmp/bfh-crt` e `python/bf2/__init__.py` intactos.

---

## 8. Próximo card (o que a medição aponta, na ordem)

1. **Transição de entrada no jogo**: instrumentar o clique do "OK" → `sub_00406eca` e ver qual handler roda
   o `.con` + o HUD; é ali que o laço de frame morre. Alvo: fazer a transição **retornar** e o frame
   seguinte ser apresentado. Sem isso, não existe cena de mundo para renderizar.
2. **A corrupção ainda está viva**: `rsi=0x6991e5` aparece em R200A/R201A/R202A/R203A **com**
   `MANIPARG=1 OPSAVEREG=1` (254 916 faults em R203A) — a causa do R180 não foi a única fonte; o
   `FAULTSTOP`/`WATCHWRITE` no `[GameClient+0x120]` do R160 continua sendo o caminho.
3. **`nel=0` estrutural**: enquanto `D3DXCompileShader` devolver `vs_3_0+END`, todo draw é função fixa.
   Se algum dia a geometria de mundo chegar, ela vai precisar ou de shader real, ou de uma matriz de
   world/view/projection — que hoje **não existe em lugar nenhum** (§3).


---

## 9. Addendum (R205A/R206A) — `DTORGUARD=1`: o muro do destrutor de container cai, e o que aparece atrás dele

A cadeia do §5 tem um ponto exato de estouro: `sub_0069a970` (destrutor de container) chamado com
`this=0x006991e5` = **endereço de código** (`0x6991ad + 0x38`). Um container cujo `this` não é objeto de
heap **não tem o que destruir**. Knob novo `DTORGUARD=1` (em `t47_probe.c`, OFF por default) registra o
alarme e **pula** o corpo nesse caso — no pior caso deixa de liberar um objeto que nunca existiu.

Medido:

| rodada | input | DTORGUARD | último present | frames |
|---|---|---|---|---|
| R200A | — | — | ~1440 | 400, 900, 1400 (diálogo) |
| R204A | clique 920 | — | 920 | 400, 900 |
| **R205A** | clique 920 | **1** | **2920** | 400, 900, **1400, 2000** |
| R206A | teclado | 1 | ~1410 | 1000 |

```
[t47] container 0x69a970 entered with this=006991e5, expected 00000038 ... eip=00699aad
[t47] DTORGUARD: skipping container dtor with this=006991e5 (not a heap object; eip=00699aad)
[gl] present 2000: 15 draws, 596 tris, PNG written (1280x720)
[census] present 2920: draws=15 shader=0 ff=15 ui=13 ... | xform V=0 P=0 W=0
```

**O laço de frame sobrevive ao clique e ao shutdown** (1440 → **2920 presents**, o dobro). E o que aparece
atrás do muro é o diagnóstico do diálogo: a sequência de PNGs com o clique em 920 vira
**400 título (`f3a177d8`) → 900 diálogo (`b787881f`) → 1400 título de novo (`f3a177d8`) → 2000 diálogo de
novo (`b787881f`)**. Ou seja: o "OK" **fecha o diálogo e volta ao front end** — não entra no jogo. O diálogo
é o aviso de que o cliente **não está na partida** (o join do `FORCEJOIN` não é mantido pelo servidor; o
EABackend registra `Unknown inbound txn (tid 9 not found)`), e o cliente volta ao menu em vez de entrar.

Consequência para o próximo card: o render de mundo **não** está bloqueado pelo renderizador nem pela
transição — está bloqueado por **o cliente não ficar na partida**. Com `DTORGUARD=1` o laço já não morre;
o que falta é o estado de jogo (join mantido / `GameClient` vivo) que faz `sub_00406eca` (front end) dar
lugar ao render de mundo.

Gate: continua **FAIL** — os únicos frames são os dois conhecidos (título e diálogo), agora em ciclo.
