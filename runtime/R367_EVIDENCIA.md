# R348–R368 — card t_97049c84: o Console **aplica** as linhas de `.con`; o mapa de comandos tinha 3221 entradas e o que faltava era o HLE de `std::ws` + o `nargs` das formas manipuladoras

Binário final de todas as rodadas de medição: **`/tmp/bfh-l16`** (594 945 072 B,
md5 `2c5a35dbd8041e389888c71d779d433a`), construído de `/tmp/bfh-l14/l15` (mesmas correções +
instrumentação do shard, já **restaurada**: `shard_0017.c` recompila **byte-a-byte** igual ao
`.o.pristine`). `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto, conferido
no fim). Receita do gate sem mudança: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, nunca
`NETMAXP`, `pkill -9 -x exe` entre rodadas, `nice -n 19`, `flock` (1 writer).

Rodadas: R348A, R349A, R350A (mapa/registro), R351A–R353A (`ws`), R354A–R356A (splitter),
R357A–R364A (traço de blocos + registradores), R365A/R366A (gate), R367A (`CGLSRV`),
R368A (GamePlayObjects do nível).

---

## 0. Resultado em uma linha

**As linhas do `.con` agora são aplicadas.** `Console::execLine` (0x80a45a) devolve **0/1** para
comando e o registro de comandos **resolve** (`"ObjectTemplate"+"create" -> 011fed40`), porque
**duas** falhas do HLE de MSVCP90 no caminho de *argumentos* foram corrigidas: `ss >> std::ws` não
consumia nada e a forma manipuladora de `>>`/`<<` vazava 4 bytes por chamada (o que fazia o epílogo
SEH restaurar `esi`/`ebx` do chamador com lixo). Consequência medida: **6107** `ObjectTemplate.create`,
**5327** `addTemplate`, **4118** `createComponent`, **1926** `GeometryTemplate.create` executam numa
rodada; **666** objetos `ObjectTemplate` vivos na heap; e o loader passa a pedir geometria de
verdade — `Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh` (+13) — critério de `.mesh` do
card **fechado**.

---

## 1. Premissas do card corrigidas por medição

### 1.1 `GTRACE=0080a45a` (o instrumento pedido) **não pode funcionar**

O call site em `0x80dbba` é **direto**:

```
0080dbba: e8 9b c8 ff ff    call 0x80a45a      <- e8 = direto (o lift vira `sub_0080a45a(c)`)
```

`GTRACE`/`dispatch_patch` só cobrem o caminho **indireto** (`g_dtab`); a chamada direta nunca passa
por lá. Prova na mesma rodada em que o wrapper funcionou (R348A):

```
[gt] tracing 0080a45a          <- 1 linha só, do fntab
[line] #1 ... -> eax=00000001  <- 6000+ linhas do wrapper
```

Instrumento que **funciona**: renomear o corpo em `shard_0017.o`
(`objcopy --redefine-sym sub_0080a45a=sub_0080a45a_lifted`) e ocupar o símbolo em
`bfh_easyweb.c` — o call direto **e** a entrada da `fntab` passam pelo wrapper. Knob `LINEDBG`
(1 = toda linha; 2 = só as que casam `LINEDBG_F`; 3 = + estado de `arg0/arg1` depois do corpo).

### 1.2 O mapa de comandos **não está vazio**: 3221 comandos, e o `find` funciona

`0x80a45a` = `Console::execLine(this, std::string *line, std::string *err, int mode)` (`ret 0xc`).
Para um nome fora das palavras-chave do interpretador ele faz `escopo + nome` e consulta
`ConsoleCommandManager::find` (0x863cc4) com `ecx = [0x113199c]`:

* `[0x113199c]` = **0x011df1d0** (objeto **estático** em BSS), construtor `sub_00863ff6`, chamado
  pelo thunk de init estático **`sub_00cf6ac0`** (tabela de ctors em 0xd223d0, iterada por
  `_initterm` — que o nosso HLE **executa fielmente**, `win32_ext.c:7815`).
* Estado em runtime (`REGDBG=1`, R349A): `registry=011df1d0 vt=10017920`, mapa em `+0xc` com
  `_Myhead=0x1001a830`, **`_Mysize=3221`**.
* `FINDDBG=1` (R350A) mostra lookups **resolvendo**: `"Customization"+"addRemoveGroup" -> 01168010`.
* A chave é a **concatenação sem separador** (`arg0 + arg1` em 0x863be2 = `operator+`), o que explica
  `"ObjectTemplate"+"create" -> 011fed40`.

### 1.3 O knob `DCON` (que já existia) é um instrumento **quebrado**

Ele imprime `MR32(c->ebp+0x8)` **antes** do `__SEH_prolog4` da função, isto é o frame do
**chamador** — por isso imprimia `lookup "" . ""` para tudo. Substituído por `FINDDBG`
(lê `esp+4/esp+8` e o retorno).

### 1.4 O que realmente acontecia com as linhas

`LINEDBG=1` (R348A, 6000 linhas impressas):

| linha | retorno |
|---|---|
| `rem IGEAirborneAssault` (280×) | **1** (ok) |
| `ObjectTemplate.create KitPart …` (5720×) | **2** (falha) |

Todas as palavras-chave funcionavam (`rem` → 1). Todo comando **com argumentos** morria antes do
lookup — o `0x80d9e1` traduz isso em `0x80aa67 jl 0x80a801` (return 2, **sem mensagem**).

---

## 2. Causa raiz: dois defeitos no HLE de MSVCP90, em série

O caminho de uma linha é:
`0x80d9e1` (executor) → `0x80a45a` (execLine) → `0x809514` (**splitArgs**, o divisor de argumentos,
chamado em `0x80aa5d`) → `0x80b1fc` (**find** do comando) → handler.

### Defeito 1 — `ss >> std::ws` não consumia nada (msvcp_str.c)

`splitArgs` (0x809514) faz `*is >> std::ws` (0x12b9640 = `??5?$basic_istream…@P6AAAV01@AAV01@@Z@Z`)
e depois lê **char a char** com `istream::get()`. O handler de `??5` exigia `is_str || is_scalar`; a
forma **manipuladora** não é nenhuma das duas, caía no `return 1` genérico **sem mexer no cursor**.
Logo o `get()` devolvia o **espaço**, o token do argumento nascia vazio (`0x8095f8`) e o splitter
devolvia **-1** (`0x809722 or eax,-1`).

Medido (R354A, `SDBG=1`): `[split] … -> -1` × **3099**, todas com `errText=""`.
Medido (R355A, `WSDBG=1`): o handler **dispara** (126 170 chamadas) e agora avança o cursor
(`pos=26->27`).

### Defeito 2 — a forma manipuladora tem `ret 4`, a tabela diz `nargs=0` (win32.c)

`msvcp_args.h:709` dá **nargs=0** para `??5?$basic_istream…@P6AAAV01@AAV01@@Z@Z`, mas a função real
é `__thiscall` com **um** argumento de 4 bytes e termina em `ret 4`. Cada `ss >> ws` deixava 4 bytes
na pilha do chamador.

Dentro do `splitArgs` (que faz um `>> ws` **por argumento**) o vazamento desalinha o epílogo SEH
compartilhado `__EH_epilog3` (**0x8adfff**: `pop ecx; pop edi; pop edi; pop esi; pop ebx;
mov esp,ebp; pop ebp; push ecx; ret`), que restaura `edi/esi/ebx` de slots **fixos**.

Medido (R364A, traço de blocos com `ebx/esi` por bloco — `OTRK`):

```
L_0080a4db ebx=00000000 esi=011dbd10    <- esi = Console (this)
L_0080a751 ebx=71488d20 esi=011dbd10    <- ebx = ponteiro do token
CALL_splitArgs ebx=05fee220 esi=a298633c   <-- esi/ebx PERDIDOS na volta
L_0080b04b ebx=05fee220 esi=a298633c    <- ebx (token) virou endereço de string da pilha
L_0080b0ad ebx=00000000
```

Com `ebx` errado, a checagem `token[dot] == '.'` (0x80b0ad) lia lixo e a linha morria em
**"Wrong syntax!"** (`0xe62dfc`). Antes do `nargs`, o mesmo traço parava em
`L_0080afa4 -> L_0080b014 -> L_0080b04b -> L_0080b064 -> L_0080b0ad -> L_0080b0b3 -> L_0080b0b9 ->
L_0080b0bf` (o `0x809514` devolvia -1 e nem chegava ali).

**Correções** (mínimas, sem knob):

* `msvcp_str.c`: handler novo para `??5?$basic_istream` + `@P6AAAV` — se o argumento é um **magic de
  import** (≥0xF0000000, o valor empurrado é `push dword [IAT]`), é a única manipuladora de istream
  da stdlib com essa assinatura (`std::ws`): pula espaço/tab/CR/LF no cursor da side table e ajusta
  o bit de eof.
* `win32.c`: `imp_nargs_fix(n,e)` — `nargs = 1` para `??5?$basic_istream`/`??6?$basic_ostream` com
  `@P6AAAV`, aplicado nos **três** pontos que ajustam `esp` (+ `g_ms_nargs`). O AVISO do
  `MANIPARG`/`msvcp_args.h` ("escrita em ponte do Win32 dava host fault") continua respeitado: só o
  `nargs` muda, nada é escrito no argumento.

---

## 3. Prova de que o Console **aplica** as linhas (R365A/R366A)

```
[line] #537 "ObjectTemplate.create KitPart bri_c_chestitem001_item001"[find] reg=011df1d0 "ObjectTemplate" + "create" -> 011fed40
 -> eax=00000000                       <- AGORA e' sucesso (era 2)
