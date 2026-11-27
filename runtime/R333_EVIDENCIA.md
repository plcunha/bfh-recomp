# R333 — card t_78954595: a CLASSE dos imports sem handler, fechada (de 19 nomes a 0)

Binário do gate: **`/tmp/bfh-m40`** — 594 927 328 B, md5 **`5f94848f02045aba11b795ee358ab773`**.
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto). Nada foi tocado em
`/root/bfh-recovery` nem em `/root/pool/projects/bfh-browser`.

Rodadas: **R326A / R327A / R328A / R329A** (gate, iterando o handler de `WSAIoctl`),
**R330A / R331A** (config de carregamento de nível, `FORCELEVEL=1`, prova do PME),
**R332A / R333A** (gate final, binário final). Servidor `R100_server.py`, `MAPA=4 MAPB=4`,
`FORCEJOIN_QUIT=0`, `flock` de `R290_pair.sh` (1 writer).

## Resultado em uma linha

`grep -c "\[hle\] UNIMPLEMENTED"` = **0** na configuração exata do gate (era **19 nomes distintos** em
R322A), **e** o gate fecha por PNG novo: `frame_0900.png` = **`1cfe5fed…`** e `frame_1400/2000.png` =
**`d8b49a88…`**, nenhum deles entre os cinco md5 antigos (`f3a177d8 / b787881f / d9ec33d3 / e4f663df /
dc8d37e7`). Host faults: **1491** em 5 820 presents (0,26/present; baseline R322A = 522 em 1 920 =
0,27/present — mesma taxa, nenhum rip novo).

## 1. O que cada import virou (e a prova)

Todos os call sites e literais abaixo foram lidos dos binários do jogo — `bfheroes.exe`,
`RendDX9.dll`, `PCRegExp.dll` (40 exports), `MemoryDll.dll` — não deduzidos.

### PCRegExp.dll — PME é um wrapper do PCRE **real**
`PCRegExp.dll` exporta `pcre_compile/pcre_exec/pcre_study` além das 20 de `PME`. Layout medido em
`??1PME@@QAE@XZ` (0x1000943d): `real_pcre*` em **+0**, options em **+4**, extra/study em **+8**,
pares do último match em **+0xc**, `vector` em **+0x10..+0x1c**, string do padrão em **+0x20**, flag
de continuação em **+0x40**, fim do último match em **+0x44**. `?match@PME` (0x100096ea) chama
`pcre_exec(code, extra, subject, len, startoffset, 0, ovector, 3*(n+1))` e devolve `max(rc,0)`:
**não-zero = casou** (o call site faz `test eax,eax; setg bl`). O stub devolvia 0 = "não casou".

Implementado com **PCRE2 de verdade**, não com um subconjunto POSIX traduzido — a sintaxe do PME
**é** PCRE (`build_f3d.sh` ganhou `-lpcre2-8`; dependência de build: `libpcre2-dev`, presente nesta
máquina, header em `/usr/include/pcre2.h`, `PCRE2_CODE_UNIT_WIDTH 8`). Ctor (3 overloads), dtor, `match`, `operator[]` (grupo `idx` do último
match, escrito como `std::string` MSVC9 válido em `msvcp_str.c:msvcp_str_build`), `reset`,
`getMarkers`, `IsValid`, `NumBackRefs`, `options` (get/set).

**Continuação do `g` (a parte que quase passou batido):** `DeterminePcreOptions` (0x1000922e) mapeia
`i`→1 `m`→2 `s`→4 `x`→8 `U`→0x200 e, no `g`, escreve **`[this+0x40]=1`**; `match()` então usa
`startoffset = offset + [this+0x44]` e grava `[0x44]` = fim do último match, zerando quando o
**objeto** `std::string` do subject muda. Sem isso o laço de parse do RendDX9 nunca termina —
medido: **1 929 504** chamadas de `match` em 150 s. Com isso: **167** linhas `[pme]`, offsets
avançando (0 → 775 → 815 → 960 → 1101 → 1190 → 1280 → 1315…) e **44/44** matches com `rc=2`.

