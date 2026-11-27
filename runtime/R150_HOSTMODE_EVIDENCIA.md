# R150 — card t_5b4f909d: o caminho fecha, o Console executa o script, e a razão de
# "0 entidades" é o GATE `if v_arg1 == host` (o cliente não cria nada por desenho)

> **Nota de contexto.** Este arquivo foi escrito pelo run **150** desta task, que o
> dispatcher marcou `crashed` (`heartbeat` recusado) enquanto o run **152** — uma
> duplicata — passou a ser o dono do card. As medições abaixo são reais e os
> binários/logs existem em `/tmp`; nada aqui é estimativa. O run 152 e o João podem
> consumir isto. Todos os knobs novos são opt-in (`CONDBG`, `HOSTMODE`), então o
> gate sem env não muda.

Binários (todos construídos de `/root/bfh-work/bfh-runtime` pelo `build_f3d.sh`):

| binário | md5 | conteúdo |
|---|---|---|
| `/tmp/bfh-r334` | `5f94848f02045aba11b795ee358ab773` | **idêntico** a `/tmp/bfh-m40`: a fonte já continha o fix da vbtable/`sputn` |
| `/tmp/bfh-r335` | `f34be7380f64302b53337d56491fdb97` | + probe do objeto devolvido por `FileManager::vt+0x18` |
| `/tmp/bfh-r336` | (ver build_r336) | + `CONDBG=1` (getline do .con) |
| `/tmp/bfh-r337` | `631a9cee09ab86081d5f0c21069650e3` | filtro do `CONDBG` por stream de 73 639 B |
| `/tmp/bfh-r338` | `534dc9a3513a171cb17a612a92fedbfa` | + `HOSTMODE=1` (força `LevelManager::vt+0x158` = 1) |

`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto, conferido no fim).

---

## 1. DEFEITO 1 — FECHADO: o laço monta o nome completo e o `open` recebe o caminho

Rodada **R334A** (`BIN=/tmp/bfh-r334`, `FORCELEVEL=1 FORCELEVEL_GAME=1
FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1
FILEDBG=1`, `CLIT=140`): **439 host faults / 42 presents**.

```
[probe] sputn LAST(20) ecx=05fede74 esi=05fede74 st=719c1cd0 ret=00402fe8
[probe] str() ret=00514809 sz=64 "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[file] open() this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" flag=0 ret=00803ea4
[file] open() -> al=44 outSize=64 out="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
```

- O `[probe] sputn LAST(20)` é a escrita de `"/GamePlayObjects.con"` pelo
  `operator<<(char const*)` inline (`0x402f3a`, `?sputn@` em `0x402fe2`): **chegou e
  escreveu**.
- O `[probe] str()` em `ret=00514809` é o `ostringstream::str()` do MESMO laço
  (`0x5147fd..0x514809`) e já devolve o caminho completo, 64 chars.
- O `open` é o `FileManager::open` real; o call site do laço é o `vt+0x1c`
  (`exists`) em `0x514819`, e o `[pack]`/mount já resolve a leitura (R323B):
  `exists=1` + `open` resolvendo em `mods/bfheroes/...`.
- `/32`, `/48`, `/64`, `/128` também chegam completos; só o `/16` existe
  (`outSize=0` nos outros), consistente com o zip do nível.

**Causa raiz do defeito 1 (fonte):** `msvcp_str.c:ss_vtable()` planta, na vbtable do
stream falso, `MR32([vptr+4] + obj + 0x28) = obj`
(`B = base+0x300`, `a = B + obj + 0x28`). Isso é exatamente o `streambuf` que o
`0x402fda` lê, então `ss_find_exact` resolve e o `sputn` escreve. Com o
`?sputn@` devolvendo o número de chars e fazendo o `ret 8`, o `badbit` não sobe.

---

## 2. DEFEITO 2 — PROVADO: o Console é chamado, abre, LÊ o .con e o interpreta

### 2.1 O Console em `0x515072` é chamado (fast path) — 2 785 chamadas contadas

**R335A** (`BIN=/tmp/bfh-r335`, `GTRACE=0080c2c1,00809eec GTRACE_REGS=1`):
**510 host faults / 44 presents**, **2 785** entradas em `0x80c2c1` (`runFile`).
A chamada do nível, literal:

```
[gt]> 0080c2c1 ret=00515075 ecx=011dbd10 esp=05fede38
      a1=05fedef4("Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con")
      a2=05fedf34("client") a3=05fee058 a4=05fedfc0