```

Comandos executados numa rodada (contagem de `[find]`, R367A):

| comando | chamadas |
|---|---|
| `ObjectTemplate.create` | 6107 |
| `ObjectTemplate.addTemplate` | 5327 |
| `ObjectTemplate.createComponent` | 4118 |
| `MaterialManager.createCell` | 3277 |
| `sound.tweakTemplate` | 3008 |
| `animationSystem.createTrigger` | 2551 |
| `GeometryTemplate.create` | 1926 |

`HEAPSCAN` (R366A, `HEAPSCAN_AT=1400 EVERY=200`):

```
[scan] d=1400 vt=00e9d6ec total=666      <- ObjectTemplate VIVOS (era 1, e era um falso positivo)
[scan] d=3400 vt=00e9d6ec total=666      <- estável ate' d=3400
[scan] d=1400..3400 vt=00df9354 total=0  <- ObjectSpawnerTemplate
[scan] d=1400..3400 vt=00dfb694 total=0  <- ControlPointTemplate
```

E as linhas do **`GamePlayObjects.con` do nível** (`…/gpm_tdm/16/…`, aberto em
`[script] vt+0x18 … -> 0x19710bb0`) agora são aplicadas (R368A):

```
[line] #187646 "ObjectTemplate.create ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=00000000
[line] #187647 "ObjectTemplate.activeSafe ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=00000000
```

## 4. O primeiro `*_compiled.mesh` pedido pelo LOADER (critério `.mesh` do card)

```
[script] vt+0x18 this=0x10064b00 path="Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh" -> 0x1915dc40 ret=70191b52
   (+ dirtroad02..dirtRoad14 = 14 arquivos; ret 0x70191b52 = dentro do RendDX9, o renderer pedindo)
