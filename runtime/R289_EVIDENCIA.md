# R289 (card t_628e006d) — o storm de 201k faults: é o **walk do container destruído** rodando 200 mil vezes, não libGL; e o gate passa no frame 1920 com o soldado medido **antes** do join

Binário de medida **`/tmp/bfh-fault`** (594 707 688 B, `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-fault ./build_f3d.sh`;
shards do R282 + `main.c` novo). `python/bf2/__init__.py` intocado — md5 `612c22961dcc64fd13ed129175d6c4f7`.
Saída crua em **`R289_GATE.txt`**. Rodadas: **R284A** (FAULTSTOP pequeno), **R284B**, **R285A**,
**R286A/B/C**, **R287A**, **R288A**, **R289A/B** e o autoteste **FT_0 / FT_DEFAULT**.

---

## 0. Resposta curta

1. **O storm não é libGL.** Todos os rips do storm resolvem para **`/tmp/bfh-fault` (nosso binário)** —
   `FAULTSTOP` imprime `/tmp/bfh-sold(+0x14e47165)` para a família inteira (R284A), nunca `libGL`/`llvmpipe`.
   O `rip=0x5a45…` do log do orquestrador está na mesma região porque é o **próprio binário + o heap dele**
   (594 MB de `.text`), não uma biblioteca de driver.
2. **A família de rips é o destrutor de container.** Os 5-6 rips da família (passo **0x2bc** entre eles,
   idêntico no log dele e nos meus) aparecem **colados** no alarme `[t47] container 0x69a970 entered with
   this=006991e5, expected 00000038`, com a pilha do guest
   `sub_006999f6` ← `0x69b118` (deleting dtor) ← **`sub_004f2565 GameClient::shutdown`** ← `sub_004f2f42`.
   O `rdi` deles é **lixo**: `0x33c18bc3`, `0xc3104889`, `0x890889c9`, `0x48890448`, `0xc488908` — os mesmos
   valores, byte a byte, no log dele e no meu. **É o walk de um container já liberado.**
3. **O storm é esse mesmo walk amplificado**: no POOL_G o rip dominante ficou **200 969 vezes** com
   `rdi=0x0` e `rsi` fixo — o ponteiro de elemento **nulo**. E `addr = g_mem + rdi` (medido:
   `0x7bfcd6a18bc3 − 0x33c18bc3 = 0x7bfca2e00000 = g_mem`), ou seja **cada fault é uma página de 4 KB
   de lixo sendo commitada** pelo pager de demanda: 200k faults ≈ 800 MB de janela do guest consumida.
4. **O gate passa** na receita com as Regras do próprio card (`FORCEJOIN_QUIT=0`): **655 host faults**
   (< 1000), presents **420 → 1920**, `NO_CREATED_SOLDIERS=0`, `popup_ok=0`, `GameClient::shutdown=0`,
   `getSoldierCount → 1` e o herói desenhado **em present ~820, ANTES do join** (dispatch 900).
5. **O 1º fault do log (linha 18 dele) não é o storm nem driver**: é o pager commitando uma página de
   guest baixa. R289A linha 20: `rip=0x589e29b12129 rdi=0x0 rsi=<pilha do host> addr=0x7fa92da00521`;
   com `g_mem = 0x7fa83da00000` (o 2º fault do mesmo run é `addr=0x7fa83da00068` = guest 0x68), o
   endereço é **guest 0x0F000521** — o primeiro commit de uma página de rascunho do boot, antes do
   DllMain do dice_py. `rdi=0x0` ali é só um registrador, não o ponteiro do fault.
6. **O run do orquestrador não é comparável**: o log dele **não tem** a linha da correção do R282
   (`front end: 1 soldado(s) preservados no ClientInterface`) — binário anterior — e o render dele em
   present 400 já estava quebrado (`12 draws, 130 306 tris` contra **12 draws / 376 tris** aqui). Com o
   render quebrado e o `ClientInterface` não preservado, `130k tris` e um walk sobre container liberado
   são o mesmo sintoma de estado, não um baseline.