**Padrões reais usados pelo jogo** (`.rdata` do RendDX9, todos com mods `"mg"`):
| endereço | padrão |
|---|---|
| 0x102ecaac | `^#include\s+"(.*.d?fx)".*` |
| 0x102ecad0 | `^const\s+(?:(?:bool)|(?:int)|(?:dword))\s+([a-zA-Z0-9_]+)\s+:\s+LITERAL.*` |
| 0x102ecb20 | `^//#define\s+([a-zA-Z0-9_]+)\s+([a-zA-Z0-9_]+).*` |
| (junto de "RaShaderServer trying to add Shader ") | `^RaShader[A-Z]+[a-z_0-9][A-Za-z_0-9]*.fx$` |

O único módulo do jogo que importa `PCRegExp.dll` é o **RendDX9.dll** (6 imports) — não há uso em
`.con` de nível, então a hipótese do card ("regex para validar nome de script `.con`") **não** se
confirma: o que o PME valida é **nome de shader / fonte de shader**. `Prova`:

```
[crtsel] PME("^#include\s+"(.*.d?fx)".*","mg") match="#include \"menu.fx\"" -> 2, [1]="menu.fx"  OK
[crtsel] PME mesmo padrao, "#include <menu.fx>" -> 0 (esperado 0)  OK
[crtsel] PME(const/LITERAL) -> 2, [1]="g_exposure"  OK
```
(CRTSELFTEST=1; o primeiro e o segundo padrão são literalmente os do binário do jogo.)

### MemoryDll!nextVisualFrame — o card supunha "driver de frame"; **é `ret` puro**
`?nextVisualFrame@` → EAT 0x13c5 → thunk → **0x100029e2 = `c3`**, e `?nextPhysicFrame@` →
**0x100029e3 = `c3`** (a instrução seguinte; os dois thunks do EAT estão lado a lado e apontam para
duas instruções vazias). No build retail os exports não fazem **nada**: o handler correto é o no-op,
não um contador (a primeira versão desta rodada incrementava um contador — corrigido ao medir o
corpo real). O que não pode é o nome cair no stub genérico e sair como `UNIMPLEMENTED`.

### KERNEL32 GlobalAlloc/GlobalLock — HGLOBAL de verdade
O call site (exe 0x6622ac) pede **`GMEM_MOVEABLE|GMEM_ZEROINIT` (0x42)**, guarda o **HANDLE** em
`[esi+0x2c]`, chama `GlobalLock` para escrever a imagem dentro, e depois passa o **HANDLE** (não o
ponteiro) para `GlobalUnlock` e `CreateStreamOnHGlobal`. Implementado: tabela `handle -> bloco`
(64 entradas), `GMEM_FIXED` devolve o próprio ponteiro (como o Windows) e continua registrado,
`GlobalSize`/`GlobalFree`/`GlobalHandle` consultam a tabela, `GMEM_ZEROINIT` é honrado.

```
[crtsel] GlobalAlloc(0x42,64)=0x00d40010 GlobalLock=0x10000008 GlobalSize=64  OK
[crtsel] GlobalAlloc(0x40,24)=0x10000058 (FIXED) lock=0x10000058 size=24 free=0  OK
```

### ole32 CreateStreamOnHGlobal + GDI+ (o caminho de decoração da janela MFC)
O grupo B do F5 tinha sido **desligado** (R35) porque, ao responder `GlobalAlloc`, o caminho seguia
para `CreateStreamOnHGlobal` (0x6622e5) e `GdipAlloc` (0x661e75), **não implementados**, e escrevia
através dos NULLs. Fechado o conjunto inteiro que esse caminho usa (IAT do exe, resolvido slot a
slot): `CreateStreamOnHGlobal`, `GdipAlloc/Free`, `GdipCreateBitmapFromStream[ICM]`,
`GdipCloneImage`, `GdipGetImageWidth/Height`, `GdipCreateFromHDC`, `GdipDisposeImage`,
`GdipDrawImageRectI`, `GdipDeleteGraphics`. Grupo B passou a ON por padrão (`NOF5=B` ainda reverte
para o comportamento pré-F5, para bisect).

**GpStatus 0 = Ok.** O card pedia "valor de retorno correto (não 0)"; em GDI+ o 0 **é** sucesso e
devolver != 0 seria reportar erro. A imagem é **decodificada de verdade**: o handler lê o PNG/BMP/
DDS/JPEG do bloco do HGLOBAL e responde as dimensões reais.