```

- `ret=00515075` = o call site `0x515072` (o do card), e `ecx=011dbd10` é o
  `OldConsole` (vt `0x00e63554`). `BFHSITE` não via porque é fast path (`g_dtab`):
  `GTRACE` resolve.
- A sequência imediata de bindings do próprio `runFile` mostra os argumentos do
  script: `v_noArg="1"`, **`v_arg1="client"`**, `v_arg2..v_arg8` vazios.

### 2.2 `FileManager::vt+0x18` É o abridor do script (correção da premissa do R323)

**R334A/R335A**, `SCRDBG`/`.con`:

```
[script] vt+0x18 this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x16a45dc0 ret=0081f42a
[script]   obj=16a45dc0 vt=00e70b14 +4=00000001 +8=14ffc50 +c=1500b578
           | vt+10=00840d30(lift) vt+14=00840e9e vt+38=00840ce3(lift)
```

- `ret=0081f42a` = dentro de `0x81f407`, chamado por `0x80c43d` do `runFile`;
  logo o caminho é `0x515072 -> 0x80c2c1 -> [ebp+0x70] -> 0x81f407 -> vt+0x18`.
- O objeto devolvido é uma **entrada de arquivo real do ZipArchive**
  (`vt 0x00e70b14`), com `[obj]->vt+0x38` (**tamanho**) e `[obj]->vt+0x10`
  (**read**) ambos com corpo liftado.
- **A premissa do R323 ("vt+0x18 não é o abridor: 3011 chamadas com 1º arg vazio")
  era bug do wrapper**: ele lia `[esp]` (endereço de retorno) em vez de `[esp+4]`.
  O wrapper atual (já na fonte) lê `[esp+4]` e o caminho chega completo.

### 2.3 O conteúdo é LIDO inteiro e entregue ao interpretador de `.con`

Medição independente no log do run 152 (**R334D**, `GTRACE=00840ce3,00840d30`),
para o MESMO objeto (`obj=16a3e310`):

```
[gt]> 00840ce3 ret=0080c54e ecx=16a3e310 ...      ; size()
[gt]< 00840ce3 eax=00011fa7                        ; 73 639 bytes
[gt]> 00840d30 ret=0080c56f ecx=16a3e310 a1=16a4ff90 a2=00011fa7   ; read(buf, 73639)
[gt]< 00840d30 eax=00011fa7                        ; leu 73 639
```

Em seguida `runFile` chama `Console::vt+0x8` = **`0x80d9e1`** (o interpretador:
`0x80da32` monta o `istringstream` e `0x80de28` faz `getline` linha a linha).

**R337A** (`BIN=/tmp/bfh-r336`, `CONDBG=1`, `HEAPSCAN` `d=1300..2200`):
**514 host faults / 40 presents**, **5 000** linhas de `.con` realmente
executadas (o cap do knob), ex.:

```
[con] line "ObjectTemplate.create KitPart bri_c_chestitem001_item001."
[con] line "ObjectTemplate.create KitPart bri_c_chestitem002_item001."
...
```

⇒ o interpretador **executa** os `.con` (inclusive os `ObjectTemplate.create` dos
templates). `[census]` continua `mat=0 V=P=W=0`, `SetTransform` 0, HEAPSCAN 0/0/0/0.

---

## 3. A CAUSA REAL DE "0 ENTIDADES": o script é `host`-only e nós rodamos como `client`

O `GamePlayObjects.con` do `gpm_tdm/16` (dentro do `server.zip`) tem **1 889
linhas**, **53 `Object.create`**, e **todos** estão sob blocos
`if v_arg1 == host` (linhas 399, 1 729, 1 766, 1 771, 1 776 do arquivo):

```
if v_arg1 == host
   rem [ObjectSpawner: WEST_CPNAME_SS_16_Hillside_farm_Tank]
   Object.create WEST_CPNAME_SS_16_Hillside_farm_Tank
   Object.absolutePosition -129.930/147.725/92.474
   Object.rotation 135.032/0.000/0.000
   Object.setControlPointId 106
   Object.layer 2