```

`grep -c "\.mesh"` = **14** (antes: 2, só sondas). Nenhum `Could not open file`.

**Aviso honesto sobre `.dds`:** as 1488 ocorrências de `.dds` **não** são carga de textura — o
caminho sai como `path=".dds"` (nome **vazio** + extensão). É um defeito **separado** (construção do
nome do asset) e virou card.

---

## 5. Gate / não-regressão

| rodada | knobs | host faults | presents | `[census]` | `.mesh` |
|---|---|---|---|---|---|
| R366A | FORCELEVEL+FILEDBG+SDBG+HEAPSCAN | 805 | **3480** (17,4 fps) | `present 3480: draws=46 shader=0 ff=46 ui=45 lines=1 tris=1030 / mat=0 / xform V=P=W=0` | **14** |
| R368A | + LINEDBG(ObjectSpawner)+OBJSCAN | 532 | 47 no corte de 200 s | — | 14 |
| R367A | + `CGLSRV=1` (rótulo "host") | **110 604** | 17 | — | — |

* `startLevel` → `al=1`, `Game::loadLevel` → `al=1` nas duas rodadas (R366A/R368A).
* PNGs `frame_0900=1cfe5fed`, `frame_1200=dc8d37e7`, `frame_1400=frame_2000=e4f663df` — os mesmos de
  sempre ⇒ o critério de "cena do mundo renderizada" **não** fecha (`mat=0`, `V=P=W=0`).
* `python/bf2/__init__.py` `612c2296…` intacto.
* Auto-testes do próprio runtime no binário final: **`[crt] selftest: PASS (0 failures)`** e
  **`[filetest] done: 1 opens, 1 failed`** (os valores esperados pelo gate).
* **Aviso**: a taxa de present caiu (17,4 fps / menos frames em 200 s) porque o boot agora **faz o
  trabalho** (6107 creates, 1926 geometrias, 5343 `.con` abertos). Não é regressão de correção; é
  custo real de carga que antes não existia.
* `CGLSRV=1` (R367A) termina em **spin do transporte** (`[tx] 0x8e9365` repetindo, lista
  `count=0`) com 110 604 faults de pager e 17 presents. É **parede separada**, não efeito do conserto
  (o mesmo binário sem `CGLSRV` é saudável) — virou card.

---

## 6. Paredes nomeadas (próximos cards)

1. **Classe do template ignorada**: `ObjectTemplate.create ObjectSpawner X` devolve 0, mas os 666
   templates criados têm **uma única vtable** (`0xe9d6ec`); `ObjectSpawnerTemplate` (0xdf9354) e
   `ControlPointTemplate` (0xdfb694) seguem **0**, e `OBJSCAN` por `WEST_CPNAME_SS_16_` acha 0 no
   heap `0x01000000..0x18000000` (a arena de strings do HLE é `0x71000000..0xD0000000`, fora da
   janela — o nome pode estar lá). Ou seja: o comando executa, a **instanciação da classe
   registrada** é o muro seguinte.
2. **Argumento entre aspas**: `splitArgs` ainda devolve **-1** em 4583 linhas cujo primeiro
   argumento é `"…"` (ex.: `run "Weapons/HudSetupWeapons.con"`, `inGameEventManager.setHudString
   "FirstStrike"`). Ramo de aspas de 0x809514 (`inQuotes` em `-0x2d(ebp)`, `0x8095b0/0x809602`).
3. **Nome de asset vazio**: 1488 `path=".dds"`.
4. **Spin do transporte com `CGLSRV=1`** (`[tx] 0x8e9365`).

---

## 7. Instrumentos e arquivos

Novos knobs (**todos default OFF**, pass-through puro sem a variável):

| knob | onde | o que mede |
|---|---|---|
| `LINEDBG=1\|2\|3` (+`LINEDBG_F`,`LINEDBG_MAX`) | `bfh_easyweb.c` (wrapper de 0x80a45a) | cada linha de `.con`: texto, tamanho, modo, retorno; `3` = `arg0/arg1` depois do corpo (é onde a mensagem de erro é escrita) |
| `FINDDBG=1\|2` | `bfh_easyweb.c` (wrapper de 0x863cc4) | `escopo`+`nome` e o handler resolvido; `2` despeja as chaves do mapa |
| `SDBG=1\|2` | `bfh_easyweb.c` (wrapper de 0x809514) | splitter: contagem/args/erro; `2` = cursor do stream (pos e texto) antes/depois |
| `REGDBG=1` | idem | `[0x113199c]`, vtable e campos do registro + `+0x8b4/+0x8b8` do Console |
| `WSDBG=1` | `msvcp_str.c` | `ss >> ws`: self, magic, pos/tam, eof |
| `APPYDBG=1` | `msvcp_str.c` | `*arg += temp` do splitter (0x8095e0): tamanhos e texto |

`build_f3d.sh` ganhou **três** renomes permanentes (idempotentes, `.pristine` guardado):
`sub_0080a45a` (shard_0017), `sub_00863cc4` (shard_0015), `sub_00809514` (shard_0001).

Arquivos alterados: `msvcp_str.c` (ws + `ms_dump_txt`/`ms_ss_probe` + APPYDBG), `win32.c`
(`imp_nargs_fix`), `bfh_easyweb.c` (wrappers/knobs), `build_f3d.sh`.
`gen/all2/shard_0017.c` foi instrumentado temporariamente (`o_track`) e **restaurado**: recompilar
produz um `.o` **idêntico** ao `shard_0017.o.pristine` (`cmp` OK).

Logs: `/tmp/R348A..R368A_client.log`; runner `R290_pair.sh` (inalterado).
