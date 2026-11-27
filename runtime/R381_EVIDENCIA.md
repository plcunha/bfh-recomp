# R381 — card t_96a7b418: a **classe do template É instanciada**; o `0` era a **janela do HEAPSCAN**

Rodadas: T96A1 (GTRACE), T96A2 (janela corrigida), T96A3 (`FORCEHOST`),
T96A4 (`OBJSCAN`+PCO/câmera), T96A5 (binário novo, default corrigido, `CRTSTEST`),
T96A6 (vtable primária × secundária). Logs duráveis: `ev-t_96a7b418/`.

Binários:

| binário | md5 | uso |
|---|---|---|
| `/tmp/bfh-r367` | `2c5a35dbd8041e389888c71d779d433a` | T96A1–T96A4 (o do card pai, sem mudança) |
| `/tmp/bfh-t96a` | `b6f431f8c428403e0b962d76a85e2d1a` | T96A5–T96A6 (árvore atual + o conserto de janela deste card) |

`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto). Receita do gate
sem mudança: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, sem `NETMAXP`,
`pkill -9 -x exe` entre rodadas, `nice -n 19`, `flock` (1 writer).

---

## 0. Resultado em uma linha

**A premissa do card está refutada por medição.** `ObjectTemplate.create ObjectSpawner X`
**resolve a classe, chama o creator e DEVOLVE o objeto vivo**: 42 `ObjectSpawnerTemplate`
(`vt 0xdf9354`), 6 `ControlPointTemplate` (`0xdfb694`), 62 `SpawnPoint` (`0xdfa5b4`) —
exatamente as contagens de `ObjectTemplate.create` do `.con` do nível. Os `0` das rodadas
anteriores vinham de **um defeito do instrumento**: o `HEAPSCAN` varria
`0x10000000..0x18000000` e o heap convidado vai até `0x60000000` — os templates
nascem em **`0x19410690`+**, 20 MB **acima** do teto antigo.

---

## 1. O que acontece de verdade (T96A1, `GTRACE=51fdea,6dbd78`)

`0x51fdea` é o creator de `dice.hfe.world.ObjectTemplate.ObjectSpawner` (registro abaixo).
Ele é chamado **42 vezes** e, em todas, o objeto é criado e o `init` devolve `this`:

```
[gt]> 0051fdea ret=008603bf ecx=0000c364 esp=05fec6f4 a1=c5f3d9e1 a2=011fed40 a3=100a4920
[gt]  > 006dbd78 ret=0051fe2f ecx=194133c0 esp=05fec6c8 a1=0000c364 ...
[gt]  < 006dbd78 eax=194133c0            <- o castTo/init do objeto devolve o proprio objeto
[gt]< 0051fdea eax=194133c0              <- creator devolve objeto vivo (nao 0)
```

Leitura:

* `ret=008603bf` = o helper genérico de criação (`f_00860386`/`f_008603d8`,
  `mov ecx,[ebp+0xc]; mov edx,esi; call [ebp-0x38]` → `call [entry+0x20]`).
* `a2=011fed40` = o objeto de comando que o `ConsoleCommandManager::find` resolve para
  `"ObjectTemplate"+"create"` (o mesmo do card pai).
* `a3=100a4920` = **`ObjectTemplateManager`** (o singleton que o card nomeia).
* `ecx=0x0000c364` = **handle de tipo** da classe `ObjectSpawner` (é o valor de
  `[0xe9975c]`, o `id` da entrada do registro — ver §2).
* `ecx=194133c0` na entrada do `init` (`0x6dbd78`) é o objeto recém-construído
  (`new(0x31c)` + ctor `0x6db492`), e `eax=194133c0` na saída é o *resultado do cast*
  (`return this`), não `0` ⇒ o creator **não** cai no caminho de destruição.

> O `init` no slot `+0xC` da vtable é, na verdade, o **`castTo`/query por handle de tipo**:
> `0x6dbd78` compara o argumento com `[0xe78f80]`, `[0xe99564]`, `[0xe99574]`,
> `[0xe9986c]`, `[0xe65558]` e devolve `this`, `this+0x74`, `this+0x248`, `this+8` ou `0`.
> Como o handle passado é `0xc364` = `[0xe99564]`, casa no segundo teste e devolve `this`.
> (O mesmo formato aparece em `0x75a1de`/`0x75a231`, os `+0xC` de `0xe22cfc`/`0xe22ce0`.)

## 2. Onde a CLASSE é resolvida (estático, `gen-exe-C`)

*(item 1 da tarefa)*

O mapa de **comandos** (`[0x113199c]`, 3221 entradas) é outra coisa: ele resolve
`escopo+método` → objeto de comando. A **classe** vem de um **registro de classes**:

* **Tabela**: vetor de entradas de **0x24 bytes**
  `{ +0x00 id (handle de tipo), +0x04 std::string nome (0x1c bytes), +0x20 creator }`.
  * `f_00416c6a` (`fn_00410000.c:32033`) = ctor da entrada: `[esi]=id`,
    `[esi+4]=std::string(nome)`, `[esi+0x20]=creator`.
  * `f_0044c846` (`fn_00448000.c:19585`) = `push_back`: `(end-begin)/0x24` (`idiv 0x24`),
    cresce o vetor, copia a entrada.
* **Registro por classe** (roda no boot; é assim que `ObjectSpawner` entra):
  `fn_00588000.c:13697-13720` (`0x58ae9e..0x58aed1`):

  ```
  0058ae9e  push 0xd930d0                      ; "dice.hfe.world.ObjectTemplate.ObjectSpawner"
  0058aea6  call [0x12b9514]                   ; std::string ctor
  0058aeac  push 0x51fdea                       ; CREATOR
  0058aeb5  push dword ptr [0xe9975c]           ; handle de tipo (id da entrada)
  0058aec5  call 0x416c6a                       ; entry(id, nome, creator)
  0058aed1  call 0x44c846                       ; registro->push_back(entry)
  ```

  Seguem, no mesmo bloco: `Parachute` (`0xd93074`/`0x51fe9e`), `KitPart`
  (`0xd9304c`/`0x51fef8`), `ControlPoint` (`0xd92fc8`/`0x520006`, id `[0xe9976c]`).
  60 classes `dice.hfe.world.ObjectTemplate.*` estão registradas em 18 arquivos
  (`fn_005d0000.c`, `fn_005f0000.c`, `fn_00588000.c`, `fn_00608000.c`, …).
* **Creator** `0x51fdea` (`fn_00518000.c:38073`), forma idêntica em todas as classes:

  ```
  test edx,edx / je            ; edx != 0 -> 0 (nao cria)
  push 0x31c ; call new        ; tamanho da classe
  call 0x6db492                ; ctor derivado (grava a vtable 0xdf9354)
  push edi (handle) ; call [eax+0xc]   ; castTo -> subobjeto
  se 0: call [eax+8] (dtor) e devolve 0
  ```

  Ou seja: **retorno 0 + vtable-base** seria mesmo o caminho "init falhou e destruiu"
  (a leitura do Claude Code estava certa na *forma*), mas **esse caminho não é tomado**:
  o `init` devolve `this` (§1).

## 3. Por que as rodadas anteriores mediam `0` — a janela do HEAPSCAN

*(a causa raiz do card)*

`win32_ext.c:fj_heapscan_tick` varria `HEAPSCAN_LO..HI` com default
`0x10000000..0x18000000`. O heap convidado é **`[0x10000000, 0x60000000)`**
(`heap.c`: `GH_BASE=0x10000000`, `GH_LIMIT=0x60000000`) — o default cobria só os
primeiros **128 MB de 1,25 GB**. Os objetos do nível nascem acima disso.

T96A2 (mesmo binário `/tmp/bfh-r367`, só mudando a janela para `10000000..60000000`):

```
[scan] d=1200 vt=00df9354 obj=19410690  +4=00000000 +8=00df933c +c=00000000 +10=74e17b20
[scan] d=1200 vt=00df9354 total=42                  <- ObjectSpawnerTemplate (era "0")
[scan] d=1200 vt=00dfb694 total=6                   <- ControlPointTemplate  (era "0")
[scan] d=1200 vt=00dfa5b4 total=62                  <- SpawnPoint (ENTIDADE) (era "0")
[scan] d=1200 vt=00e9d6ec total=684                 <- o numero "666" de antes
[scan] d=1200 vt=00d7278c total=1  vt=00d6fb64 total=1   <- controles +
```

`+8=0x00df933c` é a **vtable secundária** de `ObjectSpawnerTemplate`
(RTTI: `.?AVObjectSpawnerTemplate@world@hfe@dice@@`) — objeto derivado construído
de verdade, não sobra de dtor. RTTI conferido para todos:

| vtable | RTTI (type descriptor) | rodada | total |
|---|---|---|---|
| `0xdf9354` | `.?AVObjectSpawnerTemplate@world@hfe@dice@@` | T96A2/5/6 | **42** |
| `0xdfb694` | `.?AVControlPointTemplate@world@hfe@dice@@` | T96A2/5/6 | **6** |
| `0xdfa5b4` | `.?AVSpawnPoint@hfe@dice@@` (entidade) | T96A2/5/6 | **62** |
| `0xdf90a4` | `.?AVObjectSpawner@world@hfe@dice@@` (entidade) | T96A3/5/6 | **42** |
| `0xdfb1f4` | `.?AVControlPoint@world@hfe@dice@@` (entidade) | T96A3/5/6 | **6** |
| `0xe06254` | PCO | T96A4/5 | **19** |
| `0xe9d704` | `.?AVObjectTemplate@…` (vtable **primária**, offset 0) | T96A6 | **0** |
| `0xe9d6ec` | `.?AVObjectTemplate@…` (vtable **secundária**, offset 8) | T96A2/6 | 684 / **575** |

### 3.1 Os "666 templates com a vtable-base" **não existem**

T96A6 (`HEAPSCAN=df9354,e9d704,e9d6ec,…`): `0xe9d704` (o que um `ObjectTemplate`
**vivo** teria em `[obj+0]`) dá **0**. Os acertos de `0xe9d6ec` têm `+4=0`, `+8=0` e
`+c` = ASCII (`0x72614279` = `"yBar"`, `0x6e5f6761` = `"agn_"`…), todos na mesma faixa
`0x174b5xxx..0x174c7xxx`, e o total **varia entre rodadas (684 → 575)**: é o dword
`0xe9d6ec` aparecendo **dentro de blobs de dados** (bytecode/strings), não instâncias.
O "666" era falso positivo do mesmo tipo do "1" que o card pai já havia derrubado.

## 4. Entidades (item 3 do card) — `FORCEHOST=1`

`Object.create` está dentro de `if v_arg1 == host` no `.con`; o cliente roda com
`v_arg1="client"` e pula o bloco. O knob `FORCEHOST=1` (card t_5b4f909d) reescreve o
argumento para `host` em `GameModes/*.con`. T96A3:

```
[forcehost] v_arg1 client -> host em "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GameLogicSettings.con"
[line] #183990 "   Object.create Trigger_TowerBirds" -> eax=00000000     (120 linhas, eax=0)
[scan] d=2400 vt=00df90a4 total=42     <- ObjectSpawner (ENTIDADE)
[scan] d=2400 vt=00dfb1f4 total=6      <- ControlPoint (ENTIDADE)
[scan] d=2400 vt=00dfa5b4 total=62     <- SpawnPoint
```

## 5. As contagens casam 1:1 com o `.con` do nível

`mods/bfheroes/GameModes/gpm_tdm/16/GamePlayObjects.con`:

| linha | nº no `.con` | objetos medidos |
|---|---|---|
| `ObjectTemplate.create ObjectSpawner …` | 42 | 42 (`0xdf9354`) + 42 entidades `0xdf90a4` |
| `ObjectTemplate.create ControlPoint …` | 6 | 6 (`0xdfb694`) + 6 entidades `0xdfb1f4` |
| `ObjectTemplate.create SpawnPoint …` | 62 | 62 (`0xdfa5b4`) |

Não é coincidência de ordem de grandeza: é **1:1**. Os GTRACE também dão 42 chamadas
ao creator de `ObjectSpawner`, e o `HEAPSCAN` 42 objetos.

`OBJSCAN` por `"WEST_CPNAME_SS_16_"` em `0x70000000..0x79000000` (arena de strings, o
ajuste que o card pedia) dá **0** — os nomes dos templates não ficam como string
`std::string` nessa faixa, então o critério de nome não serve de prova aqui; a prova é
a contagem por vtable + RTTI (acima).

## 6. O que NÃO fechou: a cena do mundo (item 4)

```
[census] present 2740: draws=46 shader=0 ff=46 ui=45 lines=1 rt=0 tris=1086 | vsc=0 mat=0
         | fx mat=0 vec=0 | xform V=0 P=0 W=0
[scan] d=1400 vt=00e1eb3c total=0          <- Camera: NENHUMA
[scan] d=1400 vt=00e06254 total=19         <- PCO (agora existem)
```

PNGs idênticos aos de sempre (`1cfe5fed…` / `e4f663df…`), `mat=0`, `V=P=W=0`.
Com **zero objetos `Camera`** não há view/proj para o renderer: a parede do render não é
a classe do template nem a existência de entidades — é a **câmera/view** (e o pipeline
de material, `mat=0`).

Tentei a rota que já existe no runtime (`FORCEVIEW`, card t_6473688a) e ela **piora**:

| rodada | knob | efeito medido |
|---|---|---|
| T96A7 | `FORCEVIEW=level` (instala às 1081) | install OK (`viewwatch: view=0x15cc4b30 vt=0x00d7278c`), mas o round cortou em 1080 — sem frame depois |
| T96A8 | `FORCEVIEW=level FORCEVIEW_AT=1080`, CLIT=420 | install em 1080 e **o jogo entra em laço de HUD**: 240 640 `[vsprintf_s] "Ingame/Scoreboard/Optionbar/option_active0.tga"`, último `[census] present 1080`, **nenhum present novo**, 608 host faults |

Ou seja: instalar o `ClientGameLogic` como view do laço de frame **não** desenha o mundo —
leva o engine para o caminho de HUD in-game sem view/proj. A parede real continua a montante
(**câmera**: `0xe1eb3c` = 0) e vira card separado. Este card fecha os itens 1–3.

## 7. Conserto permanente do instrumento

`win32_ext.c` (`fj_heapscan_tick`): default de `HEAPSCAN_HI` passou de `0x18000000`
para **`0x60000000`** (= `GH_LIMIT`), com comentário apontando o card.
`HEAPSCAN_LO/HI` continuam mandando quando setados. Validado em T96A5 **sem** `LO/HI`:

```
[scan] armado: 8 vtables, janela 10000000..60000000, at=1200 every=0
[scan] d=1200 vt=00df90a4 total=42   vt=00dfb1f4 total=6   vt=00dfa5b4 total=62
[scan] d=1200 vt=00df9354 total=42   vt=00dfb694 total=6   vt=00e06254 total=19
[scan] d=1200 vt=00d7278c total=1    vt=00d6fb64 total=1
```

## 8. Gate / não-regressão

| rodada | binário | knobs | host faults | presents | `[census]` | PNGs |
|---|---|---|---|---|---|---|
| T96A2 | `/tmp/bfh-r367` | + janela `10000000..60000000` | 914 | 48 | `present 2920: draws=46 ff=46 ui=45 mat=0 V=P=W=0` | 1cfe5fed/dc8d37e7/e4f663df |
| T96A3 | `/tmp/bfh-r367` | +`FORCEHOST=1` | 907 | 46 | `present 2780: draws=46 … mat=0 V=P=W=0` | idem |
| T96A5 | `/tmp/bfh-t96a` | default novo, `CRTSTEST=1` | **602** | 25 (CLIT=250) | `present 1520: … mat=0 V=P=W=0` | idem |
| T96A6 | `/tmp/bfh-t96a` | `e9d704`×`e9d6ec` | 602 | 29 | `present 1760: … mat=0 V=P=W=0` | idem |

* `[crt] selftest: PASS (0 failures)` (T96A5, `CRTSTEST=1`) — fopen/fread/fseek/ftell
  sobre `mods/bfheroes/Init.con`, mesmos valores do gate do card pai.
* `python/bf2/__init__.py` `612c2296…` intacto nas 6 rodadas.
* `[hle] UNIMPLEMENTED`: 6 nas rodadas com `/tmp/bfh-r367` (baseline do card pai) e **0**
  em `/tmp/bfh-t96a` — a árvore já tinha, em `win32.c`, os handlers de `_strlwr` e
  `basic_string::insert` (card t_7ed88b2a) posteriores ao `bfh-r367`. **Não é regressão
  deste card**: é diferença de árvore, declarada aqui.
* O binário novo inclui essas edições de terceiros (14:45) — `build_f3d.sh` recompilou só
  `win32_ext.c`; o resto veio do `/tmp/bfhrt4` compartilhado. `[linkholes]` do binário novo
  (100 indefinidos / 27 de módulo) é **igual em classe** ao do `bfh-r367`
  (101 / 28), conferido rodando `linkholes.sh` nos dois.

## 9. Armadilhas de medição (custaram rodada)

1. **`HEAPSCAN` default era 128 MB de um heap de 1,25 GB** → objeto existindo e `total=0`.
   Sempre que der `0` num vtable que deveria existir, medir com
   `HEAPSCAN_LO=10000000 HEAPSCAN_HI=60000000` **antes** de concluir "não existe".
2. **`0xe9d6ec` é a vtable SECUNDÁRIA** (`[obj+8]`) de `ObjectTemplate`; a primária é
   `0xe9d704` (`[obj+0]`). Procurar a secundária encontra blobs de dados. Se quiser "existe
   ObjectTemplate vivo?", procure `0xe9d704`.
3. **`Object.create` é host-only** (`if v_arg1 == host`); sem `FORCEHOST=1` o cliente
   não cria entidade nenhuma e o `.con` é pulado por projeto, não por defeito.
4. `AT` é em **dispatches** (CLIT≥250 para `AT=1200`) e `/tmp/<TAG>_client.log` é global —
   TAG única por card (T96A1..A6 aqui).

## 10. Arquivos

* `win32_ext.c`: default de `HEAPSCAN_HI` = `0x60000000` (+ comentário do card).
* Nada mais mudou no runtime. `bfh_easyweb.c`/`msvcp_str.c`/`win32.c` intactos nesta card.
* Binário de validação: `/tmp/bfh-t96a` (md5 `b6f431f8c428403e0b962d76a85e2d1a`),
  construído com `RT=/tmp/bfhrt-t96a OUT=/tmp/bfh-t96a ./build_f3d.sh`.
* Logs/matches: `ev-t_96a7b418/` (T96A1..T96A6 + `matchT96A3/5/6`).
