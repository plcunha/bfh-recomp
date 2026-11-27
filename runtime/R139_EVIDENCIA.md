# R139 — `startLevel` RECEBE o nome (medido byte a byte); ele via vazio era a NOSSA medição. O que travava era `ebx` (this) perdido; e o que falta agora é o CHAMADOR (`Game::loadLevel`), não o `startLevel`

Card **t_8aec2556**. Binário canônico `/tmp/bfh-crt` **md5 `6bbb9f7fb2bcf21c498d8cf587bce01e`**
(594 661 792 B, build `OUT=/tmp/bfh-f3d ./build_f3d.sh`), árvores de shard **restauradas**
(`/tmp/bfhobj4/shard_0047.o` = `.pristine2`, md5 `ba691565c857860649ae9a42c2ee0126`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** antes e depois de cada build.
> **Nota (06:12)**: depois da rodada canônica eu acrescentei o knob **`FORCELEVEL_FULL=1`** (chama o
> CHAMADOR inteiro, `Game::loadLevel` 0x4e8f5f, com `this` = GameClient) e o `/tmp/bfh-crt` passou a
> ser **md5 `c269c8bf19d344e1670fa4dc75dc90d6`**. O knob está **OFF por default** — a rodada `R137A`
> (que produziu os números deste arquivo) foi feita com o binário `6bbb9f7f…`. A tentativa de rodar o
> `FORCELEVEL_FULL` (`R141A`) foi **morta por um `pkill -9 -x exe` de outro worker** que subiu o par
> ao mesmo tempo (1 writer): o log tem 2,4 KB e rc=137, não serve de medição.

Servidor `R100_server.py`, `MAPA=4 MAPB=4`, `SCRIPT="0.5:3:<44B>,1.0:5:<44B>,1.5:9:80000000"` (o mesmo
do R128A). Rodada canônica **`R137A`** (`R120_pair.sh` + `LVLSTACK=1 FORCELEVEL_GAP=0x8000
FORCELEVEL_MODE=gpm_tdm LEVELDBG=1 SRVDBG=1`).

---

## 0. Resultado em uma linha

O `startLevel` (0x51415e) **recebe** `"Levels/seaside_skirmish/"`: medido no mesmo objeto std::string,
na entrada e na saída, `size=24 cap=31 text="Levels/seaside_skirmish/"`. O `level=""` do wrapper era
**artefato da NOSSA medição** (o wrapper imprime *depois* da chamada, e o rascunho do chamador fica
dentro da pilha que o guest usa). O que fazia `startLevel` devolver **0** não era o nome: era o **`ebx`
(`this`) clobberado** por um desalinhamento de 8 B no `?sputn@` (defeito já documentado em
`msvcp_str.c`, knob `LVLSTACK`). Com `LVLSTACK=1`: `loadTemplates("Objects/") -> al=1` e
**`startLevel -> al=1`**. O nível ainda **não aparece na tela** porque quem faz o trabalho de *depois*
é o **chamador** `Game::loadLevel` (0x4e8f5f), que o `GameClient` não tem (slot +0x20 = stub
`0x46d743`) — o card do próximo muro é esse.

---

## 1. De onde o `startLevel` lê o `level` (e o layout exato do std::string)

Desmontado do `bfheroes-keep.exe` (não inferido do lift):

```
51415e  push ebp / sub esp,0x70 / lea ebp,[esp-4]        ; ebp = esp_entry - 0x78
51417f  mov edi,[ebp+0x7c]        ; <== arg1 = &level (o std::string const&)
514188  mov [ebp+0x8],edi         ; guarda em [ebp+8] (usado ate' o fim)
51436c  mov eax,[ecx+0x14]        ; _Mysize  -> +0x14  (NAO +0x10)
51436f  dec eax
514377  call ds:0x12b9638         ; std::string::substr(&tmp, 0, size-1)  <- tira a '/' final
51438d  call ds:0x12b9520         ; assign em this+0x1dc  (o nome canonico do nivel)
```

Ou seja: o argumento **é** a fonte do nome, e o offset de `_Mysize` é **+0x14** — o layout do
`msvcp_str.c` (`_Myproxy` @+0, `_Bx` @+4, `_Mysize` @+0x14, `_Myres` @+0x18, objeto de 28 B), não o
layout "clássico" (0/16/20). `cap=31` com `size=24` é **heap** (`_Ptr` em +4), não SSO: `_Myres=31`
vem do crescimento do Dinkumware (15 -> 31).

O argumento é lido de novo, bem depois, no mesmo frame:

| endereço | uso |
|---|---|
| `0x514972` | `[0x11df15c]->vt+0x44("GLGameLevelPath", level)` |
| `0x514995` | `call 0x50ff52(level)` (this = LevelManager) |
| `0x514d5b` | `[LevelManager]->vt+0x370(level)` = **`0x51008c`**, o carregador de dados do nível |

## 2. Medição dos 32 bytes do `ss` (a prova de que o nome chega)

`LEVELDBG=1` (novo): dump dos 32 B do objeto + campos decodificados, na **entrada** e na **saída** de
0x51415e, e no chamador antes/depois.

```
[forcelevel] chamando startLevel(0x0051415e, this=0x1472ce00, "Levels/seaside_skirmish/")
             ss=0x05fe6da0 sz=24 cap=31 esp=0x05fee198 gap=0x8000
[leveldbg] chamador-pre  ss=0x05fe6da0 bytes32: 20 00 61 00 f0 db 9c 71 2e 00 20 00 44 00 69 00
          65 00 20 00 18 00 00 00 1f 00 00 00 65 00 6e 00 | size=24 cap=31 data=0x719cdbf0
          text="Levels/seaside_skirmish/"
[leveldbg] startLevel ENTRADA this=0x1472ce00 lv=0x05fe6da0
[leveldbg] entrada ss=0x05fe6da0 bytes32: (idem)  | size=24 cap=31 text="Levels/seaside_skirmish/"
[leveldbg] saida   ss=0x05fe6da0 bytes32: (idem)  | size=24 cap=31 text="Levels/seaside_skirmish/"
[level] startLevel(0x51415e) this=0x1472ce00 level="Levels/seaside_skirmish/" ... -> al=1
```

### 2.1 Por que a linha antiga dizia `level=""` — e a linha exata onde o nome "se perdia"

O wrapper `sub_0051415e` imprimia **depois** de `sub_0051415e_lifted(c)`. O rascunho do chamador fica
em `esp-0x1800` (`fj_level_tick`: `base=(esp-0x2400)&~0xf`, `esp=base+0x1800`), ou seja **dentro** da
pilha que o próprio `startLevel` desce. Medido com o `gap` default (R130A):

```
[leveldbg] chamador-pre  ss=0x05fec9a0 ... text="Levels/seaside_skirmish/"      <-- intacto
[leveldbg] saida   ss=0x05fec9a0 bytes32: 68 90 05 16 09 e8 57 70 f5 5a 69 56 3c d1 fe 05 60 78 56
          15 68 90 05 16 8f 7a 51 70 f8 c9 fe 05 | size=369463400 cap=1884387983 text=""   <-- LIXO
```

Ou seja: o nome **não se perde dentro do `startLevel`** — ele é sobrescrito pela pilha do guest durante
a chamada, e era isso que o print de saída mostrava. Com `FORCELEVEL_GAP=0x8000` (32 KB de folga, e
`mem_commit` do rascunho) o objeto sobrevive **inteiro** até o fim (linhas do §2). Knob novo:
`FORCELEVEL_GAP=<bytes>`; default `0x2400` = comportamento antigo.

**Consequência real (não só de medição):** com `gap=0x2400` os leitores tardios do argumento
(`0x514972`, `0x514995`, `0x514d5b`) recebiam lixo. Isso é um defeito **do nosso gatilho**, não do guest.

## 3. O que REALMENTE fazia `startLevel` devolver 0: `ebx` (this) perdido

Com o nome intacto o `startLevel` ainda voltava `al=0`. BLKTRACE (cópia instrumentada de
`shard_0047.c`, 98 blocos) mostrou o caminho exato até o `return`:

```
51415e 514191 51419e 5141dc 51424c 514270 514287 5142a4 5142b2 5142b8
51435c 51455f 514761 514844 5147aa 514865 514939 5149ac 5149b5
514b5a 514bba 514902          <- 0x514bba = "return 0" (o `je 0x514bc2` NAO foi tomado)
```

`0x514b5a..0x514bb8` é **um** bloco (sem branch), então o trace não separa a chamada do `loadTemplates`.
Duas medições prontas do runtime resolveram:

```
# CALLTRACE=600 (dispatch.c) — toda chamada INDIRETA de dentro do startLevel
[ct]  99 site=0x00514b64 -> 0x00000000      ; [LevelManager]->vt+0x380(0x50ebd4)  == NULL
[ct] 101 site=0x00514b9e -> 0x00000000      ; [LevelManager]->vt+0x374 = loadTemplates == NULL

# BFHSITE=0x514b9e
[site] 00514b9e: this=00000014 vtbl=00000000 target=00000000 a0=05fee158 ...

# BFHREG=ebx,0x514100,0x515000
[reg] ebx=1472ce00 at site=005141ac (was 00000000)     ; mov ebx,ecx (this), ok
[reg] ebx=011dbcf0 at site=00514809 (was 1472ce00)     ; <== PERDEU o this
[reg] ebx=00000014 at site=00514809 (was 011dbcf0)     ; <== e de novo
```

`this=0x14` ⇒ `MR32(0x14)=0` ⇒ `[vt+0x374]` lido como **0** ⇒ `DISPATCH_CALL(c, 0)` devolve 0 ⇒
`neg al / sbb al,al / inc al` põe 1 em `[ebp+0x1b]` ⇒ `0x514bba` ⇒ `0x514902` ⇒ **`xor al,al`**.

### 3.1 A causa, já documentada no runtime: `?sputn@` sem o `ret 8`

`msvcp_str.c` (bloco `?sputn@`, card t_a57c9794) já descreve exatamente esta cadeia: o `?sputn@` é um
forwarder que termina em `ret 8`; a tabela gerada de nargs deixa 0, então sem o pop o frame de quem
chama fica 8 B torto e o `__SEH_epilog4` de `operator<<(ostream&, char const*)` (0x402f3a) restaura
`ebx/esi/edi` dos slots errados — "`startLevel` perde `this` = ebx (0x122a8110 -> 0x011dbcf0 -> 0x14),
e o `[eax+0x374]` do loadTemplates acaba lendo 0". **Medido agora, byte por byte**: `ebx` vai a
`0x011dbcf0` e depois a `0x14` **no site 0x514809**, que é o retorno do `call ds:0x12b9524` do laço
`GameModes/...` — a mesma família.

O conserto existe e é o knob **`LVLSTACK=1`** (`c->esp += 8` no `?sputn@`). Com ele:

```
[leveldbg] loadTemplates ENTRADA(0x515578) this=0x1472ce00 dir="Objects/" f50=0 f220=0 f9c=0
[level] loadTemplates(0x515578) this=0x1472ce00 dir="Objects/" -> al=1
[level] startLevel(0x51415e) this=0x1472ce00 level="Levels/seaside_skirmish/" ... -> al=1
[forcelevel] startLevel -> eax=0x166d0401 al=1
```

Caminho completo depois disso (BLKTRACE, R138A):

```
514b5a (loadTemplates=1) 514bc2 514bcb 514d5b 514d70 514d87 514d9c
514f2e 514f3d 514f4a 514f53 5152b3 515466 515478 51548a 51549c 5154dd
51551a 51551e 515528 51553c 515545 515560 51490e        <- epílogo real, al=1
```

Isto é, o `startLevel` **completa** o trabalho dele: monta, carrega templates, roda
`vt+0x370(level)` (=0x51008c, o carregador de dados do nível), `vt+0x378`, `vt+0x158`, `0x513c27`,
e sai pelo epílogo verdadeiro com **1**.

## 4. Onde o nível monta (resposta ao item 3 do card) — e o que o `al=80` era

O mount do nível é o **próprio `startLevel`**, não uma sonda do `Info`:

```
51436c  substr(level, 0, len-1)          -> this+0x1dc = "Levels/seaside_skirmish"
5143b3  operator+ "<script>+"/server.zip"
5143cc  [0x11d99d0]->vt+0x7c(path, prefix=this+0x1dc, 1)   <- mountArchive 0x805922
51447d  operator+ "/ServerArchives.con" -> [0x112fe80]->vt+0x28(9 args)   <- variante .con
51455f  operator+ "/client.zip"
514592  [0x11d99d0]->vt+0x7c(path, prefix, 1)              <- mountArchive 0x805922
51463a  operator+ "/ClientArchives.con" -> [0x112fe80]->vt+0x28            <- variante .con
```

`al=80` **não é status**: `0x805922` devolve o objeto `ZipArchive` e o print mostra `al` = **byte baixo
do ponteiro**. Medido na mesma rodada: `server.zip -> al=176 (eax=0x14c52cb0)`,
`client.zip -> al=0 (eax=0x14c64500)`. Sucesso = **eax ≠ 0** (os dois montam).
Os `ServerArchives.con`/`ClientArchives.con` do nível são a variante "por .con", e não existem —
irrelevantes, como o R120 já tinha provado em A/B.

## 5. O muro seguinte, com endereço (para o próximo card)

**O nível não tem `.con` no `client.zip`.** Ele tem 142 entradas: 122 `.dds` (colormaps), 15 `.mesh`
(`Roads/dirtroad01_compiled.mesh` …), 2 `.raw`, 1 `.cfg`, 1 `.dat`, 1 `.tai`. **Zero `.con`.**
Os `.con` do nível estão no **`server.zip`** (30 entradas): `Init.con`, `Terrain.con`,
`StaticObjects.con`, `CompiledRoads.con`, `Heightdata.con`, `AmbientObjects.con`, `Water.con`,
`sky.con`, `GameModes/gpm_{sl,tdm,tut}/16/GamePlayObjects.con` …

Como o `startLevel` monta os dois archives no prefixo `Levels/seaside_skirmish`, esses `.con`
resolvem. O que **não** resolvia era o **nome do game mode**: o `startLevel` monta
`GameModes/<mode>/<n>/...` a partir de `GameClient vt+0xf8` (std::string*), e no **cliente ele está
vazio** (a maplist nunca é preenchida — `MAPADD` devolve `al=0`, `count 0`). Medido:

```
antes:  [vsprintf_s] "GameModes//16/"
        [file] CANNOT OPEN: "Levels\seaside_skirmish\GameModes\16\GamePlayObjects.con"
        [file] CANNOT OPEN: "Levels\seaside_skirmish\GameModes\16\GameLogicSettings.con"
depois (FORCELEVEL_MODE=gpm_tdm):
        [vsprintf_s] "GameModes/gpm_tdm/16/"
        (nenhum CANNOT OPEN desses dois — o .con foi achado no server.zip)
```

Knob novo **`FORCELEVEL_MODE=<nome>`**: chama `GameClient vt+0xf8` (0x46d78c) e escreve o nome no
objeto devolvido (`sz=0 cap=15` no cliente ⇒ passa a `"gpm_tdm"`), antes do `startLevel`.

**O que ainda falta (e não é o `startLevel`):** o `startLevel` termina com `al=1`, mas quem faz o
trabalho de *depois* — ativar o mundo no `Game`/`GameClient`, `[game+0x110]=1`, init do `GameLogic`
(0x44de04), maplist corrente, tirar a tela de carregamento — é o **chamador** `Game::loadLevel`
(0x4e8f5f, caminho do servidor `0x4e92b4`). O `GameClient` **não tem** esse slot: `vt+0x20 =
0x46d743` = `xor al,al; ret 4`. Sintomas coerentes: imediatamente depois do `startLevel` o cliente
**começa a carregar o HUD de jogo** (`[vsprintf_s] "Ingame/Scoreboard/Optionbar/option_active0.tga"`
×20) — sinal de que ele *entra* no estado in-game —, mas o **render thread termina**
(`[thread] end tid=105`) e o `present` para em **1400**: não há mundo/câmera para desenhar, e o PNG
fica na UI de antes (`e4f663df…`, 31 946 cores).

Ordem sugerida (REVISADA depois da rodada canônica — o caminho autoritativo não é o `startLevel`):

0. **O front end descarta o txn que manda carregar o nível.** Na `R137A`, imediatamente antes do
   `FORCELEVEL` disparar, o cliente recebe e **joga fora** o último FESL da cadeia:

   ```
   [printf] 05:49:45 : <-U EGAM {TID=9, GID=1, LID=1, REASON=queued, QPOS=0, QLEN=0, PORT=18567}
   [printf] 05:49:45 : Error: Unknown inbound txn (tid 9 not found).  Dropping txn...
   ```

   É esse txn ("match aceito, entre no servidor da PORT=18567") que faz o **front end** chamar
   `Game::loadLevel` — o mesmo caminho que no dedicado funciona. Enquanto ele é descartado, NENHUM
   `startLevel` chamado por fora renderiza mundo: a tela é do front end, e o `present` para em 1400
   em **todas** as rodadas (R120A inclusive, com `startLevel -> 0`). Este é o próximo alvo de verdade.

   **A aritmética do TID (medida na mesma rodada).** O cliente numera os próprios txns em sequência:
   `0xc0000001 TXN=Hello`, `0xc0000002 NuLogin`, `0xc0000003 NuGetPersonas`, `0xc0000004 NuGetAccount`,
   `0xc0000005 GetStats`, `0xc0000006 NuLookupUserInfo`, `0xc0000007 GetStats` — e as respostas voltam
   com o bit 30 ligado (`0x80000002`, `0x80000003`, …). O EGAM fabricado chega com **`TID=9`** e flag
   `0x80000000` (unsolicited, `<-U`): é o tid que o cliente **usaria** no próximo pedido, que ele nunca
   faz (o front end não chega lá). Ou seja: para o EGAM valer, ele tem de ser a **resposta** de um txn
   que o cliente realmente enviou (registro `tid -> handler`), ou o cliente tem de **enviar** o txn 8/9
   antes (o que, no jogo original, é o "join game" do front end). Um teste barato, com o que já existe:
   refazer a entrega com `flags = 0x40000000` (resposta) e `TID` de um txn registrado — o dump do
   cliente mostra na hora se sai de `<-U` para `<-A`.
1. `MAPADD` no cliente (devolve `al=0`): é o que daria mode + map de graça ao `GameClient`;
2. só depois pensar em portar os passos pós-`startLevel` (`[game+0x110]=2` em 0x4e9348,
   `0x4e4f3c`, `[game+0x9c]`) — o `GameClient` não tem o slot (`vt+0x20 = 0x46d743`);
3. o sinal `dirtroad*_compiled.mesh` só existe para quem lê o ZipArchive: o engine lê do archive em
   memória e **não** passa pelo `CreateFile`, então "0 linhas `.mesh` no log" **não** prova nada.
   Para provar, instrumentar o leitor (parse de `CompiledRoads.con` → `GeometryTemplate`) ou o
   `open by name` do ZipArchive (vt do archive montado = `0x00e6250c`).

## 6. Knobs novos (todos OFF por default)

| knob | efeito |
|---|---|
| `LEVELDBG=1` | dump de 32 B do std::string do nível na entrada/saída de `startLevel` e antes/depois no chamador (`bfh_hex32`) |
| `LTDBG=1` | entrada de `loadTemplates` (0x515578) com `dir`, `f50`, `f220` (fora do `SRVDBG`) |
| `FORCELEVEL_GAP=<bytes>` | folga entre o rascunho e o `esp` novo (default `0x2400`; **`0x8000`** preserva o nome) |
| `FORCELEVEL_MODE=<nome>` | escreve o game mode no objeto de `GameClient vt+0xf8` antes do `startLevel` |
| `LVLSTACK=1` | (já existia) `c->esp += 8` no `?sputn@` — **é o que faz `startLevel` devolver 1** |

## 7. Arquivos

```
win32_ext.c        LEVELDBG/bfh_hex32 no chamador, FORCELEVEL_GAP, FORCELEVEL_MODE
bfh_easyweb.c      LEVELDBG na entrada/saída do startLevel, LTDBG no loadTemplates, bfh_hex32
R139_EVIDENCIA.md  este arquivo
R139_match16/      frame_0400.png (f3a177d8…), frame_0900.png / frame_1400.png (e4f663df…)
/tmp/R137A_client.log   rodada canônica (LEVELDBG+LTDBG+LVLSTACK+GAP+MODE)
/tmp/R130A_client.log   A/B do `gap` (o dump que mostra o rascunho sobrescrito)
/tmp/R133A_client.log   CALLTRACE/BFHSITE (target=0, this=0x14)
/tmp/R134A_client.log   BFHREG=ebx (a perda do `this`, site 0x514809)
/tmp/R138A_client.log   BLKTRACE do caminho completo até o epílogo al=1
```

## 8. Tentativa extra: `FORCELEVEL_FULL=1` (chamar o CHAMADOR, `Game::loadLevel` 0x4e8f5f) — vai MUITO além e para no compilador de shader

Knob novo (`OFF` por default): em vez de chamar só `LevelManager::startLevel`, chama
`Game::loadLevel 0x4e8f5f(this = [[0x116e390]] GameClient, &level)` — o caminho completo do jogo
(pré-work + `startLevel` por dentro em `0x4e9259` + `[game+0x110]=2` em `0x4e9348`).
Rodada **`R142A`** (binário `c269c8bf…`), 150 s:

```
[forcelevel] FORCELEVEL_FULL: Game::loadLevel(0x4e8f5f) this=0x1472a9c0 level="Levels/seaside_skirmish/" ss=0x05fdeda0
  [vsprintf_s] "#define RAPATH 1 \n"            <- o compilador de shader do RendDX9 entra em acao
  [vsprintf_s] "#define FILTER_STM_DIFF_MIN ANISOTROPIC \n"  ...
[heap] BIG alloc 19597564 (0x012b08fc) requested (ebp chain):   <- renddx9 sub_7002a299/sub_7002d246
[heap] BIG alloc 29396332 (0x01c08d6c) requested ...
[heap] arena exhausted at 0x2689e4b0 (+148818852): returning NULL
[msvcp90] refusing string object at 0x012b8018 (import area): ??0?$basic_string@D…QAE@ABV01@@Z
[missing] tail dispatch a 0x008ab85a ... (thread 101 termina)
```

Ou seja: chamar o **chamador** leva o cliente para dentro do **init de render/shader** do RendDX9 (bem
além do `startLevel`), e o que o para agora é outro subsistema: o compilador de shader do D3DX aloca
19,5 MB, depois 29,4 MB, depois pede **148,8 MB** e o arena do heap do guest (`BFH_HEAP_BASE..0x2F000000`,
limitado em cima pelo `COM_BASE 0x30000000`) não tem mais 141 MB livres. Junto aparece
`refusing string object at 0x012b8018 (import area)`, isto é, um `std::string` construído a partir de
um ponteiro corrompido — a mesma família de "tamanho lido de lixo" que já custou outros cards.
**Correção importante (medida pelo worker do card de continuação `t_ecf4d30e`)**: o
`Game::loadLevel` escreve `[this+0x1bd]` (`0x4e9247`) e o objeto do **GameClient** tem apenas
**0x178 B** (ctor `0x4f0ee5`, `push 0x178`) — ou seja `this = GameClient` **estoura o objeto em 0x45
bytes**. Isso explica tanto o `refusing string object at 0x012b8018 (import area)` quanto os
`[fatal] host fault` em série, e desqualifica parte da leitura acima: o pedido de 148,8 MB pode ser
**consequência da corrupção**, não um tamanho de shader legítimo. O caminho do chamador só vale com um
`this` do tamanho certo (o `Game` da vtable `0xd6bf44`), não com o GameClient.

Conclusão: este caminho precisa do **init de render** (shaders/D3DX) funcionando ANTES **e** de um
objeto `Game` válido; não fecha dentro do escopo deste card. `present` do cliente nesta rodada: só `frame_0400.png` (`f3a177d8…`),
o resto da rodada preso nesse ponto (rc=124).

Nota de método: a rodada `R141A` (a primeira tentativa com `FORCELEVEL_FULL`) foi **morta por
`pkill -9 -x exe` de outro worker** que subiu o par no mesmo instante (violação do "1 writer") — o log
tem 2,4 KB e rc=137. A `R142A` rodou sozinha e é a válida.