---

## 1. Task 1 — o storm: identidade medida

### 1.1 Onde ele NÃO está

`FAULTSTOP=50` (R284A) parou no primeiro loop e imprimiu a pilha do host com `dladdr`:

```
/tmp/bfh-sold(+0x14e3b77a) /lib/…/libc.so.6(+0x45330) /tmp/bfh-sold(+0x14e47165) …
[faultstop] same host rip 0x5de6865e3165 faulted 50 times (fault addr=0x782cd29b3017)
[faultstop] guest eip=0x70568c72 …  (pilha: swiffplayer → renddx9 → sub_004032ac → …)
```

Todo rip de fault é **offset dentro de `/tmp/bfh-sold`**; nenhum frame em `libGL`/`libGLESv2`/`llvmpipe`.
A leitura "`rip=0x5a45…` é libGL" era só o endereço alto do binário de 594 MB (o heap do processo começa
logo depois do `.bss` dele: `rsi=0x5a462688f7e0` é heap, não Mesa).

### 1.2 A família de rips e o chamador

No log do orquestrador (POOL_G) os 5 rips com `rdi` = bytes de código aparecem em sequência, passo 0x2bc.
Aqui, na rodada que **passa** (R289B), a mesma família aparece com os **mesmos `rdi`**:

```
[fatal] host fault rip=0x55bd42898deb rdi=0x33c18bc3 rsi=0x55bd770bf7e0 addr=0x7bfcd6a18bc3
[fatal] host fault rip=0x55bd428990a7 rdi=0xc3104889 rsi=0x0              addr=0x7bfd65f04889
[fatal] host fault rip=0x55bd42899363 rdi=0x890889c9 rsi=0xb0002000       addr=0x7bfd2be889c9
[fatal] host fault rip=0x55bd4289961f rdi=0x48890448 rsi=0x0              addr=0x7bfceb690448
[fatal] host fault rip=0x55bd428998db rdi=0xc488908  rsi=0x0              addr=0x7bfcaf288908
[t47] container 0x69a970 entered with this=006991e5, expected 00000038 (dtor this=00000000 depth=0)
   guest stack: [0] sub_006999f6+0xc1  [1] sub_00c3817b  [2] sub_0069b118 (deleting dtor)
                [3] sub_004f2565 (GameClient::shutdown)  [4] sub_004f2f42 …
```

Três fatos:

* **`addr` = `g_mem` + `rdi` (o `rdi` É o ponteiro de guest).** `0x7bfcd6a18bc3 − 0x33c18bc3 =
  0x7bfca2e00000` e a mesma base sai dos outros quatro — ou seja `g_mem = 0x7bfca2e00000` nesta rodada.
  O acesso é ao **endereço de guest `rdi`**, que é lixo: o walk trata o conteúdo do
  container como ponteiro e o pager de demanda **serve** o fault (commita 4 KB zerada) em vez de matar.
* **O `this` do container é lixo** (`0x006991e5`, esperado `0x38`) no instante exato da família: é o mesmo
  container `0x69a970` do `GameClient::shutdown` documentado no R84/R160/R255 — o front end já foi
  destruído por `0x408d3b`, então o teardown percorre memória liberada.
* **O storm é o 6º call site dessa família com o elemento nulo**: `rdi=0x0` e `rsi` fixo, 200 969 vezes,
  cada uma commitando uma página (`addr` = `g_mem+0`). O `0x0` é o **argumento nulo** — o ponteiro de
  elemento do container, não um ponteiro de driver GL.

### 1.3 Por que a contagem varia três ordens de grandeza

Medido nesta sessão, tudo no binário atual e com a receita do card (só o knob de quit muda):

