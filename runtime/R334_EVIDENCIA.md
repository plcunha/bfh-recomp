# R334 — card t_5b4f909d: o caminho fecha, o Console executa — e o mundo é gated por `if v_arg1 == host`

Binários: `/tmp/bfh-n6` (`5f94848f…`, == `/tmp/bfh-m40` do R333), `/tmp/bfh-n7` (`96ad8acd…`),
`/tmp/bfh-n8` (`2e914655…`), `/tmp/bfh-n9` (`4cb45690…`), `/tmp/bfh-n10` (`13e8fb4d…`),
`/tmp/bfh-n11` (`ac4d2eef…`, com o knob `FORCEHOST`).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto em todas as rodadas).

Rodadas: R334A (FILEDBG+HEAPSCAN), R334B (GTRACE do Console), R334C (GTRACE do parser
suposto), R334D (GTRACE de vt+0x38/vt+0x10 do arquivo), R334E (cadeia do open + vtable do
Console), R334F (abortada antes do lock: probe corrigida), R334G (EXECDBG), R334H (FORCEHOST).

---

## 1. Defeito 1 FECHADO — o último segmento do caminho e o open do laço (critério do card)

Critério do card: `FILEDBG=1` mostra
`[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"`
com return address `0x514819`. **Medido, R334E** (log `/tmp/R334E_client.log:32097`):

```
[probe] str() ret=00514809 sz=64 "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[file] open() this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" flag=0 ret=00803ea4
[file] open() do laco -- cadeia (procura 0x514819):
    guest stack trace (esp=0x05fede0c):
      [ 0] +0x0000  return 0x00803ea4   (sub_00803e88 + 0x1c)
      [ 1] +0x002c  return 0x00514601   (sub_0051415f + 0x4a2)
      [ 2] +0x0044  return 0x00c5869c   (sub_00c58693 + 0x9)
      [ 3] +0x0050  return 0x00514819   (sub_0051415f + 0x6ba)   <-- o laço 0x5147aa..0x514819
      ...
[file] open() -> al=44 outSize=64 out="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
```

O conserto que fecha isso já estava no código herdado da tentativa anterior e **nunca tinha
sido medido numa rodada de nível** (o `/tmp/bfh-m40` do R333 já o continha: os `.o` de
`/tmp/bfhrt4` são mais novos que os `.c`). São as duas rotas do card, as duas vivas:

* `msvcp_str.c:ss_vtable()` planta `MR32(MR32(base+4) + obj + 0x28) = obj` — a "vbtable" que o
  `operator<<(ostream&, char const*)` inline (**0x402f3a**) consulta. Desmontado no exe:
  `0x402f5f mov (%esi),%eax / 0x402f61 mov 4(%eax),%eax / 0x402fda mov 0x28(%eax,%esi,1),%ecx`;
  o `[esi+4]` é o **offset** para a base virtual (`basic_ios`), somado a `esi` (0x402eae `add %esi,%eax`),
  com `_Mystate` em `+8`, `width` em `+0x18`, `rdbuf` em `+0x28`, `fill` em `+0x30`.
* `msvcp_str.c:ss_resolve_buf()` — no `?sputn@`, quando o `ecx` calculado não resolve, cai em
  `esi/edi/ebx` e na pilha do guest. Sonda direta (sem knob):
  `[probe] sputn LAST(20) ecx=05fede74 esi=05fede74 st=719c1cd0 ret=00402fe8` — 20 bytes
  (`"/GamePlayObjects.con"`), `ecx == esi`, side table resolvida, `eax = 20` (sem badbit).

## 2. Defeito 2 FECHADO — o Console É chamado, e o que ele faz com o caminho

`GTRACE=0080c2c1` (R334B): `2785` entradas, `eax=1` em **2776** e `0x011dbc00` em 9.
O card supunha que `sub_0080c2c1` fosse invisível; não é — `dispatch_patch` escreve em
`g_dtab`, que é exatamente o "fast path". `BFHSITE` continua cego porque ele só amostra
`dispatch_indirect`.

Cadeia inteira medida, endereço por endereço:

