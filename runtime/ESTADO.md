# BFH — runtime nfsu2 (recompilação estática x86→C nativa)

Última atualização: **card t_6748e854 — `NuLoginPersona`/Theater `USER` NÃO sobem; a causa
medida é o login-flow do front end Flash (SwiffPlayer)**. O gate do card NÃO foi cumprido: GT30
(comando exato) fecha `CONNECT eax=1` + `ENTER ret=0x4022f9` + `addClient vec=1` sem atalho, mas
**nenhum** `RX acct/NuLoginPersona` no `fesl.log` (GT30..GT37). O servidor não é o bloqueio: ele já
manda `personas.0=POCHero` e `userInfo` com namespace/xuid/masterUserId/cid. O disparo é o filme:
`TXTT=1` mostra `flowstate 1 Initializing → 2 Connecting → 3 Logging in account` e para; o objeto do
flow (`[0x7064a2cc]`, `SwiffPlayer 0x70504f7a` via `updateAccountLoginFlow 0x70502798`) fica em
`state=2` (espera `EABackend vt[0x54]=0x4b7a8c`, `(f168&4)==4`) — e o filme **não chama** esse
predicado em state 2 (medido: só chamadas do tick/`0x4b3da1`, `ret=0x4b4961/0x4b3dbc`; a 1ª chamada
do filme, `ret=0x7054a174`, só aparece depois de `FORCEFLOW=1`). O braço de notificação
`EABackend::vt[0x58]=0x4b3dfd` **retorna cedo** porque `f168` já tem `0x14` (login feito pelo
`enter` antes de o filme existir) → o front end nunca recebe "conectado". `+logIntoSoldier 1` e
`+soldierName` (as duas formas, GT31) não populam `Settings` (a3="" em `enter`). Aberto: ordem
filme×login e `mat=0`. Ver `R_6748E854_EVIDENCIA.md`; binários `/tmp/bfh-gate57` e `/tmp/bfh-gate63`.

Anterior: **card t_21e7315f — `EABackend::vt[0x28]` (enter) chamado pelo FLUXO REAL,
com `ret=0x4022f9`; `vec 0→1` + `addClient` medidos, sem atalho nenhum**.
Quem chama: `Backend::connect` (`0x401f58`) no call site **`0x4022f6`**, alcançado por
CRT `0x8ae31b` → thunk `0x4010a5` = WinMain `0x402744` → thunk `0x401041` = GameStartup
`0x402626` → thunk `0x401091` = login `0x402359` → thunk `0x40108c` = `0x401f58`. O gate que
faltava era a setting **`AutoLogin`**: em `0x40201c..0x402071` a rotina compara
`AutoLogin` com `GSDedicated` (0) e, se forem iguais, **retorna 0 sem chamar `enter`** — e
`AutoLogin` não existe em nenhum `.con` do jogo, só na **linha de comando do launcher oficial**
(`+autoLogin 1`). A/B medido: sem `+autoLogin` → CONNECT `eax=0`, ENTER=0 (GT20/22/23); com
`+autoLogin 1` → CONNECT `eax=1`, `ENTER ret=0x4022f9`, SM `0x4b43b6` roda (`b17c=1`,
`f168=0x1`) → `refreshClients 0x66fc9f ret=0x4b48de` → cb `LocalSoldierLookup 0x670c47` →
`addClient 0x66ff61 ret=0x670c58` (call `0x670c53`) → **`vec=1`**, estado **4** (GT28,
`FORCEJOIN=0`, zero `CIGATE_FORCE`/`CIPOST`). Método: **thunks `jmp` são INLINEADOS como label
pelo lifter** (`sub_004010a5` faz `goto L_00402744`) — renomear o corpo não intercepta nada; o
rename tem de ser no thunk. Correção de premissa: `(5,20)` **não** é pré-requisito de `enter`; a
SM serve a conexão que o próprio `enter` abre e o login inteiro (Hello/NuLogin/personas/
GetStats/NuLookupUserInfo) acontece nela. Aberto: `NuLoginPersona`/Theater e `mat=0`.
Ver `R_21E7315F_EVIDENCIA.md`; binário `/tmp/bfh-gate57`.

Anterior: **card t_f8aa0482 (R42/R44) — o CPython 2.3.4 do jogo INICIALIZA no runtime**
(0 `Fatal Python error`, `Py_Initialize`/`_PyExc_Init`/`sys`/`zipimport` OK) e o muro passou a ser
o **`zipimport`**: a entrada `pylib-2.3.4.zip` é tratada como diretório e a archive nunca é aberta
(§4g do R42). Binário atual `9459c5b7f4d0e7314a2b7eb4df1d4029`. A causa raiz do fatal anterior era
o **HLE de `ctype`**: `W32_ISALNUM/_GRAPH/_ISPRINT` eram compostos de `_ALPHA`, então `isalpha('|')`
era verdadeiro e o parser de formato do `getargs.c` contava `'|'` como código de conversão →
`PyArg_ParseTuple("s|OOO")` = 0 → `__import__` → `PyImport_ImportModule("__builtin__")` = NULL →
`Py_FatalError` em `_PyExc_Init`. Consertado em `win32_ext.c` (ALNUM virou bit de predicado 0x200).

Anterior (R42): o CPython 2.3.4 do jogo RODA no runtime e para em `_PyExc_Init`. `dice_py.dll` (que o R41 mediu como o bloqueio) é **CPython 2.3.4 puro** (807
exports, todos `Py*`/`_Py*`, zero imports do exe; os bindings do jogo vivem no `bfheroes.exe`) e foi
liftado como **4º módulo guest**: base `0x70800000`, 19.102 fixups, 203 imports, **4.226 funções**
(`JTSWITCH=1`, 27,5 MB de C, gen em `gen/dpjt/`, objetos em `/tmp/dpobj`, `DPOBJ` no
`build_f3d.sh`). Cinco correções de runtime foram necessárias, e a decisiva é de **convenção de
chamada**: (1) `g_imps`/`g_nimps` não incluíam o 4º módulo, então todo import do `dice_py` caía em
`idx >= g_nimps → return 0` **antes do `POP32(eip)`** (drift de 4 B por chamada); (2) os 47 imports
estáticos do exe agora recebem o **endereço do export real** (`module_proc_name` — função liftada, ou
endereço do dado para `_Py_NoneStruct`/`PyExc_*`/`PyInt_Type`); (3) `win32_call` **não popa
argumentos** para o módulo 4: o `dice_py` é C, todo call site dele faz `add esp,N`, e o duplo pop
fazia o `PyThreadState_New` devolver o **ponteiro do interpréter** (`[ebp-4]` sobrescrito por um
`push 1`) → `PyThreadState_Swap` guardava o objeto errado → `PyImport_GetModuleDict: no module
dictionary!` em cascata; (4) `dice_py` é import estático, logo `module_preload` antes do
`win32_init()` e `g_mods[4]`; (5) `abort()` virou noreturn (era stub 0, e o `Py_FatalError`
continuava executando com o interpréter meio construído até um SIGSEGV que enterrava a mensagem
real). Também entrou a `pylib-2.3.4.zip` do dono, **reconstruída STORED (`zip -0`)** para o
`zipimport` do 2.3 não depender de zlib (o `dice_py` importa `zlib122.dll`, ainda não implementado).
**Medido**: `Py_Initialize` roda, `Py_InitModule4("__builtin__"/"sys"/"exceptions"/"host")`,
`PySys_SetPath("pylib-2.3.4.zip;scripts")`, `PyImport_ImportModule("zipimport"/"bf2")` — e então
`Fatal Python error: exceptions bootstrapping error` → `abort` dentro de **`_PyExc_Init`
(`exceptions.c:1742-1771`)**, com backtrace limpo (`_PyExc_Init+0xf4 ← _PyImport_Init+0xcb ←
Py_Initialize+0x275 ← sub_00491cdc`). **O muro agora está nomeado** (e já testado por dois lados — ver R42 §4b-4e): a cadeia é
`PyImport_ImportModule("__builtin__")` → `PyImport_Import` → `__import__` (`builtin___import__`
0x70801000) → **`PyArg_ParseTuple(tupla de 4 itens correta, "s|OOO:__import__")` devolve 0**, e o
`vgetargs1` (`sub_70820080`) sai **sem fazer nenhuma chamada** — a falha está na classificação do
caractere de formato. Tentativas medidas e descartadas como suficientes: `JTSWITCH=0` no módulo (4.303
funções, binário 04e6c19e…) e o patch do lifter que reconhece tabela de switch com índice em slot de
pilha (54 tabelas, `switch` emitido, binário 546eb6e1…; patch guardado em `tools_lift_jtmem.py`, NÃO
aplicado). No detalhe: dentro de `_PyExc_Init`, a checagem que falha é
`PyImport_ImportModule("__builtin__")`, que devolve **NULL** (sonda em `sub_7081f0d0`: `Py_InitModule4`
→ 0x10bdec50, `PyModule_GetDict` → 0x10bd5930, `PyImport_ImportModule` → 0x00000000). Descida
completa (4 sondas, R42 §4b): `import_module_level` **devolve o módulo** (0x10bd3df0), `PyImport_Import`
chama o `__import__` (`PyCFunction_Call` → `builtin___import__` em **0x70801000**, METH_VARARGS) e ali
**`PyArg_ParseTuple(tupla(4), "s|OOO:__import__")` devolve 0** — tupla correta
(`(module_name, globals, globals, silly_list)`). Ou seja: o muro final é o parser de argumentos do
CPython 2.3.4 (`vgetargs1`, `sub_70820010`), não o importador. Servidor dedicado: sessão FESL+Theater inteira e
`GM: GameManager listening`, mas **18567 continua fechada** porque `hostServer` só vem depois do
gamemode. Ver `R42_EVIDENCIA.md`; binário `e03a390dc0b0662c11ff82dfe028e866`.

Anterior: **card t_f8aa0482 (R41) — GATE NÃO CUMPRIDO, e a premissa do card estava errada**:
o cliente **não recebe `EGAM`** — o `GDAT`/`EGAM` do `fesl.log` é o `fesl_flowcheck.py` (manda os dois
de propósito, `:163-171`); o cliente de verdade para no diálogo modal do front end (só o `NO` desenhado,
`[ui-space]` 16x) e nunca manda `GLST`/`GDAT`/`EGAM` (medido de novo às 18:06:55 com o Theater
autenticado). O que **ficou pronto**: o **servidor dedicado sobe e roda a sessão de backend inteira** —
`+dedicated 1 +soldierName POCHero` (o `soldierName` é obrigatório; sem ele o processo faz `exit(0)`
em 4,1 M chamadas) → FESL `Hello`/`NuLogin`/`NuGetPersonas`/`NuLoginPersona`/`GetStats`/`NuLookupUserInfo`
\+ Theater `CONN`/`USER` (ticket da persona, `match`) + `GM: GameManager listening`, 19,5 M chamadas,
0 SIGSEGV, `[missing]` 0. Ele **não** abre a 18567 porque **nunca chama `hostServer`**: o bootstrap do
gamemode é **Python (dice_py.dll, CPython 2.3.4)** — medido `PyRun_SimpleString("import sys; sys.path =
['pylib-2.3.4.zip','python','mods/bfheroes/python','admin']")`, `Py_InitModule4("host")`,
`PyString_FromString("Object")` — e nem o `pylib-2.3.4.zip` nem o `admin/` existem nesta instalação
(é a distribuição do **cliente**). A thread de script morre em `_purecall`
(`class = ".?AVThread@hfe@dice@@"`, vtable da base) e o engine desliga em ~28 s. Três consertos de
runtime nesta rodada: (1) `basic_streambuf::sputc/sputn` + `_Lock`/`_Unlock`/`flush`/`_Osfx`/
`uncaught_exception` no HLE (o banner era escrito byte a byte e o padding rodava a `width()` lixo do
objeto de stream falso: 1,8 M `sputc` em 15 s, `eip` preso em `0x00402fc6`); (2) os dois únicos alvos
de lift que faltavam (`0x8b9950`, `0x8f97b8`); (3) `dice_py`/`_purecall`/`EXITBT` instrumentados. O
PoC agora lê `BFH_GAME_PORT` (default 18567 = `sv.serverPort`) para o `EGAM`. **Segunda metade da
rodada**: conserto real do HLE no `hx_transfer` (o corpo do POST ia dentro do bloco de headers, sem a
linha em branco — era isso que prendia o cliente em `POST /relationships/status -> empty response` e
no laço de 30 s do WinHttp) e **`KICK_TUTORIAL=<frame>`**: chama `BF2Engine::tutorialStart`
(0x0040acff) do pump de mensagens com `this` = engine singleton `0x0115ca84` — o cliente **começa a
partida**: `tutorialStart` retorna (antes nunca retornava), `swiffplayer.dll` é descarregada
(`deinitDll`), `Meme: Loading: Menu/InGame|TopLayer|Global` e o HUD ingame
(`Ingame/Scoreboard/Optionbar/option_active0.tga`) carregam. Ele para **antes de abrir qualquer
arquivo de `Levels/seaside_skirmish`**, num spin de guest em `sub_00860ccf` (de `sub_00862aa6`) —
novo ponto de partida do card do `dice_py`. Ver `R41_EVIDENCIA.md` §6.

Anterior: **card t_6c68b0e0 (R40) — GATE CUMPRIDO: `theater RX USER` com lkey VÁLIDO (`match`)**.
O `USER` já saía desde o R39B (16:36:27, `fesl.log:74210`); o defeito era o servidor validar o ticket
errado. Uma sessão FESL emite **dois** tickets: o da conta (`fsys/Login`/`acct/NuLogin`) e o da
**persona** (`acct/NuLoginPersona`) — e é o da persona que o Theater apresenta no `USER`. O
`fesl_poc.py` guardava só `_identity["lkey"]` (o da conta) e por isso registrava `MISMATCH` em toda
autenticação boa. Conserto: conjunto `_theater_tickets` (todo ticket emitido no processo entra; o
`NuLoginPersona` deixou de devolver o literal `POC-LKEY-0002` e passou a emitir
`POC-PLKEY-<userId>-<personaId>` registrado). Medido no gate (17:25:11): `RX theater USER
{LKEY=POC-PLKEY-0001-1}` → `theater USER lkey=match`, `TX USER {NAME=POCHero,CID=1}`, cliente vivo
131 s depois, `[missing]` 2 (os mesmos do R39), `[COM] invalid` 0, 0 SIGSEGV. Também medido: a
resposta ao `CONN` tem framing restrito — `kind=0x00/number=0` funciona; `kind=0x40` ecoando o tipo
do pedido **impede o `USER`** e trava o `present` em 1260 com 4 `[missing]` novos. Front end: o
cliente **entra no lobby** depois do `USER` (`GM: GameManager listening`, Magma
`/nucleus/entitlements|wallets|ofb/products|relationships` todos 200), mas nunca manda `GLST`/`GDAT`/
`EGAM`; a tela do lobby (`5adf06f0`/`cbd14c8b`) não reage a 176 hovers, a cliques, a teclado nem a
`GLST` empurrado pelo servidor — o próximo muro é o render/entrada do lobby, não o Theater.
Ver `R40_EVIDENCIA.md`.

Anterior: **card t_cd63d679 (R39) — GATE CUMPRIDO: clique na UI → NuLoginPersona → Theater 18275 conectado**.
A causa era um **thunk de ILT** (`0x0040100a` → `jmp 0x00401721`) usado como callback do listener de
mensagens da janela: o lift não tem corpo para um `jmp`, então o dispatcher engolia o call e **toda**
mensagem (`WM_SETFOCUS/ACTIVATE/KEY/MOUSE`) morria ali — o input system nunca era chamado. `dispatch.c`
agora re-despacha thunks `e9 <rel32>` (conserta os ~24 de `0x401000..0x401077` de uma vez). Com isso o
clique em (900,222) na linha `POCHero` dispara `NuLoginPersona` e o cliente abre o Theater: medido
`RX theater CONN {PROD/VERS/PLAT/LOCALE/TID}` + `TX CONN` + UDP `ECHO`, cliente vivo 121 s depois,
`[missing]` 2, 3600 presents a 19,9 fps, 0 SIGSEGV. No caminho: 6 stubs de vtable liftados (o cliente
morria com SIGSEGV por `ret 4` engolido) e `sub_0067b598` re-liftado com `JTSWITCH=1` (o laço de UI do
clique; sem ele a tela estagnava em `present=1380` com `[COM] invalid interface`). Ver `R39_EVIDENCIA.md`.

Anterior: **card t_cd63d679 (rodada R38) — INPUT DO FRONT END MEDIDO: a UI desta build não tem sumidouro de input; Theater 18275 segue sem ser aberto**.
Rotas de mensagem de janela consertadas (WM_NCCREATE/GWLP_USERDATA, duas janelas com handles e procs próprias,
PtInRect/MoveWindow, auto-acquire do DirectInput, injetor de mouse `BFH_MOUSE`). Medido: o engine **nunca** faz
poll do mouse nem do teclado no DirectInput, o `SwiffPlayer` nunca chama `GetCursorPos`/`GetAsyncKeyState`, e o
`WM_LBUTTONDOWN` da janela é só o arrasto/botões da moldura (`PostQuitMessage` no "fechar"). Nenhum
`NuLoginPersona`, nenhum `pnow/Start`, nenhum `PlasmaSocketManager` — o Theater só nasce do GameBrowser. Ver
`R38_EVIDENCIA.md`.

Anterior: **card t_b402c487 (rodada 2) — LOGIN COMPLETO: `1002` resolvido, cliente emite NuLogin**.
O bloqueio do `1002` era o **corpo do Magma no dialeto do parser do cliente**: o leitor de nome de nó do
cliente só termina em **whitespace**, então `<success>` vira o valor `"success>"` e `<token code="…">` engole
o `=`/aspas — a raiz nunca casava (`0x1773`) e o token saía vazio (`0x3f2`). O `magma_https.py` agora
reescreve **todo** corpo XML com `xml_dialect()` (um campo por linha) e o cliente: lê o token
(`[magma] token len=14 code=0`), emite `NuLogin`/`NuGetPersonas`/`NuGetAccount`/`GetStats`/`NuLookupUserInfo`,
e desenha o front end com o herói na tela. Ver `R37_EVIDENCIA.md`.

O Launcher/recompilação está de pé: o BFH roda o laço de frame a ~18 fps, desenha (15 draws/frame)
e o frame apresentado é copiado 1:1 para uma **janela X11 real** (capturada com `import`/`xwd`;
pixel-idêntica ao PNG do renderer). O caminho do frame **não tem nenhuma API UNIMPLEMENTED**;
23 chamadas de init/UI foram respondidas (A/C/D/E) e o grupo B ficou documentado-Off com causa
medida. O jogo para num diálogo "Error"/"OK" do front end Flash a partir do frame ~60 — é o muro
aberto. Ver "R35 — card F5" no fim e `R35_EVIDENCIA.md`.
Histórico: **card F4 (t_6d5775f1)** DirectInput8 real + laço contável; **card D (t_f082059f)**
pixels de verdade (D3D9→GL/llvmpipe); **F2 — GATE FECHADO**: `RendDX9.dll` liftado (38.647
funções) em `0x70000000`, device criado na HLE e frames sem crash.

## Modelo

Recompilador estático x86→C com **pilha C nativa** (não dispatcher emulado), derivado do
`th0mk/nfsu2-web` (`/root/bfh-work/nfsu2-web-src`). O lifter (`tools/lift.py`) emite para
`call` → `PUSH32(ret); sub_X(c);` e para `ret` → return nativo.

O repo antigo `/root/bfh-work/recomp` (dispatcher `rt_call`/`pend`) ficou como histórico: ele
reimplementava call/ret/tail-call à mão e travava no run loop (`pend_target=0x68693b`).

## Diretórios

- `/root/bfh-work/bfh-runtime/` — runtime + `main.c` do boot BFH.
- `/root/bfh-work/nfsu2-web-src/gen/all/` — **saída do lift do BFH** (70 arquivos:
  `shard_0000..0066.c`, `decls.h`, `fntab.c`, `impargs.c`). 116.699 funções, ~152 MB C.
- `/root/bfh-work/recomp/work/bfheroes.functions.txt` — lista de funções (116.685) usada no lift.
- Exe: `/root/bfh-work/poc/game/bfheroes.exe`.
- Binário atual: `/tmp/bfh-boot` (contém os fixes 9 e 10 abaixo).

## Build

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all
# shards (paralelo, ~1m45s)
ls $GEN/shard_*.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w -I. -I'\"$GEN\"' -c {} -o /tmp/bfhobj2/$b.o'
# runtime
for f in main mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs modheap debug autotest shard_extra shard_crt shard_crt2; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -c $f.c -o /tmp/bfhrt/$f.o; done
nice -n 19 gcc -O0 -w -I. -I$GEN -c $GEN/fntab.c -o /tmp/bfhrt/fntab.o
nice -n 19 gcc -O0 -w -I. -I$GEN -c $GEN/impargs.c -o /tmp/bfhrt/impargs.o
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/*.o -o /tmp/bfh-boot -lm -lpthread -Wl,--unresolved-symbols=ignore-all
```

Só o runtime mudou nesta fase → rebuild de `win32.c`/`win32_ext.c` + link (~40 s), sem refazer shards.

## Estado verificado (boot, /tmp/bfh-boot)

```
image 0x00400000 .. 0x012c3000   resource directory 0x012c1000
dispatch: 116699 functions registered (0 duplicates, 0 out of range), table 73.0 MB
win32: 621 imports bound to the IAT
=== BFH boot: entry sub_008ae4ff  TEB=0x00c00000 esp=0x05fef000 ===
  strstr(lpCmdLine="+sessionId=0 +gameMode=1", "+sessionId")  -> FOUND
  USER32!SystemParametersInfoA (0x00402697)          <- branch "sessionId encontrado"
  ... MSVCP90 basic_string / _time64 / 0x9bxxxx ...
  *** guest TerminateProcess(3221226505) ***         <- /GS failure (0xC0000409)
```

`grep -c "not started properly"` no log = **0**. O check passa na **primeira** chamada, pela
via correta (`_acmdln` → `lpCmdLine`), sem hack.

## Check de lançamento — como ele realmente funciona

O que parecia "caminho dinâmico sem referência" é **ILT (incremental link table)**: a região
`0x401028..0x4010a5` são thunks `jmp rel32`

```
0x401041: jmp 0x402626     <- thunk do check
0x4010a5: jmp 0x402744     <- thunk de WinMain
```

O lift **inlinou** o alvo em cada thunk, então o MESMO corpo aparece em dois shards
(`shard_0005.c:sub_00401041` == `shard_0035.c:sub_00402626`). Consequência prática: o caminho
real passa pelo thunk, então instrumentar/breakar `sub_00402626` **não dispara** — use
`sub_00401041` (ou `0x401041`).

Cadeia real: `__tmainCRTStartup (0x8ae4ff/0x8ae1e0)` → `call 0x4010a5 (WinMain)` →
`WinMain` chama `check(lpCmdLine, esi)` em `0x40276d` → thunk `0x401041` → `0x402626`:
`strstr(lpCmdLine, "+sessionId")` (IAT `0x12b9920`), e em caso de falha
`MessageBoxA` + `ShellExecuteA` + `exit` (por isso o loop de MessageBox).

`lpCmdLine` vem de `__tmainCRTStartup`:
`mov eax,[IAT __p__acmdln] ; mov esi,[eax] ; ... skip spaces/nome do exe ; push esi`.

## Causas-raiz corrigidas (fase anterior)

1. **`cpu.h: DISPATCH_TEXT_SIZE` era `0x381af1`** (o `.text` do NFSU2, 3,6 MB). O `.text` do BFH
   é `0x91d9af` (9,5 MB). Resultado: 70.858 funções "out of range" → corrigido para `0x920000`.
2. 3 inicializadores do CRT fora da lista do IDA (`0x8ae41e`, `0x8af176`, `0x8aede2`) → `shard_extra.c`.
3. `winsock_call`/`module_*`/`heap_*` ausentes → stubados em `bfh_stubs.c`.
4. Imports de **DADOS** ligados ao `IMP_MAGIC` → agora a IAT aponta para slots de dados.
5. `_initterm`/MSVCR90 plumbing → `win32_ext.c`.
6. Fechamento de funções do CRT que faltavam → `shard_crt.c`/`shard_crt2.c`.
7. `bf_malloc`, `strstr`, `_ismbblead` → `win32_ext.c`.
8. Demand paging: handler de SIGSEGV que faz commit da página guest faltante e retoma.

## Causas-raiz corrigidas NESTA fase (F1)

9. **`bf_malloc` (MemoryDll, `__cdecl`) tinha `nargs=2` em `impargs.c`** e `win32_call` faz
   `c->esp += 4*nargs` sempre. Como o call site liftado já faz `pop ecx; pop ecx` (cdecl), cada
   `bf_malloc` **vazava 8 bytes de pilha**. O primeiro `operator new(0x30)` dentro de WinMain
   (`0x40329c → bf_malloc`) desalinhou o frame: `WinMain` recebeu os args certos, mas ao chamar o
   check `[esp+0x10]` já apontava 8 bytes acima → o check recebia `arg1 = 0` → MessageBox em loop.
   **Fix:** `win32_init()` zera o cleanup dos imports `__cdecl` (mangling MSVC `@@YA`;
   `__stdcall` é `@@YG` e continua limpando).
10. **`_acmdln` tinha indireção dupla**: a IAT apontava para `0x0F030010`, que continha
   `0x0F020020`, e o valor em `0x0F020020` (a própria variável) nunca era inicializado. O CRT faz
   `mov eax,[iat]; mov esi,[eax]` e recebia **o endereço da variável** como `lpCmdLine`.
   **Fix:** IAT → `0x0F020020` e `MR32(0x0F020020) = g_cmdline`
   (`"bfheroes.exe +sessionId=0 +gameMode=1"`).
11. **Removido o force-pass** `if (needle=="+sessionId") r = p;` do HLE de `strstr` — ele mascarava
    o bug real e impedia detectar regressões. Agora há log de diagnóstico quando não encontra.

## Próximos bloqueios (na ordem em que aparecem)

1. **`std::string` do MSVCP90** (o muro atual, ~1.4k chamadas/20 s):
   `??0basic_string(PBD)`, `??0basic_string()`, `??0basic_string(const&)`,
   `??1basic_string()`, `??4basic_string=`, `??$?M` (operator<), `??$?H` (operator+),
   `?find@basic_string`. Todos UNIMPLEMENTED → retornam 0 → a *_ACRT/layout* de string fica
   inválida e o guest cai em `/GS` failure (`TerminateProcess(0xC0000409)`) em loop.
   Implementar o layout do `basic_string` do MSVC9 (union `_Bx` de 16 bytes + size + capacity),
   com alocação via `operator new` do guest.
2. `memmove_s`, `_time64`, `SystemParametersInfoA` (já retorna 0, ok), `register_err_callback`.
3. `RendDX9.dll` (D3D9) — fase F2.
4. I/O de assets (`fileio.c`), input DINPUT8.

## Dicas de depuração (aprendidas nesta sessão)

- **gdb**: `handle SIGSEGV nostop noprint pass` e `handle SIGBUS nostop noprint pass` são
  obrigatórios — sem isso o gdb intercepta o SIGSEGV do demand paging e o guest "morre".
- **Ler registradores guest no gdb**: o estado vive em `CPU`; com `$rdi` = `c` no entry de uma
  função liftada: `esp = *(unsigned int*)($rdi+16)`, `ebp = *(unsigned int*)($rdi+20)`.
  Memória guest = `g_mem + addr` (`nm /tmp/bfh-boot | grep ' g_mem$'`).
- **Pilha guest**: `x/24xw g_mem+$ebp` mostra args/ret; `[ebp+4]` = retorno, `[ebp+8]` = arg1.
- **Instrumentar shard sem sujar `gen/all`**: copie o shard para `/tmp/dbg`, adicione
  `if (getenv("CHKDBG")) fprintf(stderr, ...)` (precisa `#include <stdio.h> <stdlib.h>`) e linke
  com todos os objetos de `/tmp/bfhobj2` exceto aquele.
- `W32LOG=1` → loga cada import (cuidado: 3 GB em 90 s no loop de MessageBox).
- `STRDBG=1` → dump de `strstr(p,q)` + pilha (no máximo 12 chamadas).
- `CHKLOG=1` em `sub_00402626` **nunca dispara** (caminho passa pelo thunk `sub_00401041`).

## F2 — RendDX9.dll como segundo módulo

### O que está feito e verificado

| passo | comando / artefato | resultado |
|---|---|---|
| preparar módulo | `tools/prepare_module.py /root/bfh-work/poc/game/RendDX9.dll 0x70000000 out/rdx gen/rdx rdx_` | 4.745.216 B, sha256 `633765b5…`, pref 0x10000000 → base **0x70000000**, SizeOfImage 0x4b8000, .text 0x70001000-0x702c7e9a, **124.510 fixups**, exports `initDll@0x7020b3e7`, `deinitDll@0x7020b7f1` |
| lift | `GENOUT=gen/rdx RELOCS=out/rdx/relocs.txt SEEDS=out/rdx/seeds.txt SYMPFX=rdx_ genall.py out/rdx/image.dll 16` | **38.640 funções**, 16 shards, 182 MB C, 149 s |
| imports | `argcount.py` (sem STRICT) | **332 imports** em `gen/rdx/impargs.c` (`g_rdx_imp`) |
| runtime | `module.c`, `win32.c` | 2º módulo real: tabela `g_mods[2]`, espaço de índice de import combinado (`g_imp` → `g_srv_imp` → `g_rdx_imp`), `module_fn_at` busca nos 2 módulos |
| HLE extra | `msvcp_str.c`, `com.c` | `std::string` do MSVC9 (layout 16+4+4, inline/ptr) e o *service locator* do renderer (`IF_SVC`/`IF_STUB`) |

### Por que 0x70000000

`0x01000000-0x0F000000` são os heaps de módulo (`modheap.c`), `0x10000000-0x60000000` o heap
guest, `0x60000000+` as pilhas de thread, `0x30000000`/`0x38000000` os objetos COM/buffers.
`0x70000000` está livre e é 2 MB-aligned.

### Evidência (saída real, `/tmp/f2_gate2.log`)

```
dispatch: 116699 functions registered (0 duplicates, 0 out of range), table 73.0 MB
win32: 621 imports bound to the IAT
[module] renddx9.dll mapped at 0x70000000-0x704b8000 from /root/bfh-work/poc/game/RendDX9.dll
         (sha256 ok, 124510 fixups, 332 imports bound)
[f2] renddx9.dll mapped at 0x70000000
[f2] service locator 0x30000060
[f2] ---- initDll(0x30000060) ----
[svc] GetService("MainConsoleObjects") -> 0x300001c0
[f2] initDll -> 1
com: IDirect3D9 object 0x30000650          <- HLE D3D9 criado a pedido do renderer
```

Build: `/tmp/bfh-d3d` (harness `rdx_main.c`; objetos em `/tmp/rdxobj`, `/tmp/rdxrt`).

### Como o renderer é dirigido (mapa descoberto)

```
initDll(0x7020b3e7)  ->  locator->[+0x48](nome) para ~23 singletons
CRenderer::Create/Init (SEH, começa em 0x70248 4c)
   0x7002484c  lê settings (call 0x70007207 -> thunk -> 0x7001f501)
   0x70024dae  Direct3DCreate9(0x20)      <- único call site do módulo
   0x70024e67  Renderer::Init (0x700032b5)  <- onde CreateDevice deveria nascer
   IDirect3D9 fica em [renderer+8]
```
`0x401028..` do exe e `0x700ba158..` do DLL são **tabelas ILT** (`jmp [iat]`): procurar o
call site direto do IAT não acha nada — procure `call 0x700ba158` (Direct3DCreate9).

### Bloqueio atual (o que falta para o gate)

O renderer, antes de criar device, **sonda a versão do DirectX por COM**:
`CoInitialize` + `CoCreateInstance` em `0x7001f5db` e então métodos na interface devolvida.
Com a HLE devolvendo stub (`0x300006b0`) o guest não crasha mais, mas a sonda conclui
"no DX" e o próprio renderer abre
`MessageBox("DirectX version 9.0c or higher is required to run BF2")` e aborta antes do
`CreateDevice`. Falta devolver, por essa interface, uma versão >= 9.0c (ou descobrir qual
método o probe lê) para o fluxo seguir 0x70024e67 → `IDirect3D9::CreateDevice` (já implementado
em `com.c`, slot 4) → Present (slot 17).

Sem o bypass (`F2FORCE`), o caminho nem chega a `Direct3DCreate9`: `0x70024889` responde
`false` porque `SettingsRepostitory` (singleton **do exe**, camada BfGlobal) não existe aqui.
O patch de bring-up `F2FORCE=1` (shard_0000 copiado em `/tmp/dbg2`, 9 entradas / modo 'c')
é só diagnóstico — NÃO faz parte do build.

### Receita de build do harness

```bash
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
ls $RDX/shard_*.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c {} -o /tmp/rdxobj/$b.o'
for f in mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module rdx_main; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/rdxrt/$f.o; done
for f in fntab impargs modinfo; do nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $RDX/$f.c -o /tmp/rdxrt/rdx_$f.o; done
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/rdxobj/*.o /tmp/rdxrt/*.o \
    -o /tmp/bfh-d3d -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
```

Armadilhas aprendidas nesta fase:
- `module.c` usava `<CommonCrypto/CommonDigest.h>`: no Linux agora cai em OpenSSL (`SHA256`).
- `bfh_stubs.c` stubbava `module_by_name`/`module_known_name` e a API de `heap.c` usada por
  `com.c`; com módulos reais e COM ativos, os stubs viram conflito/NULL → ajustados
  (`gheap_bump()=1` = arenas próprias do com.c).
- `g_srv_modinfo` e `g_srv_imp` têm de existir sempre (mesmo vazios): `by_name` lê
  `info->name[0]`.
- `com_new*` fora de `com_call` precisa de `com_set_cpu(c)` (g_com_cpu).

## F2 (continuação) — device criado, frame do renderer rodando, Present ainda não

### O que mudou nesta rodada (tudo verificado rodando `/tmp/bfh-d3d`)

| # | causa-raiz | arquivo | fix |
|---|---|---|---|
| 12 | O objeto RendDX9 do harness era um bloco zerado: `[obj]` (vptr) = 0, então `[g+0x7043d060]->vtable[0x48]` (chamada virtual do próprio renderer em `0x7002b98c`) ia para 0 | `rdx_main.c` | vptr = `0x702d5cd4` (`RendDX9::\`vftable'`, achado via RTTI `.?AVRendDX9@dx9rend@hfe@dice@@`) |
| 13 | `0x7043d060` (singleton do módulo, escrito em `0x70024da8`) ficava 0 porque o init aborta no settings | `rdx_main.c` | harness publica `MR32(0x7043d060)=this` antes de `Renderer::Init` |
| 14 | **`EnumDisplaySettingsA` com `nargs=0`** em `gen/rdx/impargs.c`: os 12 bytes de stdcall ficavam na pilha do guest e o epílogo de `sub_70003ed1` (0x1001fb40) fazia `pop edi/esi/ebx` pegando os args → `ebx` virava `0x05feed78` e a chamada virtual seguinte ia para 0 | `gen/rdx/impargs.c` + `win32.c` (tabela `fix[]`) + `win32_ext.c` | nargs=3 + implementação real (DEVMODEA 156 B, lista 1920x1080…800x600) |
| 15 | `vsprintf_s` estava ausente (e é __cdecl: nargs tem de ser 0) | `win32_ext.c`/`win32.c` | implementado via `guest_vformat` + log da string formatada |
| 16 | `std::string::swap` e `operator+` (PBD+string, string+PBD) do MSVCP90 ausentes | `msvcp_str.c` | implementados |

### Evidência (uma execução, `/tmp/f2_b38.log` com `COMTRACE=1 F2_STOP_DEV=1 F2FRAME=1`)

```
com: IDirect3D9 object 0x30000650
com: CreateDevice request 0x0 (windowed)
com: IDirect3DDevice9 created 0x30000a30 (1280x720)      <- renderer (código liftado) pediu
[f2] stopped right after the renderer created its device  <- hook F2_STOP_DEV (longjmp)
[f2] ---- frame/present 0x700043cc (this=0x38000000 dev=0x30000a30) ----
  [COM] IDirect3DDevice9::CreateVertexShader           (3 arg) -> 0
  [COM] IDirect3DDevice9::CreatePixelShader            (3 arg) -> 0
  [COM] IDirect3DDevice9::CreateVertexDeclaration      (3 arg) -> 0
  [COM] IDirect3DDevice9::BeginScene                   (1 arg) -> 0
  [COM] IDirect3DDevice9::GetDeviceCaps                (2 arg) -> 0
  [COM] IDirect3DDevice9::GetDeviceCaps                (2 arg) -> 0
  [COM] IDirect3DDevice9::CreateAdditionalSwapChain    (3 arg) -> 0
  <SIGSEGV do host, addr=nil, dentro de com_call>
```

Ou seja: **o frame do renderer roda** e conduz o device da HLE (BeginScene → Clear → EndScene num run anterior sem o global do device). Falta o **Present** (slot 0x44) que fica depois do `CreateAdditionalSwapChain` — é aí que o host quebra hoje.

### Como reproduzir

```bash
cd /root/bfh-work/bfh-runtime
COMTRACE=1 F2_STOP_DEV=1 F2FRAME=1 timeout 60 /tmp/bfh-d3d
```
- `F2_STOP_DEV=1`: hook em `com.c` (handler de `CreateDevice`) que faz `longjmp` de volta ao harness logo depois do device nascer — é o que permite chegar no frame sem passar pelo build de shaders do init.
- `F2FRAME=1`: chama `RendDX9` frame `0x700043cc` (bloco real em `0x70023e6d`) com `[this+0xc]` e `[0x7043d074]` = device.

### Próximo bloqueio (ordem exata)

1. **SIGSEGV nativo (addr=nil) dentro de `com_call`** depois de `CreateAdditionalSwapChain` (handler em `com.c:4078`) — investigar: provável ponteiro de função NULL no caminho do swapchain.
2. **`D3DXAssembleShader` não implementado** (`d3dx9_29.dll`, chamado de `0x70023ea3`): o init compila shaders; sem isso `IDirect3DDevice9::CreateVertexShader` recebe bytecode inválido (hoje devolve 0 e o renderer segue com ponteiro nulo).
3. Depois disso, `Present` (device slot 17 / `0x44`) fecha o gate.
4. Rota (C) continua sendo a arquitetural: interceptar `LoadLibraryA("RendDX9.dll")`/`GetProcAddress("initDll")` no HLE e deixar o exe montar SettingsRepostitory/BfGlobal — aí o init inteiro roda no fluxo real e o harness some.

### Armadilhas novas
- `gen/rdx/impargs.c` tem outros nargs suspeitos (ex.: `_BinkCopyToBuffer@28` com 4) — o mangled `@N` dá o número certo (N/4).
- O lift funde blocos entre funções (`sub_70002950` "contém" o corpo do ctor+init); o entry real do frame é `0x700043cc` (bloco `0x70023e6d`), não o thunk `0x70023951`.

### Últimos achados (antes de fechar a rodada)

- O global **`0x7043d074` é o *device* D3D cacheado** pelo módulo (slots batem com `IDirect3DDevice9`:
  `0x1c`=GetDeviceCaps, `0x34`=CreateAdditionalSwapChain, `0x44`=Present, `0x5c`=CreateTexture).
  No fluxo real ele é escrito em `0x7002495e`; o harness agora o aponta para o device da HLE.
- Com isso o frame do renderer passou de `BeginScene/Clear/EndScene` para:
  `BeginScene → GetDeviceCaps ×2 → CreateAdditionalSwapChain → Present (0x10023fb9)`.
- O **SIGSEGV nativo com `addr=nil`** acontece exatamente ali (chamada de função NULL dentro do
  runtime, PLT), imediatamente antes de o `Present` ser logado. `F2_BARE=1` (pula
  autotest/watchdog/discord/texrep no handler) **não** evitou.
- Hook novo em `com.c`: `F2_STOP_DEV=1` faz `longjmp` para o harness logo após o `CreateDevice`
  (é o que permite chegar no frame sem passar pelo build de shaders do init).
- Diagnóstico auxiliar: `com_last_name()/com_last_method()` (último método COM chamado) e
  `com_device_obj()`.

## F2 — GATE FECHADO (2026-11-20 23:5x): device + Present pelo código liftado do RendDX9

**PASS**: o renderer (código liftado do `RendDX9.dll`) cria o device na HLE e chama `Present`
(slot `0x44`) frame após frame, sem crash. Saída real (`/tmp/f2_gate_present.log`,
`F2_PRESENTLOG=1 F2_STOP_DEV=1 F2FRAME=1 F2FRAMES=5`, exit **0**):

```
com: CreateDevice flags 0x0: x87 control word 027f -> 007f
com: CreateDevice request 0x0 (windowed)
com: IDirect3DDevice9 created 0x30000a30 (1280x720)
COM: IDirect3DDevice9::CreateVertexShader / CreatePixelShader / CreateVertexDeclaration -> S_OK
  [COM] IDirect3DDevice9::BeginScene -> 0x00000000
  [COM] IDirect3DDevice9::GetDeviceCaps x2 -> 0x00000000
  [COM] IDirect3DDevice9::CreateAdditionalSwapChain (3 arg) -> 0x00000000
com: IDirect3DDevice9::Present #1 (slot 0x44) -> S_OK
[f2] frame 1 returned
... idem frames 2..5, Present #2..#5 ...
```

### Causas-raiz desta rodada

| # | causa-raiz | arquivo | fix |
|---|---|---|---|
| 17 | **`D3DXAssembleShader` devolvia S_OK sem escrever `*ppShader`**. O código liftado faz `mov eax,[ppShader]; mov ecx,[eax]; call [ecx+0xc]` (slot `0xc` = `ID3DXBuffer::GetBufferPointer`); com `ppShader == NULL` isso vira **called object NULL** → SIGSEGV `addr=nil` exatamente antes do `CreateAdditionalSwapChain`/`Present`. Era ESSE o NULL do `call *0x44`, não o swapchain. | `win32.c` | handler `D3DXAssembleShader` (7 args, `@0x70023ea3` e `@0x70023ef1`) que devolve um `ID3DXBuffer` real + zera `*ppErrorMsgs` |
| 18 | **`D3DXAssembleShader` com `nargs=0`** em `gen/rdx/impargs.c`: é stdcall de **7** args e o call site liftado **não** desempilha (`PUSH` de 7 + retorno direto para locals de `ebp`) → 28 bytes de lixo por shader montado | `win32.c` (`fix[]`) | `nargs=7` (+ `D3DXCreateBuffer`=2) |
| 19 | **Símbolos do runtime NFSU2 ausentes do link** viram "chamada para o padding depois da PLT anterior": `vs_compile` (chamado por `CreateVertexShader`/`CreatePixelShader`) e `watchdog_on_present`/`hfr_fast`/`texrep_frame` (chamados no handler de `Present`) → SIGSEGV `addr=nil`/`addr=0x22` em endereço de padding (`0x3a4c20`, `0x3a6140`) | link F2 + `bfh_f2_stubs.c` (novo) | `vsemu.c` de `nfsu2-web-src/runtime` compilado no link (compilador de shader token real) + stubs inertes dos subsistemas NFSU2 (watchdog/discord/texrep/perflog/hfr) |

### HLE nova: `ID3DXBuffer` (`d3d9_tables.h` + `com.c`)
- interface `IF_D3DXBUF` com `{QueryInterface, AddRef, Release, GetBufferPointer@0xc, GetBufferSize@0x10}`
  e `com_d3dxbuf_new(src,len)` (payload em memória guest; header COM normal).
- `D3DXAssembleShader` monta um programa **estruturalmente válido e vazio** para o perfil declarado
  no início do fonte (`ps_`/`vs_` → token de versão + `END`, 8 bytes), que é exatamente o que
  `Create*Shader` deste runtime consome. **Limite honesto**: o runtime não tem compilador de
  HLSL/asm de shader — o *conteúdo* dos shaders do BFH ainda não é compilado (card de D3DX);
  o que a F2 prova é o caminho device→swapchain→Present.

### Como reproduzir (receita de build ATUALIZADA)

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
# runtime do jogo + harness (só os alterados precisam recompilar)
for f in mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs \
         modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module rdx_main bfh_f2_stubs; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/rdxrt/$f.o; done
# vsemu.c: o compilador de shader token (vem do runtime NFSU2 completo)
nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/runtime -c \
  /root/bfh-work/nfsu2-web-src/runtime/vsemu.c -o /tmp/rdxrt/vsemu.o
for f in fntab impargs modinfo; do nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $RDX/$f.c -o /tmp/rdxrt/rdx_$f.o; done
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/rdxobj/*.o /tmp/rdxrt/*.o \
    -o /tmp/bfh-d3d -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
# gate
F2_PRESENTLOG=1 F2_STOP_DEV=1 F2FRAME=1 F2FRAMES=5 nice -n 19 timeout 120 /tmp/bfh-d3d
```

### Próximo muro (F3) — init completo, sem o harness pular o meio
Rodando **sem** `F2_STOP_DEV` (`COMTRACE=1 F2FRAME=1 /tmp/bfh-d3d`, log `/tmp/f2_b50_fullinit.log`)
o init continua: `vsprintf_s` monta os `#define A2MEnable/A2MDisable`, o renderer pede serviços
(`IRdxServiceStub::s14`) e então:

```
[UNRESOLVED INDIRECT CALL] target=0x00000000  return=0x7005a260
    ecx=380003e8 eax=380003e8 arg1=00000007
[fatal] SIGSEGV ... guest eip=0x70072e88 last COM=s14 m14
```

`0x380003e8` é um objeto do harness com **vptr = 0** (o stub de serviço que a HLE devolve) — é o
mesmo muro de sempre: **os singletons de settings/BfGlobal do exe**. Rotas: **(C)** interceptar
`LoadLibraryA("RendDX9.dll")`+`GetProcAddress("initDll")` no HLE e deixar o exe montar os
singletons (preferida, o exe já está 100% liftado) ou **(A)** implementar os singletons no runtime.
Nada disso bloqueia a F2: o gate (device + Present pelo código do renderer) está fechado.

## F3 — I/O de arquivos: dois bugs de LIFT/LINK encontrados; gate NÃO fechado

**Resultado honesto: o gate da F3 (N arquivos do jogo abertos) NÃO foi atingido — 0 aberturas.**
Mas o boot saiu do loop de `/GS` e passou por TODO o init estático do CRT; o muro seguinte é
arquitetural (objeto de serviço com slot de vtable 0), o mesmo documentado na F2.

Binário desta rodada: `/tmp/bfh-f3` (shards do exe + runtime + `genexec.o`).
Evidência: `/tmp/F3_EVIDENCE.txt`, logs `/tmp/f3_boot3.log` (antes), `/tmp/f3_boot6.log` (depois),
`/tmp/f3_w32b.log` (W32LOG).

### Causa-raiz #20 — `repz ret` mal liftado em `__security_check_cookie` (`shard_0026.c`)

`0x8adf18` = `cmp [0x1135bd0], ecx; jne 0x8adf22; 0x8adf20: f3 c3 (repz ret)`.
O lifter NÃO decodifica o `ret` com prefixo `rep` e emitiu:

```c
L_008adf20: unsupported_insn(c, 0x8adf20u, "repz ret"); goto L_008aec76;  /* WRONG */
```

Como `L_008aec76` é o corpo de `__report_gsfailure`, **toda verificação de cookie que PASSAVA**
caía no caminho de falha → `_crt_debugger_hook` → `TerminateProcess(0xC0000409)` em loop
(era ISSO, e não as strings, o `/GS failure` da F1).
Único sítio no lift inteiro (`grep -c unsupported_insn gen/all/*.c` = 1).
**Fix:** o bloco passou a ser `return;` (semântica de `f3 c3`). Arquivo: `gen/all/shard_0026.c`.

### Causa-raiz #21 — `run_generated` (interpretador de código NÃO liftado) faltava no link

4484 inicializadores estáticos do exe (`.CRT$XCU` em `.rdata` `0xd1f208..0xd23818`) apontam para
funções em `0xcf6xxx..0xd0xxxx` que **não estão na lista de funções liftadas** (`nm` = 0 símbolos
`sub_00cf*`). Elas rodam pelo `dispatch_indirect` → `g_dtab` = 0 → `run_generated`.
Sem `genexec.o` no link, `run_generated` era símbolo não resolvido → a chamada caía no padding da
PLT e **os inicializadores não faziam efeito**.
Consequência visível: `[0x11dc61c]` (singleton de settings, escrito só em `0xcf6697`:
`mov [0x11dc61c], eax`) ficava 0; o exe então fazia `ecx = MR32(0x11dc61c)` = 0 e inseria as
configurações padrão num `std::map` em `0x90` (objeto inexistente) → loop de milhões de
`operator<` (visto em W32LOG).

**Fix:** `genexec.o` no link + `bfh-runtime/genexec.c` (cópia própria) com opcodes que faltavam:
x87 (`D8..DF`: fld/fst/fstp m32/m64, fild/fistp, fadd/fmul/fsub/fdiv(+r), fld st(i), fxch, fld1,
fldz, fchs, fabs, fldcw/fnstcw/fnstsw), `0x84/0x86/0x87`, `xchg eax,r`, `0x80`, `0xF6`, `0xFE`,
shifts 8-bit (`0xC0/0xD0/0xD2`), `cwde/cdq/sahf/lahf/leave/lock/fwait`, prefixo `fs:/gs:`
(`A1/A3`), `rep movs/stos` e `rep ret`, `movs/stos` simples.
`GENTRACE=1` passou a logar (uma vez por opcode) o que o interpretador não executa.

### Receita de build ATUALIZADA

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
# (shards do exe já compilados em /tmp/bfhobj2; shard_0026.c tem o fix do cookie)
nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $GEN/shard_0026.c -o /tmp/bfhobj2/shard_0026.o
for f in main mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs \
         modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module bfh_f2_stubs genexec; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/bfhrt3/$f.o; done
cp /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/bfhrt3/
# rdx_fntab/rdx_impargs/rdx_modinfo: win32.c referencia g_rdx_imp[]/g_rdx_imp_count
nice -n 19 gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt3/*.o /tmp/rdxrt/rdx_fntab.o /tmp/rdxrt/rdx_impargs.o \
     /tmp/rdxrt/rdx_modinfo.o -o /tmp/bfh-f3 -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
GENTRACE=1 FILELIST=1 timeout 60 nice -n 19 /tmp/bfh-f3
```

### Muralha atual (ordem exata) — bloqueia a F3

`sub_0048be6c` → `sub_00470b38` → **chamada virtual com slot 0** (`target=0x00000000`,
`return=0x00470b59`, `ecx` = objeto no heap `0x102bbfdc`): objeto de serviço cujo vtable o runtime
não monta (mesma família do muro C/A da F2 — singletons `BfGlobal`/`SettingsRepostitory`).
Em volta dele o guest gira em `basic_string::swap`/ctor de cópia (4,8M/25 s) e **nenhum**
`CreateFileA`/`FindFirstFileA` é chamado ainda → `fileio_call` não é alcançado.
Rotas: **(C)** interceptar `LoadLibraryA("RendDX9.dll")`+`GetProcAddress("initDll")` no HLE e
deixar o exe montar os singletons; **(B)** liftar as funções de `0xca0000..0xcf0000` (as 4484
inicializadoras + vizinhas) em vez de interpretá-las.

### Estado do I/O de arquivos (`fileio.c`) — nada a corrigir ainda

`fileio_set_root("/root/bfh-work/poc/game/bfheroes.exe")` → root correto
(`file: game root folder = /root/bfh-work/poc/game`, logado no boot). `resolve_in` já resolve
`NFSU2\...`/relativo com case-insensitive. `fileio_call` já cobre `CreateFileA`,
`FindFirstFileA/FindNextFileA`, `GetFileSize`, `SetFilePointer`, `ReadFile/WriteFile`,
`GetFileAttributesA`, `GetFullPathNameA`, `CreateDirectoryA`, overlapped. **O que falta é o boot
chegar lá**, não a camada de I/O.

## F3 (rodada 2) — lift de 34% do .text que faltava; gate de I/O provado na camada, boot ainda antes do I/O

Binários: `/tmp/bfh-f3v3` (atual), `/tmp/bfh-f3` (rodada 1). Evidência de I/O:
`/tmp/F3_IO_EVIDENCE.txt`. Levantamento: `/tmp/genall3.log`.

### Causa-raiz #22 — 34% do `.text` nunca foi liftado (a "cauda" era só a ponta)

A lista de funções (`out/seeds.txt`, 116.685 entradas do IDA) **não cobre o binário**: 3,07 MB de
`.text` (34%) ficam em 487 buracos, sem nenhuma entrada. Não é só `0xca0000..0xd1e9af`: há um buraco
de **1,6 MB** em `0xa19807..0xba0119` e outro de 500 KB em `0xc955a4..0xd0fd8d`. São métodos
virtuais/callbacks/templates que só são alcançados por ponteiro — o closure do IDA nunca os viu.
O boot cai neles por tabela de inicializadores e o `genexec` os interpreta: ao sair da função ele
entra em dados (`[gen] cannot execute op=... at 0x012b95c8`) e destrói o estado do guest.

Sementes (`tools/gap_seeds.py`, novo): por buraco, varredura linear com `capstone` e entradas em
(a) início do buraco, (b) logo após `ret`/`retn` + padding, (c) após corrida de `int3`, (d) alvos de
`call`/`jmp rel32` dentro do buraco, (e) prólogos `55 8b ec | 55 8d 6c 24 | 55 83 ec/81 ec | 8b ff`.
Mais os 4.484 alvos da tabela `.CRT$XCU` (`0xd1f208..0xd23814`) e os endereços que o `GENLOG` viu o
interpretador executar. **128.785 sementes** → **129.051 funções** (eram 116.699), 277 MB de C.
`MISSING: 3`, traps 66 (todos de semente falsa em dados; nenhum em código executado).

### Causa-raiz #23 — o "objeto de serviço com slot 0" da F3-1 era um **IAT slot zerado por nós**

O `[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x00470b59` **não** era vtable de serviço:
`return=0x470b59` é o retorno de `call dword ptr [0x12b9540]` em `0x470b53`, e esse slot é o import
`MSVCP90!??0basic_string(ABV01)` (copy ctor). O slot estava **correto** no init (`0xf00000d6`) e
virava **0** durante o boot: o handler `?swap@` do `msvcp_str.c` foi chamado com um `this`/`other`
que apontava para dentro de `.idata` e escreveu 16 bytes por cima do slot (watchpoint de hardware no
`g_mem+0x12b9540`, gatilho em `msvcp90_call`). A partir daí **toda** chamada àquele import ia para 0
e o `dispatch_indirect` engolia a chamada deixando os argumentos na pilha → cascata de esp errado.
**Fix:** `not_a_string()` recusa objetos em `.idata/.rsrc` (com log de uma linha) e `str_valid()`
recusa um `basic_string` com tamanho/capacidade impossíveis (`size=100592312 res=4767396`) — antes
disso o `memset` do `str_assign` pedia ~4 GB e o demand pager matava o processo em `g_mem+4G`.

### Causa-raiz #24 — `?swap@` com `nargs=0`: 4 bytes de pilha vazados por chamada

`argcount.py` não lê a contagem de um import de DLL e deixa 0. `?swap@basic_string` é `__thiscall`
(`QAE`/`QAEXAAV12@@Z` = **1** argumento) e o call site **não** desempilha. Dentro do loop de
`std::vector<string>` (0x48be6c, `_Ufill`) isso deslocava o frame SEH em 4 bytes por elemento: com
~4 elementos o `__SEH_epilog4` (0x8ae022) restaurava `ebx/esi/edi` dos slots errados (`esi` virava
`0x05feeab5`) e o "end iterator" do vetor ficava `0x900048c0` → **loop infinito**. Provado com
prints no shard: `esi=0117657c` antes, `05feeab5` depois; com o fix a mesma sequência segue
`ebx=1,2,3,...,0x8d` (141 strings) sem corromper nada.
**Fix:** `nargs=1` para `?swap@?$basic_string...QAEXAAV12@@Z` em `win32.c` (`fix[]`).

### Causa-raiz #25 — imports W (`CreateFileW` & cia.) sem handler e sem nargs

`bfheroes.exe` importa **`CreateFileW`, `FindFirstFileW`, `FindNextFileW`, `DeleteFileW`, `MoveFileW`,
`CopyFileW`, `CreateDirectoryW`, `GetCurrentDirectoryW`, `SHFileOperationW`** — não as formas `A`
(que o runtime já tinha). Sem handler, o engine não abre **nenhum** arquivo.
**Feito** em `fileio.c`: conversores `w2a`/`a2w`, um *scratch* de paths (0x0F060000) para reaproveitar
os corpos `A` via `goto` (CreateFile/CreateDirectory/DeleteFile/MoveFile/CopyFile/GetFileAttributes/
FindFirst/FindNext), `WIN32_FIND_DATAW` real (`cFileName` WCHAR[260] em +44, 592 B) e
`SHFileOperationW` (FO_DELETE/MOVE/COPY/RENAME sobre `pFrom`, lista dupla-NUL).
**nargs corretos** em `win32.c fix[]` (7/2/1/2/3/2/2/2/1).

### `msvcp90_call`: predicados `__cdecl` recusados pelo `if (!self)`

`??$?M` (operator< de string, `YA_NABV...`) é função livre `__cdecl`: `ecx` não significa nada. O
handler exigia `ecx != 0` e devolvia "não é meu" → `UNIMPLEMENTED`, e `std::map<string,...>` precisa
dele. **Fix:** a checagem de `self` vale só para os métodos `__thiscall`; `??$?H`/`?M`/`?8`/`?9`/`?O`
seguem direto para o corpo que lê tudo da pilha.

### Evidência de I/O (gate da camada): `/tmp/F3_IO_EVIDENCE.txt`

`FILETEST=1 /tmp/bfh-f3v3` (drive direto da camada, já que o boot ainda não chega nela):

```
file: game root folder = /root/bfh-work/poc/game
  [file] CreateFileW("InstallationData.xml") -> ".../game/InstallationData.xml"  OPEN
[filetest] CreateFileW(InstallationData.xml) handled=1 handle=0x00900001
[filetest] GetFileSize -> handled=1 size=385
[filetest] ReadFile -> handled=1 ok=1 first bytes: <?xml version="1.0" ?>

  [file] FindFirstFileW("*.dll") -> found
[filetest]   find[0]: "zlib122.dll" attr=0x80
[filetest]   find[1]: "d3dx9d_29.dll" attr=0x80
[filetest]   find[2]: "msvci70.dll" attr=0x80
[filetest]   find[3]: "PCRegExp.dll" attr=0x80
  [file] CreateFileW("DATA\SETTINGS\NOPE.INI") -> ".../NOPE.INI"  FAILED
[filetest] CreateFileW(missing) handled=1 handle=0xffffffff (INVALID_HANDLE esperado)
[filetest] done: 1 opens, 1 failed
```

Ou seja: **path W→root resolvido, arquivo real aberto, tamanho, leitura (conteúdo real), scan de
diretório com nomes UTF-16 e falha limpa** para o que não existe. O que falta é **o boot chegar
nessa camada** — o engine ainda não chamou `CreateFileW` (`grep -c '\[file\]'` no boot = 0).

### Muralha atual (F3 não fechada)

O boot agora passa CRT, `_initterm` (4.488 inicializadores, com efeito real), settings, `WinMain` e
entra no init do engine: `sub_008ae4ff` → … → `sub_00ce7ff1` (inicializador) → `sub_0083248b` →
`sub_00832b3b`, onde gira (amostrado com SIGINT: `win32_call`/`getenv` dentro de
`sub_00832b3b`, depois do `??$?M` passar). É uma travessa de `std::map<string,…>` no init — o
próximo passo é saber se é loop por comparador errado ou volume.
Não há mais crash: **exit=124 (timeout), sem SIGSEGV**, e o vetor de 141 strings é montado.

### Receita de build (atualizada)

```bash
cd /root/bfh-work/nfsu2-web-src
# sementes: lista do IDA + buracos + alvos da .CRT$XCU + o que o GENLOG viu
.venv/bin/python /root/bfh-work/bfh-runtime/tools/gap_seeds.py \
    /root/bfh-work/poc/game/bfheroes.exe out/seeds.txt /tmp/seeds_gaps.txt
cat /tmp/seeds_gaps.txt /tmp/genentries*.txt | sort -u > /tmp/seeds_v3.txt
SEEDS=/tmp/seeds_v3.txt GENOUT=gen/all2 nice -n 19 .venv/bin/python tools/genall.py \
    /root/bfh-work/poc/game/bfheroes.exe 64
cp gen/all/impargs.c gen/all2/impargs.c
ls gen/all2/shard_*.c | xargs -P 6 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w \
    -I/root/bfh-work/bfh-runtime -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o /tmp/bfhobj4/$b.o'
cd /root/bfh-work/bfh-runtime   # runtime com GEN=gen/all2
nice -n 19 gcc -O0 /tmp/bfhobj4/*.o /tmp/bfhrt4/*.o /tmp/rdxrt/rdx_{fntab,impargs,modinfo}.o \
    -o /tmp/bfh-f3v3 -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
```

Ferramentas novas no runtime: `tools/gap_seeds.py`, `GENLOG=<file>` (genexec registra cada endereço
onde o interpretador é entrado — é a lista de sementes que falta), `NOFUNC=0xaddr,...` (tira
endereços do `g_dtab` para rodar no interpretador e comparar com o lift), relatório `[fatal]` no
`main.c`, e `FILETEST=1` (drive da camada de I/O).

Aviso de higiene: `gen/all2/shard_0000/0049/0054/0057/0061/0063.c` têm `fprintf` de diagnóstico
gated por `D48C314`/`D48BE6C`/`D48BF69`/`D48BFDF`/`DSEH` (custo zero sem a variável); remover antes
de um build "limpo".

## F3b (rodada 3) — o muro `sub_00832b3b` era ABI, não lift: 5 causas-raiz a menos, boot no init dos serviços

Binário: `/tmp/bfh-f3v4` (129.051 funções de `gen/all2`). Evidência completa:
**`/tmp/F3B_EVIDENCE.txt`**. Base anterior preservada em `/tmp/bfh-f3v3.base`.

### Causa-raiz #26 — `_onexit` (import __cdecl) era limpo DUAS vezes; o `esi` do `?find` virava 0

O muro amostrado (`sub_00832b3b`, dentro de `sub_0083248b` ← `sub_00ce7ff1`) **não era laço de
comparador nem volume**: o `this` do `std::map` era **NULL**. `_Tree::insert` descia em `node 0`
(`[0+0x2d] == 0`, `[0] == [0+8] == 0`) para sempre. A origem:

```
[d8244b] entry ecx=05feeee4 guard=00000000
[d8244b] after map ctor: esi=011ddac0
[d8244b] after atexit: esi=00000000 eax=ffffffff   ← esi perdido no _atexit
[d8248b] sub_0083244b -> eax=00000000
```
`_atexit` (`sub_008ae0f7`) chama `_onexit` — import **__cdecl** com 1 argumento, e o call site
liftado faz `pop ecx`. `win32_call` ainda somava `esp += 4*nargs` (nargs=1 da tabela): **over-pop de
4 bytes**, o frame do `__SEH_prolog4` derivava e o `__SEH_epilog4` restaurava `esi` do slot errado
(0). `mov eax,esi` entregava 0 ao insert.

**Fix (win32.c, `win32_init`)**: todo import de **MSVCR90.dll é __cdecl** → `nargs = 0` (o call site
liftado já limpa). `_onexit`(1), `_stricmp`(2), `_getcwd`(2), `atoi`(1), `atof`(1), `exit`(1),
`fclose`(1), `_time64`(1)… vazavam/estouravam 4·n bytes por chamada. Depois do fix o registro de
classes do engine é montado (`ScoreManager`, `Player`, `SoldierNetworkable`, `SimpleObjectNetworkable`,
`RotationalBundleNetworkable`, `FreeCameraNetworkable`, `OverheadCameraNetworkable`,
`ItemObjectNetworkable`, …) e o boot **passa de `sub_00832b3b`**.

`NOFUNC=0x832b3b` **não classifica** esta função: a chamada em `sub_0083248b` é **estática**
(`PUSH32(0x832b4fc); sub_00832b3b(c);`), fora do `g_dtab` — zerar a tabela não muda nada
(confirmado: com NOFUNC o stack continua em `sub_00832b3b` nativo). Idem `sub_008ae1e0` vs
`sub_008ae4ff`: existem duas cópias liftadas da inicialização do CRT e quem roda é a de `shard_0010`.

### Causa-raiz #27 — a arena do heap do BFH comia o scratch do CRT (`0x0F02xxxx`)

`bfh_stubs.c` fazia bump a partir de `0x0F000000`, **sem limite**. O scratch do runtime mora em
`0x0F020020` (`_acmdln`), `0x0F0300xx` (`_fmode`/`__argv`) e `0x0F06..0x0F0B` (`fileio.c`). Em
segundos o bump cruzou `0x0F020020` e o `memset` do `gheap_alloc` zerou `_acmdln` →
`__tmainCRTStartup` entregou `lpCmdLine = NULL` ao `WinMain` → o check de lançamento
(`strstr(lpCmdLine, "+sessionId")` em 0x402626) caiu em `MessageBoxA` + `ShellExecuteA` + `exit()`
**1.211.492 vezes em 20 s** (o `exit` é stub e retorna).
**Fix**: arena em `0x10000000..0x2F000000` (o range que `heap.c` dá ao heap do guest e que o guard do
`overrides.c` já varre), com limite e log de exaustão.

### Causa-raiz #28 — SSO de `basic_string<wchar_t>` (limiar 8/7, não 16/15)

O HLE usava `15/16` para todo `basic_string`. No MSVC9, `basic_string<wchar_t>` tem `_BUF_SIZE = 8`,
`_Myres` inline = **7** e o limiar de heap é **8**. Com `_Myres = 15` num wstring vazio, o código do
guest (`cmp [_Myres],8; jae usa _Ptr`) lia `_Bx._Ptr = 0` → `c_str()` NULL. Agora
`str_inline_res()` / `str_min_heap()` / `DATA_EL()` são element-aware (init, assign, append, reserve,
valid, cmp, find, c_str, substr).

### Causa-raiz #29 — `malloc/calloc/realloc/free` de MSVCR90 não existiam

Eram UNIMPLEMENTED (retornavam 0). O `operator new` do exe (0x867bb1) chama o import: **todo objeto
do engine depois do `WinMain` nascia no endereço 0** e os vtables vinham de NULL
(`call [edx+0x14]` com `edi = 0`). Agora alocam na arena com header de 8 bytes (para `realloc`);
`free` é no-op (arena não reusa, e ponteiro de `bf_malloc` não pode ser desmapeado).

### Causa-raiz #30 — `?substr@`, `?compare@(pos,n,str,off,n2)`, `tolower`, `_stricmp`, `_strnicmp`, `strcpy_s`, `_time64`, `SystemParametersInfoA`

Todos UNIMPLEMENTED devolvendo 0. `tolower` zerava cada caractere: um nome de classe normalizado
virava string vazia (lookup não acha nada). `?substr@` e o `?compare@` de 5 argumentos são usados na
inicialização. Implementados (`msvcp_str.c` com `str_cmp_rng`/`str_substr`; `win32_ext.c` para os C
strings — todos __cdecl, o call site limpa).

### Gate da F3 — AINDA NÃO FECHADO

`FILELIST=1 timeout 120 /tmp/bfh-f3v4` → exit 124, `grep -c '\[file\]'` = **0**, `MESSAGEBOX` = 0.
O boot passa CRT, `_initterm`, settings, `WinMain`, o check de lançamento e o registro de classes;
entra no init dos serviços e **ainda não chega ao primeiro `CreateFileW`**. UNIMPLEMENTED restantes:
`_onexit`, `__getmainargs`, `register_err_callback` (MemoryDll).

### Novo muro (medido) — o vetor de serviços entrega NULL e o `esi` do chamador volta lixo

Loop em `0x47183f` (dentro de `sub_00471367`, `shard_0018`):
`push [ [_Myfirst] + esi*4 ] ; call [[singleton 0x11df160]+0x14]` (= `sub_008609a0`).
```
[d47183f] #1 eax(begin)=10043e60 end=10043edc esi=0 elem=00000000
[d47183f] #2 eax(begin)=10043e60 end=10043edc esi=2835184333 elem=0000dead
[d860a0] ENTER from ret=0047184d arg=[esp+4]=00000000 ecx=1003ef50
[d860a0] call#3600000 after virtual: begin=00000000 end=00000000 stride=0x24
```
O vetor de serviços está em `0x117541c` (`_Myfirst` +4, `_Mylast` +8). O `push_back` (0x472b42)
recebe valores válidos, mas **depois do primeiro crescimento o buffer novo perde o elemento 0**:
```
#1 value=10043b00 begin=00000000 count=0
#2 value=10043b20 begin=10043b10 e[0]=10043b00
#3 value=10043b40 begin=10043b30 e[0]=00000000 e[1]=10043b20   ← realocou e perdeu o 0
```
Com `vec[0] = NULL` o método virtual é chamado com NULL, dentro dele `eax = [0] = 0` e `call [eax]`
cai em 0 (`dispatch_indirect` engole); o `esi` do chamador volta **0xA9000BCD** → 3,6 milhões de
iterações em 18 s, sem fim. Próximos alvos: (a) a cópia do grow do `std::vector`
(`0x471996`/`0x471aff`, `_Alval.allocate/construct` + allocator virtual) que perde o primeiro
elemento; (b) o desbalanceamento de pilha dentro de `sub_00860544`/`sub_008609a0` que corrompe `esi`
(mesma classe do `_onexit`, agora num import __stdcall/thiscall).

### Receita de build (F3b)

```bash
cd /root/bfh-work/bfh-runtime
# shard alterado (diagnóstico gateado por env):
nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/gen/all2 -c \
    /root/bfh-work/nfsu2-web-src/gen/all2/shard_00XX.c -o /tmp/bfhobj4/shard_00XX.o
nice -n 19 gcc -O0 /tmp/bfhobj4/*.o /tmp/bfhrt4/*.o \
    /tmp/rdxrt/rdx_{fntab,impargs,modinfo}.o -o /tmp/bfh-f3v4 \
    -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all      # ~3 s de link
FILELIST=1 timeout 120 nice -n 19 /tmp/bfh-f3v4
```

Diagnósticos novos (todos por env, custo zero sem a variável): `D832B3B`, `D860544`, `D47183F`,
`D472B42`, `DMALLOC`, `MSVCPDBG` (e o `STRDBG` que já existia). Shards tocados:
`0021` (insert), `0062`/`0063` (chamador do insert), `0009`/`0010` (CRT/tabela de argv),
`0057` (`sub_008609a0`), `0050`/`0018` (loop de serviços).

### Rodada 3b — `memmove_s`, `?rfind@`, exit do guest; muro final no `basic_stringstream`

**(#31) `memcpy_s`/`memmove_s` liam a origem do argumento errado.** A assinatura é
`errno_t memcpy_s(void *dst, size_t dstsz, const void *src, size_t n)` e o handler usava
`s = ARG(c,1)` (= `dstsz`) como origem. Medido com `DCOPY=1`:

```
[dcopy] memmove_s(dst=10043b30, src=00000004, n=4) src[0]=0000dead dst[0]=00000000 from=00471bec
```

Era o grow do `std::vector` do engine (`0x471bec`) copiando do vazio: o vetor de serviços
(`0x117541c`) perdia o elemento 0, o loop `0x47183f` chamava o método virtual com **NULL**
(`call [0]` engolido pelo `dispatch_indirect`) e o `esi` do chamador voltava **0xA9000BCD** →
3,6 M de iterações em 18 s, sem fim. **Fix**: `dst=ARG0, dstsz=ARG1, src=ARG2, n=ARG3`.

**(#32) `?rfind@basic_string` sem HLE.** UNIMPLEMENTED (0x859d98/0x859db4) devolvia lixo e o
caller dimensionava buffer de pilha com ele → o check /GS disparava. Implementado (PBD/ABV/char,
com `pos`/`n`).

**(#33) `ExitProcess`/`TerminateProcess` não terminavam nada.** O runtime só imprimia e voltava,
então o caminho de falha do check de lançamento (MessageBox + `exit` stub) girava para sempre
(36 M linhas em 120 s). **Fix (`main.c`)**: `g_exit_jmp` armado em volta de `sub_008ae4ff`; um
`TerminateProcess`/`ExitProcess` do guest faz `longjmp` e o boot termina no ponto exato onde o
jogo decidiu sair.

### Muro atual (nomeado) — `basic_stringstream` sem HLE deixa um stream com vtable NULL

```
[hle] UNIMPLEMENTED MSVCP90.dll!??0?$basic_stringstream@...QAE@H@Z  (0x0085d7f4, 0x0085e24c, 0x007f7f0c)
[hle] UNIMPLEMENTED MSVCP90.dll!??6?$basic_ostream@...QAEAAV01@M@Z  (0x007f7f23)
[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x0040b02b  (arg1=1 arg2=0 arg3=0xb)
[hle] UNIMPLEMENTED MSVCR90.dll!_crt_debugger_hook
*** guest TerminateProcess(3221226505) - exiting        (0xC0000409 = STATUS_STACK_BUFFER_OVERRUN)
```
Em `0x40b020`: `ecx = [esi+0x10]; eax = [ecx]; push 1; call [eax+0x40]` — o objeto em
`[esi+0x10]` tem **vtable NULL** porque o ctor de `basic_stringstream` (e das bases
`basic_iostream`/`basic_stringbuf`) não existe no HLE; o `call` cai em 0, o dispatch engole e o
check /GS do MSVCR90 derruba o processo.

**Feito em seguida (#34)**: HLE mínimo de `basic_stringstream` em `msvcp_str.c` — side table
`obj → string` (arena), vptr fake em `0x0E000000` com todos os slots apontando para um
`ss_stub_fn` registrado por `dispatch_patch` (assim `call [eax+0x40]` retorna em vez de ir para 0),
ctor/dtor, `operator<<` (PBD/string/int/unsigned/float/double/char/int64) e `?str@` por sret. Os
5 UNIMPLEMENTED de iostream sumiram e o log caiu de 21 M para ~875 linhas. `GetThreadTimes` e
`GdiplusStartup` também entraram (stub: token em 0x0F050000, Ok).

**Muro final (ainda)**: `TerminateProcess(0xC0000409)` a partir de `sub_0040afa6+0x85`:
em `0x40b01a` o código faz `ecx = [esi+0x10]` (o vptr de um `basic_stringstream` **embutido** no
objeto `esi`), `cmp ecx,0` e `call [ecx+0x40]`; o vptr está **0**, então o `call` vai para 0, o
dispatch engole e o /GS derruba o processo — ou seja, um objeto cujo ctor nunca escreveu o vptr
está sendo destruído (caminho de cleanup) e o vptr nulo converte uma saída limpa num crash.
`SSDBG=1` mostra os ctors de stringstream que registramos (heap e pilha); o objeto de `[esi+0x10]`
não está entre eles → falta descobrir quem constrói esse objeto (classe do engine com stream
embutido) e por que o ctor dele não roda/escreve o vptr.

**Gate da F3**: `FILELIST=1 timeout 90 /tmp/bfh-f3v4` → exit 0 (o guest termina o processo),
`grep -c '[file]'` = **0**. AINDA NÃO FECHADO.

### F3c (rodada 4) — o muro do `basic_stringstream` era UM bug de prefixo FS no interpretador

Evidência: `/tmp/F3C_EVIDENCE.txt` (medidas) e `/tmp/F3C_GATE.log` (gate). Binário:
`/tmp/bfh-f3v4` (base anterior em `/tmp/bfh-f3v4.base-f3b`). Shards inalterados.

**(#35) `?erase@basic_string` sem HLE.** Com o `this` certo (depois de #37), o boot entrou num
laço em `sub_008592ae`: `push 2 / push 0 / push "//" / call find` → `cmp eax,[npos] / jne` →
`push 1 / push eax / call erase`. `?erase@...QAEAAV12@II@Z` era UNIMPLEMENTED e não mexia na
string, então `while (find() != npos) erase()` nunca terminava: **2,7 GB de log em 180 s**, só
com essa mensagem. Implementado (`msvcp_str.c`): memmove do rabo, terminador, `_Mysize`.

**(#36) O log "first call" não deduplicava nomes mangled.** `autotest_note_unimpl` guarda 48
bytes e comparava com `strcmp`; nome maior que 47 nunca casa → uma linha por chamada. Agora
`strncmp(seen[i], name, 47)`. Sem isso qualquer laço guest vira um arquivo de gigabytes.

**(#37) A RAIZ do `call [eax+0x40]` com vtable NULL (`0x40b028`, retorno `0x40b02b`).** Não era
o stringstream: era o `this` do init do engine valendo **0**.
Medido com `D410A=1` (marca `edi/esi/esp/eax` depois de cada chamada de `sub_00410ad7`):
`edi=0x1003ed90` até a chamada #8; na #9 (retorno de `sub_0040c058`) `edi=0` e
`esi=0xF00000ED`. Causa: `sub_0040c058` tem `jmp DWORD PTR [eax*4+0x40f69b]` (tabela de
switch) e o lift emite `DISPATCH_TAIL`; os alvos da tabela são **blocos no meio da função**,
não entradas de função, então `dispatch_indirect` não acha e cai no interpretador (`genexec`).
O bloco interpretado chega ao epílogo SEH do CRT, que faz `64 89 0d 00 00 00 00`
(`mov fs:[0],ecx`). O `genexec` não conhecia o prefixo `0x64` e dava `BAIL` — que **restaura
`esp`**, desfazendo os pops de `ebx/esi/edi` do epílogo. O chamador recebia `edi=0` (o `this`)
e `esi=0xF00000ED` (valor de um slot da IAT).
Cascata (uma causa só): init escreve todos os membros por `this` NULL → `[0x10]` recebe o objeto
de 0x48 bytes (daí `[0x10]=0x100e2a50`), `[this+0xa0]` fica 0 → o virtual de `sub_00407cf4` vai
para NULL → o init "falha" → cleanup chama o dtor com `this=0` → `call [eax+0x40]` → /GS.
**Fix (`genexec.c`)**: prefixos `0x64/0x65` no decode, aplicados só ao operando absoluto do
ModRM (`mod=00 rm=101`, SIB `base=101`) — a forma que o CRT usa (`fs:[0]`); mais `0xA1/0xA3`
e `lea` (que não soma a base do segmento). Medido: `GENTRACE=1` não reporta mais nenhum opcode
desconhecido e o /GS em `0x40b02b` desapareceu.

**(#38) `std::string::npos` é import de DADOS.** Segundo laço, de novo em `sub_008592ae`:
`mov ecx,[0x12b95c8]; cmp eax,[ecx]`. `IATWHO=12b95c8` → `MSVCP90.dll!?npos@?$basic_string@DU…@2IB`.
O binder preenchia todo import com `IMP_MAGIC+i`; para uma **variável** exportada o guest lê
`[[iat]]` e recebia memória não commitida (0) → `find` devolvia `0xFFFFFFFF` e a comparação nunca
casava. **Fix (`win32.c`)**: `?npos@?$basic_string` ligado como dado (`0x0F030200 = 0xFFFFFFFF`,
slot = endereço).

**(#39) `nargs=0` em métodos MSVCP90 vaza a pilha (mesma classe do `_onexit` da F3b).** Com o
laço resolvido a camada de I/O apareceu, mas com path vazio: `[file] FindFirstFileW("") -> NONE`.
`sub_00859bb4` converte UTF-8→UTF-16 com `mov edi,[0x12b928c]` (MultiByteToWideChar) e chama
`edi` duas vezes; na segunda o alvo era `0x0000000F` — `edi` voltou **15** (o número de chars).
Dentro do caminho, `sub_006a238c` chama `?allocate@?$allocator@G@std@@` (import MSVCP90)
empurrando 1 argumento; `impargs.c` deixa `nargs=0` para imports de DLL, o HLE não popava nada e
o `pop edi/pop esi` do chamador lia o argumento vazado (`edi=0x0F`, `esi=lixo`). A conversão não
acontecia, a wstring ficava vazia e o engine pedia `FindFirstFileW("")`.
**Fix (`win32.c`, junto do bloco que já corrigia `?swap@`)**: `nargs=1` para
`?allocate@?$allocator@`, `2` para `?deallocate@?$allocator@` e `2` para `?_Tidy@?$basic_string`.
**Fix (`msvcp_str.c`)**: os três implementados (arena `str_*`; `deallocate`/`_Tidy` são no-op
porque o texto das strings vive na arena e nunca é liberado).

**Gate da F3 — parcialmente cumprido.**
`FILELIST=1 timeout 180 /tmp/bfh-f3v4` → exit 0, `grep -c '[file]'` = **3**,
**0 UNRESOLVED INDIRECT CALL** (antes: `target=0 return=0x0040b02b`). O boot **passa de
`0x40b02b`**. Mas as 3 linhas são `FindFirstFileW("") -> NONE` (path vazio) — ainda não há
`CreateFileW … OPEN`. **Muro novo**: /GS (`TerminateProcess 0xC0000409`) com pilha **válida**
(`esp=0x05fee5e4`) no caminho `sub_00804dc2 → sub_00c6113e → sub_008593bd → sub_0085a230 →
sub_00859d6a`, e o último UNIMPLEMENTED antes dele é o **ctor de cópia**
`??0?$basic_string@DU…QAE@ABV01@@Z` chamado de `0x00804f2f` com **ecx=0** — mais um `this` NULL
no caminho UTF-8 → wstring → string.

Diagnósticos novos (por env, custo zero sem a variável): `D410A`, `GPDBG`, `MALLOG`, `D40B`,
`IATWHO=hhhhhhhh`, `STRDBG2`.

## Fase C (rodada 1) — carregador HLE provado; o boot real ainda morre ANTES do renderer

Evidência completa: `/tmp/CPHASE_EVIDENCE.txt`. Builds desta rodada em `/tmp/c3/` (isolados).
Probe novo: `rdxprobe.c` (binário `/tmp/c3/bfh-probe`).

### 1. Item "LoadLibrary/GetProcAddress de RendDX9.dll" — PROVADO (não precisou de patch)
O caminho já existia em `module.c` + `win32.c` (`module_known_name` → `module_load` →
`module_proc`). O probe chama os MESMOS handlers que um `call [iat]` chama (`win32_call`
com o índice do import), sem harness e sem injetar global/vptr:

```
[probe] exe imports: LoadLibraryA=77 GetProcAddress=76 FreeLibrary=75 (of 621)
[module] renddx9.dll mapped at 0x70000000-0x704b8000 (sha256 ok, 124510 fixups, 332 imports bound)
[probe] LoadLibraryA("RendDX9.dll") -> 0x70000000
[probe] GetProcAddress(0x70000000, "initDll")   -> 0x7020b3e7
[probe] GetProcAddress(0x70000000, "deinitDll") -> 0x7020b7f1
[probe] LoadLibraryA again -> 0x70000000 (same base: yes)   / FreeLibrary só descarrega na última ref
[probe] PASS
```

### 2. Os 18 serviços que o `initDll` pede (medido no código do DLL, init em execução)
`initDll` faz 18 × `{ push "Nome"; ctor std::string; ecx=locator; push &str; call [eax+0x48] }`:

```
  #  call site   serviço                global do módulo
  1  0x7020b438  SettingsRepostitory    0x70467944
  2  0x7020b463  MainConsoleObjects     0x7046794c
  3  0x7020b48e  MainConsole            0x70467980
  4  0x7020b4b9  FileManager            0x70467978
  5  0x7020b4e4  FileChangeManager      0x7046797c
  6  0x7020b50f  BfGlobal_callback      0x70467950
  7  0x7020b53a  BfGlobal_callbackData  0x70467954
  8  0x7020b565  DebugOn                0x70467958
  9  0x7020b590  DebugModules           0x7046795c
 10  0x7020b5bb  Profiler               0x70467968
 11  0x7020b5e6  System                 0x70467974
 12  0x7020b611  LoadStat               0x7046796c
 13  0x7020b63c  EventManager           0x70467960
 14  0x7020b667  FrameEventManager      0x70467964
 15  0x7020b692  ObjectManager          0x7046798c
 16  0x7020b6bd  ObjectTemplateManager  0x70467990
 17  0x7020b6e8  PlayerManager          0x70467994
 18  0x7020b713  Game                   0x704679a0
```

**ABI (bug de HLE em `com.c`, IF_SVC):** a assinatura é `GetService(const std::string&)`,
slot **0x48**; o nome chega como `&std::string` (objeto MSVCP90), não como `char*`. O handler lê
`A(c,1)` como `char*` → nome lixo. Medido (`SVCDBG=1`, `/tmp/c3/h1.log`):
`[svcdbg] #0 from 0x7020b43b a0=0x05feefd8 ... str@0x05feefd8 size=0 res=19 _Bx=0 -> ""`.
Ou seja: (a) argumento está na posição 0; (b) o `std::string` que o **próprio DLL** constrói chega
com `size=0`/`_Bx` inválido → precisa ser depurado no caminho de string (é o mesmo terreno do F3d).

### 3. Cadeia do `last COM=s14 m14` (harness, sem F2_STOP_DEV)
`IRdxServiceStub::s15` → `UNRESOLVED target=0 ret=0x7004a2a2` (é `MSVCR90!__CxxFrameHandler3`,
UNIMPLEMENTED, exceção C++ dentro do init) → `s20` → `UNRESOLVED target=0 ret=0x7005a260`
(`eax=ecx=0x380003e8`, objeto do harness com vptr 0) → `s14` ×2 → SIGSEGV `eip=0x70072e88`
acessando `g_mem+4G`. Com `F2CTOR=1` o ctor real também cai no mesmo ponto.

### 4. Onde o boot real morre (diagnóstico novo em `win32.c`)
O ramo `TerminateProcess(0xC0000409)` agora imprime `ExceptionAddress`/`saved_ret`/`saved_ebp`
(0x11fc4f4 / 0x11fc5f8 / 0x11fc5f4 do contexto do `__report_gsfailure`) + dump do frame. Antes só
havia o dump da pilha **dentro** do reporter (inútil: aquele frame é do próprio reporter).
Resultado (`/tmp/bfh-c1`, caminho mais fundo): falha em `sub_00804dc2+0x1b6` (0x804f78), a rotina de
settings/localização; o último `LoadLibrary` visto antes disso é `SoundEngine.dll`.

**Causa-raiz do /GS (medida com gdb no `/tmp/bfh-c1`)**: a primeira chamada de
`sub_008adf18` (`__security_check_cookie`) com valor errado acontece no epílogo de
`sub_00804dc2` com `guest ebp=0x05fee970`, `esp=0x05fee918`; `guest ecx=0x04e9b768` contra
cookie `0xad039bc0` ⇒ o slot `[ebp+0x70]` foi sobrescrito (o valor guardado equivale a
`0x04e9b768 ^ 0x05fee970 = 0x01175e18`, um dword com cara de ponteiro para a imagem). Cadeia:
`sub_00804dc2 ← sub_00803e88 ← sub_00482c82 ← sub_00407cf3 ← sub_00410ad7` (init do engine).
Ou seja: **é escrita real de 4 bytes no slot do cookie**, 4 bytes depois da `std::string` em
`[ebp+0x54]` — o suspeito natural é uma escrita de string de 28+ bytes nesse endereço.

**Armadilha de gdb (custou uma medição errada)**: `$ecx` no breakpoint é o registrador **host**,
não o guest. O estado do guest vive no `CPU` (`$rdi`): `ecx = *(uint*)((char*)$rdi+4)`,
`esp = +16`, `ebp = +20`. A condição correta é
`break sub_008adf18 if (*(unsigned int*)((char*)$rdi+4)) != (*(unsigned int*)((char*)g_mem+0x1135bd0))`.

### 5. Colisão de workspace (importante para quem continuar)
`t_7da81854` (F3d) roda no MESMO diretório e recompila `/tmp/bfhrt4/*.o` e edita
`win32.c`/`msvcp_str.c`/`fileio.c` (mtime 04:17/04:30/04:32). Dois links com "os mesmos" objetos dão
caminhos de boot diferentes por causa disso. Builds desta rodada foram isolados em `/tmp/c3/`.

### F3d (rodada 5) — o path vazio era o LAYOUT de `std::string`: o engine abre um arquivo de verdade

Evidência: `/tmp/F3D_EVIDENCE.txt` (medidas) e `/tmp/F3D_GATE.log` (gate). Binário: `/tmp/bfh-f3d`
(build reprodutível: `./build_f3d.sh`, shards em cache, ~5 s). Diagnósticos novos: `WSTRDBG`,
`MWLOG`, `STRALL`, `STRAUDIT`, `OPLOG`, `MSARGS`/`NO_MSARGS`, `MSVDBG`, `MSRING`, `STACKGUARD`.

**Gate.** `FILELIST=1 timeout 120 /tmp/bfh-f3d …/bfheroes.exe` → exit 0, `grep -c '[file]'` = 9,
`grep -c OPEN` = **1**, `grep -c UNRESOLVED` = 0:

```
[file] FindFirstFileW("mods\bfheroes\mods\bfheroes\settings\ranksettings.con") -> NONE
[file] Find -> "RankSettings.con" attr=0x80
[file] FindFirstFileW("mods\bfheroes\settings\ranksettings.con") -> found
[file] CreateDirectoryA("mods") -> 1
…
[file] CreateFileW("mods\bfheroes\mods\bfheroes\settings\ranksettings.con")
       -> "/root/bfh-work/poc/game/mods/bfheroes/mods/bfheroes/settings/ranksettings.con"  OPEN
```

**(#40) O layout de `basic_string` neste exe tem 4 bytes a mais na frente — era O muro.**
Medido no código inline do guest, não deduzido: em `0x859bb4` (UTF-8 → wstring) o acesso a um
`std::string<char>` é `cmp [esi+0x18],0x10 / mov ecx,[esi+0x14] / lea eax,[esi+4] / jb / mov eax,[eax]`;
em `0x836a40` (logo antes do `FindFirstFileW`), sobre o `std::wstring` em `[ebp-0x2c]`,
`cmp [ebp-0x14],8 / mov eax,[ebp-0x28] / jae / lea eax,[ebp-0x28]`. Nos dois: `_Bx` em **+4**,
`_Mysize` em **+20**, `_Myres` em **+24** — objeto de **28 bytes**, porque a classe deriva de
`_Container_base` com `_HAS_ITERATOR_DEBUGGING` e carrega o `_Myproxy` na frente. O HLE usava
0/16/20; com isso o guest lia `_Myres` como tamanho, os 4 bytes **depois** do objeto como
capacidade e os bytes 4..8 do buffer inline como **ponteiro**: `MB2WC(cp=65001 src=00000000
sl=15 …)`, a wstring saía vazia e o engine pedia `FindFirstFileW("")`. Fix: `SIZE`/`RES`/`BUF`.
(Confirma, pelo outro lado, a nota da rodada do harness: a `std::string` em `[ebp+0x54]` de
`sub_00804dc2` termina exatamente no slot do cookie em `[ebp+0x70]` — são 28 bytes, não 24.)

**(#41) `?_Tidy@?$basic_string` era no-op.** `assign(first,last)` começa com `_Tidy(0,0)` e a
versão MSVC9 termina **sempre** com `_Myres = _BUF_SIZE-1; _Mysize = _Newsize;`, ou seja, depois
dela o objeto é uma string inline vazia válida. Sendo no-op, o temporário onde a conversão é
montada continuava com lixo (`sz=100591788`), `?reserve` acreditava que havia espaço e nenhum
caractere era escrito.

**(#42) Marcador inline/heap ambíguo.** `_Myres == 15` (char) e `== 7` (wchar) significam
"texto em `_Bx`". Um bloco de 16 bytes dá `bytes/el-1` exatamente nesses valores, então um
ponteiro de arena era lido como texto inline — sintoma literal: o engine pediu o arquivo
`0x6e08_0x90f5`. Fix: `str_heap_bytes()` cresce o bloco até o marcador ser inequívoco e
`str_append` mantém inline enquanto couber (MSVC só cresce quando não cabe).

**(#43) `?append@`/`?assign@`/`?find@` só conheciam a mangling `PBD` (char).** `wstring::append(L".ini")`
é `PBG` e não fazia nada; `?find_last_of@`/`?find_first_of@` nem existiam (a #39 já tinha
custado o mesmo). Fix: elemento pelo nome + contagem dos `I` que seguem o token + as duas
famílias implementadas.

**(#44) `?begin@`/`?end@` devolvem `_String_const_iterator` (dois ponteiros) por sret.** Sem HLE
o buffer do sret ficava com o que havia na pilha e a wstring montada de `(begin,end)` saía com
três caracteres de ponteiro. Call site `0x68696d..0x686977`: `push [eax+4]; push [eax];
push [esi+4]; push [esi]` = (begin, end) em 4 dwords. Implementados, `nargs=1`.

**(#45) `operator+` de `std::string` tinha 2 das 5 sobrecargas.** A `(string,string)` caía no ramo
`(string, const char*)`, então `strlen` rodava sobre o **objeto** (`_Myproxy = 0x0010a26c` → 3
caracteres) e o caminho saía como `l\xa2\x85`. O segundo parâmetro da `(string,string)` vem
mangled como back-reference: `ABV10@0@Z`. Fix: as cinco sobrecargas explícitas.

**(#46) `nargs` de imports C++ era 0 na maioria** — a classe de bug que já tinha custado
`?swap@`, `?allocate@`, `?_Tidy@`, `?begin@/?end@`. Fix **sistemático**:
`tools/gen_import_args.py` lê o epílogo de cada export da `msvcp90.dll`/`msvcr90.dll` real
(`ret N` → N/4; `ret` → 0 = __cdecl, onde o call site popula), com a convenção tirada do nome
mangled e a extensão da função vinda da tabela de exports; gera `msvcp_args.h` (3863 entradas),
aplicado em `win32_init` para MSVCP90. Conferido contra os valores já medidos à mão
(`?swap@`=1, `?_Tidy`=2, `?substr`=3, `?find`=2, `?allocate`=1, `?deallocate`=2,
`?begin@`/`?end@`=1, copy ctor de wstring=1).

**Ainda aberto (dois pontos, nenhum deles o gate).**
(a) *Prefixo duplicado.* O engine monta o caminho de escrita como `home + path` e o `home` do
PathResolver vale `"mods/bfheroes/"` (objeto `0x100e5e08`, criado em `0x00470b59`) enquanto o
`path` já é root-relativo. `OPLOG=1` mostra os dois lados:
`??$?H a=(0,"") b=100e5e08(14,"mods/bfheroes/") from 0080407f` e
`??$?H a=05fee878(14,"mods/bfheroes/") b=05fee8ec(39,"mods/bfheroes/settings/ranksettings.con") from 0080408e`.
A **leitura** já funciona (o engine sonda o caminho root-relativo e acha
`mods/bfheroes/Settings/RankSettings.con`, casado case-insensitive). Falta achar quem
inicializa esse `home` — o valor não vem de nenhuma HLE (`SHGetFolderPathW` e `GetModuleFileName*`
não são chamados neste caminho).
(b) `/GS (0xC0000409)` com a pilha já destruída: `ExceptionAddress=0x008ae01d
saved_ebp=0x00000000 cookie_ecx=0x80000000 global_cookie=0xad039bc0`, `esp=0xfffffcdc`.
`STACKGUARD=1` mostra que a pilha já está fora da faixa quando o **reporter** começa a rodar
(`esp=0xfffffce4 … ebp=0x0000000c` servindo `IsDebuggerPresent`), logo a corrupção acontece em
código guest entre dois imports, no frame que chamou o `CreateFileW` (0x8370b4). Próximo passo:
guard no limite de entrada das funções liftadas (não só nos imports) para nomear a função.

## Fase C (rodada 2) — o boot real passa settings/localização; dois muros estruturais mortos

Build: `OUT=/tmp/bfh-c ./build_f3d.sh` (mesmos shards em cache, ~5 s). Log do gate: `/tmp/C2_GATE.log`.
Nenhum SIGSEGV e nenhum `/GS` nesta rodada: o boot **atravessa** settings, arquivos e localização.

### Fluxo real medido (quem faz o quê)

```
sub_008ae4ff  entry (CRT)
  └ _initterm → ctors globais: InGameEventSettings.con, InGameEventPriorities.con,
                ServerArchives.con, ClientArchives.con, Localization/strings.csv
  └ 0x8ae31b  call 0x4010a5 (thunk) → WinMain (0x402744)
        WinMain[esp+0xc] = lpCmdLine
        └ 0x40276d → 0x401041 (thunk) → 0x402626 = CHECK de lançamento
              strstr(lpCmdLine, "+sessionId")  [IAT 0x12b9920]
              passa: SystemParametersInfoA ; falha: MessageBoxA + ShellExecuteA + exit(666)
```
`lpCmdLine` é calculado em `0x8ae2d9`: `mov eax,[_acmdln(@0x12b97a0)]; mov esi,[eax]` + laço
DBCS de pular o nome do exe (`_ismbblead` = IAT 0x12b97a4). **Medido no gdb** (`bfh_cpu_ptr()`):

```
[WinMain#1] esp=0x05feef6c  [esp+0x0c] = 0x0f01000d  "+sessionId=0 +gameMode=1"   <- CORRETO
[WinMain#2] esp=0x05feef68  [esp+0x0c] = 0x0f01001a  "+gameMode=1"                <- 2a chamada
```
Ou seja: **o check passa na 1ª chamada** (por isso não há linha de diagnóstico para ela) e o
MessageBox em laço é da **2ª**. A 2ª existe porque `exit()` do MSVCR90 é stub que **retorna**:
depois de `call exit` em `0x8ae32f` o CRT cai em `0x8ae335` (meio do laço de pular o nome), faz
`jmp 0x8ae2e0`, re-extrai os argumentos de uma pilha 4 bytes mais baixa e **chama WinMain de novo**.
Próximo passo nomeado: (a) fazer `exit`/`_exit`/`ExitProcess` **terminarem** em vez de retornar;
(b) entender por que o WinMain devolve depois da localização (é ele que retorna, não o check).

### Causa-raiz #47 — o HLE de `?begin@`/`?end@` escrevia 12 bytes num iterator de 8 (ERA o `/GS`)
`msvcp_str.c` gravava um terceiro dword em `sret+8` "por garantia". `_String_const_iterator` é
`{_Myptr,_Mycont}` = **8 bytes**, e o call site `0x686951` entrega o buffer do sret como `[ebp-8]`:
o dword extra caía exatamente no **slot do ebp salvo** do chamador. O `leave` de `sub_00686942`
restaurava `ebp=0`, a epílogo compartilhada `/GS`+SEH (`0x8ae013`) fazia `mov esp,ebp` → `esp=0`,
e o processo morria em `TerminateProcess(0xC0000409)` com `esp=0xfffffcdc`, ~800 linhas antes do
renderer. Medido com watchpoint no campo `ebp` do `CPU` (`gdb`, `bfh_cpu_ptr()`): escrita de 0 em
`c->ebp` na linha `c->esp=c->ebp; POP32(c->ebp)` de `sub_00686942`, com o slot `[0x05fee66c]=0`.

### Causa-raiz #48 — `basic_istringstream` não existia no HLE (o boot parava de verdade)
O engine monta `std::istringstream` em `0x80da32` e lê o `.con` com
`basic_istream<char>::getline(char*,int)` (`0x80de37`). O HLE testava o literal
`"basic_stringstream"`, que **não casa** com `basic_istringstream` (`i` + `stringstream`), então o
ctor ficava UNIMPLEMENTED. Fix: família por `"stringstream"`, seed do texto a partir de
`(const string&,int)`, `?getline@` com cursor por stream.

### Causa-raiz #49 — o bit de `eof` que o guest lê tem que ser espelhado no endereço dele
O laço do parser em `0x80de28` testa o estado assim: `mov ecx,[this]; mov ecx,[ecx+4];
test byte [ecx+this+8],1`. O objeto do stream é opaco para o HLE, então em vez de emular a vbtable
do MSVC o `ss_state_bit()` grava o bit em **exatamente** `[[this]+4] + this + 8` (por stream).
Sem isso: página zerada → `eof` nunca verdadeiro → laço infinito (medido: `eip=0x0080de3d`, 99% CPU,
`clock_nanosleep(50us)` em série). `?eof@`/`?fail@`/`?bad@`/`?good@` passaram a devolver o flag —
antes caíam na lista de no-ops e devolviam `this` (não-zero), que é um `while(!eof())` infinito.

### Causa-raiz #50 — a linha de comando morava na arena do heap do guest
`g_cmdline` era `gheap_alloc(1,64,1)` = **0x10000000**, a base da arena que o heap do próprio guest
reusa; os bytes eram zerados poucas chamadas depois. Medido: `strstr("+sessionId")` recebeu
primeiro `"+gameMode=1"` e depois `""` com `_acmdln@0x0F020020` ainda apontando para lá.
Fix: `g_cmdline` em scratch fixo **0x0F010000** (fora de todo alocador).

### Diagnóstico novo e permanente
- `CPU *bfh_cpu_ptr(void)` em `main.c`: permite `gdb -p <pid>` → ler `eip/esp/ebp` e chamar
  `guest_backtrace()` num processo vivo. **É o único jeito de nomear um spin do guest** — o
  backtrace do host num laço que só chama Win32 não diz nada.
- `win32_g_cmdline()` + o log do `strstr` agora mostram `_acmdln@0x0F020020` e o buffer inteiro.
- Armadilha: `bfh-c` é PIE grande (362 MB); `pgrep -f "bfh-c ..."` casa o `timeout` **pai** e o
  gdb passa a olhar o processo errado (foi o que produziu um `bt` em `wait4`). Use `pgrep -x bfh-c`.
- Armadilha: `build_f3d.sh` precisava de `-I/root/bfh-work/nfsu2-web-src/gen/all2` para `main.c`
  (`decls.h`); corrigido.

## Fase C (rodada 3) — o re-loop do WinMain morreu; o muro agora é o init de console/módulos

Binário do gate: `/tmp/bfh-d3d` (`OUT=/tmp/bfh-d3d ./build_f3d.sh`). Log: `/tmp/C3_GATE.log`,
evidência: `/tmp/CPHASE3_EVIDENCE.txt`.

**Gate: NÃO fechado**, mas o sintoma mudou de "crash/loop" para "o próprio app desiste com 42":

```
$ cd /root/bfh-work/poc/game && timeout 120 /tmp/bfh-d3d /root/bfh-work/poc/game/bfheroes.exe
...
  [vsprintf_s] "RANK_29"
*** guest exit(42) - exiting (ret=0x008ae335)
*** guest terminated the process: exit code 0x0000002a (1146797 import calls)
exit=0    (0 SIGSEGV, 0 [fatal], 0 "GUEST MESSAGEBOX", 844 linhas)
```

### Causa-raiz #51 — `exit()` do MSVCR90 era stub que **retornava** (o re-loop do WinMain)
`exit` não tinha handler em `win32.c`: caía em `[STUB] -> 0` e voltava para o CRT. O CRT (0x8ae330)
faz `call exit` e o código **seguinte** é o laço de pular o nome do exe (0x8ae335…0x8ae2e0), que
re-entrava em `WinMain` com a pilha 4 bytes mais baixa (`lpCmdLine` perdia o primeiro argumento) →
`strstr("+sessionId")` falhava → MessageBox + `exit(666)` em laço (1.035.625 MessageBox em 20 s).
Fix: `exit`/`_exit`/`_Exit` (com código) e `_cexit`/`_c_exit` fazem `longjmp(g_exit_jmp,1)` com
`g_exit_armed` (o mesmo caminho de `TerminateProcess`) e `_exit(code)` sem arm. Resultado medido:
1 chamada de WinMain, exit code 42, sem loop.

### Fluxo real medido (mapa completo, com os endereços do guest)

```
sub_008ae4ff entry (CRT)
 └ _initterm: ctors globais (.con de settings, archives, Localization/strings.csv)
 └ 0x8ae320  WinMain(hInst=0x400000, 0, lpCmdLine, nCmdShow)
      └ 0x4010a5 (thunk) → 0x402744   "main"  (aloca o app object: bf_malloc(0x30) → [0x11df2c0])
           └ 0x401041 (thunk) → 0x402626  CHECK de lançamento + SystemParametersInfo + strstr
                └ 0x401091 (thunk) → 0x402359  WinMain do jogo
                     ├ [ [0x11df2c0] ]->vtbl+0x2c()                 (app vtable, pré-init)
                     ├ std::string(lpCmdLine) @0x12b9514
                     └ 0x4010b9 (thunk) → 0x401c9d  fábrica do app
                          ├ bf_malloc(0x130) + 0x40ad60  (ctor: vtables 0xd2b0fc/0xd2b0f4)
                          └ 0x410ad7  App::init(const std::string&)
                               └ 0x40c058(console/módulos, cmdline)  ← AQUI retorna 0
                     (se 0x401c9d devolve 0) → WinMain devolve 42 → 0x402626 → 0x402744
                                              → 0x4010a5 → 0x8ae330 `exit(42)`
```

`0x402359` devolve **42 exatamente em `L_004023ac`** (`eax=0x2a`), que é o caminho
`if (!0x401c9d(...))`. Logo: **`0x410ad7` (App::init) devolveu false**, e dentro dele o único
caminho que devolve false é `if (!0x40c058(this, cmdline))` (L_00410b3a). Os 940 k imports da
execução acontecem *dentro* de 0x40c058 (não antes).

### Causa-raiz #52 — o prefixo `mods/bfheroes/` duplicado impedia o engine de LER os .con
O engine compõe `home + path` com `home = "mods/bfheroes/"` e `path` já root-relativo, então pedia
`mods/bfheroes/mods/bfheroes/settings/InGameEventSettings.con`. Em Linux isso não existe
(case-sensitive **e** caminho dobrado) → `CANNOT OPEN` nos dois .con de InGameEvent e o settings
repository ficava incompleto. Medido antes/depois de criar
`mods/bfheroes/mods -> <root>/mods` (symlink; workaround, não fix):

```
antes:  [file]=2   CANNOT OPEN=2   (InGameEventSettings.con, InGameEventPriorities.con)
depois: [file]=13  CANNOT OPEN=0   + RankSettings/InGameEvent*/ServerArchives/ClientArchives/
                                     Localization/strings.csv todos OPEN
```
O fix de verdade é um dos dois: (a) não duplicar o prefixo na composição de path do engine, ou
(b) resolução de path case-insensitive em `fileio.c` (Windows é case-insensitive; hoje o HLE casa
nome por nome em alguns caminhos, mas não nesse).

### A parede atual: `sub_0040c058` = init de CONSOLE + overlay de "game server settings"
Decodificado do código liftado (`/tmp/sub_0040c058.c`, 1842 insns, **um único `ret`**, devolve `bl`):

- registra comandos de console (`sub_0048ca38(list, id, &name, &desc)` com ids 0x34/0x35/0…),
  strings em `.rdata` 0xd26e8c "Displays this help", 0xd26ea0 "help", 0xd26ea8 "Same as +help";
- mexe em `AIDLL.dll` (0xd26e08) e no par **GSOverlayPath / GSModDirectory** ("mods/bfheroes"),
  com os caminhos `/Settings/serversettings.con`, `/Settings/reservedSlots.con`,
  `/Settings/maplist.con` e a mensagem "dep: using '<x>' for server settings";
- cada decisão é: `r = [0x11df15c]->vtbl[+0x40](&nome, &valor)` (settings service), e
  `bl = (r->_Mysize == 0)`. Objeto medido em runtime (gdb): `[0x11df15c] = 0x1003f050`,
  vtable `0x00e76394`, **slot +0x40 = 0x8570cc** (devolve `std::string` por sret; `_Mysize` em
  +0x14 — o layout MSVC9 do F3d). `[0x11df164]` (o "loader" que `0x473343` desreferencia) = **0**
  nesse ponto.

Último call site executado antes do `ret` (medido com `NOFUNC=0x8570cc CALLTRACE=…`):
`0x0040ee40 -> 0x008570cc` (o bloco `L_0040edfd`). Depois dele só os 4 dtors de `L_0040ef44`.
Ou seja: **não é um import faltando** — o console/app init decide "falhou" no ramo de
settings e devolve 0.

### Diagnóstico novo e permanente desta rodada
- `W32TRACE=<n>` ou `W32TRACE=<skip>:<n>`: primeiras n chamadas de import **com o call site**
  (`ret=0x…`). Sem isso não se vê nada: 1,14 M chamadas, e as do WinMain estão na posição ~31 000.
- `W32IP=<lo>:<hi>`: só as chamadas feitas a partir de um intervalo de endereços (foi como o
  WinMain foi isolado: 10 linhas, `strstr` + 5×`SystemParametersInfoA` + 3 `strstr`).
- `CALLTRACE=<n>` + `CALLTRACE_FROM/TO=<hex>`: chamadas **indiretas** (site → alvo). O lift
  transforma chamada direta em chamada C, então só o que passa por `dispatch_indirect` aparece;
  para forçar uma função pelo interpretador use `NOFUNC=<addr>` (é assim que `0x8570cc` foi visto).
- `BFH_CMDLINE="bfheroes.exe …"`: linha de comando alternativa (testado: `+gameMode` não muda nada,
  exit 42 nas três variantes).
- A linha de saída agora traz o total de imports: `*** guest terminated … (N import calls)`.
- `LoadLibraryA` de DLL **sem módulo liftado** agora devolve **0** (`ERROR_MOD_NOT_FOUND`) em vez do
  placeholder `0x20000000`, porque o teste "isLoaded" do engine é `handle != 0`: com o placeholder
  ele acreditava ter carregado SoundEngine.dll e seguia com `GetProcAddress → 0`. `NFSU2_FAKE_DLL=1`
  restaura o comportamento antigo. (Medido: o boot não muda de resultado com nenhum dos dois —
  SoundEngine não é o muro.)

### O que falta (nomeado, para o próximo run)
1. Fazer `0x410ad7` (App::init) **passar** por `0x40c058`. O caminho é guest-side (o settings
   service responde pelo mapa do próprio exe), então o instrumento certo é logar as duplas
   (nome, valor) que `0x8570cc` devolve — hoje não há HLE envolvido, é preciso um hook em
   `0x8570cc` (ex.: `NOFUNC=0x8570cc` + log em `dispatch_indirect`, ou patch temporário do shard).
2. Só depois disso o caminho chega em `0x473343` (loader do renderer, `DllLoad::load` em
   `0x864d32`: `LoadLibraryA("RendDX9.dll")` → `GetProcAddress("initDll")` → `initDll(locator)`),
   que é o que o card pede. **Nada disso foi alcançado ainda**: o único `LoadLibraryA` de todo o
   boot é o de SoundEngine.dll (1 chamada, medida).
3. `0x473343` desreferencia `[0x11df164]`; esse global estava **0** no momento do console init —
   conferir quem o preenche antes de habilitar o loader.

## IF_SVC instrumentado (BFH_SVCLOG) — serviço/slot culpado nomeados, e um bug de ABI

Diagnóstico env-gated em `com.c` (`BFH_SVCLOG=1`, zero-cost quando desligado): loga cada
`GetService` do locator (nome lido do `std::string` que o próprio DLL constrói, `_Mysize`/
`_Myres`, call-site `ret=`), registra o objeto devolvido e depois **atribui cada chamada a
stub ao serviço** (`[svclog] STUB EventManager::s14 self=0x30000480 ret=0x70024d03 a1=0xb ...`).
Registro único: o stub devolve 0 e o renderer segue.

- **Lista dos 18+1 serviços do `initDll`** (call sites 0x7020b43b…0x7020b716, stride 0x2b) e o
  último antes do fim do init: `VideoSettings` (0x70024920). Tabela completa em
  `/tmp/SVC_EVIDENCE.txt`.
- **O `last COM=s14 m14` do card é `EventManager::<slot 14>`**: `mov ecx,[0x70467960]; mov
  eax,[ecx]; push &str; push idx; push 0xb; call [eax+0x38]` (VA 0x10024ced..0x10024d00) — event
  id 11, índices 1/2/3/5, `this` em ECX (não na pilha). Também `SettingsRepostitory::s20/s4`,
  `FileManager::s14`, `VideoSettings::s15`.
- **Causa-raiz do "nome vazio/lixo":** `M_SVC` declarava `{"GetService",3}` mas a chamada empurra
  **1** argumento (`push &temp`); `com_call` desempilhava 12 em vez de 4 → +8 B de drift por
  chamada subindo no frame do chamador e sobrescrevendo o `std::string` temporário (blob do arg0
  antes/depois em `/tmp/SVC_EVIDENCE.txt`: o dword que clobbera é o `ret`/o arg empurrado, e
  sobe +4 por iteração). Corrigido para `{"GetService",1}`; 19/19 nomes resolvem e o gate F2
  continua fechado (device + 5 presents, exit 0).
- **O SIGSEGV de 0x70072e88 não reproduz mais** na árvore atual; `/tmp/bfh-d3d` (boot do EXE) não
  chega ao renderer (LoadLibraryA("RendDX9.dll") = 0 → nada de GetService), então só o harness
  F2 exercita o locator. Armadilha de build: sem `bfh_metal_stubs.o` o harness morre em
  `res_pick` (símbolo 0 por `--unresolved-symbols=ignore-all`), o que não é comportamento do HLE.


## Fase F3e — o loader do renderer agora é o do JOGO (LoadLibrary/GetProcAddress de RendDX9.dll)

Evidência: `/tmp/F3E_GATE_EVIDENCE.txt`. Binários: boot `/tmp/bfh-f3e` (`OUT=/tmp/bfh-f3e
./build_f3d.sh`), teste do loader `/tmp/bfh-rdxload` (`OUT=/tmp/bfh-rdxload ./build_probe.sh`).
Logs: `/tmp/F3E_PROBE.log` (cenário com o renderer), `/tmp/F3E_PROBE_NODLL.log` (sem),
`/tmp/F3E_BOOT.log` (boot normal), `/tmp/F3E_SVCLOG.log` (nomes dos serviços).

**O que o exe faz (medido no código liftado, `sub_00864d32` = `DllLoad::load`, chamado de
0x473343 no fluxo real):** `ecx` = nome → `strcpy_s` para um buffer local → monta
`".\\" + nome` num `std::string` → **`LoadLibraryA` (0x864dc8)** → se handle,
**`GetProcAddress(h,"initDll")` (0x864e0c)** → `initDll(*(void**)0x11df160)` (locator do exe) →
`memory_update_modules(nome)` → devolve o handle; `initDll` devolvendo 0 = `FreeLibrary` + 0.

### O HLE agora responde do registry, sem I/O (win32.c + module.c)
- `module_preload("renddx9.dll")` no boot (`main.c`): mapeia a imagem + índice de dispatch UMA
  vez e deixa o módulo no registry com `refs=0`. `DllMain` NÃO roda (o entry do DLL é o
  `_DllMainCRTStartup` do MSVC9 em 0x2169dc; a init real é o `initDll` exportado, que o exe
  chama sozinho).
- `LoadLibraryA/W` **e `LoadLibraryExA/W`** (novos): nome → `module_known_name` → `module_load`
  devolve a base e sobe a referência. Com o módulo já mapeado o caminho não toca o disco
  (`m->noio` proíbe: um `map_image` só no preload). Nomes: case-insensitive, com/sem prefixo de
  pasta, com/sem `.dll` (`RENDDX9.DLL`, `renddx9`, `C:\bfh\RendDX9.dll` → 0x70000000). Qualquer
  outro nome → **0 + last_error 126** (`ERROR_MOD_NOT_FOUND`), sem placeholder.
- `GetProcAddress` no handle liftado → tabela de exports da imagem: `initDll` → **0x7020b3e7**,
  `deinitDll` → **0x7020b7f1**; nome desconhecido → 0 + **127**. Nunca cai no loader real.
- ABI: `LoadLibraryExA(name,hFile,flags)` é __stdcall de **3** args e a tabela gerada deixa 0;
  entrou no `fix[]` (`LoadLibraryExW` 3, `LoadLibraryW` 1). Sem isso a chamada de 0x869e29
  (sonda de psapi.dll) deixava 12 bytes de pilha a cada uso.

### Duas causas-raiz medidas nesta fase
1. **O build do boot não linkava os corpos do renderer.** `build_f3d.sh` ligava
   `rdx_fntab/rdx_impargs/rdx_modinfo` mas não `out/rdx` (`/tmp/rdxobj/*.o`, os `sub_700*`):
   o linker resolvia `g_rdx_fn_ptr[]` para **0** (`--unresolved-symbols=ignore-all`), então no
   dia em que o exe chamasse `initDll` o salto seria para o endereço 0 — medido:
   `nm /tmp/bfh-d3d | grep -c ' T sub_700'` = **0**; agora **14741**. Os dois scripts receberam
   `$RDXOBJ` (`RDXOBJ=/tmp/rdxobj`).
2. **/GS no frame do exe depois do initDll** (`ExceptionAddress=0x00864dfe`, cookie slot
   sobrescrito com endereços 0x70xxxxxx). Não era o initDll: era `com.o` velho ligado com
   `M_SVC{"GetService",3}`, que já tinha sido corrigido para 1 no fonte (ver seção F2 acima).
   Com o `com.o` certo o caminho fecha com **drift +0 bytes** e o /GS desaparece. Diagnóstico
   novo e permanente para esta classe: **`ESPW=1`** (`dispatch_indirect`) imprime
   `site/target/esp` de toda chamada indireta feita de dentro de um módulo liftado
   (0x70000000-0x70500000) — é assim que um callee que não desempilha o que o chamador espera
   aparece como `esp` subindo bloco a bloco.

### Medido (o código do exe chamando, não o harness)
```
[module] renddx9.dll preloaded at 0x70000000-0x704b8000: image + dispatch index in the registry
[probe] ---- exe code: DllLoad::load(0x00864d32) ecx="RendDX9.dll", locator=0x30000060 ----
[dll] LoadLibraryA(".\RendDX9.dll") -> 0x70000000 (already in the registry, no file I/O)  [ret=0x00864dce]
[dll] GetProcAddress(0x70000000, "initDll") -> 0x7020b3e7 (lifted export)  [ret=0x00864e12]
[probe] DllLoad::load returned 0x70000000, 0 file mappings, stack drift +0 bytes
```
`initDll` **executa** por esse caminho e pede os 18 serviços com os nomes certos
(`SettingsRepostitory`, `MainConsoleObjects`, `MainConsole`, `FileManager`, `FileChangeManager`,
`BfGlobal_callback`, `BfGlobal_callbackData`, `DebugOn`, `DebugModules`, `Profiler`, `System`,
`LoadStat`, `EventManager`, `FrameEventManager`, `ObjectManager`, `ObjectTemplateManager`,
`PlayerManager`, `Game`) — todos recebem o stub `IRdxServiceStub` do HLE. Sem o renderer na
pasta o caminho falha fechado: 0 + 126, **0 leituras de arquivo**, e o boot segue.

### Onde o boot normal está
Inalterado: **exit 42 em `0x40c058` (App::init)** com o mesmo número de imports (1145247, igual
ao `/tmp/bfh-d3d`), agora com o preload do renderer no boot. Ou seja: o loader está pronto e
provado, mas o boot só chega em `0x473343`/`0x864d32` quando o muro do `App::init` cair. Próximo
card (o que já estava nomeado): fazer `0x40c058` passar e, com o locator do EXE
(`[0x11df160]`), ver o `initDll` rodar no fluxo real.

## Fase C (rodada 4) — o muro não era o 0x40c058: era o ITERADOR de string; App::init agora passa dele

Evidência: `/tmp/CPHASE4_EVIDENCE.txt`. Binários `/tmp/bfh-g` (boot) e `/tmp/bfh-h`
(boot + GHOOK). Logs `/tmp/G21..G26.log` (G25 = a virada).

### A medição que derrubou a rota anterior
`0x40c058` **devolve 1**, não 0. Ferramenta nova: **GHOOK** (`/tmp/gt/ghook.c`,
`/tmp/gt/build.sh`) — `objcopy --redefine-sym sub_XXXX=bfh_real_XXXX` no `.o` do
shard + wrapper com o nome original, para funções chamadas **diretamente** (o
GTRACE/`dispatch_patch` não as vê; foi por isso que a rodada 3 ficou no escuro).
O ponto de falha real é `0x410dc8 → 0x407cf3 → 0x408167 → 0x40715f` (idioma).

```
[gh]> 40c058 -> 1      [gh]> 471367 -> 1     [gh]> 4710d5 -> 1
[gh]> 40715f lang-mgr=1004d0a0 vtbl[+0x14]=008352ce
[gh]< 40715f -> 0      [gh]< 407cf3 -> 0     [gh]< 410ad7 -> 0
```
`LanguageManager::Load("localization/strings.csv","ENG_US")` (0x8352ce) devolvia 0.
O arquivo abre e é lido certo (`BFH_READDBG=strings.csv` → `want=524288
got=524288 first=ff fe 53 00 …`), e o `substr` wide da HLE está correto
(`BFH_WSTRLOG=1` → `pos=10 cnt=6 -> size=6` = "ENG_US").

### As três causas-raiz (corrigidas)
1. **`_stricmp`/`_strnicmp`/`_wcsicmp` não estavam ligados** (impargs.c:392 =
   `0x12b98b0 "_stricmp"`). O default do `win32_call` é `r = 0`, e **0 numa
   comparação significa "igual"**: o scan de coluna casava com o primeiro campo
   (STRINGID), via coluna 0 e desistia. Implementados (`strcasecmp`/`strncasecmp`
   + laço wide). Diagnóstico novo: **`BFH_CMPDBG=<substring>`**.
2. **`_String_const_iterator` com os campos invertidos** — a raiz. O consumidor
   do próprio exe (`sub_00686915 → sub_006866ff`, o `assign(witer,witer)` que
   estreita `wstring`→`std::string`) usa o **segundo** dword como ponteiro:
   `reserve(([ebp+0x14]-[ebp+0xc])/2)`, `MR8([ebp+0xc])`, `[ebp+0xc] += 2`.
   Com `{_Myptr,_Mycont}` os dois dwords eram `self` → begin==end → **toda
   conversão saía vazia** (`[cmp] (ci) "" vs "ENG_US"` 11×). Agora
   `{+0:_Mycont, +4:_Myptr}`: `[cmp] (ci) "ENG_US" vs "ENG_US" -> 0`,
   `40715f -> 1`, **`407cf3 -> 1`**. O lift do renderer não usa `?begin@/?end@`
   (grep em `gen/rdx` = 0), então o caminho F2 não muda.
3. **`lstrlenW`, `wsprintfW`, `FindWindowExA`** não existiam — e o `wsprintfW`
   escondia uma armadilha de ABI: o call site `0x4096e2` faz `add esp,0x20`
   (cdecl variádico), então a tabela (nargs=8) faria o `win32_call` limpar 32
   bytes **a mais**. Implementado com `nargs` forçado a 0 em `fix[]` e leitura
   dos argumentos no stack (`w32_wsprintf`: `%[flags][width][.prec][l|h]
   d/i/u/x/X/c/s`, `%%`). `FindWindow*` devolve 0 (a janela do MSN não existe:
   0 é a resposta verdadeira, não um stub).

### Onde o boot está agora (gate ainda NÃO fechado)
App::init atravessa `0x407cf3` e morre logo depois, num lugar novo:
```
[fatal] SIGSEGV addr=g_mem+0x100000000
[fatal] guest eip=0x00410e4a ebp=0x00000001   (ebp destruído!)
```
`ebp=1` na entrada do bloco `0x410e39` (string ctor de "GSFileChangeMonitor",
depois `settings->vtbl[+0x50]` em `0x410e61`) = saved-ebp do frame de App::init
sobrescrito, mesma classe da rodada 2. `g_mem+0x100000000` = `(size_t)n*el` com
`n=0x80000000`: um tamanho-lixo veio de buffer não inicializado. Imediatamente
antes apareceram **`MSVCR90!isspace`**, **`MSVCR90!isalpha`** (0x78428e,
0x7843bd) e **`SHELL32!SHGetFolderPathW`** (0x8367fe, que retorna sem escrever
o buffer UTF-16 de saída) — todos agora alcançados porque 0x407cf3 executa
muito mais longe.

### Próximo (nesta ordem)
1. família ctype do MSVCR90 (`isspace/isalpha/isdigit/isalnum/tolower/toupper`,
   __cdecl → nargs 0): devolver 0 quebra parser sem avisar;
2. `SHGetFolderPathW`: escrever uma string wide **válida** (mesmo vazia) + S_OK;
3. achar quem sobrescreve o saved-ebp antes de `0x410e4a` (watchpoint em
   `cpu.ebp` via `bfh_cpu_ptr()`, como na rodada 2) — o suspeito está no fim de
   `0x407cf3`/`0x40715f`;
4. só então o loader `0x473343`/`0x864d32` fica alcançável.

### A/B da ordem do iterador (knob `BFH_ITER`)
`BFH_ITER=ptr` restaura a ordem antiga: o boot morre antes, dentro do próprio
consumidor (`eip=0x0068695f`), sem nunca chegar em `0x407cf3`.  Com a ordem nova
o `App::init` avança até `0x410e4a`.  Ou seja: a inversão é estritamente melhor
e a corrupção de ebp **não** vem dela.

### Diagnósticos permanentes novos
`GHOOK=1` (wrapper de função direta via objcopy; `/tmp/gt/build.sh`),
`GTRACE=<0xaddr,…>` (gtrace.c: entrada/saída + args renderizados como
`std::string`/C string, com `ret=`), `BFH_CMPDBG=<substr>`, `BFH_WSTRLOG=1`,
`BFH_READDBG=<substr>`, `BFH_REPORT=1` (`win32_unimpl_report()`: **toda** import
chamada que caiu no stub, com contagem — a lista onde um 0 silencioso se
esconde). `win32_report()` completo NÃO é seguro no caminho de saída (SIGSEGV);
usar o subset.

## Fase C (rodada 5) — o SIGSEGV 0x410e4a morreu: era o INTERPRETADOR restaurando só o `esp`

Evidência crua: `/tmp/C5_BASE.log` (antes), `/tmp/C12_GATE.log` (primeiro run sem o
crash), `/tmp/C13_GATE.log` (com o diagnóstico novo de C++), `/tmp/C7..C11.log` (as
medições de ebp). Binários: `/tmp/bfh-c5`…`/tmp/bfh-c13` (`OUT=... ./build_f3d.sh`).

### O muro que fechou: `ebp=1` em 0x410e4a
Cinco medições, nesta ordem, até a causa:

1. **`[gh]< 407cf3 -> 1 ebp=00000001`** — o `App::init` chama `0x407cf3` com
   `ebp=05feede4` e recebe `ebp=1` de volta. A corrupção está **dentro** de
   `0x407cf3`, não no chamador.
2. **`BFHEBP=1`** (novo: imprime o `ebp` a cada chamada feita de dentro da faixa
   `0x407cf3-0x408910`, uma linha por mudança) mostrou `ebp=05feecb4` até o call
   site `0x408891` e `ebp=05feeb10` já em `0x4088c8`.
3. `0x5feeb10 + 0x60 = 0x5feeb70` e `[0x5feeb70] = 1` — exatamente o `add ebp,0x60;
   leave` do epílogo dessa função (que é aberta por `__EH_prolog`, 0x8adf27: `mov
   [eax],ebp; mov ebp,eax`). Logo o epílogo leu um slot errado **porque o `ebp` do
   corpo já tinha sido trocado**.
4. **`BFHWP=<addr>`** (novo: watchpoint amostrado num dword guest, checado em toda
   import e toda chamada indireta) provou que o slot do `ebp` salvo (`05feed14`)
   **nunca** recebeu 1 — não é escrita em memória, é o registrador.
5. **GHOOK nos dois callees diretos do trecho** (`0x4711a4`, `0x4752ed`): o
   wrapper de `0x4711a4` foi **entrado já com `ebp=05feeb10`**, e com `esp=05feeb14`
   — ou seja, a pilha tinha descido 0x64 e o frame base tinha sido adotado por
   **alguém entre `0x408891` e `0x4088b6`**: exatamente o call site que passa por um
   slot de vtable **interior a uma função** (`0x4c6a03 = sub_004c69fe + 5`).

**Causa raiz:** `run_generated()` (genexec.c) — o interpretador usado quando a
chamada indireta não tem corpo liftado. Ele executava o prólogo
(`push ebp; mov ebp,esp`, ou o `__EH_prolog`) e, ao dar `bail` num opcode/leitura
desconhecida, restaurava **só o `esp`**, como manda o comentário antigo ("restores
esp"). O `ebp` (e `ebx/esi/edi`, e as flags) ficava apontando para o frame
abandonado. O `bail` significa "esta chamada não aconteceu" — o
`dispatch_indirect` engole a chamada e o chamador continua. Restaurar só o `esp`
deixava o frame do chamador destruído: `App::init` seguiu com `ebp=1`, montou um
`std::string` em `0x4d` e a `std::string` do serviço de settings tentou reservar
`0x80000000` elementos → `SIGSEGV addr = g_mem + 0x100000000`.

**Fix:** `run_generated` salva os 8 registradores + as 7 flags na entrada e
restaura **tudo** no `bail` (junto do `esp`). Medido: o `SIGSEGV` em `0x410e4a`
desapareceu e o boot normal atravessa o `App::init` inteiro.

### As outras três causas-raiz medidas nesta rodada
1. **Família ctype do MSVCR90 (`isspace`/`isalpha`/`isdigit`/`isalnum`/…) não
   existia** → `win32_call` devolvia 0 (o default) e **0 em `isspace` é "não é
   espaço"**: parser que faz `while (isspace(*p)) p++` nunca pula separador, e
   `isalpha` para no primeiro byte. Implementada com a semântica real do MSVC
   (máscara `_pctype`: `_ISALPHA` 0x100, `_ISSPACE` 8, …) e não com 0/1, porque
   existe `_isctype(c, mask)` comparando máscara. `iswXXX`, `_isXXX_l` e
   `isleadbyte` incluídos; todos `__cdecl` (nargs 0, nada a desempilhar).
2. **`SHGetFolderPathW` devolvia S_OK sem escrever o buffer.** O engine chama em
   `0x8367f8` com o buffer na própria frame e monta a partir dele
   `"<perfil>\Battlefield Heroes\General.con"`: com o buffer intocado o caminho
   saía do lixo da pilha. Agora escreve `C:\NFSU2` em UTF-16 + terminador.
   Efeito medido: o caminho virou `\\?\C:\NFSU2\Battlefield Heroes\General.con`.
3. **Prefixo `\\?\` no `rel_of()` (fileio.c).** O engine prefixa o caminho com
   `\\?\` e o `?` virava componente de diretório (`<root>/?/C:/NFSU2/...`), então
   o arquivo nunca podia existir. Agora o prefixo é removido antes de normalizar;
   medido: `\\?\C:\NFSU2\mods\b\mod.desc` → `<root>/mods/b/mod.desc`.

### Onde o boot normal está agora (gate ainda NÃO fechado)
```
timeout 150 /tmp/bfh-c13 /root/bfh-work/poc/game/bfheroes.exe
→ 0 SIGSEGV, 0 [fatal], 0 MessageBox; atravessa App::init, settings, idioma,
  arquivos (mods/…, Localization/strings.csv), e para em:
[cxx] exception ctor(void) this=0xa8fd7ec0 msg=0x00000000
[cxx] _CxxThrowException(obj=0x05fee51c info=0x00fb4e50) from 0x00418e80
[cxx]   obj->vtbl=0x00d2606c [1]=00000000 [2]=00000000 [3]=004b16c3 [4]=6e309530
→ trace: 0x418e80 → sub_004b1698+0x2b → 0xbc815a → 0xba3df6 → sub_004198b6
```
Imediatamente antes, o heap guest **estoura** com um pedido de **1.650.552.696
bytes** (`[heap] arena exhausted … returning NULL`) — o tamanho foi lido dos
**bytes de uma string** (`0x62616e75` = "unab"), isto é, mais um caso de
`_Mysize` lido no offset errado em `std::string` (ver
`bad string object 0x05fee498 (size=1650552437 …)`, com `dst=0x0040435c`, um
endereço de CÓDIGO: chamador passou lixo). O `operator new` devolve NULL → o CRT
lança `bad_alloc`/`exception` → não temos unwinder → o runtime antes **retornava
do stub** e o engine girava para sempre.

**Diagnóstico novo e permanente:** `_CxxThrowException` agora imprime o objeto
lançado (vtbl + 4 dwords), a mensagem quando existe, e a `guest_backtrace`, e
`??0exception@std@@QAE@…` imprime `this`/mensagem. `BFH_THROWSTOP=1` também
**para** ali (`exit 73`) — desligado por padrão, porque voltar do stub é o
comportamento que os gates anteriores mediram e o diagnóstico não pode mudar o
default (regra do projeto: instrumento não altera semântica).

Saída real do gate final (sem nenhuma flag `F2*`):
```
timeout 100 /tmp/bfh-c14 /root/bfh-work/poc/game/bfheroes.exe
→ exit 124 (timeout), 952 linhas, 0 SIGSEGV, 0 [fatal], 0 MessageBox
→ 4x  [cxx] _CxxThrowException(...) from 0x00418e80 / 0x00418ec0 / 0x00418f28 / 0x00418f73
→ para de produzir saída logo depois (o engine gira: o throw não é pego)
```
Ou seja: o `SIGSEGV guest eip=0x70072e88 · last COM=s14 m14` do card e o
`SIGSEGV eip=0x410e4a ebp=1` das rodadas 3-4 **não acontecem mais**; o que sobrou
é um **throw de C++ sem unwinder** (`_CxxThrowException` devolve e o engine
re-tenta), depois de um `std::bad_alloc` causado por um tamanho lido de dentro de
uma string.

### Próximo (nesta ordem, tudo nomeado)
1. **O nome do mod chega truncado**: o engine pede `mods\b\mod.desc` — o
   diretório é `bfheroes`, então o nome passou por uma conversão que parou no
   primeiro caractere (`"b"` é a assinatura clássica de `wchar_t*` consumido como
   `char*`). Achar quem monta esse nome (settings `GSModDirectory`, `.desc` do
   mod) e corrigir a conversão. Isso remove o caminho de erro que leva ao throw.
2. **`_Mysize` lido em offset errado** em `bad string object 0x05fee498`
   (`size = "unab"`): mapear o objeto real desse call site (0x470b59) — o layout
   adotado em `msvcp_str.c` é o de *debug iterator* (`_Myproxy` em +0, `_Bx` em
   +4, `_Mysize` em +0x14, `_Myres` em +0x18), medido no conversor do exe; aqui
   o chamador passou um ponteiro que **não é** `std::string`, então o suspeito é
   quem produz o ponteiro, não o layout.
3. Só então: unwinder (SEH/C++), se ainda for necessário depois de 1 e 2.

### Instrumentos permanentes desta rodada
- **`EBPGUARD=1`** (dispatch.c): no primeiro `ebp` fora da faixa de pilha em
  qualquer import/chamada indireta, imprime site/alvo/`ebp`/`esp` + backtrace.
  Cuidado: `ebp` também é usado como registrador de rascunho em funções /Oy, e
  `ebp=0` é normal no startup do CRT — o filtro exige "já vimos um `ebp` bom" e
  valor < 0x10000.
- **`BFHEBP=1`**: `ebp` a cada chamada feita de dentro de `0x407cf3-0x408910`
  (uma linha por mudança) — foi o que localizou a janela de 0x25 bytes.
- **`BFHWP=<addr hex>`**: watchpoint amostrado num dword guest, checado em toda
  import/chamada indireta (imprime a primeira escrita com backtrace).
- Regra que vale para o projeto: **um `bail`/stub que "não faz nada" tem de
  deixar o estado EXATAMENTE como entrou** — `esp` sozinho não basta. Mesma
  família do `?begin@` que gravava 12 bytes num objeto de 8.

## Fase C (rodada 6) — o nome do mod: `operator+(wstring, const wchar_t*)` usava `strlen`

Evidência crua: `/tmp/C15_BASE.log` (baseline), `/tmp/C16..C44_*.log` (as medições),
`/tmp/C45_GATE.log` e `/tmp/C46_FL.log` (gate final + file list). Binários
`/tmp/bfh-c15` … `/tmp/bfh-c45` (`OUT=... ./build_f3d.sh`), e `/tmp/bfh-d3d` é o
mesmo build com o nome canônico do card.

### O muro que fechou: `mods\b\mod.desc`
O boot morria na leitura do `mod.desc` do próprio mod (`CANNOT OPEN
"\\?\C:\NFSU2\mods\b\mod.desc"`, duas vezes), e **esse** era o caminho de erro que
produzia o `std::bad_alloc` (`size = 0x62616f78`, um pedaço de texto lido como
tamanho) e o `_CxxThrowException` sem unwinder. Nome do mod truncado para **um
caractere** — a assinatura clássica de `wchar_t*` consumido como `char*`.

**Causa raiz medida (não deduzida):** a montagem do nome é
`sub_008365ae` (a fábrica da entrada de mod, chamada pelo scanner de `mods/*.*` em
`sub_00838a9x`), que faz

```
0x836617:  wstring p = <dir do mod> + fd.cFileName      ; operator+(wstring, const wchar_t*)
0x83662c:  p += '/'                                     ; 0x8596f7
0x83663a:  narrow(p)                                    ; 0x859b0a (conversor do exe)
0x836646:  entry->name = <narrow>                       ; ??4?$basic_string@DU
```

e o `operator+` do HLE (`msvcp_str.c`, tratador `??$?H`) calculava o comprimento do
segundo argumento com **`strlen()` mesmo quando `el == 2`**. Em `L"bfheroes"`
`strlen` para no primeiro byte do segundo `wchar_t` (0x00), então o concat
acrescentava **um** caractere: `…/mods/b`. Daí `mods\b\mod.desc`.

**Fix:** comprimento por elemento (`wcslen`-equivalente quando `el == 2`) nos dois
braços `const _Elem *` do `??$?H`. Medido: `[file] CreateFileW("\?\C:\NFSU2\mods\
bfheroes\mod.desc") -> "/root/bfh-work/poc/game/mods/bfheroes/Mod.desc" OPEN`
(`/tmp/C46_FL.log:863`) — o jogo passou a abrir o **próprio** `mod.desc`, e o
`bad_alloc` daquele caminho de erro não acontece mais a partir do mod.

### Como o muro foi localizado (instrumentos novos, todos off por padrão)
- **`BFH_FILETRACE=<substr>`** (`fileio.c`): para todo `CreateFileW` cujo caminho
  contenha o texto, imprime a **cadeia de EBP exata** (`[ebp]=saved ebp`,
  `[ebp+4]=ret`) — foi o que deu o funil real: `sub_008370b4` (open) ←
  `sub_008375cf` ← `sub_00804abf` (loader de mod) ← `sub_006677bd` ←
  `sub_004ae8fd` (normalizador de path).
- **`BFH_FINDTRACE=<substr>`**: idem para `FindFirstFileW` + nome devolvido, que
  provou `mods\*.* → "bfheroes"` (o diretório **é** lido certo; o defeito era depois).
- **`STRAUDIT` / `STRAUDIT2`** (`msvcp_str.c`): toda string (narrow e **wide**)
  gravada pelo HLE, com nome da chamada, objeto, tamanho e **call site**.
  `STRAUDIT2` inclui strings de 1 caractere — foi assim que `mods/b` apareceu como
  `??Y … sz=6 from 0x004af652`.
- **`BFH_CONVDBG=1`**: texto de entrada/saída do conversor `wstring→string` do
  próprio exe (`0x686942` → `begin/end` em `0x686959/0x686967`).
- **`MSVCPGAP=1`** (`win32.c`): lista as chamadas MSVCP90 que o HLE **não** trata.
  Medido: só 5 no boot inteiro (`bf_malloc`, `bf_free`,
  `register_err_callback`, `??0exception@XZ`, `??0exception@ABQBD@Z`) — nenhuma
  delas é de string, o que descartou "método de string engolido".
- **`BFH_SRCHEX=1`**: hex do objeto de origem num `operator+=`.
- Auditoria de string agora cobre **todos** os braços (`str_assign` keep-block,
  `str_append` inline e grow) — antes três deles não chamavam `str_audit`, e era
  por isso que uma string de 1 caractere era invisível.

### Bug de semântica fechado de passagem
`??0…QAE@ABV01@II@Z` (ctor `string(str,pos,len)`) e `?assign@…ABV12@II@Z` estavam
capturados pelo teste **genérico** `has(n,"QAE@ABV01@")` / `has(n,"ABV12")`, que
roda antes — ou seja, toda construção por substring virava **cópia inteira**
(string errada, não vazia, logo silenciosa). Corrigido invertendo a ordem dos testes
(específico antes do genérico). Nada no boot atual depende disso, mas era um erro
real e do mesmo tipo do que causou o `b`.

### Onde o boot está agora
```
timeout 100 /tmp/bfh-d3d /root/bfh-work/poc/game/bfheroes.exe
→ 979 linhas · 0 SIGSEGV · 0 [fatal] · 0 MessageBox · 0 UNIMPLEMENTED novo
  (/tmp/C52_FINAL.log — build final com todos os diagnósticos desta rodada)
→ abre mods/bfheroes/Mod.desc (o PRÓPRIO mod desc)
→ para em std::bad_alloc: [heap] BIG alloc 1650552696 (0x62616f78)
  com a cadeia 0x4afcf6 (vector<0x138>::_Buy) ← 0x4b2455 ← 0x50b736
  ← 0x686942 (conversor wstring→string) ← 0x81d648 (+0x1c3)
```
O `0x62616f78` ("xoab") é de novo um **comprimento lido de dentro de texto**, e a
pilha passa pelo conversor `0x686942`. Suspeito nomeado para a próxima rodada: em
`sub_0081d648` (fábrica `new(0x3c)` + `0x84093d` + virtual `[+0xc]`) o
`std::string`/`std::wstring` que alimenta o `reserve` do vetor. A família a
procurar é a mesma desta rodada: **comprimento calculado com a largura de
elemento errada** — agora com o `?substr@`, o `?find@` com `PBD/PBG` explícito e o
`??$?H` já corretos, sobram os caminhos que chamam o conversor do exe
(`0x686942`/`0x686915`) com um objeto que não é `std::wstring`.

### Gate do card: NÃO fechado
Sem `CreateDevice`/`Present`. O que existe agora é o fluxo do jogo indo **mais
longe** que em todas as rodadas anteriores (settings, idioma, `.con`, mapas,
missões, ranks, e a leitura do mod desc do próprio mod), sem SIGSEGV e sem o
`bad string object` do caminho do mod.

### Pista dura para a próxima rodada (medida, não deduzida)
O tamanho pedido no `bad_alloc` é **literalmente texto do próprio exe**:

- `1650552437 = 0x62616e75` = bytes `75 6e 61 62` = **"unab"** — os 4 primeiros
  caracteres do literal `"unable to parse xml: "` que está em `0xd52dd0`, ao lado
  de `"mod.desc"` (`0xd52dc4`) e `"mods/"` (`0xd52d20`).
- `1650552696 = 0x62616f78` = `78 6f 61 62` = "xoab" — mesma região de `.rdata`.

Ou seja: o `mod.desc` agora **abre**, o parse do XML **falha**, e o caminho de erro
constrói uma `std::string` com essa mensagem e em seguida alguém lê os **dados**
dela como se fossem o **tamanho** (`reserve`/`_Buy` de 1,65 GB). É confusão
ponteiro↔tamanho na mesma família desta rodada (largura/offset de `std::string`),
agora no caminho de erro do `ModInfo`, e não mais na montagem do nome.

Ordem sugerida: (1) `0x81d648`/`0x81d7c9` (fábrica `new(0x3c)` + `0x84093d` +
virtual `[+0xc]`) — quem chama e com que argumento; (2) o porquê de o parse do
`Mod.desc` falhar (235 bytes de XML trivial) — provavelmente o mesmo tipo de
leitura de elemento errado; (3) só então o unwinder, se ainda aparecer.

## Fase C (rodada 7) — o muro do `bad_alloc` era `nargs=0` em `operator+=(const char*)`

Evidência crua: `/tmp/CPHASE7_EVIDENCE.txt`, gates `/tmp/C77.log` (build final) e
`/tmp/C76.log`, medições `/tmp/C53..C78.log`. Binários `/tmp/bfh-c53` … `/tmp/bfh-c75`
(`OUT=... ./build_f3d.sh`); `/tmp/bfh-c7xi` são as variantes com shards instrumentados.

### O que o card pedia já estava de pé, e o crash do card não existe mais
`[module] renddx9.dll preloaded at 0x70000000` aparece no boot desde a F3e
(`LoadLibraryA` servido do registry). O `last COM=s14 m14` morreu na rodada 5.
O que faltava era o boot **atravessar** o `App::init` para chegar no `DllLoad::load`
do exe — e é exatamente ali que esta rodada avançou.

### Causa raiz medida (a mesma família que já custou 4 rodadas, agora num import)
`sub_004ae8fd` monta o caminho do mod (`0x4ae976 PUSH32(0xd52dc0) "/"` →
`call [0x12b95b0]` = `basic_string<char>::operator+=(const char*)`) e **cada uma
dessas chamadas deixava 4 bytes na pilha do guest**: a tabela de imports
(`impargs.c`) traz `nargs=0` para `??Y?$basic_string@…QAEAAV01@PBD@Z`,
`msvcp_args.h` não tem esses três símbolos (o `gen_import_args.py` os marca
"ambiguous") e nada mais os corrigia. O epílogo real no `msvcp90.dll` é `ret 4`
(medido por RVA: `0x9189` char, `0x17fbf` wchar_t, cópia `ret 4` três vezes).

Com duas chamadas = 8 bytes de deriva, o epílogo de `sub_004ae8fd`
(`POP ecx; POP edi; POP esi; POP ebx`) restaurou de slots deslocados:
**edi := 0x00d52dc0**, o literal `"/"` de `.rdata`. Dez instruções depois,
`sub_004af573` (varredura de mods) faz `ecx = edi+8` para o `push_back`, e o
"vetor" de `ModEntry` (elemento de `0x138`) passa a ser **`0x00d52dc8`**, dentro
do cluster de strings do `ModInfo.cpp`:

```
0xd52db8 "@ROOT@/"   0xd52dc0 "/"   0xd52dc4 "mod.desc"   0xd52dd0 "unable to parse xml: "
[this+8] = 0x62616e75 ("unab")  ->  n = /0x138  -> newcap 5.290.233
-> _Buy(1.650.552.696 = 1,65 GB) -> arena NULL -> std::bad_alloc -> _CxxThrowException
```

### Como foi localizado (instrumento que faltava)
O "ebp chain" do `gheap_alloc` vinha mentindo (frames de security-cookie e de
funções já retornadas). Agora `gheap_alloc` imprime **`backtrace_symbols_fd`** — a
cadeia C real — e `nm -n` resolve os offsets:

```
main -> sub_008ae4ff -> 0x4010a5 -> 0x401041 -> 0x401091 -> 0x4010b9
     -> sub_00410ad7 (App::init) -> sub_00407cf3
     -> sub_004af573 -> sub_004b281b -> sub_004b27af -> sub_004b2455
     -> sub_004afcf6 -> operator new -> gheap_alloc
```

O `this` do vetor foi provado com o shard recompilado à parte (`/tmp/obj19`,
`/tmp/obj40`) chamando `bfh_dbg_tag`/`bfh_dbg_pb`:
`after-ae3b6 edi=1004b510` → `after-ae8fd edi=00d52dc0` → `push_back ecx=00d52dc8`.

### Correção
`win32.c`, junto das outras correções de `nargs` (aplicada depois do
`msvcp_args.h`, que não cobre esses nomes):

```c
else if (nm && strstr(nm,"??Y?$basic_string@")
         && (strstr(nm,"@QAEAAV01@PBD@Z") || strstr(nm,"@QAEAAV01@PBG@Z")
             || strstr(nm,"@QAEAAV01@ABV01@@Z")))
    g_imps[i].nargs = 1;
```

Prova: `[pb] #1 edi=1004b510 ecx=1004b518 …` — vetor correto e vazio; **zero**
`bad_alloc`, **zero** `_CxxThrowException`, e o boot passa de ~1000 para **2489
linhas** atravessando a varredura de mods, o `Mod.desc`, os `.con` de `Menu` e
`Objects/Items/Weapons`.

Bônus da mesma rodada (`fileio.c`): `_getcwd`/`_wgetcwd` escrevem `C:\NFSU2` e
devolvem o buffer; `_mkdir` devolve `-1`/`EEXIST`. Eram stubs que devolviam 0
**sem escrever o buffer**, e o caminho de erro do "cannot open" formatava a partir
de um ponteiro não inicializado.

### Onde o boot está agora (muro novo, com endereço)
`exit 139` em `eip=0x008a7a45` (`strncpy`), `esp=0xfffff808`, `ebp=0x00000028`,
depois de `[hle] UNIMPLEMENTED MSVCR90.dll!fopen (from 0x008a768c)`.
Medido com o instrumento novo `ESPRANGE=8a7300,8a7b00`: **todas** as chamadas
desse trecho já rodam com `esp≈0xfffff…`, ou seja o ponteiro de pilha **já estava
estourado antes de entrar** em `sub_008a7644` — a corrupção é rio acima, no
caminho de carga de `.con`/`Menu` (`0x74747 → 0x83240f → 0x48ccd9 → 0x4d3548`),
e é a **mesma assinatura** do item anterior (epílogo restaurando de slot errado,
agora com `esp` em vez de `edi`).

### Instrumentos novos (todos off por padrão)
- `gheap_alloc`: HOST backtrace real em qualquer pedido > 16 MB.
- `BFHSITE=<ret>`: `this`/vtbl/target/args de toda chamada indireta do call site.
- `BFHREG=<reg>,<lo>,<hi>`: mudança de registrador callee-saved por call site.
- `icall_note`: agora imprime `this`/vtbl (e o vetor em `this+8` para `0x4af573`).
- `VECDBG` + shards instrumentados (`/tmp/obj19`, `/tmp/obj40`): estado dentro de
  função dobrada, via `bfh_dbg_vec` / `bfh_dbg_pb` / `bfh_dbg_tag`.
- `CSTRDBG=1`: call site que devolve ponteiro para dentro da imagem em `?c_str@`.
- `HLEGUARD=1` + `msvcp_guarded()`: restaura ebx/esi/edi depois de **todo** import
  MSVCP e nomeia quem os mudou (medido: nenhum muda — a corrupção é de `nargs`).
- `ESPRANGE=<lo>,<hi>`: `esp` + nome do import em cada chamada feita do range.

### Próximo passo nomeado
1. Bissectar o rio acima com `ESPRANGE` no caminho `0x74747 → 0x83240f → 0x48ccd9 →
   0x4d3548`: achar o call site onde `esp` sai de `0x05fe….` para `0xffff….` e
   conferir o `nargs` do import chamado ali (`MSARGS=1` mostra as correções
   aplicadas; `gen_import_args.py --log` mostra os "ambiguous").
2. Só depois: `fopen`/`_sopen`/`_access`/`_stat` de verdade sobre a camada
   `fh_new/fh_get` de `fileio.c` — o jogo passa a depender deles adiante.
3. Card D (`t_f082059f`) continua em `todo`, não promover.

#### Anexo (mesma rodada): o primeiro `esp` estourado
`ESPWRAP=1` (instrumento novo, 6 linhas em `win32.c`) mostra a **primeira**
chamada de import feita com `esp` fora da janela da pilha do guest:

```
[espwrap] ?bf_malloc@memory@hfe@dice@@YAPAXIH@Z at site=004032ac esp=53706131 ebp=53706161
```

`0x53706131` é **texto** (`"Spa1"`), não um endereço de pilha: o `esp` foi
restaurado a partir de bytes de string — a mesma família (`epílogo lendo o slot
errado`), agora com o ponteiro de pilha em vez de `edi`. O call site 0x4032ac é o
`operator new` do exe, chamado de dentro do caminho de carga de `.con`/`Menu`
(`0x74747 → 0x83240f → 0x48ccd9 → 0x4d3548`). Bissectar com `ESPRANGE` nesse
trecho é o próximo passo concreto.

## CRT file layer (rodada 8) — `fopen` de verdade + a deriva de `esp` medida e nomeada

Gate: `timeout 120 /tmp/bfh-crt /root/bfh-work/poc/game/bfheroes.exe`
→ **exit 139, 2494 linhas**, 0 regressões, `fopen` deixa de ser UNIMPLEMENTED.
O caminho `.con`/Menu **não** fecha: a deriva de `esp` foi rastreada até a causa
raiz (objeto de settings NULL) e o muro seguinte é de **outro subsistema**
(VFS de arquivo: nenhum `.zip` é aberto no boot inteiro). Detalhe abaixo.

### 1. Camada de arquivo do MSVCR90 — IMPLEMENTADA (fileio.c)

Modelo escolhido (o segundo, como o card recomendava): `FILE*` = bloco MSVC9 de
0x20 bytes em arena privada (`CRT_FP_BASE 0x0F280000`, 64 slots, `_flag`/`_file`
preenchidos) e, **atrás dele, um `FILE*` host** aberto no caminho que este mesmo
`fileio.c` já resolve para `CreateFileA/W` (`resolve()`/`resolve_w()`: layout
`mods/`, componentes case-insensitive, overlay de escrita, packs de idioma). Não
há segundo buffering: o exe nunca dereferencia o bloco (todo entry point de
stdio é import que servimos).

Implementados: `fopen`, `_fsopen`, `_wfopen`, `fclose`, `fread`, `fwrite`,
`fgets`, `fputs`, `fseek`, `ftell`, `fflush`, `feof`, `ferror`, `_fileno`,
`_read`, `_write`, `remove`/`_unlink`, `rename`, `_chmod`, `_access`,
`_stat`/`_fstat`, `_get_osfhandle`/`_sopen`/`_open` (estes três não aparecem em
nenhum caminho do jogo — medido; devolvem INVALID).

**Prova de ponta a ponta** (`CRTSTEST=1`, arquivo que o jogo empacota, `/tmp/C91.log:9-13`):

```
[crt] selftest: fopen("mods/bfheroes/Init.con","rb") = 0f280040
[crt] selftest: fread(64,1) = 64  first=rem ** gameLogic has
[crt] selftest: ftell after read=64, size=1240
[crt] selftest: missing file -> 00000000 (NULL, correct)
[crt] selftest: PASS (0 failures)
```

No boot o jogo já passa por ela e a diferença é visível:
`[hle] UNIMPLEMENTED MSVCR90.dll!fopen` **desapareceu** e virou
`  [crt] fopen("C:\NFSU2\pb\pbsvnew.dll", "rb") -> NULL` (arquivo não existe).
UNIMPLEMENTED caiu de 5 para 4 (`_onexit`, `__getmainargs`,
`register_err_callback`, `uncaught_exception` — todos fora deste card).

Nota: `fopen`/`_fsopen`/`_wfopen` são **__cdecl** e o call site liftado já
empilha os argumentos: `nargs=0` está CERTO (`fopen` real: `8bff 55 8bec 6a40 … 83c40c 5d c3`
= `ret` puro).

### 2. Deriva de `esp` — causa raiz MEDIDA (não era `nargs` de MSVCR90)

Instrumentos: `ESPWRAP` agora imprime **backtrace HOST** (cadeia C real, cada
frame é um `sub_XXXXXXXX`) e `EBPTRACE=<lo>,<hi>` (novo: `ebp` em toda chamada
feita de dentro de um range). `DSEH=1` já existia e mostra cada epílogo SEH.

Cadeia, medida em `/tmp/C84_pro.log` e `/tmp/C85_ebpt.log`:

1. `[ebpt] eip=004d357a esp=05feeaf0 ebp=05feeb1c` — `sub_004d3548` (o push de
   settings chamado de dentro de `App::init`) chama `sub_0098e262`.
2. `[ebpt] eip=004d358f esp=05feeae0 ebp=5370614d` — **`ebp` já é texto** ao
   voltar. `0x5370614d` = `"MapS"` (bytes de `"MapSettings"`, o `std::string`
   passado por valor).
3. O que houve dentro de `sub_0098e262`:
   `0x98e27e mov (%esi),%eax` com **`esi = this = 0`** → `0x98e282 call *0xc(%eax)`
   = `call [0xc]` = **target 0x00000000** → `dispatch_indirect` engole a chamada.
4. `dispatch_indirect` popa o endereço de retorno (call/ret fica balanceado) mas
   **não pode** popar o bloco de argumentos do callee: aqui é um `std::string`
   de 0x1c bytes + o slot empilhado = **`ret 0x20`**. Ficam 0x14..0x20 bytes na
   pilha, e o epílogo de `sub_0098e262` (`pop esi; pop ebp; ret 4`) restaura
   `ebp` de um slot deslocado → `ebp = "MapS"`.
5. Dali em diante o frame morre: `__SEH_epilog4` faz `mov esp,ebp` → `esp` vira
   `0x5370…` (texto) → a próxima função grande (`sub_008a79c4`, o montador de
   "cannot open <path>") faz `sub esp,0x808` a partir de `esp ≈ 0` →
   `0xfffff808` → `rep movs` escreve em `g_mem+0x100000000` → SIGSEGV.

O `this = NULL` vem de `[0x12a1d68]` (objeto real, `vtbl=0xeaa28c`) →
`vtbl[0x300] = sub_00949cab` = `return this->[0xc4]` → **`+0xc4 == 0`**.
Quem cria `+0xc4` é um `operator new(0x14)` + ctor dentro da init em
`0x4b4c03..`: medido com probe no ctor (`DSET=1` em `/tmp/C87_set.log`) — **o
ctor nunca roda** (nenhuma chamada). Ou seja: o engine chega no push de settings
sem o subsistema de settings ter sido construído.

### 3. Por que isso é outro subsistema (nomeado, não invadido)

O `.con` que falta (`mods\bfheroes\Menu\MenuSounds.con`) **existe dentro de um
pack**: `unzip -l mods/bfheroes/Menu_server.zip | grep -i menusounds` → 1 hit;
`Menu_client.zip` também é um pack. E o boot inteiro **não abre um único `.zip`**
(`grep -c "\.zip" /tmp/C92_GATE.log` = 0). O VFS de arquivos do BF2 (lista de
archives vinda de `mods/bfheroes/ClientArchives.con`, leitura por dentro do pack)
nunca sobe, então `App::init` segue com os `.con` "não encontrados", nada é
registrado e o objeto de settings fica NULL.

→ Próximo card: **VFS de packs (zip) / `ClientArchives.con`**. Não é CRT nem
pilha, e é lá que o `+0xc4` nasce.

### 4. O que É deste card e ficou fechado

- `nargs` da MSVCR90 auditado **pela epílogo real**, não por suposição. O
  gerador `tools/gen_import_args.py` foi estendido: nome C sem mangling não é
  mais "assume __cdecl", é **medido** (`plain_c_epilogue`: `ret N` do corpo,
  só em export de `.text`, com guarda de ambiguidade e de "slot > 20 = tabela").
  `--audit-c` é o relatório. Resultado aplicado: 3863 entradas, **14 mudanças**,
  e a única que o exe importa é `_CxxThrowException` **0 → 2** (o corpo real
  termina em `leave; ret 8` — `__stdcall`; confirmei no byte a byte:
  `7857dbb1: mov edi,edi / push ebp / … / 7857dbfa: ret $0x8`). Com `nargs=0`
  cada throw deixava 8 bytes na pilha do guest. `win32.c` passou a aplicar
  `msvcp_args.h` também para MSVCR90, **só para nomes sem `?`** (os mangled
  mantêm a regra histórica, que este boot exercita).
  Honestidade: `_CxxThrowException` não é chamado neste boot (0 ocorrências) —
  o fix é da classe, não do gate de hoje.
- `[nullobj]` no relatório de chamada indireta não resolvida: agora a parede
  sai nomeada (`this=0`, vtable lida do endereço 0, "CANNOT be balanced") em vez
  de virar SIGSEGV com pilha de texto três funções depois.

### 5. Instrumentos novos/estendidos (todos off por padrão)

- `ESPWRAP=1`: backtrace **HOST** da primeira chamada de import com `esp`
  fora da janela (é o que matou o "ebp chain" que mentia).
- `EBPTRACE=<lo>,<hi>`: `ebp` a cada chamada de dentro do range — nomeia o
  callee que não preservou `ebp`.
- `CRTSTEST=1`: selftest da camada de stdio (abre `mods/bfheroes/Init.con`).
- `DSEH=1` (já existia): agora imprime `ebp` em cada epílogo SEH.
- probes `DPRO`/`DSET` em shard_0057/shard_0004 (recompiláveis, 30 s cada).

### 6. Binários

`/tmp/bfh-crt` (**atual**, gate), `/tmp/bfh-c91` (idem + selftest),
`/tmp/bfh-c85` (EBPTRACE), `/tmp/bfh-c84` (DPRO/DSEH).
Shards recompilados com probe: `shard_0004.o`, `shard_0057.o`, `shard_0061.o`
(backups em `/tmp/bak_00*.o`).

## VFS de packs (rodada 9) — `.zip` do mod sobe; o muro agora é registro de classe, não arquivo

Gate: `timeout 120 /tmp/bfh-crt /root/bfh-work/poc/game/bfheroes.exe`
→ **exit 139, ~990 linhas**, `0 CANNOT OPEN`, 4 archives abertos, `[setctor]` ausente.
A camada de arquivo agora entrega TODO arquivo que o engine pede (inclusive os que
só existem dentro de `mods/bfheroes/*.zip`); o que falta é outro subsistema.

### 1. Medição que reorientou o card (o `.con` já era lido)

`BFH_READDBG=ClientArchives.con` mostra o arquivo **inteiro** chegando ao guest:

```
[read] .../mods/bfheroes/ClientArchives.con want=1014 got=1014 at=-1014 first=66 69 6c 65 4d 61 6e 61
```

e `GTRACE=0x80c2c1` (`BF2\IO\Console\Console.cpp`, `Console::execFile`) mostra o
interpretador **rodando 1524 scripts** no boot, inclusive:

```
[gt]> 0080c2c1 ... a1=...("ClientArchives.con")    [gt]< 0080c2c1 eax=00000001
```

Ou seja: o `.con` é lido e executado com sucesso (`eax=1`). O que não acontece é o
efeito dos comandos: com uma linha **injetada** no topo
(`fileManager.mountArchive ZZPROBE_client.zip ZZProbe`), o boot continua **sem abrir
nenhum `.zip`** — `mountArchive` não produz efeito (o lookup
`objeto.método` do console não chega a chamar `sub_00863cc4`, o resolvedor de
comando; probe `DCON=1` nele nunca dispara). Isso é do subsistema de comandos do
console (`Console.cpp`), não do VFS de arquivo.

### 2. O que foi implementado (fileio.c) — camada de archives do mod

`pack_load()` lê `mods/<mod>/ClientArchives.con` e `ServerArchives.con`
(`fileManager.mountArchive <archive> <mountpoint>`) e monta a tabela
`<zip> -> prefixo de guest path` (`Menu_server.zip Menu` → `mods/bfheroes/Menu`).
Em `resolve()`, um nome que o disco não tem é procurado na central directory do
zip do mount correspondente (`zip_find`/`zip_extract`, stored e deflate via
`-lz`), extraído para o caminho que o engine pediu e devolvido como caminho host
normal — então `FindFirstFile` posterior lista o arquivo como se fosse solto.
`FindFirstFile` de uma pasta que só existe no pack chama `pack_materialize()`, que
extrai a subárvore correspondente antes do `opendir`.

Log (env-gated: `PACKLOG=1` loga todas as extrações; `PACKDBG=1` dumpa os mounts):

```
[pack] 30 archive mount(s) from ClientArchives.con/ServerArchives.con
[pack] open mods/bfheroes/Objects/Items_client.zip  (mount mods/bfheroes/Objects/Items)
[pack] open mods/bfheroes/Objects/Items_server.zip  (mount mods/bfheroes/Objects/Items)
[pack] open mods/bfheroes/Menu_client.zip  (mount mods/bfheroes/Menu)
[pack] open mods/bfheroes/Menu_server.zip  (mount mods/bfheroes/Menu)
```

Prova do efeito no caminho que antes morria: `mods\bfheroes\Menu\MenuSounds.con`
(que existe **só** dentro de `Menu_server.zip`) deixa de dar `CANNOT OPEN` e é
extraído do pack. Estado limpo (nenhum arquivo de pack no disco) →
`grep -c "CANNOT OPEN" = 0` (era ~200), e o boot é idêntico ao de uma árvore em que
todas as 3056 entradas dos 30 mounts já foram extraídas: **o conteúdo de arquivo
deixou de ser o muro**.

Nota de higiene: a extração é sob demanda e escreve no próprio game folder
(~560 MB na primeira passada). Para um card futuro: mover para um cache root
(`fileio_set_write_root` + resolução no scan) e limpar a árvore.

### 3. Muro seguinte (medido, não invadido)

Com 0 `CANNOT OPEN`, o boot morre no mesmo `eip=0x8a7a45 esp=0xfffff808` e o que
sobra são **5 `[nullobj]`** — objetos de engine que a *factory de interfaces*
(`[0x11df160]` slot `+0x48` = `createByName`) devolve NULL:

```
[gt] 0x477564  ecx=MR32(0x1175464)=0 → GeometryTemplateManager não criado
      (stack: sub_0047752a ← sub_0047d0e5 ← sub_0047bbfa23 ← sub_00477648 ← sub_0040826c)
[fatal] sub_0098e262 com this=0 → [0x12a1d68]+0xc4 == 0 (settings nunca construído)
        stack: sub_0040826c+0x644 → sub_004c6101 → sub_00bcd5c1 → sub_004cf15b → sub_004d3548
```

Quem cria `+0xc4` é `sub_004b4c03` (ctor, chamado só por `sub_004b7be1`), e **nem
`sub_004b7be1` nem `sub_004b4c03` aparecem como referência de dados** no exe
(nenhum ponteiro para eles em `.rdata`/`.data`): a criação vem por chamada
calculada/factory. O próximo card é esse: **registro de classe / factory**
(`IBase`, `dice::ref2`), não arquivo.

### 4. Instrumentos novos desta rodada (todos off por padrão)

- `PACKLOG=1`: toda entrada extraída de um archive (sem ele, só as 12 primeiras).
- `PACKDBG=1`: tabela de mounts (`prefixo <- zip`) e cada `resolve()` que chega na camada.
- `DINIT=1` (win32_ext.c): conta quantos inicializadores estáticos a tabela tem
  (`_initterm_e` 3, `_initterm` 4485 — os ctors **rodam**: a tabela de C++ está em
  `0xd206a0..0xd23818`, dentro do range `0xd1f000..0xd2471c` que o CRT passa).
- `DCON=1` (shard_0015, `sub_00863cc4`): nome de objeto/método em cada lookup do console.
- `FILELIST=1` agora imprime `from=0x…` (c->eip) em cada `CreateFile` — foi o que
  localizou o loader de `.con` (`sub_008370b4`).

### 5. Binários

`/tmp/bfh-crt` (**atual**, gate, = build com a camada de packs), `/tmp/bfh-x` (idem).
Build: `OUT=/tmp/bfh-x ./build_f3d.sh` (agora linka `-lz`).
Evidência: `/tmp/C106_GATE_clean.log` (estado limpo), `/tmp/C103_GATE.log` (árvore
quente), `/tmp/C100_pack.log`, `/tmp/C101_con.log` (GTRACE do console),
`/tmp/C102_con.log` (DCON), `/tmp/C94_dinit.log` (tabelas de init).

## Registro de classe / factory (rodada 10) — o ClassManager estava certo; dois bugs de ABI o escondiam

Gate: `timeout 120 /tmp/bfh-crt <game>/bfheroes.exe`
→ **exit 139**, 988 linhas, **0 `CANNOT OPEN`**, `[setctor]` ainda ausente, mas
`CreateDevice` **executa** e as 5 `[nullobj]` agora são consequência de um HLE que falta
(`D3DXCreateEffect`), não do registro de classes.

### 1. O que a medição derrubou

`[0x11df160]` é **`dice::hfe::ClassManager`** (RTTI: `.?AVClassManager@hfe@dice@@`,
vtable `0xe78eb4`, criado em `BF2Engine::BF2Engine` `0x40ad60` → `new(0x4c)` + ctor
`0x8608e0`). Slot `+0x48` = `getSingleton(name)`: procura no mapa de `this+0x30`
(`find` = `0x86204e`) e devolve `**[node+0x28]` (o slot registrado), `0` quando o nome
não existe. Slot `+0x40` = `register(name, ClassInfo)`; `+0x14` =
`ClassManager::addModule(IModule*)`, que varre a lista de classes do módulo
(`modulo->[+0x10](vec)` e `[+0x14](vec)`).

`GTRACE=0x8606df,0x8604bd` no boot real: **60 registros** feitos (SettingsRepostitory,
MainConsole, ObjectTemplateManager, …) e **309 de 310 lookups com eax != 0**. O
ClassManager **não estava vazio**. O que faltava eram as classes do **RendDX9.dll**.

`initDll` (`0x1020b3e7`) faz duas coisas: (a) `locator->[+0x48](nome)` para 18
singletons; (b) **0x1020b7ab** `mov eax,[0x10440538]` → para cada ponteiro chama
`ClassManager->[+0x14](modulo)`. `[0x10440538]` é o vetor de descritores de módulo em
`.data` do DLL e está **zerado na imagem**: quem o preenche é o **ctor estático
0x102b8492** (`new(8); [eax]=0x102f4484; [eax+4]=1; mov [0x10440538],eax` …), que está
na tabela `__xc` em `.rdata` `0x102c81e4` e só roda no `_initterm` do
`_DllMainCRTStartup` (entry `0x102169dc`) — **que o `module_preload()` não rodava**
(refs=0, sem DllMain, por decisão do card F3e). Resultado: `cmp eax,ebx / je` pulava o
loop inteiro → **0 classes do renderer registradas** → `GeometryTemplateManager` NULL.

### 2. Bug A — `module_preload` matava o CRT init do módulo (corrigido)

`module.c`: novo `module_attach()` roda `DllMain(DLL_PROCESS_ATTACH)` na **primeira**
vez que o jogo faz `LoadLibraryA` de um módulo já mapeado (`m->inited`), que é onde o
Windows roda. `module_free` só manda `DETACH` se `inited`. Efeito medido:
`[module] renddx9.dll: DllMain(PROCESS_ATTACH) -> 1 (load 1)` seguido de
`[dll] GetProcAddress(...,"initDll") -> 0x7020b3e7`.

### 3. Bug B — a classe GDI+ estava com `nargs=0` (corrigido)

`gen/all2/impargs.c` (gerado por `tools/argcount.py`) tinha **nargs=0** para as 13
imports `gdiplus.dll` (a inferência de push não vê os thunks `jmp [iat]`). São
`__stdcall`: o callee não limpava os argumentos e o **ESP do chamador ficava curto**.

Cadeia medida: `Win32Window::Win32Window` (`0x661e93`) chama `GdiplusStartup` com 3
args; com nargs=0 o epílogo dela restaurava **ESI de um argumento vazado**

`esi+0x10` → `BF2Window::BF2Window` (`0x49724f`) devolvia `eax = this+0x70` em vez de
`this` → `BF2Engine+0x10` (o "window", `App::init` `0x410d8c`) guardava um objeto cujo
`[0]` era a **vtable de stub COM** `0x30000000` → `BF2Render::init` (`0x473343`)
chamava `[win_vt+4]`/`[win_vt+0x44]` (slot de `BF2Window` = `0x661352`/`0x497298`) em
cima do stub → devolvia 0 → **o renderer nunca era carregado** → `GeometryTemplateManager`
NULL → `sub_0047752a+0xd3` (`call [*DAT_01175464+0x64]`) → os 5 `[nullobj]` e o SIGSEGV
em `0x8a7a45`.

Correção: os 13 counts certos (`GdiplusStartup` 3, `GdiplusShutdown` 1,
`GdipDrawImageRectI` 6, o resto 1/2) no `.c` **e** na tabela `KNOWN` do `argcount.py`
(com o porquê), para não voltar num regen. Medido no gdb: o ctor passou a devolver
`this` (`0x100e5c00`, `[this]=0xd4e63c` = `BF2Window::vftable`).

### 4. Bug C — `bfh_metal_stubs.c` nunca foi linkado (corrigido)

`build_f3d.sh` não tinha `bfh_metal_stubs` na lista `SRCS`. Com
`--unresolved-symbols=ignore-all` toda chamada `metal_*`/`ws_*` virava **salto para 0**
(é a classe já documentada na §"Armadilhas" #19). A primeira que aparece no caminho do
renderer é `modes_refresh()` (`com.c:464`) → `metal_view_size` NULL → SIGSEGV
`addr=nil` em `GetAdapterDisplayMode`. Agora `nm /tmp/bfh-crt | grep -c " T metal_"` = 76.

### 5. Estado do boot depois das três correções

```
[module] renddx9.dll: DllMain(PROCESS_ATTACH) -> 1
[dll] LoadLibraryA(".\RendDX9.dll") -> 0x70000000        [ret=0x00864dce]
[dll] GetProcAddress(0x70000000,"initDll") -> 0x7020b3e7  [ret=0x00864e12]
com: IDirect3D9 object 0x30000460
com: CreateDevice request 0x0 (windowed)
com: IDirect3DDevice9 created 0x30000840 (1280x720)
  [pack] open mods/bfheroes/Shaders_client.zip            <- o renderer lê shaders do pack
[hle] UNIMPLEMENTED d3dx9_29.dll!D3DXCreateEffect  <- MURO NOVO, nomeado
[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x7005ba17  (5x)
```

O renderer **roda de verdade**: CRT init do DLL, `initDll`, 18 singletons resolvidos no
ClassManager do exe, `IDirect3D9`, `IDirect3DDevice9`, shaders do `Shaders_client.zip`.
O muro seguinte não é registro: é **`D3DXCreateEffect`/`D3DXCreateEffectCompiler`**
(compilador de effect HLSL) ausente do HLE de d3dx9 — `d3dx_hle.c` implementa
`D3DXCreateBuffer` mas nenhum objeto Effect.

### 6. Console: `fileManager.mountArchive` é caminho MORTO neste EXE (medido)

- `sub_00863cc4` (resolvedor `objeto.método` do console) **nunca é chamado** no boot
  (`GTRACE=0x863cc4` → 0 entradas).
- A classe de comando `mountArchive` é `ConsoleClass574` (`0x8031a2`,
  `param_1[3]="mountArchive"`, `[0x14]/[0x15]="std::string"` = assinatura do comando).
  Ela só é construída pelo inicializador estático `0xcf6602`
  (`FUN_008031a2(); _atexit(LAB_00d17fbb)`), e **não existe nenhum ponteiro para
  0xcf6602 em nenhuma seção** do exe (nem na tabela `_initterm` 0xd206a0..0xd23818,
  que tem 3166 entradas, nem como dado, nem RVA-encoded). Ou seja: o comando é código
  morto neste binário e `fileManager.mountArchive` num `.con` não tem como ser
  despachado. O mount nativo dos `.zip` **não é** o caminho; a camada de packs de
  `fileio.c` (card t_5be8e193) é a rota correta e continua sendo a que serve os packs.

### 7. Binários e evidência

`/tmp/bfh-crt` = build com as 3 correções (é o gate agora). `/tmp/bfh-crt-r9` = build
anterior (rodada 9), preservado para comparação. `/tmp/bfh-x1` = idem ao gate.
Logs: `/tmp/R1_base.log` (baseline rodada 9: 5 nullobj, eip 0x8a7a45),
`/tmp/R2_reg.log` (GTRACE do ClassManager: 60 registros), `/tmp/R11_metal.log`
(renderer + CreateDevice), `/tmp/R15_gate.log` (gate atual), `/tmp/R12_con.log`
(resolvedor do console: 0 chamadas), `/tmp/R14_1.log` (repetição determinística).
Regressões: `CRTSTEST=1` PASS (0 failures), `FILETEST=1` OK.

## D3DX effect (rodada 11) — `D3DXCreateEffect`/`D3DXCreateEffectCompiler` implementados

O muro da rodada 10 (`d3dx9_29.dll!D3DXCreateEffect` UNIMPLEMENTED) caiu. O renderer
agora **compila os `.fx` do pack de verdade** e usa o objeto devolvido pelo ciclo
inteiro (`SetTechnique`, `GetPass`, `Begin`, `BeginPass`, `EndPass`, `End`,
`GetParameterByName`/`GetParameterDesc`, `OnLostDevice`/`OnResetDevice`,
`SetStateManager`). O gate continua **aberto**, mas o muro seguinte é outro subsistema.

### 1. A vtable do `ID3DXEffect` NÃO é adivinhação (medida no DLL real)

`d3dx9_29.dll` está no diretório do jogo. O construtor do effect (`0x4f9f73`) faz
`mov dword ptr [esi], 0x413eb0`, e essa tabela tem **exatamente 79 entradas**, todas
em `.text` (a 79ª já não é ponteiro):

    0..2    IUnknown (QueryInterface, AddRef, Release)
    3..56   ID3DXBaseEffect — 54 métodos (tem GetPixelShader/GetVertexShader,
            NÃO tem SetPixelShader/SetVertexShader)
    57..78  ID3DXEffect — 22 métodos

Prova independente do 54: `D3DXCreateEffectEx` (0x4e8fcd) chama
`CompileEffect(Flags, &ppEffect, &ppErrorMsgs)` como `call [ecx+0xec]` com 3
argumentos = slot 59 = 3+54+2 (SetLiteral 57, GetLiteral 58). O `ID3DXEffectCompiler`
tem 61 slots. Conferido por disassembly em `d3dx9_29.dll`:
slot 63=`Begin` (0x506cd3, usa `[ebp+0xc]` e `[ebp+0x10]`), 67=`End` (0x4fe3e1),
69=`OnLostDevice` (0x4fa9da), 61=`FindNextValidTechnique` (0x50a5f6, 2 args,
`D3DERR_INVALIDCALL` sem `pData`). Implementado em `d3d9_tables.h`
(`M_D3DXEFFECT`, `M_D3DXEFFCOMP`, `M_EFFPOOL`) e `com.c` (`fx_call`, `fx_new`).

### 2. O que o renderer exige do objeto (medido no lift, `sub_70059a7d`)

    D3DXCreateEffect(dev, src, len, NULL, NULL, flags, pool, &effect, &errors)  [9 args]
    effect->FindNextValidTechnique(NULL, &data)     slot 61 (0xf4), 0x7005bc9a
    effect->OnLostDevice()                          slot 69 (0x114), 0x7005bca6
    if (effect != 0 && data != 0)  <- SUCESSO       0x1005bd03 .. 0x1005bd14

O `data` é o teste que decide tudo: o D3DX real escreve `*pData = 0` + `S_FALSE`
quando não há técnica (0x50a6cb) e `*pData = ~ptr` + `S_OK` quando há (0x50a6fa).
O stub faz o mesmo (0xFFFFFFFF/S_OK na primeira, 0/S_FALSE depois). `Begin` escreve
`*pPasses = 1`; handles são **estáveis e não-NULL por nome** (um registro de 8 bytes
com o nome, então `GetParameterByName("WorldViewProj")` devolve o mesmo ponteiro
sempre). `GetParameter(parent, i)` devolve NULL para `i>0` — sem isso o renderer
**entra em loop infinito** enumerando parâmetros (medido: spin de 90 s dentro de
`fx_handle`).

Assinatura conferida no DLL real: `D3DXCreateEffect` faz `ret 0x24` (9 argumentos,
callee limpa) e chama `D3DXCreateEffectEx` com o `pSkipConstants=0` inserido. Os dois
entraram na tabela `fix[]` de `win32.c` (9/10/7/1), senão cada chamada vaza 36 bytes
de pilha do guest.

### 3. Dois bugs meus, achados por medição (não por leitura)

- **`CompileEffect` com os argumentos trocados**: eu escrevia o buffer em `a1`
  (que é `Flags`) e zerava `a2` (que é `&ppEffect`). O renderer via `ppEffect == 0`,
  abandonava a compilação e caía no caminho de erro ("Unknown ID 0"). Correto:
  `*A(c,2) = buffer`, `*A(c,3) = 0`.
- **`QueryInterface` recusando IID de verdade**: a primeira textura que o renderer
  cria (8x8, `IDirect3DDevice9::CreateTexture` em 0x700374b7) é imediatamente
  perguntada por `IID_IDirect3DBaseTexture9` (`580ca87e-1d3c-4d54-991d-b7d3e3c298ce`,
  o GUID em 0x102f83bc) e por `IID_IDirect3DTexture9`. `E_NOINTERFACE` deixava o
  out-pointer NULL → **5 `[nullobj]`** (0x700337d5, 0x70037581, 0x700375ac,
  0x700375b5, 0x700338bf). Agora o QI de qualquer objeto deste runtime devolve o
  próprio objeto (a vtable é superconjunto); só `riid` NULL/não mapeado dá
  `E_POINTER`. `COMQILOG=1` imprime os GUIDs pedidos.

### 4. O caminho de shader do renderer (o que ele realmente faz)

1. procura `mods/<mod>/cache/_<ver>/shaders/<nome>.fx.cfx` (cache). Se existe, lê e
   passa o blob para `D3DXCreateEffect` (o D3DX real reconhece o magic
   `0xfeff0901` em 0x4e8f84 — é o caminho "efeito já compilado").
2. sem cache: `FindFirstFileW` acha `mods/bfheroes/shaders/rashaderdefault.fx`,
   `CreateFileW` abre, lê **719 bytes**, chama `D3DXCreateEffectCompiler(719)` e
   `CompileEffect(0x100, &buf, &err)`; com sucesso chama
   `D3DXCreateEffect(dev, blob4, 4, …, flags=0x900)` e **grava o `.cfx`**
   (`CreateDirectoryA` + `CreateFileA CREATE_ALWAYS`).
3. depois compila as fontes completas do pack, todas começando com `/*#OBF#*/`:
   12385, 19601 (`BundledMesh.fx`), 11685, 10188, 11587, 6946 … e passa a montar
   `mods/bfheroes/Objects/Effects_client.zip` (DecalAtlas.tai).

Instrumentos novos (off por padrão): `D3DXFXLG=1` (todo método do effect/compiler com
slot, args e call site), `COMQILOG=1` (GUIDs de QI). O log de `D3DXCreateEffect`
imprime o tamanho e a primeira linha da fonte (só ASCII) — é a prova de qual `.fx`
foi compilado.

### 5. Estado do gate (medido, `DSET=1`)

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe
```
→ **exit 124 (timeout, SEM SIGSEGV)**, 988 linhas, `CANNOT OPEN` = 0,
`nullobj` = **4**, `[setctor]` = 0, 8 `D3DXCreateEffect` + 1 `D3DXCreateEffectCompiler`.
Antes: exit 139 em 5 s, 5 `nullobj`, 1 effect nunca criado. O processo agora fica
100 % de CPU **trabalhando** (compilando shader, montando packs), não travado.

### 6. Muro seguinte (documentado, não invadido)

Os 4 `nullobj` restantes são de outro subsistema, e não do d3dx:

- o EXE resolve um ID (`sub_00860092`) e imprime `Unknown ID 0`
  (`0x8600ef` → string `0xe786cc`), devolvendo 0;
- o renderer então lê o singleton **`[0x10444c0c]`** (`0x70157ca8`) e chama
  `[eax+0x278]` / `[eax+0x108]` com ele NULL → `0x70157cbc`, `0x70157cca`,
  `0x70157e96`, `0x70157ea4`. **Nenhuma escrita** nesse global foi observada no boot
  (watchpoint armado desde `mem_init`), e o único `push 0x10444c0c` do DLL está em
  `0x10100718` (função `0x101006e1`, que **não** tem corpo liftado: roda no
  interpretador, se rodar).
- depois disso o boot para no descent de `std::map` do MSVCP
  (`??$?M left operand 0x0000000c is not a string`, `msvcp_str.c:1019`); o contador
  `MSVCPDBG=1` mostra se é loop ou só longo.

### 7. Binários e evidência

`/tmp/bfh-crt` = esta rodada (D3DX effect + QI). `/tmp/bfh-crt-r10` = build da rodada
10 (3 correções de ABI, sem effect). `/tmp/bfh-crt-r9` = rodada 9. Logs:
`/tmp/R16_gate.log` (gate desta rodada), `/tmp/C11.log` (D3DXFXLG: ciclo completo do
effect), `/tmp/C5.log` (CompileEffect com os args trocados — a prova do bug),
`/tmp/C8.log` (COMQILOG: os GUIDs que o renderer pede), `/tmp/C4.log` (8 tentativas de
`CreateEffectCompiler` = cache ausente). Regressões: `CRTSTEST=1` **PASS** (0
failures), `FILETEST=1` **OK**.

## Rodada 12 — a arena de string do MSVCP escrevia DENTRO do RendDX9.dll, e o `?npos@` do módulo era ligado na mágica de chamada

Binário do gate: `/tmp/bfh-crt` (= `/tmp/bfh-x` desta rodada). Rodada 11 preservada em
`/tmp/bfh-crt-r11`. Log do gate: `/tmp/R17_gate.log`.
Medição: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`

### 1. Tarefa A — os 4 `nullobj` NÃO são do LightManager: são do ctor do StaticMeshRenderer

A cadeia inteira foi medida (gdb + o lift de `gen/all2` e `gen/rdx`), e ela é o **registro de
componentes** do módulo do renderer, não um "ID desconhecido":

    `renddx9 sub_701006e1`  = vtable slot 5 (0x14) de dice::hfe::geom::GeomModule
                              (instância estática 0x10216440; RTTI .?AVGeomModule@geom@hfe@dice@@,
                               tabela 0x102f44e8).  Ela não é vfunc chamada por ponteiro: o EXE a
                              chama direto do lift (retorno 0x00860a7e, dentro de sub_008609a0).
                              Ela empilha 13 registros de 44 bytes em `[this]`:
                              { std::string nome; void *slot; u32 a; u32 b; u32 tipo }
                              ("LightManager"→0x70444c0c, "GeometryTemplateManager"→0x70444bec,
                               "StaticMeshRenderer"→0x70444bf0, "SkinnedMeshRenderer"→0x70444bf4, …)
    `exe sub_008609a0`       = slot 6 da vtable do ClassManager (0x1003ed30): m->vf14(&vecA),
                              m->vf20(&vecB) e, para cada registro B, this->vf0x40(reg)
    `exe sub_008606df`       = vf0x40: copia os 4 dwords do registro para um mapa e chama
    `exe sub_00860092`       = create(&campos): `*f0 = this->vf0x30(0, f1, f2)` e depois vf0x24
    `exe sub_00860386`       = vf0x30: procura a factory por f2 (sub_0086012c, busca linear por
                              chave em ClassManager+0x24) e a chama como fn(ecx=f1, edx=0)

Medição decisiva (gdb, breakpoint em sub_7015787e — o ctor do StaticMeshRenderer):

    ctor StaticMeshRenderer: ecx(this)=10256660  LM[44c0c]=00000000  bec=10256540 bf0=00000000

Ou seja: quando o ctor do **StaticMeshRenderer** roda (registro #3, slot 0x70444bf0), o
**LightManager** (0x70444c0c) ainda é NULL e o GeometryTemplateManager (0x70444bec) já existe.
A tabela de classes do ClassManager **cresce durante a própria passagem** (258 → 267 entradas), e a
primeira consulta da chave da classe do LightManager (`0xd01c1`) **erra** porque a classe ainda não
foi registrada. Cada create faz 3 consultas da mesma chave (medido: `LOOKUP 000d01c1` ×3 em volta
de `CREATE 70444c0c`), o que é o retry do próprio jogo — e o slot **acaba preenchido** depois
(medido: o store de sub_00860092 escreve 0x1025d050 em 0x70444c0c).

Portanto: os 4 `nullobj` são um artefato de **primeira passagem** (a lista de componentes é criada
antes de as classes do renderer estarem no ClassManager), e o `Unknown ID %d` impresso é só o
diagnóstico dessa falha (`[esi+8]` = o id da classe, 0 quando a resolução anterior devolveu 0),
não a causa.

### 2. Tarefa B — o descent do `??$?M` É laço, e não é do HLE: é o `_Lbound` do jogo em cima de raiz NULL

`MSVCPDBG=1`, 200 s: **182.452.224** chamadas de `??$?M` (contador a cada 1 M). Com o `esp` e os
operandos no contador (novo), vê-se que **o esp não deriva** (`0x05fedecc` constante) e o `a` é
`sempre 0` — não é volume, é laço fechado.

O local exato: `renddx9 sub_70039e30` (`_Lbound`),

    eax = [ecx+4]      ; head do container
    esi = [eax+4]      ; raiz
    edi = eax
    loop: if ([esi+0x2d] == 0)  compare(key(esi+0xc), key);  desce [esi]/[esi+8] …

Chamado de `sub_70004cdc` ← `sub_70005f83` = **TextureManager::getTexture** (classe
.?AVTextureManager@dx9rend@hfe@dice@@, vtable 0x102df31c, this global em `[0x7043d064]`), com
`ecx = this+0x1c`.  Medido no processo girando (gdb attach): `esi = 0` e **`edi = 0`**, isto é
`[this+0x1c+4] = 0`: o head do mapa é NULL e o laço desce para o nó 0 para sempre
(`MR8(0+0x2d) == 0` nunca é o flag de nil) — exatamente a assinatura do muro F3b (#26), agora com
uma causa diferente.

### 3. A causa raiz medida: a arena de string do MSVCP passou POR CIMA do RendDX9.dll

Watchpoint de hardware em `[0x7043d064]` (armado depois do primeiro create — armado em `mem_init`
ele se perde), com `handle SIGSEGV nostop noprint pass`:

    WATCH7043d064 #1 now=10226d50        ← sub_700032b5 (criador) + ctor sub_70003986 (eax=this)
    WATCH7043d064 #2 now=00000000        ← dentro de str_init_el ← ss_register ← msvcp90_call

A segunda escrita é **do nosso HLE**: `ss_register()` pega um bloco da arena de strings e faz
`str_init_el()` nele.  A arena era `0x6E000000..0x70000000` e o boot passou de 192 MB de strings
(bump-only, dtor não devolvia nada: medido `used 201326592 of 201326592`), então o cursor cruzou
`0x70000000` e as strings passaram a ser escritas **dentro da imagem do RendDX9.dll** —
`0x7043d064` (TextureManager) e `0x70444c0c` (LightManager) estão nessa faixa.  Foi isso que zerou
o singleton e fez o `_Lbound` descer em NULL.

### 4. Correções desta rodada

- **`msvcp_str.c`, arena fora do módulo**: `STR_BASE` 0x6E000000 → **0x71000000** e `STR_TOP`
  0xD0000000 (1,5 GB, acima de 0x704b8000 e abaixo da página de vtable falsa em 0xE0000000).
- **cursor 64-bit** (`uint64_t str_ptr`): `str_ptr + bytes > STR_TOP` não pode mais dar wrap com um
  `bytes` absurdo (era assim que uma alocação de 4 GB passava pelo guard).
- **`str_arena_full()`**: esgotamento agora é **logado** (`[msvcp] string arena exhausted: need N,
  ptr=…, used …`) em vez de escrever fora da arena; `ss_register()` ganhou o mesmo guard (ele
  escrevia sem checar).
- **reuso**: o dtor de `basic_string` e o `?_Tidy` devolvem o bloco para uma free-list (8192
  entradas, first-fit) e os três caminhos de crescimento (`str_reserve`, `str_assign`, `append`)
  reutilizam — a arena era bump-only e crescia com o número de *atribuições*, não com o volume vivo.
- **`module.c`, imports de DADOS**: `?npos@?$basic_string` (0x7046bc68/0x7046bbb8) era ligado em
  `IMP_MAGIC|idx`; o guest lê `mov ecx,[iat]; cmp eax,[ecx]`, ou seja precisa do **endereço** de uma
  célula com 0xFFFFFFFF.  O exe já tinha esse tratamento (win32.c); o caminho do módulo não tinha.
  Agora aponta para uma célula em 0x0F030210.
- **diagnóstico permanente** (off por padrão): o `??$?M` com operando inválido imprime o call site
  (`ret=`) e um backtrace do guest; o contador periódico do `MSVCPDBG=1` imprime esp/ret/a/b.

### 5. Estado do gate (medido, `DSET=1`, `/tmp/bfh-crt`)

```
exit 124 (TIMEOUT, sem SIGSEGV), 984 linhas, CANNOT OPEN = 0,
nullobj = 4, [setctor] = 0, 7x D3DXCreateEffect (4 + 12385 + 19601 + 11685 + 10188 + 11587 + 6946)
```

Os 8 `D3DXCreateEffect` da rodada 11 eram 7 + o caminho *compila-fonte* que grava
`Battlefield Heroes/mods/bfheroes/cache/_222034_3/shaders/rashaderdefault.fx.cfx`.  Esse `.cfx`
(4 bytes) **existe desde 13:23** (escrito pela rodada 11), então o renderer agora pega o caminho de
cache e não chama `D3DXCreateEffectCompiler` — não é regressão, é o cache.  Nada de função perdida.
Regressões: `CRTSTEST=1` **PASS** (0 failures), `FILETEST=1` OK (2 opens, 1 falha esperada).

### 6. Muro seguinte (medido, não invadido)

O operando inválido `0x0000000c` (nó 0) **desapareceu**: agora `a=102c671c`, `b=05fedfb0` (strings de
verdade) e o singleton do TextureManager não é mais zerado.  Mas o descent continua girando
(17,8 M comparações em 150 s) e os nós que ele visita têm cara de `.rdata` do DLL
(`node+0xc = 0x102c671c`), isto é a árvore do cache de texturas ainda é montada com ponteiros
errados.  Próximo passo: achar quem **insere** nesse mapa (`_Tree::insert` do renderer) e comparar o
layout do nó (left+0, parent+4, right+8, key+0xc, nil+0x2d) com o que o lift grava.

## Rodada 13 — o descent de 17,8 M NÃO era a árvore do cache: era o parser de texturas preso no `getline` (side table do `istringstream` do HLE)

Binário do gate: `/tmp/bfh-crt` (= `/tmp/bfh-x` desta rodada; o gate da rodada 12 ficou em
`/tmp/bfh-crt-r12`, a rodada 11 em `/tmp/bfh-crt-r11`). Log do gate: `/tmp/R18_gate.log`.
Medição: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`

### 1. A premissa do card estava errada: 0x102c6710 é HEAP, e a árvore do TextureManager está sadia

`heap.c` começa o heap do guest em `GH_BASE = 0x10000000`, então `0x102c6710` é um nó alocado no
heap — não `.rdata` do DLL.  Medido no processo girando (gdb):

    [0x7043d064] = 0x10226d50                      (TextureManager, vivo)
    container em TM+0x1c: proxy=0  head=10226eb0  size=1 (depois 11)
    head: L=P=R=102c6710, bytes em +0x2c/+0x2d = 01 01   (_Isnil = 1, correto)
    nó real 0x102c6710: L=P=R=head, key em +0xc com size=0 res=15 (string VAZIA válida),
                        valor +0x28 = ponteiro, +0x2d = 0 (não-nil)

O layout do nó é o do VC9 **debug** (é por isso que o `_Myhead` fica em `[container+4]`, atrás do
`_Myproxy`): `left+0, parent+4, right+8, key(28 B: proxy+Bx+size+res)+0xc, valor+0x28,
color+0x2c, _Isnil+0x2d`, nó de 0x30 bytes.  Nada errado nessa árvore.

### 2. A causa real do laço: `ss_slot()` resolvia o `istringstream` de dentro da linha no stream EXTERNO

A cadeia do laço, medida: `sub_70006316` é o parser que lê um texto linha a linha —
`istream::getline(buf,0x3ff)` (0x7046bcbc), trim de `\r` com `erase(pos,npos)`, monta um
`basic_istringstream` da linha (0x7046bcc0), lê inteiro/floats e chama
`TextureManager::getTexture` (0x70034f0a) para cada nome.  Com `SSDBG=1` apareceram **1,6 M
construtores de istringstream no MESMO endereço de stack** — e, no gdb, o side table (`g_ss`) com
o slot do stream *externo* já liberado e dois slots do stream *interno*.

`ss_find`/`ss_slot`/`ss_forget` (msvcp_str.c) casavam por janela `[obj, obj+0x100)`.  O stream
externo fica em `ebp-0x198` e o da linha em `ebp-0xf8`: **0xa0 de distância**, dentro da janela.
Então o ctor do interno resolvia para o slot do EXTERNO (copiando a linha para dentro dele e
zerando o cursor) e o dtor do interno (`ss_forget`) liberava o slot do externo.  Sem slot, o
`getline` do externo deixava de escrever o bit de iostate que o guest testa
(`mov ecx,[eax]; mov ecx,[ecx+4]; test byte [ecx+eax+8],1`), o `while (getline(...))` nunca
terminava e o `getTexture`/`_Lbound` repetia a MESMA chave para sempre (os 17,8 M `??$?M`).

Correção (msvcp_str.c):
- `ss_slot()`: casamento **exato** primeiro; para subobjeto-base, a entrada **mais próxima** com
  `obj <= p` (antes era a primeira da lista — a errada quando dois streams se sobrepõem);
- `ss_register()`: reusa a entrada do MESMO endereço (o endereço de stack é reusado a cada
  iteração) em vez de queimar um slot novo; ao reusar só zera o texto/cursor;
- `ss_state_bit()`: espelha o bit também no objeto canônico do slot.
Prova: com `MSVCPDBG=1` o contador `??$?M calls=` parou de crescer; o boot foi de 984 para ~1060
linhas e entrou em textura/efeito/fonte (18 `D3DXCreateEffect`, packs de `Fonts`, DInput).

### 3. Dois defeitos de LINK no mesmo caminho — cada um era um SIGSEGV em slot VAZIO de `.plt.sec`

`build_f3d.sh` linka um subconjunto do runtime e usa `-Wl,--unresolved-symbols=ignore-all`:
símbolo não definido NÃO dá erro de link, vira um slot de 16 bytes ZERADO em `.plt.sec`.
Executar esse slot roda `add %al,(%rax)` com um ponteiro guest em rax; o handler de SIGSEGV vê um
endereço fora do arena e chama `bfh_fatal` — a assinatura é `addr == ponteiro guest` e
`eip == return address` (foi assim que o `open@plt+32`/`fopen@plt+32` apareceram no `bt`).

1. **`enh_rt_size()`** (declarada em `enhance.h`, chamada por `com.c` em todo
   `D3DUSAGE_RENDERTARGET`) não existe nesta árvore: o boot morria no primeiro alvo 1920x1080 com
   `SIGSEGV addr=0x700374ba` (com_call+40284, `call 405ee0` = slot vazio).  Corrigido com o
   conjunto de stubs de `enhance.h` no fim de `bfh_stubs.c` (`ENH_NONE`, sem MSAA/aniso: o frame é
   o original).
2. **`dikbd_created()`** (camada de teclado/DirectInput, também ausente do build f3d): morria com
   `SIGSEGV addr=0x30004ac0` logo depois de `CreateDevice(GUID_SysKeyboard)`.  Corrigido com stubs
   no-op em `bfh_stubs.c` para `audio_*`, `dikbd_*`, `dipad_*`, `kbd_*`, `lifecycle_*`, `res_*`,
   `language_*`, `garage_profile_*`/`savegame_profile_*`, `features_hook` e a tabela vazia
   `g_srv_fn_*`.  **Limitação declarada**: este harness fica sem som e sem eventos de input.

### 4. Gate medido (`DSET=1`, `/tmp/bfh-crt`)

```
exit 124 (TIMEOUT, sem SIGSEGV), 1059 linhas, CANNOT OPEN = 2,
nullobj = 4, [setctor] = 0, 18x D3DXCreateEffect
```

- **SIGSEGV = 0** (cada um dos dois slots vazios matava o boot antes da correção).
- `CANNOT OPEN = 2`: os dois probes de
  `mods\bfheroes\Objects\Effects\Decals\Textures\Atlas\DecalNormalMapAtlas.tai` — asset ausente no
  mod, não é código.
- `nullobj = 4` continua (causa separada, rodada 12 § A).
- Regressões: `CRTSTEST=1` **PASS** (0 failures), `FILETEST=1` OK (1 open + 1 falha esperada — o
  "2 opens" do handoff da rodada 12 também é 1 no binário antigo: não é regressão).

### 5. Muro seguinte (medido, não invadido)

Depois das fontes, `_Lbound` volta a girar: **79,7 M** `??$?M` em 150 s, `esp` constante,
`ret=0x70039e4a`.  Medido com gdb (breakpoint em `_Lbound` quando o container é endereço de
stack):

    container = 0x05fee704   (esi do chamador 0x05fee6e8 + 0x1c, call site 0x70038654/0x70038663
                              dentro de sub_70037115)
    [container+4] = 0x05fee804   <- NÃO é nó: ali está o texto "ted from code."
                                    (0x20646574 0x6d6f7266 0x646f6320 0x05002e65)

Ou seja: um `std::map` **local de stack** cujo `_Myhead` nunca foi inicializado (no +0x1c do objeto
há vtable/restos de stack) — o mapa do `TextureManager` continua sadio (head `0x10226eb0`, size 11).
Próximo passo: achar quem constrói (ou deveria construir) esse mapa local em `sub_70037115` e
comparar com o lift — o `??$?M` agora imprime `??$?M stack:` com 8 words da pilha do descent para
nomear o container de qualquer `_Lbound` novo.

---

## Rodada 14 — o `_Lbound` que girava **não** era mapa local: era `esi` destruído por import d3dx com `nargs=0`

### 1. A premissa do card foi refutada por medição

O container `0x05fee704` **não** é um `std::map` local que pulou o ctor: é pilha morta.  O
`this` que o chamador carrega é **válido**; o que chega em `0x1003865b` (`lea 0x1c(%esi)`) é
outra coisa.

- `[0x7043d064]` (o singleton que **todos** os 121 call sites de `sub_70005f83` carregam em
  `ecx` antes da chamada) = **`0x10226d50`** — objeto **heap** (`GH_BASE=0x10000000`), com o
  mapa em `+0x1c` sadio.  Medido no *momento do giro* (breakpoint em `sub_70004e76` com
  `(c->ecx>>24)==5`): `container=05fee704 esi=05fee6e8 [0x7043d064]=10226d50`.
- `esi = 0x05fee6e8 = ebp_F - 0x128`, muito **abaixo** do frame de `F` (ebp `0x05fee810`,
  entrada `0x05fee86c`, fundo `0x05fee794`): é pilha velha, não objeto.
- Os `str_valid()` do `??$?M` recusaram o operando esquerdo (`a=0x6d6f7272`) e o `_Myhead`
  `0x05fee804` aponta para o texto `"Created from code."` do próprio RendDX9 (literal em
  `0x102DCFC8`) que estava na pilha — o mapa nunca existiu.

### 2. Quem destrói `esi`: `sub_70001190` (rotina `0x10037907`, `ret $0x10`)

Sonda nova no shard (`F8PROBE=1`, `f8()` em `sub_70005f83`) mostra `esi` **bom** até
`L_70037a38` e **ruim** ao chegar em `L_70038657`.  Entre os dois o único chamador é
`0x10038633: mov %esi,%ecx; call 0x10001190` (`sub_70001190`).  Medido:

    [F8t] PATH-0x1190  esi=10226d50 ...
    [F8]  0x1190       esi=05fee6e8 ...   <- voltou com esi de pilha

`0x10037907` é um frame `/GS` + `_EH_prolog` (`push $0x58`) e seu epílogo **inline** em
`0x100379fc` faz `pop ecx / edi / esi / ebx`.  Com `P9PROBE=1` (sonda no próprio
`sub_70001190`): o epílogo é alcançado com `esp` **0x0c abaixo** do nível do prólogo
(`0x05fee694` vs `0x05fee6a0`) — os pops leem os slots errados.  É a mesma classe das causas
#24/#25 e do `_onexit`: **um `nargs` errado dentro de um frame SEH/EH desloca a pilha e o
epílogo compartilhado restaura `esi`/`edi`/`ebx` do slot errado.**

### 3. Causa raiz: `D3DXGetImageInfoFromFileInMemory` com `nargs=0`

`ESPRANGE=0x70037907,0x70037e10` (instrumento que já existia em `win32_call`) mostra o
desbalanço exato, sem ambiguidade:

    [esp] D3DXGetImageInfoFromFileInMem site=70037ab6 esp=05fee810 (after pop: 05fee810)

`nargs = 0` — mas o call site empilha **três** argumentos (0xc) e a função é `__stdcall`
(quem limpa é a callee).  Faltavam exatamente os 0xc que o epílogo sentiu.
`argcount.py` não lê a ILT da d3dx9_29.dll e deixou **0** em todos os imports d3dx que o
renderer usa — os quatro que o boot realmente chama vazavam a pilha inteira:

| import | argumentos (stdcall) | vazamento por chamada |
|---|---|---|
| `D3DXCreateFontA` | 12 | 48 B |
| `D3DXLoadSurfaceFromSurface` | 8 | 32 B |
| `D3DXGetImageInfoFromFileInMemory` | 3 | 12 B |
| `D3DXCreateLine` | 2 | 8 B |

Além do desbalanço, o import estava **UNIMPLEMENTED**: devolvia S_OK com `*pDest` intacto,
e o chamador copia os 7 dwords de `D3DXIMAGE_INFO` com `rep movsl` — ou seja, o descritor de
textura era montado com lixo de pilha.

### 4. Correcão (`win32.c`)

- `fix[]`: `D3DXGetImageInfoFromFileInMemory 3`, `D3DXCreateFontA 12`, `D3DXCreateLine 2`,
  `D3DXLoadSurfaceFromSurface 8`, `D3DXLoadSurfaceFromMemory 10`, `D3DXCreateTexture 8`,
  `D3DXFilterTexture 4`, `D3DXFillTexture 3`, `D3DXFloat32To16Array 3`,
  `D3DXGetShaderVersion 1`, `D3DXGetShaderConstantTable 2`, e as `D3DXMatrix*` conhecidas.
- Implementação real de `D3DXGetImageInfoFromFileInMemory`: lê cabeçalho **DDS** (altura,
  largura, depth, mips, fourCC/máscaras → `D3DFMT_*`) e **TGA** (imageType 2/10 + bpp),
  preenche os 7 dwords (`Width, Height, Depth, MipLevels, Format, ResourceType=3,
  ImageFileFormat`) e devolve `D3DXERR_INVALIDDATA` em cabeçalho desconhecido.
- `dispatch.c`: o interpretador de código gerado não é mais tentado abaixo de
  `g_image_base` — nada ali pode ser código (o slot de vtable lixo `0x22` caía no header PE).

### 5. Gate medido (`DSET=1`, `/tmp/bfh-crt` = build desta rodada; `/tmp/bfh-crt-r13` = anterior)

```
??$?M calls=  0            <- o giro de 79,7 M MORREU (era o muro do card)
D3DXGetImageInfo 3x         -> 64x64 depth=0 mips=7 fmt=0x31545844 [dds]  (correto)
boot: passa fontes (D3DXCreateFontA), D3DXAssembleShader e chega a CreateVertexShader
exit 139 (SIGSEGV addr=0x22), 1060 linhas, nullobj=5, CANNOT OPEN=2, setctor=0
```

`CRTSTEST=1` **PASS** (0 failures); `FILETEST=1` OK (1 open + 1 falha esperada).

**Tradeoff declarado:** a rodada anterior não tinha SIGSEGV mas estava *pendurada* no laço do
`_Lbound` (79,7 M comparações, `esp` constante, 150 s sem sair).  Agora o boot **avança de
verdade** e morre num muro novo, mais adiante.  O critério "sem SIGSEGV" do gate regride na
forma, mas não no progresso — e o `nargs` errado era um bug real, não um artefato.

### 6. Muro seguinte (medido, para a próxima rodada)

Depois de `D3DXAssembleShader` (que devolve um programa "vs_3_0 + END" de 8 bytes, porque não
há compilador HLSL no runtime), o renderer chama `IDirect3DDevice9::CreateVertexShader`
(`M_DEVICE` índice 91 = vtable+**0x16c**) em `0x10023ed6` e morre:

    [COM] ID3DXBuffer::GetBufferPointer (1 arg) -> 0x38378440
    [fatal] SIGSEGV addr=0x22  guest eip=0x70023ed8  eax=38378440 ecx=300009e0 esi=10218860

Duas pistas concretas: (a) `GetBufferPointer` devolveu `0x38378440` e esse valor vai como
argumento do `CreateVertexShader`; (b) o call site `0x10023ec2..0x10023ed6` empilha
`&local`, o `ID3DXBuffer`, o ponteiro de bytes e `[esi+0xc]` — quatro dwords — mas
`GetBufferPointer` (`nargs=1`) consome um deles, então `fn/pp` chegam deslocados no handler
(`pp` = o objeto `ID3DXBuffer` em vez do `&local` do chamador).  Ver
`com.c:4331` (`MID(CreateVertexShader)`).

---

## Rodada 15 — o muro do `CreateVertexShader` **não** era `nargs`: era um símbolo ausente no link (`vs_compile`) caindo num slot `.plt.sec` zerado

### 1. A premissa do card foi refutada por medição

A hipótese do card (a/pista 2) era que `GetBufferPointer` com `nargs=1` deslocava `fn/pp`
em `CreateVertexShader`.  **Não é.**  A pilha do call site está correta:

```
0x10023eb7  eax = [esi+0xc]              ; the device
            [ebp-0x14] = 0               ; local que recebe o shader
            edi = [eax]                  ; vtable
            push &local(-0x14)           ; ppShader      (fica embaixo)
            eax = [ebp-0x0c]             ; o ID3DXBuffer
            ecx = [eax] ; push eax       ; this -> call [ecx+0xc] = GetBufferPointer
            ... GetBufferPointer pops 1 dword (this) -> esp volta ao &local
            push eax (payload)           ; pFunction
            push [esi+0xc]               ; this
            call [edi+0x16c]             ; CreateVertexShader
```

Em `com_call`: `A(c,0)=device`, `A(c,1)=payload (0x38378440)`, `A(c,2)=&local` — exatamente
os 3 params da tabela (`M_DEVICE` índice 91, `d3d9_tables.h`).  `com_d3dxbuf_new` também
está certo: `obj+4` = payload de 8 bytes `FFFE0300 0000FFFF` ("vs_3_0 + END").

### 2. O que realmente acontece: o `call` vai para um slot `.plt.sec` **zerado**

O `[fatal] SIGSEGV addr=0x22` é um **ponteiro host**, não guest: `addr=0x22` está fora da
arena (`g_mem=0x7ffef7400000`), então `bfh_segv` chama `bfh_fatal` sem mprotect nenhum.
Receita para pegar o backtrace host (o `guest eip` do relatório é só o último call site):

```
gdb -batch -ex 'set pagination off' -ex 'handle SIGSEGV nostop noprint pass' \
    -ex 'break bfh_fatal' -ex 'run ./bfheroes.exe' /tmp/bfh-x
# no breakpoint: RIP = ((ucontext_t*)$rdx)->uc_mcontext.gregs[16]; info symbol RIP
# (rodar sob gdb SEM `handle ... pass` não reproduz: o gdb engole os SIGSEGV do demand pager)
```

Resultado medido:

```
RIP = 0x7ffff749cd67  = libc allocate_stack (pthread_create), instrução
                       9cd67: mov 0x20(%r12),%rdx   com r12 = 2  -> fault em 0x22
bt:  com_call #5  <- dispatch_indirect <- sub_700043cc
```

Isto é, a chamada de `CreateVertexShader` **entrou mesmo** em `com_call` (o handler rodou) e
o SIGSEGV veio de dentro do handler, num `pthread_create` com `attr=0x2`.  O `com_call`
chama `pthread_create`?  Não: o call de `vs_compile` no ramo VS do handler vai para
`0x404750`, que é um **slot `.plt.sec` zerado**; executar zeros é `add %al,(%rax)` em série
até cair no stub seguinte, `0x4047a0 = pthread_create@plt` — com `rsi=2` de attr.

Causa raiz:

- `com.o` tem `R_X86_64_PLT32` contra `vs_compile`, `vs_ninstr`, `ps_to_msl`, `vs_to_msl`,
  `vs_version`, `vs_unknown`, `vs_disasm`, `vs_free`, `vs_run`, `vs_kmax`, `vs_input_reg`,
  `vs_writes_fog`, `vs_pos_creg*` (`readelf -r /tmp/bfhrt4/com.o | grep vs_`).
- `/tmp/bfh-crt` **não tem** essas relocações nem os símbolos: `-Wl,--unresolved-symbols=ignore-all`
  as descartou — e `/tmp/bfh-crt` tinha **112 de 249** slots `.plt.sec` zerados.
- `vsemu.c` (o interpretador de shader: `vs_compile`, `ps_to_msl`, `vs_run`) existe em
  `nfsu2-web-src/runtime/vsemu.c` e simplesmente **não estava no link** — `build_f3d.sh`
  não o compilava.  Qualquer uma das 112 referências era a mesma mina: um `call` para
  lixo executável que termina em alguma função de libc não relacionada.

### 3. Correções

1. `build_f3d.sh`: `vsemu` entra no `SRCS` e o loop compila de `nfsu2-web-src/runtime/`
   quando não há cópia local (`WEBRT`).  `vs_compile` & cia agora são código real.
2. `linkholes.sh` (novo, chamado pelo build): subtrai dos `nm -u` dos `.o` tudo que os `.o`
   e o binário definem/importam e **nomeia o que sobrou** (lista em `$OUT.holes`), com
   destaque para os que são de MÓDULO (`.c` desta árvore fora do build — foi o caso do
   `vsemu.c`).  Custo: 1 s; transforma "SIGSEGV addr=N" em nome de símbolo.
3. `msvcp_str.c`: implementado `?replace@` (basic_string, MSVC9) nos overloads
   `(pos,n,const string&)`, `(pos,n,const _Elem*)`, `(pos,n,const _Elem*,n)`.

### 4. Segundo muro (que o primeiro escondia): spin de `?replace@`

Sem `vsemu.c` o boot morria em `CreateVertexShader`; com ele, o próximo muro era um
**spin sem nenhuma chamada COM/import** (`g_com_calls` congelado em 1735, 94% de CPU):

```
MSVCPGAP=1 -> 0x0094efb3 ?replace@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@IIABV12@@Z
sample de gdb -p: msvcp90_call -> has -> strstr ; guest sub_0094f7bb <- sub_00847ee2 <- sub_00845f7f
```

`replace` não implementado = string inalterada = `while (find(...)) replace(...)` do renderer
nunca termina.  Com a implementação o laço fecha (medido: 1 chamada, `size=69 pos=16 cnt=24
add=0 -> 45`) e o boot segue **5,5 M chamadas de import** adiante.

### 5. Gate medido

```
/tmp/bfh-crt  (rodada 14): exit 139 SIGSEGV addr=0x22, 1060 linhas, 0 ??$?M, setctor=0
/tmp/bfh-x    (rodada 15): exit 0 (0xc0000409 /GS, TerminateProcess do guest), 1627 linhas,
                           5.520.073 import calls, 18 D3DXCreateEffect, 2 D3DXAssembleShader,
                           nullobj=5, CANNOT OPEN=10, setctor=0, STACKGUARD não dispara
```

Contadores de gate (nullobj / CANNOT OPEN / setctor) **não** melhoraram: o boot passa por
mais código e simplesmente encontra mais arquivos ausentes da pasta do jogo.  O critério
funcional do card (morrer em `CreateVertexShader`) está fechado: o caminho
`D3DXAssembleShader -> GetBufferPointer -> CreateVertexShader` roda e o boot segue.

Regressões no binário novo: `CRTSTEST=1` **PASS (0 failures)**, `FILETEST=1` **OK**
(1 open + 1 falha esperada).  Log do gate: `/tmp/R19_gate.log` (build anterior do gate
preservado em `/tmp/bfh-crt-r14`; `/tmp/bfh-crt` agora é esta rodada, md5
`7192e9bef9398a77bb9857a704348a64`).

### 6. Muro seguinte (medido, para a próxima rodada): /GS em `0x00410a72`

```
[hle] UNIMPLEMENTED MemoryDll.dll!?nextVisualFrame@memory@hfe@dice@@YAXXZ (from 0x00410a02)
*** guest TerminateProcess(3221226505) - exiting
[gs] failing frame: ExceptionAddress=0x00410a72 saved_ebp=0x1003eb70
[gs] frame ebp=0x1003eb70: cookie slot [ebp+0x70]=0x00000000 (expected 0xbd0070b0)
[gs]   [ebp+0x00] = 0x00d2b0fc  [ebp+0x04] = 0x00d2b0f4   <- par de .rdata (vtable?)
```

- `ebp=0x1003eb70` é **heap** (`GH_BASE=0x10000000`), não pilha: o frame do /GS não é o
  frame que rodou, ou `ebp` foi clobberado por um callee.
- O corpo em questão está em `shard_0010.c` (`sub_00401078`, um **thunk inlinado** de
  `0x401078`: o prólogo /GS dele é `L_0040f81b`, com `ebp = esp-4` e cookie em `[ebp+0x70]`;
  o epílogo compartilhado é `L_00410a5a`).  É a mesma armadilha já documentada: o corpo do
  alvo aparece inlinado no thunk, então o epílogo pode ser alcançado por um caminho cujo
  `ebp` não é o do prólogo /GS.
- Entre a chamada de `nextVisualFrame` (`0x410a02`) e o check: `sub_0046e2a4`,
  vtable `[eax+0x12c]` e `[eax+0xc]` do singleton `[0x116e390]`, `sub_008a70b0`,
  `sub_008a7baf` — um deles devolve com `ebp` errado (mesma classe das causas #24/#25:
  um `nargs`/epílogo desloca e o frame compartilhado restaura o registrador do slot errado).
- Instrumento sugerido: `BFHSITE=<call site>` / `ESPRANGE=<lo>,<hi>` nos sítios acima e
  `gdb -p PID -> call (void)guest_backtrace((void*)bfh_cpu_ptr(), 16)` (o `guest eip` do
  estado não acompanha o spin).

---

## Rodada 16 — o /GS de 0x410a72: a causa é LoadLibraryA(".\\SwiffPlayer.dll") = 0

### 1. O que o card supunha, e o que a medição mostrou

O card supunha um deslocamento de `ebp` por um callee com `nargs`/epílogo errado
dentro do corpo inlinado do thunk `0x401078`. **Não é isso.** O epílogo /GS
(`0x410a5a`, cookie em `[ebp+0x70]`) recebe mesmo `ebp` errado, mas o valor errado é
um *sintoma* de uma chamada a endereço **0**, e a cadeia inteira foi medida:

```
0040100f6  call 0x4074b4   -> cria o objeto do front end (guarda em [0x115cdc8])
                 dentro: [0x11df160]->vtbl+0x30(...) = Create( 0x1d8b6, 0xd3a740, name )
                         -> objeto de vtable 0xd5a164 (ctor 0x4c4fe2), campo +0xc = NULL
                 dentro: objeto->vtbl+0x28 = 0x4c51ac (init)
                         0x4c52a3  call 0x47115f   HFE::SwiffModule::ensureLoaded()
                                   -> 0x864d32 DllLoad::load(".\\SwiffPlayer.dll")
                                      0x864d8  LoadLibraryA  -> 0      <-- MEDIDO
                         0x4c52d0  [0x11df160]->vtbl+0x48("SwiffPlayer") -> 0
                        0x4c52ed  this->field_0xc = 0   (fica NULL)
                        0x4c52f6  cmp 0, this->field_0xc -> retorna false (o jogo TRATA o erro)
00401010e  call 0x406eca   (configura o objeto)
           0x406eef  call [eax+0x28] = 0x4c570c
                     0x4c570c: ecx = [this+0xc] = 0 ; eax = [0] = 0 ; call [eax+0x24] = call 0
                     DISPATCH_CALL(c, 0) -> dispatch_indirect(0): nada em .text, nada
                     lifted -> "código gerado"/interpretador, retorna SEM popar o arg
004010a02  ... 00410a5a  epílogo /GS compartilhado -> cookie != global -> 0xC0000409
```

Instrumentos usados (todos novos reaproveitáveis):

- `EBCK()/ECK()` inseridos nos shards gerados (*depois de cada call*) provaram que
  `ebp` sai da faixa de pilha exatamente no retorno de `0x406eca` (`L143` em
  shard_0050) e que `esp` volta **4 bytes menor** (`esp0=0x05feed84 ->
  esp=0x05feed80`), com `ebp = 0x3f800000` (= o float 1.0 empilhado pelo chamador).
- `BFHSITE=0x406ef2` não vê o sítio (o alvo está na tabela ⇒ `dispatch_fast`), então
  o alvo foi medido imprimindo `MR32(eax+0x28)` no shard: `this=0x10a10cf0
  vtbl=0x00d5a164 target=0x004c570c`.
- `gdb` com hardware watchpoint em `g_mem+0x115cdc8` (onde o ponteiro do objeto é
  guardado): `[wp1] 0x115cdc8 -> 0x10a10cf0`, `bt` = `sub_004074b4 <- sub_00401078`.
  Watchpoint em `obj+0xc`: **nenhuma escrita** (o campo nunca é preenchido).
  Breakpoint em `sub_0047115f` (ensureLoaded): chamado **1x** com o flag
  `[0x1174d99]=0`, `bt` = `sub_004c51ac <- sub_004074b4`.
- `W32IP=0x864d00:0x864e40 W32TRACE=0:6000000` (o `W32IP` sozinho só cobre os
  primeiros 100k imports — **armadilha**: sem `W32TRACE` a trace não vê o fim do
  boot) deu a linha decisiva:
  `[2143174] ret=0x00864dce KERNEL32.dll LoadLibraryA (1 arg) -> 0x00000000`.

O texto `SwiffPlayer` só aparece **uma vez** em todo o .exe (0xd59938, o argumento do
Create em 0x4c52bf): o registro da classe não vem do exe, vem do `initDll` da DLL —
por isso criar um "stub" não resolveria.

### 2. Correção desta rodada: SwiffPlayer.dll vira o 3º módulo guest

O pipeline de módulo já existia (`tools/prepare_module.py` + `genall.py` +
`argcount.py`, usado pelo server.dll). A DLL foi liftada como está:

```
base   0x70500000   (preferida 0x10000000 = heap guest, por isso a relocação)
.text  0x70501000-0x705e7e44   size 0x163000   exports initDll/deinitDll
imports 209 (KERNEL32/USER32/SHELL32/MemoryDll/MSVCP90/MSVCR90 — nenhum D3D)
lift   12044 funções, 16 shards (22,6 MB de C), 0 MISSING, 121 traps
```

- `gen/swf/` recebeu `modinfo.c`, `fntab.c`, `impargs.c`, `decls.h`, `shard_*.c`;
  objetos em `/tmp/swfobj` (`SWFOBJ`).
- `module.c`: `g_mods[3]` com `swiffplayer.dll` no fim (o espaço de índices de
  import dos módulos 1/2 não muda).
- `build_f3d.sh`: `SWFOBJ=${SWFOBJ:-/tmp/swfobj}` e `$SWFOBJ/*.o` no link.
- `tools/argcount.py` estava com **erro de sintaxe** (um comentário `/* ... */`
  dentro do dicionário `KNOWN` da API GDI+): corrigido para `#` (sem o conserto
  nenhum `impargs.c` de módulo podia ser gerado).

Resultado medido (`DSET=1 /tmp/bfh-crt ./bfheroes.exe`, log `/tmp/swf2.log`):

```
[module] swiffplayer.dll mapped at 0x70500000-0x70663000 from ./SwiffPlayer.dll
         (sha256 ok, 31790 fixups, 209 imports bound)
[module] swiffplayer.dll: DllMain(PROCESS_ATTACH) -> 1 (load 2)
[dll] LoadLibraryA(".\\SwiffPlayer.dll") -> 0x70500000 (mapped now from the game folder)
[dll] GetProcAddress(0x70500000, "initDll") -> 0x7050429b (lifted export)
```

### 3. Muro novo, medido: o registro de classe falha dentro do initDll

`initDll` (`0x7050429b`) roda e chama o `Find` do registro do exe
(`sub_008604bd`), mas o comparador do `std::map` recebe um objeto que **não é
string**:

```
[msvcp] ??$?M right operand 0x05feea48 is not a string (size=3735928559 res=1884291072)
[msvcp] ??$?M left  operand 0x05feea48 is not a string (size=3735928559 res=1884291072)
[msvcp] ??$?M bad-left call site: ret=0x00862072 b=0x1004d02c
   ...  bt: sub_008604bd <- swiffplayer sub_70514548 (+0x29d) <- sub_705aaea2 <- 0x864e27 (DllLoad)
```

`0xdeadbeef` é o `_Mysize` do objeto em `0x05feea48` (pilha, 0x44 acima do `esp` do
`Find`) e `res=0x70500000` é a base do módulo: os dois operandos que o
`str_valid()` do `msvcp_str.c` rejeita são o **argumento** e/ou a **chave do nó**
(`b=0x1004d02c`, heap). Com o comparador devolvendo lixo, o `Find("SwiffPlayer")`
não acha nada, `this->field_0xc` continua NULL e a cadeia do §1 se repete — o /GS
continua em `0x410a72`.

Próximo passo óbvio: descobrir o layout real dos dois operandos do `??$?M` nesse
sítio (`ret=0x00862072`, chamado por `Find` 0x8604bd) — provavelmente o mapa do
registro é `map<string, X>` com a chave em outro offset do nó, ou o operando da
esquerda é `wstring`. Instrumento: `MSVCPDBG=1` (já existe) + dump de `[a]..[a+0x18]`
e `[b]..[b+0x18]` no `??$?M`.

### 4. Gate medido

```
/tmp/bfh-crt-r15 (rodada 15): 1627 linhas, nullobj=5, CANNOT OPEN=10, setctor=0,
                              exit 0 (0xc0000409), 5.520.073 import calls
/tmp/bfh-crt     (rodada 16): 1659 linhas, nullobj=5, CANNOT OPEN=10, setctor=0,
                              exit 0 (0xc0000409), 5.520.201 import calls,
                              swiffplayer.dll carregada + DllMain + initDll
```

O /GS **não** caiu nesta rodada: a causa foi medida por completo e a camada que a
produzia (módulo ausente) foi fechada; o que falta é o registro de classe dentro do
`initDll`. Regressões no binário novo: `CRTSTEST=1` **PASS (0 failures)**,
`FILETEST=1` **OK** (1 open + 1 falha esperada). `linkholes.sh`: 101 indefinidos,
30 de MÓDULO — igual à rodada 15.

---

## Rodada 17 — a causa raiz do `??$?M` com lixo: os 209 imports da SwiffPlayer.dll
nunca entraram na tabela de imports do runtime

### 1. O que estava errado (medido, não deduzido)

A hipótese do card (mapa `wstring`, offset do nó, insert com chave inválida) estava
errada nas três formas. O que existe é isto:

* `win32_init` montava a tabela combinada como
  `g_nimps = g_imp_count + g_srv_imp_count + g_rdx_imp_count` e **não copiava
  `g_swf_imp`**. A rodada 16 adicionou o módulo (`g_mods[3]`, base 0x70500000) e o
  loader gravou `IAT = IMP_MAGIC + first + j` com `first = g_imp_count+srv+rdx`
  (953), mas `win32_call` começa com `if (idx >= g_nimps) return 0;` — índices
  953..1161 estavam fora da tabela.
* Consequência: **todo** import da SwiffPlayer.dll virou no-op silencioso. O
  `initDll` faz `std::string s("SettingsRepostitory"); iface->Create(s);`; o ctor
  nunca rodou, a string na pilha ficou com lixo (`_Mysize=0xdeadbeef`) e o
  comparador `??$?M` recebeu aquele objeto → `Find` falha → `+0xc` NULL → /GS.
  O `_Myres=0x70500000` era só o valor stale que o loader deixou na pilha.

### 2. Correção

`win32.c`: `g_nimps += g_swf_imp_count` + `memcpy` em
`g_imp_count+srv+rdx` (a mesma ordem de `module_imp_first`). Nada mais mudou:
`nargs` dos imports do módulo passa pelas mesmas regras (cdecl `@@YA` → 0).

### 3. Prova de que a camada fechou (medido)

```
[gs] swf: SettingsRepostitory=0x1003f050 MainConsoleObjects=0x011df1d0
[gs]   obj 0x1003f050: vtbl=0x00e76394 f+0xc=0x1003f0d0     <- objeto real
[gs]   obj 0x011df1d0: vtbl=0x10017740 f+0xc=0x00000000
[gs]   frontend 0x10a10cf0: vtbl=0x00d5a164 f+0xc=0x10a10f00 <- era NULL na r16
```

`??$?M ... is not a string` desapareceu do log. O nó da árvore é uma string válida
de 28 B (`size=19 res=31 ptr=0x71005370 "ActiveMethodConsole"`), e a chave que
chega é a string da DLL. O front end **avança**: passa a pedir
`menu/external/flashmenu/*.con` (8 arquivos que esta instalação não tem — por isso
`CANNOT OPEN` foi de 10 para 18; não é regressão) e cria 2 `D3DXCreateEffect`.

### 4. Instrumentos consertados nesta rodada (todos ficam)

* **`msvcp_str.c` sem `<stdlib.h>`**: `getenv`/`strtoul` eram declarações
  implícitas (`int`), então qualquer tool que guardasse o ponteiro do `getenv`
  passava um `0xffffffff....` para `strtoul` e **derrubava o boot com SIGSEGV em
  0xcd3995**. Era o motivo de `MSVDBG` "não funcionar". Corrigido; `MSVDBG=hhhhhhhh`
  agora funciona (validado com ret=0x00862072 → 394 chamadas).
* `MISSSHOW=<n>` (o cap de 5 relatórios de `[UNRESOLVED INDIRECT CALL]` era fixo).
  Com 20: os 5 nullobj da r16 são 20 chamadas em renddx9 (`0x701d8618..0x701d8654`),
  todas **antes** do módulo e sem relação com o /GS.
* `EBPGUARD=2` (ebp em HEAP, não só inteiro pequeno), `ESPTRACE=<lo>,<hi>`
  (eip/esp/ebp em toda chamada de import/indireta da faixa), `STRWATCH=<addr>`,
  e o relatório de /GS agora imprime o frame vivo, os handles da SwiffPlayer, os
  objetos criados e a cadeia host→guest (`guest_fn_from_host`).

### 5. Muro novo, medido: o /GS em 0x410a72 agora é corrupção de `ebp` na
`sub_0040f81b`, não mais o objeto NULL

O /GS continua em 0x410a72, mas o frame mudou: `ebp=0x1003eb70` (objeto de HEAP com
dois vtables, `0xd2b0fc`/`0xd2b0f4`) em vez do float `0x3f800000` da r16.

Cadeia de decodificação (a região é ofuscada com jump-into-instruction, então só
o corpo liftado vale): `0x4010a5 → 0x402744 → 0x401041 → 0x402626 → 0x401091 →
0x402359 → 0x401078 → 0x401d3f → 0x40f81b` = **`sub_0040f81b`** (1725 insns).
Prólogo liftado:

```
PUSH32(ebp); esp -= 0x70; ebp = esp-4;
eax = [0x1135bd0] ^ ebp;  [ebp+0x70] = eax;     // o cookie
PUSH32(0x4c); call sub_008adf27                 // __EH_prolog: ebp = &(slot do 0x4c)
```

Epílogo compartilhado (0x410a5a): `mov ecx,[ebp+0x70]; xor ecx,ebp;
call __security_check_cookie` → **o cookie só fecha se `ebp` for exatamente o
endereço do slot onde o 0x4c foi empilhado**. `add ebp,0x74; leave; ret`.

Medição (`EBPTRACE=0040f81b,00410a80`): `eip=0040fd5b ebp=05feee0c` e, logo depois,
`eip=0041027a ebp=1003eb70`. Entre os dois está `push 0x2c(%ebp); call 0x406eca`
(0x41026d/0x410270). `0x1003eb70` é um ponteiro de objeto — assinatura de
`pop ebp` lendo um argumento empilhado, exatamente o mecanismo da r16 mas com o
`this` em vez do float.

Já medido e descartado: `sub_00406eca` tem `ret $0x14` no binário (0x406f4d) e
`esp += 20` no lift; `ESPTRACE=004c5680,004c57f0` mostra as 6 chamadas internas do
método do front end (0x4c5724/0x4c5737/0x4c573e/SetCursor/0x4c5750/0x4c575c) todas
balanceadas dentro do frame `ebp=05feed88`.

Próximo passo óbvio: imprimir `esp`/`ebp` na saída de `sub_00406eca`
(recompilar `gen/all2/shard_0050.c` em `/tmp/bfhobj4/shard_0050.o`, é a única
forma de ver o frame dele) e comparar com o `esp` de entrada; em paralelo,
`BFHWP=05feee0c+0x2c` para saber se o valor empilhado é mesmo `0x1003eb70`.

### 6. Gate medido (r17 × r16)

```
/tmp/bfh-crt-r16 : 1659 linhas, nullobj=5, CANNOT OPEN=10, setctor=0, 5.520.201 imports, 0xc0000409
/tmp/bfh-crt     : 1682 linhas, nullobj=5, CANNOT OPEN=18, setctor=0, 5.537.157 imports, 0xc0000409
                   md5 5844e1307e98a056126232b5f6c067ec
                   SwiffPlayer: imports bound + Create("SettingsRepostitory")/("MainConsoleObjects")
                   devolvem objetos válidos, front end carrega o menu Flash
Regressões: CRTSTEST=1 PASS (0 failures); FILETEST=1 OK; linkholes 101/30 (igual)
```


---

## Rodada 18 — o /GS de 0x410a72 fechou: a causa era uma função **ausente do lift**,
alcançada só por vtable (`0x4ba644`, `ret 4`), cujo call o dispatcher engolia
deixando o argumento na pilha

### 1. Medição que matou o muro

Instrumentei `sub_00406eca` (recompilando só `gen/all2/shard_0050.c` em
`/tmp/bfhobj4/shard_0050.o`; macros `ECADBG`) para imprimir `esp`/`ebp` antes e
depois de **cada** call, e o mesmo em `sub_004c5728` (shard_0054) e
`sub_004c570c` (shard_0053). Resultado (2ª invocação, a que quebrava):

```
[eca] ENTER esp=05feed8c ebp=05feee0c ret=00410275        (frame correto)
[eca] call *004c570c  pre esp=05feed78 -> ret esp=05feed84   balanced
[eca] call *004c5728  pre esp=05feed80 -> ret esp=05feed80   <- sobra 4 bytes
[eca] tail            esp=05feed80 ebp=05feed88 delta=-4
```

Dentro de `sub_004c5728` (prológo `push esi; push edi`, base = entrada-8):

```
[c57] call *004b8e9b pre rel -12 -> ret rel -8    balanced (0 args)
[c57] call *004ba644 pre rel -16 -> ret rel -12   <- CALLEE NAO POE O ARGUMENTO
[c57] call *f00001f0 pre rel -20 -> ret rel -12   balanced
```

`0x004ba644` **não existe na lista de funções do lift** (não está em
`bfheroes.functions.txt`, não é alvo de nenhum `call` direto: só é alcançável
pelo slot `+0x7c` da vtable do objeto `[esi+0x10]`). Sem corpo liftado o
`dispatch_indirect` caía em `run_generated` (intérprete), falhava, e **engolia o
call** com `POP32(c->eip)` — mas o `ret 4` do callee não acontecia, então os 4
bytes do argumento ficavam na pilha. O `sub_00406eca` voltava com `esp-4` e o
epílogo (`pop esi; pop ebp; ret 0x14`) restaurava `esi`/`ebp` dos slots errados
→ `ebp` virava `0x1003eb70` (o `esi` do chamador, um objeto de heap) → cookie do
`__EH_prolog` não fechava em 0x410a72.

Descartado de vez: `ret $0x14` de `sub_00406eca`, layout de argumentos dele
(`a0=MR32(ebp+8)`, float em `+0xc`, double em `+0x10`, flag em `+0x18`) e a
colocação dos 20 bytes pelo chamador — tudo certo, medido.

### 2. Correção (duas funções liftadas à mão)

`tools/lift.py <exe> 0x4ba644` (202 insns, `ret 4`) e `0x4c6a03` (253 linhas,
`ret 4`, `call *0x4c(%edx)` em 0x4c6d24, também fora da lista) → corpos em
`shard_extra.c`; registro em `main.c` ao lado dos `_initterm` que a lista também
perdeu:

```c
{ extern void sub_004ba644(CPU*), sub_004c6a03(CPU*);
  g_dtab[0x004ba644u - DISPATCH_TEXT_BASE] = sub_004ba644;
  g_dtab[0x004c6a03u - DISPATCH_TEXT_BASE] = sub_004c6a03; }
```

Prova de que o corpo roda (e não é só um registro): o log passa a mostrar
`USER32!LoadCursorFromFileA (from 0x004ba6ba)` e `USER32!LoadImageA (from
0x004ba761)` — endereços dentro de `0x4ba644`. Delta de pilha medido depois da
correção: `tail delta=0` em todas as invocações, e **zero linha `[gs]`** na
rodada inteira.

### 3. Instrumento novo: o dispatcher agora denuncia o buraco

`dispatch.c`: quando o alvo de um call indireto está **dentro do .text** e não
resolve (fora da tabela, sem patch, fora dos módulos), imprime uma linha
`[missing] chamada indireta a 0x… (dentro do .text, FORA do lift) feita de 0x…`
(uma por endereço, máx. 16). Esse era o sinal que faltava: antes o único aviso
era um `[UNRESOLVED INDIRECT CALL]` no meio de outros 5 (cap `MISSSHOW=5`), e o
deslocamento de pilha aparecia longe, disfarçado de /GS.

Alvos `[missing]` que restam nesta rodada (todos com **0 argumento** empilhado,
logo balanceados hoje, mas buracos semânticos):
`0x949b5c` (de `0x948ec7`, rótulo no meio de função), `0x40100a` (thunk ILT
`jmp 0x401721`, de `0x6614e9`) e `0x00b00001` (de `0x700241ff`; na imagem é
padding `int3`, ponteiro-lixo vindo do módulo).

### 4. Muro novo (medido): o front end agora entra num laço e não sai

O processo **não morre mais** (`exit=124` = timeout, 100% de CPU, sem SIGSEGV e
sem /GS). Ele fica preso dentro do corpo inlineado do thunk `0x401078`
(`sub_00401078`), chamando em laço o helper de tempo `sub_00859161`
(`QPC` em 0x858f3b → `(now - [0x11df2a8]) / [0x11df298]`) e, na fase anterior,
o parser de string do MSVCP90 (`??0basic_istringstream` ~19.000×/25 s,
`getline`, `?find`, `?substr`, `?erase`, `_stricmp` 31k, `CreateFileW` 406,
`MultiByteToWideChar` 812). Durante o laço: **nenhum I/O** (`rchar` congelado em
28 MB, 0 fds abertos em `/proc/PID/fd`), `[missing]` já emitidos, nenhuma linha
nova de `[hle]`/`[file]` — ou seja, é CPU pura em memória, não leitura de disco.

Últimas linhas do log (a fronteira exata): `srand` (0x70215065),
`MemoryDll!?nextVisualFrame` (0x410a02), `USER32!LoadCursorFromFileA`
(0x4ba6ba), `USER32!LoadImageA` (0x4ba761) — os dois últimos vêm da função que
acabou de ser liftada, então o laço começa logo depois de o menu Flash pedir
cursor/imagem.

### 5. Gate medido (r18 × r17)

```
/tmp/bfh-crt-r17 : 1682 linhas, nullobj=5, CANNOT OPEN=18 (15 únicos), setctor=0,
                   5.537.157 imports, exit 0 com 0xc0000409 (/GS 0x410a72)
                   md5 5844e1307e98a056126232b5f6c067ec
/tmp/bfh-crt     : 1556 linhas, nullobj=5, CANNOT OPEN=26 (19 únicos), setctor=0,
                   [missing]=3, [gs]=0, [ebpguard]=0 no run limpo,
                   exit 124 (timeout: laço, sem crash)
                   md5 7f76b389f7a00a68cd355d16cfa01139
Regressões: CRTSTEST=1 PASS (0 failures); FILETEST=1 OK (1 open + 1 falha esperada);
            linkholes 101/30 (igual à r17)
```

`CANNOT OPEN` 18→26 é progresso, não regressão: são os próximos `.con` pedidos
pelo menu (`C:\NFSU2\Battlefield Heroes\{Audio,General,Global,Miscellaneous}.con`);
`Global.con` existe em `mods/bfheroes/Global.con`, os outros três não existem em
lugar nenhum desta instalação (nem nos `.zip` de `Common/`/`mods/bfheroes/`).

`EBPGUARD=2` ainda acusa `ebp` em heap seis vezes **dentro de renddx9**
(`0x70049c22/0x70049c4e`) — usando `ebp` como registrador geral num laço sobre
objetos (`0x1021cd3c`, `0x1021cd58`, +0x1c). Não é corrupção: o /GS não dispara
mais e essas leituras são a função do renderer andando a lista.

---

## Rodada 19 — o "laço" **não** é busca em string: é o frame loop do front end, e o muro é que **nenhum frame é apresentado**

Binário do gate: `/tmp/bfh-crt` (md5 `f0df7fb1b2d609c6e6d6acd95fb74336`), cópia em
`/tmp/bfh-crt-r19`. Regressões: `CRTSTEST=1` **PASS (0 failures)**, `FILETEST=1`
**1 opens, 1 failed**. Gate: 1556 linhas, nullobj=5, CANNOT OPEN=26 (19 únicos),
setctor=0, `[missing]=3`, `[gs]=0`, 0 SIGSEGV, exit 124 — **igual à r18** (o gate
não mudou; o que mudou é o diagnóstico).

### 1. O laço é o pacer de frames (refutada a hipótese do `find/erase`)

`shard_0010.c` recompilado com `-g` (só ele) e `gdb -p` em 3 amostras: as três param
em `shard_0010.c:393`, dentro do bloco `L_0040facd`, chamando `[[0x11df2c0]+0x18]`
= `sub_00859161` (QPC → segundos em double). O bloco 0x40facd é:

```
call getSeconds()            ; [[0x11df2c0]+0x18] = 0x859161
[ebp+0x34] = ST(0)
fcom  [ebp+0x24]             ; alvo do frame
jne/je → loop                 ; enquanto (alvo < agora) gira
```

Medido no frame: `[ebp+0x24] - [ebp+0x34] ≈ 0,0077 s` com `[ebp+0x3c] = 0,009998`
→ o alvo é **agora + ~10 ms**: é o limitador de frames do próprio jogo, girando em
QPC puro (o guest não usa `Sleep`). Não há parser MSVCP no laço — os
`istringstream/getline/_stricmp` do log do card vêm do **corpo do frame** (parsing
do menu/con), não de um `while (find(...)) erase(...)`.

### 2. O muro real (medido): BeginScene+Clear 100×/s, **EndScene 2 e Present 0**

`COMTRACE=1` em 20 s: `Clear` 1914, `BeginScene` 1911, `EndScene` **2**,
`Present` **0** (device). Instrumento novo `COMWHO=1` (uma linha por par
método×call site) mostra os únicos sites: `BeginScene` 0x7001e4ce, `Clear`
0x7001e3af, e `EndScene` 0x7001e273 / `Present` 0x7001e2fe **só no boot**.

Pilha (gdb) do `Clear`: `sub_00401078:1555 → sub_00406eca → sub_004c5728
(Update da cena) → [0x10a11630]->+0xd8 = 0x7018bf35 → sub_70004e35 (BeginFrame)`.
O objeto do renderer (`[0x7043d060]` = 0x10218860, vtbl `0x702ea0ec`) fica com
**`[+0x100] = 1`** ("cena aberta") e `[+0x101] = 1`: todo frame re-entra no caminho
"já aberto" de `sub_70004e35` e só re-begin+clear. Nada fecha a cena.

Detalhe que engana: `sub_70004e35` termina com `ret 0x18` (24 B) mas empilha 7
argumentos (28 B) — não é leak: os 24 B são os argumentos **próprios** dela; os 7
do `Clear` são consumidos por `com_call` (`nargs=7`).

### 3. Por que a cena nunca fecha: a escolha de caminho em `sub_00401078`

Desmontado do exe (0x40ffa7..0x4100c7), o frame escolhe entre dois "render":

```
40ffa7: call sub_004068b2          ; = ([0x115cdc8] != 0)
40ffae: test al,al ; jne 0x4100a0  ; cena viva -> caminho B
40ffb6: cmp BYTE [esi+0x86], al    ; al == 1 aqui (test não altera AL!)
40ffbc: je  0x4100a0               ; [esi+0x86] == 1 -> caminho B
40ffc2: cmp [0x116e390],0 ; je 0x41005d   ; caminho A (EndFrame)
...
41005d/41007f: call [[esi+0x18]]->+0x1c   ; = sub_00472c98 -> sub_70006fb4 -> 0x700035a3 EndFrame
4100b0/4100bc: call [[esi+0x18]]->+0x18   ; = sub_00472c23 -> renderer(vtbl+0x24)=0x70003d19 (Tick)
```

Medido no runtime: `[0x115cdc8] = 0x10a10f80` (objeto de cena vivo, vtbl `0x00d5a164`,
que tem `sub_004c5728` no slot +0x28), `[esi+0x86] = 1` (o ctor `sub_0040ad60` seta
`+0x84..+0x88` = 1,0,1,0,1 e nada o muda depois — `BFHWP` em `obj+0x84` só registrou a
escrita do ctor), `[0x116e390] = 0`.

Com os três valores acima, **todo frame** cai no caminho B. Trace de blocos novo
(`BLKTRACE`, abaixo): 529 frames, `0x40ffb6` 529×, `0x40ffc2` **1×** (o boot),
`0x4100b0` 528× (caminho B), `0x41005d` **1×** (o boot). Ou seja: o EndFrame+Present
do renddx9 só roda no boot. Forçar o branch (`FORCE_ENDFRAME=1`, patch local já
removido) não chega ao EndFrame porque `[esi+0x86] == 1` manda de volta para 0x4100a0.

### 4. O menu Flash também não desenha nada

`COMTRACEALL=1` em 15 s: `DrawPrimitive` 1×, `DrawPrimitiveUP` 1× — ambos do caminho
de screenshot do boot. **Zero geometria por frame**: o render do SwiffPlayer
(`0x70504764`, chamado de `sub_004c5728` site 0x4c575c) roda e não emite draw.
Última atividade de arquivo antes do laço: `SwiffPlayer.dll` initDll + os
`menu\external\flashmenu\{credits,menuTeams,weaponStats,gameModes}.con` todos
CANNOT OPEN (não existem no disco nem nos `.zip`); `mainMenu_west.dfm` existe
(1,1 MB) mas nenhum `[file]`/openat o abre depois disso.

### 5. Instrumentos novos (env-gated, ficam no runtime)

* `COMWHO=1` (com.c): uma linha por par (método, call site) para
  `BeginScene/Clear/EndScene/Present` — responde "quem começa uma cena que nunca
  termina" sem gdb.
* `COMTRACEALL=1` (com.c): trace de **todos** os métodos COM (inclui `Draw*`, que o
  `COMTRACE` filtra) com call site, até 30 000 linhas.
* `BLKTRACE=<n>` / `BLKUNIQ=1` + `bfh_blk(0x…)` no shard (debug.c): marca os labels
  de bloco de uma função liftada (o lift é C em linha reta; é a única forma de ver
  por onde o guest passou). `bfh_p2(tag, valor)` imprime um valor no ponto marcado
  (máx. 4 por tag). O bloco do pacer (0x40facd) é ignorado no `bfh_blk` porque gira
  milhões de vezes por segundo.

### 6. Próximo passo (o que falta para fechar o gate)

O caminho B (menu) chama `[[esi+0x18]]->+0x18 = sub_00472c23`, que só faz
`renderer+Tick` (0x70003d19). Quem chama `renderer+0xd8` (EndFrame 0x700035a3) e
`renderer+0xdc` (Present 0x70003738) é a cadeia do **caminho A**
(`sub_00472c98 → sub_70006fb4`). Decidir, na próxima rodada, se o caminho B deveria
terminar o frame por outro objeto (o `[esi+0x18]` é o `BF2Render`, vtbl 0x00d45718,
`+0xc = 0xfffffffe`, `+0x10 = renderer`) ou se o `[0x115cdc8]`/`[esi+0x86]` está
adiantado — e instrumentar `0x700035a3`/`0x70003738` para provar a ausência.

---

## Rodada 20 — o frame não fecha porque `D3DXCreateLine` não existe: ele mata o `esi` do init do renderer e o filme do menu nunca carrega

Binário do gate: `/tmp/bfh-crt` (md5 `2ac7d1b349d0223ae122865fbce7183f`, cópia
`/tmp/bfh-crt-r20`; diferença em relação à r19 = só os dois instrumentos novos de
`debug.c`). Regressões: `CRTSTEST=1` **PASS (0 failures)**, `FILETEST=1`
**1 opens, 1 failed**. Gate: 1556 linhas, nullobj=5, CANNOT OPEN=26, setctor=0,
`[missing]=3`, `[gs]=0`, 0 SIGSEGV, exit 124 — **igual à r19**. Shards
compartilhados restaurados e recompilados (`gen/all2/shard_0010.c` md5
`d2457f6388efbc8b42ff19f0c91ecee8`, intocado).

### 1. Correção do diagnóstico da r19 (o caminho não era "A ou B")

O asm em `0x40ffa7..0x40ffbc` foi lido errado na r19: em `0x40ffb6`
`cmp BYTE [esi+0x86], al` o **AL é 0**, não 1 (só se chega ali quando
`test al,al; jne` **não** foi tomado, e `test` não altera AL). Ou seja o teste é
`[esi+0x86] != 0` para *entrar* no render, e `jne 0x4100a0` em `0x40ffb0`
**pula o render quando `[0x115cdc8] != 0`** — a leitura anterior ("cena viva →
caminho B") estava invertida.

Além disso `0x41005d` (render de verdade) e `0x4100a0` (fallback `vtbl+0x18` =
Tick) **rodam no mesmo frame**: `0x4100a0..0x4100bc` é o "else" (`[ebp+0x4b] == 0`,
setado em `0x40ff7d` e só virando 1 se o render rodou) e o fluxo continua em
`0x4100bf` até `0x410223`/`0x410270`, onde o frame **chama `sub_00406eca` todo
frame**. Medido: `0x406eca` entra ~1×/frame (100 Hz) e `sub_004c5728` (begin)
também; o que falta é só o **fim** do frame.

### 2. Prova da ausência de EndFrame/Present (item 1 do card)

`bfh_cnt` na entrada das duas funções do device (`vtbl 0x702ea0ec`):

```
device vtbl +0xd4 = 0x70004e35  BeginFrame  (BeginScene+Clear, [+0x100]=1)
device vtbl +0xd8 = 0x700035a3  EndFrame    (EndScene, [+0x100]=0)   -> 1 hit no run inteiro
device vtbl +0xdc = 0x70003738  Present                              -> 1 hit no run inteiro
```

Os dois hits são o boot (coerente com `EndScene` 2 / `Present` 0 do `COMTRACE`
da r19). Em 20 s com ~2000 frames: **EndFrame 1, Present 1**.

### 3. O caminho A completo, medido (item 2 do card)

```
frame sub_00401078 (0x410270)
  -> sub_00406eca(esi, t, t, 1)
       [0x115cdc8] = MainMenuLogic, vtbl 0x00d5a164
       +0x28 = 0x4c570c   update
       +0x2c = 0x4c5728   beginRender:
                 [this+0x14] (renderer 0x10a11630, vtbl 0x70387094) +0xd8 = 0x7018bf35
                   -> [0x7043d060] (device 0x10218860) +0xd4 = 0x70004e35  ... retorna 1
                 [this+0xc] (player 0x10a11190, vtbl 0x705eb6c4) +0x2c = 0x70504764
                   = `return [this+0x14] != 0`  ... **retorna 0**
       +0x30 = 0x4c576d   forward -> [this+0xc]->+0x28
       +0x34 = 0x4c5775   endRender:
                 [this+0x14] +0xdc = 0x7018a523 -> device +0xd8 (EndFrame) e +0xdc (Present)
```

`0x4c5728` só devolve 1 se **`player+0x14 != 0`** (o root sprite do filme
SwiffPlayer). Medido: `player+0x14 = 0` **para sempre**, `0x4c5728` devolve 0 em
100 % dos frames (probe 0x9007 nunca apareceu, 0x9008 sim) e `0x406eca` sai por
`0x406f3a` sem chamar `+0x30`/`+0x34`.

**Resposta à pergunta do card:** no jogo original quem apresenta o frame do menu
é o **mesmo** `sub_00406eca` (não há um segundo apresentador); ele só apresenta
se o SwiffPlayer tiver um filme carregado. O port não tem um método errado no
`BF2Render` — tem um **filme que nunca é carregado**.

### 4. Por que o filme nunca carrega: `D3DXCreateLine` não existe e o `esi` morre

`MainMenuLogic::init` = slot `+0x14` da vtbl `0x00d5a164` = `0x4c51ac`; roda
**1×** (`bfh_cnt` 0x9200 = `0x10a10f80`) e cria os três sub-objetos:
`+0xc` = player `0x10a11190`, `+0x10` = `0x1004a860`, `+0x14` = renderer
`0x10a11630` (todos vivos, medidos). No fim do init:

```
0x4c5457  call [[esi+0x14]]->+0x10        ; renderer init = 0x7018b1e9
0x4c5462  call [[esi+0xc]]->+0x30         ; player->setRender([esi+0x14])
0x4c5467  call [[esi+0xc]]->+0x20("mainMenu_west.dfm")
```

Medido nesse ponto: **`[esi+0xc] = 0`** (probe 0x9202) e o `LoadMovie` do
SwiffPlayer (`0x70504d13`) **nunca é entrado** (nenhum probe 0xa1xx). O `esi` foi
destruído pelo call anterior: em `0x4c5457`, `[esi+0x14]->+0x10 = 0x7018b1e9`
(o "init do renderer" do RendDX9, vtbl `0x70387094` +0x10) — `esi = 0x10a10f80`
antes, **`esi = 0` depois** (probes 0x9209/0x920a).

Dentro de `0x7018b1e9` o `esi` é callee-saved e deveria voltar pelo epílogo SEH
(`0x702161c9`, `pop ecx / pop edi / pop edi / pop esi / pop ebx`). Ele volta do
slot errado porque o `esp` **chega 0x10 abaixo** do esperado (`0x05feeafc` em vez
de `0x05feeb0c`). O vazamento é exatamente 8+8 bytes, nos dois calls de dois
argumentos a **endereços que não são código**:

```
0x7018b631  D3DXCreateLine(device, &renderer+0x5c)   ; thunk 0x70216ff4 = jmp [0x7046c1ac]
0x7018b63b  call [[renderer+0x5c]]->+0x34   alvo = 0x10a0e920 (heap, não código)
0x7018b645  call [[renderer+0x5c]]->+0x3c   alvo = 0x00000000
```

`d3dx9_29!D3DXCreateLine` é **UNIMPLEMENTED** no HLE (`[hle] UNIMPLEMENTED
d3dx9_29.dll!D3DXCreateLine (first call, from 0x701fe993, frame 0)`), então o
out-pointer `renderer+0x5c` fica com lixo, o jogo chama a "vtable" do lixo, o
dispatcher engole os calls (só `POP32` do retorno; os 2 argumentos de cada um
ficam na pilha) e o epílogo SEH restaura `esi/edi/ebx` dos slots deslocados.

### 5. Cadeia causal completa (o muro do card em uma linha)

`D3DXCreateLine` ausente → 2 calls em vtable de lixo → +0x10 de esp → epílogo SEH
com `esi = 0` → `player->LoadMovie("mainMenu_west.dfm")` com `ecx = 0` (nunca
entra) → `player+0x14 = 0` → `0x4c5728` devolve 0 → `0x4c5775`/EndFrame/Present
nunca chamados → BeginScene+Clear 100×/s sem EndScene → menu preto, zero
geometria (DrawPrimitive 1×, do screenshot do boot).

Hipótese do item 3 do card (`.con`/`.dfm` faltando) **refutada como causa**: o
`.dfm` nem chega a ser pedido.

### 6. Próximo passo (card seguinte)

Implementar `d3dx9_29!D3DXCreateLine` (2 args; `HRESULT D3DXCreateLine(pDevice,
ppLine)`) devolvendo S_OK + objeto ID3DXLine com vtable de métodos HLE
(`0xE003xxxx`, como os outros objetos D3DX) — e o mesmo para os vizinhos que o
renderer init usa (`D3DXCreateFontA`, `D3DXCreateTexture`, …) se aparecerem.
Critério de aceite medido: `bfh_cnt` 0xa207 (`esi` depois de `0x7018b1e9`) =
`0x10a10f80`; 0xa100/0xa101 entram (LoadMovie); `player+0x14 != 0`; `0x4c5728`
devolve 1; EndFrame/Present passam de 1 hit; DrawPrimitive por frame > 0.

### 7. Instrumentos novos (env-gated, ficam no runtime)

* `BFHCNT=1` + `bfh_cnt(tag, valor)` (debug.c): contador por tag (512 tags),
  imprime as 3 primeiras ocorrências e um censo a cada 1000 — é o que prova
  "1 de 2000 frames" sem afogar o log. Custo zero sem a variável.
* `BFHSEQ=1` + `bfh_seq(valor)`: traço ordenado (contador global) para inserir
  em função liftada de linha reta e ler a sequência de `esp`/alvo de call de
  volta — foi assim que o vazamento de 0x10 foi localizado.

---

## Rodada 21 — `D3DXCreateLine` implementado: o `esi` do `MainMenuLogic::init` volta intacto e o `LoadMovie` entra

Card `t_7a51dd2a`. Anexo com todas as medidas: `R21_EVIDENCIA.md`. Binário do gate:
`/tmp/bfh-crt` (md5 `439c9754f813f58827323bf5f1ca55df`); a r20 fica em
`/tmp/bfh-crt-r20` (md5 `2ac7d1b349d0223ae122865fbce7183f`).

### 1. O que foi feito

`d3dx9_29.dll!D3DXCreateLine` deixou de ser UNIMPLEMENTED e passou a devolver um
`ID3DXLine` real do runtime:

* `d3d9_tables.h` — `M_D3DXLINE`: **20 slots lidos da própria DLL** (D3DXCreateLine
  = RVA `0x2a4d9`, ctor `0x435801` grava a tabela em RVA `0x1890`): QI/AddRef/Release,
  GetDevice `0x0c`, Begin `0x10`, Draw `0x14`, DrawTransform `0x18`, SetPattern
  `0x1c`, GetPattern `0x20`, SetPatternScale `0x24`, GetPatternScale `0x28`,
  **SetWidth `0x2c`**, GetWidth `0x30`, **SetAntialias `0x34`**, GetAntialias `0x38`,
  **SetGLLines `0x3c`**, GetGLLines `0x40`, OnLostDevice `0x44`, OnResetDevice
  `0x48`, helper privado `0x4c` (`ret 4`).
* `com.c` — `IF_D3DXLINE` (append no fim do enum, índices existentes preservados),
  `com_d3dxline_new(dev)` (objeto de `0x60` bytes como o real: `+8` device,
  `+0x2c` width, `+0x30` antialias, `+0x34` GL lines, `+0x3c` lost flag;
  `CF_DEVICE` para um Release perdido nunca liberar por baixo do renderer) e
  `line_call()` despachando por slot (slots de desenho são no-op aceitos).
* `win32.c` — handler `D3DXCreateLine(pDevice, ppLine)`: `0x8876086c` se dev/pp
  nulos, senão S_OK com o objeto no out-pointer (`nargs` 2 já estava no `fix[]`).

Nada foi tocado no call site (`0x7018b631/0x7018b63b/0x7018b645`) nem no epílogo
`__SEH_epilog4` (`0x702161c9`): o `esp` volta balanceado sozinho porque o callee
HLE agora popa os 2 argumentos como o `ret 8` real.

### 2. Medido (probes `bfh_cnt` nos shards, removidos no fecho)

| ponto | r20 | r21 |
|---|---|---|
| `0xa207` `esi` depois de `sub_7018b1e9` (`0x4c5457`) | **`0`** | **`10a10f80`** |
| `0xa20c` `[renderer+0x5c]` | lixo de heap | `30008030` (vtbl `30002280`) |
| `0xa20a` `[esi+0xc]` (player) no `0x4c5467` | `0` | `10a11190` |
| `0xa100` `Player->LoadMovie` `0x70504d13` | nunca entra | entra, arg `00d59bf8` |
| `0xa101` 4 primeiros bytes do nome | — | `6e69616d` = `"main"` |

COMTRACE dos dois calls que antes iam para heap:

```
[COM] ID3DXLine::SetAntialias                 (2 arg) -> 0x00000000
[COM] ID3DXLine::SetGLLines                   (2 arg) -> 0x00000000
```

Ou seja: o `esi` do `MainMenuLogic::init` **não é mais zerado** e o
`LoadMovie("mainMenu_west.dfm")` **entra**. O `.dfm` é lido do disco
(`READLOG=1`: duas leituras de 512 KB).

### 3. Gate (binário desta rodada, `DSET=1`, `timeout 120`)

1749 linhas, **nullobj=5**, **CANNOT OPEN=26**, **setctor=0**, **`[missing]=3`**,
**`[gs]=0`**, **0 SIGSEGV**, exit 124 — as contagens da r20 (1556 linhas, 5, 26, 0,
3) se mantêm e o run vai **mais longe** (chega ao parser do filme do menu).
`CRTSTEST=1` = **PASS (0 failures)**; `FILETEST=1` = **1 opens, 1 failed (OK)**.
Shards usados restaurados de `/tmp/orig_shards/` e recompilados;
`gen/all2/shard_0010.c` continua md5 `d2457f6388efbc8b42ff19f0c91ecee8`.
`D3DXCreateLine` não aparece mais como UNIMPLEMENTED.

### 4. O muro seguinte (não é deslocamento de frame; card próprio)

`0x4c5728` (beginRender) e o retorno do `LoadMovie` **nunca acontecem**: os 40 s
terminam dentro de `sub_70504d13`, e EndFrame/Present continuam em **1 hit**.
4/4 amostras de gdb no mesmo caminho:

```
sub_705960a5 <- sub_705950e3 <- sub_70595337 <- sub_70574bb4 <- sub_7057c019
             <- sub_70576144 <- sub_70504d13 (LoadMovie) <- sub_004c51ac (MainMenuLogic::init)
```

Depois de cada leitura de 512 KB do `.dfm` o heap guest pede `0x04000008` (64 MB+8)
— 3 vezes — e depois `0x07000008` (112 MB), até `arena exhausted at 0x2ec78f90
(+67108872)`. Os dois helpers de "vector grow" (`sub_7057652b` e `sub_7057977b`,
idênticos) pedem `2*count` quando `count*3 > cap*2+2`: o buffer já tem 32 MB de um
arquivo de 1.135.645 bytes. `W32LOG=1` (20 s) mostra que o laço é de **strings**:
615.458 `basic_string::append(size_type,char)`, 231.505 `_stricmp`, 835.430
`memcpy`, 177.655 dtors de `basic_string`. Próximo card: comprimento lido do
container/stream (o `.dfm` começa `4d fa a3 0a 16 f9 e1 0d`, não é `FWS`/`CWS`) ou
`n` corrompido no append — o guard de 1 MB do `msvcp_str.c` impede o runtime de ser
a origem do bloco de 32 MB, mas não impede o laço.

### 5. Ainda UNIMPLEMENTED na vizinhança (não bloqueia frame hoje)

`D3DXCreateFontA` (`0x70209c5e`, cache de fontes do renderer, `nargs` 12 já
correto → frame balanceado; o out-pointer fica sem escrever) e
`D3DXLoadSurfaceFromSurface` (`0x7011c9b5`). Nenhum `[missing]`/`[gs]` novo vem
deles neste caminho; viram card quando a UI pedir fonte de verdade.

---

## Rodada 23 (card `t_cd2ae44f`, anexo `R23_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `58a2d99123f85f487a592a0851427c97`
(a r22 fica em `/tmp/bfh-crt-r22`, `707e07bc…`).

**Fechado:** `[missing]` volta a **3** (baseline da r21) e nenhum com caller fora
de `.text`; `LoadMovie` (`0x70504d13`) **retorna** (`al=1`) e `player+0x14 =
0x11469a10 ≠ 0`; `0x4c5728` (beginRender) **devolve 1**; `EndFrame` **2145 hits**
e `Present` **2669 frames**; a SwiffPlayer **não é mais desmontada**
(`DllMain(PROCESS_DETACH)` sumiu) e o menu apresenta frames. Gate: 1776 linhas,
nullobj=5, setctor=0, `[gs]=0`, 0 SIGSEGV, `BIG alloc`=0, CANNOT OPEN=50,
`CRTSTEST` PASS, `FILETEST` OK.

**Duas causas, ambas de *geração* do lift (nenhum `.c` gerado foi tocado):**

1. `gen/all2/shard_0010.c` foi gerado **sem `JTSWITCH=1`**: o switch de MSVC em
   `0x41035d`/`0x41036c` (`jmp dword [eax*4+0x410a77]`, 24 entradas) virou
   `DISPATCH_TAIL`, e os 24 alvos (52 blocos) não existiam nem como blocos da
   função nem como funções em `g_dtab`. O evento do case 6 (`0x4103b2`) morria no
   dispatcher — era isso que a r22 via como "call indireto feito de 0xa8fd75cc"
   (num tail dispatch não há retorno na pilha; a mensagem agora diz isso).
   Conserto: `sub_00401078_full.c` = a MESMA função liftada com `JTSWITCH=1`
   (diff: só os 52 blocos novos; os 160 antigos byte-idênticos) e
   `build_f3d.sh` renomeia o símbolo do shard (`objcopy --redefine-sym …
   sub_00401078_partial`) para os call-sites diretos e a `fntab` resolverem no
   corpo completo.
2. `bfheroes.exe` **não tem `.reloc`** → `out/relocs.txt` é vazio → o `genall`
   nunca vê os ponteiros de vtable de `.rdata`/`.data`, e **toda função alcançada
   só por vtable** fica fora do lift (0x4ba644 na r17, 0x4b8dfc agora). Conserto
   sistemático: `MISSFILE=<arquivo>` dá a lista inteira numa rodada,
   `tools/lift_missing.py` + `missing_targets.txt` geram `sub_missing.c` e
   `missing_install()` registra cada corpo em `g_dtab`.

**Muro seguinte (medido, fora deste card):** o filme renderiza por frame
(`0x705054a2` 2144×) mas não submete geometria (`Draw* calls: 2` no run todo).
Candidatos medidos: `MSVCR90!qsort` UNIMPLEMENTED (de `0x7059baf3`, dentro do
LoadMovie), `MemoryDll!?nextVisualFrame@…` 1×/frame e
`d3dx9_29!D3DXMatrixMultiply` (de `0x7018ae1d`).

---

## Rodada 24 (card `t_95e3ff80`, anexo `R24_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `02158dffbbeba71f405ee29ad285d68b`
(a r23 `58a2d991…` foi sobrescrita pelo build desta rodada).

**Fechado:** `d3dx9_29!D3DXMatrixMultiply` (mais `Identity/Transpose/Translation/
Scaling/RotationX/Y/Z/PerspectiveFovLH/PerspectiveLH/OrthoLH/OrthoOffCenterLH/
LookAtLH/Inverse`), `MSVCR90!qsort`/`qsort_s` (comparador é **código guest** via
`call_guest`, que preserva o `*CPU` inteiro — 96 elementos / 346 comparações), e
`D3DXGetImageInfoFromFileInMemory` passou a aceitar **PNG** (os 484 `.png` do
FlashMenu) e **JPEG**, com o guard corrigido para exigir só o *header* commitado
(o DDS de 1 MB do minimapa vinha do VFS com a última página ausente). Nenhum
`UNIMPLEMENTED` novo: 45 nomes únicos (r23: 48). Gate: 1677 linhas, SIGSEGV 0,
`[nullobj]` 5, exit 124.

**Extra na mesma rodada:** com o info correto o renderer passou a pedir a textura
(call site `0x701e4b90`) e `d3dx9_29!D3DXCreateTextureFromFileInMemory` também não
existia (devolvia `S_OK` com `*ppTexture` intocado). Implementado via
`com_d3dxtex_from_mem()` (mesmo `IF_TEX` do `CreateTexture`); **38 texturas do
menu criadas** no run, incluindo a `1024x768` do frontend. PNG/JPG/TGA ficam com
a geometria certa e `(pixels not decoded)` explícito no log — não há upload
fingido.

**Resposta à hipótese do card:** `SetTexture`/`BeginPass`/`DrawPrimitive`
continuam **0** (só as duas chamadas de boot). Matriz e textura agora existem, mas
o frontend não submete geometria: o muro seguinte não é D3DX e sim o avanço do
filme — `MemoryDll!?nextVisualFrame@…` é stub (1×/frame) e, no mesmo caminho da
SwiffPlayer, seguem UNIMPLEMENTED `_vsnprintf`, `mbstowcs`, `ldiv`,
`_localtime64`, `?push_back@?$basic_string@G…` e `?resize@?$basic_string@G…`.

---

## Rodada 25 (card `t_24a83793`, anexo `R25_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `e1763d4283dab7ee9c0aa8f890dca1cc`
(a r24 fica em `/tmp/bfh-crt-r24`, `02158dff…`).

**`nextVisualFrame` respondido por leitura, não por invenção:** na `MemoryDll.dll` real a
export é thunk para `0x100029e2`, e o corpo é **`ret`** (idem `nextPhysicFrame`, no byte
seguinte). O rastreador de memória foi compilado fora na release: o stub do HLE é fiel e
nada deve ser inventado ali.

**Fechado (12 nomes):** `MSVCR90!_vsnprintf`/`_snprintf`/`sprintf`/`vsprintf`/`_gcvt`/
`mbstowcs`/`ldiv`/`_localtime64`, `MSVCP90!?push_back@?$basic_string@GU…` /
`?resize@?$basic_string@GU…` / `?compare@…QBEHIIPBDI@Z` / `??0?$basic_string@D…QAE@PBDI@Z`.
Formatador único em `win32_ext.c` (`gp_format`: flags/width/precision, `h/hh/l/ll/I64`,
todas as conversões usadas + `double`/`__int64` em dois slots do `va_list` guest).
`mbstowcs` = locale "C" do Windows (1 byte → 1 wchar com o mesmo valor, **não** UTF-8);
`ldiv` devolve `div_t` em EAX:EDX; `_localtime64`/`_gmtime64` preenchem `struct tm` de 9
ints na memória guest.

**Prova (`CRTSELFTEST=1`, novo self-test no padrão do `CRTSTEST=1`):** 14 asserções, todas
`OK` — `_vsnprintf` formatando 6 conversões (ret 45), truncamento → `-1` com prefixo
NUL-terminado, `sprintf("%d")`, `_snprintf("instance%d")`, `_gcvt` (3.14159 e 9),
`mbstowcs` (6 chars, `0xB5` preservado, NUL) e `count` curto → `-1`, `ldiv 17/5` (3 e 2),
`_gmtime64 t=0` → 1970-01-01, `_localtime64` → 1969-12-31 21:00 (fuso local), wstring
`push_back` ×8 (inline→heap, `_Myres` 7→15, texto preservado) e `resize(12)`/`resize(3)`.

**No jogo:** o texto do filme passou a existir — `[vsprintf] "Meme: Loading: Menu/InGame"`,
`[_snprintf] "instance1"/"instance2"`, `[_gcvt] 9…1`, `[compare] ""[0+0] vs ""[0]`.
Sem isso o buffer ficava intocado e o texto saía vazio.

**Muro seguinte (medido):** com texto real o menu passa a pedir **fonte**
(`Fonts/westCounter_22.dif`, 16686 bytes) e o run termina ali:
`??0strstreambuf@std@@QAE@PBDH@Z` (0x7014ad0d), `??1strstreambuf@…` (0x7014ad43),
`?_Ios_base_dtor@ios_base@std@@…` (0x7014ad79) — o wrapper "memory stream" do RendDX9
(`strstreambuf(char*,int)` + `basic_istream` + `??5`/`?get@`/`?tellg@`) não existe no HLE
— e depois `[msvcp] ??$?M right operand 0x0000000c` (spin de `std::map`). `D3DXCreateFontA`
(0x70209c5e) também segue UNIMPLEMENTED.

**Gate:** exit 124, 1610 linhas, SIGSEGV 0, `[nullobj]` 5, `[missing]` 3, CANNOT OPEN 42,
36 nomes UNIMPLEMENTED (r24: 45). `SetTexture` continua **0** e `Draw*` com as 2 chamadas
de boot: o run agora **entra** no caminho de fonte e para nele, por isso carrega 9 texturas
(r24: 38) — é ramo novo, não perda de capacidade. Próximo card: parser do `.dif` +
`D3DXCreateFontA`; e, separado, a submissão de geometria do filme.

---

## Rodada 26 (card `t_72b2f2fc`, anexo `R26_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `8eb6196ac12741140fc7d932af0a63dc`
(a r25 fica em `e1763d4283dab7ee9c0aa8f890dca1cc`).

**O parser `.dif` existe e lê o arquivo de verdade.** O `RendDX9` monta um
memory stream próprio (`0x1014aca6`): `[obj]` = vbtable `0x1037c240`,
`[obj+8]` = `strstreambuf(char*,int)` (IAT `0x1046bd38`), `[obj]` =
`basic_istream(streambuf*,bool)` (IAT `0x1046bd3c`), e lê com
`>>string`/`>>uint`/`>>int`/`>>float`/`>>char`+`putback`+`getline`/`tellg`,
testando o byte de iostate em `obj + [obj+4] + 8` (o mesmo espelho do
`ss_state_bit`). Implementado em `msvcp_str.c` como uma **segunda tabela
lateral** (`g_ms`): `strstreambuf` guarda `{data,size}` do buffer do guest e o
`basic_istream` guarda `{pos}`, com *lazy binding* (o guest constrói o istream
antes do streambuf). Streams que não estão nessa tabela continuam no caminho
antigo do `stringstream` — o parser de `.con` não foi tocado.

**Semântica do MSVC, não inventada:** extração formatada pula espaço; `>>string`
para no espaço e não o consome; `>>numérico` avança pelo `end` do
`strtod/strtoll`; `getline(char*,n)` guarda tudo antes do `\n` e descarta só o
`\n` (o `\r` de CRLF fica); `?get@` **não** formata e `operator>>(char&)`
**formata** — essa diferença era exatamente o muro: `>>uint(2)` → `>>char` →
`putback` → `getline` só devolve "Century Gothic" se o `>>char` pular o `\r\n`.

**Prova (`CRTSELFTEST=1`, novo `ms_stream_selftest`, 21 asserções, 0 falhas):**
remonta o grafo do wrapper sobre um `.dif`-shaped e chama os mesmos handlers:
`"header"`, `2`, `'C'`, `getline "Century Gothic\r"`, `512×512`, `27`,
`"glyphs"`, `328`, o registro `32 -5 0.125 15 18 0 -4 -2 -6`, `tellg` no fim,
`putback+get`, o bit de eof (`iostate byte 0x01`) e os dtors.

**No jogo** (`gate_r26.log`): `[compare] "header"[0+6] vs "header"[6] -> 0` e
`"glyphs" vs "glyphs" -> 0` — as seções casam; com `MSSTREAM=1`
(`mstream_r26.log`) aparece a sequência inteira, com cursor e texto, do `.dif`
real (16686 bytes): header → 2 → "Century Gothic" → 512/512/27.0 → glyphs →
328 → 9 valores por glifo.

**Fechados (3 nomes, diff exato contra a r25):** `??0strstreambuf@std@@QAE@PBDH@Z`,
`??1strstreambuf@std@@UAE@XZ`, `?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z`.
Nenhum UNIMPLEMENTED novo: 33 nomes únicos (r25: 36). Gate: exit 124, 1627
linhas, SIGSEGV 0, `[nullobj]` 5, `[missing]` 3, CANNOT OPEN 42,
`SetTexture` 0, `[draw]` 0, 9 texturas.

**Muro seguinte (medido, é outro card):** o registro da fonte num `std::map`
gira para sempre. `_Lbound` (`0x101f3c6e`) recebe `this = 0x7037c250`, isto é
`ebx+0x10` de `0x101f16ff` com `ebx = 0x7037c240` — que é o blob **const** de
`.rdata` usado como **vbtable do próprio wrapper memory-stream** (única escrita
nele no binário: `mov [esi],0x1037c240` no ctor do wrapper). Logo o "map" é lixo,
`root = 0`, o laço cai em nó nulo e chama o comparador com `node+0xc = 0x0c`:
**48,2 milhões** de `??$?M` em 60 s (`MSVCPDBG=1`). Não é regressão desta
rodada — na r25 (parser quebrado) a mensagem já saía idêntica, logo depois do
`.dds`. O `??$?M` agora imprime `regs/map/head/frame` uma vez, para o próximo
card não redescobrir. Depois desse registro vêm `D3DXCreateFontA` (`0x70209c5e`)
e a submissão de geometria do menu (card C, `t_8021cd65`).

---

## Rodada 27 (card `t_f09a6e95`, anexo `R27_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `d24e9f175fa60a73648ba3865f77416e`
(a r26 fica em `8eb6196ac12741140fc7d932af0a63dc`).

**O `std::map` da fonte não gira mais — e a causa era `nargs`, não o map.** O
`win32_call` limpa `4*nargs` bytes depois de cada import; duas entradas erradas
desalinhavam a pilha do chamador e o epílogo do `/GS` restaurava um registrador
salvo do slot errado:

1. `?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z` é **static member** (`@@CA` =
   `__cdecl`, o chamador limpa: `0x1014ad70 push %esi; call; 0x1014ad79 pop %ecx`)
   mas a tabela dizia `nargs=1`. Cada `difstream` destruído vazava 4 bytes; em
   `LoadDif` (`0x101ee423`) o `pop ebx` do epílogo leu **um dword acima** — o
   *vbptr* do `difstream` (`0x7037c240`, primeiro dword do frame) em vez do
   FontManager (`0x103ff980`). `LoadFont` (`0x101f15d8`) fez `lea 0x10(%ebx)` e
   usou **`.rdata+0x10` como `std::map`**: `root = 0`, comparador com `node+0xc =
   0x0c`, 48 M de `??$?M` — o timeout inteiro da r26.
2. As tabelas de import **adivinham** `nargs` para nomes C++ mangled e as quatro
   (`gen/rdx`, `gen/swf`, `gen/all`, `gen/all2`) **discordam entre si** para o
   mesmo import. A segunda entrada errada (`??4?$basic_string@GU...@PBG@Z`, thiscall
   de UM argumento com `nargs=2`) derrubava o frame do layout de texto do
   SwiffPlayer com `esp = 0x530008b2` (heap) e terminava em `/GS` `0xC0000409`.

**Conserto:** (a) a regra de `__cdecl` (`nargs = 0`) passou a valer para `@@CA`
também; (b) `mang_nargs()` em `win32.c` deriva o número de argumentos **do nome
mangled** (thiscall = o callee limpa; `@@YA/@@CA/@@SA/...` = 0; retorno de classe
por valor = +1 ponteiro escondido; `X` = `(void)`; lista com template aninhado =
ambígua → mantém a tabela), com `IMPARGS=1` listando cada correção (110 nesta
rodada) e `tools/msvc_nargs.py` como o mesmo algoritmo em Python + 19 casos de
teste. Nada em `gen/` foi tocado: o runtime corrige na leitura, como já fazia para
`D3DXGetImageInfoFromFileInMemory`/`LoadLibraryExA`/`wsprintfW`.

**Prova:** `MSVDBG=0x701f1684` — antes `ebx=7037c240`, depois `ebx=103ff980`;
`BFHREG=ebx` fecha o intervalo em `site=701f1684`; `ESPCHK=1`/`IESP=` localizaram a
segunda causa na cadeia `sub_70585cf1 → … → sub_70583240 → sub_70586f0b`, com o
último `esp` são em `0x705873ee` e o vazamento em `0x101ee3d9`.

**Gate:** exit **124**, SIGSEGV **0**, **358 521** linhas (r26: 1 627), nenhum
spin, **38** texturas (r26: 9 — nível r24), `[nullobj]` 5, `[missing]` 3, CANNOT
OPEN 50, UNIMPLEMENTED **45** nomes únicos (r26: 33: são caminhos novos, não
regressão). `[SetTexture]`/`[draw]` seguem **0**: o front end agora **constrói a
UI** (1 288 `[setctor]`, percorrendo as strings de settings em ordem) mas não
submete geometria. Uma ocorrência de `??$?M right operand` num site **novo**
(`0x70584c97`, SwiffPlayer) não gira e o run continua — fica registrada.

**Próximo muro (medido):** `D3DXCreateFontA` (`0x70209c5e`, 12 args, out-pointer
intocado) chamado de verdade pela primeira vez, e os buracos de CRT do RendDX9
(`atoi` 0x70209935, `srand` 0x70215065, `rand` 0x701904cf, `sscanf_s` 0x701ec7d5).

---

## Rodada 28 (card `t_7966fed3`, anexo `R28_EVIDENCIA.md`)

Binário do gate: `/tmp/bfh-crt` md5 `3cbf1f2a64b135d4e2b68f1e4e629154`
(r27: `d24e9f175fa60a73648ba3865f77416e`). Build: `OUT=/tmp/bfh-crt ./build_f3d.sh`.
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`
→ log `gate_r28.log`.

**Os cinco buracos do card fecharam, provados por execução.** O diff dos nomes
UNIMPLEMENTED é exatamente `D3DXCreateFontA`, `atoi`, `rand`, `srand`, `sscanf_s`
(45 → 40 nomes únicos).

1. **`D3DXCreateFontA`** devolve um `ID3DXFont` real, e a vtable **não foi
   inventada**: em `d3dx9_29.dll` o ctor do objeto (`0x42e435`, chamado de
   `0x42a361` dentro de `D3DXCreateFontA`) grava a tabela `0x401650`, que tem
   **exatamente 18** ponteiros de código seguidos de strings; o `ret N` de cada
   corpo dá a contagem stdcall (`GetDevice` ret 8, `GetGlyphData` ret 0x14,
   `DrawTextA` ret 0x1c, …). Virou `M_D3DXFONT` em `d3d9_tables.h` com a medição
   no comentário, `IF_D3DXFONT`/`com_d3dxfont_new`/`font_call` em `com.c`.
   No gate nascem 8 fontes: `Century Gothic`/`Arial`, h=20 e h=15, wt=700, 2× cada.
2. **CRT do RendDX9**: `atoi/atol` (parser próprio), `srand/rand` (LCG do MSVC,
   `(seed>>16)&0x7fff` — o call site faz `cdq; idiv 100`), e `sscanf_s` completo
   (`d i u x X o f e g c s %%`, `*`, largura, argumento de tamanho do `_s`).
   O `sscanf_s` é o que **lê o descritor de fonte**: no gate aparece
   `"Texture = Fonts/BF1942"`, `TextureWidth = 128`, `Height = 11`, `AlphaTest`,
   `AlphaBlend` e uma linha `"%c %f %f %f"` por glifo (ASCII 32..126) — tudo OK.
3. **Prova**: `CRTSELFTEST=1` (atoi ×4, rand seed 1 → 41, sscanf_s ×4, PASS) e o
   novo `FONTSELFTEST=1`, que chama o objeto pelo **mesmo** `com_call` que o
   `call [vtbl+0x38]` do guest alcança e confere valor + `esp` por slot
   (`GetDevice` +12, `GetGlyphData` +24, `DrawTextA` +32, `OnResetDevice` +8) e o
   `DT_CALCRECT` (`"AB\nCDE"` → ret 40, rect (10,5,40,45)). PASS.
   *Pitfall registrado:* `NEL` só existe em `com.c`; usá-la em `win32.c` compila
   como chamada implícita e, com `--unresolved-symbols=ignore-all`, vira call a
   slot `.plt` **zerado** (SIGSEGV eip=0). O selftest pegou isso.

**Gate:** exit 124, SIGSEGV 0, 335 572 linhas (r27 358 521), 1 205 `[setctor]`,
38 texturas, `[nullobj]` 5 / `[missing]` 3 / CANNOT OPEN 50 (iguais), 40 nomes
UNIMPLEMENTED. `[SetTexture]`/`[draw]` seguem 0 — mas **`[font]` = 0**: dentro da
janela do gate o renderer cria as 8 fontes e **não chama nenhum método** delas.
A fonte é pré-requisito, não o gatilho do desenho. `[draw-name]` = 2 (as duas
chamadas de `Draw*` do boot, sem stream source) → o caminho existe.

**O muro real do "constrói a UI e não submete geometria", medido agora: não é a
fonte, é `Crypt*`.** O loop do front end **não é progresso linear** (a leitura da
r27 se apoiava no `this` do `[setctor]`, que só cresce porque cada volta aloca):
são 1 205 voltas em 240 s formatando **sempre as mesmas 1 489 chaves** de
localização, com **2 410 `_CxxThrowException`** = 2 por volta. As duas exceções
são `std::runtime_error` (`ThrowInfo 0x00fdf3a0`) e saem de:

```
0x4b6a08 call [0x12b9074] = ADVAPI32!CryptAcquireContextA  -> 0 → throw 0x4b6a91
         "Failed to acquire cryptographic context (err code: "  (.rdata 0xd5646c)
0x4b6aed call [0x12b9078] = ADVAPI32!CryptGenRandom         -> 0 → throw 0x4b6b76
         "System failed to generate random data (err code: "    (.rdata 0xd564a0)
```

Os três `Crypt*` estão UNIMPLEMENTED desde antes e não estavam no caminho *do
desenho*, mas estão no caminho *do frame*: o frame morre no passo de entropia
antes de submeter. Além disso o run de 1 200 s (`gate_r28_long.log`) esgota o
heap guest — `[heap] arena exhausted at 0x2effff80` depois de ~2 235 frames
(~337 KB/frame de vazamento, as exceções e os objetos do frame não são
liberados). Isso virou **card filho** de ADVAPI32 `Crypt*`; não foi consertado
aqui para não invadir o card C (`t_8021cd65`) nem duplicar writer.

## Rodada 29 (card `t_31f52e70`, anexo `R29_EVIDENCIA.md`)

**Binário do gate: `/tmp/bfh-crt` md5 `0b140f954af55ce582d0b1e21d1fe4fa`** (anterior em
`/tmp/bfh-crt-r28`, md5 `3cbf1f2a…`; build só-`Crypt` em `/tmp/bfh-crt-r29`, md5 `96345d94…`).
Logs: `/tmp/R29_gate.log`, `/tmp/R29b_gate.log`, `/tmp/R29_long.log`, `/tmp/miss_r29.txt`.

### 1. ADVAPI32 `Crypt*` implementado (era o que o card pedia)
`crypt_call` em `win32.c`: `CryptAcquireContextA` devolve um **HANDLE do HLE** (`0x43525901..08`, tag
`"CRY\0"`, nunca ponteiro host nem endereço guest), aceita `CRYPT_VERIFYCONTEXT` (0xF0000000) e
registra provtype/flags; `CryptGenRandom` preenche com `RAND_bytes` (fallback `/dev/urandom`) e devolve
FALSE honesto se a entropia falhar; `CryptReleaseContext` invalida o slot. Handle inválido → FALSE +
`SetLastError`. **O detalhe que decidia tudo era o `nargs`**: os três estavam com **0** na tabela gerada
e nenhum call site pops (0x4b69f7/0x4b6ae4/0x4b4a75) — foi para a `fix[]` como 5/3/2.

Efeito medido: `_CxxThrowException` **2 482 → 0**; nomes UNIMPLEMENTED 40 → 37 com diff exato dos três
`Crypt*`; heap não esgota mais. **Mas o `[setctor]` continuou em 1 246** e a sequência de chaves
reiniciava em `m2c5`: o loop não era a exceção (ela era sintoma).

### 2. O loop do frame era `WinHttpOpen` (causa raiz, medida com GTRACE)
`GTRACE=0x4b4e46` (a função que constrói o objeto do frame) devolve `eax=0x0f00` (= FALSE, `mov $0xfa0`
+ `xor al,al`) com `ret=0x7054a10d` = **swiffplayer.dll**. A máquina de estados do Flash:

```
1004a106  call *0x10(%eax)      ; o callback do exe (0x4b4e46, "Initializing EABackend")
1004a10d  test %al,%al
1004a10f  jne  1004a126         ; TRUE  -> movl $2,(%edi): estado 2 (pronto)
1004a111  ... jmp 10049ef2      ; FALSE -> repete o estado inteiro
```

O gate final do callback: `0x684c51` chama **WINHTTP!WinHttpOpen(agent wide,0,0,0,0)** e faz
`test eax,eax; je -> xor al,al; ret`. `WinHttpOpen` estava UNIMPLEMENTED → 0 → FALSE → o frame callback
inteiro era reconstruído a cada volta e o objeto anterior nunca era liberado: `[setctor] this` de
`0x131110c0` a `0x221c6910` em 1 246 voltas = **240,7 MB em 240 s** (~198 KB/volta) — é isso que esgotava
a arena de 768 MB em ~12 min, não as exceções.

### 3. WINHTTP no HLE (sessão offline coerente)
`http_call`: handles `0x57485401..20` (tag `"WHT\0"`); open/connect/open-request devolvem handle,
`SendRequest`/`ReceiveResponse` TRUE, `ReadData` TRUE com **0 bytes** (fim de corpo documentado, nenhum
conteúdo inventado), `SetTimeouts`/`SetOption`/`AddRequestHeaders` TRUE, `CloseHandle` invalida. Os **11**
imports `WINHTTP.dll` também estavam com `nargs=0` e nenhum call site pops → os 11 counts medidos foram
para a `fix[]` (5/4/5/7/7/4/2/4/4/4/1; endereços dos call sites no anexo).

### 4. Selftests (`CRYPTSELFTEST=1`, `HTTPSELFTEST=1`) — PASS, 0 falhas
Chamam os mesmos handlers com a pilha montada na memória guest e leem o `nargs` **da tabela de imports**
(não de constante), então `fix[]` ausente aparece como FAIL. Provam handle, valor de retorno, `esp+=`
por chamada (20/12/8 e 20/16/28/28/8/16/4) e que handle inválido falha.

### 5. Gate: o loop deixou de existir

| | r28 | r29 (só Crypt) | **r29b (Crypt+WinHTTP)** |
|---|---|---|---|
| `[setctor]` (objeto do frame) | 1 240 | 1 246 | **1** |
| `_CxxThrowException` | 2 482 | **0** | **0** |
| linhas do log | 345 344 | 289 649 | **2 074** |
| sequência de chaves | reinicia em `m2c5` | reinicia em `m2c5` | **termina em `m2c5` e não volta** |
| `[missing]` / UNIMPLEMENTED únicos | 3 / 40 | 3 / 37 | **9 / 40** (6 alvos e 6 nomes **novos**) |
| heap em run de 1 200 s | arena esgotada (`0x2effff80`, ~2 235 frames) | — | **não esgota** (`EXIT=124`, 1 setctor, 0 throws) |

O front end agora passa do loop e entra na fase de rede: `"Magma environment set to PROD"`,
`"Magma: https://127.0.0.1/"`, `WSAStartup`, duas threads (`0x008ac090`, `0x008ab85a`). `[font]`/`[draw]`
seguem 0 porque a submissão de geometria ainda não é alcançada — o próximo muro é outro.

### 6. Próximo muro (nomeado, não consertado nesta rodada)
1. **6 alvos de call indireto fora do lift** (`/tmp/miss_r29.txt`): `0x004067a3` (de 0x0080a4af),
   `0x008ab8af` (de 0x009f3239 — é `jmp *0x12b9314` = **thunk de GetTickCount**), `0x008cb547`
   (de 0x008f8c3f), `0x008f8b6c` (de 0x008c9718), `0x008fa816` (de 0x008c96c4 — outro thunk de
   GetTickCount), `0x008fe511` (de 0x008fb38f). Baseline do gate continua `0x00949b5c`, `0x0040100a`,
   `0x00b00001`. Caminho: `missing_targets.txt` + `tools/lift_missing.py` (o `build_f3d.sh` refaz
   sozinho) — **não** foi tocado aqui porque é artefato compartilhado do card de lift.
2. **Winsock/rede**: `WSAStartup`, `WSAWaitForMultipleEvents`, `WSAResetEvent`, `NETAPI32!Netbios`
   UNIMPLEMENTED — é em cima disso que as duas threads giram.
3. `MSVCR90!asctime` / `!printf` UNIMPLEMENTED no caminho de log do backend.

### 7. Arquivos tocados
`win32.c` (`crypt_call`+selftest, `http_call`+selftest, `fix[]` com 14 counts, dispatch, triggers,
`<openssl/rand.h>`/`<stdarg.h>`), `ESTADO.md`, `R29_EVIDENCIA.md`. Nada em `gen/`, nada em
`/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`; `com.c` intocado (1 writer; card C `blocked`).

---

# R30 — Card t_1842e036: os 6 alvos fora do lift + winsock (o muro de rede/threads)

Continuação direta do R29 (`t_31f52e70`, Crypt*/WinHttp). Binário **`/tmp/bfh-crt` md5
`e3fe5e3843d7c3fe62c328914fd9e37f`** (o do R29b era `0b140f954af55ce582d0b1e21d1fe4fa`).
Selftests no binário promovido: `CRYPTSELFTEST`/`HTTPSELFTEST`/`WS2SELFTEST` = **PASS, 0 falhas**
(o do winsock cobre 16 `nargs` de tabela e 11 deltas de `esp`).
Anexo completo: **`R30_EVIDENCIA.md`**. Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19
timeout 300 /tmp/bfh-crt ./bfheroes.exe`.

### 1. Os 6 `[missing]` do R29 fecharam; sobra só o baseline

| | r29b | **r30** |
|---|---|---|
| `[missing]` | 9 (6 novos alvos) | **3 = só o baseline** (`0x949b5c`, `0xb00001`, `0x40100a`) |
| UNIMPLEMENTED únicos | 40 | **36** (zero `WS2_32`, zero `NETAPI32`) |
| SIGSEGV/`[fatal]` em 300 s | 0 | **0** |
| `SetTexture`/`[draw]`/`[font]` | 0/0/0 | **0/0/0** (inalterado, honesto) |

Os dois **thunks** de `GetTickCount` (`0x8ab8af`, `0x8fa816` = `jmp *0x12b9314`, slot ligado a
`IMP_MAGIC+0x69`) **não** foram liftados: o dispatcher agora reconhece um alvo cujo corpo é
`ff 25 <slot>` com o slot ligado ao HLE e re-despacha no valor do slot — é exatamente o corpo que
o lift emitiria, sem duplicar `win32_call` (`dispatch.c`, bloco `[thunk]`). Os outros quatro
(`0x4067a3`, `0x8cb547`, `0x8f8b6c`, `0x8fe511`) são funções reais (entrada depois de um `ret` ou
de um thunk) e entraram em `missing_targets.txt`; os `ret`/`ret 4` delas é que consertam o drift.
Junto foram **oito accessors** do cluster `0x8cb4xx` que o corpo de `0x8f8b6c` chama: sem eles o
símbolo ficava indefinido, o link criava um slot `.plt.sec` zerado e o gate morria em
`SIGSEGV addr=(nil)` (foi o primeiro resultado desta rodada — e o `linkholes.sh` já apontava;
lição: ler a lista `.holes.module` inteira).

### 2. Winsock de verdade: `bfh_winsock.c` (o stub era o muro)

`bfh_stubs.c` respondia `return 0` para todo `ws2_32`/`netapi32`. Para
`WSAWaitForMultipleEvents`, "0" quer dizer *"índice 0 sinalizado"* → o thread de espera girava; e
`WSAResetEvent`/`WSAWaitForMultipleEvents` tinham `nargs=0` na tabela (vazamento de pilha).
Agora: `WSAStartup`/`WSACleanup`/`WSAGetLastError`/`WSASetLastError`, eventos
(`WSACreateEvent`/`Set`/`Reset`/`Close`/`WSAWaitForMultipleEvents`) **usando a mesma tabela de
objetos e o mesmo laço de espera do `WaitForMultipleObjects`** (`win32_ev_*` +
`win32_obj_wait_multi` em `win32_ext.c`, extraídos dos handlers existentes), sockets BSD reais
não-bloqueantes (`socket/bind/listen/connect/accept/send/sendto/recv/recvfrom/shutdown/
setsockopt/getsockopt/getsockname/getpeername/ioctlsocket/select`), `gethostbyname`/
`gethostname`/`inet_addr`/`inet_ntoa` e `Netbios` (NCBENUM/NCBRESET/NCBASTAT com o MAC do host).
`bind()` só aceita loopback/any e diz no log quando recusa. Os 8 `nargs` que faltavam
(`WSASetLastError`, `WSAResetEvent`, `WSAWaitForMultipleEvents`, `WSASetEvent`, `WSACloseEvent`,
`WSAGetOverlappedResult`, `WSARecv`, `WSARecvFrom` → 1/1/5/1/1/5/7/9) entraram na `fix[]`.
Dois bugs meus, medidos e corrigidos: `guest_yield_begin` é `static` (usar o par exportado
`guest_wait_begin/end`; o símbolo indefinido virava `call 0`) e o `select` lia `A(c,0)` como
`readfds` quando `A(c,0)` é `nfds` (o log mostrou `tmo=1511735 ms`, um lixo).

### 3. `MSVCR90!asctime` + `!printf` fecharam o log do próprio jogo

O logger do front end (`_time64` → `_localtime64` → `asctime` → `printf("%s: %s")`) agora
imprime: são **1 610 linhas `[printf]`** no gate, e é por elas que se lê o protocolo (§4).

### 4. O que o front end faz agora (300 s, sem parar)

```
WSAStartup(2.0) -> 2.0 ; socket UDP ; bind(0.0.0.0:0) ; sendto(239.255.255.250:1900)  # SSDP/UPnP
socket TCP ; bind(0.0.0.0:0) ; connect(127.0.0.1:18270) -> EINPROGRESS = WSAEWOULDBLOCK
select(write) -> 1 ready ; send 52 B ; recv 5/42/626 B ...
[printf] conn made
[printf] ->N req fsys {TXN=Hello, clientString=bfwest-pc, sku=125170, clientVersion="1.42.217478.0 "...}
[printf] <-N res fsys {TXN=Hello, ... curTime=Nov-22-2026}
[printf] <-A fsys {TXN=MemCheck, salt=...} / ->R res fsys {TXN=MemCheck, result=}   # a cada 8 s
```

Quem responde é o mock que o POC já traz (`poc/venv/bin/python fesl_poc.py --port 18270 --tls
auto`, mais `theater_poc.py` 18275 e `magma_https.py` 443). Ou seja: **o handshake FESL completo e
o keepalive por 5 minutos**, sem crash, sem arena esgotada, sem giro. O `[missing]` do run é só o
baseline.

### 4b. O laço que aparece depois do handshake (medido, não consertado)

No run de ~15 min (`/tmp/R30_long.log`) os `MemCheck` seguem de 8 em 8 s até ~min 11 e então o
log para, com o processo a **101 % de um core**, RSS 835 MB e sem `[setctor]` novo. `gdb -p` em
3 amostras mostra o thread 1 dentro de código **liftado do SwiffPlayer**
(`sub_7059c065` → `sub_7059c464` → `sub_705aaec6` → `win32_call`), em pontos diferentes a cada
amostra — é execução (ou laço) do VM do Flash, não espera; os outros dois threads estão parados
(um no `g_guest`, outro numa critical section). O run que morreu em `/GS` no R30f contou
**10 058 638 chamadas de import** em ~5 min. Próximo card: nomear o import dominante
(`W32TRACE=<skip>:<n>` alto) e ver se é laço de ActionScript.

### 5. O que ainda não acontece

`[SetTexture]`, `[draw]` e `[font]` seguem **0**: o front end está vivo e falando com o backend,
mas a submissão de geometria não é alcançada — o gate global continua sendo o card C
(`t_8021cd65`). Próximos buracos nomeados no `R30_EVIDENCIA.md` §7: `MSVCR90!_localtime64_s/
strftime/_splitpath/_onexit/__getmainargs/_malloc_crt`, `USER32` (GetKeyState/GetFocus/
InflateRect/SetWindowRgn/LoadImageA/…), `GDI32` (CreateSolidBrush/CreateRoundRectRgn),
`KERNEL32` (GlobalAlloc/GlobalLock/GlobalMemoryStatusEx), `D3DXCreateTexture`/
`D3DXLoadSurface*`, `ole32!StringFromGUID2`.

### 6. Arquivos do R30

novo `bfh_winsock.c`; `bfh_stubs.c` (stubs de winsock removidos); `win32_ext.c`
(`win32_ev_*`/`win32_obj_wait_multi`, `printf`, `asctime`); `win32.c` (8 `nargs` de `ws2_32`);
`dispatch.c` (`[thunk]`); `missing_targets.txt` (15 endereços novos, todos comentados);
`build_f3d.sh` (`bfh_winsock` nas fontes, `sub_008ba509_full`, `objcopy` do `shard_0033.o`);
novo `sub_008ba509_full.c` (o switch em `0x8ba51b` sem `JTSWITCH` fazia o tail dispatch para
`0x008ba55a` cair no dispatcher e o `POP32` sobre um frame sem retorno levava a
`esp=0xffffffa2`/`eip=0`); `R30_EVIDENCIA.md`; este bloco. `com.c` e `gen/` intocados.

---

# R31 — Card t_9959ae01: a sessão FESL já estava servida; o muro real era o WinHTTP/Magma

Binário **`/tmp/bfh-crt` md5 `f8c07ca6efdfdbeb5607d9244ffd07a3`**. Anexo: **`R31_EVIDENCIA.md`**.
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`.

### 1. A premissa do card não se sustenta (medido)

O `MemCheck` de 8 em 8 s **não é retry**: `0x80000000`/`0x80000001` são o `dword` do framing
FESL (`kind<<24 | txn`: 0xC0 request, 0x80 response, 0x00 push), e as linhas `->R res` são as
**respostas do cliente** ao push do servidor. O intervalo é o heartbeat do protocolo, definido
pelo servidor (`fesl_poc.py keepalive()`: "10 s nas duas direções; MemCheck ausente = perda de
conexão"). Um cliente saudável mostra a mesma cadência — `grep -c MemCheck` não serve como gate.
A sessão está completa: Hello → resposta com domínios/curTime → MemCheck → push `gsum
GetSessionId`, com o **TLS do FESL terminado pelo mock** (o stack TLS do exe fala pelo winsock
passthrough). Não há respondedor a implementar no HLE, e o cliente não responde push de `gsum`
— igual ao mock que serve o jogo em produção.

### 2. O muro real: `WinHttpCrackUrl "https://127.0.0.1/nucleus/authToken" -> FALSE`

Logo após o `GetSessionId` o cliente pede o token do Magma e recebia `FALSE` do stub de WINHTTP
(ReadData devolvia 0 bytes): sem token, nunca `NuLogin` nem `logIntoSoldier`.

### 3. Fechado: WINHTTP real (TLS/OpenSSL) + caminho D3DX de textura

`WinHttpCrackUrl` (URL_COMPONENTS no layout x86, componentes em scratch do HLE), Connect/
OpenRequest com host+porta+esquema+verbo+objeto, `SendRequest` fazendo a troca inteira
(getaddrinfo, connect 3 s, handshake TLS com OpenSSL quando https — `-lssl` no `build_f3d.sh`,
request line + headers, corpo inteiro, dechunk), `ReadData` entregando o corpo em fatias e 0 no
fim, `SetTimeouts` aceitando **request** (o cliente chama no request; a checagem antiga exigia
sessão e ele abria um request novo para sempre). Em `com.c`: `com_d3dx_upload_surface`
(`D3DXLoadSurfaceFromMemory`, respeita `pDestRect`, pitch de origem, sobe pra GPU quando há back
end), `com_d3dx_copy_surface` (`LoadSurfaceFromSurface`, `E_NOTIMPL` honesto sem pixels
legíveis) e `D3DXCreateTexture`/`FilterTexture`/`FillTexture`.

`HTTPSELFTEST=1`: **PASS, 0 falhas** — os 11 `nargs` da tabela e um GET **real** contra
127.0.0.1:443 devolvendo 104 bytes com `<success><token code="NEW_TOKEN">POC-TOKEN-0001</token>`.

### 4. Gate (240 s) e o que mudou

```
2 229 linhas · SIGSEGV 0 · _CxxThrowException 0 · [missing] 3 · Magma PROD 2   (sem regressão)
TXN=MemCheck 56 (heartbeat) · GetSessionId 1 · NuLogin 0 · logIntoSoldier 0
SetTexture 0 · DrawPrimitive 0 · Present 0
```
Novo, no mesmo run: `[http] GET 127.0.0.1:443 -> 200, 104 body bytes` com o token real, e
`[d3dx] D3DXCreateTexture(… 64x64 …) from 0x7018ba60` + `upload surface … 64x64` — o RendDX9
cria e preenche texturas pela cadeia D3DX, o que antes morria em UNIMPLEMENTED.

### 5. Onde para agora (nomeado, não especulado)

Depois do token a thread Magma (`tid=103 entry=0x00867c1b`) termina sem virar transação:
**`NuLogin` 0, `logIntoSoldier` 0**, nenhuma requisição Magma seguinte. A thread principal está
dentro do **AVM2 do SwiffPlayer** (`sub_7059d1c7 ↔ sub_7058f988` recursando, com
`sub_7018ab60 → com_call` e `sub_705aaec6 → fileio_call`), ~85 % de um core, chamada do frame do
app (`sub_004c57xx`), e **`Present` nunca é chamado**. Ou seja: o próximo muro não é sessão nem
FESL — é a UI Flash não retornando ao laço de render.

### 6. Arquivos

`win32.c`, `com.c`, `build_f3d.sh` (`-lssl`), `ESTADO.md`, `R31_EVIDENCIA.md`. Nada em `gen/`,
`/root/bfh-recovery` ou `/root/pool/projects/bfh-browser`; mocks do POC intocados.

### 7. R31b — os números do gate mediam o log, não o render (correção que vale para as cards anteriores)

`Present 0`, `SetTexture 0` e `DrawPrimitive 0` **não eram** "o jogo não desenha":

- `IDirect3DDevice9::Present` imprime as 3 primeiras; o `IDirect3DSwapChain9::Present` fazia
  `g_present++` e **não imprimia nada** — e é pela swap chain que o jogo apresenta. Agora ele
  passa pelo mesmo caminho: medido com `F2_PRESENTLOG=1`, **759 presents em ~35 s (~21 fps)**.
- `[draw-name] "DrawPrimitive"`/`"DrawPrimitiveUP"` só aparecem quando a chamada **acontece**:
  as 2 linhas são prova de desenho, não zero.
- o `SetTexture` do **device** rastreava `g_cur_tex` e nunca imprimia (o `[fx] SetTexture` é do
  *effect* e exige `D3DXFXLG`). Instrumentado: **8 chamadas, todas com `tex = NULL`**, estágio
  0–7, de `0x7004b867`, e **nenhum bind não-nulo**.

Conclusão: o front end **roda e apresenta a ~21 fps**; o que falta para pixel é o RendDX9 **não
ligar textura nenhuma** antes de desenhar. Próximo alvo mensurável:
`grep -c "SetTexture] NON-ZERO"` no gate (hoje 0).

Novo diagnóstico reutilizável: **`IMPTOP=<s>`** imprime a cada N segundos os imports sendo
martelados (delta) com o call site dos 3 primeiros. Foi ele que nomeou o estado estacionário do
front end: `tolower@0x70517750`, `bf_malloc/bf_free@0x7059d214/0x7050b109` (AVM2 do
SwiffPlayer) e `QueryPerformanceCounter@0x0040fb41` (frame limiter do app).

---

# R32 — Card t_65d3172d: a textura do RendDX9 chega ao draw (era `ID3DXEffect`, não o device)

Continuação direta do R31 (`t_9959ae01`, §9). Binário **`/tmp/bfh-r32f` md5
`fed7c01a387d257c316975a3f26905a4`** (ponto de partida `/tmp/bfh-crt`
`3ab252ca109f725ac8246cc480ca6458`). Anexo: **`R32_EVIDENCIA.md`**.
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-r32f ./bfheroes.exe`

### 1. `0x7004b867` não era call site nenhum

É o `ret 8` do wrapper `dx9::setTexture(stage, tex)` em `0x7004b84e`
(`push tex; push stage; push device; call [dev+0x104]`). O wrapper só é alcançado
por um array de thunks; **nenhum código do renderer o chama por frame**. As 8
chamadas com `tex=NULL` eram um unbind de init (estágios 0..7). Instrumentar
"call site do device" nunca ia achar a textura: **o renderer não passa estado de
material pelo device**.

### 2. Quem liga textura: `ID3DXEffect` — 19 549 `SetTexture` e 17 239 `BeginPass` em 90 s

Medido com `D3DXFXLG=1`. No **device**, `FXTRACE` de frame inteira mostra só
`BeginScene/Clear/SetStreamSource/SetVertexDeclaration/DrawPrimitive/SetRenderTarget/
EndScene` — **zero** `SetTexture`, `SetRenderState`, `SetVertexShader`,
`SetFVF`, `SetTransform`. Ou seja: todo o estado de material ia para o stub do
`ID3DXEffect` (que só imprimia) e morria ali. ~15 draws por frame.

### 3. O caminho arquitetural: o `ID3DXEffectStateManager` do renderer

O renderer instala o manager dele (`SetStateManager` ×20). Vtable lida em runtime
(`mgr=0x1021b050 vtbl=0x702e68f4`, 26 slots) e os corpos dos thunks lidos no
`RendDX9.dll`: **slot 8 = `SetTexture(stage, pTex)`** (indexa `base+stage*16`,
compara o ponteiro de textura), **slot 9 = `SetTextureStageState`** (o único que
compara o tipo com `0x18` = `D3DTSS_TEXTURETRANSFORMFLAGS` e repassa ao slot
`0x10c` do device), **slot 7 = `SetSamplerState`**, **10 = `SetTransform`**.
Confirmado por causa e efeito: chamar o slot 8 faz o **device** receber
`SetTexture` vindo do código do próprio renderer (`from 0x7004b867`).

### 4. Gate (240 s, `DSET=1`)

```
SetTexture] NON-ZERO ................. 8   (ponto de partida: 0)
  #1 stage=0 tex=0x30007680 from 0x7018c2d5 fx=0x30006db0   (ID3DXEffect::SetTexture)
  #4 stage=0 tex=0x30007680 from 0x7004b867 fx=0x00000000   (state manager -> device)
[draw] #1 DrawPrimitive pt=5 prims=62 verts=64 tex=0x30007680 vs=1 ps=1
Present ............................... 7 200 frames em 216 s (~33 fps)
draws ................................. 107 872 (14-15 por frame)
comparação 120 s com F2_PRESENTLOG ..... antigo 3 153 presents, novo 3 183 (sem regressão)
SIGSEGV / [fatal] ..................... 0        [missing] 3 (baseline)
metal= ................................ 0 sempre — `bfh_metal_stubs.c` (sem back end)
```

O item "`metal != 0` quando há back end" é **vazio neste binário**:
`metal_available() == 0`. Vínculos não-nulos sem id de GPU (`settex zero=…`) são
exatamente isso: bind correto, rasterizador ausente.

### 5. O que foi implementado

1. `dev_bind_texture()` — **um** caminho de bind (device e efeito) para
   `g_raw_tex`/`g_bind_tex`/`g_tex_stage`/`g_cur_tex` + evidência.
2. `fx_record_texture()`/`fx_apply_textures()` — o efeito guarda o parâmetro e
   aplica em `BeginPass`/`CommitChanges`, no device **e** no manager (slot 8,
   padrão ligado; `FXMGR=0` desliga / `FXMGR=<n>` sonda outro slot). O estágio sai
   do `.fx` (`sampler_state { Texture = <Nome>; }`, ordem de declaração = registrador D3D9).
3. `FXSRC=<dir>` — dump dos 20 programas HLSL do renderer. O do menu é
   **`SwiffMenu.fx`**: `WorldView:TRANSFORM`, `DiffuseColor:DIFFUSE`,
   `TexGenS: TEXGENS`, `TexGenT: TEXGENT`, `TexMap: TEXTURE`, `Time: TIME`,
   técnicas com `VertexShader = compile vs_1_1 …` / `PixelShader = compile ps_1_1 …`.
4. `d3dxpng.c` (novo) — **PNG decodificado** para o nível 0 da textura (36 PNGs do
   menu no run, 0 falhas). Decodificador validado contra o PIL em **2049 PNGs** do
   `mods/bfheroes`: **2049 idênticos, 0 divergências**.
5. `[stats]` a cada 60 presents e `[draw]` para os primeiros draws texturizados —
   o gate mata o processo, então o relatório de saída nunca rodava.

### 6. Muro seguinte, nomeado

1. **Back end ausente** (`metal_available() == 0`): nada é rasterizado nesta árvore;
   o rasterizador vive em `/root/pool/projects/bfh-browser` (fora desta card).
2. **Estado do passe além de textura**: slots 6/7/9/10/11/12/13/14/15 da mesma
   vtable (render state, sampler, TSS, transform, viewport, VS/PS, FVF, decl)
   ainda não são entregues — o `sampler_state` (`AddressU/V`, `MinFilter`) e o
   `AlphaTestEnable` do passe são o próximo lote natural.
3. **Shaders do efeito são HLSL** compilados por D3DX; este runtime não tem
   compilador HLSL (`D3DXAssembleShader` devolve `vs_3_0 + END` de 8 bytes — é o
   que está em `g_cur_vs=1`). Sem o VS do passe não há UV (`TexGenS/T`) nem
   projeção (`WorldView`), e o PS é quem amostra `tex2D`. **Ponto que muda
   arquitetura**: ou entra HLSL→bytecode D3D9 (a VM de VS/PS e o tradutor MSL já
   existem), ou as 9 funções do `SwiffMenu.fx` são escritas em bytecode à mão.

# R33 — card t_f082059f (D): backend de render D3D9→GL offscreen e PNG do frame

Anexo completo: **`R33_EVIDENCIA.md`**. Binário: **`/tmp/bfh-gla`** (md5 `16593e9140f383e3098d7e8483e28d54`).

### 1. O backend escolhido (e por que)

**EGL *surfaceless* (`EGL_PLATFORM_SURFACELESS_MESA`) + FBO, OpenGL ES 2/3 do Mesa em
llvmpipe.** Medido neste pool: sem `/dev/dri`, sem `DISPLAY`; `libEGL_mesa.so.0` + `libGL.so.1`
presentes e os headers `EGL/`, `GLES2/`. Xvfb/GLX não foi necessário (o caminho pbuffer existe só
como fallback em `egl_try(0)`). `LP_NUM_THREADS=2` porque llvmpipe usa todos os cores.

O selftest (`gcc -DBFH_GL_SELFTEST bfh_gl.c ...`) prova o passo 1 do card **antes** de qualquer
tradução de D3D9: `clear` em `0xff204080` + 1 triângulo → `glReadPixels` → PNG 640x360 válido
(2557 cores distintas na amostragem, canto confirmado `(32,64,128)` pelo PIL).

### 2. O seam `metal_*`: era um stub inerte, agora é o rasterizador

`com.c` nunca desenhou: chama `metal_*` e a implementação era `bfh_metal_stubs.c`
(`metal_available()==0`). `bfh_gl.c` substitui essa camada; `build_f3d.sh` passou a compilar
`bfh_gl` no lugar do stub (e remove o `.o` obsoleto, senão duplica símbolos) e a linkar
`-lEGL -lGLESv2`. Com `metal_available()==1`, todo o caminho de textura do `com.c`/`d3dx_hle.c`
que estava desligado passou a valer: `[d3dx] png decode ... [GPU]`.

### 3. D3D9 → GL (implementado, ver a tabela completa no anexo)

`CreateDevice`/`Reset` → FBO RGBA8+depth do tamanho do backbuffer; `Clear` → `glClear`;
`Present` → `glFinish` + (`glReadPixels` nos frames de dump) + PNG; `SetRenderState` (os mesmos
bits que o `rs_apply` já decodifica) → blend/`glBlendEquation`/`glColorMask`, depth
`glDepthFunc`/`glDepthMask`, cull; `SetSamplerState` → wrap/filter; `SetTextureStageState`
(TEXCOORDINDEX/PROJECTED) → `u_tp` (`xy/w`, `xy/z`); `CreateTexture`/`LockRect`/
`D3DXLoadSurfaceFromMemory`/PNG → `glTexImage2D`/`glTexSubImage2D` com conversão D3DCOLOR→RGBA e
linhas invertidas; `SetRenderTarget` → FBO por textura; `SetStreamSource`+`DrawPrimitive` →
draw (novo, ver §4); `DrawPrimitiveUP`/`DrawIndexedPrimitive` → o caminho CPU já existente.

### 4. `DrawPrimitive` de stream não desenhava nada (bug de HLE, não de GPU)

O renderer entrega a geometria por `SetStreamSource` + `DrawPrimitive` (14-15 por frame, `pt=4`
e `pt=5`) e o `com.c` **só** tratava `DrawIndexedPrimitive`/`DrawPrimitiveUP`: os draws de stream
caíam no ramo genérico `!strncmp(nm,"Draw",4)`, que apenas imprimia. Fechado nesta card:
`MID_DrawPrimitive` (enum + tabela de nomes; `nargs=4` já estava certo em `d3d9_tables.h`) e a
submissão `vp = MR32(vb+8) + off + start*stride` → `draw_up`. Resultado: **15 draws por frame**
chegam ao rasterizador (era 0).

### 5. Shaders: opção (b), *fallback fixo*, com o contrato lido da fonte

`D3DXAssembleShader` devolve `vs_3_0+END` (8 bytes) → o `vsemu` não mapeia entrada nenhuma
(`nel==0`) e o `com.c` já cai no caminho fixed-function. O que faltava era o *conteúdo* do
contrato, e ele foi lido do programa que o renderer compila (`FXSRC=<dir>` → 20 `.hlsl`;
o do menu é `SwiffMenu.fx`): `VSShape` faz **passthrough** de clip space, `VSShapeTexture` faz
`mul(pos, WorldView)` e gera UV por `TexGenS/T`.

Duas famílias convivem no frame e os números dizem qual é qual: draws em clip space (glifos,
UV presente na declaration) e draws em **1/16 px** (sem TEXCOORD). A prova da grade:

```
[ui-space] present 2400: 28748 draws, raw x=[-1.0 20479.5] y=[-3.0 15359.5]
           -> |x|max/1280=16.000   |y|max/720=21.333
```

`20479.5/1279.97 = 16.000` exato (stage = backbuffer em subpixels de 1/16 = 20480x11520), e o
`SetViewport` medido é `x=0 y=0 w=1280 h=720` (sem letterbox). O fallback, por draw e só quando
os vértices estão fora do volume de clip, é `x_ndc = x/(16W)*2-1`, `y_ndc = 1-y/(16H)*2`,
`uv = pos/(16W,16H)` quando não há TEXCOORD e diffuse branco quando o stream traz `0x01010101`.
Chaves: `GLUIORTHO=0|1|2`, `GLUIUNIT=<n>`, `GLUIDIFFUSE=0`, `GLVFLIP` (o default *on* é o que
deixa a arte em pé e o texto do atlas legível).

**Limite honesto:** `WorldView`, `TexGenS/T` e `DiffuseColor` são parâmetros de *efeito* que este
renderer **nunca escreve** (medido: 0 `SetVector`/`SetMatrix`/`SetValue` em qualquer
`ID3DXEffect`; 0 `SetVertexShaderConstantF` no device). Não há o que encaminhar — o fallback é
derivado dos vértices. O caminho definitivo continua HLSL→bytecode D3D9.

### 6. Gate (medido) e o que ainda falta

```
[gl] backend up: Mesa | llvmpipe (LLVM 20.1.2) | OpenGL ES 3.2 Mesa 25.2.8 | 1280x720 FBO (EGL surfaceless)
[gl] present 2:    11 draws,   266 tris, PNG written     (frame_0002.png: carregamento + personagem)
[gl] present 1500: 15 draws, 684098 tris, PNG written     (frame_1500.png: diálogo "Error"/"OK")
2460 presents em 150 s;  frame_ms_avg = 56.7 ms  ->  17.6 fps   (glFinish+leitura: 13.5-18.6 ms)
sem backend (card C): 33.1 fps / 30 ms   ->  rasterizar em llvmpipe custa ~+27 ms/frame
SIGSEGV/fatal: 0     [missing]: 3 (baseline)     draws: 15/frame     ui-space: ~12/frame
```
PNG conferido fora do runtime (PIL): `1280x720 RGBA`, 11 185 cores distintas no frame 2,
99.4 % dos pixels fora da cor do primeiro pixel.

Falta para "o menu inteiro em pixel": (1) decodificador **JPG** (2 texturas do menu chegam
`pixels not decoded` e as áreas delas saem pretas); (2) UV de sub-retângulo exata (o fallback é
afim; exato só para o quad de stage inteiro); (3) a cor de vértice do stream ui é um índice
(`0x01010101`), então o `DiffuseColor` do efeito continua sendo branco fixo; (4) animação do
filme Flash segue parada por causa do tick do front end (`FETICK`/`FIXFRAMETIME`), não do render.

# R34 — card t_6d5775f1 (F4): DirectInput8 real + loop principal contado

Anexo completo: **`R34_EVIDENCIA.md`**. Binário: **`/tmp/bfh-f4d`** (md5 `3fd762cb1cbedb5da6351810163b6fb0`).

### 1. O teclado DirectInput era um no-op que mentia "OK"

`bfh_stubs.c` respondia **todo** o `IDirectInputDevice8` sem escrever nada. O engine
criava o device (`CreateDevice GUID 6f1d2b61 -> KEYBOARD`, `SetDataFormat`,
`Acquire` — todos "sucesso"), mas `dikbd_call(GetDeviceState)` não tocava no buffer do
guest e `kbd_set_key()` descartava toda tecla: nem o autotest `down KEY` chegava a algum
lugar. Entraram no build `runtime/keyboard.c` (estado por fonte + anel de eventos +
`kbd_pump`) e `runtime/dinput_kbd.c` (device tipo 1: `DIDATAFORMAT`, `Acquire`,
`GetDeviceState`, `GetDeviceData` bufferizado com `dwOfs` no formato corrente,
`EnumObjects`, `GetObjectInfo`, caps, action maps) + `dikeys.c`. `bfh_input.c` (novo)
fornece `hfr_note_input_read`/`kbdmac_*` (antes caíam em slot `.plt` **zerado**) e o
injetor `BFH_KEYS` / `BFH_KEYSCRIPT` aplicado no frame boundary com
`kbd_set_key`+`WM_KEYDOWN/UP`.

### 2. Prova de input (8 de 8 entregues dentro do `GetDeviceData` do engine)

`SetDataFormat` do engine: `256 objects, 256 bytes`. Injetado RETURN/ESC/SPACE/UP nos
frames 30..320 e todos entregues com `dwOfs` = DIK (28, 1, 57, 200) e `dwData` 0x80/0;
`dispatch=13` mensagens ao `wndproc` (5 de ativação + 8 teclas). Nenhum erro DI. Selftest
`BFH_INPUT_SELFTEST=1`: **8/8 PASS** (inclui `GetDeviceState` com DIK down, `NOTACQUIRED`
antes do `Acquire`, evento com `dwOfs` correto, `GetCapabilities` 0x0413/114 botões).

### 3. O loop agora é contável (gate)

`win32_ext.c` conta `PeekMessageA`/`GetMessageA`/`DispatchMessageA` e as mensagens; imprime
`[gate]` a cada `WM_GATE_REPORT=<n>` e anexa em cada `[stats]`.

```
[gate] loop iterations=2400 (PeekMessage=0 hit=13 GetMessage=2400 DispatchMessage=13 messages=13)
[stats] present=2400 ... loop peek=0 hit=13 getmsg=2413 dispatch=13 msgs=13
[gl] present=2400 draws_avg=0.0 frame_ms_avg=45.67 (21.9 fps)
2400 presents em 120 s = 20 fps; SIGSEGV 0; [missing] 3 (baseline); 15 draws/frame
```

Frames do renderer: `frame_0002.png` = carregamento com "Initializing..." legível,
`frame_0060.png` = diálogo "Error"/"OK". Entre 2 e 20 mudam 1 384 px na faixa do texto:
não é repaint estático.

### 4. Bugs de HLE fechados no caminho

(1) `SetDataFormat` nunca era lido — agora o `DIDATAFORMAT` do engine é parseado e logado
(mouse 11 objs/20 B, teclado 256/256). (2) `GetDeviceState` do mouse só preenchia em
`cb`=16/20 e o engine pede **272** (`DIJOYSTATE2`) — agora preenche pelos objetos do
formato (eixos/botões por `dwOfs`), com `DIMOUSESTATE2` de fallback; **não exercitado**
neste build (o engine não chama `GetDeviceState` na mouse). (3) `FETICK`/`FIXFRAMETIME`
viviam em `IDirect3DDevice9::Present`, que o BFH **nunca** chama: viraram
`com_frame_tick()` no frame boundary real (swap chain), com guarda contra tick duplo; e
`FIXFRAMETIME` recusa default insano — `[0x7fb710]` contém `-1.5e23` neste build, não
1/120 como o tree do NFSU2 supunha. (4) Efeito colateral: com o device real o engine cria
**um** par de devices em vez de dois; o segundo par só aparecia enquanto
`GetCapabilities`/`EnumObjects` devolviam nada (compatível com retry, não provado).

### 5. O que continua aberto

O engine para num diálogo **"Error"/"OK" estático** a partir do frame ~60, então a tecla
**não** tem efeito visível — a prova de input termina no contrato do device. Só o formato
"raw" é usado (0 `BuildActionMap`/`SetActionMap`); gamepad segue stub (`dipad_*`);
`GetDeviceData` da mouse devolve 0 eventos (sem fila de mouse: não há clique de mouse no
menu); `PeekMessageA` = 0 (o BFH bombeia por `GetMessageA`).

---

# R35 — card t_f616b15c (F5): estabilidade + prova visual (janela X11) e fechamento do estado

Anexo completo: **`R35_EVIDENCIA.md`**. Binário do gate: **`/tmp/bfh-f5`**
(564 082 776 B, md5 `35ad2b8ae5530f58eb2c55e892a9358b`), a partir de `/tmp/bfh-f4d`.

## 1. O caminho do frame não tem API UNIMPLEMENTED (medido)

`W32LOG=1` em 40 s no build F4: **23 nomes distintos** no stub, todos com call site de
init/UI (`0x40xxxx` app, `0x66xxxx` decoração MFC, `0x70xxxx` init do RendDX9, `0x86xxxx`/
`0x9cxxxx` CRT/DllLoad) — nenhum dentro de `Present`/draw. No gate de 260 s as 16 linhas
`UNIMPLEMENTED` restantes são todas `frame 0` e a última está na linha 2 182 de um log de 2 585,
**antes do primeiro present**. Tabela com call site e frequência em `R35_EVIDENCIA.md` §1.

## 2. Respondidas 23 → 16 (grupos A, C, D, E; `nargs` na `fix5[]` de `win32.c`)

* **A renderer**: `GlobalMemoryStatusEx` (MEMORYSTATUSEX 64 B, lido em 0x7002a400 para qualidade
  de textura), `StringFromGUID2`, `InflateRect`.
* **C input/janela**: `GetKeyState`/`GetAsyncKeyState` (0x8000 = down, via `kbd_key_down` e tabela
  VK→DIK), `GetFocus`, `RegisterWindowMessageA/W`.
* **D CRT/init**: `_splitpath`, `_malloc_crt`, `?uncaught_exception`,
  `FindFirstChangeNotificationA`+Next/Close, e os três exports da MemoryDll (`__cdecl`).
* **E prefixo do log do front end**: `GetComputerNameA`, `_localtime64_s`, `_mktime64` (EDX:EAX),
  `strftime` — sem elas **toda** linha do jogo saía como `[G?? ]`; agora sai
  `[01:28:44 PM]   ServerInfo:`.

Junto: `fprintf` implementado no `fileio.c` sobre a tabela `CRTF` (o arquivo de log do engine
passou a ser escrito: `mods/bfheroes/Logs/Backend/*.txt`) e `guest_vformat` corrigido para os
prefixos MSVC `I64`/`I32`/`ll` (antes `%I64d` virava o literal `%6` + `4d`).

## 3. Grupo B: a regressão que o bisect nomeou (fica OFF, com knob)

Com A+B+C+D ligados a primeira rodada morreu em **/GS `0xC0000409`** sem um único present
(pilha cheia de UTF-16, `swf: SettingsRepostitory=0`). `NOF5=<letras>` no binário isolou **B**:
responder a decoração de janela da MFC (`GlobalAlloc` real, handles GDI, `SetWindowRgn`=1) faz o
caminho continuar até `CreateStreamOnHGlobal` (0x6622eb) e `GdipAlloc` (0x661e75) — ole32-stream
e GDI+, nenhum implementado — e ele corrompe o próprio frame. Com 0 o app trata como "sem
decoração" e segue. **B fica desligado** (`F5B=1` liga). A/C/D ligados não mudam nada (medido
desligando cada um).

## 4. A janela do jogo existe de verdade (X11) e é provada por pixel

`bfh_gl.c` ganhou um host de janela X11 (`BFH_X11WIN=1`, `BFH_X11EVERY`, `BFH_X11TITLE`): no
`metal_present` o back buffer é copiado 1:1 (flip de linha, RGBA→BGRX) para uma janela 1280x720
tamanho-fixo em `$DISPLAY` (XPutImage+XFlush). Cabe em Xvfb; nada é composto/escalado.
**Prova**: `import -window` do frame 2100 = **0 pixels de diferença** (921 600 px) contra o PNG do
próprio renderer; a captura por `xwd` convertida também dá 0. A janela no estado de carregamento
(t=21 s) tem 11 191 cores (renderer: 11 185) e difere em 1 331 px (texto animando).

## 5. Gate (260 s, um run)

| item | valor |
|---|---|
| presents | **4 620** em 260 s (17,8 fps, `frame_ms_avg` 53,6 ms) |
| frames na janela X11 | **4 600** (todo present é copiado) |
| laço principal | **4 500** iterações (`GetMessageA`), 5 mensagens despachadas |
| draws | 69 212 (15/frame) · `settex ok=184 459` |
| SIGSEGV / `[fatal]` / `[missing]` | **0 / 0 / 3** (baseline inalterado) |
| RSS | 519 MB @20 s → 675 MB @240 s (~40 MB/min; arena guest é *bump only*) |
| screenshots | `import` + `xwd` na janela `0x00200001` em 7 instantes |

`frame_0002` = carregamento ("Initializing..."/"Connecting..."), `frame_0060` = diálogo
"Error"/"OK" e **`frame_0300..2100` são pixel-idênticos (diff=0)** — o front end para ali.

## 6. O que funciona / o que não (estado final)

**Funciona**: boot completo (CRT → settings → i18n → I/O → RecordingDX9 via LoadLibrary/initDll
do próprio exe), device D3D9 na HLE, laço `GetMessageA` com contador, 15 draws/frame no
rasterizador llvmpipe, textura ligada pelo `ID3DXEffectStateManager`, frame apresentado e
**visível/capturável em uma janela X11 real**; DirectInput8 de teclado com 8/8 eventos entregues;
log do front end com timestamps reais; arquivo de log do engine escrito; 4 620 frames sem crash.

**Não funciona**: o front end Flash para no diálogo "Error"/"OK" (~frame 60) e não sai — é o muro
aberto, e os 16 UNIMPLEMENTED restantes são os candidatos (`LoadImageA`/`LoadCursorFromFileA` em
0x4ba6ba/0x4ba761, `sputc`/`sputn` do streambuf em 0x45c1a8/0x402fe8, `_difftime64`,
`?nextVisualFrame`, o grupo B, `EasyWeb` sem DLL liftada, CRT `_onexit`/`__getmainargs`).
Shaders do jogo continuam sendo o stub de 8 bytes (fallback fixo de UI em 1/16 px, herdado do
R33); mouse sem fila (sem clique no menu); gamepad stub; eventos X11 não voltam para a fila do
guest; `GetKeyState` sem bit de toggle; `_difftime64` sem implementação (retorno em `st0`).

---

# R36 — card t_b402c487: EasyWeb no HLE + sanidade do relógio do guest (e o `1002`, medido)

Anexo completo: **`R36_EVIDENCIA.md`**. Binário do gate: **`/tmp/bfh-crt`**
(564 100 704 B, md5 `305150079cf90960d26633eed7b45f19`).

## 1. Muro A — ENTREGUE: `setLogger` + `createEasyWebCore` com contrato medido

`RendDX9` importa só dois nomes da `EasyWeb.dll` (`setLogger`, `createEasyWebCore`) e o call site é
`sub_700baaac`. Do `.text` da DLL: `setLogger` só guarda o ponteiro (RVA 0x84fdf0); `createEasyWebCore`
(RVA 0x854e40) aloca **0x34 bytes** e chama o ctor (RVA 0x853b50), que instala a **vtable RVA 0xa22b94**
com **8 slots** — argumentos lidos do `ret N` de cada epílogo (1,0,3,0,2,2,1,0). Novo
`bfh-runtime/bfh_easyweb.c` devolve um **objeto de verdade** na memória do guest cuja vtable tem slots
`0xF1000000+n` (ponte nova em `dispatch.c`, irmã do `IMP_MAGIC` dos IATs), e o `mov eax,[ecx]; call
[eax+8]` do guest acha corpo. O modelo é honesto: sem WebKit atrás, o "load" devolve "nenhuma página" e
**a URL nunca chega a ser pedida** — o front end só polla o slot +0x04. `UNIMPLEMENTED EasyWeb` = **0**.

## 2. Muro B — ENTREGUE nos APIs, com residual nomeado

Quatro defeitos medidos e fechados: (1) `GetSystemTimeAsFileTime` era um contador privado começando em
**2012-12-15** e andando 10 ms **por chamada** (agora UTC real, mesma fonte dos módulos liftados);
(2) `GetLocalTime`/`GetSystemTime` devolviam **2026-08-24 12:00 hardcoded** (agora relógio real);
(3) **`_time64` não escrevia `EDX`** — `__time64_t` é 64 bits, então todo par (eax,edx) saía com meio alto
lixo (0x13146E7D, ponteiro de heap) e `_gmtime64` rejeitava → `JAN-01-1900`, "Time Difference" de -56
anos; (4) **`_difftime64` UNIMPLEMENTADO** (agora `+10800 s`, o offset UTC-3 correto).
Residual medido: a **conversão da string `curTime`** do Hello continua errada (`NOV-01-1970 00:00:00`:
mês aplicado, dia/ano no default) — não é mais o relógio.

## 3. O `1002` não é EasyWeb nem o relógio — está localizado no contrato Magma/TiXml

Hook em `sub_004b398b` (o único caminho de erro do EABackend) dá a mensagem exata:
`code=1002 msg="Failed to get nucleus auth token - magma rejected request"`. O motivo só existe em
`sub_004b742f`, depois do `MagmaNewNucleusTokenResult` (`sub_00689ea5`), testando `[obj+8] != 0`.
Instrumentando o parse (`sub_0068809c`) e a cópia do nome da raiz (`sub_0066758c`):

* **a declaração XML derruba o TiXml do cliente** (código `0x1771`); sem declaração o parse passa. Todos
  os XMLs do próprio jogo, parseados pelo mesmo TiXml, não têm declaração. `XML_HEAD = ""` no
  `magma_https.py`.
* **o valor de nó do TiXml inclui o `>`** — medido: raiz `"map>"`, `"weapons>"`, `"vectors>"` e, no corpo
  do Magma (uma linha só, sem espaço), a raiz inteira: `"success><token code=...".` Com isso
  `strcmp(valor,"success")` **nunca** casa → `0x1773` → "rejected" → `1002`, e o `NuLogin` não sai.

Próximo passo (instrumentação pronta): `MAGMADBG=1` imprime parse/código/nome-de-raiz, e
`/tmp/magma_token_body.xml` troca o corpo do authToken sem reiniciar nada. O alvo é o scan de nome do
TiXml (ele ignora `>`, `/` e `<` e só para em espaço) — é código guest rodando no emulador, então a
correção tende a consertar *todas* as comparações de nome de raiz do cliente (e provavelmente o parse do
`curTime`, que só aplica o mês).

## 4. Avanço medido depois: a raiz já é `"success"`

O scan de nome do TiXml do cliente (`ReadName`, exe 0x7855b3) só para em `\n`/`\r` — `IsWhiteSpace` via
`isspace` e os testes de `'/'`/`'>'` não seguram. Com o `>` da tag raiz depois de um `\n`
(`<success\n>...`), a raiz copiada vira **`"success"` (len 7)** e o código do parser muda de `0x1773`
("sem <success>") para **`0x3f2` (token vazio)**: a primeira checagem passou. Falta o `<token>` ser
achado com texto (`FirstChildElement`, exe 0x6671ec, cai no elemento vazio estático) — o alvo medível é
`[magma] token ... len=14 code=0`.

## 6. Card t_b402c487 (rodada 2) — `1002` FECHADO: login completo

O `1002` nunca foi EasyWeb nem o relógio (R36 já provou). Era o **contrato de texto do parser do cliente**:
o leitor de nome de nó só termina em **whitespace** — `'>'`, `'/'` e `'<'` não encerram o nome. Medições com
`MAGMADBG=1` e override `/tmp/magma_token_body.xml` (mesmo `/tmp/bfh-crt`):

| corpo do `authToken` | raiz | código | token |
|---|---|---|---|
| `<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>` | `"success><token code=..."` | `0x1773` | — |
| `<success\n><token\ncode="NEW_TOKEN">…` | `"success"` (7) | `0x3f2` | `len=0` |
| `<success\n><token\n>POC-TOKEN-0001</token…` | `"success"` | `0` | **`len=14`** |
| `<success\n><token\ncode\n=\n"NEW_TOKEN"\n>…` | `"success"` | `0` | **`len=14`** |
| `<success ><token >POC-TOKEN-0001</token ></success >` | `"success"` | `0` | **`len=14`** |

**Fix no servidor, genérico:** `magma_https.py::xml_dialect()` reescreve **todo** corpo `text/xml` antes do
socket (nome, atributo, `=` e valor separados por linha). Idempotente, sem declaração XML (`XML_HEAD=""`).
Com isso o `sub_0068809c` devolve `code=0`, o `sub_004b742f` vai ao ramo de sucesso e o cliente emite o
**`NuLogin`** no FESL com o mesmo token que o Magma entregou.

Gate (`DSET=1 … timeout 180 /tmp/bfh-crt ./bfheroes.exe`, log `/tmp/EASY_GATE.log`):

```
1002/backenderr = 0        (era 1 + [vsprintf_s] "1002")
NuLogin          = fesl.log 14:45:32, encryptedInfo=POC-TOKEN-0001, depois NuGetPersonas/
                   NuGetAccount/GetStats/NuLookupUserInfo
SIGSEGV/[fatal]  = 0       [missing] = 3 (baseline)
present=3240 (18,0 fps)    draws=97 557 (30,1/frame)
UNIMPLEMENTED 13 -> 14: entram caminhos de UI que só existem DEPOIS do login (GDI32 CreateRoundRectRgn/
                   CreateSolidBrush/SetWindowRgn, LoadImageA/LoadCursorFromFileA, GlobalAlloc/GlobalLock,
                   MSVCP90 sputc/sputn, atof, __getmainargs/__dllonexit/_onexit, MemoryDll nextVisualFrame)
```

Prova visual: `/tmp/glgate37/frame_1800.png` (front end com logo BATTLE e barra **POC Hero / 0**; antes o run
parava na tela de carregamento). Os 4 frames capturados são byte-idênticos — cena parada desenhando UI.

**Não é bug do HLE** (pergunta do dono): `strcspn`/`strpbrk`/`strspn` não existem no HLE nem são importados
pelo exe; `isspace` do HLE devolve as máscaras certas (`'>'`=0x010 PUNCT, `'\n'`=0x008 SPACE); o texto do
token chega byte-exato, logo o `append` do `std::string` está fiel; e o mesmo parser produz `"mod>"`/`"map>"`
nos arquivos do próprio jogo, que são escritos um tag por linha. Desmontagem: `0x784542`=SkipWhiteSpace,
`0x78464b`=validador de nome, `0x7854df`=ReadAttributes; o laço de `0x7855b3` que o R36 citou é o do **valor
de atributo** (esse tem testes de `\n`,`\r`,`/`,`>`), não o leitor de nome de elemento.

**Relógio (Muro B), medido de novo:** `GetSystemTimeAsFileTime` = 2026-11-22 17:56:18 UTC e `_time64`
= 1795370178 (`EDX=0`), contra `curTime` do FESL = "Nov-22-2026 17:56:39 UTC" — mesma base, 21 s de skew.
Residual (não bloqueia): o cliente imprime `OCT-31-1970 / NOV-01-1970` porque só aplica o **mês** da string
`curTime` — é parse de data do guest, não o relógio.

**EasyWeb:** 832 chamadas, todas no slot `+0x04` (poll); **nenhuma** no slot `+0x08` (load) → nenhuma URL é
pedida, nada depende de renderizar HTML.

**Próximo muro real:** o cliente está logado e desenhando o front end, mas não abriu a conexão com o
**Theater 18275** no run; falta identificar qual ação da UI dispara a ida ao Theater.

## R52 (2026-11-22) — importador do `bf2` roda; 4 bugs nossos consertados; muro = corpo do `__init__.py`

Binário `2d6f62bb3df9719e94abaf8089bf5622`. Evidência completa em `R52_EVIDENCIA.md`.

- **GATE NÃO CUMPRIDO**, estágio nomeado: **"`bf2` package: `__init__.py` é aberto mas o
  corpo nunca executa"** — depois de `[fopen-ok] "scripts\bf2\__init__.py"` não há
  sub-import nem exceção; sem `bf2` não há gamemode, `hostServer` nem 18567.
- **Consertado (causa raiz medida) #1**: `_stat` zerava 0x34 bytes (struct stat do Linux)
  num `struct _stat` MSVC 7.1 de **0x24** → 16 bytes além do objeto, apagando o endereço de
  retorno do chamador (sonda: `pp+0x30 = 0x70826127`) → SIGSEGV `esp=0xffffffff ebp=0x7`
  em `PyThread_get_thread_ident`. Fix: 0x24.
- **#2**: ctype — `ISPRINT` compunha de `ISALNUM`, então `isalnum(' ')` era verdadeiro e o
  tokenizer do CPython lia `import sys` como **um** nome (`NameError: name 'import sys'`).
  Fix: espaço/TAB = `SPACE|BLANK|PUNCT`, fora de `ISPRINT`.
- **#3**: `_iob` (import de DADO) recebia o escalar `IMP_MAGIC` → `sys.stderr` era ponteiro
  para o nada; agora é um array real de 3 FILEs, e `fwrite/fprintf/**vfprintf**/fputc/putc/
  fflush/_fileno` honram FILE* do convidado (fd 0/1/2). O CPython passou a imprimir.
- **#4**: `getenv` implementado (só `PYTHON*`) → `PYTHONVERBOSE=1` funciona; medido que o
  `sys.path` é o default do DLL (`pylib-2.3.4.zip;scripts`) e que o `PyRun_SimpleString`
  de path do exe nunca roda. Ponte `scripts/bf2`, `scripts/game` criada.
- Cliente **sem regressão**: `frame_0900` = 1.648 cores (menu), 0 SIGSEGV.
- Próximo alvo escrito no card filho: execução do corpo do `__init__.py` (compile/exec da
  fonte lida do FILE*) e o `_fstat` que falha logo após o open.

## R53 (2026-11-22) — o corpo do `bf2/__init__.py` EXECUTA; muro = PythonHost retorna após o import

Binário `976c1731a5102df2e189083d3ebb84fe` (`/tmp/bfh-crt`). Evidência completa em `R53_EVIDENCIA.md`,
log decisivo `/tmp/DED_R101.log`.

- **GATE DO CARD t_a606f1f3 CUMPRIDO** nos três primeiros sinais: o `__init__.py` roda o corpo inteiro —
  `import bf2.Timer`, `bf2.PlayerManager`, `bf2.stats.*`, `bf2.Weapons`, `bf2.WeaponsDB` (56 KB),
  `bf2.Missions`, `bf2.MissionsDB` (68 KB), `game`, `game.scoringCommon`, `bf2.ObjectManager`,
  `bf2.TriggerManager`, `bf2.GameLogic` — e termina construindo os cinco singletons:
  `PlayerManager createdObjectManager createdGameLogic createdServersettings createdGameServer created`.
  42 `import`, 56 `find_module`, 0 SIGSEGV, `guest exit(0)`.
- **#1 `_fstat` lia FILE* onde o CRT passa um fd**: `load_source_module()` começa com
  `fstat(fileno(fp),&st)` e, falhando, levanta IOError e devolve NULL **sem imprimir nada** (módulo vazio,
  sem sub-import — o sintoma exato do card). Fix em `fileio.c`: `_fstat(int fd)` → `crt_hfile_of_fd()`.
- **#2 o tokenizer do CPython 2.3.4 lê com `getc`/`ungetc`**, não com `fread`: família inteira
  implementada em `fileio.c` (`getc`,`fgetc`,`ungetc`,`rewind`,`setvbuf`,`clearerr`,`fgetpos`,`fsetpos`,
  `_lseek`,`_lseeki64`,`_isatty`,`_setmode`,`_getpid`), mais `_errno`/`memchr`/`_tzset`/`_ftime` no `win32_ext.c`.
- **#3 ctype: `isalnum(':')` era verdadeiro** (`ISGRAPH=ISALNUM|ISPUNCT`). Serve a tabela C estrita ao
  **MSVCR71** (dice_py) e mantém a legada para o **MSVCR90** (exe) — o motor depende dela: com a tabela
  correta o boot dedicado virava laço `Levels\Info\.desc` (95 729 aberturas falhas). `win32_note_caller_dll()`.
- **#4 `modf`/`frexp` fora da ABI**: o ponteiro de saída é `esp+8` (o `double` ocupa 8 bytes); lendo
  `A(c,1)` o `expo` ficava lixo e `_PyLong_New` pedia 18,7 M de dígitos (`[heap] BIG alloc 37453568`).
- **#5 stack**: o dispatch de opcode termina em `jmp [tabela 0x70809e9c]`, que o lift expressa como
  `DISPATCH_TAIL` = call → ~2 frames host por instrução Python; 8 MB morriam em `WeaponsDB.py`
  (core `/tmp/core.2687985`). `main.c: bfh_big_stack()` sobe RLIMIT_STACK a 4 GB e re-executa uma vez.
- **Muro novo, com nome**: depois do `import bf2` (que dá certo) **`init_module()` não roda** e
  `[thread] end tid=109 (returned, eax=0)` fecha o PythonHost → o motor salva settings, manda Goodbye e
  sai com `exit(0)`; nenhuma exceção Python é impressa. `gpm_tut`/`hostServer`/18567 continuam fechados.
- Guardrail novo: `-Werror=implicit-function-declaration` no build (dois bugs desta rodada foram macro
  ausente virando `call` para slot `.plt.sec` zerado: `A()` em `win32.c`, `GS()` em `win32_ext.c`).

## R54 (2026-11-22) — `init_module()` RODA (a premissa do R53 estava errada); muro = quem chama `hostServer`

Binário `52d41079f2aca142275bb8f52b6c63e0` (`/tmp/bfh-crt`). Evidência completa em `R54_EVIDENCIA.md`,
baseline final `/tmp/R54_baseline.log`; logs de sonda `/tmp/GTR3..15.log`.

- **PREMISSA CORRIGIDA**: `init_module()` executa o corpo **até a última instrução** (sonda no fim:
  `PROBE: init_module tail reached`) e devolve `Py_None` sem exceção. O R53 deduziu que ele não rodava
  porque nenhuma linha aparecia no log do motor; a causa real é que **`host.log` é mudo**:
  `0x0048fd3f` (`host` module, tabela `PyMethodDef` em `0x10fbcf8`) faz
  `eax=[0x1176570]; if (!(eax=[eax+0x48])) return Py_None` — sem *sink*, TODO log do PythonHost é
  descartado (inclusive os erros do `PythonHost.cpp`). Sinal #1 do card satisfeito; #2/#3/#4 não.
- **Muro novo, com nome**: ninguém chama `hostServer`. O engine só sobe mapa pelo caminho
  `dispatcher de eventos de UI/console sub_0040f823` (switch `0x410a77`) → caso **`0x410610`** →
  `BF2Engine::startTutorial` **`0x40acff`** → `hostServer("seaside_skirmish","gpm_tut")`
  **`0x40a615`**; a própria mensagem de erro do engine diz isso
  (`0xd28900`: "BF2Engine: Failed to start tuturial. !hostServer( \"seaside_skirmish\", \"gpm_tut\" )").
  Em `+dedicated 1` nenhum evento é gerado: depois do `init_module` o motor desliga limpo (~7 s).
- **Rota do console FECHADA neste estado**: `host.rcon_invoke` → `Console::exec` (`0x4947ba`,
  `this=0x117657c`) devolve `false` para **oito** comandos testados, inclusive `help` e
  `sv.serverName` → mapa de comandos vazio ou `std::map::find` (`0x493988`) quebrado. Ainda não é
  permissão de rcon (por isso `help` também falha).
- **Conserto real #1**: `0x00490f74` (`host.rcon_invoke`) **não estava no lift** (existe só como entrada
  da `PyMethodDef`) → `[missing] tail dispatch a 0x00490f74` e `PyCFunction` devolvendo NULL sem exceção
  ("error return without exception set"). Adicionado a `missing_targets.txt` (26 funções agora).
- **Sondas novas (env, desligadas por padrão)**: `PYHOSTDBG` (objeto/vtable do thread do PythonHost:
  `Run=0x6b12e5`, vtable `0x00deff10`), `EXITHOST`, `HOSTBT` (guest stack num `CreateFileA` de escrita),
  `HOSTBTH` (host stack), `BTONPRINT` (guest stack na 1ª linha de log com um texto) e
  `GUESTCALL=<entry>:<ecx|&addr>:<ms>` (+`GUESTCALL_WAITPY`, `GUESTCALL_ARG`), que chama uma entrada
  guest `__thiscall` numa thread nova com `this` escolhido.
- **Tentativa medida e descartada**: `GUESTCALL=0x40acff:&0x11df164:1500`. `0x11df164` **não** é o
  BF2Engine (o call crashou: `esp=0x00000010`, `eip=0x004024c0`), e o gate em `[PythonHost]+4` só
  acordou 39 s depois, já no shutdown. Não repetir esse endereço.
- Próximo: achar o `this` do engine (a vtable do dispatcher `0x40f823` é construída em runtime — não há
  dword dela no PE) **ou** abrir o console (por que o mapa de `0x117657c` está vazio / o `find` falha).

## R55 (2026-11-23) — o CONSOLE ABRIU (causa raiz: `Console::exec` nunca liftado); `hostServer` roda de verdade; muro = loader que gira segurando o GIL

Binário `fbd02d2f328db23b56991ab34a05e1e5` (`/tmp/bfh-crt`). Evidência completa em `R55_EVIDENCIA.md`,
baselines `/tmp/R55_baseline.log` e `/tmp/R55_baseline2.log`, sondas `/tmp/R55_*.log`.

- **CAUSA RAIZ do console (a hipótese do R54 estava errada)**: `host.rcon_invoke` (0x490f74) chama
  **`Console::exec` 0x4947ba**, que **nunca foi liftado** (não está no `fntab.c`, não estava no
  `missing_targets.txt`). Símbolo indefinido → `--unresolved-symbols=ignore-all` → slot `.plt.sec`
  ZERADO → no-op com `eax=0` → `exec` devolve false para TODO comando. O R54 consertou o pai
  (0x490f74) e parou um nível cedo. **Conserto**: `0x4947ba` em `missing_targets.txt` (28 alvos).
  Prova de que o corpo não rodava: com `CMPDBG=1` não havia UMA comparação de string com retorno em
  0x49xxxx. Depois do conserto o `find` (0x4933d1, passo **0x1c**) percorre o vetor e o console
  **aceita** comandos.
- **O mapa de comandos EXISTE**: `0x117657c` não tem vtable; o container está em +4/+8/+0xc
  (vetor de `std::string` de 28 B, layout DEBUG: _Myproxy +0, _Bx +4, _Mysize +0x14, _Myres +0x18).
  `CONDBG=1` despeja **95 comandos**: `admin.runlevel`, `admin.restartmap`, `admin.runnextlevel`,
  `maplist.*`, `sv.*`, `pb_*`, `gamelogic.*`, `misc.getbuildnr`, `exit`. **`hostServer` NÃO é comando
  de console** — é opção de linha de comando (tabela `0xd26e80..0xd2779c`); quem sobe mapa é
  `admin.runlevel`.
- **A chave precisa de um ESPAÇO no fim**: `rcon_invoke` põe `"\n"` e `Console::exec` corta com
  `find_first_of(" ",0,1)` → a chave ia como `"help\n"` e nunca casava. Medido com `CMPDBG=1`:
  `rcon("help")` compara `"help."(sz=5)`; `rcon("help ")` compara `"help"(sz=4)`. Com o espaço os
  comandos devolvem a saída (`'\n'`) em vez de "RCON command not allowed".
- **Aceito ≠ executado**: `rcon("exit ")` devolve `'\n'` e o processo continua vivo — a ação do
  comando é enfileirada para o laço de frame, que já morreu (`[engine+0x48] != 0` faz o dispatcher
  devolver FALSE na 1ª chamada). `AUTOHOST=2` (keeploop) mantém o laço vivo (1000+ dispatches) mas o
  `init_module` acontece ANTES da 1ª entrada do dispatcher, então o comando sai sem executor.
- **`this` do `BF2Engine` medido** (`VTDBG=1`): laço 0x40246b → `call 0x401078` com ecx=0x1003ebf0;
  o corpo (0x40f81b) roda com `esi = *(arg)` e é esse `esi` (**0x1003ec00** nessa execução, heap,
  muda por run) que o case 0x410610 dá a `startTutorial`. `0x11df164` segue descartado.
- **`hostServer` CHAMADO de verdade** (`AUTOHOST=1`): startTutorial 0x40acff → hostServer 0x40a615
  monta "seaside_skirmish"/"gpm_tut", grava GSLoadLevel/GSGameMode e chama `0x408d3b(this,0,0)`.
  Backtrace provado: `sub_0040a615 ← sub_0040acff` e `0x408d3b → 0x4e54c0 → 0x406a7a → 0x8689bd
  → 0x868a82 → 0x86875c → 0x4b4077 → 0x68549d → 0x684bd0` (máquina de estados, timeout 130 s).
- **Muro novo, com nome**: o loader **gira sem nenhum import** → `guest_fair_yield()` (só a cada
  1024 calls Win32) nunca roda → a thread segura o **GIL** para sempre; `gdb` mostra a thread do laço
  parada em `guest_lock()` dentro de `win32_engine_hook` e a VM inteira congelada. Nenhum arquivo
  `Levels/…` é aberto. Conserto necessário: ponto de cessão no back-edge do código liftado (ou
  descobrir/produzir o estado que ele espera).
- **Conserto de lift #2 (feito, sem efeito ainda)**: `sub_0040c059` (dono do `jmp [eax*4+0x40f69b]`,
  tabela de 96 handlers de console) foi regenerado com `JTSWITCH=1` → `sub_0040c059_full.c` (274
  blocos vs 210, tem `L_0040d2ce`), com rename do shard_0046 no `build_f3d.sh`. Mas `C059DBG=1` prova
  que **esse corpo nunca é chamado** — quem executa a tabela é outra função/interpretador. `+help`
  continua em `[missing] tail dispatch 0x0040d2ce`.
- Sondas novas, todas por env e desligadas por padrão: `CONDBG`, `VTDBG`, `AUTOHOST=1|2`, `C059DBG`,
  `CMPDBG`. Baseline: 0 SIGSEGV, 0 `[missing]`, 21,3 M import calls, `guest exit(0)`.

## R56 (2026-11-23) — o giro do loader NÃO era falta de cessão de GIL; com o laço de frame vivo a cadeia do hostServer COMPLETA. Muro novo: esse laço é o do FRONT END e o engine nasce com o flag de saída ligado

Binário `0365b0e759066eeeeffae1bc4ba905f6` (`/tmp/bfh-f3d` == `/tmp/bfh-crt`). Evidência completa em
`R56_EVIDENCIA.md`; baseline `/tmp/R56_baseline.log`; sondas `/tmp/R56_*.log`.

- **PREMISSA DO R55 CORRIGIDA (medida)**: o loader **não** gira sem ceder o GIL. `GILDBG=1` mostra
  `[yield] handover` a cada 1024 imports até 13 M de chamadas, e a desmontagem de `sub_0068550c`
  (`0x68550c`) mostra o laço real: `call 0x68549d` (máquina de estados da fila) → `GetTickCount`
  → **`Sleep(10)`** (`0x68553d`, IAT `0x12b9304`) → `cmp [edi+0x10],0 / jne`. `gdb` no meio: a thread
  está em `nanosleep ← win32_ext_call ← win32_call ← run_generated` — dentro do interpretador,
  dormindo, não girando sem import. **Não é preciso inserir cessão em shard nenhum.**
- **Sonda nova `LOADDBG`** (captura o objeto do loader no `Sleep`): com `AUTOHOST=1` (laço congelado
  dentro do dispatcher) `[obj+0x10]` = **1 para sempre**; com o laço vivo (`AUTOHOST=3`) **3 → 0 em
  < 300 ms** e a cadeia `0x408d3b→…→0x68550c` **retorna** (startTutorial em ~110 ms em vez de 130 s).
- **`AUTOHOST=3` (novo, `[keepstart]`)**: chama `startTutorial` numa thread guest **e** devolve TRUE
  no dispatcher cedendo o GIL por volta. O giro de 130 s do R55 deixou de existir.
- **Muro novo, com nome**: (a) o engine já vem com `[this+0x48]=1` e `[this+0x86]=1`
  (`VTDBG`), e **ninguém escreve** esses bytes (`WATCHWRITE=1003ec00` pôs a página RO e nenhuma
  escrita foi reportada) — em `+dedicated 1` o objeto é construído "front end fechado";
  (b) forçar o laço `0x40246b` vivo entra no **switch de eventos de UI** (`0x410a77`), que passa
  `vftable+0x14` (0xd2b110) como `std::string` ao `map::find` do Console → `[msvcp] ??$?M … is not
  a string` e corrupção; 3 de 5 rodadas morrem assim, 2 completam a cadeia. Não é ponto de injeção
  estável.
- **`RCCMD` (novo)**: injeta comando de console de dentro do runtime (monta a `std::string` na pilha
  do guest e chama `Console::exec` `0x4947ba` com `this=0x117657c`, comando por valor — assinatura
  tirada do disassembly de `host.rcon_invoke`). Sonda Python equivalente **não serve**: `bf2.Timer`
  e `threading.Timer` não disparam e `open()` do Python falha em silêncio.
- **O que o `hostServer` faz antes de desistir** (`/tmp/R56_fl1.log`): 4 threads `entry=0x867c1b`,
  `FindFirstFileW("Settings\serversettings.con")`, `std_archive.md5` ausente (mensagem benigna,
  `0x966fb4`) e **nenhum** `Levels/seaside_skirmish/server.zip`. O `"0 sec "` do R55 é só o
  formatador `"%d sec "` de um bitfield (`0xe3fe2c`, chamado de `0x7944c9`), não um contador de espera.
- Sondas novas, todas por env e desligadas por padrão: `GILDBG`, `LOADDBG`, `AUTOHOST=3`, `RCCMD`/
  `RCCMD_AT`, `GENENTRY=1|2`, `WATCHWRITE`. Baseline: 0 SIGSEGV, 0 `[missing]`, 21,1 M import calls,
  `guest exit(0)`; `python/bf2/__init__.py` restaurado (md5 `612c22961dcc64fd13ed129175d6c4f7`).
- Próximo: achar o **executor real** da fila de comandos (não é o laço do front end) — candidatos
  medidos: a thread `sub_008af256←sub_008ac090` (parada em `win32_obj_wait_multi`) e o objeto de
  `[0x11fd0b4]` (`0x40f859`); e ler o retorno de `0x40a615` (hostServer) com wrapper `objcopy`+`_lifted`.

## R57 (2026-11-23) — o EXECUTOR real do console achado (0x4947ba é só lookup), bug de `getline` corrigido, e o muro do `admin.runlevel` nomeado: asset "Game" (id 0x1d4c0) ausente

Binário `e1f29f1c3c72c0ac63fb6c88f6e7c621` (`/tmp/bfh-f3d` == `/tmp/bfh-crt`). Evidência completa em
`R57_EVIDENCIA.md`; baseline `/tmp/R57_baseline.log`; sondas `/tmp/R57_*.log`.

- **PREMISSA DO R55/R56 CORRIGIDA**: `0x4947ba` **não executa comando nenhum** — é o *lookup*:
  corta a chave com `find(" ",0,1)`, faz busca binária (`0x493988`) no vetor ordenado de 95 nomes em
  `[0x117657c+4/+8]` e devolve `found`. O "aceito" do R55 era só "o nome existe".
- **O EXECUTOR REAL**: `host.rcon_invoke` chama `[[0x112fe80]]->vt+8` = **`0x0080d9e1`**
  (obj estático `0x11dbd10`, vt `0xe63554`) com 8 args `(&cmd,&out,0,0,0,0,0,1)`. Medido no runtime
  pela sonda nova `RCREAL`; a variante do próprio console (Enter, `0x80de8f`) usa `(1,1,1,0,0,0)`.
- **BUG REAL DO RUNTIME (corrigido, sem sonda)**: o `getline` do HLE de MSVCP90 marcava `eofbit`
  sempre que o cursor chegava ao fim do texto, **inclusive quando o delimitador acabou de ser
  consumido** — e o teste do guest em `0x80de3d` então **descartava a linha recém-lida**. Todo
  comando de console/rcon termina em `\n` (o rcon acrescenta em `0x491000`), então nenhum comando
  rodava, nem `echo`. Agora `eofbit` só com delimitador ausente (semântica MSVC) —
  `[ms2] getline ... eof=0 buf="echo hello"` e `eof=1` na chamada seguinte. Baseline idêntico.
- **[0x11d99d0] NÃO é gerenciador de comandos: é o FileManager** (`0xe619e8`); seu `vt+0x18`
  (`0x804abf`) abre **arquivo** pelo nome — `RCEXEC` criou `mods/bfheroes/admin.runlevel` (24 B,
  os args) e devolveu um `BufferedStream` (`BF2/IO/File/BufferedStream.cpp`). Arquivo removido.
  Ali a linha é tratada como *script*: `0x80d9e1` = interpretador de console script
  (rem/var/const/echo/if/while/quit/exit) sobre um `istringstream`, com `0x809514` comparando o
  1º token com os 95 nomes.
- **MURO DO GATE, medido**: com o wrapper `HOSTDBG` (objcopy `sub_0040a615 -> _lifted`) o retorno
  que o `startTutorial` descartava aparece: `hostServer("seaside_skirmish","gpm_tut") -> eax=0`.
  O caminho é `0x40acff -> 0x40a615 -> 0x408d3b` (**start do servidor**: `GSIsServer`, `GSPort`
  default **`0x4887` = 18567**). Dentro dele, a chave `Key{"Game", dest=&0x116e390, 0x1d4c0,
  0x1d8aa, flags=2}` é entregue ao FileManager `[0x11df160]` → `vt+0x40` (`0x8606df`) →
  `vt+0x30`/`vt+0x24` (`0x8602dd`) **falha** com **"Unknown ID %d"**; `[0x116e390]` fica 0 e
  `0x408f3e` desreferencia NULL (o fault handler do runtime engole) → `al=0` → **return false** →
  nenhum `Levels/seaside_skirmish/server.zip` é aberto.
- Registry `0x117657c`: 95 nomes (0x1c cada), **`admin.runlevel` = índice 4**; `+0x14/+0x18 = 0`
  (sem container paralelo). Console `0x11dbd10`: mapas de `+0x2f0` vazios, `+0x908=0x004067a3`
  (filtro de linha), `+0x8fc` = `_Mysize` do nome em `+0x8e8`.
- Sondas novas (env, desligadas por padrão): `RCREAL`/`RCREAL_F`/`RCREAL_AT`, `CMDMAP`,
  `ENGDBG`, `HOSTDBG`, `MSDBG2`; `RCEXEC`/`RCEXEC_ARGS` fica documentada como descartada.
- Baseline: 0 SIGSEGV, 0 `[missing]`, **21 430 284** import calls, `guest exit(0)`; 35 linhas
  `SettingsManager.`, 367 `vsprintf_s` (igual ao R56). `python/bf2/__init__.py` intacto
  (md5 `612c22961dcc64fd13ed129175d6c4f7`); 18270/18275 de pé; 18567 ausente.
- Próximo: (a) achar a tabela paralela que dá handler aos 95 nomes (quem consome o índice de
  `0x493988`, ou a `Console::addCommand` que registra nome+função), ou (b) descobrir por que o
  FileManager não tem o id `0x1d4c0` ("Game") — manifesto do cliente (`Ingame.mep`/`Menu/*.mep`)
  ou resposta "nucleus" do backend.

## R58 (2026-11-23) — o "Game"/asset do R57 estava ERRADO: o muro é a **maplist vazia**, e `gpm_tut` é **recusado** em dedicado

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt`; evidência completa em `R58_EVIDENCIA.md`; baseline
`/tmp/R58_base1.log` e `/tmp/R58_base2.log`.

- **PREMISSA DO R57 REFUTADA**: `[0x116e390]` **não** fica 0 e o asset "Game" **não** falta.
  `[0x11df160]` (obj `0x1003edc0`, vt `0xe78eb4`) é o **registro de módulos DICE** (198 entradas de
  0x28: `+4` id, `+8` nome, `+0x24` fn): `0x1d8aa dice.bf.gameServer`, `0x1d8ab dice.bf.gameClient`,
  `0x1d8e6 dice.hfe.ModInfo`, etc. A `Key{Game,dest=&0x116e390,0x1d4c0,0x1d8aa,2}` chama
  `vt+0x30(id2,0x1d4c0)` → factory `0x44ea40` → aloca 0x208 B, ctor `0x4e97e4` (vt `0xd6bf44`) e
  devolve **`0x10611150`**, gravado em `[0x116e390]`. O `vt+0x14` = `GameServer::init 0x4e9503`
  **retorna 1**. O `[0x116e390]=0` que o R57 viu é *teardown* (`0x4095b0 → 0x407b3a → 0x407c27`).
- **MURO REAL, medido**: `GameServer::start` = `0x004e54c0` (slot 0x1c da vt `0xd6c084` do
  sub-objeto `this+0xa8`). Ele cria o socket (0x590 B, `0x828c30`), o descritor 0x68 B
  (`0x813eb0`), faz o **bind com `GSPort` default `0x4887` = 18567**, lê `GSLoadLevel`/`GSGameMode`
  e então, em `0x4e5796`, testa `[maplist+0x3c]` (`0x48d101`): com `count == 0` imprime
  **"No maps in maplist. Please add atleast one map, or use +loadLevel command."** e devolve **0**.
  `[0x117656c] = 0x11764e0`, `count = 0` antes e depois de tudo.
- **Duas razões independentes** para `MapList::find` (`0x48d150`) devolver 0:
  1. **`gpm_tut` é recusado de propósito com `GSDedicated=1`**: `0x48d150` lê `GSDedicated` e, se
     verdadeiro, faz `mode.find("gpm_tut",0,7)`; achando → `xor al,al; ret` (0x48d19d–0x48d1b9).
     Logo o alvo literal do card (`gpm_tut` na maplist de um servidor dedicado) é **impossível por
     desenho do engine**. (`[0x1174d99]` = flag `isDedicated` = 1 já no run, antes de qualquer probe.)
  2. Para `gpm_tdm` (declarado no `seaside_skirmish.desc`) o find segue e faz
     `[0x11df160]->vt+0x48(&"ModInfo")`; se essa resolução do **módulo ModInfo** falha → 0, com
     "could not add to maplist. map not found:".
- **`Settings/maplist.con` nunca é aberto** (`FILELIST=1`): o scan de `Levels\*` e os `.desc` são
  lidos (`Levels/seaside_skirmish/Info/seaside_skirmish.desc` inclusive), mas não há acesso a
  `maplist.con` nem aos `Levels/*/server.zip`.
- **Console: confirmado que os 95 nomes não têm handler** (só `push <str>; call 0x48c314`), e o
  executor real `0x80d9e1` **não despacha**: `RCREAL` com `maplist.mapcount`/`maplist.load` devolve
  `eax=0`, `out` vazio; `0x809514` é *tokenizer* (aspas/espaço/tab), não dispatcher.
- **Próximo (o único caminho que resta)**: fazer o módulo `ModInfo` resolver em
  `[0x11df160]->vt+0x48(&"ModInfo")` (é o que valida level+mode no `0x48d150`); com ele resolvido a
  maplist aceita `seaside_skirmish` e o `0x4e54c0` segue para `0x4e583a` com o socket já no 18567.
  Alternativa: `GSDedicated=0` (listen server) para o `gpm_tut`, caindo depois em `GSPlayerName`.
- Sondas novas, env e desligadas: `ARCHDBG` (registro de módulos), `SRVDBG` (degraus do start),
  `MAPFIX` (linha de console pelo executor real antes do start), `MAPADD` (append/find do maplist
  pelo próprio engine), `SRVFORCE=ded`. Baseline: 2 rodadas `exit 0`, 0 SIGSEGV, 0 `[missing]`,
  35 `SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`; `python/bf2/__init__.py` intacto
  (`612c22961dcc64fd13ed129175d6c4f7`); `Usersettings.con` restaurado; 18567 ausente.

### R58, addendum — o `find` do maplist morre na lista de MODOS do MapInfo, não no ModInfo

`[0x11df160]->vt+0x48(&"ModInfo")` **resolve** (obj `0x100477c0`, vt `0xd5300c`), e
`ModInfo->vt+0x20(&level)` (`0x4ae4c5`) acha **todos** os níveis
(`seaside_skirmish`→`0x100cf07c`, `_night`→`0x100cf120`, `lake`, `village`; case-insensitive).
O que falta é a **lista de modos do mapa**: `tag+0x90` (begin/end) = 0/0, e é ela que o `0x48d150`
percorre para casar `gpm_tdm`/`gpm_tut`. O `.desc` é lido e o `<name>` entra no registro, mas o
bloco `<modes><mode type="gpm_tdm"><maptype players="16" type="headon">` **não vira entrada**.
Próximo: por que o `<modes>` do `Levels/<level>/Info/<level>.desc` não popula o MapInfo
(candidato: parse TiXml; há hooks `MagmaDBG`/`tixml` do R56).

## R59 (2026-11-23) — POR QUE o `<modes>` não popula o MapInfo: o nome do elemento vira `"modes>"`

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` (594 312 504 B). Evidência completa em
`R59_EVIDENCIA.md`; baseline final `/tmp/R59_base1.log` e `/tmp/R59_base2.log`
(`exit 0`, 0 SIGSEGV, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`).

- **CAUSA, medida**: `TiXmlBase::ReadName` (**0x0078464b**) continua o nome enquanto
  `isalnum(c) || c=='_'||c=='-'||c=='.'||c==':'`, e a tabela de ctype que o runtime serve ao
  `bfheroes.exe` (MSVCR90, `win32_ext.c: w32_ctype_mask(strict=0)`) marca **toda pontuação com o
  bit ALNUM**. Logo `<map>` vira o nome **`"map>"`**, `<mod>` → `"mod>"`, `<modes>` → `"modes>"`,
  `<name>` → `"name>"` (medido: `[tixml] rootname … len=4 cap=15 "map>"`).
- **Consequência no parser**: com o `>` colado no nome, o `TiXmlElement::Parse` (0x007859ec) não vê
  o fim da tag em 0x785ac8 — pula espaços, cai no `<` da tag seguinte, trata como atributo e falha:
  o elemento raiz (e portanto o documento) fica **sem filho nenhum**. Nenhum `<name>`,
  `<briefing>`, `<music>` e nenhum `<modes>` é visitado. O `.desc` **é aberto** (`al=1`), só não é
  interpretado.
- **Onde isso mata o gate**: o handler do `<modes>` é o bloco **0x4af126** (compara o nome do nó
  com `"modes"` via `_stricmp` 0x0085924a) e o insert do `ModeEntry` (0x2c) é em **0x4af48d**,
  em `rec+0x8c` (dados em **+0x90/+0x94**, stride 0x2c). É exatamente essa lista que
  `MapList::find 0x0048d150` percorre. Registro de mapa = 0xa4: `+0 nível`, `+0x1c <name>`,
  `+0x38 <briefing>`, `+0x54 <locid>`, `+0x70 <music>`, `+0x8c` container de modos, `+0x9c gsid`,
  `+0xa0 plasma`; o parser é **0x004aed8b** (`f(this=ModInfo, mod, path, rec)`, chamado de 0x4af7bc).
- **CORREÇÃO (opt-in, `READNAMEFIX=1`)**: em `win32_ext.c`, quando o site da chamada
  (`c->eip`, o retorno — `win32_call` já popou) é **0x7843d2** (`isalnum` em `IsAlnum` 0x7843c3) ou
  **0x7843bd** (`isalpha` em `IsAlpha` 0x7843ae), responder as classes **ASCII reais**. A tabela
  dos outros chamadores (scanner de nome de arquivo do engine) **não muda**. MEDIDO com a correção:
  o registro de `heat` passa a ter `briefing`, `locid`, `music` **e**
  `modes begin=0x100c9e80 end=0x100c9eac n=1  mode[0]="gpm_tdm"` (`/tmp/R59_fix2.log`).
  Controle sem a correção: `[mapadd2] append(…)-> eax=0 count 0 -> 0 ; find -> 0`.
- **MURO SEGUINTE, nomeado**: com a correção o parser chega no handler do `<name>`
  (0x4aeff3/0x4af005), que faz `mov eax,ds:0x12a1d68; … call [esi]` — o gerenciador de
  strings/localização `[0x12a1d68]` **é 0** nesta fase (único write em **0x40af82**). Resultado:
  `[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x004af021 / [nullobj]`, um call que **não
  pode ser balanceado** → pilha do chamador torta → o scan descarrila no laço
  `mods/bfheroes/Levels/Info/.desc` (ou num storm de `[fatal] host fault`). Por isso a correção
  fica **desligada por padrão** (baseline limpo). Próximo: (a) garantir/criar `[0x12a1d68]` antes
  do scan de `Levels`, ou (b) guard no handler do `<name>` para o caso nulo; depois disso `MAPADD`
  + `SRVDBG` medem o `append`/`find`/`0x4e54c0` até o 18567.
- **Sondas novas (env, desligadas)**: `DESC=1|2|3` (parser do .desc / loadfile / `_stricmp`),
  `MAPADD2="level,mode"` (append+find quando o parser termina aquele nível),
  `MAPPARSE="level,mode"` (chama o parser por fora, pilha emprestada), `READNAMEFIX=1`,
  `XMLNAMEFIX=1` (reimplementação do `ReadName`; quebra em elemento com atributo — mantida só para
  comparação). Hooks objcopy novos: `sub_004aed8b`, `sub_004b1570`, `sub_006677bd`,
  `sub_0085924a`, `sub_0078464b`.

## R60 — o scan de `Levels` percorre os 16 níveis; `0x4e54c0` devolve 1 (card t_faec1773)

Baseline final sem env (`/tmp/R60_base.log`): `exit 0`, 0 SIGSEGV, 0 `[missing]`, 35
`SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`, 5 `UNRESOLVED` + 1 `bad string`
(pré-existentes, iguais ao R59); `bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`;
18270/18275 de pé; 18567 ausente. Evidência completa: `R60_EVIDENCIA.md`.

- **O scan NÃO descarrilava pelo `[0x12a1d68]=0` em si, e sim pelo guard que emulava o callee
  nulo**: ele somava os 8 bytes do `ret 8` mas **não consumia o retorno** (o dispatcher genérico
  faz `POP32(c->eip)`), então o chamador voltava com **esp 4 abaixo** e o epílogo do parser
  restaurava `ebx/esi/edi` dos slots errados (medido com `REGCHK=1`: `ebx<-esi`, `esi<-edi`,
  `edi<-lixo`). Com `POP32(c->eip)` + `esp += 8`: **os 16 níveis parseiam**, `ret al=1` em todos,
  `this` do ModInfo estável, e cada registro ganha briefing/locid/music + modos —
  `seaside_skirmish` com `n=2` (`gpm_tdm`, `gpm_tut`).
- **O callee real do `<name>` é 0x94dc0d (vtable 0xeaa28c +0x3c)**, `__thiscall(out, wchar_t*)`
  com `ret 8`, e o `out` é uma **`basic_string<wchar_t>`** (o chamador a destrói com
  `??1?$basic_string@GU…QAE@XZ`). Escrever ali uma `std::string` de chars fazia o dtor wide ler os
  bytes inline como ponteiro de heap → `free()` em lixo → `bad string object 0x00d53014`,
  `BIG alloc 67108868` / `536870916`, `arena exhausted` e 303 209 `[fatal] host fault`.
  Correção: `bfh_wstr_build()` exportado de `msvcp_str.c`.
- **Dois calls nulos PRÉ-EXISTENTES no `CustomizationManager::init` (0x47752a)**:
  `[0x1175464]` (GeometryTemplateManager, criado só em 0x4736ea) é usado em `vt+0x64` (site
  0x477569) e `vt+0x68` (0x477607), ambos `__thiscall` com 1 argumento. Emulados como no-op +
  `pop 4`: o boot sai de 303 728 linhas / 303 209 faults / `arena exhausted` para **`exit 0` com 35
  `SettingsManager.`** (igual ao baseline).
- **Gate da maplist medido**: `[0x117656c]` é o objeto `MapList` (0x011764e0); seu **+0 é a
  `std::string` do arquivo** (`mods/bfheroes/Settings/maplist.con`, setada em 0x40f286) e o count
  é **+0x3c** (0x48d101). `0x48e15d` = `MapList::add(level, mode, maxPlayers, flag)` (`ret 0x10`)
  e só insere se `find` **0x48d150** casar — e o `find` tem o gate **`GSDedicated`**: dedicado só
  aceita `gpm_tut`. Medido: `GSDedicated` é falso aqui (gpm_tdm é aceito). Sonda nova **`MAPADD`**
  chama o `add` **antes** do `0x4e54c0` (o antigo `MAPADD2` rodava antes de o registro entrar no
  ModInfo — por isso nunca funcionou): `append("seaside_skirmish","gpm_tdm") -> al=1 count 0 -> 1`
  e então `0x4e54c0 -> al=1` (antes 0) e `0x408d3b -> al=1`, `game=[0x116e390]=0x10db85e0`.
- **MURO SEGUINTE**: sem socket no 18567. `0x4e54c0` = `start(arg0=&level(std::string), arg1=18567,
  arg2=0)`; o `arg0` (`0x01174b4c`) está **vazio** (`MR32=0`, é o `GSLoadLevel`) → nenhum mapa é
  carregado → nenhum bind. E o caminho que carregaria a maplist não roda: `Settings/maplist.con`
  **nunca é aberto** no boot, zero chamadas espontâneas de `0x48e15d`/`0x48d150`, e injetar pelo
  executor de console real (`MAPFIX`, 0x80d9e1) devolve `eax=0`/`out=""` sem chegar no `add`
  (`/tmp/R60_j.log`, `/tmp/R60_k.log`). O append interno do start está atrás de `if (GSMigrating)`.
  Próximo: achar quem chama `0x48e15d` nos outros sites (0x44b0ce, 0x44b13a, 0x4baead, 0x4bb088,
  0x4d8339) e como o `GSLoadLevel` é preenchido.
- **Sondas novas (env, desligadas)**: `STRGUARD=1` (guarda dos 3 slots nulos), `MAPADD` (add
  pré-start), `MAPADDDBG=1` (todo add/find), `REGCHK=1` (callee-saved do parser),
  `STRBADBT=1` (backtrace no bad string); `MAPFIX` agora roda uma vez dentro de `0x4e54c0`.
  Hooks objcopy novos: `sub_0048e15d`, `sub_0048d150`.

## R61 — o maplist entrega o nível, o `loadLevel` roda de verdade e morre no mount do `server.zip` (card t_3f91fbec)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `40933047201018963d8329c6f9e4cd59`,
594 321 720 B). Baseline final sem env (`/tmp/R61_base.log`): `exit 0`, 0 SIGSEGV,
0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`, 5 `UNRESOLVED` +
1 `bad string` (os mesmos do R60); `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé; **18567 ausente**. Evidência
completa: `R61_EVIDENCIA.md`.

- **O `arg0`/`GSLoadLevel` vazio NÃO era o bloqueio**: o caminho de sucesso do
  `GameServer::start` (0x4e583a) pega o mapa da **maplist** (`0x48dad6 current`) e só chama
  `game->vt+0x20` = `Game::loadLevel` **0x4e8f5f** se `str.size() != 0`. O `al=1` do R60 saía
  do `if (GSDedicated) return 1` em 0x4e597d — o loadLevel nunca rodava.
- **Causa 1, medida**: o `MAPADD` montava as `std::string` num rascunho que o próprio
  `MapList::add` sobrescrevia com a pilha dele antes de `0x48f30f` copiá-las → o elemento do
  deque entrava com level/mode **vazios** (`built sz=16` → `entryCtor leu sz=100592044`).
  Com 0x1000 de folga: `elem lvl="seaside_skirmish" mode="gpm_tdm"`, `current()` devolve o
  nome e **`loadLevel` é chamado**. O `MAPADD` velho de `0x408d3b` foi removido (mesmo
  defeito e rodava antes do scan de `Levels`).
- **Causa 2 (bug de runtime, corrigido em `msvcp_str.c`)**: `operator>>(istream&,string&)`
  (`??$?5`), `operator>>(int&)` (`??5?$basic_istream`) e `?get@`/`?peek@` **não existiam** no
  HLE — caíam no `return 1` final sem consumir nada nem mexer no iostate, e os laços
  `while (ss >> a >> n >> b)` (0x4e7f2f…0x4e7fde, do `0x4e7dc0`) e `while ((c = is.get()) != -1)`
  giravam para sempre (gdb: 99% CPU dentro do loadLevel; 11,3 M chamadas de `?get@`).
  Implementados sobre a side table `g_ss`, e `ss_state_bit` agora espelha **bit0 (compat com
  o parser de .con) + bit1 (eofbit)**, que é o que aquele laço testa (`and cl,6`). A forma
  manipuladora `>> std::ws` (`P6AAAV01@AAV01@@Z`) passou a ser no-op: tratá-la como escalar
  escrevia em `0xf0000117` e dava `[fatal] host fault`.
- **Onde morre agora**: `LevelManager::startLevel` (**0x51415e**, `[0x116f628]->vt+0x14`)
  devolve 0 porque o mount do arquivo do nível falha:
  `[0x11d99d0]->vt+0x7c` = **0x805922 `FileManager::mountArchive`**
  `("Levels/seaside_skirmish/server.zip","Levels/seaside_skirmish",1) -> al=0`
  (`/tmp/R61_gate.log`). Em 0x805922 o gate `FileManager+0x6d` já é 1 (a sonda `MOUNTFIX=1`
  não dispara); a recusa vem de `0x805a05` (`struct+0x14 == 0`) — o retorno de
  **`[0x11d99d0]->vt+0x50` = 0x804dc2** (`FileManager::open`), que não abre arquivo pelo
  sistema: procura o caminho em `0x804a1b` (raízes/arquivos registrados, lista em `this+0x60`)
  e devolve vazio quando nenhuma casa. Ou seja: **`Levels/<lvl>/server.zip` não está em
  nenhuma raiz do `FileManager`** — é o próximo portão.
- **Dedicado**: `SRVFORCE=ded` liga `GSDedicated` (`[0x1174d99]`; o `+dedicated 1` do argv não
  liga). O `MapList::find` **rejeita `gpm_tut` quando dedicado** (0x48d19d: `if
  mode.find("gpm_tut") != npos → 0`) — a leitura do R60 estava invertida; `gpm_tdm` entra.
- **Sondas novas (env, desligadas)**: `MOUNTFIX=1` (força `FileManager+0x6d`), `MAPADDDBG=1`
  agora dumpa elemento do deque + `0x48f30f` + `0x48f20f`, `SRVDBG=1` ganhou
  `[maplist] current/advance`, `[load] Game::loadLevel`, `[level] startLevel`,
  `[mount] archive` (+ vt) e o dump de `this+0x2c` (net server, vt, porta) no start.
  Hooks objcopy novos: `sub_0048dad6`, `sub_0048e0d1`, `sub_004e8f5f`, `sub_0048f30f`,
  `sub_0048f20f`, `sub_0051415e`, `sub_00805922`, `sub_00515578`.

## R62 (2026-11-23) — o `server.zip` do nível MONTA: dois bugs de HLE de MSVCP90 no caminho do `FileManager`

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `f6ab14fca2f14bde36a1ef009b1c805f`, 594 326 208 B);
evidência completa em `R62_EVIDENCIA.md`; baseline `/tmp/R62_base2.log` (`exit 0`, 0 SIGSEGV,
0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 5 `UNRESOLVED`, 1 `bad string`,
`guest exit(0)`, 22 102 160 import calls). 18270/18275 de pé; **18567 ausente**.

- **O muro do R61 caiu por MEDIDA, e não era o `FileManager::open`**: o `open` (0x804dc2) já
  resolvia o caminho (`out="mods/bfheroes/Levels/seaside_skirmish/server.zip"`). Quem recusava
  era o **teste de tipo** do archive handler em 0x80461a (FileManager `vt+0x74`):
  `"ZIP PK3".find_first_of(<extensão do caminho>, 0)`.
- **BUG REAL 1 (msvcp_str.c)**: a sobrecarga
  `?find_first_of@...QBEIABV12@I@Z` / `?find_last_of@...` — **conjunto que é outro
  `std::string`** — não existia: caía no ramo `(_Elem ch, pos)` e procurava UM byte tirado do
  ponteiro do objeto. Nenhum handler casava, `0x80461a` devolvia 0 e o `mountArchive` dava
  `al=0` sem abrir nada (era o "nenhum `CreateFile` de `server.zip`" do R61). Corrigido com
  um ramo `ABV12` (set = dados do objeto, len = `_Mysize`, from = pos).
- **BUG REAL 2 (msvcp_str.c)**: a free-list do arena de strings podia entregar um bloco
  **não mapeado** — medido `sz=48 res=63 dataPtr=0xb9d2cef7 committed=0` no primeiro
  candidato do mount (o `operator+` "fez a conta" e escreveu fora de `g_mem`). `str_take` só
  entrega bloco mapeado e `str_give` só devolve bloco mapeado. Com isso o candidato
  `mods/bfheroes/levels/seaside_skirmish/server.zip` passa a valer e o `fopen` dele funciona
  (o `resolve` do `fileio.c` é case-insensitive; o engine baixa o caminho para minúsculas em
  0x805a58 antes de juntar).
- **Cadeia medida** (`/tmp/R62_gate_final.log`, `FILEDBG=1`):
  `open` → `fs.exists(...)=1` → `handlerTry path="mods/bfheroes/levels/...server.zip"` →
  `zipHandlerOpen -> 0x122fd650 vt=0x00e70b5c` → **`mountArchive` devolve o ZipArchive**
  (`eax=0x122fd650`) e `mapSize 0 -> 1`.
- **Layout do `FileManager` medido** (não mais inferido): `+0x0c` std::map mount point →
  vetor de archives (`+0x10` size), `+0x14` objeto de filesystem (vt `0x00e6f544`,
  `vt+0x1c` = existe), `+0x1c/+0x20/+0x24` vetor de **archive handlers** (1: vt `0x00e65a14`,
  `vt+0x14` = 0x840cea → `"ZIP PK3"`, `vt+0x10` = 0x8418a2 → cria `ZipArchive`),
  `+0x5c/+0x60` std::list de **search paths** (`mods/bfheroes/` e `""`), `+0x6c/+0x6d` flags.
  O handler de ZIP é `dice.hfe.io.ArchiveHandler.ZIP` (factory 0x81d769, ctor 0x840316).
- **MURO SEGUINTE, com endereço**: `LevelManager::startLevel` (0x51415e) chega em 0x514b5a
  (`0x50ebd4` roda) e **morre no print de console** `[0x11df164]->vt+0x14` = **0x8689bd**
  (`sub_008689bd`, args `(0xa, 6, "Loading Templates..", 0.0f)`) — o SEH do `startLevel`
  transforma a falha em `return 0`, então `loadTemplates` (`vt+0x374` = 0x515578) **nunca**
  roda. `[0x11df164]` medido = `0x10044080`, `vt=0x00e7a6b4` (o objeto existe; a nota antiga
  de que era 0 está desatualizada). Também: `SRVFORCE=ded` agora é aplicado **antes** do
  `startLevel` (o `startLevel` lê `[0x1174d99]` em 0x51499f; sem isso ele cai no caminho do
  front end WebBrowser/SwiffHost, com os `fopen("16"/"32"/"48"/"64"/"128")`).
- **Sondas novas (env, desligadas)**: `FILEDBG=1` (dump do `FileManager` + `open()` + `fs.exists`
  dentro do mount + `handlerTry` 0x80461a + `zipHandlerOpen` 0x8418a2), `SRVDBG=1` na linha
  `[level]` ganhou `vt/v374/v380/df15c/df160/df164` + `ded(0x1174d99)` + o dump do console
  object. Hooks objcopy novos: `sub_00804dc2`, `sub_00836b38`, `sub_0080461a`, `sub_008418a2`.

## R63 — `startLevel` devolve **1** (o print roda e o `loadTemplates("Objects/")` carrega)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` md5 `c371a06a376f0ebab31c88a5f04ba529`
(594 453 448 B). Baseline sem env (`/tmp/R63_base_fin.log`): **exit 0, 0 SIGSEGV,
0 `[missing]`**, 35 `SettingsManager.`, 367 `vsprintf_s`, 5 `UNRESOLVED`, 1 `bad string`,
`guest exit(0) ret=0x008ae335`, 21 856 645 import calls; 18270/18275 de pé; **18567 ausente**.
Gate (`/tmp/R63_gate_final.log`, comando do card **+ `LVLSTACK=1`**): `loadTemplates("Objects/")
-> al=1` e **`startLevel(0x51415e) -> al=1`**. Evidência completa: `R63_EVIDENCIA.md`.

- **O muro do card NÃO era o print.** `sub_008689bd` (0x8689bd) roda; o que morria era o
  **_`ebx` (callee-saved) do `startLevel`_**, perdido dentro de
  `0x5147f2 call 0x4010d2` = `jmp 0x402f3a` = `std::operator<<(ostream&, char const*)`:
  medido `BFHREG=ebx,514700,515100` → `0x122a8110` em 0x5147f1 e **`0x011dbcf0`** no
  primeiro call indireto seguinte (site 0x514809); `BFHSITE=0x514b9e` mostra
  `this=0x14 vtbl=0 -> target=0`, então `[eax+0x374]` (loadTemplates) lia **0** e o
  `call [eax+0x380]` também. Hooks `EBXTRACE=1` (wrappers objcopy em `sub_004010d2` e
  `sub_008adfff` = `__SEH_epilog4`) provaram que o epílogo do `operator<<` fecha com
  `esp = ebp-0x3c` e restaura `ebx/esi/edi` dos slots de cima (`d0=00403027 d1=00d75984
  d2=00000014 d3=55e04d69 d4=011dbcf0`).
- **Causa raiz**: `?sputn@?$basic_streambuf@DU...` é um **forwarder** de 7 bytes em
  `msvcp90.dll` (`mov eax,[ecx] ; pop ebp ; jmp [eax+0x20]` → `?xsputn@`), e o `?xsputn@`
  (RVA 0x7519) termina em **`ret 8`** (0x7595) — o callee popa **2 dwords**, que são
  exatamente os 2 que o exe empurra (0x402fdf `push edi` + 0x402fe0 `push [ebp+0xc]`; o
  único call site de `?sputn@` no exe é **0x402fe2**). A tabela gerada pelo
  `tools/gen_import_args.py` deixa `nargs=0` porque o gerador só lê o epílogo do próprio
  export e um forwarder virtual não tem epílogo. Com `nargs=0` o frame de quem chama fica
  8 bytes torto a cada `sputn` (`ESPRANGE=402f00,403120`: `after pop == esp`).
- **Correção (knob)**: em `msvcp_str.c`, no ramo de `?sputc@`/`?sputn@`, com
  **`LVLSTACK=1`** o `?sputn@` popa 8 bytes (`c->esp += 8u`). **Ligado só por knob**: com
  o pop o front end vai um passo além no shutdown e morre em **0x4024c0** (`ebp=1`,
  `esp=0x10`, `or [ebp-4],-1` depois de `[0x11df2c0]->vt+0x28`) — o baseline sem env tem
  de continuar limpo. `?sputc@` já tinha `nargs=1` (o real termina em `ret 4`, RVA 0x6e04).
- **2ª causa raiz**: `sub_0093f3ce` (0x93f3ce-0x9403e5, decodificador de fluxo comprimido,
  testa magic 0x8b1f) foi liftada **sem `JTSWITCH=1`**: o switch em 0x93f440
  (`jmp dword [eax*4+0x9403e6]`, 29 casos) virava `DISPATCH_TAIL` e o case 0 (0x93f447)
  era um tail dispatch sem corpo (`[missing] tail dispatch a 0x0093f447`, seguido de laço
  de `[fatal] host fault`). `sub_0093f3ce_full.c` é a mesma função com a tabela resolvida;
  o shard virou `sub_0093f3ce_partial` em `build_f3d.sh` (mesmo padrão de
  `sub_00401078_full.c` / `sub_008ba509_full.c` / `sub_0067b598_full.c`).
- **`[missing]` fechado**: `0x50fdd4` (tick por frame do servidor, alvo do `call [esi]` de
  `sub_00864b0a`, disparado de 0x864b66) entrou no `missing_targets.txt` e o
  `lift_missing.py` o liftou (28 funções, 0 falhas).
- **Trap de build fechado**: `build_f3d.sh` agora recompila quando **qualquer `*.h`** é
  mais novo que o `.o`. Sem isso o conserto do `msvcp_args.h` ficou **fora** do binário por
  uma rodada (o `win32.c` que a inclui não tinha mudado) — o build dizia OK e o bug
  continuava.
- **MURO SEGUINTE, com endereço**: `SIGSEGV` determinístico (3/3) **depois** de
  `startLevel=1`, em **`Game::loadLevel` 0x4e9339** (`cmp BYTE PTR [esi+0x9c], bl`) com
  **`esi=0xffffffff`** → o acesso de 4 bytes em 0xFFFFFFFF cruza o fim do `g_mem`
  (`si_addr = g_mem+0x100000000`, `GSZ=0x100000000`). Antes, `0x4e9263 call 0x4e1a9e`
  com `ecx=esi` e `sub_004e1a9e` começa em `mov eax,[esi]`. É a **mesma classe** do §2
  (um callee devolvendo o registrador callee-saved errado), agora num caminho novo que só
  ficou alcançável porque o `startLevel` devolve 1. `[srv] GameServer::start` e o 18567
  continuam não alcançados.

## R64 — `Game::loadLevel` passa do muro: `startLevel` → `loadLevel=1` → `GameServer::start=1` com `gpm_tdm`

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` md5 `8e4e022f88190153b2079de733ed52a2` (594 454 112 B).
Baseline sem knob (`/tmp/R64_base_fin.log`): **exit 0, 0 SIGSEGV, 0 `[missing]`**, 35 `SettingsManager.`,
367 `vsprintf_s`, 5 UNRESOLVED, 1 `bad string`, `guest exit(0) ret=0x008ae335`. Gate
(`/tmp/R64_gate_final.log`, comando do card sem sondas): `startLevel -> al=1`,
**`Game::loadLevel -> al=1`**, **`GameServer::start(0x4e54c0) -> al=1`**, `0x408d3b -> al=1`,
`maplist.count=1` com `mode="gpm_tdm"`, `net+0x458 = 18567`; **sem SIGSEGV** (fica vivo até o
timeout). Evidência completa: `R64_EVIDENCIA.md`.

- **Causa raiz: mais um `nargs` errado, o mesmo padrão do R63.** `KERNEL32.dll!SetProcessWorkingSetSize`
  é `__stdcall` de **3** argumentos (`ret 0xc`) e a tabela gerada (`gen/all2/impargs.c:117`, idem
  `gen/all`) dizia **0**. O `LevelManager::startLevel` o chama **uma vez**, em 0x514bdd
  (`push -1; push -1; call GetCurrentProcess; push eax; call [0x12b9330]`) e não popa nada, então
  **12 bytes** da moldura dele ficam no lugar errado: `esp-ebp` cai de `0xfffffe44` (nível do
  `__EH_prolog3` 0x8adf27) para `0xfffffe38` e nunca volta. O epílogo /GS+SEH em **0x515615**
  (`pop ecx; pop edi; pop esi; pop ebx`) lê os slots deslocados e o `startLevel` devolve
  **esi=0xffffffff, ebx=0x19358983, edi=0xffffffff** ao `loadLevel`.
- **Como o `eip=0x4e9339` enganava**: o lift empurra `0x4e9339` como endereço de retorno do print em
  0x4e9336 (`PUSH32(0x4e9339u); DISPATCH_CALL`); com `esi=0xffffffff` o `cmp BYTE [esi+0x9c],bl`
  (0x4e9339) lê `[0x9b]` (lixo ≠ 0) e cai no `jne 0x4e9263` → bloco de aborto → `call 0x4e1a9e`
  → `mov eax,[esi]` é a instrução que **de fato** falha (host backtrace:
  `sub_004e1a9e + 0x65`). Medido: o `esi` já era `0xffffffff` na **primeira** impressão do caminho
  bom (ret=0x004e92c8), ou seja a perda é dentro do `startLevel`, não nos prints.
- **Conserto**: `{"SetProcessWorkingSetSize",3}` na tabela `fix[]` de `win32.c` (a mesma que já
  corrige `CreateFileW`, `Crypt*`, `WinHttp*`). Prova A/B no mesmo binário: `startLevel` sai com
  `esi 10db85e0->10db85e0 ebx 0->0 edi 5->5` (antes `->ffffffff/->19358983/->ffffffff`) e o
  `loadLevel` devolve 1.
- **Sondas novas (env, desligadas)**: `GTRACE_REGS=1` (com o `GTRACE=` existente: fotografa
  `ebx/esi/edi` na entrada e compara na saída — funciona em chamada **fast path**, onde
  `BFHREG`/`BFHSITE` são cegos; foi ela que nomeou a causa), `REGRANGE=<lo>,<hi>` (`win32.c`: `site
  esp ebp esp-ebp ebx esi edi` em cada import de dentro do range — mostrou os 12 bytes) e
  `CSCCHK=<lo>,<hi>` (`dispatch.c`: "quem perdeu o callee-saved" entre duas chamadas indiretas).
- **MURO SEGUINTE, com endereço — o listener não existe neste executável**: `GameServer::start`
  devolve 1 sem abrir rede. O método do network server (`vt=0x00e6a594`) que ligaria a porta é
  **`vt+0x10 = 0x826ee5`, um stub de 6 bytes** (`6a 09 58 c2 0c 00` = `push 9; pop eax; ret 0xc`):
  chamado de 0x4e5615 com a porta `0x4887 = 18567`, devolve **9** sem criar socket. A fábrica do
  transporte (vtable 0x00e6e8d0: 0x8358f1 "com endereço", 0x835888 "efêmero") **nunca é chamada**
  (GTRACE em 8 endereços: 8 linhas `tracing`, zero eventos em 100 s), e o exe **não tem nenhum
  `call [listen]`** (o slot 0x12b9cc8 só aparece no thunk `jmp` de 0x8af268). Os únicos dois
  `socket()` do exe (0x831817/0x831894) são **UDP** e os dois `bind` ligam **porta 0** → **`ss -tlnp`
  nunca vai achar 18567 por construção; a sonda certa é `ss -ulnp`**. O descritor de 0x68 B do start
  (0x4e55e9) é criado com dois argumentos **nulos** (0x4e55ef `push ebx; push ebx`).
- `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé; **18567
  ausente**.

## R65 — o listener no 18567 EXISTE: `NETLISTEN` substitui o stub `0x826ee5` por bind UDP real

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` md5 `bccbfc4a7574da3a24cb6846449b3343` (594 458 536 B;
R64 era `8e4e022f…`, 594 454 112 B → +4 432 B = o HLE novo). Evidência completa: `R65_EVIDENCIA.md`.

Baseline **sem knob** (`/tmp/R65_base_noknob.log`): **exit 0, 0 SIGSEGV, 0 `[missing]`, 35
`SettingsManager.`, 367 `vsprintf_s`**, 5 UNRESOLVED, 1 `bad string`, `guest exit(0)
ret=0x008ae335` — idêntico ao R64, e **zero** linhas `[netlisten]` (o patch não é registrado sem a
variável).

- **O que foi feito.** `dispatch_patch(0x00826ee5, nl_stub)` (bfh_winsock.c, seção `NETLISTEN`;
  instalação em main.c): o HLE tem a assinatura do stub (`__thiscall`, 3 args, `ret 0xc`), lê a
  porta de `[esp+8]` (`0x4887 = 18567`) e o flag dedicated de `[esp+0xc]`, cria
  `socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP)` + `SO_REUSEADDR` + `bind(0.0.0.0:porta)`, **adota o fd na
  mesma tabela de sockets do HLE do WS2_32** (`ws_sock_adopt` → handle `0x5a0c0014`, host fd 8) e
  devolve **0**. No modo 2 também constrói o objeto de transporte do engine (0x64 B, vtable
  `0x00e6e060`, ctor `0x00831423`, socket em `+0x14`, sockaddr local em `+0x38`, porta em `+0x60`,
  `operator new` do jogo em `0x0040329c`) e o instala em **`netserver+0x45c`** (`0x122aa070` na
  rodada). `NETLISTEN=1` = só o listener; `=2` = listener + objeto; `NETLISTEN_ADDR=<ip>` troca o
  endereço de bind (default `0.0.0.0`). Desligado por padrão.
- **O alvo, medido** (`/tmp/R65_net1.log` e `/tmp/R65_net2.log`, comando do card, exit 124):
  `ss -ulnp` → `UNCONN 0.0.0.0:18567 users:(("exe",pid=…,fd=8))`; `/proc/net/udp` linha
  `00000000:4887`; 3 datagramas de fora → **Recv-Q 0 → 2880** (2 → 1920 no modo 1). Ou seja: o
  listener é real, é do processo do jogo e **recebe**. A sonda do card anterior (`ss -tlnp`) mede
  **0** — a porta do engine é UDP, então `-t` nunca casaria.
- **Por que o exe nunca teria isso (estático, não inferência).** (1) a fábrica do transporte
  (vtable `0x00e6e8d0`, `0x8358f1`/`0x835888`) **não tem call site direto** — só os slots
  `0xe6e8e0`/`0xe6e8e4`; (2) o valor `0x00e6e8d0` só é escrito na memória do objeto **dentro do
  próprio destrutor** (`0x835a36`), ou seja **a classe não tem construtor nesta build**; (3) o
  transporte tem código completo (`+0x08` send `0x831671` → `sendto`, `+0x0c` recv `0x831734` →
  `recvfrom`, criadores `0x8317d8`/`0x83186d`), mas essas quatro funções têm **0 call sites
  diretos** (só slot de vtable); (4) o slot `WS2_32!listen` (`0x12b9cc8`) só aparece no thunk `jmp`
  de `0x8af268`, que ninguém chama; (5) só existe um `.exe` na instalação (sem binário dedicado) e
  nada além do FESL (18270/18275) fala rede. **O netcode de servidor foi compilado fora deste
  build**; sobrou a estrutura de dados, não o dono.
- **O transporte que agora existe é inerte (medido).** `NETLISTEN=2` + `GTRACE` em
  `0x831671,0x831734,0x831655,0x8317b4,0x8317d8,0x83186d` (`/tmp/R65_net2_gt.log`): **6 linhas
  `[gt] tracing` e zero eventos** em 110 s / 8 170 linhas. Não há pump, não há `recv`, não há envio
  de estado; o laço de frame só entrega `0x1d4c1`/`0x1d4c2` ao `gameserver vt+0xc`.
- **MURO SEGUINTE, com endereço**: falta o laço que drene `0x831734` (recv) e responda por
  `0x831671` (send), entregando os datagramas ao registro de peers `0x831948` (`this+0x54c`).
  Caminhos: (i) pump HLE com `guest_yield_*` (usa o netcode que existe) ou (ii) servidor do 18567
  por fora, como o `fesl_server.py` faz em 18270/18275.
- `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé; **18567 de pé
  com `NETLISTEN`, ausente sem ele** (default igual ao R64).

## R66 — o pump existe: o transporte do 18567 DRENA e RESPONDE pelo código do engine

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt` md5 `78c5bbb71bb00e05f3d87e01a70bf804` (594 463 608 B;
R65 era `bccbfc4a…`, 594 458 536 B → +5 072 B = o HLE novo). Evidência completa: `R66_EVIDENCIA.md`.

Baseline **sem knob** (`R66_base_noknob.log`): **exit 0, 0 SIGSEGV, 0 `[missing]`, 35
`SettingsManager.`, 367 `vsprintf_s`**, 5 UNRESOLVED, 1 `bad string`, zero linhas
`[netpump]`/`[netlisten]` — idêntico ao R65.

- **O que foi feito.** `bfh_winsock.c`, seção nova `NETPUMP` (1095 → 1309 linhas; nenhum outro
  arquivo mudou — `main.c` já chamava `netlisten_install()`). O pump roda na **thread do guest com
  o GIL na mão** e usa as funções **do próprio engine** via `call_guest`: `0x831734` (vt+0x0c,
  `recvfrom` com o endereço de origem indo para `this+0x38`) e `0x831671` (vt+0x08, `sendto` para
  `+0x38` quando `+0x34 == 0`, incrementando o contador `+0x5c`). Buf do datagrama: `operator new`
  do jogo (`0x0040329c`, 0x800 B). Dois pontos de chamada: (i) `dispatch_patch(0x4f0345, np_tick)`,
  o `gameserver vt+0xc` do laço do servidor; (ii) **o caminho de poll do WS2_32**
  (`recv`/`recvfrom`/`select`/`WSARecv*` em `winsock_call`), com rate-limit de 1 por 2 ms — é esse
  que dá a latência, porque o laço do servidor quiesce (200–400 chamadas por rodada, medido).
- **O alvo, medido (A/B no mesmo binário).** `R66_nopump.log` (card, só `NETLISTEN=2`): 5
  datagramas → **Recv-Q 4800 parado 10 s, 0/5 respostas** (o muro do R65). `R66_gate.log` (card +
  `NETLISTEN=2 NETPUMP=1`, timeout 110 → exit 124): **Recv-Q volta a 0**, log do jogo mostra
  `rx #1..#5 (peer novo)` + `tx echo … contador+0x5c 0→5` e o cliente recebe **5/5**. Latência de
  dreno por `/proc/net/udp`: **17–287 ms** em 6/6 (`R66_lat.txt`). 3 clientes distintos → **3
  peers, 3/3 ecos para o porta certa** (`R66_mc.txt`). Rajada de **200 datagramas** → fila de
  191 KB zerada em **2 275 ms**, **200/200 ecos**, contador 0→200 (`R66_flood.txt`).
- **Três premissas do card corrigidas (estático, com endereço).** (1) `0x831948` **não** é sink de
  datagrama: `this` = `netserver+0x54c` é uma **`std::string` "host:porta"** (buffer `+4`, tamanho
  `+0x14`, capacidade `+0x18`, lida por `0x8314ab` com `substr` `0x12b9638`, `atoi` `0x12b98c0`,
  `inet_addr` `0x12b9c88` / `gethostbyname` `0x12b9c94`) e ele **resolve e registra** endereços via
  `0x832052`; devolve 0 = resolveu, 1 = nada. (2) `0x826d44` **não** é timer de frame: é "ms desde
  o start" (`QueryPerformanceCounter` `0x12b9224`). (3) a vtable `0x00e6e060` está mapeada inteira
  (`+08` send, `+0c` recv, `+14` connect/põe `+0x34`, `+18` setAddress/`+0x38`, `+1c` getLocal,
  `+24` `0x831eac`, `+2c` `+0x54` conectado, `+30` setConnected, `+34` `+0x10` = tamanho da lista de
  peers) e o envio **do servidor** é `NetServer::sendTo` `0x8272d2` (ip, porta, buf, len) → faz
  `vt+0x18` e depois **o mesmo `vt+0x08`** que o pump usa.
- **Efeito colateral documentado.** `0x831734` grava a origem em `this+0x38`, que é o campo que o
  engine devolve como "endereço local" (`vt+0x1c` `0x8313a5`): depois do primeiro datagrama
  `getLocalAddress` do transporte devolve o último peer. É o desenho do transporte de cliente do
  próprio exe (é o que faz o eco ir para o remetente certo), não um bug do pump.
- **Knobs novos (off por padrão):** `NETPUMP=1` (exige `NETLISTEN=2`; sozinho avisa e não instala —
  `R66_pumponly.log`), `NETPUMP_REPLY=0`, `NETPUMP_BURST=<n>` (default 16), `NETPUMP_LOG=<n>`
  (default 32), `NETPUMP_DIAG=<n>`.
- **MURO SEGUINTE, com endereço**: **ninguém neste build interpreta o datagrama**. A lista de peers
  do network server é `netserver+0x14` (percorrida por `0x8276f1`, operada por `0x82790f`/`0x8278b8`)
  e só é alimentada pelo caminho do resolvedor; o objeto **peer** (`0x848716` liga o transporte,
  `0x8488eb` envia, `0x829860` busca por chave) não tem criador alcançável sem a fábrica
  `vtable 0x00e6e8d0` (que o R65 provou não existir aqui); `vt+0x0c` continua com **0 call sites**
  no `.text`. Servir de verdade = implementar o protocolo do 18567 (no `np_deliver`, que é onde o
  pump já está, ou num processo host) e puxar estado do engine por `call_guest`.
- Regras: `nice -n 19`, **1 writer**, `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser`
  intocados, `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`, knobs desligados por
  padrão (baseline idêntico), 18270/18275 de pé, **18567 de pé e agora BOMBEADO com `NETPUMP`**.
  Rodada limpa exige `pkill -9 -x exe` antes: com `SO_REUSEADDR`, duas instâncias fazem `bind` no
  mesmo `0.0.0.0:18567` e o kernel entrega o datagrama a só uma delas.

## R67 — o datagrama do 18567 agora é INTERPRETADO: camada de mensagem por peer (HELLO → CHALLENGE → RESPONSE → ACK) (card t_43343c2f)

Binário FINAL `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `feb74d52a21e8fb75f52a28ba7013464`**,
**594 468 200 B** (R66 `78c5bbb7…`, 594 463 608 B → **+4 592 B** = a camada nova). Evidência completa
em `R67_EVIDENCIA.md`; logs `R67_*.log`/`R67_*.txt` na raiz. Um arquivo tocado: `bfh_winsock.c`.
Baseline **sem nenhum knob** (só `BFH_CMDLINE`, 2/2 rodadas): **exit 0, 0 SIGSEGV, 0 `[missing]`,
35 `SettingsManager.`, 367 `vsprintf_s`, `guest exit(0)`, 0 `[netpump]`/`[netproto]`** — igual ao R66.

- **O alvo, medido.** Com `NETLISTEN=2 NETPUMP=1 NETPROTO=1` o payload deixa de virar eco: é lido
  como **bit stream** (4 bits de classe, 4 de flags, 16 de sequência), o peer ganha **estado de
  sessão** (NEW → CHALLENGED → ESTABLISHED → CLOSED) e a resposta sai pelo **`sendto` do engine**
  (`0x831671`, vt+0x08) com buffer no heap do jogo. Suíte `R67_proto_test.py`: **10/10 PASS em
  11,8 s** — HELLO→CHALLENGE (32b challenge + 16b sessão), RESPONSE→ACK(sessão), DATA→ACK(seq),
  HELLO repetido = mesma sessão, challenge errado/curto/classe desconhecida = silêncio, 3 peers com
  sessões e portas certas, BYE fecha o peer. Mais: **600 datagramas aleatórios** e o servidor
  continua respondendo (`R67_fuzz.txt`); **rajada de 200 HELLO → 200/200 respostas distintas em
  3,87 s**, Recv-Q `0`, 0 SIGSEGV (`R67_flood.txt`). A tabela de peers (24) agora **reaproveita
  slot** (primeiro CLOSED, senão o mais antigo) — sem isso a rajada depois do fuzz dava 0/N.
- **O que é honesto sobre o formato.** A moldura (id de 4 bits, campos de largura variável) é a do
  bit stream do motor (convenção BF2/2142 do `bf2_sniff`); o par challenge/resposta segue a **ordem
  do registro de eventos de rede do exe** (`0x00468466`: `ChallengeEvent` primeiro, ponteiro em
  `0x0046848d`). Moldura, parse, estado e caminho de resposta estão **provados**; o **significado**
  das mensagens do BFH (IDs de wire e campos por evento) continua fechado enquanto o cliente não
  falar 18567 — o NPP/1 é declarado protocolo do HLE, não do jogo.
- **PREMISSA DO R66 CORRIGIDA (com endereço).** `0x4f0345` não é "o laço do servidor": é o **acessor
  de subsistema** (`1`/`0x1d4c0` → `this`, `0x1d4c1` → `this+0xa8`, qualquer outro → **0**). Medido
  ao vivo no dedicado: `0x1d4c0 → 0x10db85e0`, `0x1d4c1 → 0x10db8688` (= this+0xa8),
  `0x1d4c2 → 0`. E a moldura da fila do netcode é **`uint16 len` + payload** (`0x00848467`/
  `0x008488eb`), com flush em `0x00848716` (`vt+0x18` setAddress de `peer+0xa8`, depois `vt+0x08`):
  o recv/send do pump é **exatamente** o par do netcode do exe.
- **CLIENTE REAL: medido 0 pacotes, e o motivo agora tem endereço.** `+joinServer 127.0.0.1:18567` e
  `+joinServer=127.0.0.1:18567` (+ `GSPort=18567`): o front end roda (FESL `MemCheck`, 14–16 fps),
  `ss -uanp` **nunca** mostra socket para 18567 e o pump fica com `rx=0`. O caminho de join existe:
  `0x00408d3b` lê `GSJoinAddress` (default `"127.0.0.1"`), `GSPassword` e `GSPort`
  (**default `0x4887` = 18567**, `0x0040924e`) e chama **`obj->vt+0x1c(ip, senha, 5.0f, porta)`**
  (`0x0040934d`, sucesso = 1) — mas antes consulta `[[0x0116e390]]->vt+0xc(0x1d4c2)` (`0x00409174`)
  e **sai sem conectar quando o acessor devolve 0** (`jz 0x4093c1`), que é o que acontece aqui.
- **MURO SEGUINTE, com endereço**: criar/popular o subsistema **`0x1d4c2`** (o "client game" do
  BF2). Com ele vivo, o cliente fala 18567 e os IDs de wire do jogo podem ser medidos de verdade —
  e o NPP/1 do HLE é substituído pelo protocolo real.
- **Knobs novos (off por padrão):** `NETPROTO=1` (exige `NETLISTEN=2 NETPUMP=1`; sem ele o pump
  responde o eco do R66), `NETPROTO_LOG=<n>` (default 32). `R67_pumponly_final.log`:
  `NETPUMP=1 NETPROTO=1` sem `NETLISTEN` = exit 0, 1 linha de recusa, 0 SIGSEGV, 0 `[missing]`.
- Nota de invariante: uma rodada bare deu SIGSEGV **no shutdown** (`guest eip=0x004024c0`,
  `esp=0x10`) e o **mesmo** crash, com os **mesmos** contadores, ocorre com o binário pré-R67
  `/tmp/bfh-crt-r63a` — flake do desligamento, não da camada nova (ver `R67_EVIDENCIA.md` §6).

## R68 — o cliente REAL executa o join do jogo na 18567 e para em NetClient::connect=4 (card t_1bbb0b32)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `264a8a6e78d9c0ac7fda2064783ab781`**, 594 481 464 B.
Evidência completa em `R68_EVIDENCIA.md`. Baseline canônico (`R68_base_bare.log`, só BFH_CMDLINE com
`+dedicated 1`): **exit 0, 0 SIGSEGV, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`** — igual ao R67.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto.

- **Gate do card NÃO cumprido, dito na cara: 0 datagrama do cliente na 18567 (pcap 0 B).** O que a rodada
  entrega é o caminho de join do próprio jogo rodando com endereço/porta certos até o netcode.
- **3 bloqueios consertados, com endereço.** (1) As factories `dice.bf.gameServer` (`0x44ea40`) e
  `dice.bf.gameClient` (`0x44ea9a`) **não estavam no lift** — o `call` indireto do registry era engolido
  (`GTRACE`: "corpo indisponivel … call engolido", `[0x116e390]=0x05feea01`); entraram em
  `missing_targets.txt` e o `lift_missing.py` gerou `sub_missing.c` (30 funções). (2) `0x408d3b` escolhe o
  ramo por `GSIsServer`, que o `hostServer` liga: `FORCEJOIN=1` faz o getter de bool do SettingsRepository
  (`vt+0x50`=`0x8570dc`) responder 0. (3) o getter de string (`vt+0x40`=`0x8570cc`) devolvia a entrada
  vazia e o caller destrói o temporário depois do get (medido: raw `00 00 00 00 30 2e 30 2e 31`) — o hook
  monta um `std::string` no scratch e devolve esse ponteiro.
- **O caminho medido no cliente** (`R68_probe_join.log`): `Key "Game"+0x1d8ab` → factory `0x44ea9a` →
  ctor `0x4f0ee5` → `vt+0x14` → accessor `0x4f4a00(0x1d4c2)` = `this+0xa8` (vtable `0xd6fca4`) →
  `vt+0x1c` = **`0x4f2678` GameClient::join** → `NetClient 0x82b60b` → **`NetClient::connect 0x82c4db`**
  com `addr="127.0.0.1" port=18567 a3=1 timeout=5000` — e **retorna 4**, sem nenhum `socket()/sendto()`.
- **Onde para (próximo degrau, com endereço):** `0x82bfa5` devolve 4 em `0x82c0c4` (`[NetClient+0xb8] <= 0`
  → destrói o endereço) e o adaptador de rede é ligado em `NetClient+0xbc` por `0x848b18` dentro de
  `NetClient::init 0x82bc5f`. Testado também com `AUTOHOST=3` (startTutorial em thread, listener 18567
  levantado NO processo do cliente: `R68_two_phase.log:3180`) e a fase cliente depois — **mesmo 4**.
- **Knobs novos (off por padrão):** `FORCEJOIN=1`, `FORCEJOIN_AT`, `FORCEJOIN_SRV_AT`, `FORCEJOIN_HOLD`,
  `FORCEJOIN_DBG`. Arquivos tocados: `win32_ext.c`, `main.c`, `sub_00401078_full.c`, `missing_targets.txt`.
- Regras: `nice -n 19`, 1 writer, `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser` intocados,
  18270/18275 de pé, knobs desligados por padrão (baseline idêntico).

## R69 — QUAL `push 4` dispara (medido) + 1º datagrama do cliente na 18567 capturado (card t_45f49459)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `51b3ba22aed58bf5f5ab17debc08c560`**, 594 490 896 B.
Evidência completa em `R69_EVIDENCIA.md`. Baseline canônico (`R69_base_bare.log`, só BFH_CMDLINE com
`+dedicated 1`, knobs OFF): **exit 0, 33 `[fatal] host fault` (= R68), 0 `[missing]`, 35
`SettingsManager.`, 367 `vsprintf_s`, 0 `[forcejoin]`, 0 `[nc]`**. `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` intacto.

- **Resposta medida: o `push 4` que dispara é o de `0x82c0bc`, e por TIMEOUT de retries** — não por
  `createAddr` nulo (`0x82c066`) e não por `[adapter+0xa0]==1` na entrada. 1504 chamadas a `0x82bfa5`,
  1 `createAddr`, 3 envios; `[NetClient+0xb8]` (nasce 3, decresce em `0x82c1b8` a cada estouro de
  `arg5/3` = 1666 ms) chega a 0 → `0x82c098 jg` não é tomado → `0x82c0a0..0x82c0c4` zera `+0xa0`,
  destrói o endereço e faz `push 4`. Estado final medido (`+0xa0=0, +0xd8=0`) bate com esse bloco.
- **A premissa do card caiu**: `[NetClient+0xbc]=0x10b1b500` (ligado), `adapter+0xa0=0` na 1ª entrada, e
  quem liga `+0xa0=1` é o **próprio step** (`movl $1,0xa0(%eax)` em `0x82bfdf`). `0x84896c` é chamado em
  `0x82bfd4` com o retorno **descartado**. Nada a corrigir na origem.
- **O `call` de `0x82c4ff` é DIRETO (`e8 a1 fa ff ff`)** — era por isso que `dispatch_patch(0x82bfa5)`
  nunca disparava. Conserto: `build_f3d.sh` renomeia `sub_0082bfa5 -> sub_0082bfa5_lifted` em
  `shard_0012.o` e `win32_ext.c` fornece o wrapper (mesma técnica de `sub_004b398b`).
- **ENTREGÁVEL: `/tmp/cap.pcap` — 3 × `127.0.0.1:50432 > 127.0.0.1:18567: UDP, length 78`**, payload de
  78 B (hexdump no `R69_EVIDENCIA.md` §3). Também `/tmp/cap_rx.pcap` (com servidor que responde).
- **O envio do engine é INERTE (medido)**: `vt+0x8 = 0x7877d1` → `call 0x787765` → `call 0x8b0ef5`
  (`mov 0x11fcce0,%eax`) → `singleton[0x11fcce0]=0x00000000` (nenhum transporte de cliente) e a função
  **retorna 1 mesmo assim**; daí 0 linhas `[net]` e pcap vazio sem a ponte.
- **Knobs novos (OFF por padrão)**: `NCDBG=1` (log por chamada de `0x82bfa5`), `NCSEND=1` (hook de
  `vt+8`/`vt+0xc` do objeto de endereço + hexdump), `NCSEND=2` (ponte: envia por socket UDP real para o
  `ip:port` do connect), `NCSEND=3` (idem + entrega ao `recv` do jogo o que chegar). Medido com
  `NCSEND=3`: `[nc] RX from 127.0.0.1:18567 78 bytes (entregues 78 ao jogo)` e o caminho de `0x82c126`
  roda — mas um eco do próprio pacote não fecha o handshake (`connect` ainda 4).
- **Próximo degrau, com endereço**: decodificar o bit stream de `0x82b82f` (`[NetClient+0x100]`, magic
  `0x1002`, campos `[NetClient+0xa8]`/`ebp+8`/`ebp-0x58` + 2 × 0x100 bits) e responder o que `0x82c126`
  aceita; e/ou materializar o transporte que `0x11fcce0` deveria apontar (conserto "na origem" do lado
  cliente). Depois, `Levels/seaside_skirmish/client.zip`.

## R71 — `MSVCR90!strncpy_s` implementado: as 3 cópias do montador de connect acontecem (card t_29368737)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `72fd91d2fcd75fea1a4a24a79a7d4c62`**, 594 499 480 B
(R70: `2e45b450…`; backup em `/tmp/bfh-crt.r70`). Evidência completa em `R71_EVIDENCIA.md`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto. Tocados: `win32.c`,
`win32_ext.c`.

- **O import não tinha handler e caía no no-op do segundo round** (`win32_ext.c`:
  `strcat_s || strncpy_s -> return 0`): devolvia "sucesso" sem copiar byte nenhum. Implementado em
  `win32.c` (`crt_strncpy_s`, junto de `memcpy_s`/`strncpy`), com a semântica MSVC: `dst NULL`/`dstsz 0`
  → `EINVAL` sem escrever; `_TRUNCATE` → `dstsz-1` + NUL; senão `min(strlen,count)` e `ERANGE` (com
  `dst[0]=0`, nunca cópia parcial) quando não cabe. `strncpy_s` saiu do no-op do `win32_ext.c`.
- **Medido com `NCMSG=1 STRNCPYDBG=1` (2 rodadas, sid 0x5A/0x77)**: as três cópias do montador
  `0x82b82f` passam pelo handler (`idx=341`, sites `0x82b869`/`0x82b888`/`0x82b8df`, três retornos 0):
  4 B e 32 B vindos das `std::string` vazias (`arg2`/`arg3`) agora começam em **00** (eram `02` e `e0`),
  e o terceiro bloco de 32 B leva **`"mods/bfheroes"`** — a fonte dele é a string das settings em
  `0x1003f38c`, **não** o `arg3`, como o R70 §2 já registrava (era `8c ec fe 05` de lixo). Diff do
  datagrama R70×R71: 57/78 bytes iguais, diferenças só nos três campos de `strncpy_s`.
- **Prova de que a cópia chegou ao fio** (`R71_check.py`, PASS 0 falhas nas duas rodadas): `bloco1(frame)
  == campo #2`, `bloco2(frame) == campo #3`, `arg3dword(frame) == campo #1`, byte a byte; framing
  intacto (tipo 1, magic `0x1002` em 12..43, 621 bits → 78 B). Handshake não regrediu: `connect` eax=0,
  `join`=1, resposta de 7 B `12 a0 05 00 00 00 00`, tipo 4 do cliente `a4 25` (0x5A) / `74 27` (0x77).
- **Teste direto do import (`STRNCPYSELFTEST=1`)**: chamada pelo próprio `win32_call` com o índice real
  e `esp+=4` (nargs 0). `("ABC", count 8, dstsz 8)` → 0 com `ABC\0` e `dst[4]` intacto; `count>=dstsz`
  → **34 (ERANGE)** com `dst[0]=0`; `_TRUNCATE` → `ABCDEFG`; `dstsz 0`/`dst NULL` → 22 (EINVAL).
  **Armadilha medida**: esse teste não pode rodar no `CRTSELFTEST` — ali `g_hk` ainda não existe e o
  `win32_call` faz `g_hk[idx]` com base NULL (SIGSEGV em `addr=0x155` = idx 341).
- **Baseline knobs OFF (2 rodadas)**: exit 0, **32** `host fault`, 0 `[missing]`, 35 `SettingsManager.`,
  367 `vsprintf_s`, 0 `[forcejoin]`, 0 `[nc]`, 0 `[strncpy_s]` — perfil igual ao R70.
- **Continua não determinístico, de propósito**: `strncpy_s` não preenche o resto do destino (só o NUL),
  então o campo de 32 B copiado de uma string vazia segue com resíduo de pilha depois do `00`. O que
  mudou é que **nenhuma cópia se perde em silêncio**. `strcat_s` continua no-op no `win32_ext.c` (sem
  call-site medido no boot) — pendência conhecida da mesma família.

## R72 — a thread do NetClient (0x82c2b9) liftada: o pump do cliente roda, recebe e responde (card t_f2ad6cc9)

Binário `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `a2af27b849d6f687e9c1aa27f54c05a1`**, 594 503 896 B
(R71: `72fd91d2…`, backup em `/tmp/bfh-crt.r71`). Evidência completa em `R72_EVIDENCIA.md`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto. Tocados: `missing_targets.txt`,
`sub_missing.c` (regenerado, aditivo), `win32_ext.c`, `dispatch.c`.

- **O lift**: `0x82c2b9` é função real (`push 0x10; mov eax,0xc5c33d; call __SEH_prolog4(0x8adf27)`,
  `GetCurrentThread`/`SetThreadPriority`, laço com `Wait(evento, 3 s)` → mutex `[nc+0x108]` →
  `call [eax+0x38]` = `NetClient::step` 0x82c55c → `ReleaseMutex`, condicionado a
  `[nc+0x110]==0`). Nunca entrou no lift porque **nenhum `call`/`jmp` a referencia** — o endereço só
  existe como imediato empilhado antes do `CreateThread` de `0x82c48b`. Liftado com `JTSWITCH=1`
  (52 insns / 7 blocos) via `missing_targets.txt` + `sub_missing.c`/`missing_install()` → `g_dtab`.
- **A thread não morre mais**: some o `[missing] tail dispatch a 0x0082c2b9` e o `[thread] end`
  imediato; amostrador não intrusivo (`R72_sample.py`, `g_cpureg` por `/proc/pid/mem`) pegou 169/180
  amostras em `eip=0x66d7bf`, gdb em `pthread_cond_timedwait` sob `sub_0082c2b9`.
- **Loop medido (`NCWAIT=1`, knob novo OFF por padrão)**: `Wait(0xa00005, 3000 ms)` → timeout
  `0x102` em 2000 ms (a HLE fatia em 2000), mutex `0xa00006` = `[nc+0x108]` pego na hora, `vt+0x38`
  uma vez, `ReleaseMutex`, ~2 s por volta.
- **O recv do pump é OUTRO slot**: o step lê em `0x82c772` com `call [eax+0x10]` → `0x787a10`
  (flag=0); a ponte do R70 cobria só `vt+0xc` = `0x787a22` (flag=1, o recv do step do connect). Os
  dois entram no MESMO transporte `0x787830`. Hook novo no `vt+0x10` (gated por `NCDBG`/`NCSEND`):
  `[nc] RX … [vt+0x10 pump]`.
- **Critério cumprido, com par no pcap**: com um tipo 2 injetado 6 s depois do accept
  (`R72_server.py`), o **pump** consome o datagrama, o handler `0x82bec6` roda dentro da thread e o
  cliente manda tipo 4 `a4 25`; `connect` continua 0 e `join` = 1. Estado vivo lido do objeto
  (`R72_guest.py`): `[nc+0x104]=1`, `[nc+0xd4]=buf`, `[nc+0xd8]=adapter`, `[nc+0x108]=mutex`,
  `[nc+0x110]=0`; vtable do NetClient `0x00e6c434` com `+0x38 = 0x82c55c`.
- **Tipo 5 não gera envio**: corpo zerado (`a5 05 00…`) é consumido pelo pump e nada sai — falta o
  layout do corpo para saber o que ele valida. Não há ID a registrar por invenção.
- **Efeito medido do accept duplicado**: o cliente responde tipo 4 e o NetClient é **destruído**
  (`0x82bc17` → `0x82b6cf` → `0x82b508`); a thread sai limpa (`eax=0`). Prova por eliminação: a única
  instrução do `.text` que grava 1 em `[NetClient+0x110]` é `0x82b525` (`R72_scan0110.py`, 3
  ocorrências no total, só uma com 1). Sem injecção a thread não termina em 60 s.
- **A segunda parede caiu**: `0x4b8b07` não é função — é thunk `add ecx,0x300; jmp *0x12b9520`
  (`MSVCP90!std::string::operator=`), slot `[eax+0x16c]` de `0x409380`. Regra nova no `dispatch.c`
  (`81 <modrm reg=000> imm32 ; ff 25 <slot>` → aplica o add e re-despacha): o `[missing]` de
  `0x004093b1` sumiu e o log mostra `[thunk] 0x004b8b07: add r1,0x300; jmp *0x012b9520 -> 0xf00000ce`.
- **Baseline knobs OFF (2 rodadas)**: exit 0, **32** `host fault`, 0 `[missing]`, 35
  `SettingsManager.`, 367 `vsprintf_s`, 0 `[forcejoin]`, 0 `[nc]`, 0 `[ncwait]` — perfil do R71.
- **Armadilha medida**: `SIGUSR1` mata o processo neste binário (o handler de `win32_init` não está
  efetivo); e o filho do `timeout` **sobrevive** ao kill do wrapper — `pkill -9 -x exe` no fim.
- **Continua aberto**: o transporte do pump (`0x787830` → `0x7b5cd3`, singleton `0x11fcce0` nulo) só
  recebe pela ponte; quem pede a destruição do NetClient depois de um accept duplicado; e o layout do
  corpo dos tipos ≠ 2/4.

## R101 (2026-11-24) — o `sysf/Goodbye` é o NOSSO `FORCEJOIN_QUIT`; o `connect=0` precisa do CHALLENGE no 2º socket (card t_66db0ab8)

Binário final `/tmp/bfh-crt` **md5 `58552661c4dae8ae07cdb2679339610b`** (594 657 368 B; cadeia
`435f727b…` → `9f288414…` → `58552661…`). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` intacto. Evidência completa em **`R101_EVIDENCIA.md`**; receita
atualizada em **`RECEITA_INTEGRACAO.md` (Variante C — o servidor certo é o `R100_server.py`, não o
`R83_server.py`, e `MAPA=4 MAPB=4` é obrigatório)**. Script: `R101_pair.sh`.

- **PERGUNTA 1 respondida (medida):** o tipo 1 (78 B) repetido é **reenvio por silêncio**, não rejeição
  do ACCEPT. O cliente abre **dois** sockets e manda o MESMO connect nos dois: #1 = transporte (o
  dispatch GM `0x8e9365` lê e o ACCEPT de 37 B vira `GM: Received host hello.`), #2 = a **ponte** do
  `NetClient` (é ali que o step `0x82bfa5` faz o recv, a5=`0x1388`=5000 ms). Sem o **CHALLENGE classe 2
  (7 B)** no socket #2 o step devolve `eax=0x12` em **1503 de 1504** chamadas, `[NetClient+0xb8]`
  (decrementado em `0x82c1b8`) chega a 0 e `0x82c0c4` faz `push 4` → 3 reenvios por socket (~3 s).
  Com o CHALLENGE: **1 chamada, `eax=0`**, `+0xb8` intacto. Conserto **só no servidor**:
  `R100_server.py` agora faz o handshake **por socket** (ACCEPT no 1º, CHALLENGE nos demais).
- **PERGUNTA 2 respondida (medida, com A/B):** o `sysf/Goodbye` **não é** ramo de timeout do cliente —
  é o aviso de saída **normal** (razão 5 = `GOODBYE_CLIENT_NORMAL`) emitido no teardown que o **próprio
  runtime** provoca: `FORCEJOIN_QUIT` está **ligado por default** e escreve `[BF2Engine+0x48]=1` assim
  que `0x408d3b` (join) retorna. Ordem medida: `connect eax=4` → `join eax=0` → `quit: [BF2Engine+0x48]=1`
  → `[netop] datagrama 61 B (tag=0x66737973)` = `TXN=Goodbye\nreason=GOODBYE_CLIENT_NORMAL\nmessage=n/a\n`
  → `conn broken`. Construtor `0x8cea56` (`cmp [ebp+0xc],5`; literal `0xe8f6cc`), montador do txn
  `0x8ce4d7` (`mov [esi+0x18],0x66737973` em `0x8ce4ee`, `push 0xe8d2fc` = `"TXN"`), despacho por tag
  `0x8f75e7`, notificador `0x8f786b` ("conn broken", `0xe94e7c`). **A/B:** `FORCEJOIN_QUIT=0` → 0
  Goodbye, 0 "conn broken", cliente vivo os 200 s.
- **GATE (b) CUMPRIDO (R105A/R106A, binário final):** `connect eax=0x00000000` (1 chamada),
  `GM: Received host hello.`, tráfego 2×t1(78 B) 2×t4(`74 26`) 2×t15(13 B) 20-23×t7(12 B, ~2 s)
  6-7×t3 sysf MemCheck(29 B) — 42 datagramas, último em +104,5 s, cliente vivo 200 s, `present=1380`.
  PNGs novos: `frame_0400.png` md5 **`f3a177d8cddae706bdef22ede7c9df42`** (`present 400: 12 draws,
  129988 tris`), `frame_0900/1400.png` md5 **`b787881f5900e17fe7f7ae8518ff1d82`** (`900: 15 draws,
  317692 tris`; `1400: 15 draws, 615692 tris`) — todos ≠ `d9ec33d3…`. Cópias em `R101_match6/`.
- **2 consertos no runtime (medidos):** (a) `net_guest_call` recusava as pilhas de thread do guest
  (`esp=0x602fef78`, janela era `<0x06000000`) → o tick `0x8ed509` não rodava no pump e **nenhum GM
  era despachado**; janela agora `<0x70000000` → o GM inteiro passa. (b) `nc_recv2_hook` sem datagrama
  devolve `SOCKET_ERROR` (o corpo do jogo devolvia 0 e o step parseava o buffer velho).
- **BÔNUS medido (R103A/R104A, com `SCRIPT="0.5:3:…,1.0:5:…,1.5:9:80000000"` e o registro canônico de
  44 B do R86):** o cliente consome o GM completo — `Received roster element` (`1 of 1`), `join`,
  `join complete for player 0`, **`Sent roster ack to host`** (tipo 4, `84`).
- **MURO NOVO (card t_718a8c90), com endereço:** depois do roster ack o wrapper `0x82c4db` volta a
  chamar o step `0x82bfa5` e ele **re-parseia o reader velho** (`[nc+0xfc]`, ainda com o CHALLENGE):
  `0x8492e9 → class=2 → 0x82bec6 → respondedor 0x82b363` manda `74 xx` **~11 500×/s** (`R103A`
  750 380 datagramas em 171 s; `R104A` 1 552 863 em 181 s), sem frames. Devolver `-1` no recv **não**
  para o laço (o parse é do próprio `0x82bfa5`). Pista para o mapa: o cliente **descarta** o txn FESL
  `<-U EGAM {TID=9, GID=1, LID=1, … PORT=18567}` com *"Unknown inbound txn (tid 9 not found)"*.

### R101 addendum — binário final, ACCEPT3 e o muro real (mesmo card)

- **Binário final `/tmp/bfh-crt` md5 `c6a9b1cbdb200c4f7a195d4189add8b4`** (594 657 360 B). Rodada
  canônica do gate com ele: **`R119A`** — `connect -> eax=0x00000000` (1 chamada), `GM: Received host
  hello.`, **0** "forcejoin quit"/"conn broken"/Goodbye, tráfego **42 datagramas** (2×t1 78 B, 2×t4 2 B,
  2×t15 13 B, 24×t7 12 B, 6×t5 6 B, 6×t3 sysf MemCheck 29 B, último em t=+96,4 s), PNGs
  `frame_0400` f3a177d8… (`12 draws, 129856 tris`) e `frame_0900/1400` b787881f… (`15 draws,
  316900/614900 tris`). **Sem laço.**
- **`ACCEPT3` (responder a classe 4 com o ACCEPT classe 3) é ARMADILHA**: o 1º byte `0x83` faz o
  dispatch GM lê-lo como **TIPO 3** ("GM: Received roster element"), e não para o laço. Knob criado no
  `R100_server.py` e deixado **OFF por default**.
- **O laço do `74 xx` NÃO é o connect step** (`ENTRADA 0x82bfa5` = 1) e **não** é nenhum dos dois slots
  de recv que a HLE cobre: backtrace do `SEND` de 2 B (R113A) mostra
  `0x82b363` ← `0x82bec6` ← **`NetClient::step 0x82c55c`** em `0x82c74e`, logo após classificar em
  `0x82c6f3`, e esse ramo só roda com `recv > 0` (`0x82c779 jg 0x82c64f`). Descartados por medição:
  devolver `-1` no `vt+0x10` sem chamar o corpo (R108A), pump silencioso (R109A), `vt+0xc` respondendo
  sozinho (R114A), ACCEPT3 (R110A/R111A). → o `recv > 0` vem de um **terceiro** caminho; o próximo
  passo é imprimir no step `[esi+0xd8]` + vt`[0xc]/[0x10]/[0x14]` no instante do laço.
- Registro do erro de leitura que eu cometi e corrigi: os `TYPE lido pelo dispatch: 0x00 ×4` do hello
  **não** são desalinhamento de stream — são os campos `i8` do corpo (todos 0) lidos pelo handler; e os
  "roster element" extras do R112A eram os ACCEPT3, não um tipo 9 virando tipo 3.

### R101 addendum 2 — o laço por dentro (R117A/R118A)

Estado constante em todas as voltas (medido no wrapper do classificador `0x8492e9`, `NCPARSE=1`):

```
esi(nc)=0x1472f3a0   ebx(comprimento passado ao classificador)=0x14872900   <- PONTEIRO, não comprimento
[nc+0xd8]=0x14814930 vt=0x00e36c7c  vt[c]=0x00787a22 vt[10]=0x00787a10 vt[14]=0x00787a06 vt[18]=0x00787719
[nc+0xd4]=0x147989f0 (buffer)  [nc+0xfc]=0x14799030 (reader)  [nc+0x104]=01  [nc+0xc0]=0
RECVPUMP: ret=0xe57ae36a (endereço de HOST, não 0x82c7xx)  len=1472  -> eax=-1
```

Consequências para o próximo card: (1) o leitor nasce com tamanho lixo (`bits=0xA43B0000`) porque `ebx`
não é comprimento — o conserto pode ser em `0x82c6cd` (`0x81408c(reader, buf, ebx)`); (2) o recv que
devolve `> 0` é alcançado por uma **chamada injetada pela HLE** (ret de host), então mexer nos hooks
`vt+0xc`/`vt+0x10` não o atinge: é preciso achar o `net_guest_call` que entra em `0x787a10` nesse
contexto (`tx_drive_tick`/`0x8ed509`, `netop_*` ou `netop_postjoin`).

## R120 (2026-11-24) — o laço do `74 xx` era o `eax` do TICK lido como comprimento; `client.zip` MONTA (card t_718a8c90)

Binário `/tmp/bfh-crt` **md5 `2634e2b35c6d650d0d0dd09ba3e741e9`** (594 661 648 B);
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto. Evidência completa em
**`R120_EVIDENCIA.md`**; rodada canônica `R128A` (`R120_pair.sh`, `SCRIPT` GM completo + `FORCELEVEL`).

- **CAUSA RAIZ DO LAÇO (fechada, com prova)**: `net_guest_call` **não restaura `c->eax`**. O
  `nc_recv2_hook` (vt+0x10, o recv do `NetClient::step`) fazia `c->eax = -1`, imprimia e então chamava
  `tx_drive_tick` (0x8ed509) — que deixava em `eax` **o retorno do tick**, um ponteiro de heap
  (`0x14872900`, constante). O step faz `0x82c775 mov ebx,eax` + `0x82c779 jg 0x82c64f` → parse; o reader
  (`0x81408c`) nasce com `len = ponteiro` (`bits=0xA43B0000`) e relê o buffer velho do CHALLENGE
  (classe 2) → `0x82bec6` → `0x82b363` remanda `74 xx`, **dentro do mesmo step**. Conserto: preservar
  `eax` em volta de `tx_drive_tick`/`nc_tick_if_pending` e devolver o comprimento do corpo do jogo (ou
  `SOCKET_ERROR`). Medido: **40 datagramas/200 s** (era 750 380/171 s e 1 552 863/181 s) e **1** único
  `0x8492e9` (`bits=56` = o CHALLENGE real).
- **MAPA**: `GameClient` (`[0x116e390]`, vt `0x00d6fb64`) **não tem loadLevel** — o slot +0x20 é o stub
  `0x46d743` (`xor al,al; ret 4`); o `loadLevel` verdadeiro (`0x4e8f5f`) mora na vtable `0xd6bf44` do
  `Game` do servidor. O carregador é `LevelManager::startLevel 0x51415e` (`[0x116f628]->vt[0x14]`), knob
  novo `FORCELEVEL` (+`_AT`/`_NAME`/`_DED`). Com ele o `startLevel` **monta os dois archives** —
  `[mount] archive(0x805922) … client.zip -> eax=0x152f6150` (ZipArchive) — e o cliente entra na **tela de
  carregamento** (`06_bgLoading.png`), PNG novo **`e4f663df9122903e8215596b3693e8da`** (382 092 B,
  31 946 cores, `present 900: 46 draws, 417 420 tris`; antes 15 draws/316 900 e md5 `b787881f…`).
  Os `ClientArchives.con`/`ServerArchives.con` do nível **não são necessários** (A/B R124A×R128A).
- **MURO SEGUINTE (com endereço)**: **BLKTRACE** em `sub_0051415e` (cópia instrumentada
  `/tmp/shard_0047_instrumented.c`; árvore `gen/all2` e `.o` restaurados) mostra o caminho
  `… 514939 → 5149ac (ramo cliente) → 5149b5 → 514b5a → 514bba → 514902 (xor al,al)`. O teste que mata:
  `0x514b98 call [ebx+0x374]` = **`LevelManager::loadTemplates("Objects/")` 0x515578** devolve **0** →
  `0x514b9e neg/sbb/inc` → `[ebp+0x1b]=1` → `0x514bb8 je` não é tomado → `0x514bba` → `return 0`.
  Antes disso rodam `[ebx+0x380]=0x50ebd4` e o print `"Loading Templates.."` (`0xd75b44`). Suspeita a
  confirmar: com `client.zip` montado no prefixo `Levels/seaside_skirmish`, a resolução de `Objects/`
  pode cair no archive do nível (vazio) em vez de `mods/bfheroes/Objects_client.zip`.
- **Pendência lateral**: `MAPADD` no **cliente** devolve `al=0` (`count 0 -> 0`; no dedicado funciona) —
  não bloqueia o `startLevel`, mas bloqueia o caminho `Game::loadLevel` → `MapList::current`.

## R139 (2026-11-24) — `startLevel` RECEBE o nome (medido byte a byte); era o `ebx` perdido, e agora falta o CHAMADOR (card t_8aec2556)

Binário final `/tmp/bfh-crt` **md5 `6bbb9f7fb2bcf21c498d8cf587bce01e`** (594 661 792 B); árvore de shard
restaurada (`shard_0047.o` = `.pristine2`, md5 `ba691565c857860649ae9a42c2ee0126`);
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` intacto. Evidência completa em
**`R139_EVIDENCIA.md`**; rodada canônica **`R137A`** (`LVLSTACK=1 FORCELEVEL_GAP=0x8000
FORCELEVEL_MODE=gpm_tdm LEVELDBG=1`).

- **O nome CHEGA (medido, não inferido)**: `startLevel` lê `arg1` em `0x51417f` (`mov edi,[ebp+0x7c]`),
  tira a `/` final com `substr(0,size-1)` (`0x51436c` lê `_Mysize` em **+0x14** — layout do
  `msvcp_str.c`: `_Bx`@+4, size@+0x14, cap@+0x18) e guarda em `this+0x1dc`. Dump de 32 B do objeto na
  **entrada e na saída**: `size=24 cap=31 text="Levels/seaside_skirmish/"`.
- **O `level=""` era a NOSSA medição**: o wrapper imprimia depois da chamada e o rascunho do chamador
  (`esp-0x1800`) é sobrescrito pela pilha do guest. Knob `FORCELEVEL_GAP=0x8000` (+`mem_commit`)
  mantém o objeto inteiro; é o que corrige os leitores tardios `0x514972/0x514995/0x514d5b`.
- **O que fazia `al=0` era `ebx` (this) perdido**: `CALLTRACE` mostra `site=0x514b64 -> 0` e
  `site=0x514b9e -> 0`; `BFHSITE=0x514b9e` dá `this=00000014 vtbl=0 target=0`; `BFHREG=ebx,...` vê
  `0x1472ce00 -> 0x011dbcf0 -> 0x14` no site `0x514809`. É a família `?sputn@` sem o `ret 8` que o
  `msvcp_str.c` já documenta: **`LVLSTACK=1`** conserta ⇒ `loadTemplates("Objects/") -> al=1` e
  **`startLevel -> al=1`** (BLKTRACE: caminho até `0x515560` e epílogo `0x51490e`).
- **Mount (item 3 do card)**: é o próprio `startLevel` — `[0x11d99d0]->vt+0x7c("<lvl>/server.zip",
  prefix=this+0x1dc, 1)` em `0x5143cc` e `"<lvl>/client.zip"` em `0x514592`; `al=80` é o **byte baixo do
  ponteiro do ZipArchive** (medido `al=176`/`al=0` com eax≠0 = montado), não status.
- **Layout do nível**: `client.zip` = 142 entradas (**122 .dds, 15 .mesh**, 0 `.con`); os `.con` do
  nível estão no **`server.zip`** (`Init.con`, `Terrain.con`, `CompiledRoads.con`, `Heightdata.con`,
  `GameModes/gpm_*/16/…`). O `startLevel` monta os dois no prefixo `Levels/seaside_skirmish`, então
  eles resolvem — mas o caminho do modo saía `GameModes//16/` (nome do modo **vazio** no cliente:
  `GameClient vt+0xf8` com `sz=0`). Knob novo **`FORCELEVEL_MODE=gpm_tdm`** ⇒ `GameModes/gpm_tdm/16/`
  e os `CANNOT OPEN` desses dois `.con` **desaparecem**.
- **MURO NOVO**: o `startLevel` completa (`al=1`) mas quem ativa o mundo é o **chamador**
  `Game::loadLevel` (0x4e8f5f) — e o `GameClient` não tem esse slot (`vt+0x20 = 0x46d743`). Sintoma: o
  render para em `present 1400` (`[thread] end tid=105`) e o PNG continua a **UI** (`e4f663df…`,
  31 946 cores). Próximo card: (1) `MAPADD` no cliente; (2) portar os passos pós-`startLevel` de
  `0x4e8f5f` para o cliente; (3) para o sinal de mesh, instrumentar o **leitor** de mesh — o engine lê
  do ZipArchive em memória e **não** passa pelo `CreateFile`, então "0 linhas .mesh" não prova nada.

## R144 (2026-11-24) — `Game::loadLevel` mapeado e EXECUTADO no cliente com o `this` certo; `MAPADD` FECHADO (card t_ecf4d30e)

Binário **`/tmp/bfh-crt` md5 `bb2143dc…`** (594 665 936 B); `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` intacto. Evidência completa em **`R144_EVIDENCIA.md`**.
Rodadas: `R140A` (GTRACE), `R141A` (`MAPADDDBG=1`), `R143A`/`R144A` (`FORCELEVEL_GAME=1`).

- **`Game::loadLevel` 0x4e8f5f desmontado inteiro, com endereço** (`R144_EVIDENCIA.md` §1): pré
  (`[this+0x110]=1` em `0x4e9006`, GameLogic `0x44de04` em `0x4e9010`, `0x406d2a` em `0x4e9049`,
  MapList `0x48dad6/0x48da8e/0x48db1b`, cvars `GSLevelDirectory`/`GSMaxNrOfPlayers`, `[0x116e390]->vt+0x100`
  em `0x4e916e`) → **`startLevel` em `0x4e9259`** → pós (`0x4e92b4`: cinco `[0x11df164]->vt+0x14`,
  `0x4e4f3c` em `0x4e931c`, **`[this+0x110]=2` em `0x4e9348`**, e o epílogo de falha `0x4e9263` →
  `0x4e1a9e` = `xor al,al`). O "mundo ativado" é literalmente `[game+0x110]=2`.
- **`MAPADD` FECHADO (causa raiz medida)**: `MapList::add` 0x48e15d recusava porque o gate `0x48d051`
  pede `[0x116e390]->QueryInterface(*[0xd3a704])` = id **0x1d4c1**; `Game` (0x4f0345) responde com
  `this+0xa8`, `GameClient` (0x4f4a00) só aceita 1/0x1d4c0/0x1d4c2 → 0. O **4º argumento** do add é o
  override (`0x48e195 [esi+0x84]=flag`); knob **`MAPADDFLAG`** (default 1) ⇒
  `flag=1 -> al=1 count 0 -> 1` (medido `R143A`/`R144A`). `R141A` já tinha provado que o **find**
  devolvia 1 — o problema nunca foi o find.
- **`this` certo = `Game` (vt `0xd6bf44`), não o `GameClient`**: `Game` = ctor `0x4e97e4` (`push 0x208`),
  `GameClient` = `0x4f0ee5` (`push 0x178`), e `loadLevel` escreve `[this+0x1bd]`. A rodada `R142A` do
  knob `FORCELEVEL_FULL` (que passa o `GameClient`) produziu enxurrada de `[fatal] host fault` — é o
  estouro do objeto, não um bug do engine. Criação pela factory do próprio engine: **`0x44ea40`**
  (`dice.bf.gameServer`) com `ecx=1, edx=0` ⇒ `Game*` (medido `vt=0x00d6bf44`).
- **O carregador do PRÓPRIO cliente está DORMENTE** (`GTRACE` no `R140A`): `LevelManager` (vt `0xd721b4`)
  slot `+0x20 = 0x4ff568` (tick) → `0x4fb1d9` → **`0x4fa43c`** (`loadLevelClient`) → `[0x116e390]->vt+0x20`;
  **nenhuma** das quatro funções (`0x4ff568/0x4fb1d9/0x4fa43c/0x4e8f5f`) foi chamada na rodada inteira.
  Os únicos sítios que chamam o tick são `0x4e78a2` e `0x6b3680`.
- **MURO NOVO (medido, com endereço)**: com `FORCELEVEL_GAME=1` o `loadLevel` roda e chega ao init do
  GameLogic, que abre os shaders (`FILEDBG=1`: `shaders/skydome.fx`, `staticmesh.fx`, `bundledmesh.fx`,
  `trail.fx`, `RaShaderBM.mfx`) — e **trava dentro do RendDX9 liftado**: `sub_7002d246` (via
  `0x700289d6` / `0x700289d1`) entra num **buffer que cresce ~1,5× por passo**
  (`[heap] BIG alloc` 19,6 → 29,4 → 44,1 → 66,1 → … → **148,8 MB** ⇒ `arena exhausted`), o render morre
  (`[thread] end tid=101`, `present` para em **400**) e `loadLevel` **nunca retorna** (nem chega ao
  `0x4e9259`/mount). `?swap@?$basic_string` está `UNIMPLEMENTED` (vem de `0x7002d02b`): handler no topo
  de `msvcp90_call` foi **tentado e revertido** — não mudou o crescimento (série idêntica) e furou a
  guarda `not_a_string` (`msvcp_str.c:562`), quebrando o boot (`exit(666)`, 48 929 imports). Baseline
  re-medido depois do revert: binário novo × `r119`, mesma invocação ⇒ logs **idênticos** exceto ASLR
  (`exit(666)`, 48 929 imports nos dois) — nenhum knob deste card altera o baseline.
- Knobs novos: `FORCELEVEL_GAME`, `FORCELEVEL_LM`, `FORCELEVEL_GAMENAME`, `MAPADDFLAG`.
  Observação sem causa: no BIG alloc o `[0x11d99d0]` (FileManager) aparece apontando para o **ZipArchive
  do nível** (`vt 0xe6250c`).
- **Tentativa extra (`FORCELEVEL_FULL=1`, rodada `R142A`)**: chamar o CHAMADOR inteiro
  `Game::loadLevel 0x4e8f5f(this=GameClient, &level)` leva o cliente para dentro do **init de
  render/shader do RendDX9** (`#define RAPATH`, `FILTER_STM_*`), bem além do `startLevel`, e para em
  outro subsistema: o compilador de shader do D3DX aloca 19,5 MB, 29,4 MB e depois pede **148,8 MB**
  e estoura o arena do heap do guest (`BFH_HEAP_BASE..0x2F000000`, limitado em cima pelo
  `COM_BASE 0x30000000`); junto aparece `refusing string object at 0x012b8018 (import area)`.
  Conclusão: o mundo depende do init de render, não do `startLevel`. Detalhe do método: a rodada
  `R141A` foi morta por `pkill` de outro worker (violação do 1 writer); a `R142A` é a válida.

## R145 (2026-11-24) — o buffer de 148,8 MB era o `Elements` do `D3DXPARAMETER_DESC` (HLE com handle/desc trocados); `loadLevel` RETORNA e o nível fica ATIVO (card t_1761e352)

Binário de gate **`/tmp/bfh-crt` md5 `aef767ff4f507665567ddd2e9dd87597`** (build `OUT=/tmp/bfh-r155
./build_f3d.sh`). Evidência completa em `R145_EVIDENCIA.md`; A/B em `/tmp/R152A_client.log` (pré-fix)
e `/tmp/R146A_client.log` / `/tmp/R156A_client.log` (pós-fix). `python/bf2/__init__.py` e
`/tmp/bfhobj4/shard_0047.o` intactos.

- **CAUSA RAIZ (medida, não inferida)**: o laço `push_back` que estoura o arena é
  `RendDX9 RVA 0x2067181` → `vector<std::string>::push_back` (`0x202dd49`) → `_Insert_n`
  (`0x202d717`, elemento **0x1c = sizeof(std::string)**, crescimento `cap+cap/2` como no lift,
  `0x202d768..0x202d77a`) → `_Buy` (`0x202c7d2`, `imul 0x1c`) → operator new (`ret=0x202d787` /
  `0x202c7e7`). As capacidades do log, em elementos de 28 B, dão **exatamente** 19 597 564 /
  29 396 332 / 44 094 484 / 66 141 712 / 148 818 852. O limite do laço é
  `[ebp+0x50] = desc + 0x18 = D3DXPARAMETER_DESC.Elements` (desc `0x05fedb34`, ebp `0x05fedafc`
  — este ebp é o que o próprio `[heap]` imprime).
- **BUG DO HLE (`com.c`, `fx_call`)**: `GetParameterDesc/GetTechniqueDesc/GetPassDesc/
  GetFunctionDesc/GetString` têm assinatura `(HANDLE, DESC*|LPCSTR*)`; o código tratava `a1` como
  descritor e `a2` como handle. Medido no `R145A` com `D3DXFXLG=1`:
  `GetParameterDesc self=3000ac90 a1=3000ad00 a2=05fedb34` e, em seguida,
  `GetParameterElement a2=0,1,2,…` + `GetString a1=3000ad20,0,0,…` sem fim. Ou seja: o descritor do
  chamador **nunca era escrito** (Elements = lixo da pilha) e o `GetString` escrevia o NULL **no
  handle** (é a origem do `refusing string object at 0x012b8018` do R144A). Corrigidos os 5 slots.
- **A/B com só o `com.c` diferente**: pré-fix (`7335e78b`) → 4 `BIG alloc` e
  `arena exhausted (+148818852)`, sem mount; pós-fix → **0** `BIG alloc`, **3** `D3DXCreateEffectCompiler`
  (2871/2015/2595 B), `[pack] Effects_server.zip` monta, `[maplist] current -> "seaside_skirmish"`.
- **MURO 2 nomeado e fechado por knob**: o **cliente não chama `Py_Initialize`** (`Py_IsInitialized=0`;
  `dice_py` só mapeado + `DllMain`), então o `PyImport_ImportModule` do caminho do nível (exe
  `0x490530`) morre em `PyThreadState_Get` (`dice_py 0x7082c920` = RVA `0x2c920`; global
  `_PyThreadState_Current` = guest **`0x70976430`**, conferido no lift: `shard_0005.c` sub_7082c920 e
  `shard_0006.c` sub_7082c940) → `Py_FatalError` → `abort`. `PYINIT=1` chama `0x70830610`/`0x70830620`
  e o Python passa a funcionar (sobra só `ImportError No module named host`, que é do servidor).
- **MURO 3 nomeado**: `loadLevel` monta `GSLevelDirectory + "/" + arg` e no cliente a cvar já é
  `Levels/`, então `FORCELEVEL_GAMENAME` tem de ser **`seaside_skirmish`** (sem prefixo e sem barra
  final); com o default `Levels/seaside_skirmish/` sai `Levels/Levels/seaside_skirmish//` e
  `startLevel -> al=0`.
- **GATE**: `[mount] archive` de `server.zip`/`client.zip` **OK** (`al=96`/`al=176`),
  `startLevel -> al=1`, `[load] Game::loadLevel(0x4e8f5f) -> al=1` e **`[game+0x110]=2`** (mundo ativo,
  `0x4e9348`), `present` 1400 **OK**. O **PNG** ainda é o do front end (`e4f663df…`, o *mesmo* md5 do
  baseline sem `FORCELEVEL_GAME`, `R159A`) embora o mundo submeta 82 draws / 1,56 M tris (baseline:
  50 / 1,18 M) — muro novo: fechar o front end / trocar o estado de UI, e o `[fatal] host fault
  rdi=0` que para o render em ~1400 logo depois de `Ingame/Scoreboard/Optionbar/option_active0.tga`.
- **§5.5 do R144 fechada**: `[0x11d99d0]=0x100649b0 vt=0x00e6250c` é o FileSystem corrente
  (`vt+0x18=0x804abf` = open, já em R57/R61/R62) e **todo** `[file] open() this=0x100649b0` do log
  devolve `al=40`; o `vec(esi)` com `last==end` é um vetor cheio (`0x184d73ec-0x17226af0 = 0x12b08fc =
  19 597 564`, o tamanho pedido no BIG alloc seguinte). Nada corrompido.
- Sondas novas: `PYINIT`, `PYTS`. `GTRACE` não serve para estes caminhos (as chamadas do lift são
  diretas; só as indiretas passam pelo dispatch).

## R160 (2026-11-24) — o frame do gate é SÓ UI (82 quads, zero geometria de mundo) e o render não "para": o cliente entra em `GameClient::shutdown` e o laço de frame nunca volta (card t_e1db5f6d)

Binário de gate **`/tmp/bfh-crt` md5 `aef767ff4f507665567ddd2e9dd87597`**; builds de medida
`/tmp/bfh-r161…r170` (mesmo `build_f3d.sh`). Evidência completa em **`R160_EVIDENCIA.md`**. Rodadas:
R160A/R160B (gate + `GLLOG`/`FXTRACE`), R161A (`DRAWSEQ=1400`), R162A (`COMWHO`), R163A/R164A/R167A/R168A
(gdb preso no spin), R166A (`FAULTSTOP=400`), R169A (`NOQUIT120=1`), R170A (`SKIPSHUTDOWN=1`).
`python/bf2/__init__.py` e `shard_0047.o` intactos; nenhum shard instrumentado.

- **CORREÇÃO da medição do R145**: `g_tris` **não é zerado no present** (`metal_present` zera só
  `g_draws_since_present`) ⇒ os "1 564 186 tris" são **cumulativos desde o boot**. Com o knob novo
  **`DRAWSEQ=1400`** o frame 1400 tem **82 draws e TODOS são quads de UI já em clip space**
  (`z=0.500`, `w=1.000`, `n` 16..702, `SetStreamSource` stride 0x10 = só POSITION; `FXTRACE=1400` mostra
  309 chamadas de device e **zero** `SetVertexShaderConstantF`): **nenhuma geometria de mundo é
  submetida**. O PNG `e4f663df…` é a UI e mais nada — não é "mundo escondido atrás do menu". O que o
  `FORCELEVEL_GAME` acrescentou foi a **UI de jogo** (`Ingame/Scoreboard/Optionbar/option_active0.tga`).
- **O present não "para": o laço de frame vai para o shutdown.** Ordem medida em toda rodada: `present
  1400` → `[thread] end tid=105` (thread do NetClient, entry `0x0082c2b9`) → enxurrada de faults.
  `FAULTSTOP=400` (knob novo) imprime a pilha de retorno do guest dentro do spin:
  `0x004f260b (sub_004f2565 = GameClient::shutdown)` ← `0x004f31cb` (update do cliente, desvio em
  `0x4f31bc`: `cmp byte [esi+0x120],bl / je`) ← `0x0040fe28` (laço de frame).
- **Quem liga `[GameClient+0x120]`**: `sub_008e1e69` é um **handler de transação FESL** — compara
  `[esi+0x114]` com o `"TID"` da mensagem, formata `"IP"`(`0xe8bf1c`)/`"PORT"`(`0xe8bf14`) e faz
  `[+0x120]=1`. É a transação que manda o cliente para o servidor de jogo (a `EGAM … PORT=18567` do R101).
  Hipótese a medir: `[esi+0x114] == TID` casa por **0 == 0** (TID não registrado).
- **O `[fatal] host fault … rdi=0x0` NÃO é deref de NULL**: é `mov (%rax),%eax` em `sub_0069a970 + 0x3d9`
  (destrutor de container) com `rax = g_mem + índice selvagem` (fault `0x7ffed517cfff` = `g_mem` +
  `0xd5f7cfff`). Com gdb preso no rip (ASLR off: base `0x555555554000`): objeto de UI
  `[GameClient+0xc0] = 0x14870780` vt `0xde7f6c`**íntegro**, container em `obj+0x38` com
  **base `0x1487d140`, count 8**, vetor = 1 ponteiro + 7 NULLs — tudo **são**. O que está errado é o
  **`this`**: `0x006991e5 = 0x006991ad + 0x38`, e `0x006991ad` é **código** (dentro de `sub_006990dc`).
  Mecanismo: o corpo `0x6999f6` guarda `this` em `esi` e faz 5 chamadas virtuais **sem recarregar `esi`**;
  cada uma termina no **epílogo SEH compartilhado `0x8adfff`** (`pop ecx; pop edi; pop edi; pop esi; pop
  ebx; mov esp,ebp; pop ebp; push ecx; ret`) e **0x6999f6 não tem prólogo** (bytes `6a 04 b8 86 81 c3 00
  e8 …`, usa o `ebp` do chamador) ⇒ os pops leem a pilha do chamador e destroem `esi/ebx/edi` ⇒
  `lea edi,[esi+0x38]` calcula um endereço de código e o destrutor de container roda **~4·10⁹** iterações.
  (15 792 funções do lift terminam em `0x8adfff`; 15 477 não têm os `push ebx/esi/edi` no corpo liftado —
  classe de bug, detector sugerido no R160 §7.)
- **Dois experimentos negativos, com razão medida**: `NOQUIT120=1` (zerar `[+0x120]` a cada dispatch)
  **nunca vê o byte setado** — a escrita e o teste acontecem na mesma passagem do laço, sem import no
  meio; `SKIPSHUTDOWN=1` (patch de 1 byte `je→jmp` em `0x4f31c2` na imagem) é **inerte**: o corpo do
  update que roda é o **C liftado** (`sub_missing.c`), não a imagem. **Lição**: patch de byte no PE só
  afeta chamadas indiretas (dispatch); ramo liftado tem de mudar no `.c` do shard/`sub_missing.c`.
- **`SKIPSHUTDOWN=1` de verdade** (guard na chamada `sub_004f2565` dentro do corpo liftado de `0x4f3073`,
  `sub_missing.c` — o patch de byte na imagem é **inerte** para código AOT): o `present 1400` continua
  sendo o último e **não** há `thread end tid=105`; em vez disso o processo morre em
  `SIGSEGV addr=0xffffffffffffec59` dentro do **próprio** `sub_004f3073 (+0x77eb)`, com
  `eip=0x004f31b9 esp=0x05feed00 ebp=0x05feed94` e a pilha do laço de frame. Ou seja: **pular o shutdown
  não salva o laço** — o frame/registradores do cliente já estão corrompidos na transição (§4).
- Knobs novos: `FAULTSTOP`, `DRAWSEQ`, `NOQUIT120`, `SKIPSHUTDOWN`, `CRT=` no `R101_pair.sh`;
  `COMWHO` agora cobre `Draw*`; `DRAWDUMP` passa a dumpa 60 draws (era 6). Próximo card: guardar
  `sub_004f2565` no corpo liftado de `0x4f3073`, medir se o laço volta a apresentar e se o
  `LevelManager` do cliente acorda (`0x4ff568`/`0x4fb1d9`/`0x4fa43c`) — ver R160_EVIDENCIA §7.

## R180 (2026-11-24) — a corrupção de `esi`/`edi` do cliente é **`esp` derrapando 4 bytes por `oss << manip`** (HLE com `nargs=0`); o epílogo SEH `0x8adfff` restaura os callee-saved dos slots errados (card t_47cfc895)

Rodadas **R180A–R186A**; binário de gate `/tmp/bfh-crt` **intocado**, builds `/tmp/bfh-r180`/`r181`.
Evidência completa em **`R180_EVIDENCIA.md`**.

- **Correção do item 4 do R160 (método)**: o prólogo do MSVC `/GS`+SEH **não fica no corpo da função** —
  é uma chamada a `__EH_prolog3` (`0x8adf27`), que é quem faz `push ebx/esi/edi` e instala o frame
  (`ebp` XOR-ado com o cookie). Bytes em `0x6999f6`: `6a 04 / b8 86 81 c3 00 / e8 25 45 21 00` =
  `push 4; mov eax,0xc38186; call 0x8adf27`. Também **`0x69b118` não termina em `0x8adfff`** (é o
  deleting destructor). Auditoria nova **`tools/seh_epilogue_audit.py`**: 129 049 funções liftadas,
  **17 243** terminam no epílogo, **16 131** com frame próprio, **1 112** candidatas reais — e as
  amostradas (`0x47101a`, `0x4ad401`) **não são funções**: são blocos internos que entraram na fntab
  como entrada própria. A classe real é "fntab no meio da função", não "prólogo faltando".
- **Causa raiz medida (R185A)**: o alarme novo de container (`this` fora do heap) imprime `this=006991e5`
  (= `0x6991ad + 0x38`), `esi=006991ad`, `ebp-esp=0x38` (o frame do destrutor `0x6999f6` deveria dar
  `0x24` ⇒ **0x14 = 5 × 4 bytes de deriva**) e o `guest_backtrace` inteiro:
  `0x699ab7` (call do container) ← `0x69b120` (deleting dtor) ← **`0x4f260b` (`GameClient::shutdown`
  `0x4f2565`)** ← `0x4f31cb` (update) ← `0x40fe28` (laço de frame). A guarda de ABI no **mesmo frame**
  (`esp=05feecbc ebp=05feecdc`) mostra **`sub_006995c8` devolvendo `esi 14872410→006991ad`,
  `edi 1472a100→006991ad`, `ebx 00000000→4b448de7`**.
- **O mecanismo**: `sub_006995c8` é o *formatador* (conta itens e formata com um `basic_ostringstream`);
  no laço ele faz `PUSH32(0x6991ad)` e `call *0x12b93d4` = `MSVCP90!??6?$basic_ostream@DU…QAEAAV01@
  P6AAAVios_base@1@AAV21@@Z@Z` (`operator<<(ostream&, manipulator)`). `0x6991ad` é um **manipulator**
  (`ios_base& f(ios_base&)`, `and ecx,~0x1000; or ecx,0x2000`), logo o argumento fica na pilha.
  Em `msvcp_args.h` esse overload está com **`nargs=0`** (linhas 711/727/743 `>>` e **756/773/790** `<<`),
  e `win32.c` paga `c->esp += 4*e->nargs` ⇒ **o `esp` do chamador derrapa 4 bytes por chamada**;
  5 iterações = **0x14**. O `__EH_epilog3` faz `mov esp,ebp` (o frame do formatador fecha), mas antes
  **`pop edi/edi/esi/ebx` leem os 4 dwords errados** ⇒ o chamador `0x6999f6` recebe `esi`/`edi` =
  `0x6991ad`, `lea edi,[esi+0x38]` = **`0x6991e5` (código)** e `0x69a970` roda ~4·10⁹ iterações ⇒
  `present 1400` é o último. É a mesma família do `?sputn@` documentada em `msvcp_str.c:960`.
- **Conserto atrás de knob**: `win32.c` `MANIPARG=1` força `g_ms_nargs=1` para
  `P6AAAVios_base@1@AAV21@@Z@Z` (as seis variantes). **A/B (R186A)**: com `MANIPARG=1` a corrupção
  `0x6991ad` **desaparece** (0 alarmes de container, 0 violações de ABI), mas o gate para em
  `present 480` num spin de paginação (`sub_0085984e+0x8c4`, `rdi` +0x1000 por fault) ⇒ conserto
  correto e INSUFICIENTE para o gate; fica OFF por default (mesma política do `LVLSTACK`).
- **Item A do card (quem liga `[GameClient+0x120]`) segue ABERTO e com a hipótese enfraquecida**:
  `sub_008e1e69` está instrumentado (`TIDPROBE=1`) e **não foi chamado nenhuma vez** em
  R183A/R184A/R185A, embora `GameClient::shutdown` apareça na pilha ⇒ não é o handler 'ECHO' que liga o
  byte nessas rodadas. Próximo: `WATCHWRITE` na página de `[GameClient+0x120]` (endereço só existe em
  runtime — armar quando `[0x116e390]` ficar != 0) ou instrumentar o teste `0x4f31bc`.
- Instrumentos novos em **`t47_probe.c`** (OFF por default): `TIDPROBE`, `EPIRING`, `CSGUARD`,
  `DDTOR`; wrappers por `objcopy` em 8 shards (com `.pristine`), dump do anel no `FAULTSTOP`.
  `tools/iat_map.py` (IAT → `dll!símbolo`) e `tools/seh_epilogue_audit.py` (auditoria do epílogo).

## R199 (2026-11-24) — o laço de paginação em `sub_0085984e+0x8e4` é uma `std::string` de LIXO: o `operator<<(ostream&,const char*)` do exe devolve `esi/ebx/edi` trocados (card t_c539c993)

Rodadas **R190A–R199A**; builds `/tmp/bfh-r190..r199`; `/tmp/bfh-crt` intocado. Evidência em **`R199_EVIDENCIA.md`**.

- **O laço** (item 1 do card): `sub_0085984e` é o **escapador de mensagem** do EABackend, chamado por
  `sub_0078dda8` em `0x78de0d`/`0x78deae` com `ecx=&tmp_string`, `edx=esi+0x10` (e `esi+0x2c`). O corpo monta
  um `basic_ostringstream` e percorre a string de entrada com `for (cur = [ebp-0x18]; cur != end(); ++cur)`,
  trocando `\t \n \r " ' :` por escapes. **Cursor `[ebp-0x18]`, passo `+1`, limite = `MSVCP90!?end@basic_string`
  (0x12b957c)** — o rip que falha é a leitura do byte (`+0x8e4`) e o endereço anda 0x1000 por fault porque é
  travessia de página de uma varredura byte-a-byte (paging, não crash).
- **Causa raiz medida (classe 2 do card)**: `src` chega **lixo** (`907c2c32`, `56816f5f`, `06b19639`,
  `ca49367a`, `2011c93e` — desalinhado e diferente em cada rodada). `STRDUMP` mostra que ele tem de ser
  `this+0x40` de um objeto de heap válido (`this=0x14aef980`); `R3GUARD` nomeia o culpado em toda chamada:
  **`sub_004010d2`** (thunk `jmp 0x402f3a` = `operator<<(ostream&, const char*)` **do próprio exe**, prólogo
  `/GS`+EH `0x8adf5a`, epílogo `0x8adfff`) devolve `esi/ebx/edi` trocados (`esi f00000fe->a5f605e0`,
  `ebx 05fed3dc->05fed3f8`, `edi 05fed3f8->00000004`) e os valores que sobram são ponteiros de `.rdata`.
  `sub_0078dda8` guarda o `this` da mensagem em `esi` e o usa **depois** do call ⇒ `c->edx = esi+0x10` vira
  `.rdata` ⇒ o escapador percorre uma string que não existe (página zerada = sai na 1ª comparação; página com
  dado velho = laço infinito do R186A).
- **Conserto por A/B (`OPSAVEREG=1`, OFF por default)**: restaura os três callee-saved na fronteira de
  `sub_004010d2` — a mesma política do `msvcp_guarded` (win32.c:1828) para todo import do MSVCP90. **R199A**:
  `strfmt #0 src=14aeae80 heap` com `+0x18 = 0x0f` e `+0x20 = "BFHeroes Server"` (SSO) ⇒ o laço compara
  begin/end de **15 bytes** e **termina**; o cliente vai de `present 480` a **`present 1440`**, sem spin.
- **Segundo achado (medido, não consertado aqui)**: `tools/msvcp_ret.py` (novo) lê o `ret N` dos exports do
  `msvcp90.dll` real. `?begin@`/`?end@` = `ret 4` ⇒ `nargs` **1**, mas a tabela gerada diz **4** (12 B de
  over-pop por iteração no laço); `??6?...@H@Z` (int) = `ret 4` ⇒ **1** (a tabela diz 0, o `mang_nargs` já
  deriva 1); o manipulador = `ret 4` ⇒ **1** (o `mang_nargs` deriva 4 — é o que o `MANIPARG` corrige).
  Correção mecânica no `fix[]` do `win32.c`, para o próximo card.
- **Item 4**: `sub_0069a970` com `edi=0x6991e5` **não voltou** em nenhuma rodada com `MANIPARG=1`
  (0 alarmes de container, 0 violações de ABI do R180).
- **O que o gate AINDA não dá**: o PNG continua sendo a UI (15 draws, `b787881f…`/`f3a177d8…`) e não há
  `_compiled.mesh` no log — o muro agora é a ativação do mundo (o mesmo de R139/R160), não a corrupção.
- Instrumentos: `STRDUMP`, `R3GUARD`, `OPSAVEREG` (t47_probe.c), `FAULTMARK` (main.c), `IATWHO` com lista
  (win32.c), `REGRANGE` (já existia, usado no fluxo real). Hooks de objcopy novos: shards 0014/0037/0030/0020/
  0057/0058/0062/0044/0039. `tools/iat_map.py` corrigido (pula ILT sem VA/RVA válido).

## R200 (2026-11-24) — o `[ui-space]` era o NOSSO fallback com contador acumulado; o jogo não envia transform nenhum e a transição mata o laço (card t_a7f21738)

Binários de medida `/tmp/bfh-r200` (md5 `b74a3198a037dc0532ad5f8b5b5154b3`) e `/tmp/bfh-r201`; gate
`/tmp/bfh-crt` intocado. Rodadas R200A/R201A/R202A/R203A. Evidência completa em **`R200_EVIDENCIA.md`**.

- **CORREÇÃO da premissa**: `g_ui_draws` **nunca era zerado no present** — "16292 draws in ui space" era o
  RUN inteiro (1440 × ~11). Com `com_census_frame()` (reporta *e* zera a cada `Present`) o frame tem
  **15 draws / 596 tris, 13 no fallback 1/16 px**, e `bfh_gl.c` ganhou `g_tris_frame` (a linha
  `[gl] present N: X draws, Y tris` agora é do frame, não do boot).
- **O jogo não envia transform NENHUM** (§3 do R200): por frame, `SetTransform` VIEW/PROJECTION/WORLD = 0,
  `SetVertexShaderConstantF` = 0, `ID3DXEffect::SetMatrix*/SetVector*` = 0 em 1440 frames. O "16×" é o
  `GLUIORTHO` que o HLE sintetiza para o grid do rasterizador Flash; não é estado do jogo.
- **Quem escolhe UI × mundo é `prog && nel` (`com.c: draw_up`)** e nesta build é sempre função fixa:
  `vs=1 prog=yes` mas **`nel=0`** (stride 16, só POSITION) porque o programa é o stub vazio do
  `D3DXCompileShader` do HLE (`vs_3_0 + END`, sem `dcl_`). O caminho de shader é inalcançável por construção.
- **Cadeia do frame (BTAT=900)**: `DrawPrimitiveUP ← renddx9 sub_7018c493 ← sub_7018cc72 ← sub_7018cdab
  (SwiffRender) ← swiffplayer sub_705871b8 ← … ← exe sub_00406eca (front end)`. `rt=0` em todo frame:
  nenhum passe, nenhuma geometria de mundo submetida.
- **O muro do mundo é a TRANSIÇÃO, com gatilho reprodutível**: ela **só acontece com o clique em "OK"**, e
  aí é no frame do clique (R202A parou em 960, R203A em 1200 — 2/2). Sem clique não há transição: o laço
  só morre em `present ~1440` na enxurrada de faults (R180), sem `.con` e sem HUD. Ela grava `Soldiers/Default.con` + `mods/bfheroes/*.con`, carrega
  `Ingame/Scoreboard/Optionbar/option_active0.tga` e **para de apresentar** → enxurrada
  `[fatal] host fault … rdi=0x69a9a4 rsi=0x6991e5` (254 916 em R203A). A corrupção do R180 **continua viva**
  mesmo com `MANIPARG=1 OPSAVEREG=1`.
- Instrumentos novos (OFF por default onde faz ruído): `CENSUS` (linha por frame), `BTAT=<present>`
  (`guest_backtrace` no 1º draw de fallback daquele frame), captura de `SetTransform` por tipo+caller,
  contadores/matrizes de `SetVertexShaderConstantF` e de `ID3DXEffect::SetMatrix*`; `COMWHO` (já existia)
  cobre `Draw*`. Script de rodada: `R201_pair.sh`.
- **Gate: FAIL** — frames idênticos (`f3a177d8…`, `b787881f…`). O frame 1400 é preto + um painel vermelho
  com arte (sem texto dentro) + "OK" em (≈813,491): tela do front end. PASS exige a transição do §5
  devolver e o frame seguinte existir.
- **A cadeia da morte depois do clique (R204A, `FAULTMARK=20000`)**: `swiffplayer sub_705d1c29` (a ação do
  Flash) → `008b990e / 8b9971` → `sub_004f29fb` → **`GameClient::shutdown` (0x4f2565)** → deleting dtor
  `0x69b120` → `sub_006999f6` (formatador, deriva do manipulador do R180) → destrutor de container com
  `this=0x6991e5` (código) → 20 000 faults seguidos por página. O "OK" do diálogo do front end **é** o
  shutdown do GameClient; é o mesmo muro do R160 com o gatilho e a cadeia de chamada nomeados.
- **`DTORGUARD=1` (R205A/R206A, novo, OFF por default)**: o destrutor de container `0x69a970` recebe
  `this=0x6991e5` (**código**) e varre ~4e9 iterações. Um container cujo `this` não é heap não tem o que
  destruir: o guard registra o alarme e pula. Medido: com clique no "OK" + `DTORGUARD=1` o laço vai de
  `present 1440` (morto) para **`present 2920`**, e os frames viram o ciclo
  `título (f3a177d8) → diálogo (b787881f) → título → diálogo`. **O "OK" fecha o diálogo e VOLTA ao front end**:
  o diálogo é o aviso de que o cliente não está na partida (join do FORCEJOIN não mantido; EABackend:
  `Unknown inbound txn (tid 9 not found)`). O muro do mundo, portanto, não é render nem transição: **é o
  cliente não ficar na partida**. Continuação: card t_77212523.

## R210 (2026-11-24) — o `tid 9` é NOSSO e o cliente só o aceita se ELE tiver alocado o id 9 (`NETOPIMPL_TXN=9`); o clique sobrevive (`DTORGUARD`) e o laço vai a 3300 presents, mas o frame seguinte é o front end (card t_77212523)

Rodadas **R210A–R215A**, binário `/tmp/bfh-r205` (`1b4eb7900a177d5535b29e756f6be892`); `/tmp/bfh-crt`
intocado. Evidência completa em **`R210_EVIDENCIA.md`**; script novo **`R210_pair.sh`** (servidor com o
`SCRIPT` GM completo 3/5/9, `NETOPIMPL` sobrescrevível).

- **Quem manda o `EGAM {TID=9 … PORT=18567}`**: o **nosso HLE** (`netop_postjoin()`, `win32_ext.c`,
  `NETOPIMPL>=8`, texto `NETOPIMPL_REPLY_TEXT`) entregue em processo a `0x8f94b0`. O `R100_server.py` só
  manda ACCEPT (37 B), NPP CHALLENGE (7 B) e o `SCRIPT` — medido no `_server.log` das mesmas rodadas.
- **O caminho no backend (lift `fn_008f8000.c`)**: `0x8f94b0` monta a mensagem, o txn manager
  (`[port+0x24]`) extrai o `TID` **do texto** (`vt[8]`) e **`0x8f80e6` procura o id** no pool
  `[runner+0x2c .. +0x30]` (registros de `0x5c` B, id em `+0`, **128** slots = o
  `MaxDefaultSimultaneousTxnCount: 128` do dump do EABackend). Não achou → `0x8f95a3` imprime
  `0xe951c0` (`"Error: Unknown inbound txn (tid %d not found).  Dropping txn..."`) e descarta.
  Os ids vêm de `++[runner+0xc]` e **só** `0x8f8e75` (alcançado por `0x8f8f02`, o *submit* do cliente)
  grava `[rec]=id`: no fluxo canado `[runner+0xc]=0` — o cliente **nunca** alocou txn, então nenhuma
  resposta podia casar.
- **A/B que fecha**: `NETOPIMPL_TXN=9` (chama o alocador REAL do jogo 9×, sem semear nada na mão) →
  `[txndbg] allocate: +0xc=9`, `[printf] <-O EGAM {TID=9, …}` e `0x8f94b0 -> 0x00000000` (**aceito**,
  0 `Unknown inbound`). Sem o knob: `<-U EGAM`, a linha de erro (1×) e `0x8f94b0 -> 0x1`.
  **Mesmo binário dos dois lados** (`/tmp/bfh-r216`, md5 `03fdd864…`, sonda que só imprime o pool
  depois da entrega): com o knob o pool fica `#0..#7 = id 1..8` e o **nono registro (id 9) não está
  mais lá** — ele foi criado e **consumido/liberado** pelo caminho aceito (`0x8f8116`); sem o knob o
  pool fica todo `id=0` e o EGAM é descartado. Ou seja: com o id alocado, o backend **despacha e fecha**
  o `TID=9`; sem ele, descarta.
- **A transição sobrevive**: com clique em 920 + `DTORGUARD=1` o frame do clique **não** é o último —
  `present 920 → 940 → … → 3120` (R212A) e **3300** (R215A), 2/2. A cadeia do clique (R215A) é a do
  card: `swiffplayer 0x705d1c29` → `0x8b98e9/0x8b9957` → `0x66ef58` → `0xbc8c31` → `0xbd420f` →
  `0x958f52` → `0x78dd6a` → `GameClient::shutdown 0x4f2565` → deleting dtor `0x69b120` →
  destrutor de container com `this=0x006991e5` (o lixo do R180) → `DTORGUARD` pula.
- **Mas o frame seguinte é o front end**: 1000 = `d9ec33d3…` (pergaminho vazio), 1400 = `f3a177d8…`
  (título), 2000/2600 = `b787881f…` (o aviso com "OK" **volta**, ciclo). `[census]` do 1000 =
  `9 draws / 298 tris`; `shader=0` e `xform V=P=W=0` **em todos os frames até 3140**.
- **O join COMPLETA e some**: com o `SCRIPT` o cliente imprime `GM: Received join complete for player 0`
  + `GM: Sent roster ack to host` e a conexão chega a `estado[+0x14]=5` (R213A); o `0x8e9461` rebaixa
  `5 -> 3` na resposta do `MemCheck`. Mesmo assim o aviso volta e o front end continua desenhando.
- **Negativos medidos**: `NETOPIMPL=8` (entrega o EGAM sem o bloco `LVL9`) faz o `thread end tid=105`
  (NetClient) acontecer logo depois da entrega e o laço morre em `present 420` (R214A) ⇒ a combinação
  certa é **`NETOPIMPL=9` + `NETOPIMPL_TXN=9`**. O cliente **não** abre conexão nova para o "servidor de
  jogo" (o `_server.log` só vê 3 sockets: transporte/GM, ponte do NetClient, ServiceHub) e não há
  nenhuma linha de FESL (`18270`). `FORCELEVEL` (R213A): `MAPADD` ok (`count 0 -> 1`) mas
  `startLevel -> al=0` (sem `Levels/…` montado; não existe `Levels/` em `poc/game`).
- **Gate**: PASSA em (a) o laço segue depois do clique (920 → 3300) e em (b2) o `Unknown inbound txn`
  desaparece com `TID=9` alocado pelo cliente; **não** passa em `SetTransform(PROJECTION) != 0` nem em
  PNG novo (1000 = `d9ec33d3…`, já conhecido). Próximo: o aviso que reaparece (instrumentar o que roda
  depois que `0x8f94b0` aceita, `[rec+4]=2`) e o passo lobby→match que nunca cria o NetClient do match.

## R255 (2026-11-24) — o "aviso com OK" é o popup do próprio filme, com texto VAZIO; o `popup_ok` que mata o `GameClient` dispara sozinho em present 820 e só existe porque o join foi forçado ANTES dele (card t_05fd9e83)

Binário de medida **`/tmp/bfh-r217`** (`build_f3d.sh` incremental; `python/bf2/__init__.py`
`612c2296…` e shards intactos). Evidência completa em **`R255_EVIDENCIA.md`**. Rodadas R250A/R251A
(sonda), R252A (`/tmp/match25`, gate a 400), R253A (`+logIntoSoldier`), R254A (`/tmp/match27`,
`FORCEJOIN_AT=900`).

- **O filme fala**: knob novo **`TXTT=1`** (`win32_ext.c::txt_dbg`) dumpa todo texto que o
  `SwiffPlayer` monta — `mbstowcs` no call site **0x70583364** e a família `sprintf` com o call site
  **0x7058754a**, que é o `_vsnprintf` onde o ActionScript manda os `trace()`. Com isso a cadeia do
  front end saiu inteira, em ordem de present: `LOGIN` → `PopupHandler.showPopup` → `flowstate 1..6`
  (`Initializing/Connecting/Logging in account/Retrieving soldiers list/Downloading soldiers data/
  Waiting for soldiers data`) → `flowstate 100` + `Done!` → `showNoPopup` → `AfterLogin` →
  **`SOLDIERLOGINSTATUS: false`** → `PopupHandler::popup_default` → `SPLASH SCREEN` (present 20);
  depois `checkAutoLogin` → `soldier should go to character selection` → `autoLoginSoldier continues
  to flashmenu` (present 700).
- **O diálogo não tem mensagem**: em present 820 o filme chama o `_root.showPopup` (DEPRECATED) e
  imprime `<<<<<<<<<<<< ` + **`text = ''`** — o campo de texto do popup chega vazio; os únicos textos
  desenhados no 820 são `LinkButton` (x2). O painel que aparece no PNG é só arte + o link "OK".
- **O OK não é nosso**: na mesma passagem o filme imprime `-------------- popup_ok ---------------`
  (dispara sozinho) e `okPopupLinkButton.visible = false`. Esse `popup_ok` cai no handler do host
  `sub_004f29fb` (retorno `0x4f2ac9`) → `sub_004f2565 GameClient::shutdown`. O clique do card
  anterior chegava depois do estrago.
- **Causa origem medida por A/B no MESMO binário**: com `FORCEJOIN_AT=400` (o gate) o popup aparece e
  o cliente de jogo morre; com `FORCEJOIN_AT=900` o popup **não** aparece, `popup_ok` não roda,
  `GameClient` sobrevive e o filme popula a lista de heróis (`Number of soldiers: 1`, `Adding soldier
  name: POCHero`, `Soldier( mcSoldierEntry1 ) is selected`). Ou seja: o popup é a reação do front end
  ao `GameClient` criado embaixo dele — no jogo real esse `popup_ok` é inofensivo porque no menu não
  existe `GameClient`.
- **Resultado**: `FORCEJOIN_AT=900` sai do ciclo de imagens — md5 novo **`dc8d37e7…`** em
  900/1000/…/1600 (o ciclo `f3a177d8`/`b787881f`/`d9ec33d3` não repete) e o census muda de
  15 draws/13 ui/596 tris para **37 draws/28 ui/lines=4/656 tris**; `mat=0 V=0 P=0 W=0` seguem 0 (sem
  mundo). PNG: lista de heróis com `POC Hero` desenhado (`Soldier name` + `POCHero` no `mbstowcs`).
- **Correções na origem**: (1) Magma `POST /relationships/status/nucleus:1` — A/B de corpos:
  `<success></success>` **aceito** (nenhum "denied"), `<update><status>ACTIVE</status></update>` e o
  antigo `<relationship>…` dão `error: 6003 - N/A`; a variante 0 entrou no `magma_https.py` (não era a
  causa do popup: em R252A ela já estava no ar e o popup apareceu igual). (2) `+logIntoSoldier 1
  +eaAccountName/Password` (R253A): **negativo** — `SOLDIERLOGINSTATUS` continua `false`.
- **Script novo**: `R253_pair.sh` (`R210_pair.sh` com `CMDLINE` e `FORCEJOIN_AT` por env).
- **Próximo**: o cliente parou na seleção de herói (`dc8d37e7`); o passo é input de UI (selecionar
  `mcSoldierEntry1` + confirmar), não rede.

### R256A — o front end agora é dirigível, e onde a cadeia de saída reaparece

`FORCEJOIN_AT=900` + `BFH_MOUSE="1400:click:900,228"` (`/tmp/match28`): o clique na linha
`mcSoldierEntry1` acerta o filme (`##### Clickonce is false so set to true.`, `deselect items.`) e o
frame muda `dc8d37e7` (900/1200) → **`6d97c2a2`** (1600), census 37/656 → **46 draws / ui=33 /
tris=906** com um painel novo vazio em 928,254–1263,327. Em **~present 1920** o MESMO handler do host
(`sub_004f29fb+0xce` → `GameClient::shutdown 0x4f2565`) roda de novo, agora pela entrada do engine
(`0x6d8a3c` ← `0x958f52` ← … ← `0xbd420f`), sem nenhum trace de popup entre 1600 e 1920, e o cliente
volta ao spin do container `0x69a970` (`present` para em 1920). Ou seja: a cadeia do card anterior é o
handler **genérico** de saída do host, não exclusiva do "OK".

### R282A — a lista de soldados do front end: o `0x408d3b` TROCA o `ClientInterface` do `EABackend`

O popup `WEST_FE_NO_CREATED_SOLDIERS` do R261 não é localização nem persona faltando: o filme pede
`getSoldierCount()` ao host e o host devolve **0** porque o start-game substitui o objeto que guarda a
lista. Cadeia medida (binário `/tmp/bfh-sold`, shards de `gen/swf` com o probe de soldado):

- stubs do filme: `getSoldierCount 0x70504b1f`, `getSoldierName 0x70503805`, `getSoldierClass 0x70502275`,
  `getSoldierLevel 0x7050519b`, `isLoggedInSoldier 0x70501a78`, `loginSoldier 0x70501979` — ficaram fora
  da tabela do R261 porque empilham o stub em `ebp+0xffffffbc` (o parser só casava `+0xffffffcc`);
- eles pegam o serviço `Backend` (`sub_70501154`, literal `0x705f5370`, cache `0x7064a2d0`) =
  `dice::hfe::backend::EABackend` (vtable `0x00d565b4`) → campo `+0xb0` =
  `dice::hfe::backend::ClientInterface` (vtable `0x00dd3c1c`) → `vt[0x24] = 0x66f4a0` =
  `(this->[0x30] - this->[0x2c]) >> 2` (vetor de soldados, elementos de 4 B);
- `0x408d3b` aloca um `ClientInterface` novo de `0xe0` B (ctor `0x66fe36`, zera `+0x2c/+0x30/+0x34`) e o
  instala em `EABackend+0xac/+0xb0`. Medido com polling do campo (`BKWATCH=1`): `AT=400` troca no
  **dispatch 400** e a leitura do filme (present 820) vê 0; `AT=900` troca no **dispatch ~880**, depois
  da leitura → 1.

**Correção (harness)**: como o join é injetado, em volta da chamada de `0x408d3b` o `ClientInterface`
novo **adota o vetor** do velho (`+0x2c/+0x30/+0x34`, posse transferida, sem cópia nem free duplo).

**Gate (`AT=400`, R280A/R281A)**: `WEST_FE_NO_CREATED_SOLDIERS` = 0, `popup_ok` = 0,
`getSoldierCount -> 1`, `Number of soldiers: 1` / `Adding soldier name: POCHero` /
`Soldier( mcSoldierEntry1 ) is selected`; md5 `f3a177d8`(400) → `2d4d5f56`(820) → **`dc8d37e7`**(900/1400,
CharacterSelection com o herói, PNG `R282_frame0900_hero.png`) — o ciclo `f3a177d8/b787881f/d9ec33d3`
acabou. `P=0` até 1400 (sem mundo) e o `Present` para em 1400 (regressão `AT=900`: `dc8d37e7`, para em
1920). Knobs novos: `SWFSOLD` (`tools/swfsold_patch.py`), `BKWATCH=1`, `tools/memdump.py`.

## R289 (2026-11-24) — o storm de 201k faults é o WALK DE CONTAINER LIBERADO (não libGL) e o gate passa no frame 1920 com o soldado medido antes do join (card t_628e006d)

Binário **`/tmp/bfh-fault`** (`SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-fault ./build_f3d.sh`; shards do R282 +
`main.c` com o instrumento novo), `python/bf2/__init__.py` `612c2296…` intocado. Evidência em
**`R289_EVIDENCIA.md`** + saída crua em **`R289_GATE.txt`**. Rodadas R284A/B, R285A, R286A/B/C, R287A,
R288A, R289A/B + autoteste FT_0/FT_DEFAULT.

- **O storm não é libGL.** `FAULTSTOP=50` (R284A) resolve TODOS os rips de fault para
  `/tmp/bfh-sold(+0x14e47165)` e vizinhos, com a pilha do host em `libc` — nenhum frame em
  libGL/GLESv2/llvmpipe. O `rip=0x5a45…` do log do orquestrador é o **próprio binário** (594 MB de `.text`)
  + o heap dele; o `rsi=0x5a462688f7e0` é heap, não Mesa.
- **A família de rips (passo 0x2bc) é o destrutor de container**: aparece colada ao alarme
  `[t47] container 0x69a970 entered with this=006991e5, expected 00000038`, pilha do guest
  `sub_006999f6` ← `0x69b118` ← **`GameClient::shutdown 0x4f2565`**; e os `rdi` são lixo idêntico ao do
  log dele (`0x33c18bc3`, `0xc3104889`, `0x890889c9`, `0x48890448`, `0xc488908`). Medido que
  **`addr = g_mem + rdi`** (4 identidades dando `g_mem=0x7bfca2e00000`) — o walk trata o conteúdo do
  container liberado como ponteiro e o pager de demanda **serve** o fault (commita 4 KB).
- **O storm é esse walk com o elemento NULO**: 200 969 × o mesmo rip com `rdi=0x0` e `rsi` fixo. Esse é o
  "argumento nulo" do card — ponteiro de elemento de container, não ponteiro de driver.
- **Só amplifica no caminho do quit forçado.** A/B com a receita do card, mudando SÓ o quit:
  `FORCEJOIN_QUIT` default (=1) → 377/379/380 faults (bfh-sold, bfh-r257), para em present 840, teardown
  preso em `0x860609`, watchdog exit 0; `FORCEJOIN_QUIT=0` (a Regra do card) → 641-683 faults e presents
  até **1860-1920**. 5 rodadas com quit no binário atual **não** reproduziram 201k.
- **O run do orquestrador não é comparável**: o log dele não tem a linha da correção do R282
  (`front end: 1 soldado(s) preservados…`) → build anterior; e o render dele em present 400 já estava
  quebrado (`12 draws, 130 306 tris` vs **12/376** aqui).
- **Gate PASSA** (R289A): 655 host faults; presents 420…**1920**; `WEST_FE_NO_CREATED_SOLDIERS=0`,
  `popup_ok=0`, `GameClient::shutdown=0`; `getSoldierCount→1` e "Number of soldiers: 1"/"Adding soldier
  name: POCHero"/"…mcSoldierEntry1 ) is selected" em ~present **820, ANTES do join**; no dispatch 900
  `<-O EGAM {TID=9}` + `front end: 1 soldado(s) preservados` + `GM: Received join complete` + `roster ack`.
  census 400 = `12 draws/376 tris`; 900/1400 = `37/28 ui/656 tris`; `SetTransform(PROJECTION)` 0; md5
  400 `f3a177d8`, 900/1400 `dc8d37e7` (sem mundo ainda).
- **Instrumento novo (main.c)**: `FAULTLOG=<cap>` (default **5000** — não muda rodada sadia), `addr=` na
  linha do fault e `[faulttotal]` a cada 1000 (o `grep -c "host fault"` deixa de ser o único termômetro);
  ao bater o teto imprime UMA vez guest eip/esp/ebp + pilha do guest + pilha do host + faixa de addrs e
  cala o rip **mantendo o fault servido**. `FAULTTEST=<n>` autotesta: 200k faults no mesmo rip/addr →
  `FAULTLOG=0` = 201 782 linhas / 200 121 faults; default = **7 250 linhas** com o bloco de identificação e
  `[faulttotal] 200000 … x200000`.
- **Não feito**: mexer no walk `0x6999f6`/`0x69b118` (o `DTORGUARD=1` já pula o dtor com `this` inválido e
  o resíduo é ~5 faults/rodada, paginação) — guardar sem reproduzir o storm seria hipótese, não conserto.

---

## R316 (card t_d4b723a2) — o teardown do quit **termina** (5 laços medidos, 5 guardas, `guest exit(0)`)

Binário **`/tmp/bfh-quit3`** (594 721 512 B). Relatório completo em **`R316_EVIDENCIA.md`**, saída crua
em `R316_GATE.txt`. `python/bf2/__init__.py` continua `612c22961dcc64fd13ed129175d6c4f7`.

- **O `0x860609` era o 3º de CINCO laços sem fim** no caminho do quit forçado, todos sobre estruturas
  que o `0x408d3b` já destruiu. Medidos com `gdb -p` (processo preso, `FORCEJOIN_EXIT_SECS=0`) e
  `perf record -p`:
  1. **fila de jobs do ServiceHub** — `0x8b93d4` dentro do drenador `0x8b9593` (20 000 chamadas em <20 s
     com `ignore 1 20000`; o drenador é chamado UMA vez). O único job tem **estado 0** em
     `[job+0x208]` e o switch de `0x8e9574` cai em `0x8e9678` (nada a fazer) → a fila nunca esvazia.
     → **DRAINGUARD** (teto 200 pumps, valida hub/job na janela de heap, esvazia a fila).
  2. **lista do hub dtor** — `0x8b91e5` entrou com `this=0x008b97ea` (**código**); `g_gen_calls=545 811 139`,
     `g_gen_bail=535 525 907` com `bpc=0xe8c4e4` (`.rdata`): chamada virtual em objecto liberado.
     → **LISTGUARD** + **SERVICEHUBSKIP** (0x8b99a1 não roda: filas/listas abandonadas, nada externo ali).
  3. **`_Tree::erase`/`iterator++`** — `perf` 64 % `0x860ccf` + 35 % `parity8`; `ERASEPROBE`: o erase
     apaga 72→35 nós com `delta=-1` e depois a árvore fica cíclica. → **TREEGUARD** (simula o incremento
     com teto 256 e valida heap; põe a árvore VAZIA com `_Left=_Parent=_Right=_Myhead`, `_Isnil=1`,
     `_Mysize=0`) + guarda no `0x860609` + **MANAGERSKIP** (0x860797).
  4. **`_List::_Tidy` do dtor `0x40ab4a`** (file I/O por nó: 50 % `__strcmp_evex`, 17 % `getenv`,
     12 % `__strstr_avx512`) — 3+ min sem linha nova. → **LISTGUARD2** (teto 2000).
  5. **`this` de lixo no `_Tidy`** (`self=0x00863c92`, código) — tidy sobre lixo. → `LISTGUARD2` com
     janela de heap: **tidy não roda**.
- **Resultado**: `*** guest exit(0) - exiting (ret=0x008ae335)` / `exit code 0x00000000` — o teardown
  termina pelo **exit do próprio guest**, não pelo watchdog.
- **Gate R316A** (join 900, `FORCEJOIN_QUIT_AT=1400`): **525 host faults**, presents
  `60 … 840 900 960 … 1380`, `NO_CREATED_SOLDIERS=0`, `Usersettings.con` escrito, **`TXN=Goodbye` 61 B
  recebido pelo servidor** (`RX #29`), threads 101/102 encerradas, frames 900/1200 = `dc8d37e7`
  (seleção com POCHero). **R316B** (receita original, quit no dispatch do join): 387 faults,
  presents até 840 (o laço sai em 840 — é o teste de `0x40f83b`) e **também** `guest exit(0)`.
- **Knob novo `FORCEJOIN_QUIT_AT=<dispatch>`**: adia só a marca do quit (o join continua em
  `FORCEJOIN_AT`); é o que permite observar frames depois do 900 *e* o quit na mesma rodada.
- **A/B que fixa a fronteira**: pular o dtor `0x4b4c03` (`QUITDTORSKIP=1`, R297A) **suprime o
  `TXN=Goodbye` e o `Usersettings.con`** — por isso o que se pula é o dtor do ServiceHub/registry de
  managers, nunca o `0x4b4c03`. `QUITDTORSKIP` fica desligado.
- **O que fica aberto**: a demolição é parcial (leak no fim do processo) e o engine reclama
  `Error: Service #N / Manager #N not cleaned up properly!!` (17 linhas) — visível no log. O mundo
  (`FORCELEVEL`/`SetTransform(PROJECTION)`) continua fora: o run termina na seleção de herói.
- **Instrumento**: o watchdog do quit agora imprime o **total real de host faults** (`bfh_fault_total()`
  em `main.c`), porque o `grep -c` só vê as linhas que o `FAULTLOG` deixa imprimir.

---

## R318 (card t_ecee9622) — o nível CARREGA e o render está vivo, mas o mundo não é submetido porque a LISTA DE VIEWS do frame está VAZIA

Binário **`/tmp/bfh-view`** (594 729 976 B, md5 `c0f0670a1dbfdeb480fc61eba0e1e587`);
relatório completo em **`R318_EVIDENCIA.md`**; logs `/tmp/R317A…H`, `/tmp/R318A/B_client.log`.
`python/bf2/__init__.py` continua `612c22961dcc64fd13ed129175d6c4f7`.

- **Receita**: R316A + `FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish
  FORCELEVEL_MODE=gpm_tdm PYINIT=1` ⇒ `Game::loadLevel(0x4e8f5f) -> al=1`, `[game+0x110]=2`,
  `ClientGameLogic::startLevel` seta `[cgl+0x50]=1` (`0x515567` — é o byte que
  `BF2Render::renderFrame 0x472c98` testa via `vt+0x23c` = `0x50412e mov al,[ecx+0x50]`).
- **A view do laço de frame** (`[0x115cdc8]`, slots `+0x28/+0x2c/+0x30/+0x34` em `0x406eca`):
  `MainMenuLogic (0xd5a164)` no boot → **`BetweenRoundsLogic (0xd5ac4c)` no dispatch em que o
  `loadLevel` roda**. Varredura de todas as 5537 vtables com RTTI: **só essas duas** têm o layout
  de view (`+0x0c=SwiffPlayer 0x705eb6c4`, `+0x10=SwiffHost 0xd593c4`, `+0x14=renderer
  0x70387094`) com BeginFrame no `+0x2c`. Não existe "view de jogo" separada no exe.
- **MURO com endereço**: em `0x41005d` o frame chama `0x4886b5([engine+0x1c])` quando
  `[0x116e390]` (GameClient) != 0; `0x4886b5` percorre o vetor de views de **0x90 B** em
  `[mgr+0x20..+0x24)`. Medido em todas as rodadas: `list=[0x0..0x0) n=0` ⇒ nenhum render 3D.
  `[engine+0x1c]=0x10042f20` (sem vtable, `[0]=1`; dtor `0x4164a2` destrói `+0x0c` por `0x4140da`
  e `+0x1c` por `0x415d2b`).
- **PlayerManager**: `[0x11fd0b4]` = `world::PlayerManager` (vt 0xd707ac);
  `getLocalPlayer` = `[pm+0x6c]` (`0x4f528c`, `mov eax,[ecx+0x6c]; ret`). Medido **0**.
  `PlayerManager::createPlayer` = `0x4f52e1` (`new 0x9a8` + ctor `0x6bfa5d` + `this->vt+0xc0`):
  rodou e devolveu um `.?AVPlayer@hfe@dice@@` real (vt `0x00df363c`); `[pm+0x6c]` passou a
  apontar para ele (`getLocalPlayer != 0`) e **mesmo assim** `list n=0`, `SetTransform=0`.
  Falta o passo que registra a view/câmera do player.
- **Negativo medido**: `FORCEVIEW=obj` (instalar o `ClientGameLogic` existente como view) trava em
  `present 1080` e produz 460 host faults — a `ClientGameLogic` (`+0x0c=0`, `+0x10=0`) não tem o
  layout de view. Knobs novos: `VIEWWATCH`, `VIEWDUMP`, `VIEWDUMP_AT`, `FORCEVIEW=new|obj|<id>`,
  `NEWPLAYER_ARG`.
- **Gate R318B**: 535 host faults, presents 60…1920, census `82 draws / 81 ui / 1 line / 1626 tris`,
  `SetTransform=0`, `xform V=P=W=0`, PNGs 400 `f3a177d8` / 900-1200 `dc8d37e7` / 1400 `e4f663df`.
  **NÃO passa** no critério do card; passa em "nível carregado" e "render vivo".

---

## R319 (card t_6473688a) — a lista de views é POR FRAME; o bloco de mundo é pulado por `[0x115cdc8] != 0`, e a coleta tira a view do PLAYER

Binário **`/tmp/bfh-view`** (594 845 432 B, md5 `7b469ad6d465b7b72efd2bebd5a9339a`);
relatório completo em **`R319_EVIDENCIA.md`**; logs `/tmp/R319A…K_client.log`.
`python/bf2/__init__.py` continua `612c22961dcc64fd13ed129175d6c4f7`.

- **A pergunta do card anterior estava no lugar errado**: `[mgr+0x20..+0x24)` é
  **por frame** — `0x4882de` a limpa no começo (`0x489273` = `vector::resize(0)`,
  `ecx=mgr+0xc`, em `0x4883b1`) e `0x4886b5` a limpa no fim (`0x48955d(mgr+0x1c,0)`).
  `n=0` num dump entre frames é o estado NORMAL, não o sintoma.
- **O muro real, com endereço**: `0x4068b2` = `return ([0x115cdc8] != 0)`; o laço faz
  `jne 0x4100a0` em `0x40ffb0` e **pula todo o render de mundo enquanto a view de UI
  existir**. Medido com `VIEWPROBE=1`: `e104=0`, `0x46659c=0`, `0x46dcd4=1`,
  **`0x4068b2=1` do 2º frame em diante**, `byte[engine+0x86]=1`. Knob novo
  **`VIEWNULL=<dispatch>`** (+`VIEWNULL_KEEP=1`) zera `[0x115cdc8]` no início do frame
  (seguro: `0x406eca` só toca a view quando `0x4068b2()!=0`) e **liga o caminho de mundo**
  (`0x4882de` → `0x46db82` → `renderFrame` → `0x4886b5`).
- **Quem empurra registro**: `0x4880dd(mgr, obj, dt)` = o `push` de UM elemento de 0x90 B
  (`0x489585` = `vector<0x90>::push_back` em `mgr+0x1c`); `0x4886b5` consome e o 3D
  (`[obj+0x34]!=0`) faz `vt+0xe8`, `vt+0xd8`, `0x4128d2(obj+0x1f4, elem+0x40)` e
  **`0x6592e3(obj)` = flush/end-render** (`[esi+0x34]->vt+0x78()` + `0x8500ca(&esi+0xb0,…)`).
- **A coleta (`0x4882de`) tira a view do PLAYER**: pega o serviço `"Renderer"` (`0xd4a8a0`),
  calcula `mgr+8`, limpa o vetor registrado e então usa `getLocalPlayer` (`0x4f528c`) →
  `0x91cb47(player->vt+0x54())` → `player->vt+0x1e8(0)` (**`0x6b946a`**) → `vt+0xc(0xe9958c)`.
  **Medido com `FORCEVIEW=new` (R319I)**: `Player` real (vt `0xdf363c`) tem
  `[p+0xa4]=0`, `[p+0xb0]=0`, `vt+0x54()=0`, `vt+0x1e8(0)=0` ⇒ **nada a empurrar**.
  Sem soldado/kit (o muro do t_daf65f29) não há objeto de controle nem câmera.
- **Três alvos fora do lift, consertados** (o caminho de mundo nunca rodava, então nunca
  apareceram): `0x945dbf` (método do `ClientGameLogic`: `if ([0x115cdc8]) return; if
  (!GameClient) return; if (!ClientGameLogic) return; … if (!byte[this+0x428]) return;
  if (![this+0xb8]) return; return [this+0xb8]->vt+0x48();` — **o passo que decide/cria a
  view do jogo**), `0x945e1f` e `0x94cdfb` (`ClientGameLogic::update`, 1409 insns), mais
  `0x949b5c` (era "baseline do gate"). Estão em `missing_targets.txt`; `sub_missing.c`
  agora tem 56 funções. Efeito: o SIGSEGV em `eip=0x20000000` (lendo `0xCCCCCCCC`) virou
  **`renderFrame` retornando** (`[vp] after-renderFrame = 0x4800`).
- **Negativos medidos**: (a) `[cgl+0xb8]` **não** é objeto de view — `[0x157b1690]==0x157b1690`
  (auto-referente, sentinela) e `VIEWPUSH=cgl` cai em fault loop (13 768 faults);
  (b) `cgl+0x428 = 0` bloqueia `0x945dbf`; (c) depois do `renderFrame` o frame morre em
  `0x86204e` (`map::find` com chave `0xffffffc8`) + `/GS` em `0x48955d` → exit `0xc0000409`.
- **Gate R319K (receita do card, sem knobs novos)**: 31 presents (60…1860), **526 host
  faults** (<1000), `SetTransform=0`, census `82 draws / 81 ui / 1 line / 1604 tris`,
  `xform V=P=W=0`. **O binário novo não regride o baseline** (R318B era 535/32) e o
  critério do card **não** foi fechado.
- **Instrumentos**: `VIEWPROBE=1`, `VIEWNULL=<d>`(+`_KEEP`), `VIEWREGW=1`(+`_DUMP`),
  `VIEWPUSH=<hex>|cgl`, `FORCEVIEW=new` agora mede a cadeia do player. `GTRACE` nos três
  endereços mostrou que **`0x4882de` nunca era chamada** sem `VIEWNULL`.
- **Próximo**: (1) quem escreve `byte[cgl+0x428]` (flag "partida iniciada") e por que fica 0;
  (2) quem preenche `Player+0xa4`/`+0xb0` (objeto de controle / kit) — o spawn do soldado;
  (3) o consumidor pós-`renderFrame` (`0x86204e` com chave `0xffffffc8`).

---

## R320 (card t_d0c61f18) — o `cgl+0x428` era OUTRO objeto (BF2HudManager, e já vale 1); a coleta tem 2ª fonte (medida vazia DENTRO do frame); o Player local nem existe

Binário **`/tmp/bfh-view`** (594 891 640 B, md5 **`51a0c04a12ed9c165e1be53fbda332d9`**);
relatório completo em **`R320_EVIDENCIA.md`**; logs `/tmp/R320A…K_client.log`.
`python/bf2/__init__.py` continua `612c22961dcc64fd13ed129175d6c4f7`.

- **Premissa errada nº1 desmontada**: `0x945dbf`/`0x945e1f`/`0x94cdfb`/`0x949b5c` são slots
  da vtable **`0x00eaa28c = .?AVBF2HudManager@hud@hfe@dice@@`** (RTTI/COL conferido), não
  do `ClientGameLogic` (`0xd7278c`). `GTRACE` nos três mede **`ecx=0x10042f50`** em toda
  entrada = `[engine+0x1c]+0x30` (mgr `0x10042f20`), ret `0x70053a58` (SwiffPlayer = o
  binding Flash do HUD chama `vt+0x1c`) e ret `0x008121c6` (`vt+0x08` = `0x94cdfb`,
  45 057 chamadas numa rodada). **Knob `HUDDBG`**: `hud=10042f50 vt=00eaa28c +428=1
  +429=1 +b8=104bdf30 (vt 00ec3c4c = Ref2System) +c0=104bee50` **no dispatch 300** ⇒ a
  guarda de `0x945dbf` **não está fechada**; o card anterior mediu `[0x116f628+0x428]`,
  endereço sem relação. Escritores: getter `0x949bff`, setter `0x949c0d`
  (`byte[+0x428]=al; vt+0x24(al)`, ~30 slots entram nele), `+0xb8` escrito por `0x953e43`
  (`new 0x6f8` + `0x9cec0a`), e um 3º escritor em `0x9563cf` (switch: case 4 → 1, case 3 →
  0) que **não é referenciado em nenhuma seção** (código morto neste build).
- **Premissa errada nº2 desmontada**: `0x4882de` **tem** uma segunda fonte de views — o
  serviço `"Renderer"` (`edi->vt+0x54()` → `iface->vt+0x74(&mgr+0xc, &tmp, 1, 0, 0)`),
  cujo resultado o laço `for (q=[mgr+0x10]; q!=[mgr+0x14]; q+=4)` empurra com `0x4880dd`.
  Novo instrumento **`COLLECTDBG`** (cópia `sub_004882de_full.c` gerada por
  `tools/gen_4882de_full.py`; shard renomeado a `_partial`) mede **dentro** do frame, no
  único ponto em que o vetor pode estar cheio: **`n=0` nas duas fontes**. A conclusão do
  card anterior fica provada, não inferida.
- **Inventário por vtable (knob `HEAPSCAN`)**, dispatch 1100/1200/1600 (nível carrega em
  1050, join em 900): `Player` **1**; `Soldier` **0**; `IPlayerControlObject` /
  `PlayerControlObjectNetworkable` **0**; `Camera`/`FreeCamera`/`OverheadCamera` **0**.
  Não existe soldado/kit/PCO/câmera no processo — não é "o Player não tem `+0xa4`", é
  "não há objeto de controle nenhum".
- **Nenhuma entidade de mundo instanciada** (R320L, `HEAPSCAN` com os vtables do mundo,
  dispatch 1300): `ControlPoint` `0xdfb1f4`, `SpawnPoint` `0xdfa5b4`, `ObjectSpawner`
  `0xdf90a4`, `Kit` `0xe02d74`, `Soldier` `0xdee6ec`, `PlayerControlObject` `0xe06254`,
  `IPlayerControlObject` `0xdee2a4`, `Camera` `0xe1eb3c` → **`total=0` nos oito**. O nível
  "carrega" mas nada do mapa é instanciado (nem ControlPoint/SpawnPoint).
- **NOVO e decisivo**: **`getLocalPlayer()` = 0 durante a rodada inteira** (knob `PLDBG`,
  dispatches 1…1800, inclusive depois do join e do `Game::loadLevel`). A coleta não chega
  nem a ler `[p+0xa4]`. `setLocalPlayer` (`0x4f5290`) e `createPlayer` (`0x4f52e1`) **não
  têm call site direto** (só vtable) — foi por isso que o `FORCEVIEW=new` precisou
  escrever `[pm+0x6c]` à mão (e com o argumento errado).
- **`VIEWPUSH=ui`** (novo: empurra o último objeto de `[0x115cdc8]`, capturado pelo
  `VIEWNULL`): `obj=160329d0 vt=00d5ac4c` (`BetweenRoundsLogic`) → **`0x4880dd` rejeita**
  (`eax=0`, lista continua 0): falta `[obj+0x24]` (id `0x948b`/`0x9493`) e o caminho de
  câmera/fov. Não há, hoje, objeto válido para empurrar.
- **Gate R320K** (receita do card, sem knobs novos): **526 host faults** (= R319K), 32
  presents (60…1920), `SetTransform: 0`, census `82 draws / 81 ui / 1624 tris`,
  `xform V=P=W=0`, `python/bf2/__init__.py` intacto ⇒ **sem regressão**; critério aberto
  com um motivo nomeado.
- **Armadilha**: **não usar `GTRACE`** em `0x945dbf`/`0x94cdfb`/`0x945e1f` — eles vêm de
  `sub_missing.c` e o `GTRACE` não resolve o corpo (`interpretador parou; call engolido`),
  fazendo a função parecer inerte. Só `ecx`/`ret` de entrada valem.
- **Próximo**: dar ao cliente um **PlayerControlObject** (a câmera vem dele:
  `0xdf1040 "pco->getCameras().size() > 0"`), pelo caminho do GameEvent
  (`ECGameGNPlayerSpawned` 0xd419f8, `CreateKitEvent` 0xd41400) ou pelo `SpawnManager`
  in-process (`0x01126d48`, `pmgr_setClosestCPSpawn` 0xd4c2d0, `GameLogic.setKit` 0xd7504c).

---

## R321 (card t_49baaf1c) — o nível MONTA os dois zips e o conteúdo é alcançável, mas o estágio que EXECUTA os scripts do nível nunca roda (é lá que nascem ControlPoint/SpawnPoint/ObjectSpawner)

Binário **`/tmp/bfh-view`** md5 **`7a9b0c56f3663de930cc7a64815443d7`**; relatório completo em
**`R321_EVIDENCIA.md`**; logs `/tmp/R321{A,M,N,P,S,V,X,G}_client.log`.
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto).

- **Concorrência de workers resolvida na raiz**: dois cards rodavam `R290_pair.sh` no mesmo
  binário/diretório/log ao mesmo tempo (cada um faz `pkill -9 -x exe` + `rm -f` do log do
  outro; medido: log de 36 KB e `grep: … No such file`). O script agora pega
  `flock -w 900 /tmp/bfh_run.lock` e as rodadas **enfileiram** (`== lock … adquirido`).
- **Nenhum flag bloqueia o nível** (knob novo `LVDBG`): `GSDedicated[0x1174d99]=0`,
  `byte[cgl+0x220]=0`, e `byte[cgl+0x50]` vai de 0 (d=900) a **1** (d=1200) ⇒ `startLevel
  0x51415e` rodou o caminho normal.
- **Os dois zips são montados de verdade** (`SRVDBG=1`): `0x805922 mountArchive` para
  `Levels/seaside_skirmish/server.zip` e `…/client.zip` com prefixo `Levels/seaside_skirmish`,
  e **eax = objeto archive** (`0x16004250`, `0x16015aa0`), não booleano. O `byte[fm+0x6d]`
  que recusa o mount (“not supported in runtime”, `0x805948`) já está 1 ⇒ `MOUNTFIX` é inútil.
- **Fato novo (knob `FMDBG`, que pergunta ao próprio FileManager, `vt+0x1c` existe /
  `vt+0x50` open)**: `server.zip` (30 entradas) e `client.zip` (142) têm todos os nomes
  **relativos à raiz**, mas o mount usa prefixo `Levels/<lvl>`. Medido: `exists("GameModes/
  gpm_tdm/16/GamePlayObjects.con")=0`, `exists("StaticObjects.con")=0`,
  `exists("Roads/dirtroad01_compiled.mesh")=0`, enquanto as formas com prefixo dão 1.
  A enumeração `GameModes/<modo>/<N>/GamePlayObjects.con` (`0x5147a3..0x51485f`, array
  `0x10feee4..0x10feeee`) pede exatamente o nome da raiz ⇒ vetor vazio.
- **Knob `PACKLEVEL=<lvl>`** (runtime, `fileio.c`): monta os dois zips **na raiz** do VFS
  (`pack_resolve`, `mount.root=1`). Medido: `GameModes/…/GamePlayObjects.con` e
  `Roads/…_compiled.mesh` passam a `exists=1` (e as formas com prefixo também). Ainda assim
  `StaticObjects.con`/`InitLogic.con` na raiz seguem 0 (nome de um componente — pista aberta).
- **…e o mundo CONTINUA vazio**: `HEAPSCAN` no dispatch 1300 dá `total=0` para ControlPoint
  `0xdfb1f4`, SpawnPoint `0xdfa5b4`, ObjectSpawner `0xdf90a4` e PlayerControlObject `0xe06254`;
  `[census]` idêntico ao baseline (82 draws / 81 UI / 1562 tris / V=P=W=0); nenhum `.mesh` do
  nível aberto; 531–537 host faults. Repetido com `CGLSRV=1` (força `byte[cgl+0x51]=1`, o
  rótulo `"host"` que `0x514d8b` lê via slot `vt+0x158`=`0x50edbe`): mesmo resultado.
- **O elo que falta, com endereço**: `server.zip` traz `Init.con` (que faz `run Terrain.con`,
  `run Sky.con`, `run CompiledRoads.con`, `Undergrowth.load Levels\seaside_skirmish\`,
  `run Water.con`, `run InitLogic.con`) e `GameModes/gpm_tdm/16/GamePlayObjects.con`
  (**62 `Object.create`** + 6 `ObjectTemplate.create ControlPoint` + ObjectSpawners).
  O carregador de `InitLogic.con` é `0x4feb87` (msg `0xd70e18 "InitLogic.con file not found,
  spawn logic will not work without this file:"`, caminho `<GSLevelDirectory>/InitLogic.con`,
  testado em `0x4fed92`), alcançado só por `0x4ff568` (slot `+0x20` da vtable alternativa
  `0xd721b4`, gêmea de `0xd7278c`) → `0x4ff614` → `0x4feb87`: é o **ramo host/server do game
  logic**, e o caminho do cliente não o chama. `Game::loadLevel 0x4e8f5f` devolve 1 logo
  depois de `startLevel` e `[game+0x110]` fica em 2 sem ninguém avançar.
- **Tentativa de executar os scripts por fora (knob `RUNCON`)**: `[0x112fe80]` é o
  `.?AVOldConsole@io@hfe@dice@@` (vt `0x00e63554`) que o `startLevel` usa;
  `vt+0x24 = 0x80c2c1` (caminho + 8 strings + `0x11dbcf0`). Chamado na mão com
  `Levels/seaside_skirmish/Init.con` (R321U) devolve **eax=1** e **não carrega nada**
  (HEAPSCAN d=1400 continua `0/0/0/0`, census 82 draws). `vt+0x10(path)` (R321R) devolve
  lixo de host e também não faz nada ⇒ não é "falta chamar": tem de se medir **dentro** de
  `0x80c2c1`.
- **Instrumentos novos**: `LVDBG`, `FMDBG`, `PACKLEVEL`, `CGLSRV`, `RUNCON`, `FILEGREP`
  (`CreateFile` e `GetFileAttributes` filtrados por lista, sem o corte de 200 do `VERBOSE`),
  `flock` no `R290_pair.sh`.
- **Gate (receita do card, sem knobs)**: **R321H**, binário `7a9b0c56…` ⇒ **516 host faults**
  (<1000; R320K=526), 32 presents (60…1620), `[census] present 1660: draws=82 ui=81
  lines=1 tris=1682`, `xform V=P=W=0`, **SetTransform=0**, `python/bf2/__init__.py` intacto
  ⇒ **sem regressão**; critério do card **não** fechado (motivo nomeado: § acima).
- **Próximo**: executar o estágio de scripts do nível no cliente — medir qual executor
  `[0x112fe80]->vt+0x10/+0x24/+0x28` o `startLevel` realmente chama (`0x5144d1`, `0x51468f`,
  `0x514e9d`) e, se nenhum, chamá-lo com o caminho do `GamePlayObjects.con`; só depois faz
  sentido criar o PCO e registrar o local player (sem entidade não há câmera, sem câmera
  `0x4880dd` rejeita tudo).

## R322 (2026-11-25) — o prefixo do nível está CERTO: o VFS do engine resolve `Levels\seaside_skirmish\Roads\*.mesh` (card t_6237ddee)

Binário **`/tmp/bfh-nivel`** (build `OUT=/tmp/bfh-nivel ./build_f3d.sh`, 594 892 168 B,
md5 **33ef047262bfe9937b58b2f418224320**); `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` intacto. Evidência completa em **`R322_EVIDENCIA.md`**.
Rodada canônica **R322A** (`FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_MODE=gpm_tdm PYINIT=1
SRVDBG=1 FILEDBG=1 OPENBT=1 VFSPROBE=1 VFSPROBE_AT=1120`, `CLIT=110`).

- **PREMISSA DO CARD REFUTADA (com arquivo, não com opinião)**: o nível pede
  `object.geometry.loadMesh Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh`
  (`CompiledRoads.con`, dentro do `server.zip`), o `client.zip` entrega
  `Roads/dirtroad01_compiled.mesh` e o `startLevel` monta com `prefix=this+0x1dc` =
  `Levels/seaside_skirmish`. O prefixo é o *mount point* (retirado do caminho pedido), então
  `Levels/seaside_skirmish` + `Roads/...` = exatamente a string pedida. **Não trocar o prefixo.**
- **Os `.con` do nível são OPCIONAIS**: `0x51447d` (`/ServerArchives.con`) e `0x51463a`
  (`/ClientArchives.con`) chamam `[0x112fe80]->vt+0x28(conFile, 8 mount points)` só para montar
  archives **extras**; o mount dos dois zips do nível é `0x5143cc`/`0x514592` (`vt+0x7c`), antes
  deles. (Mesmo veredito do A/B R124A×R128A.)
- **O nível LÊ (HIT medido no VFS)**: `open("Levels/seaside_skirmish/Init.con") -> outSize=32`
  (chamada do próprio engine, logo depois de `loadTemplates -> al=1`) e, pelo knob novo
  `VFSPROBE`, `open("Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh") -> outSize=54`,
  `open("…\Colormaps\tx00x00.dds") -> outSize=45`. MISS na mesma função = `outSize=0`/`out=""`
  (`open("16")`, `open("Levels//Envmaps/EnvironmentMapInfo.emi")`).
- **O que bloqueia o mundo (nomeado)**: o bloco `0x5147aa..0x514819` percorre
  `WORD[0x10feee4]={16,32,48,64,128}` e testa `GameModes/<modo>/<n>/GamePlayObjects.con` via
  `FileManager->vt+0x1c`, mas o caminho que chega ao `open` é **só o número** (`path="16"`,
  `outSize=0` → MISS); `OPENBT` mostra a cadeia `0x803ea4 ← 0x514600 ← 0x514819 ← 0x804dbf`.
  Sem `GamePlayObjects.con` não há `Object.create` ⇒ 0 entidades (confirma o R321).
- **O nome do nível está VAZIO em outro subsistema**: `open("Levels//Envmaps/EnvironmentMapInfo.emi")`
  e `open("Levels//lightWarpSkinned.dds")` (duas barras) — `startLevel` recebeu
  `Levels/seaside_skirmish/`; é o próximo elo, e não o mount.
- **Instrumentos novos**: `VFSPROBE`/`VFSPROBE_AT` (chama o `FileManager::open` 0x804dc2 real
  com uma lista de caminhos e imprime HIT/MISS), `OPENBT` (cadeia de pilha do guest para
  `open()` sem `/` nem `.`).
- **O engine NÃO pede mesh nenhum do nível** (medido em 5 rodadas): `grep -c "\.mesh"` = 2 em
  todas (só as linhas da sonda `VFSPROBE`). Nem com os dois zips do nível também na RAIZ do VFS
  host (`PACKLEVEL=seaside_skirmish`, 110 s e **175 s / 32 presents / present 1920**). Os 15
  `*_compiled.mesh` soltos em `game/Roads/` têm mtime 00:12:23 (de uma rodada com sonda de
  `FileManager`), não foram re-extraídos. Ou seja: “0 linhas `.mesh`” aqui **não** é artefato de
  log — o encadeamento de scripts do nível não chega a pedir geometria.
- **Gate**: R322A 454 host faults / 19 presents / `[census] present 1120: draws=82 ui=81 lines=1
  tris=1604 mat=0 V=P=W=0`; R322D 447/19; R322E 536/**32 presents** até 1920 (`present 1920:
  draws=82 tris=1486 mat=0 V=P=W=0`). PNGs `frame_0900=dc8d37e7…`/`frame_1400=e4f663df…` em
  todas (ambos já na lista de repetidos do card) ⇒ critério (b) **não** fechado; fallback
  entregue.

---

## R323 (card t_698a6c10) — `0x12b95e0` = `std::operator<<` livre; mount do nível nas DUAS formas, sem knob

Binário `/tmp/bfh-n5` md5 `0b6b7e8100fc36ca142dec2887a5bd1a`. Evidência completa:
`R323_EVIDENCIA.md`.

1. **A pergunta do card tem resposta na tabela de imports do PE**: `0x12b95e0` =
   `MSVCP90.dll!??$?6DU…` = `operator<<(basic_ostream&, basic_string const&)` LIVRE; `0x12b93fc` =
   membro `<<(short)`; `0x12b9524` = `ostringstream::str()`; `0x12b9590/98/9c` = as três formas de
   `operator+`. O `push eax` de `0x5147c5` **não** é o WORD cru virando string: é o operando
   pré-empilhado do `<<(short)` seguinte (o MSVC pré-carrega operandos e acerta a pilha com
   `pop/pop`). Fonte: `oss << prefixo << "GameModes/gpm_tdm/" << (short)N << "/GamePlayObjects.con";`
2. **O defeito era nosso**: `msvcp_str.c` só tratava o membro `??6`; `??$?6DU…` caía no
   `return 1` final sem escrever. Consertado (+`@F@Z/@G@Z`, +`?sputn@` que agora escreve e devolve
   o nº de chars em vez de EOF). **Medido**: `open` do laço passou de `path="16"` para
   `path="Levels/seaside_skirmish/GameModes/gpm_tdm/16"`. Falta o último segmento
   (`"/GamePlayObjects.con"`), que é escrito pelo `<<(char const*)` **inline** do exe (`0x402f3a`,
   `?sputn@` em `0x402fe2`) e resolve o streambuf pela **vbtable** — nosso vptr falso não fornece.
3. **Mount consertado sem knob**: hook no `FileManager::mountArchive` (0x805922) registra o
   `Levels/<lvl>/{server,client}.zip` também na RAIZ do mod e materializa as entradas em
   `mods/bfheroes/…` (antes o `PACKLEVEL` extraía em `./GameModes/…`, fora do mod). FMDBG
   (R323B): `GameModes/gpm_tdm/16/GamePlayObjects.con` e `Roads/dirtroad01_compiled.mesh`
   `exists` 0→1 e `open` resolve; `Levels/seaside_skirmish/{Init,StaticObjects}.con` e
   `Levels/…/Roads/...mesh` continuam 1 ⇒ **as duas formas vivas ao mesmo tempo**.
4. **Entidade continua 0**: HEAPSCAN 0/0/0/0 em d=1300/1500/1700, census 82 draws (81 UI),
   `mat=0`, `xform V=P=W=0`, SetTransform 0. Novo medido: `0x515072` (Console vt+0x24) é
   **fast path** (`sub_0080c2c1` está em `fntab`) ⇒ `BFHSITE` não vê; e `FileManager::vt+0x18`
   (`0x804abf`) **não** é o abridor de script (knob novo `SCRDBG=1`: 3011 chamadas, 1º arg vazio,
   sempre objeto de heap).
5. Gate R323F: **531 host faults / 31 presents / SetTransform=0** (baseline 516/32/0;
   faixa 495..537). `[faulttotal]` não impresso. `python/bf2/__init__.py` `612c2296…` intacto.

---

## card t_78954595 (R333) — a CLASSE dos imports sem handler: 19 nomes → **0**

Binário **`/tmp/bfh-m40`** `5f94848f02045aba11b795ee358ab773`. Gate R333A (a config do card):
**0 `[hle] UNIMPLEMENTED`**, PNG **novo** (`1cfe5fed…` em 900, `d8b49a88…` em 1400/2000), 1491 host
faults em 5 820 presents (mesma taxa de 0,26/present do baseline, mesmos rips), 28 fps em
present=1920 contra 16 do baseline. `[census]` **continua** `mat=0`, `V=P=W=0` — este card não toca
esse caminho.

Fechados com semântica real (detalhe e call sites em `R333_EVIDENCIA.md`): **PCRegExp/PME com
PCRE2** (a sintaxe do PME *é* PCRE; ctor/match/operator[]/reset/getMarkers + a continuação do
modificador `g` via `[this+0x40]/[0x44]`, medida em `DeterminePcreOptions` 0x100092ef — sem ela o
parse de shader do RendDX9 chamava `match` 1,9 M de vezes), **HGLOBAL real** (`GMEM_MOVEABLE` →
handle, `GMEM_FIXED` → ponteiro), **ole32 CreateStreamOnHGlobal + GDI+** (a imagem de decoração é
decodificada: PNG 828×666; grupo B do F5 voltou a ON), **WS2_32 WSAIoctl**
(`SIO_ROUTING_INTERFACE_QUERY` respondido por UDP connect + getsockname — antes voltava 0.0.0.0),
**CRT** (`__getmainargs` com argc/argv reais, `_onexit`/`__dllonexit` devolvendo `fn`,
`_encoded_null` = cookie de /GS, `signal` devolvendo o handler anterior,
`DisableThreadLibraryCalls`/`SetProcessWorkingSetSize` = TRUE).

Correção de premissa: `MemoryDll!?nextVisualFrame@`/`?nextPhysicFrame@` são **`ret` puro** no DLL do
jogo (0x100029e2/0x100029e3) — não são "driver de frame"; o handler fiel é no-op. E o único módulo
que importa `PCRegExp.dll` é o **RendDX9** (parse de shader, 4 padrões reais), não os `.con` de
nível.

---

## R334 (card t_5b4f909d) — o caminho fecha, o Console executa, e o mundo é `if v_arg1 == host`

Binário final **`/tmp/bfh-n17`**. Evidência completa: `R334_EVIDENCIA.md`.

1. **Defeito 1 fechado, critério exato**: o laço `0x5147aa..0x514819` agora produz
   `[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"` com
   `return 0x00514819` na cadeia do guest (R334E). O conserto (vbtable plantada em `ss_vtable` +
   `ss_resolve_buf` no `?sputn@`) já viajava no `/tmp/bfh-m40` do R333 e **nunca tinha sido medido
   numa rodada de nível**. Sonda sem knob: `[probe] sputn LAST(20) ecx=05fede74 esi=05fede74
   st=719c1cd0 ret=00402fe8`.
2. **Console provado**: `GTRACE=0080c2c1` → **2785 chamadas**, `eax=1` em 2776. A vtable do
   Console (`[0x112fe80]` = `0x011dbd10`) é `0x00e63554`: `vt+0x8=0x80d9e1` (executor),
   `vt+0x24=0x80c2c1` (loadScript), `vt+0x3c=0x809eec` (setVar).
3. **Premissa do card corrigida**: `0x80da32` **não é** o interpretador — é o *return address* do
   ctor de `istringstream` (`MSVCP90!??0?$basic_istringstream…`) **dentro** de `0x80d9e1`; por
   isso `GTRACE=0080da32` dava 0. O laço de linhas é `0x80de28`
   (`?getline@?$basic_istream…QAEAAV12@PADH@Z`, eof em `testb $1,0x8(%ecx,%eax,1)`), o tokenizer
   é `operator>>(istream&, string&)` (`0x12b95d0`, chamado em `0x80db71`).
4. **O texto chega e executa**: `EXECDBG=1` → 2783 `Console::executeBuffer`; o `.con` abre com
   **73639 B** (= tamanho exato no `server.zip`) e `vt+0x10` lê os 73639. Os comandos têm efeito
   (`fileManager.mountArchive` → os `[pack] open Objects/*.zip`).
5. **Causa raiz do `HEAPSCAN 0`**: `0x80c2c1` recebe `arg2 = "client"` (escolhido em
   `0x514d8b..0x514da1` por `[levelmgr]->vt+0x158`, literais `0xd75b90 "host"` / `0xd75b98
   "client"`). O `GamePlayObjects.con` tem 114 `ObjectTemplate.create` (fora do gate) e **62
   `Object.create` dentro de `if v_arg1 == host`** — não existe um único `if v_arg1 == client`.
   Cliente não instancia nada: **por projeto**.
6. **HEAPSCAN não é cega** (contraprova): na mesma rodada, `vt=00e95238 total=2` (NetSocket) e
   `vt=00e6c434 total=1` (NetClient) vivos; as 6 vtables do card seguem 0.
7. Knobs novos, **default desligado**: `FORCEHOST=1` (reescreve `v_arg1` para `"host"` em
   GameModes/), `OBJDBG=1` (tokens do tokenizador), `OBJSCAN=1` (varre a heap pelo nome
   `WEST_CPNAME_SS_16_` depois do script). Com `FORCEHOST=1`+`OBJDBG=1` o tokenizador lê `if`,
   `else` e **192 tokens `Object.create`** — o bloco host executa; o que falta é a criação em si.
8. **Nenhum objeto nasce mesmo sem o gate**: com `FORCEHOST=1` o tokenizador lê `if`, `else` e
   **192 tokens `Object.create`** (R334L) — mas (a) HEAPSCAN segue 0 nas 6 vtables, (b) HEAPSCAN
   com a janela ALARGADA `0x01000000..0x18000000` (cobre o heap baixo, onde vive o próprio
   Console em `0x011dbd10`) também dá 0 (R334P), e (c) a varredura pelo NOME
   (`OBJSCAN=1`, `WEST_CPNAME_SS_16_`) dá **0 acertos** (R334N/O). O muro está entre o token e a
   instância (despacho do comando ou criação a partir do template).
9. Gate final (`/tmp/bfh-n18`, config do card, sem knobs): **591 host faults / 41 presents /
   census 82 draws, 81 UI, mat=0, V=P=W=0, SetTransform=0 / 0 UNIMPLEMENTED** — 14,4
   faults/present contra 17,1 do baseline (531/31): apresenta mais, sem regressão.


## R340 (card t_dbeaa80c) — o `GamePlayObjects.con` do modo ABRE e é LIDO inteiro (73 639 B); 0 objetos porque as LINHAS não são despachadas

Binários **`/tmp/bfh-r334` = `/tmp/bfh-m40`** `5f94848f02045aba11b795ee358ab773` (R340A–R344A) e
**`/tmp/bfh-n12`** `52daeb722bf55978554e45ae13ca0194` (R345A–R347A); `python/bf2/__init__.py`
`612c2296…` intacto. Evidência completa em **`R340_EVIDENCIA.md`**.

- **Título refutado por medição**: `[probe] str()` em `0x514809` devolve
  `Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con`, o `open` recebe esse
  caminho e dá **HIT** (`al=44 outSize=64`); 32/48/64/128 são MISS (só existe a pasta `16` no
  `server.zip`). O console abre por `0x81f407 -> FileManager::vt+0x18` e **lê o arquivo
  inteiro**: a entrada é da classe **`vt=0x00e70b14`** (não `0xe6f4e4`, que é a de arquivo de
  host), tamanho `0x840ce3 -> 0x11fa7` (**73 639 B**), leitura `0x840d30 -> 0x11fa7`.
- **Por que 0 entidades**: as 62 `Object.create` do `.con` estão todas em 5 blocos
  `if v_arg1 == host`; `v_arg1` é gravado em `0x80c809` (`setVar("v_arg1", arg2)`), e `arg2` é
  o rótulo de `0x514d8b` (`vt+0x158` = `0x50edbe`, `mov al,[ecx+0x51]`; `0x514d91` põe
  `"host"` = `0xd75b90`, `0x514d9c` troca por `"client"` = `0xd75b98` quando o byte é 0).
  Medido: cliente = 0; `CGLSRV=1` imprime `[cglsrv] d=900 … 0 -> 1 (rotulo "host")` antes do
  `startLevel` (d=1050).
- **Mesmo como `host`, 0 objetos — com controle positivo do HEAPSCAN** (R347A):
  `0xd7278c LevelManager total=1` e `0xd6fb64 GameClient total=1` na mesma varredura, contra
  `0xdfb1f4 ControlPoint / 0xdfa5b4 SpawnPoint / 0xdf90a4 ObjectSpawner / 0xe06254 PCO /
  0xe1eb3c Camera = 0`. Ou seja: nenhum objeto da classe ObjectSpawner (`0xdf90a4`) fica vivo,
  apesar de os 114 `ObjectTemplate.create` serem incondicionais ⇒ **o texto lido não chega a
  ser despachado**. Segunda medida: uma sonda
  `run NoSuchProbe_zzz.con` é aberta pelo executor (`eax=1`) e o `run` interno nunca ocorre, e
  nenhum dos `run` do `Init.con` do nível aparece em 7 rodadas.
- **Descartado com medida**: caminho/mount/prefixo, `open`, `size`, `read`, e o slot de
  arquivo de host (`0x835f9b/0x836968` não é usado por `.con` de mount — foi o meu primeiro
  erro de instrumento).
- **Gate**: host faults 480–648 (baseline 495–537), census `82 draws / 81 UI / tris 1516–1618`,
  `mat=0`, `V=P=W=0`, 0 `.mesh`; PNGs `1cfe5fed…` (900) e `e4f663df…` (1400/2000) — os mesmos
  repetidos ⇒ critério (b)/(c) **não** fechado.
- **Próximo**: instrumentar o despacho de linha do console (`Console::exec 0x4947ba`, o ponto
  onde o buffer de `0x80c56a` vira comando; `GTRACE=0x4947ba`) — o card t_99a31d03 já mediu
  esse `exec` devolvendo `false` para TODO comando; é a mesma família do comparador de
  `std::map<string,…>`, não do caminho do arquivo.

## R367 (card t_97049c84) — o Console **APLICA** as linhas: o mapa tinha 3221 comandos; faltava o HLE de `std::ws` + o `nargs` da forma manipuladora

Binário **`/tmp/bfh-l16`** `2c5a35dbd8041e389888c71d779d433a`. Evidência completa em
**`R367_EVIDENCIA.md`**. `python/bf2/__init__.py` `612c2296…` intacto.

- **Premissa do card corrigida (1)**: `GTRACE=0080a45a` **não pode** funcionar — o call em
  `0x80dbba` é DIRETO (`e8 9b c8 ff ff`), então `dispatch_patch` nunca o vê. O instrumento certo é
  renomear `sub_0080a45a` no `.o` e ocupar o símbolo (wrapper `LINEDBG`).
- **Premissa corrigida (2)**: o mapa de comandos **não** está vazio. `[0x113199c]` = objeto
  estático `0x11df1d0` (ctor `sub_00863ff6` via thunk de init `sub_00cf6ac0`, tabela de ctors em
  0xd223d0 iterada pelo `_initterm` que o HLE já executava); `_Mysize=**3221**` e
  `"Customization"+"addRemoveGroup" -> 01168010` resolve. O knob `DCON` existente é que estava
  quebrado (imprime `ebp+8` antes do `__SEH_prolog4` = frame do chamador).
- **Causa raiz (2 defeitos em série no HLE de MSVCP90)**:
  (a) `ss >> std::ws` (forma **manipuladora** de `>>`) caía no `return 1` genérico sem andar o
  cursor → o splitter de argumentos do Console (`0x809514`) via o **espaço**, produzia token vazio e
  devolvia **-1** (0x809722) → `0x80a45a` devolvia 2 em `0x80aa67`, **antes** do lookup (0x80b1fc),
  sem mensagem;
  (b) com o `ws` andando, cada `ss >> ws` **vazava 4 bytes** (`msvcp_args.h` diz nargs=0, a função é
  `__thiscall` com 1 arg / `ret 4`) → o epílogo SEH `__EH_epilog3` (0x8adfff) restaurava
  `edi/esi/ebx` de slots errados: o `esi` do chamador (o Console, 0x011dbd10) voltava
  `0xa298633c` e o `ebx` (ponteiro do token) um endereço de pilha → `token[dot]=='.'` lia lixo →
  **"Wrong syntax!"** em todo `ObjectTemplate.create`.
- **Conserto**: handler de `ws` em `msvcp_str.c` (magic de import + pula espaço) e
  `imp_nargs_fix()` em `win32.c` (`nargs=1` para `??5?$basic_istream`/`??6?$basic_ostream` com
  `@P6AAAV`, nos 3 pontos de ajuste de `esp`).
- **Medido**: `[find] "ObjectTemplate"+"create" -> 011fed40` e a linha devolve **eax=0**; 6107
  `ObjectTemplate.create`, 5327 `addTemplate`, 4118 `createComponent`, 1926
  `GeometryTemplate.create` por rodada; `HEAPSCAN vt=0xe9d6ec total=**666**` (era 1, falso
  positivo); o `GamePlayObjects.con` do nível (`…/gpm_tdm/16/…`) aplica
  `ObjectTemplate.create ObjectSpawner WEST_CPNAME_SS_16_*` com **eax=0**; e o loader pede
  geometria real: **14** `Levels\seaside_skirmish\Roads\dirtroad*_compiled.mesh` (primeiro =
  `dirtroad01_compiled.mesh`, `ret=0x70191b52` = RendDX9).
- **Gate**: R366A 805 host faults, 3480 presents (17,4 fps — o boot agora **faz** o trabalho),
  `[census] present 3480: draws=46 ff=46 ui=45 tris=1030 mat=0 V=P=W=0`, PNGs
  `1cfe5fed/dc8d37e7/e4f663df` (os mesmos ⇒ **critério de cena do mundo não fecha**).
  `CGLSRV=1` (R367A) cai em **spin do transporte** (`[tx] 0x8e9365`) com 110 604 pager faults.
- **Próximos** (cards criados): classe do template ignorada (`ObjectTemplate.create ObjectSpawner`
  ok mas todos os 666 templates com a vtable-base `0xe9d6ec`; `0xdf9354`/`0xdfb694` seguem 0);
  argumento entre aspas rejeitado pelo splitter (4583 `-1`); `path=".dds"` com nome vazio (1488×);
  spin do transporte com `CGLSRV=1`.

## t_fc0fb2a7 (R370/R371/R372/TFC0MIN) — despacho de LINHA provado; critério cheio barra na CLASSE
Binário `/tmp/bfh-r367` md5 2c5a35dbd8041e389888c71d779d433a; evidência completa em `R370_EVIDENCIA.md`,
logs duráveis em `ev-t_fc0fb2a7/`. **Mínimo FECHADO**: `RUNCON=probe_exec_t_dbeaa80c.con` →
`[line] #209535 "run NoSuchProbe_zzz.con"` → `[script] vt+0x18 path="NoSuchProbe_zzz.con"` (TFC0MIN,
controles `[scan] vt=00d7278c/0x00d6fb64 = 1`). **Cheio NÃO**: `probe_osm` abre (`eax=1`) e as 6 linhas
executam com `eax=0` (inclusive `Object.create PROBE_OSM_1`), mas `HEAPSCAN` dá 0xdf90a4=0xdfb1f4=
0xdf9354=0 e a população 0xe9d6ec fica **666 antes e depois** do probe (R372A, scans d=1025..1425,
probe em d=1125) — `ObjectTemplate.create` devolve sucesso e **não cria objeto nenhum**. Parede =
classe/instanciação (card t_96a7b418), não Console. Gate: faults 514–761, census `draws=46 ff=46 ui=45
tris~1100 mat=0`, PNGs 1cfe5fed/e4f663df, 6 `[hle] UNIMPLEMENTED` = baseline R366A, `python/bf2/__init__.py`
612c22961dcc64fd13ed129175d6c4f7 intacto. Armadilhas: `AT` é em dispatches (CLIT=150 só chega a d≈1060);
`/tmp/<TAG>_client.log` é global (R370A foi sobrescrito por outro worker → repetido como TFC0MIN).

## R380 (card t_33e73ec6) — os `path=".dds"` NAO sao basename perdido: e' `getTexture` com sufixo VAZIO
Binario **`/tmp/bfh-t33final`** `50864a60b9b8c47e4effb34f71980b32` (build com os `/tmp/bfhrt4` +
`/tmp/bfhobj4` + `/tmp/rdxobj` COMPARTILHADOS, sem renomear simbolo). Evidencia completa em
**`R380_EVIDENCIA.md`** e `R380_GATE.txt`. `python/bf2/__init__.py` `612c2296…` intacto.

- **Premissa do card REFUTADA**: o nome do asset nao se perde. O token do `.tai` chega ao
  `TextureManager::getTexture` (RendDX9 `0x10005f83`) **completo** — medido em `str_assign`:
  `assign(dst=05fedfd8 n=54) "Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,"` (ret
  `0x70034eff`, copia por valor) — e quem descarta e' o **proprio engine**: em `0x10038463`
  (`cmp [esi+0x110],0 / je 0x100384e6`) ele so' monta `<nome> + "_" + <sufixo> + ".dds"` quando o
  sufixo (string em `this+0xfc`, `_Mysize = [this+0x110]`) e' NAO vazio; vazio, ele chama o
  resolvedor `0x1000289c` com a string **vazia** -> `exists("")`, `""+".dds"`, `""+".tga"`.
- **Sufixo vazio por configuracao**: `Levels/<nivel>/InitLogic.con` traz
  `texturemanager.customTextureSuffix ""` (16 `server.zip`, string `customTextureSuffix` no DLL).
  Ou seja: o `.dds` vazio e' comportamento do engine original, uma sonda morta por linha de `.tai`
  — **nao** e' carga de textura (o card acertou nisso) e **nao** e' defeito de caminho.
- **Carga de textura de verdade, com caminho completo e `size>0` na mesma rodada**: 338 `open()`
  com `outSize>0`, entre eles `objects/effects/decals/textures/atlas/decalatlas0.dds` (67 B),
  `menu/atlas/memeatlas_010.dds` (28), `common/textures/conicalatt.dds` (30).
- **Gate**: R380A vs **controle R380B** (`/tmp/bfh-l16`, receita identica): `[census] present 1040:
  draws=11 ff=11 ui=10 tris=332 mat=0 V=P=W=0` **identico**, PNGs `1cfe5fed/dc8d37e7/e4f663df`
  **identicos**, 14 `.mesh`, faults 2856 vs 2601. A diferenca contra a tabela do R366A (3480
  presents/`draws=46`/805 faults) e' do `SCRDBG`, que imprime 10 frames de cadeia por `.con`
  (>5000/rodada) e deixa a rodada lenta.
- **Instrumentos novos (default OFF)**: `OPENBT` estendido para "so' extensao" (`path=".dds"`),
  `bfh_bt_fp` (cadeia por **EBP**; o `guest_backtrace` linear pega lixo de pilha), `TEXDBG` no
  `operator+` e no `str_assign`, e o wrapper de `getTexture` atras de `#ifdef BFH_GETTEXTURE_PROBE`
  (exige `objcopy --redefine-sym sub_70005f83=sub_70005f83_lifted` no `shard_0008.o` do modulo —
  fora do build compartilhado de proposito).
- **Proximo** (card criado): o `.mesh` do nivel e' pedido, mas NENHUM `.dds` de material do nivel
  (`*_compiled.dds` das estradas) — parede material→textura, sem relacao com este card.

## t_96a7b418 (R381: T96A1..T96A6) — a CLASSE do template JA' e' instanciada; o `0` era a JANELA do HEAPSCAN
Evidencia completa em **`R381_EVIDENCIA.md`**, logs em `ev-t_96a7b418/`. Bins: `/tmp/bfh-r367`
`2c5a35db…` (T96A1-A4) e `/tmp/bfh-t96a` `b6f431f8c428403e0b962d76a85e2d1a` (T96A5-A6, arvore atual
+ o default novo). `python/bf2/__init__.py` `612c2296…` intacto.

- **Premissa REFUTADA**: `ObjectTemplate.create ObjectSpawner X` resolve a classe, chama o
  creator e **devolve objeto vivo**. `GTRACE=51fdea,6dbd78` (T96A1): 42 chamadas
  `[gt]> 0051fdea ret=008603bf ecx=0000c364 a2=011fed40 a3=100a4920` ->
  `[gt] > 006dbd78 ecx=194133c0 a1=0000c364` -> `eax=194133c0` (o `+0xC` da vtable e' o
  **castTo por handle de tipo**: casa `0xc364`= [0xe99564] e devolve `this`; o creator NAO cai no
  caminho "init=0 -> dtor").
- **Registro de classes** (o "outro mapa" do item 1): vetor de entradas **0x24 B**
  `{+0 id/handle, +4 std::string "dice.hfe.world.ObjectTemplate.<Classe>", +0x20 creator}`
  (`f_00416c6a` ctor, `f_0044c846` push_back); registro por classe no boot, ex.
  `0x58ae9e` push "…ObjectSpawner"(0xd930d0) + creator `0x51fdea` + id `[0xe9975c]`;
  `ControlPoint` = creator `0x520006` / id `[0xe9976c]`; 60 classes em 18 arquivos.
- **Causa raiz do card = defeito do INSTRUMENTO**: `HEAPSCAN` varria
  `0x10000000..0x18000000`, mas o heap vai a `0x60000000` (`heap.c` GH_LIMIT) e os templates
  nascem em **`0x19410690`+**. Com a janela certa (T96A2): `0xdf9354=42`
  (ObjectSpawnerTemplate), `0xdfb694=6` (ControlPointTemplate), `0xdfa5b4=62` (SpawnPoint),
  controles 1/1. **Conserto permanente**: default de `HEAPSCAN_HI` = `0x60000000` em
  `win32_ext.c` (validado em T96A5 sem `LO/HI`).
- **Os "666 templates com vtable-base" nao existem** (T96A6): `0xe9d704` (vtable PRIMARIA de
  ObjectTemplate, `[obj+0]`) = **0**; `0xe9d6ec` e' a SECUNDARIA (`[obj+8]`) e seus acertos
  (684 numa rodada, 575 noutra) tem `+4=0/+8=0/+c=ASCII` — dword dentro de blobs, nao objetos.
- **Entidades** (item 3): com `FORCEHOST=1` (o `Object.create` e' host-only)
  `0xdf90a4 ObjectSpawner=42`, `0xdfb1f4 ControlPoint=6`, `0xdfa5b4 SpawnPoint=62`,
  `0xe06254 PCO=19`. Contagens **1:1** com o `.con` do nivel (42/6/62). `OBJSCAN` por
  `WEST_CPNAME_SS_16_` em `0x70000000..0x79000000` = 0 (nome nao fica nessa faixa; a prova e'
  vtable+RTTI: `.?AVObjectSpawnerTemplate@world@hfe@dice@@` etc.).
- **NAO fechado (item 4)**: `[census] draws=46 mat=0 | xform V=P=W=0` e **`Camera` (0xe1eb3c) = 0**
  — sem camera nao ha view/proj; a parede do RENDER e' camera/material, nao a classe do template.
- **Gate**: `[crt] selftest: PASS (0 failures)` (T96A5 CRTSTEST=1); faults 602-914 (baseline
  480-900); PNGs `1cfe5fed/dc8d37e7/e4f663df` (os de sempre, cena do mundo ainda nao);
  `[hle] UNIMPLEMENTED` 6 no `bfh-r367` e 0 no `bfh-t96a` (a arvore ja tinha os handlers de
  `_strlwr`/`string::insert` do card t_7ed88b2a — diferenca de arvore, nao regressao).
- **Armadilhas**: (1) `HEAPSCAN` default cobria 128 MB de 1,25 GB -> medir com
  `LO=10000000 HI=60000000` antes de dizer "nao existe"; (2) `0xe9d6ec` e' a vtable secundaria,
  vivo = `0xe9d704`; (3) `Object.create` e' host-only -> `FORCEHOST=1`; (4) `AT` e' em
  dispatches (CLIT>=250 p/ AT=1200) e `/tmp/<TAG>_client.log` e' global.
- **Proximo** (card a criar): a **camera/view** — `Camera` (0xe1eb3c) = 0 e `V=P=W=0`; enquanto
  nao existir camera no mundo carregado o `[census]` nunca tera' `mat>0`/`W=1`.

- **Rota FORCEVIEW testada e descartada** (T96A7/T96A8): `FORCEVIEW=level` instala o
  `ClientGameLogic` em `[0x115cdc8]` (`viewwatch: view=0x15cc4b30 vt=0x00d7278c`) mas nao
  desenha: com `FORCEVIEW_AT=1080` o jogo entra em laco de HUD — **240 640**
  `[vsprintf_s] "Ingame/Scoreboard/Optionbar/option_active0.tga"`, ultimo
  `[census] present 1080`, zero presents novos, 608 host faults.

---

## R0B473C21 (card t_0b473c21) — o setter `0x4f5290` NÃO tem chamador: é `PlayerManager::setLocalPlayer`; `engine+0x6c` é o Player LOCAL, não um scene manager; `CameraManager[0x116f62c]=0` neste gate

Binário **`/tmp/bfh-cam2`** (595 011 280 B; RT=/tmp/bfhrt4 SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-cam2).
Relatório **`R_0B473C21_EVIDENCIA.md`**; logs `/tmp/C21{A,B,C}_client.log`;
`python/bf2/__init__.py` continua **`612c22961dcc64fd13ed129175d6c4f7`**.

- **Rótulo do card estava trocado**: `[0x11fd0b4]` é `world::PlayerManager` (vt **`0xd707ac`**),
  `+0x6c` = **Player local**. Getter `getLocalPlayer` = `0x4f528c` (`mov eax,[ecx+0x6c];ret`),
  setter `setLocalPlayer` = `0x4f5290` (slot `+0x38`), `createPlayer` = `0x4f52e1` (slot `+0xbc`),
  `destroyPlayer` = `0x4f59f7` (slot `+0x14`, **zera** `[+0x6c]`). `0x4f5290` só existe em
  `0xd707e4` (**1** ocorrência em todo o binário; 0 call-sites diretos).
- **Medido no runtime (wrapper loga o endereço de retorno)**: `setLocalPlayer`=**0**,
  `createPlayer`=**0**, `PM_slot4(0x4f5bc8)`=**0** chamadas; `getLocalPlayer`=**~6000×** por
  rodada devolvendo **0** (`this=0x100a7990`). Ninguém preenche `[pm+0x6c]`.
- **O falso candidato estático desmontado**: o slot `+0x10`=`0x4f5bc8` tem `call [reg+0x38]`,
  mas sobre `[[0x1175788]]` (não `this`). Dump `[pm]`: `G[0x1175788]=0x1046ea00`,
  `Gvt=0x7037f74c` (**RendDX9**), `Gvt[0x38]=0x70168a75` ≠ `0x4f5290` ⇒ é método D3D.
- **`[0x116f62c]` (CameraManager) = 0x00000000** nesta config (o card anterior via
  `0x16538a00` porque lá `Game::loadLevel` rodava; aqui não). O creator `0x46667d` baila nos
  DOIS testes (`getLocalPlayer==0` e `CameraManager==0`). `vt[0xc4]` do objeto vivo =
  `0x4f59e7` (thunk, NÃO o creator — esse é de `Game`-family vt `0xd6bf38`, nunca instanciada).
- **Teste de caminho `CAMSPAWN=1`** (OFF por padrão): constrói Camera real via ctor `0x74d4e0`
  → `vt=0xe1eb3c`, `HEAPSCAN before=0 after=1` (**ctor/fábrica íntegros**). Mas a câmera não
  persiste (`[pm] getlocal#2000 Camera live=0`) e `xform V=P=W=0` nos **90 presents** —
  **uma Camera avulsa não liga o render**; falta o estado de spawn (Player local + PCO +
  CameraManager + objeto Game).
- **Gate**: (a) FECHADO (chamador/estado com endereço+medição); (b) NÃO fechado como render
  (Camera só transitória, V=P=W=0); fallback entregue (cadeia do setter com ponto exato).
  Sem regressão: 90–94 presents, 1443–1513 faults (baseline 1508), MAPA=4 MAPB=4, 1 writer.
- **Fix real**: o subsistema rede→entidades (spawn do player/PCO) que chamaria `setLocalPlayer`;
  não é flag nem objeto-câmera fabricado.

---

## t_8925741e (R8925) — o criador do PCO não é `0x6ff2aa`; é `0x51fe44` e o chamador (`0x8603bc`) está medido
Evidência completa em **`R_8925741E_EVIDENCIA.md`**. Binário `/tmp/bfh-chain` md5
**`07b2942ae09294f17d557f3d431b73b2`** (knob `PCODBG`); `python/bf2/__init__.py` `612c2296…` intacto.

- **PREMISSA DO CARD REFUTADA**: `0x6ff2aa` é método de `this+0x474` (`call 0x47bab8`), único chamador
  **`0x57a120`**; e `0x6ff2ed` não é `new`, é `mov [esi+0x194], 0xe06254` (sub-vtable
  IPlayerControlObject) dentro do ctor `0x6ff2c6`.
- **Criador real**: registro em `0x58aeef` — nome `"dice.hfe.world.ObjectTemplate.PlayerControlObject"`
  (0xd9309c), **creator `0x51fe44`**, id `[0xe99820]=0xc4c2`. `0x51fe44` = `operator new(0x51c)`
  (`0x40329c`) + ctor `0x6ffb9f` → **PlayerControlObjectTemplate**, vt **`0xe06854`**.
- **Instância**: ctor **`0x6ff2c6`** grava `[0]=0xe06444` (vt primária), `+0xa8=0xe06428`,
  `+0x194=0xe06254`, `+0x198=0xe06224`. Único call site em todo o binário: **`0x702130`** =
  **slot 5 (+0x14) da vtable do PCO** = construtor por posição (`this` em `ecx`, flag de delete em `[esp+8]`).
- **Chamador do criador MEDIDO** (rodada com `FORCELEVEL`, 20×):
  `creator(ret=0x8603bf, em 0x8603bc) ← 0x9371bf (ClassManager[0x11df160]->vt[0x30]) ← 0x936dfd
  ← 0x864920 ← 0x80b513`; `vt[0x30]` = **`0x860386` (`ClassManager::createById`)**, que faz
  `0x8603ae call 0x86012c` (lookup) e `0x8603bc call creator`.
- **Rodada canônica natural**: `tplCreator=0 / ctor=0 / ctorWrap=0`; HEAPSCAN `PCO=0 CameraTemplate=0
  Camera=0 PCOTemplate=0 SpawnPoint=0 ObjectSpawner=0 ControlPoint=0`, `Player=1`; 1520 host faults,
  100 presents, `draws=15 ui=12 tris=458 V=P=W=0`; PNGs `1cfe5fed/d8b49a88` (repetidos).
- **Por que**: o cliente executa 1587 `.con` (Init/ClientArchives/HUD) e **zero** do nível →
  `tplCreator=0`; `GamePlayObjects.con` (onde estão os 62 `Object.create`) **nunca é aberto** e os
  `Object.create` são host-gated. Com `FORCELEVEL`: 2823 scripts, 20 templates, **0 instâncias**.
- **Refutado também**: nesta rodada `PlayerActionManager::` setter `0x6b2ee5` e `GhostManager::`
  setter `0x69f0e1` (os dois de `ClientConnection::vt[0x18]`) = **0 chamadas**.
- **Falta (com endereço)**: o call site do slot 5 (`0x702130`) = fábrica de instância do `ObjectTemplate`;
  candidato estático `0x72fdb5` (`push 0x2b0` + `call [eax+0x14]`), não verificado. O caminho natural
  do cliente é o **netcode** (spawn/create object), que o `R100_server.py` não envia.
- **Armadilha nova**: `dispatch_patch` **não** intercepta chamada direta do lift (o lift emite
  chamada C para `f_00xxxxx`). Medir `0x702130`/`0x51fe44` (ponteiro) e não o corpo chamado direto.

## t_b6bef311 (R8926) — fábrica de instância = `vt[+0x50]` do template (`0x6fff30`); PCO, CameraTemplate e Camera MEDIDOS
Evidência completa em **`R_B6BEF311_EVIDENCIA.md`**. Binários: `/tmp/bfh-chain2` `e25b29db…` e
`/tmp/bfh-chain3` `e5bfa32a…` (a partir de `/tmp/bfh-chain` `07b2942a…`); `python/bf2` `612c2296…`; `0x86012c` intocado.

- **PREMISSA DO CARD REFUTADA (2×)**: `0x702130` **não** é construtor — é o **scalar deleting destructor**
  (o `release()` em `0x701dbd`, slot 2 de `0xe06444`, faz `--[this+0x19c]` e, no zero, chama
  `[vt+0x14](1)` = `0x702130`); e `0x6ff2c6` é o **DESTRUTOR** (destrói membros, sem zero-init).
  O **ctor real é `0x6ff4e9`** (`[this]=0xe06444`, `+0x194=0xe06254`, refcount `+0x19c=1`,
  template em `+0x1a0`) e a **fábrica de instância é `vt[+0x50]` da vtable do template** =
  **`0xe06854+0x50 = 0xe068a4 = 0x6fff30`**: `push 0x470; operator new; push template; call 0x6ff4e9`.
  Candidato `0x72fdb5` do card refutado (é `new(0x2b0)+ctor 0x72f8a3`, outra classe).
- **Causa raiz do "PCO nunca nasce"**: o `startLevel` passa `v_arg1` = "client"/"host" lendo
  `byte[ClientGameLogic+0x51]` (`0x50edbe`, slot `vt+0x158`); com "client" todo o bloco
  `if v_arg1 == host` de `GamePlayObjects.con` (62 `Object.create`) é pulado. O **`CGLSRV=1`**
  (já default do `PCO_gate.sh`) força "host" → o mundo é criado. `FORCEHOST` é dispensável (controle medido).
- **Medido (17 criações)**: `FACTORY 0x6fff30` com `tplvt=0xe06854`, call sites **`0x929768`** (7×,
  dentro de `0x929755` = método do template que faz `vt[0x50](); obj->vt[0x1c](); obj->vt[0x34]()`) e
  **`0x7467fb`** (10×, caminho de spawn registrado); objeto resultante com o layout exato do PCO.
- **HEAPSCAN (janela nova `0x2a000000..0x2b000000`, knob `PCOWIDE`)**: `PCO=1` (`+0x194=0x2a5d8ca4`),
  **`CameraTemplate=1`**, **`Camera=1`** (com `[+0x24]=CameraTemplate`), `PCOTemplate=13`,
  `SpawnPoint=63`, `ObjectSpawner=42`, `ControlPoint=6`. A janela antiga `0x10000000..0x20000000`
  não cobria o heap do mundo — era só isso.
- **Falta**: nenhum frame do mundo (`draws=11 xform V=P=W=0`, PNGs `1cfe5fed`/`e4f663df`), porque a
  `Camera` criada não é a view do jogador; e 2 de 3 rodadas host-mode morrem em **stack overflow** do
  interpretador (`eip=0x0080907b`, recursão `0x839d22→0x81f001/0x81f2bb`) logo após as 17 criações.

## t_ae9d8615 (R8926) — possess do jogador MEDIDO (ClientConnection::setControlObject 0x699253) e o ponto exato onde o console para
Binarios: /tmp/bfh-chain3 e5bfa32a (card), chain4 8264f2b1, chain5 977e653c, chain6 2fbaf13e.
Evidencia completa em **R_AE9D8615_EVIDENCIA.md** e **R_AE9D8615_GATE.txt**. python/bf2/__init__.py
612c22961dcc64fd13ed129175d6c4f7 intacto; 0x86012c nao patchado; 1 writer (flock).

- **A cadeia do possess esta completa e foi EXECUTADA**: `0x591a6c Game->vt[0x0c](0x1d4c2)` — o
  `GameServer` (0x4f0345) rejeita 0x1d4c2 (aceita 1/0x1d4c0/0x1d4c1), o `GameClient` (0x4f4a00)
  aceita e devolve `this+0xa8`; `0x591a7e o1->vt[0x20]` = `0x4f075c` = `mov eax,[ecx+0x18]` =>
  `ebx = *(GameClient+0xc0)`; MEDIDO `*(GameClient+0xc0)=0x1cda7f90 vt=0xde7f6c` =
  **dice::hfe::ClientConnection**; `0x591af0 ebx->vt[0x18](player)` = **0x699253 =
  ClientConnection::setControlObject** (`[conn+8]=player`, `[conn+0x24]->0x6b2ee5`,
  `[conn+0x2c]->0x69f0e1`).
- **Executado de verdade (R8926G)**: createPlayer real 0x4f5493 -> `0x2a6597a0 (hfe::Player)`;
  setLocalPlayer OK; possess `0x699253` -> `eax=player`; HEAPSCAN pos-possess
  **PCO=17, Camera=7, Player=2**.
- **Premissa corrigida**: as 17 criacoes NAO vem do `Object.create` do GamePlayObjects.con (esse ja
  cria ObjectSpawner=42/SpawnPoint=63/ControlPoint=6). Elas nascem DEPOIS de GameLogicSettings.con
  (+ScoreManagerSettings.con -> 0), na instanciacao do startLevel, e as 17 sao destruidas na
  sequencia (`ctorWrap 0x702130`, `[this]=0xe9d934` = IObject). Em BFH veiculo = PlayerControlObject.
- **Onde o console para**: ultima linha executada = `[line] #200626 "animationTrigger.addBundle
  flag_idle"` = ULTIMA linha de `Objects/Common/flags/AnimationSystem.inc`; o retorno do include
  nunca completa (R8926D/E congelam no mesmo #200626, rc=124; R8926C rc=139 com 38320 faults).
  `0x839d22` (recursao) tem call sites 0x809aef/0x809e2b (0x809727) e 0x80c6fa/0x80ca64
  (0x80c2c1 = Console::loadScript).
- **Gate (a) NAO** (xform V=P=W=0, presents param em 1040, PNGs 1cfe5fed/e4f663df). **(b) SIM**
  (enderecos acima). Knobs novos OFF por padrao: `SCOPEDBG`, `POSSESS` (e `g_bfh_lastline` no
  LINEDBG).
- **Proximo**: (1) o crash da cauda do nivel e o unico muro antes de um frame; ele acontece no
  retorno de `flags/AnimationSystem.inc` (medir 0x839d22 com simbolo renomeado, nao dispatch_patch);
  (2) mover o possess para DEPOIS da cauda (a injecao no meio da fabrica derruba em RendDX9
  0x701420cb); (3) passar o `world` correto ao createPlayer (0xe995a8 nao tem o mundo).

## t_8d23372f (R8927) — "recursao" da cauda REFUTADA; arena de heap estourada; possess movido para depois do nivel
Evidencia completa em **`R_8D23372F_EVIDENCIA.md`** e **`R_8D23372F_GATE.txt`**; excertos em
`ev-t_8d23372f/`. Binarios: chain7 335f72c9, chain8 488ed43b, chain9 64337a85, chain10 e76f4153,
chain11 eefc914c (partida chain6 2fbaf13e). `python/bf2/__init__.py` 612c2296... intacto;
0x86012c nao patchado; knobs novos default OFF.

- **0x839d22 NAO e' recursao (medido com o simbolo renomeado, knob SCOPEWRAP)**: profundidade 1..2,
  `spdelta` CONSTANTE 0x2a90 do inicio ao fim; 0x80904d chamado ~3700x em depth 1..5. A hipotese do
  card (laco em 0x839d22) esta REFUTADA. O `dispatch_patch` nao intercepta mesmo -- confirmado.
- **Muro real 1**: dentro de `sub_0080c4fd` (leitor de linha do loadScript) o comprimento do token sai
  corrompido: `0x80c549 call 0x81f01d` -> `edi=0x10268270` -> `0x80c55c call 0x4032af` = new(270 959 218).
  BIG alloc medido com guest stack 0x80c561 <- 0x4f3f5a <- 0x80ff9b <- 0x4f3aaa <- 0x59035c.
- **Muro real 2**: `heap bump arena exhausted at 0x2eff18b0` -- o `gheap_alloc` (malloc do guest,
  bump SEM free) esgota os 495 MB de 0x10000000..0x2F000000 carregando o nivel. FIX medido: segunda
  arena 0x40000000..0x6D000000 (knob implicito, log `[heap] arena ... continuando em`). Com ela o
  `Game::loadLevel(0x4e8f5f)` RETORNA (o nivel termina de carregar pela primeira vez).
- **Possess DEPOIS do nivel (knob LEVELDONE=1, em win32_ext.c no retorno do loadLevel)**: medido
  `createPlayer 0x4f5493 -> 0x40aaccf0 hfe::Player`, `setLocalPlayer OK ([pm+0x6c]==player)`,
  possess `0x699253(this=0x1c4d5e30, player=0x40aaccf0) -> eax=player`; sem o rc=139 imediato da
  injecao na 17a criacao (rodada termina rc=124, cliente vivo).
- **`world` do createPlayer REFUTADO por disasm**: em 0x4f5493 `[ebp+8]` nunca e' lido (so
  [ebp+0xc]=nome e [ebp+0x10]=team). O valor lixo 0x0000c3ea nao tem efeito.
- **Proximo elo do render (medido)**: `0x46667d` (Game::vt[0xc4]) chama
  `CameraManager->vt[0x38]=0x508e36(Player+0x140, Player+0x164)` e falha com
  `[Player+0x140]=0` (getter 0x6c491a) e `[Player+0x164]=0xffffffff` (getter 0x6c49ff) -- falta o
  objeto de controle/PCO do spawn do servidor. `CameraManager` EXISTE agora
  (`[0x116f62c]=0x1cc14a50 vt=0xd73b3c`); `CameraTemplate::vt[0x50]=0x74e45f` CRIA Camera real
  (`0x40aaf7c0 vt=0xe1eb3c`) que nunca e' registrada.
- **Gate (a) NAO**: `[census] present 1040: draws=11 ... xform V=0 P=0 W=0`, PNG 1cfe5fed.
  Fallback "proximo endereco exato" SIM (§5 da evidencia). `0x485053` (handler do "Debug assertion
  failed!" -> MessageBox+exit(42)) ganhou hook NOASSERT (medido em CollisionMeshTemplate.cpp:345).

## t_969da078 (R969) — `[Player+0x140]` e `[Player+0x164]`: writers achados, premissas REFUTADAS, o "registro" e' SquadManager
Evidencia completa em **`R_969DA078_EVIDENCIA.md`**; gates em `/tmp/WF48A_gate.txt` e `/tmp/WF48B_gate.txt`.
Binarios: chain12 `99f3606c` (WF48A) e chain13 `c691f9ae` (WF48B), a partir de chain11 `eefc914c`.
`python/bf2/__init__.py` `612c2296...` intacto; `0x86012c` nao patchado; 1 writer (flock).

- **Writer de `+0x140`**: SO' o ctor `0x6bfa5d` (`0x6bfb70 mov [esi+0x140],eax` com `eax=[ebp+8]`). O
  argumento e' o TIME: `createPlayer 0x4f5493` faz `push [ebp+0x10]` depois de validar o time contra
  `PM->vt[0x20]`. **PROVADO EM RODA**: `FPTEAM=0` -> getter `0x6c491a` = 0; `FPTEAM=1` -> = 1.
  Ou seja `[Player+0x140]=0` NAO e' "ponteiro faltando": e' o time 0.
- **Writer de `+0x164`**: ctor grava `-1` (`0x6bfbcd`); o setter e' o slot **vt[0x104] = `0x6b7179`**
  (sem `call` direto no binario), e o unico caminho de engine que o dispara e'
  `Player::applySpawnData 0x6b4751` (vt[0x520]) chamado em `0x4e3f56` por
  **`GameServer::vt[0x20] = 0x4e3d86`** (deserializador do evento de spawn).
- **MEDIDO: nenhum dos dois roda no gate.** Com `WRFIELD=1`, 0 chamadas de `0x6b7179`, `0x6b4751` e
  `0x4e3d86` em ~300 s. O `SCRIPT` do servidor nao manda evento de spawn -> `[+0x164]` fica `-1` e
  `applySpawnData` nunca chega em `0x6b4770`.
- **Etiquetas erradas corrigidas por RTTI do proprio PE**: `[0x116f62c]` (vt `0xd73b3c`) e'
  **`hfe::dice::SquadManager`**, NAO CameraManager; `0x46667d` esta em **vt[0xb8]** (nao vt[0xc4];
  o `0xc4` da vtable `0xd6fb64` e' `0x466f30`). Logo `0x508e36` = consulta de squad
  `(squadId, byte, time)` e devolver 0 com `squadId=-1` e' o comportamento CERTO.
- **Ordem dos argumentos MEDIDA** (`CMREG=1`): `0x508e36 arg1=0xffffffff ([+0x164]) arg2=0
  arg3=0x00000001 ([+0x140]=time) ret=0x004666bd -> al=0`. O card tinha os dois campos trocados.
- **`CMAP=1`**: mapa interno do SquadManager sem NENHUMA chave 0..0x40 (`total de pares = 0`) -- nao ha
  estado de squad nenhum, coerente com jogador sem squad.
- **Gate (a)/(c) NAO**: `[census] present 1040: draws=11 tris=332 xform V=P=W=0`, PNG `1cfe5fed`,
  rc=124. Host faults 92 495 (WF48A) / 85 080 (WF48B), mesma ordem da rodada anterior (179 629).
- **Proximo** (o muro real do frame): o renderer nunca declara WORLD/VIEW/PROJECTION (census conta
  `SetTransform` do proprio jogo) -- o mundo nao e' submetido, so UI. Investigar o passo
  RenderWorld/SceneManager do frame, nao o `0x46667d`.

## t_814d3912 (R814) — o spawn do jogador: a porta real e' `GameServer.vt[0x20]`, e o muro e' a
instancia da classe `Backend`

Evidencia completa em **`R_814D3912_EVIDENCIA.md`**; gate em `R_814D3912_GATE.txt` (WF49H,
`/tmp/bfh-chain22` `7d6d36a4ba35e64e26d09990bf721350`). Binarios da serie: chain15..chain22.
`python/bf2/__init__.py` `612c2296...` intacto; 1 writer (flock). Knobs novos default OFF em
`pool_local_probe.c`: `SPAWNPORT=<type>`, `SPAWNDIRECT`, `SPAWNFORCE`, `SPAWNPORT_NAME`.

- **Alvo errado corrigido**: `[0x11fd0b4]` e' o **PlayerManager** (`[[...]]+0x20 = 0x4f5aee`,
  medido em roda); o GameServer e' o objeto de 0x208 B do ctor `0x4e97e4`, com sub-vtable
  `0xd6c084` em `[obj+0xa8]` (o `0x4e3d86` faz `add ebx,-0xa8`). Varredura de heap por
  `0xd6bf44` + checagem de `[obj+0xa8]`: 1 instancia, `slot 0x20 = 0x4e3d86` exato.
- **Nenhum call direto** para `0x4e3d86` no PE: o dword aparece **1 vez**, em `.rdata 0xd6c0a4`
  = `vtable 0xd6c084+0x20` -> so' dispatch virtual; **0 chamadas** espontaneas medidas (`WRFIELD`).
- **`0x480608(this=[0x1175df4]=0x01175dcc, type, id)`** (18 call sites, todos emissores do lado
  servidor) chama `PlayerManager.vt[0x20]` em `0x4806a3` e **nao** o GameServer. Com `type=5,id=0`
  retorna 0 porque o predicado `0x4802a6(entrada 0x100eaf00) == 0` (gate `cgl.vt[0x158]` esteve
  aberto, `al=1`; `HOSTMODE=1` nao muda).
- **Atalho rotulado no deserializador** `0x4e3d86(GS+0xa8, &"POCHero", 0)`: a cadeia do jogo roda
  e para em `0x4e3eab`: `ClassManager.vt[0x48]("Backend")` = `0x1004b870` (classe OK) ->
  `classe->vt[0x20]()` = `0x1c4537e0` -> `->vt[0x18]()` = `0x66f1f5`, que le `[+0x38]` e devolve 0
  porque o campo e' **`0xffffffff` = "sem instancia"**. Sem instancia do `Backend` o spawn do
  engine e' no-op: `applySpawnData 0x6b4751` (em `0x4e3f56`) nunca roda.
- **Gate (a) PASS pela alternativa minima rotulada** (WF49H): `setControlObjectId 0x6b7179 #1
  this=0x40ac1800 arg=0` (`+0x164=0xffffffff`) `ret=0x006b4776` <== localPlayer;
  `[+0x164]`: `0xffffffff -> 0x00000000`. **Gate (b) NAO**: `draws=11`, `xform V=P=W=0`, PNG
  `1cfe5fed`, rc=124, host faults 20 753. Spawn **natural**: NAO.
- **Proximo**: instanciar a classe `Backend` antes do spawn (`0x66f2b9` grava `[+0x38]`;
  criacao por classe = `ClassManager.vt[0x40]`, precedente `0x408f22` que cria o `Game`) e
  descobrir quem liga o predicado `0x4802a6` da entrada tipo 5.

## t_0454ff4b — `Backend` existe, `0x408f22` é state gate `GSIsServer`, chamador NATURAL medido

Binário `/tmp/bfh-chain25` `2eda18c60013ba3ef4b5f4cb9c17ddbc`; evidência `R_0454FF4B_EVIDENCIA.md`,
bruto `R_0454FF4B_GATE.txt`. `python/bf2/__init__.py` `612c2296...` intacto; 1 writer (flock).

- **Premissa do card REFUTADA**: o `Backend` **não** está sem instância. O próprio jogo o cria por
  `ClassManager.vt[0x40]` em `0x860a8c` (**ret `0x860a91`**): registro `dice.hfe.Backend`
  **id `0x1d902`**, creator `0x416f70` = `new(0x208)` + ctor `0x4b4a8a` (vt `0xd565b4`),
  singleton `[0x115cdc0]`. Descritor = ctor `0x4065fc` (`+0x1c`=dest, `+0x20`=id1, `+0x24`=id2,
  `+0x28`=flags); descritor do jogo é `{Backend, dest, 0x1d901, 0x1d902, 2}`. Criamos uma segunda
  instância por esse caminho: `[dest]=0x41c1a640 vt=0x00d565b4`.
- **Por que `0x408f22` não roda**: é o ramo SERVIDOR de `0x408d3b`, atrás de `GSIsServer`
  (`0x408eac` lê `SettingsRepostitory[0x11df15c]->vt[0x50]`; `0x408ed7 je 0x409093`). O cliente usa
  `0x4090d4` (**ret `0x4090d7`**, `id2=0x1d8ab` gameClient) e isso está correto. Com
  `FORCEJOIN_SRV_AT=800` (knob existente, liga `g_fj_want_server`) → **`0x408f22` roda, ret
  `0x00408f25`, `id2=0x1d8aa`**, `[0x116e390]` = GameServer vt `0xd6bf44`. Nota: o hook
  `fj_bool_get` do FORCEJOIN responde 0 fixo para `GSIsServer`; por isso `GSSERVER=1` sozinho não
  muda o gate.
- **Chamador NATURAL do sub-vt slot 0x20 medido**: `0x4e59c7 call [edi+0x20]` (`edi=[esi]`,
  `esi=[0x116e390]+0xa8`) — `this=0x1c1dc768 = obj+0xa8`, `ret=0x004e59ca`, nome vindo de
  `SettingsRepostitory.vt[0x40]("player","GSPlayerName")` = `"POCHero"`. **0 `guest_call` nosso**
  nesse caminho.
- **Muro de agora**: `0x4e3eab`. `ClientInterface` (vt `0xdd3c1c`, `[EABackend+0xb0]`) tem
  `[+0x2c]=[+0x30]=0` (**0 clientes**) e `[+0x38]=-1`; `vt[0x18]=0x66f1f5` devolve 0 →
  `applySpawnData 0x6b4751` nunca roda, `[+0x164]=0xffffffff`, `0x4e3d86` devolve `0xff`.
  `[+0x38]` só é escrito por `0x66f2b9` (de `0x66fc28`/`0x67002a`, métodos do `ClientInterface`) e
  o ctor `0x66fe36` só é chamado de `0x4b5533` (ctor do EABackend) — o vetor nasce vazio.
- **`host faults` desta série é poluído pela varredura** `lp_scan_multi` com `PCOWIDE`
  (0x40000000..0x6D000000 ≈ 185k páginas, 1 fault por página não comprometida): BK1 490 (varredura
  não rodou), BK3 20 730, BK4 48 483 (2 varreduras; 4 rips fixos concentram 40k). Não mede dano no
  guest.
- **Gate**: (a) PASS medido; (b) caminho natural PASS medido; efeito/`applySpawnData` NÃO;
  `[census] V=0 P=0 W=0`, nenhum PNG (rodada morre ~present 800).
- **Próximo**: achar quem faz push no vetor `ClientInterface+0x2c` (e o evento de backend que o
  dispara). **Não reabrir o `Backend`** — ele existe e é criado pelo jogo em `0x860a8c`.

## t_b2dab3d3 — ORDEM do login: o evento do filme + `soldierName` no `enter` (R_B2DAB3D3_EVIDENCIA.md)

- **Binário**: `/tmp/bfh-gate65`. `python/bf2/__init__.py` = `612c2296…` intacto. Knobs novos (OFF):
  `FLOWEV`, `NOTIFY`, `OPTDBG`, `SOLDIERNAME`, `FLOWDRIVE`, `SLOGIN`.
- **MEDIDO: o ActionScript do filme NÃO chama os próprios nativos** — `updateAccountLoginFlow`
  (0x70502798), `getAccountLoginFlowState` (0x7050157d) e `getLoginState` (0x705045b6) têm
  **0 chamadas** em 200 s, com `module_watch` instalado desde a 1ª chamada de vt[0x54]. O estado do
  flow fica em 2 porque ninguém o avança.
- **vt[0x54] chamadores** (histograma por retorno): `004b4961` (tick do EABackend) 1983/2000,
  `7054a0d6` (estado 2 do flow) 9 — **todas do shim** —, `004b441c` (máquina de estados) 2,
  `004b3dbc` 2, resto 1.
- **`vt[0x58]` (0x4b3dfd) não posta evento**: cria um listener (vtable `0xd56454`) e o registra em
  `conn->vt[0x5c]`; `f168 |= 8` na entrada e `0x3ea` (1002) se o registro falhar. O guarda
  `(f168&0x14)==0x14` ("conta **e** soldado já logados") **não é o bug** e nesta cmdline nunca
  dispara (`f168` medido: `0x1→0x3→0x5→0x2d→0x35`). `(5,0)` não existe no exe: `0x8b1e21` é o
  construtor do evento e só é chamado com id=2; quem posta no barramento é `0x4b480c` **(12,4)** e
  `0x4b3da1` **(5,2)**.
- **O `a3` do `enter` vem do FILME**: `loginSoldier(name)` → EABackend `vt[0x2c]=0x4b37ac`, que monta
  duas strings vazias (`0xd5340a/0xd5340b`) e chama `vt[0x28]` com o nome. Medido:
  `s1c0="POCHero"`, `state180=1`, `17c=1`. No caminho da conta (`0x401f58`) as três strings seguem
  vazias: o store de ids (`[0x115ca84]`) está zerado no connect e `repo.get("soldierName") -> ""`.
- **Cascata (GATE3, com `FLOWDRIVE=1 SLOGIN=POCHero`)**: flow `2→3→4→5→6→100`,
  `NuLoginPersona {name=POCHero}` enviado e respondido, Theater `<-N USER {NAME=POCHero, CID=1,
  TID=2}`. `[census] mat=0`, PNG do frame 800 = `e4f663df…` (excluído); faults 432.
- **Aberto**: por que o timer/EnterFrame do SWF não dispara (último elo natural); `mat=0`/render
  (outro card); apresentação morre ~present 800 (já conhecido).

## t_92e20f50 — o ActionScript do SwiffPlayer CHAMA os nativos do login (2-4x, no inicio) e PARA; o tick do SWF roda todo frame

Evidencia completa em **`R_92E20F50_EVIDENCIA.md`**; binario `/tmp/bfh-swfnat` (gate pai
`/tmp/bfh-gate65` intacto). `python/bf2/__init__.py` `612c2296...` intacto; 1 writer; knobs novos
default OFF em `pool_swfnat.c`: `SWFTICK`, `SWFNAT`.

- **PREMISSA DO CARD PAI REFUTADA por medicao**: `updateAccountLoginFlow` 0x70502798,
  `getAccountLoginFlowState` 0x7050157d, `getAccountLoginFlowError` 0x7050346d e
  `isAccountLoginFlowComplete` 0x70503616 SAO chamados pelo ActionScript -- 2/2/2/4 vezes, nos
  primeiros frames -- com `SWFNAT=1`, e o flow `[0x7064a2cc]` anda 0->1. O "0 chamadas em 200 s" do
  card pai e' artefato: `module_fn_at` devolve 0 enquanto o modulo SwiffPlayer nao esta' mapeado (o
  `lp_fe_try_watch` do FLOWEV desiste em 400 tentativas, que correm em ~0,2 s, e o modulo sobe
  segundos depois) -- reproduzido em `/tmp/SWF1_client.log` (`sem corpo ainda (nil)` x400).
- **TICK DO SWF ACHADO E MEDIDO**: `MainMenuLogic::update` (`0x4c570c`, por vtable) faz
  `call [player_vt+0x24]` com `(float dt)` em `0x4c5721`; medido `player_vt=0x705eb6c4`,
  `vt[0x24]=0x70502ba3` = `player::advance` (body `0x1000ff32`: `[+0x14]`=movie root,
  `[+0x448]+=dt`, `[+0xc]->vt[0xe4]`, `[+0x14]->vt[0x14](dt)` = avanco da timeline). Contagem:
  **3999 advances em 4000 frames do app** (SWF2) e 1999/2000 (SWF3). O filme NAO esta' parado.
- **O que para**: o script do filme. Depois de `flowstate: 1/2/3` (TXTT) nenhum `trace()` do filme e
  nenhum dos 30 nativos do bloco de login aparece mais do 3o frame ate' `present 2000` -- padrao de
  `stop()` na timeline. Falta (proximo card, barato): ler o contador de frame de `[root+0x08]`
  (`root=0x1a008b00`) e o subsistema de `setInterval` (`0x10098ae0`), para decidir entre "timeline
  parada" e "timer do player morto"; o pool do `StartupFlow` (sprite 868) tem `pollLoginStatus`,
  `registerCallback`, `bf2.Backend` e a enum `STInit..STFinished`.
- **O filme agora e' LEGIVEL**: `.dfm` = SWF 7 com XOR de 4 bytes `0B AD F0 0D` (rotina em
  `0x1001000c`, chave em `0x100eb5fc`). `mainMenu_west.dfm` -> `FWS` v7, 60 fps, 106 frames, 2252
  ExportAssets, 570 DefineSprite, 296 DoInitAction, 522 961 B de bytecode AVM1. Parser AVM1 proprio
  em `/tmp/avm1c.py` (neste arquivo `ActionPush` e' comprimento UI16, nao count; o count do
  `ActionConstantPool` nao bate com o numero real de strings).
- **Registro dos nativos**: 379 pares nome->thunk extraidos do PE (varredura de `mov [ebp-0x44],imm32`
  + `push <string>`), em `/tmp/nat_table.txt`; registro por `0x1007e965(obj,name,method_info)` com
  `method_info.fn` em `+0x18`. Bloco de login construido por `0x1004dd62` (thunk `0x70504ba1`,
  objeto em `[0x1014a2cc]`).
- **Gates**: SWF1 1085 faults, SWF2 1047, SWF3 574 (baseline ~1508); present 2000 nas tres; PNGs
  900/1400/2000 = `1cfe5fed…` (o congelamento de apresentacao ja' conhecido, outro card).

## t_8cfebf32 — o poll do login para porque o RELOGIO DO FILME anda 0,195 s em 4.000 frames (nem stop() nem clearInterval)

Evidencia completa em **`R_8CFEBF32_EVIDENCIA.md`** (workspace/anexo do card). Binario
**`/tmp/bfh-swffrm`** (incremental sobre `/tmp/bfhrt4`; `python/bf2/__init__.py` `612c2296...`
intacto). Knobs novos, OFF por padrao, em `pool_swfnat.c`: `SWFFRM`, `SWFIV`, `SWFINT`,
`SWFSPR`, `SWFNAT4`. Gate SWF10 (200 s): update=4000 advance=3999, present 654, faults 1000.

- **`updateIntervals 0x70598ae0` NAO e' o subsistema de intervalos**: e' o PROFILER do player
  (strings `display/advance/updateInput/updateIntervals`, `%-8s %-4.4fms`, `TIMERS ---`), e e' o
  `vt[0x14]` do movie root `0x19f80470` — chamado **3999/4000** frames com `gate[0x7064ac01]=0`
  (profiling desligado). O vetor `[0x7064b548]` (5 entradas) sao os cronometros do profiler.
- **setInterval registrado 1x, clearInterval 0x**: nativas `0x7058b6bd`/`0x7058b803` (registro em
  `shard_0012.c`). O container `[obj+0x2810]` mantem a entrada ate' adv=3000.
- **O poll do login dispara 4x em 4.000 frames** (`upd=4 state=4 err=4 complete=8`, hits em
  adv=2, 20, 901, ...). A causa: `player+0x448` (tempo do filme) vai de **1.000 a 1.195 s** em
  4.000 frames (~200 s de parede); o `dt` de `MainMenuLogic::update 0x4c570c` e' ~`0.0005-0.0007`
  por chamada a ~20 Hz — ~75x menor que o tempo real entre chamadas.
- **Nenhum contador de frame incrementa** em `0x00..0x1fc` do root `0x19f80470`, do `[root+8]`
  `0x195fd290` (o `movie_def`: +0x74=60.0f, +0x78=106) nem do objeto avancado por frame
  `[0x7064b770]=0x19f804e0` (vt `0x70605e2c`, advance `0x7058f988`): so' o float `root+0x24` muda.
- **Quem deveria chamar `pollLoginStatus`**: `StartupFlow.beginLogin` (sprite 868, DoInitAction em
  673656) faz `updateManager1.registerCallback(pollLoginStatus, this, 3)`; `UpdateManager`
  (sprite 337) em `resetInterval(n)` faz `clearOwnInterval()` + `m_intervalId =
  setInterval(update, n)`. **Nao** e' frame script (sprite 868 tem 0 frames, pool sem
  `setInterval`/`onEnterFrame`/`stop`) nem `bf2.Backend.registerCallback`.
- **Formato do .dfm (medido)**: 0x88 = UI16 bytes do blob + UI16 nº strings + strings; 0x96/0x8E =
  UI16 de bytes; 0x87 StoreRegister = UI16; 0x8E carrega `nparams` pares (reg,nome) sempre;
  tags `code=w>>6, len=w&0x3F`. Disassembler em `/tmp/avm1d.py` (+ `fnscan.py`).
- **Armadilha**: com `RPROBE=1` o `MODW_MAX=16` enche e `module_watch` posterior NAO instala
  (`table full`) — o watch de `advance` fica em 0 e parece "tick morto". Rodar sem RPROBE (ou
  usar `SWFNAT4` em vez de `SWFNAT`).
- **Aberto**: de onde vem o `dt` (call site de `0x4c570c` no exe) — e' la' que o relogio do filme
  nasce errado; e por que `0x7057b45d` (vt[0x14] da classe `0x7060100c`) tem 0 chamadas.

## t_f0fe5666 — o Present para porque o FRAME nao e' re-entrado: o load do nivel roda dentro dele (e morre)

Evidencia completa em **`R_F0FE5666_EVIDENCIA.md`** + `RODADAS.txt` + `F0FE5666_EXCERTOS.txt`
(workspace/anexos do card). Binario instrumentado **`/tmp/bfh-presstop`** (knob `PRESSTOP=1`, default
OFF: `pool_presstop.c` novo + contador de Present POR THREAD em `com.c` + prints em `bfh_easyweb.c`
para `0x4e8f5f`/`0x51415e`). Gate pai **`/tmp/bfh-gate65`** intocado; `python/bf2/__init__.py`
`612c2296...` intacto; 1 writer.

- **O contador por thread**: em TODAS as batidas o histograma sai `tid<T> sw=N dev=0` — todos os
  Present vem da `IDirect3DSwapChain9::Present` da thread principal; `IDirect3DDevice9::Present` = 0.
- **Quem "para de chamar" e' o frame do front end**: com o congelamento, `presents`, `frames`
  (`0x406eca`), `beginRender` (`0x4c5728`, `ret0=0` sempre) e `endRender` (`0x4c5775`) param no MESMO
  instante (PP7: presents=351, frames=349, begin=348, end=348, 52 batidas). Nao e' `player+0x14==0`,
  nao e' thread morta: nos controles de 600 s (PP3/PP4) `frames==begin==end==presents` ate' 12 240 /
  15 120 presents.
- **O que segura o frame**: o login/join completo faz o ActionScript do filme chamar o host, que roda
  `Game::loadLevel (0x4e8f5f)` -> `LevelManager::startLevel (0x51415e)` (**devolve al=1**) e a passada
  de `.con`/objetos — tudo sincrono, na mesma thread. A pilha no congelamento mostra quadros do
  **SwiffPlayer (AVM1)** acima do exe. Na janela congelada carregam 1 164 `.con` distintos (GATE3:
  1 252) — progresso, nao spin (`eip` muda a cada 2 s).
- **E o load nao termina: ele degenera e mata o processo.** Tempestade de faults pagina-a-pagina
  (`addr` +0x1000; PP8 original: **42 000** faults, 2 rips concentram) e, antes dela, alvo de chamada
  bogado: `setLocalPlayer(0x4f5290)` chamado com `arg=0x009252e1/0x00925348/0xffffffff` (enderecos de
  RETORNO usados como ponteiro de funcao). Desfecho medido: **SIGSEGV em guest `0x100000000` (4 GB),
  `eip=0x009252e1` = `sub_009252af+0x32`** (walker de container), rc=139 (PP7).
- **`mat=0` e' consequencia**: nao existe frame depois do congelamento. O ultimo frame e' a tela de
  loading/UI (GATE3 present 800: draws=46 ui=45 tris=1240). Terrain/Camera exigem o load terminar.
- **Reproducao**: natural e' RARA (1 em 4 rodadas com a config do GATE3: GATE3 congela, PP2/PP3/PP4
  nao). Deterministica com `FORCEJOIN=1 FJAT=400 FJSRV=350` (shim ROTULADO, mesmo caminho de load).
  O controle PP8 (binario ORIGINAL, sem PRESSTOP) repete tempestade + alvo bogado => nao e' a
  instrumentacao.
- **Achado para o gate**: `frame_2000` sai com md5 NOVO (`2693ba32...`) nos controles de 600 s, mas a
  diferenca e' 598 px de TEXTO em (532,297)-(592,310) — censo `draws=11 ui=9 mat=0`. "md5 novo" se
  cumpre sem Terrain/Camera; o item (b) tem de exigir `mat!=0`/`xform!=0`.
- **Proximo**: (1) por que `0x4f5290` e' chamado com endereco de retorno como argumento (vtable/dispatch
  corrompido na pilha do load) — e' o que estoura os 4 GB; (2) a condicao de corrida que faz o join
  natural completar (1/4) para reproduzir sem shim.