```

E o engine escolhe a string do `v_arg1` em `0x514d8b..0x514d9c` (disasm):

```
514d8b: call [eax+0x158]              ; LevelManager::isServer()-like, devolve AL
514d91: mov dword [ebp+0x10], 0xd75b90   ; "host"
514d98: test al,al
514d9a: jne  0x514da3
514d9c: mov dword [ebp+0x10], 0xd75b98   ; "client"
```

`0xd75b90 = "host"`, `0xd75b98 = "client"` (medido no .rdata). No nosso run o
`vt+0x158` devolve **0** ⇒ `v_arg1="client"` (confirmado pelo binding do
`runFile` em §2.1) ⇒ **o interpretador pula todos os `Object.create`**.

Consequência: **um cliente não cria ControlPoint/ObjectSpawner a partir desse
script, por desenho**; o mundo do cliente chega por replicação de rede. O critério
do card (`HEAPSCAN total>0`) **não é alcançável só consertando o caminho/script**.
Ou se roda o nível como **host** (`vt+0x158 != 0`), ou se implementa a replicação.

### 3.1 Knob preparado (não medido): `HOSTMODE=1`

Em `bfh_easyweb.c:sub_0051415e` (wrapper do `startLevel`):

- lê `[self]->vt+0x158`, imprime o alvo antigo e troca o slot por um stub
  `bfh_host_ret1` (`eax=1; ret`) registrado em `dispatch_patch(0x0E001000)`;
- com isso o `startLevel` passa `v_arg1="host"` e o bloco host do
  `GamePlayObjects.con` executa.

Binário pronto: **`/tmp/bfh-r338` md5 `534dc9a3513a171cb17a612a92fedbfa`**.
Rodada `HOSTMODE=1 CONDBG=1 HEAPSCAN=...` **não foi concluída**: a janela do motor
estava ocupada por 4 rodadas enfileiradas do run duplicado (152) e o run 150 é
`stale` no board. É o próximo passo óbvio — e o único que pode fechar o critério
sem rede. Se ao forçar `host` o engine criar as entidades, o critério fecha; se
não, o suspeito passa a ser `Object.create`/`ObjectTemplate` no interpretador.

---

## 4. Instrumentos novos desta rodada (todos opt-in)

| knob | onde | o que faz |
|---|---|---|
| `SCRDBG` (já existia) + probe | `bfh_easyweb.c:sub_00804abf` | imprime `vt`/`+4/+8/+c` do objeto e os slots `vt+0x10`/`vt+0x14`/`vt+0x38` com `lift`/`NO` |
| `CONDBG=1` | `msvcp_str.c` (getline dos dois caminhos) | imprime as linhas do `.con` que o interpretador lê (filtro por stream de ~73 639 B, `Object.create`, `CPNAME`) |
| `HOSTMODE=1` | `bfh_easyweb.c:sub_0051415e` | força `LevelManager::vt+0x158`=1 → `v_arg1="host"` |
| `GTRACE=0080c2c1` / `0080d9e1` / `00840ce3` / `00840d30` | `gtrace.c` | conta/prova Console, interpretador, size e read (fast path incluído) |

## 5. Gate / honestidade

| rodada | binário | host faults | presents | observação |
|---|---|---|---|---|
| R334A | r334 (=m40) | 439 | 42 | caminho completo + vt+0x18 com o `.con` |
| R335A | r335 | 510 | 44 | GTRACE 2 785 `runFile` (fast path) |
| R336A | r335 | 375 | 17 (morto pelo timeout do tool) | GTRACE verboso |
| R337A | r336 | 514 | 40 | CONDBG: 5 000 linhas de `.con` executadas |
| R334D (run 152) | n7 | — | 39 | size/read do GamePlayObjects = 0x11fa7 (73 639) |

- Faixa histórica 495..537: R335A/R337A estão dentro; R334A/R336A abaixo (rodadas
  mais curtas/gate diferente), **sem rip novo**.
- `[faulttotal]` não impresso (não atingiu o teto).
- **Critério de aceite do card: NÃO fechado** — HEAPSCAN segue 0/0/0/0. O que esta
  rodada entrega é a **causa medida** (gate host/client) e o knob para testar a
  outra metade.

---

## 6. R339A — `HOSTMODE=1` medido: o gate vira "host" e o script LÊ o bloco host

Rodada **R339A** (`BIN=/tmp/bfh-r338`, `HOSTMODE=1 CONDBG=1 HEAPSCAN_AT=1300
EVERY=200`): **497 host faults / 39 presents**, 0 `[hle] UNIMPLEMENTED`.

```
[hostmode] self=1493bd60 vt=00d7278c vt+158: 0050edbe -> 0e001000 (ret 1)
...
[con] GP[358] n=73640 pos=17232 "if v_arg1 == host."
[con] GP[360] n=73640 pos=17351 "   Object.create WEST_CPNAME_SS_16_Hillside_farm_Tank."
[con] GP[366] n=73640 pos=17614 "   Object.create WEST_CPNAME_SS_16_Hillside_farm_Jeep."
...
[con] GP[1657] n=73640 pos=73637 "CombatArea.layer 2."
```

- O slot trocado era `LevelManager` **vt=0x00d7278c**, `vt+0x158 = 0x0050edbe`
  (o "isServer"-like). Com o stub, o `startLevel` passa `v_arg1="host"`.
- O stream do `GamePlayObjects.con` chega ao `getline` com **n=73 640**
  (73 639 + NUL) e **1 657 linhas não vazias** são lidas, incluindo as 110 linhas
  `Object.create WEST_CPNAME_*` que antes ficavam no bloco host.
- **Mas HEAPSCAN continua 0/0/0/0 em d=1300..2300**, `[census]` segue
  `mat=0 V=P=W=0`, `SetTransform` 0. Ou seja: **o gate host/client não é o único
  muro** — ler a linha não é executá-la, e/ou `Object.create` falha depois.
- Para separar "leu" de "executou", esta rodada adicionou um probe no
  **executor de UMA linha, `0x80a45a`** (chamado por `0x80dbba` dentro de
  `0x80d9e1`), com assinatura medida em runtime:
  `ecx=console, a1=&linha, a2=&saida, a3=flags` (`a3=7` no caminho do `if`).
  `CONDBG=1` imprime `[exec] "<linha>" -> eax=<retorno do comando>` para
  `Object.create`/`ObjectSpawner`/`CombatArea.team`.
  Binário: `/tmp/bfh-r341` md5 `25fa4212edbb1e1f09fce2a91a07f2fc`.
  A rodada `R150X5` com esse probe ficou presa atrás de 4+ rodadas do run 152
  (o `flock` do `R290_pair.sh` serializa) e **não foi concluída nesta sessão**.

### Nota de concorrência (importante para quem continuar)

O run **152** (duplicata viva do mesmo card) trabalha no MESMO
`bfh_easyweb.c`/`msvcp_str.c` e chegou, de forma independente, à mesma causa
(`if v_arg1 == host`, `0x514d8b..`, "host"/"client"), com o knob dele
**`FORCEHOST=1`** (reescreve o `v_arg1` para "host" no objeto string) e probes
`EXECDBG` em `0x80d9e1`. As duas instrumentações convivem (knobs diferentes);
`HOSTMODE` e `FORCEHOST` são redundantes — use um só. O probe `[exec]` de
`0x80a45a` é o que responde "executou ou só leu" e complementa o `EXECDBG`.

---

## 7. R150X5 — o EXECUTOR de linha roda `Object.create` (eax=2 medido)

Rodada **R150X5** (`BIN=/tmp/bfh-r341`, `HOSTMODE=1 CONDBG=1`, `CLIT=150`):
**521 host faults / 47 presents**, 0 `[hle] UNIMPLEMENTED`, HEAPSCAN 0/0/0/0 em
d=1400..2800, census `mat=0 V=P=W=0`.

Assinatura real do executor de linha (medida, não deduzida):

```
[execdbg] chamado ecx=011dbd10 a1=05fee314 a2=05fee2f8 a3=00000007 a4=...
   => 0x80a45a(console, &linha=a1, &saida=a2, flags=7)