```
0x515072  call [0x112fe80]->vt+0x24        console = 0x011dbd10, vt = 0x00e63554
0x80c2c1  Console::loadScript(path, metodo)     <- GTRACE: 2785x, arg2 = "client"
0x80c3a7  testa byte[console+0x11c] e prefixa console+0x120
0x80c42a  0x8596b4 (trim)
0x80c440  0x81f407  ->  [0x11d99d0]->vt+0x18(path,2,0,2)      FileManager
0x804abf  FileManager::vt+0x18 = abre o .con (SCRDBG: `[script] vt+0x18 … -> 0x16a4c180`)
0x80c4e4  console vt+0x98 (0x8101f3) / 0x808d80 (vt+0x94 = 0x808e2b)
0x80c549  0x81f01d = tail jmp [file]->vt+0x38   -> 73639  (tamanho exato do .con no zip)
0x80c55c  operator new(73641) + 0x81effa = [file]->vt+0x10 (0x840d30) -> le 73639
0x80c9f7  console vt+0x8 = 0x80d9e1  COM O BUFFER DO TEXTO
```

Vtable do Console medida (`[0x112fe80]` = `0x011dbd10`, vt `0x00e63554`):

```
[00]=00810227 [04]=00808df9 [08]=0080d9e1 [0c]=0080e2cb [10]=0080cb01 [14]=0080de8f
[18]=00808f70 [1c]=00808e38 [20]=0080e0f6 [24]=0080c2c1 [28]=00808e84 [2c]=00809727
[30]=00808ec0 [34]=00810156 [38]=0080e1d8 [3c]=00809eec [40]=00809f85
[90]=00808ee9 [94]=00808e2b [98]=008101f3 [9c]=008101fa [a0]=00810207
```

**Correção de premissa do card**: o "interpretador de `.con` em `0x80da32`" **não existe como
função**. `0x80da32` é o *return address* da chamada do ctor de `istringstream`
(`MSVCP90!??0?$basic_istringstream…QAE@ABV?$basic_string…@H@Z` = slot IAT `0x12b9538`) dentro
de **`0x80d9e1`** — por isso `GTRACE=0080da32` dava 0 chamadas. O executor é `0x80d9e1`
(`Console::vt+0x8`), e o laço de linhas é `0x80de28` (`?getline@?$basic_istream…QAEAAV12@PADH@Z`
= `0x12b949c`, com o teste de eof `testb $1,0x8(%ecx,%eax,1)` em `0x80de42`).

`SCRDBG`/`EXECDBG` (R334G) provam que o texto real chega ao interpretador — 2783 execuções,
primeiras amostras:

```
[exec] #3 Console::executeBuffer txt="fileManager.mountArchive Objects/Common_server.zip Objects\Common  fileManager.mountArchive Objects/Effects_server.zip  …"
[exec] #5 … txt="rem  rem Settingsfile automatically saved by bf2142  rem  SettingsManager.floatSet BWOFullRateFOV %f …"
[exec] #6 … txt="sv.ranked 1  sv.serverName "A Battlefield Heroes Server"  sv.serverPort 18567 …"
```

e os comandos **têm efeito** — `fileManager.mountArchive` do `#3/#4` são exatamente os
`[pack] open mods/bfheroes/Objects/{Common,Effects}_server.zip` do log. Ou seja: o
interpretador funciona; não é o muro.

## 3. A CAUSA RAIZ do "mundo vazio": `if v_arg1 == host`

`GTRACE=0080c2c1` imprimindo os argumentos (R334B, linha 51951):

```
[gt]> 0080c2c1 ret=00515075 a1="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" a2="client"
```

`0x80c2c1` recebe 8 argumentos de string e os publica como `v_noArg`/`v_arg1…v_arg8`
(`0x80ca0a`..`0x80c9bd`, literais `0xe6303c`/`0xe63044`…). O executor roda o texto com essas
variáveis definidas. E o `GamePlayObjects.con` do nível (73639 B, extraído do
`mods/bfheroes/Levels/seaside_skirmish/server.zip`) tem:

```
3    ObjectTemplate.create ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank
...
400  if v_arg1 == host
406     Object.create WEST_CPNAME_SS_16_Hillside_farm_Tank
...
708  Object.create WEST_CPNAME_SS_16_Hillside_farm_0_3
```