```
[gp] CreateStreamOnHGlobal(hg=00d40010 delete=0) -> stream 30000510
[gp] bitmap<-stream 30000510: hg=00d40010 size=47201 magic=".PNG" dims=828x666 -> obj 1022b170
[crtsel] stream 0x30000110 -> GdipCreateBitmapFromStream status=0 obj=0x10000050 32x16  OK
[crtsel] GdipCreateFromHDC status=0 obj=0x10000060, GdipDeleteGraphics=0  OK
```
Limite honesto: `GdipDrawImageRectI` não pinta no back buffer GL (o desenho real vai pelo
renderer); a decodificação e as dimensões são reais, o "draw" responde Ok.

### WS2_32 WSAIoctl — SIO_ROUTING_INTERFACE_QUERY
O `winsock.c` tem `WSAIoctl`, mas **não é ele que está no build**: o build usa `bfh_winsock.c`
(o `winsock` não está em `SRCS`), e ali a chamada caía no `return 0` do `case 'W'`. O call site
(exe 0x8ad1a3, **9 argumentos stdcall**) pede **`SIO_ROUTING_INTERFACE_QUERY` (0xC8000014)**: "qual
endereço local o kernel usaria para falar com este peer". Resposta real: `connect()` num UDP
(não envia pacote) + `getsockname()`; `FIONBIO`/`FIONREAD`/`SIO_UDP_CONNRESET` também tratados.
Antes o buffer voltava zerado = **0.0.0.0** com `lpcbBytesReturned=0`.

### GDI32/USER32 (grupo B) — já existiam, agora com nargs certo
`CreateSolidBrush` (1), `CreatePen` (2), `CreateRoundRectRgn` (6), `SetWindowRgn` (3),
`DeleteObject` (1): handles opacos para o guest, que só os devolve para `SetWindowRgn`/
`DeleteObject`. O que faltava era o **nargs** de `CreateSolidBrush`/`CreatePen` na `fix5[]`
(estavam fora da tabela e herdavam 0 do `argcount.py` ⇒ 4/8 bytes de pilha vazando por chamada).

### CRT e afins
| import | implementação | por quê |
|---|---|---|
| `SetProcessWorkingSetSize` | `1` (TRUE) | já tinha nargs=3 corrigido; faltava a resposta |
| `DisableThreadLibraryCalls` | `1` | BOOL TRUE; 0 faria o loader repetir notificações |
| `_encoded_null` | **o cookie de /GS** (`[0x1135bd0]`) | encoding de ponteiro do MSVC: o NULL codificado **é** o cookie, não 0 |
| `_onexit(fn)` | registra e devolve **`fn`** | 0 significa "sem memória" e o CRT trata como falha |
| `__dllonexit(fn,pb,pe)` | devolve `fn` | mesma semântica no `DllMain` |
| `signal(sig,h)` | devolve o handler **anterior** (SIG_DFL=0) e registra | nenhum sinal é levantado por este HLE |
| `__getmainargs` | monta **argc/argv reais** de `win32_g_cmdline()` | antes devolvia 0 (sucesso) sem escrever nada |

```
[mainargs] argc=5 argv=0x100000d0
[onexit] 008aee22 registrado (total 1) de 008ae07e
```
Nenhum deles é "inofensivo": `_onexit`/`__dllonexit` devolvendo 0 fazem o CRT registrar falha, e
`_encoded_null` devolvendo 0 muda o valor com que o /GS decodifica um ponteiro NULL.

## 2. ABI: a classe de bug do `nargs` (fechada junto)
Os imports novos não estavam em nenhuma tabela e herdavam `0` do `argcount.py`; como
`__thiscall`/`__stdcall` são limpos pelo **callee**, cada chamada vazaria 4·n bytes da pilha do
caller. Adicionado em `win32.c`:
* **PCRegExp** (bloco por DLL, `__thiscall`): `?match@PME` **2**, `??APME` **2**, `??0PME` **2**
  (copy ctor **1**), `?getMarkers@` **1**, `?options@` getter **0** / setter **1**, dtor/reset/
  `IsValid` **0** — contados nos call sites do RendDX9 (0x10066371/75, 0x100663a2/a6, 0x10067844/4a).