| run | `FORCEJOIN_QUIT` | binário | host faults | presents ≥ 400 | fim |
|---|---|---|---|---|---|
| R285A | **default (=1)** | bfh-sold | **379** | 420…840 (14 no total) | quit no dispatch 900 → teardown preso em `0x860609` → watchdog 8 s, exit 0 |
| R286B | default (=1) | bfh-sold (+FAULTSTOP=5000) | **377** | 420…840 | idem |
| R286C | default (=1) | **/tmp/bfh-r257** (pré-R282) | **380** | 420…840 | idem |
| R284B | **0** (Regra) | bfh-sold | **641** | 900…1860 | timeout do par |
| R286A | 0 | bfh-sold (+SWFAPI/TXTT) | **683** | 900…1860 | timeout |
| R289A | 0 | **bfh-fault** | **655** | 420…**1920** | timeout |
| R289B | 0 (+FAULTLOG=1) | bfh-fault | 12 impressos + 4 blocos | 900…1920 | timeout |
| POOL_G (orquestrador) | **1** | build **sem** a correção do R282 | **201 357** | 840 (morre) | teardown não termina |

Leitura: **o storm mora no caminho do quit forçado**, que o card usa na linha do gate mas proíbe na Regra
(`FORCEJOIN_QUIT=0`). Com a Regra aplicada não existe teardown: o laço de frame continua, o cliente passa
de 900 e para de haver storm. Nenhuma das 5 rodadas com quit no binário atual reproduziu 201k (377-380) —
o número dele vem somado a um build sem o R282 e a um render já quebrado em 400.

### 1.4 Conserto durável: o termômetro não pode ser 200k linhas

`main.c`: **`FAULTLOG=<cap>`** (default **5000** — uma rodada sadia aqui tem no máximo 683 faults e 595 num
único rip, então o comportamento antigo não muda), mais `addr=` na linha e `[faulttotal]` a cada 1000:

* cada rip tem contador e teto; ao bater o teto o handler imprime **uma** vez o bloco de identificação
  (guest eip/esp/ebp + pilha do guest + pilha do host + faixa de addrs) e **cala aquele rip** — o fault
  continua sendo **servido**, o guest não muda de comportamento;
* `[faulttotal]` mantém o total real legível (o `grep -c "host fault"` deixa de ser o único termômetro);
* **`FAULTTEST=<n>`** (autoteste, off por padrão) produz `n` faults no mesmo rip/addr, sem depender de
  reproduzir o storm, para provar o instrumento.

A/B do autoteste (`FAULTTEST=200000`, 200k faults no MESMO rip/addr):

```
FAULTLOG=0 (antigo)   : 201 782 linhas, 200 121 "host fault", 0 faultsum     <- a patologia do POOL_G
FAULTLOG default(5000):   7 250 linhas,   5 321 "host fault", 2 faultsum, 200 [faulttotal]
   [faultsum] rip=0x5f15bcb5979f bateu o teto de 5000 linhas: guest eip=… | addrs 0x73f89d700000..0x73f89d700000
   [faulttotal] 200000 host faults ate agora, 1 rip(s) distintos: 0x5f15bcb5979f x200000
```

28× menos log, com a identificação que faltava — e o total continua auditável.

---

## 2. Task 2 — o teardown preso e o frame 900+

O `0x860609` (erase de container) **só é alcançado com o quit forçado** (R285A/R286B/R286C: teardown não
termina em 8 s, watchdog sai com código 0, presents param em 840). Com `FORCEJOIN_QUIT=0` — a Regra do
card — o engine não entra no caminho de quit, então o problema não aparece e o run **não para**: R289A
apresenta 420…1920.

E o dado do soldado fica **melhor** do que a alternativa que o card oferecia, porque é medido nas duas
pontas no mesmo run (R289A):