* `ObjectTemplate.create` = **114** ocorrências (criam os *templates*, fora do gate);
* `^Object.create` = **62** ocorrências, e **todas** dentro de um dos 5 `if v_arg1 == host`;
* `grep -c "v_arg1"` = **5** — não existe um único `if v_arg1 == client`.

O `"client"` vem de `0x514d8b..0x514da1`:

```
0x514d8b  call [ebx_vt+0x158]        ; "sou host?"  (LevelManager)
0x514d91  mov  $0xd75b90, [ebp+0x10]  ; "host"
0x514d98  test %al,%al
0x514d9a  jne  0x514da3
0x514d9c  mov  $0xd75b98, [ebp+0x10]  ; "client"
```

⇒ numa rodada cliente o engine está **correto**: ele executa o script do nível com
`v_arg1 = "client"` e o próprio script decide não instanciar nada. **HEAPSCAN 0/0/0/0 é o
comportamento esperado**, não um defeito de script/HLE.

### HEAPSCAN não é cego (contraprova)

R334B, mesma rodada, mesmas vtable passadas ao knob, com duas vtables de objetos sabidamente
vivos no log (`[netop] NetSocket obj=0x14b4d510`, `[forcejoin] NetClient self=0x1493e300`):

```
[scan] d=1300 vt=00e95238 total=2      <- NetSocket (vivo)
[scan] d=1300 vt=00e6c434 total=1      <- NetClient (vivo)
[scan] d=1300 vt=00dfb1f4 total=0      <- ControlPoint
[scan] d=1300 vt=00dfa5b4 total=0      <- SpawnPoint
[scan] d=1300 vt=00df90a4 total=0      <- ObjectSpawner
```

Então o `total=0` das 6 vtables do card é real, e a ferramenta que o mede enxerga o heap.

## 4. Depois do gate: o que o `Object.create` faz (ou não faz)

Com o knob `FORCEHOST=1` o `v_arg1` chega `"host"` ao Console (R334H, log:
`[forcehost] v_arg1 client -> host em "…/GameModes/gpm_tdm/16/GamePlayObjects.con"`) — e o
tokenizador (`operator>>(istream&, string&)`, IAT `0x12b95d0`, chamado em `0x80db71`) passa a ler
os tokens do bloco host (R334L, `OBJDBG=1`):

```
[ms2] tok "if"            x6
[ms2] tok "else"          x2
[ms2] tok "Object.create" x192     <- 96 linhas, cada uma tokenizada 2x
```

Ou seja: o `if v_arg1 == host` **não** é mais o bloqueio; as linhas `Object.create …` são lidas.
Mesmo assim, três medições independentes dizem que **nenhum objeto nasce**:

| medida | knob | resultado |
|---|---|---|
| HEAPSCAN das 6 vtables, janela padrão | `FORCEHOST=1` (R334H/R334I/R334K) | `total=0` em d=1300..2500 |
| HEAPSCAN com a janela **alargada** (cobre também o heap baixo, onde vive o próprio Console em `0x011dbd10`) | `HEAPSCAN_LO=01000000 HI=18000000` + `FORCEHOST=1` (R334P) | `total=0` nas 6 vtables |
| varredura pelo **nome** do objeto (`OBJSCAN=1`, `WEST_CPNAME_SS_16_`) em `0x01000000..0x18000000`, imediatamente depois de `0x80c2c1` retornar | `FORCEHOST=1` (R334N/R334O) | **0 acertos** |

Interpretação honesta: `Object.create` **é tokenizado**, mas (a) token lido ≠ comando despachado
(o Console tokeniza a linha antes de decidir se executa), e (b) o nome do objeto não existe em
lugar nenhum da memória do guest depois do script. O muro seguinte está, portanto, **entre o
token e a instância**: ou o `Object.create` não é despachado (o `if`/`else` do Console decide por
linha), ou é despachado e falha (template `WEST_CPNAME_SS_16_*` criado por
`ObjectTemplate.create`, que roda fora do gate), e a falha não é logada no stderr.