* **stdcall** na `fix[]` (não gateada): `CreateStreamOnHGlobal 3`, `GdipAlloc 1`, `GdipFree 1`,
  `GdipCreateBitmapFromStream[ICM] 2`, `GdipCloneImage 2`, `GdipDisposeImage 1`,
  `GdipGetImageWidth/Height 2`, `GdipCreateFromHDC 2`, `GdipDeleteGraphics 1`,
  `GdipDrawImageRectI 6`, `DisableThreadLibraryCalls 1`, `signal 0` (`__cdecl`).
* `fix5[]` grupo B: `CreateSolidBrush 1`, `CreatePen 2`.

## 3. Gate (configuração exata do card)

```
mkdir -p /tmp/match40
servidor: MAPA=4 MAPB=4 NETOPIMPL_TXN=9 nice -n 19 python3 R100_server.py 18567 200 0x5A
cliente:  BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' READNAMEFIX=1 \
          FORCEJOIN=1 FORCEJOIN_AT=900 NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 \
          NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 CENSUS=1 \
          GLDUMP=900,1400,2000 GLDUMPDIR=/tmp/match40
(runner: TAG=R333A BIN=/tmp/bfh-m40 MATCH=/tmp/match40 SRVT=200 CLIT=200 FORCEJOIN_QUIT=0 ./R290_pair.sh)
```

| medida | baseline (R322A) | **R333A (este binário)** |
|---|---|---|
| `[hle] UNIMPLEMENTED` (nomes distintos) | **19** | **0** |
| lista final de UNIMPLEMENTED | 19 nomes | **(vazia)** |
| presents (200 s) | 1 920 | **5 820** |
| frame_ms_avg em present=1920 | 62,51 ms (16,0 fps) | **35,71 ms (28,0 fps)** |
| host faults | 522 | **1491** (0,26/present vs 0,27 — mesma taxa; nenhum rip novo) |
| PNG frame_0900 | `dc8d37e7…` | **`1cfe5fed…` (novo)** |
| PNG frame_1400 / 2000 | `e4f663df…` | **`d8b49a88…` (novo)** |
| `[census]` mat / V·P·W | 0 / 0·0·0 | 0 / 0·0·0 (**não fechou**) |

`[faulttotal]`: `1000 host faults ate agora, 4 rip(s) distintos: …f97f x996 …e374 x2 …` — os mesmos
quatro padrões do baseline (o `rdi=0x4032ac` × 996 é o `/GS`/`vsprintf_s "Unknown ID"` pré-existente).

## 4. Segunda rodada: o PME no caminho de verdade (R331A, `FORCELEVEL=1`)
Com `FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm
PYINIT=1` (+`PMEDBG=1 GPLOG=1`): **0 UNIMPLEMENTED**, 167 linhas `[pme]`, **114 ctors** com
`valid=1` (zero falhas de compilação), **44 matches com `rc=2`**, offsets avançando pelo fonte do
shader (`/*#OBF#*/ … string GenerateStructs[] = { "reqVertexElement", …`), e o PNG de decoração
lido como **828×666**. O laço de parse de shader do RendDX9 agora termina — antes do ajuste de
continuação ele chamava `match` 1,9 M de vezes.

## 5. O que NÃO fechou (medido, não deduzido)
* **`[census]` continua `mat=0`, `V=P=W=0`** e `draws` são UI (15 draws, 12 UI, tris=458) — a
  `SetTransform(PROJECTION)` / tris de mundo continuam no muro das rodadas anteriores
  (t_6473688a/t_49baaf1c/t_698a6c10). Nada nesta rodada toca esse caminho.
* **62 `Object.create` do `GamePlayObjects.con`** não são observáveis na config do gate (o nível
  não é carregado sem `FORCELEVEL`); na rodada com `FORCELEVEL=1` o log não traz contagem de
  `Object.create`, então o critério (a) do card **não** foi usado — o gate fechou por (c).
* `GdipDrawImageRectI` responde Ok mas não pinta no back buffer GL (o renderer é quem desenha).