```
present ~820 (front end, ANTES do join):
   [swfret] getSoldierCount -> 1 (0x00000001)          (2x)
   "Number of soldiers: 1." / "Adding soldier name: POCHero." / "Soldier( mcSoldierEntry1 ) is selected."
dispatch 900 (o join):
   <-O EGAM {TID=9, …}                                  (aceito: NETOPIMPL_TXN=9)
   [forcejoin] front end: 1 soldado(s) preservados no ClientInterface 139b8db0 -> 15875550
   GM: Received join complete for player 0. / GM: Sent roster ack to host.
popup WEST_FE_NO_CREATED_SOLDIERS = 0 ; popup_ok = 0 ; GameClient::shutdown = 0
```

Isto é a prova pedida em (c): a lista está **cheia antes** do join (820) **e** o join está efetivado
(EGAM aceito + roster ack + soldado preservado na troca de `ClientInterface`), e o popup não aparece.

---

## 3. Gate

| critério | medido (R289A) | veredito |
|---|---|---|
| (a) `grep -c "host fault"` < 1000 | **655** (era 201 357) | **PASSA** |
| (b) cliente passa do frame 900 | 420 480 540 600 660 720 780 840 **900** 960 … 1860 **1920** | **PASSA** |
| (c) `NO_CREATED_SOLDIERS` = 0 **com** o join efetivado | popup 0, `popup_ok` 0, `shutdown` 0, `getSoldierCount→1` em 820, EGAM `<-O`, roster ack | **PASSA** |
| PNG md5 novo / `SetTransform(PROJECTION) ≠ 0` | não: 400=`f3a177d8`, 900=`dc8d37e7`, 1400=`dc8d37e7`; `SetTransform` 0 ocorrências, `xform V=P=W=0` | sem mundo ainda |

`[census]`: 400 = `12 draws / 376 tris` (render sadio — contra os `130 306 tris` do run do orquestrador);
900 e 1400 = `37 draws / 28 ui / lines=4 / 656 tris` (CharacterSelection com o herói).

## 4. O que ficou aberto / o que eu NÃO afirmo

* **Não reproduzi os 201k** no binário atual: 5 rodadas no caminho do quit (3 binários) deram 377-380. O
  que está provado é a **identidade** da família (walk de container liberado, `addr = g_mem + rdi`) e a
  **amplificação** (200 969 × o mesmo rip com `rdi=0x0`). O run dele tem marca de build antigo e render
  quebrado em 400, então tratar os 201k como baseline do binário atual é o erro que o próprio card aponta.
* **Não mexi no walk do container** (`0x6999f6`/`0x69b118`): `DTORGUARD=1` já pula o dtor quando o `this`
  não é objeto de heap e o resíduo (5 faults de lixo por rodada) é paginação, não laço. Guardar o walk sem
  conseguir reproduzir o storm seria trocar um comportamento medido por uma hipótese não medida.
* Próximo passo natural (não feito aqui): `FORCEONLEVEL`/mundo — o gate ainda termina na seleção de herói
  (`dc8d37e7`), sem `SetTransform(PROJECTION)`.

## 5. Arquivos

| arquivo | conteúdo |
|---|---|
| `/tmp/bfh-fault` | binário com `FAULTLOG`/`FAULTTEST` + shards do R282 |
| `R284_pair.sh`, `R285_pair.sh` | pares (gate com SCRIPT/QUIT=0, e gate "verbatim" com quit default) |
| `R289_GATE.txt` | saída crua do gate, do A/B do autoteste e da distribuição de faults |
| `/tmp/R284A_client.log` | FAULTSTOP=50: pilha do host provando que os rips são do binário |
| `/tmp/R285A_client.log` | gate verbatim (quit default): 379 faults, para em 840, teardown preso |
| `/tmp/R289A_client.log`, `/tmp/R289B_client.log` | gate PASS (655 faults; e com FAULTLOG=1) |
| `/tmp/FT_0.log`, `/tmp/FT_DEFAULT.log` | autoteste 200k faults: 201 782 vs 7 250 linhas |
| `R289_frame0400_logo.png`, `R289_frame0900_hero.png` | frames 400 (`f3a177d8`) e 900 (`dc8d37e7`) |