Nota de instrumentação que custou uma rodada: o `ret $0x20` de `0x80c2c1` anda com `esp`; ler
`[esp+4]` **depois** de chamar o corpo liftado devolve lixo (o `OBJSCAN` nunca disparava). Os
argumentos têm de ser capturados **antes** da chamada.

## 5. Gate de não-regressão

| rodada | binário | host faults | presents | observação |
|---|---|---|---|---|
| R334A | `/tmp/bfh-n6` | 439 | 42 | FILEDBG on |
| R334B | `/tmp/bfh-n6` | 574 | 48 | GTRACE do Console |
| R334C | `/tmp/bfh-n7` | 439 | 74 | GTRACE=0080da32 (0 chamadas) |
| R334G | `/tmp/bfh-n10` | 534 | 38 | EXECDBG (2783 execuções) |
| R334K | `/tmp/bfh-n14` | 522 | 41 | FORCEHOST+OBJDBG |
| R334P | `/tmp/bfh-n18` | 435 | 44 | HEAPSCAN janela larga |
| **R334GATE (n13)** | `/tmp/bfh-n13` | **471** | **44** | config do card, sem knobs |
| **R334GATE2 (final)** | `/tmp/bfh-n18` | **591** | **41** | config do card, sem knobs |

Baseline do card: 531 host faults / 31 presents (`/tmp/bfh-n5`), faixa histórica 495..537 / 31..32.
`[census]` em todas: 82 draws / 81 UI, `mat=0`, `xform V=P=W=0`, SetTransform **0**, e
`[hle] UNIMPLEMENTED` = **0**. A taxa de faults por present cai (591/41 = 14,4 contra 531/31 =
17,1) e os presents sobem (41 contra 31): não há regressão mensurável.

## 6. O que fica aberto (para o próximo card)

1. **Despacho do comando**: provar se `Object.create` chega ao handler (não só ao tokenizador).
   Caminho: achar a tabela de comandos do Console (strings `"Object.create "` em `0xe9ddac`,
   `"ObjectTemplate.create "` em `0xe9d0d8`; xrefs em `0x92c142`/`0x928cab` dentro de
   Object.cpp) e traçar o handler.
2. **Criação**: se o handler roda, medir o retorno do `ObjectTemplate::create`/`Object::create`
   (template inexistente? `Ref2`/registro do nível inativo?).
3. **Estado de jogo**: uma rodada HOST de verdade (não só `v_arg1="host"`) — `[levelmgr]->vt+0x158`
   verdadeiro — pode ser requisito além do script (o Console lê `console+0x11c`, `+0x120`,
   `+0x8b8`, `+0x2ec…`, e o `0x80c4e4` consulta `FileManager::vt+0x14` e `vt+0x8c`).

## 7. Convergência com os cards irmãos (não duplicar)

Enquanto este card rodava, o board abriu/rodou **t_dbeaa80c (R340, done)**, **t_97049c84
(mundo 6, running)** e **t_fc0fb2a7 (mundo 7, running)** no MESMO muro. O R340 (`ESTADO.md`)
chegou por outro caminho às mesmas conclusões e foi além em dois pontos que este card confirma:

* `v_arg1` é gravado em `0x80c809` (`setVar("v_arg1", arg2)`); o rótulo vem de `0x514d8b`
  (`vt+0x158 = 0x50edbe`, `mov al,[ecx+0x51]`). Knob do R340 `CGLSRV=1` vira o byte e imprime
  `rotulo "host"` — equivalente ao meu `FORCEHOST=1`, mas pelo lado do *estado* em vez do
  argumento; os dois juntos provam que o gate não é o muro final.
* **O despacho é o muro**: `Console::exec` (`0x4947ba`) devolve `false` para TODO comando
  (medido em t_99a31d03), e uma sonda `run NoSuchProbe_zzz.con` nunca chega ao `run` interno.
  Isso explica exatamente os meus dois negativos (HEAPSCAN 0 nas 6 vtables com janela larga e
  `OBJSCAN` 0 acertos por nome): o texto é lido, tokenizado, e **não aplicado**.

⇒ O próximo passo NÃO é criar card novo: é o que t_fc0fb2a7/t_97049c84 já estão fazendo
(instrumentar o despacho de linha / o comparador de `std::map<string,…>` do HLE).