```

E as linhas de criação EXECUTAM:

```
[exec] "Object.create rockpile_medium" -> eax=2
[exec] "Object.create rockpile_small"  -> eax=2
[exec] "Object.create crate_01"        -> eax=2
[exec] "Object.create prop_cluster_01" -> eax=2
... (500 linhas, cap do knob; todas eax=2)
```

- `eax=2` é um caminho **normal** do switch do interpretador em `0x80dbc2`
  (`ret 2 -> 0x80dc92`, que so' trata o caso do comando ser `run`; para
  `Object.create` cai em `0x80ddd4` = continua o laço). Nenhuma mensagem de erro
  (`Echo:`/`Error:`/`Failed to open`) aparece para essas linhas.
- Ou seja: **`Object.create` é despachado e executado** — o problema de "0
  entidades" não é o parser nem o dispatch da linha. O que falta é o handler de
  `Object.create`/`ObjectTemplate` criar de fato (ou o objeto nascer com outra
  vtable/janela que não as 6 sondadas).
- O cap de 500 cortou antes das linhas `CPNAME` do GamePlayObjects (as de
  `StaticObjects.con`, n=114 827, vêm antes). O binário **`/tmp/bfh-r342`**
  (md5 `3dbcadd666a6ad78b094f7da095a4a73`) filtra só `CPNAME`/`ObjectSpawner`;
  a rodada `R150X7` estava na fila do `flock` ao encerrar esta sessão.

---

## 8. R150X7 — FECHADO o diagnóstico: `Object.create` de ObjectSpawner/SpawnPoint
## EXECUTA (eax=2) e o heap continua vazio ⇒ o muro está DENTRO do handler de criação

Rodada **R150X7** (`BIN=/tmp/bfh-r342`, `HOSTMODE=1 CONDBG=1`, `CLIT=150`),
filtro `CPNAME`/`ObjectSpawner`:

```
[exec] "rem [ObjectSpawnerTemplate: WEST_CPNAME_SS_16_Hillside_farm_Tank]" -> eax=1
[exec] "ObjectTemplate.create ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=2
[exec] "ObjectTemplate.activeSafe ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=2
...
[exec] "   Object.create WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=2
[exec] "   Object.create WEST_CPNAME_SS_16_Hillside_farm_Jeep" -> eax=2
...
[exec] "ObjectTemplate.create SpawnPoint WEST_CPNAME_SS_16_Axis_Safe_2" -> eax=2
[exec] "Object.create WEST_CPNAME_SS_16_Axis_Safe_2" -> eax=2
```

- Contagem por retorno: **200 × `eax=1`** (linhas `rem` = comentário) e
  **300 × `eax=2`** (comandos de verdade, incluindo TODOS os `ObjectTemplate.create`
  de ObjectSpawner/SpawnPoint e TODOS os `Object.create` de CPNAME). Nenhuma
  mensagem `Echo:`/`Error:`/`Failed to open` para eles.
- **HEAPSCAN continua 0/0/0/0** (`d=1400/1600/2000/...`), `[census]`
  `mat=0 V=P=W=0`, 47 presents, 521 faults, 0 `[hle] UNIMPLEMENTED`.

**Conclusão medida (cadeia completa, cada elo com endereço/log):**

```
0x514819  monta ".../16/GamePlayObjects.con" e chama FileManager::open   [OK]
0x515072  Console::vt+0x24 (0x80c2c1) abre o script                      [OK, 2785 chamadas GTRACE]
0x81f407  FileManager::vt+0x18 (0x804abf) devolve a entrada do zip       [OK, obj real]
          size = 0x11fa7 (73639), read = 73639                           [OK]
0x80c9f7  Console::vt+0x8 (0x80d9e1) interpreta o texto                  [OK]
0x80dbba  0x80a45a executa a linha                                       [OK]
          "Object.create WEST_CPNAME_..." -> eax=2                       [OK, EXECUTA]
          HEAPSCAN das 6 vtables = 0                                     [MURAL]
```

⇒ O próximo muro **não é** caminho, mount, open, leitura, parser, `if v_arg1`,
nem dispatch do comando: é o **handler de `Object.create`** (ou o estado do
"world/director" que ele exige) criar de fato o objeto — ou o objeto nascer com
vtable/janela diferente das 6 sondadas. Instrumentos prontos para o próximo
card: `CONDBG=1` + `[exec]` de `0x80a45a` (linha e retorno do comando),
`HOSTMODE=1`/`FORCEHOST=1` (v_arg1), `EXECDBG` (texto do script), `HEAPSCAN`.

Binários da cadeia: r334 `5f94848f…`, r338 `534dc9a3…`, r341 `25fa4212…`,
r342 `3dbcadd6…` (= a mesma fonte + filtro do probe).



