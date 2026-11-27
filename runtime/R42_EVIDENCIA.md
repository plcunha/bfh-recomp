# R42 — card t_f8aa0482: o CPython 2.3.4 do jogo roda (liftado), e para em `_PyExc_Init`

**GATE NÃO CUMPRIDO, mas o muro mudou de lugar — e mudou de natureza.** O que este card atacou
(o `dice_py.dll`, que o R41 nomeou como o bloqueio do servidor) **agora executa no runtime**: o
`bfheroes.exe` chama `Py_Initialize` e o interpretador roda de verdade, com a stdlib
`pylib-2.3.4.zip` que o dono forneceu. A partida ainda não acontece porque a **inicialização do
CPython para em `_PyExc_Init()`** (`exceptions bootstrapping error` → `Py_FatalError` → `abort`),
antes de qualquer script do jogo ser importado.

Nada de credencial inventada, nada de alvo fora do escopo: `dice_py.dll` estava na nossa cópia do
jogo desde o início (`1.581.056 B`, sha256 `a7febf8b95f3…`), e a stdlib veio do dono.

## 0. O gate, como escrito no card

```
cd /root/bfh-work/poc/game && GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match DSET=1 \
  nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe > /tmp/MATCH.log 2>&1
```
| item do PASS | medido | veredito |
|---|---|---|
| (a) `ss -tlnp` com **18567** | **nada** escuta em 18567 (TCP nem UDP) durante toda a rodada; amostras a cada 5 s em `/tmp/ss_match.txt` | **FAIL** |
| (b) cliente conectando em 18567 | nenhuma conexão; o cliente/dedicado não chega a `hostServer` (ver §4) | **FAIL** |
| (c) PNG com geometria de mapa | não há execução do cliente nesta rodada; o front end nem é montado no dedicado | **FAIL** |

O estágio onde para, com nome: **"bootstrap do CPython 2.3.4: `Py_Initialize` não completa"**
(§3). Os estágios anteriores — "servidor dedicado autentica" (R41) e "dice_py liftado e chamado"
(esta rodada) — estão fechados.

## 1. A decisão do dono virou código: `pylib-2.3.4.zip`

```sh
curl -sSL -o /tmp/Python-2.3.4.tgz https://www.python.org/ftp/python/2.3.4/Python-2.3.4.tgz
cd /tmp/py234/Python-2.3.4/Lib && zip -0 -qr pylib-2.3.4.zip . -x "*.pyc" -x "test/*" -x "lib-tk/*"
# → /root/bfh-work/poc/game/pylib-2.3.4.zip  (7.224.892 B, 842 arquivos, STORED)
```

**`-0` (stored) é de propósito**: o `zipimport` do Python 2.3 só lê membro comprimido se o módulo
`zlib` existir; com os arquivos *stored* a importação não depende de zlib nenhum (o `dice_py.dll`
importa `zlib122.dll`, que o runtime ainda não implementa — assim o caminho fica fechado por
construção). O `PySys_SetPath` do próprio binário confirma o nome esperado, medido no log:

```
[pyt] -> PySys_SetPath a0=0x70975e40 a1=0x00000000     # "pylib-2.3.4.zip;scripts"
```

## 2. `dice_py.dll` = CPython 2.3.4, liftado como 4º módulo guest

O binário não é um mistério: **807 exports, todos `Py*`/`_Py*`**, e nenhum `init*`/`PyInit_*`
(os módulos embutidos estão no `PyImport_Inittab`, exportado como dado). Imports: `WSOCK32`,
`zlib122`, `MSVCR71`, `KERNEL32` — **nenhum import do exe**, isto é, os bindings do jogo (`host`)
vivem no próprio `bfheroes.exe` (por isso `Py_InitModule4("host", …)` sai do exe, medido).

Receita usada (mesma do `server.dll`/`SwiffPlayer.dll`):

```sh
cd /root/bfh-work/nfsu2-web-src
.venv/bin/python tools/prepare_module.py /root/bfh-work/poc/game/dice_py.dll \
        0x70800000 /tmp/dpmod gen/dp dp
GENOUT=gen/dpjt RELOCS=/tmp/dpmod/relocs.txt SEEDS=/tmp/dpmod/seeds.txt SYMPFX=dp_ JTSWITCH=1 \
    .venv/bin/python tools/genall.py /tmp/dpmod/image.dll 16
IMPOUT=gen/dpjt/impargs.c SYMPFX=dp_ IMPDLL=/root/bfh-work/poc/game/dice_py.dll \
    .venv/bin/python tools/argcount.py /tmp/dpmod/image.dll
```

| | valor medido |
|---|---|
| base | `0x70800000-0x70983000` (0x70000000=RendDX9, 0x70500000=SwiffPlayer) |
| fixups / imports | **19.102** / **203** |
| funções liftadas | **4.226** (`JTSWITCH=1`; 4.303 sem ele) |
| traps | 143 (`das/daa/aaa/les/aam/int1/lcall/lock add/…`), 0 branch truncado |
| C gerado | 27,5 MB em 16 shards |
| build | `DPOBJ=/tmp/dpobj` no `build_f3d.sh` (`$DPOBJ/*.o` no link) |

Nota sobre `IMPDLL`: o `argcount.py` **recusa** o diretório de imports da cópia relocada
(`image.dll` não tem `DIRECTORY_ENTRY_IMPORT` para o pefile); a variável já existia para isso e foi
usada — sem ela o passo morre com `AttributeError`.

## 3. As cinco correções de runtime que fizeram o Python executar

Sem elas, `dice_py` era um módulo mudo: nenhuma chamada `Py_*` do exe chegava a um corpo liftado.

1. **`win32.c` — `g_imps`/`g_nimps` ignoravam o 4º módulo.** O array combinado de imports era
   montado só com exe+server+renddx9+swiffplayer; os 203 imports do `dice_py` caíam em
   `if (idx >= g_nimps) return 0;` — que **retorna antes do `POP32(c->eip)`**. Resultado medido:
   toda chamada `Py*` devolvia 0 e **deixava o endereço de retorno na pilha** (drift de 4 bytes por
   chamada). Correção: `g_nimps` soma `g_dp_imp_count` e o `memcpy` do bloco `g_dp_imp` entrou.
2. **`win32.c` — imports estáticos de módulo liftado no IAT do exe.** Os 47 imports `dice_py.dll`
   do exe eram servidos como *stub* de HLE. Agora, quando o módulo está mapeado, o slot recebe o
   **endereço do export real** (`module_proc_name`, novo em `module.c`): para função, o corpo
   liftado; para objeto de **dados** (`_Py_NoneStruct`, `PyExc_*`, `PyInt_Type`, `Py_VerboseFlag`,
   `PyImport_Inittab`…), o endereço dentro da imagem mapeada — que é o que o `mov eax,[iat]` do
   guest espera. Medido: **47/47 bound**, zero `[dice_py] no export for import`.
3. **`win32.c` — duplo pop de argumentos (o bug que matou o `Py_Initialize`).** O `dice_py` é C
   puro: **todo** call site liftado dele faz `add esp,N` depois do `call`, e o `win32_call` ainda
   popava `4*nargs`. Medido com instrumentação dentro do `PyThreadState_New` liftado:
   ```
   [pyi] TS_New store: tstate=0x10bd2378 interp_arg=0x10bd2358
   [pyi]   pre alloc_lock slot=0x05feea0c holds=0x00000001 esp-ebp=-8   <- o `push 1` caiu no local
   [pyi] TS_New exit: [ebp-4]=0x10bd2358                                <- devolveu o INTERPRETER
   [pyi] PyInit swap site: interp=0x10bd2358 tstate[ebp-0xc]=0x10bd2358
   [pyi] PyImport_GetModuleDict … modules=0x00000000 → "no module dictionary!"
   ```
   Isto é: `PyThreadState_Swap()` guardava o **ponteiro do interpréter** como thread state e todo
   `PyImport_GetModuleDict()` achava `interp->modules == NULL`. Correção:
   `if (module_of_import(idx) != 4) c->esp += 4*nargs;` (o call site do módulo pops sozinho).
   Depois disso: `tstate=0x10bd2378 interp=0x10bd2328 modules=0x10bd55d0` — os três válidos.
4. **`module.c`/`main.c` — ordem de carga.** O `dice_py` é import **estático** do exe, então a
   imagem tem de estar mapeada **antes** do `win32_init()` (que faz o bind do IAT): o
   `module_preload("dice_py.dll")` foi para antes de `dispatch_init(); win32_init();`, e o
   `DllMain(PROCESS_ATTACH)` (CRT init) roda logo depois do setup da CPU — a mesma ordem do
   Windows. `g_mods[]` foi de 3 para 4 entradas (`{g_dp_*}` no fim, para não deslocar os índices
   dos módulos 1..3).
5. **`win32.c` — `abort()` é noreturn.** Era stub (devolvia 0). O `Py_FatalError` do CPython
   imprime a mensagem e chama `abort()`; devolver 0 fazia o guest **continuar executando com o
   interpréter meio construído** e morrer num SIGSEGV em `0x708308c8` (`ebp=0xa`) que enterrava a
   mensagem real. Agora `abort()` encerra o processo (`exit 3`) com backtrace — o erro fatal fica
   como última linha do log, como no Windows.

Instrumentação nova e reutilizável: `WATCH=0xaddr[,0xaddr]` (`dispatch.c`) imprime argumentos de
chamadas indiretas a módulos; `DPDBG=1` lista import do `dice_py` sem export.

## 4. Onde o CPython para (fonte exata, não é palpite)

Rodada limpa (binário do gate, md5 em `R42_binario.md5`), log `R42_dedicado.log`:

```
[module] dice_py.dll mapped at 0x70800000-0x70983000 … 203 imports bound
[module] dice_py.dll: DllMain(PROCESS_ATTACH) -> 1
… FESL Hello/NuLogin/NuGetPersonas/NuLoginPersona/GetStats/NuLookupUserInfo …
->N CONN 0x40000000 …  <-N CONN …  ->N USER {LKEY=POC-PLKEY-0001-1}  <-N USER {NAME=POCHero, CID=1}
GM: GameManager listening on port 44896
[pyt] -> Py_Initialize
[pyt] -> Py_InitModule4  ("__builtin__")     [pyt] -> Py_InitModule4  ("sys")
[pyt] -> PySys_SetPath   ("pylib-2.3.4.zip;scripts")
[pyt] -> Py_InitModule4  ("exceptions")      [pyt] -> PyImport_ImportModule ("zipimport")
[pyt] -> Py_InitModule4  ("host")            [pyt] -> PyImport_ImportModule ("bf2")
[dbg] Fatal Python error: exceptions bootstrapping error.
*** guest abort() - process ends here (ret=0x70832ca5)
      [0] dice_py.dll sub_7081f0d0 + 0xf4     <- _PyExc_Init, o `goto err` de exceptions.c:1768
      [1] dice_py.dll sub_708239f0 + 0xcb     <- _PyImport_Init
      [2] dice_py.dll sub_70830620 + 0x275    <- Py_Initialize
      [3] sub_00491cdc + 0x72                 <- bootstrap do host module no exe
```

`_PyExc_Init()` (fonte 2.3.4, `Python/exceptions.c:1742-1771`) tem **cinco** saídas para esse
fatal, todas medíveis com uma sonda de 3 linhas na função liftada (`sub_7081f0d0`):

```
me       = Py_InitModule("exceptions", functions);      if (!me)              goto err;
mydict   = PyModule_GetDict(me);                       if (!mydict)          goto err;
bltinmod = PyImport_ImportModule("__builtin__");       if (!bltinmod)        goto err;
bdict    = PyModule_GetDict(bltinmod);                 if (!bdict)           goto err;
doc      = PyString_FromString(module__doc__);         if (!doc)             goto err;
i        = PyDict_SetItemString(mydict,"__doc__",doc); if (i < 0)             goto err;
```

Isto é o próximo passo, e é pequeno: **qual das cinco**. Já medido — a sonda de 39 prints dentro de
`sub_7081f0d0` (`/tmp/R42_exc.log`) dá a resposta direta:

```
[exc] call1 -> sub_708c7226          eax=0x0000000a
[exc] call2 -> sub_7082abe0 (Py_InitModule4)          eax=0x10bdec50   OK  (módulo exceptions)
[exc] call3 -> sub_7085bdd0 (PyModule_GetDict)        eax=0x10bd5930   OK  (dict do módulo)
[exc] call4 -> sub_70824bc0 (PyImport_ImportModule)   eax=0x00000000   ← FALHA
[dbg] Fatal Python error: exceptions bootstrapping error.
```

**A checagem que falha é a 3ª: `PyImport_ImportModule("__builtin__")` devolve NULL** dentro de
`_PyExc_Init`. O `__builtin__` existe (o `Py_InitModule4("__builtin__")` do `Py_Initialize` rodou e o
`interp->modules` é dict real em `0x10bd55d0`), então a falha está no caminho de import (rápido ou
não) — `PyImport_ImportModuleEx` → `import_module_level`/`PyDict_GetItem`, ou no
`PyString_FromString` do nome. O próximo card instrumenta `sub_70824bc0` e o seu callee
(`PyImport_ImportModuleEx`) e diz onde ele desiste.

**Nota importante sobre o `pylib`:** a stdlib só é usada a partir de `PyImport_ImportModule`
(`zipimport` já acha o zip — chamada posterior). Ela **não** é a causa do fatal atual: `__builtin__`
é módulo embutido e o import nem chega ao disco. Ou seja, o zip foi necessário mas não suficiente:
falta o importador do CPython 2.3 aceitar o `__builtin__` já registrado.

### 4b. Descida até a chamada que falha (medida, 4 sondas)

A partir do `IMPLVL RETURN eax=0x10bd3df0` (que **funciona**: o `import_module_level` devolve o
módulo `__builtin__`), a cadeia seguinte foi instrumentada função por função:

```
[IMPLVL]   ENTER name="__builtin__"      RETURN eax=0x10bd3df0      (import_module_level: OK)
[PYIMPORT] c13 -> PyObject_CallFunction            eax=0x00000000  ← aqui o import morre
[CFUNCCALL] ENTER a0=0x10bdbe68 a1=0x10bd6420 a2=0x00000000
[CFUNCCALL]   ml=708d5e80 meth=70801000 flags=00000001 name=__import__
[BIMPORT]  ENTER self=0x0 args=0x10bd6420 kw=0x1                  (builtin___import__ = 0x70801000)
[BIMPORT]  -> PyArg_ParseTuple                     eax=0x00000000  ← o parse recusa
[BIMPORT]  RETURN eax=0x00000000
```

E o que vai na tupla (lida em `PyArg_ParseTuple`, fmt `"s|OOO:__import__"`):

```
[PARSET] ENTER fmt="s|OOO:__import__" a0=0x10bd6420
[PARSET]   tuple sz=4 i0=10bddfc0 (refcount 2) i1=10bd59c0 (globals falsos) i2=10bd59c0
           i3=10bdec70 (silly_list ["__doc__"])
[PARSET] RETURN eax=0x00000000
```

**O muro está agora numa única função do CPython: `PyArg_ParseTuple` recusa uma tupla de 4 itens
com o formato `s|OOO:__import__`.** A tupla é a esperada (`PyImport_Import` monta
`(module_name, globals, globals, silly_list)`, `import.c` 2.3.4). O próximo passo é de poucas
linhas: imprimir, dentro de `sub_70820010` (o `vgetargs1` liftado), o `ob_type` de `item0` (offset
**+4**, não +0 — a leitura em +0 é o refcount, erro que esta rodada cometeu e corrigiu) contra
`PyString_Type = 0x708f13c8`, o resultado de `PyString_AsString(item0)` e qual ramo
`convertitem()`/contagem de argumentos dispara (a mensagem de erro montada foi
`"__import__() takes exactly 5 arg…"`, o que aponta para a checagem de **contagem** e não para a
conversão `'s'`).

### 4c. CAUSA RAIZ do muro: a tabela de dispatch de formato do `vgetargs1` não foi liftada

`PyArg_ParseTuple` (0x70820010) é um wrapper de 3 linhas para o `vgetargs1` (`sub_70820080`), e a
sonda nele mostra que ele **não faz nenhuma chamada** e retorna 0 imediatamente:

```
[VGA] ENTER args=0x10bd6420 sz=0x00000004 fmt="s|OOO:__import__"     (e mais nada)
```

Desmontando o original (RVA 0x20080), o laço que classifica cada caractere do formato é um
**switch por tabela de bytes**:

```
020104  mov edx,[ebp-0x1b4]          ; o caractere
02010a  movzx eax, byte [edx+0x1002070f]   ; TABELA DE ÍNDICES (1 byte por caractere)
020111  jmp dword [eax*4+0x100206f7]       ; TABELA DE ALVOS
```

E o C gerado para isso (gen/dpjt/shard_0006.c) ficou:

```c
    c->eax = (uint32_t)((uint32_t)(MR8(c->edx+0x7082070fu)));
    DISPATCH_TAIL(c, MR32(c->eax*4+0x708206f7u));   /* indirect tail call */
```

**O gerador não reconheceu essa tabela como jump table** (a dupla indireção por tabela de bytes não
está no seu detector, que trabalha sobre `RELOCS`), então **não emitiu `switch`**; e, como a rodada
foi gerada com `JTSWITCH=1`, os alvos da tabela também **não entraram na lista de funções** — logo o
`DISPATCH_TAIL` não tem corpo para onde ir: o dispatcher engole o salto, o `vgetargs1` cai no ramo
default e devolve 0 sem converter nada. É exatamente o mesmo padrão de falha do R37/R39 (dispatch
engolido), agora num switch de tabela de bytes.

**Conserto, uma linha de gerador:** ensinar `tools/genall.py`/`tools/lift.py` a reconhecer a forma
`movzx eax, byte [idx_table + c]` + `jmp [eax*4 + target_table]` e emitir um `switch (idx)` com os
alvos como `goto L_<addr>` (as duas tabelas vivem na imagem e são legíveis: bytes em RVA 0x2070f,
dwords em RVA 0x206f7). Alternativa mais grosseira: re-liftar `sub_70820080` com `JTSWITCH=0` **e**
registrar os alvos 0x70820118..0x70820194 como funções em `missing_targets.txt`, para o
`DISPATCH_TAIL` encontrar corpo. Qualquer das duas é mecânica e testável com o gate do §4.

### 4d. Experimento feito: `JTSWITCH=0` no módulo todo — **não resolveu**

Hipótese testada (e descartada como suficiente): regenerar os shards do `dice_py` com `JTSWITCH=0`,
para os alvos das tabelas voltarem a ser funções do `fntab` e o `DISPATCH_TAIL` do `vgetargs1`
encontrar corpo. Resultado: 4.303 funções (77 a mais, exatamente os alvos antes descartados),
binário `04e6c19e758200a7ca568d2212cfef4a`, log `R43_nojt_test.log` — **o mesmo**
`Fatal Python error: exceptions bootstrapping error` no mesmo ponto. Ou seja: os alvos entrarem no
`fntab` não basta; o `DISPATCH_TAIL` para dentro da própria função (blocos no meio dela) continua
não sendo o caminho certo — o conserto tem de ser no gerador, emitindo `switch` para essa forma de
tabela (§4c). O build do laudo voltou para `JTSWITCH=1`.

### 4e. Segundo experimento: ensinar o lifter a ver essa tabela — **também não resolveu**

O `_jt_bound` do `tools/lift.py` exige `cmp <reg32>, imm`; o MSVC aqui **derramou o índice num slot
de pilha** (`cmp dword [ebp-0x1b4], 0x3b; ja …` seguido de `mov edx,[ebp-0x1b4]; movzx eax, byte
[edx+bytes]; jmp [eax*4+tabela]`) e por isso nenhuma tabela era reconhecida. Patch aplicado (guardado
em `bfh-runtime/tools_lift_jtmem.py`): aceitar `cmp [ebp+X], imm` com o índice vindo do `movzx`.
Resultado do lift: **54 jump tables** reconhecidas, 709 alvos absorvidos como blocos, 3.593 funções,
e o `switch (c->eax)` passou a existir em `shard_0006.c` (7 ocorrências). Binário
`546eb6e10f9940ffb299fe5fd4f69a32`, log `R43_jtswitch_mem_test.log`: **o mesmo fatal, no mesmo
lugar**. Conclusão medida: a tabela de formato do `vgetargs1` não é a causa (ou não é a única) — o
`PyArg_ParseTuple` continua devolvendo 0.

Build do laudo restaurado para o estado conhecido (`JTSWITCH=1` sem o patch; md5
`e03a390dc0b0662c11ff82dfe028e866`). O patch do lifter fica guardado, não aplicado.

### 4f. A CAUSA RAIZ FINAL do `PyArg_ParseTuple` era o HLE de `ctype` — e ela está consertada

A sonda dentro do `vgetargs1` mostrou a classificação andando e o `isalpha` devolvendo **0x100 para
`'|'`**:

```
[VGA] char=0x73 ('s')  -> block 0x70820194  min=0 max=1
[VGA] char=0x7c ('|')  -> block 0x70820194  min=0 max=1   <- `min = max` NUNCA roda
[VGA] char=0x4f ('O')  -> max=2 ... max=4
```

Causa: em `win32_ext.c` as máscaras de `ctype` estavam definidas como **composições** —

```c
#define W32_ISALNUM (W32_ISALPHA|W32_ISDIGIT)
#define W32_ISGRAPH (W32_ISALNUM|W32_ISPUNCT)
#define W32_ISPRINT (W32_ISGRAPH|W32_ISBLANK)
```

— então **todo caractere imprimível carregava o bit `_ALPHA` (0x100)**, `isalpha('|')` respondia
verdadeiro, o parser de formato do `getargs.c` tratava `'|'` como código de conversão, `min` ficava 0
e a conversão de um argumento para `'|'` falhava → `PyArg_ParseTuple` = 0 → `PyArg_ParseTuple` →
`__import__` → `PyImport_ImportModule("__builtin__")` = NULL → `Py_FatalError` em `_PyExc_Init`.
Conserto: `W32_ISALNUM` virou o bit de **predicado** `0x200` e `GRAPH`/`PRINT` passaram a compor a
partir dele (nenhuma máscara carrega `_ALPHA` fora das letras). Nenhum resultado observável muda,
exceto os corretos: `isalpha`/`isalnum` sobre pontuação.

**Resultado medido (binário novo, `R43_pyinit_ok.log`):** o boot inteiro agora **não tem
`Fatal Python error` nem `abort()`**, roda os 90 s pedidos (exit 0, 1.333 linhas) e o CPython 2.3.4
**inicializa**: `Py_Initialize`, `_PyExc_Init`, `sys`, `zipimport`, `warnings`, e o `import bf2` do
próprio exe. O `import zipimport` devolve módulo válido (`0x10be75b0`, sonda `[IMP]`).

### 4g. O muro seguinte (já medido): o `pylib-2.3.4.zip` não é lido como zip

```
[IMP] enter "warnings"  -> 0x00000000
[crt] fopen("pylib-2.3.4.zip\\warnings.py", "rb") -> NULL     <- tratado como DIRETÓRIO
[IMP] enter "bf2"       -> 0x00000000
```
O arquivo do zip **nunca é aberto** (`zipimporter` não roda: não há `fopen("pylib-2.3.4.zip","rb")`),
embora `import zipimport` funcione — o importador cai no modo diretório.

Sonda dentro do `_PyImportHooks_Init` (`sub_70823b30`, `R43_hooks_probe.log`) mostra que a
instalação **funciona**:

```
[HOOKS] -> PyList_New                eax=0x10be74d0    (path_hooks)
[HOOKS] -> PySys_SetObject           eax=0x00000000    ("path_hooks")
[HOOKS] -> PyDict_New                eax=0x10beb5d0    (path_importer_cache)
[HOOKS] -> PyList_New                eax=0x10be74f0    (meta_path)
[HOOKS] -> PyImport_ImportModule     eax=0x10be75b0    ("zipimport")
[HOOKS] -> PyObject_GetAttrString    eax=0x7096c730    ("zipimporter")
[HOOKS] -> PyList_Append             eax=0x00000000    (0 = sucesso)
```

Ou seja: `sys.path_hooks` recebe o `zipimporter` e o `zipimport` importa. O que falta é o **caminho de
busca consultar o hook** para a entrada `pylib-2.3.4.zip` (ou o `path_importer_cache` já estar
envenenado com o importador de diretório para aquela entrada). Próximo passo: instrumentar
`find_module`/`zipimporter_init` e/ou inspecionar `sys.path_importer_cache` no momento do
`import warnings`.

### 4i. O `zipimporter` nunca roda: medido até o fim

Duas correções/medições novas nesta rodada:

1. **`_stat` sem os bits de tipo (conserto real).** O `_stat` do HLE escrevia `st_mode` só com
   `0x0100` (leitura) e, no diretório, `0x0010`. O MSVC testa `S_ISREG`/`S_ISDIR` sobre a **máscara
   `_S_IFMT` (0xF000)** — `_S_IFREG 0x8000`, `_S_IFDIR 0x4000` — e portanto `S_ISREG` era **falso**
   para `pylib-2.3.4.zip`. Agora `st_mode = (_S_IFDIR|_S_IFREG) | 0x0100`. (Testado também com o bit
   `_S_IWRITE 0x0080`: muda o comportamento do próprio jogo e trava o boot em `sub_00477648` — por
   isso ele NÃO entra.)
2. **O `zipimporter` continua não rodando.** Medições:
   ```
   [stat] _stat(pylib-2.3.4.zip) -> ok=1 size=7224892 mode=8100     <- existe e é regular
   [zipdbg] fopen("pylib-2.3.4.zip","rb") ........................ NUNCA aparece
   [zipdbg] fseek(SEEK_END) ...................................... NUNCA aparece
   [crt] fopen("pylib-2.3.4.zip\\warnings.py", "rb") -> NULL          <- busca em DIRETÓRIO
   ```
   Ou seja: mesmo com `st_mode` correto, `read_directory()` nunca é chamado ⇒ o `stat` que vemos
   **não é** o do `zipimporter_init` (é a checagem de diretório do importador nativo), e o hook
   `zipimporter` não é invocado para a entrada, embora `sys.path_hooks` o tenha recebido
   (`PyList_Append` → 0, §4g).

**Próximo passo, agora com alvo único**: instrumentar `get_path_importer`/`find_module`
(`import.c` 2.3.4, `get_path_importer` na linha 988, chamado em `find_module` ~1180) para ver se o
laço de hooks é percorrido para a entrada `pylib-2.3.4.zip` e se `PyDict_GetItem(path_importer_cache,
p)` devolve um `None` cacheado (o código grava `None` no cache ANTES de chamar os hooks — qualquer
chamada anterior com `path_hooks` vazio envenena a entrada para sempre, que é exatamente o sintoma:
hook nunca chamado, nenhum fopen da archive).

## 5. Servidor dedicado: a sessão de backend continua inteira, e a 18567 continua fechada

O que já estava (R41) segue valendo, medido de novo nesta rodada:

```
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'
→ Hello, NuLogin(POC-TOKEN-0001), NuGetPersonas, NuLoginPersona, GetStats, NuLookupUserInfo
→ Theater CONN + USER (ticket da persona, lkey=match)  → GM: GameManager listening
```
**18567 não abre** porque `hostServer("seaside_skirmish","gpm_tut")` só é alcançado depois do
gamemode (Python); o `GTRACE=0x40a615,0x40acff` do R41 já provou zero entradas. Com o muro atual
(§4), o caminho até lá é: `Py_Initialize` completar → `PyRun_SimpleString(sys.path)` →
`Py_InitModule4("host")` + `PyImport_ImportModule("bf2")` → `gpm_tut.init()` → `hostServer` →
**18567**.

## 6. Comandos, knobs e artefatos

```sh
# build (só os shards do dp, depois o link)
cd /root/bfh-work/bfh-runtime && ./build_f3d.sh        # usa DPOBJ=/tmp/dpobj
# rodada do servidor dedicado
cd /root/bfh-work/poc/game && \
  BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' DSET=1 \
  nice -n 19 timeout 120 /tmp/bfh-crt ./bfheroes.exe > /tmp/R42_dedicado.log 2>&1
```
Knobs desta rodada: `WATCH=0xaddr[,0xaddr]` (args de chamada indireta a módulo), `DPDBG=1`
(import do dice_py sem export), `MALLOG=1` (malloc), `STACKGUARD=1` (esp fora da janela do boot).

Artefatos: `R42_dedicado.log` (rodada limpa, 1.245 linhas: módulo mapeado, FESL+Theater, o
`Py_Initialize` com os `Py_InitModule4`, o fatal e o backtrace), `R42_exc_probe.log` (a sonda das 5
checagens de `_PyExc_Init`: a 4ª chamada, `PyImport_ImportModule`, devolve 0), `R42_binario.md5`
(`e03a390dc0b0662c11ff82dfe028e866  /tmp/bfh-crt`), `dp_lift.log`/`dp_regen.log` (lift),
`build_clean.log` (link). Código: `gen/dpjt/` (shards + `fntab.c` + `impargs.c` + `modinfo.c`,
gerados de `dice_py.dll`, nunca commitados como artefato de jogo), objetos em `/tmp/dpobj`.

## 7. Estágios, com nome (o que o card pediu)

1. **"Servidor dedicado sobe e autentica"** — FEITO (R41, reconfirmado aqui).
2. **"dice_py/CPython 2.3.4 liftado e chamado pelo exe"** — **FEITO nesta rodada**: 4.226 funções,
   47 imports estáticos ligados aos exports reais, `DllMain` ok, `Py_Initialize` executando.
3. **"Py_Initialize completa (`_PyExc_Init`/`__main__`/`site`)"** — **O MURO ATUAL**, com o nome
   exato: `_PyExc_Init` → **`PyImport_ImportModule("__builtin__")` devolve NULL** (§4). Card filho
   `t_4863131b` atualizado com este ponto de partida.
4. **"Gamemode roda e chama `hostServer`"** — depende de 3.
5. **"Servidor escuta em 18567 e o cliente entra no mapa"** — depende de 4.


---

## 8. FECHO DA RODADA (R44): o CPython inicializa — o muro agora é o `zipimport` não ser consultado

Binário final **`9459c5b7f4d0e7314a2b7eb4df1d4029`** (`R44_binario.md5`), sem sondas, com o conserto de
`ctype` (§4f). Medições com ele:

```
dedicado (R44_dedicado.log, exit 0, 90 s):
  "Fatal Python error" ...... 0        <- era 1 em toda a linha até aqui
  abort() ................... 0
  GM: GameManager listening .. 1
  FESL Hello/NuLogin/... + Theater CONN/USER (lkey=match)  OK
  [crt] fopen("pylib-2.3.4.zip\\warnings.py","rb") -> NULL   <- o zip é tratado como diretório
cliente (R44_cliente.log): 900 presents, 18,0 fps, frame_0900.png com 1.648 cores (menu) — SEM regressão
18567: continua fechada (hostServer só depois do gamemode)
```

Estado por estágio (o que o card pediu, com nome):

1. "Servidor dedicado sobe e autentica" — **FEITO** (R41).
2. "dice_py/CPython 2.3.4 liftado e chamado" — **FEITO** (R42 §2-3).
3. "Py_Initialize completa" — **FEITO** (R42 §4f: era o HLE de `ctype`; hoje 0 fatais, o interpretador
   sobe e importa `zipimport`/`__builtin__`).
4. **"Importar a stdlib/scripts de jogo (zipimport)"** — **MURO ATUAL**: `sys.path_hooks` recebe o
   `zipimporter` (§4g) mas a entrada `pylib-2.3.4.zip` é tratada como diretório; a archive nunca é
   aberta. Sem isso, `warnings` e `bf2` (o pacote de lógica do jogo) não importam e o `hostServer`
   nunca é chamado.
5. "Gamemode chama hostServer" e 6. "18567 + cliente no mapa" — dependem de 4.


### 4h. Terceiro experimento de caminho de import: stdlib em `scripts/` — parcial

O `PySys_SetPath` do binário aponta `"pylib-2.3.4.zip;scripts"`. Copiando a stdlib 2.3.4 para
`./scripts/` (221 entradas; removido depois, o install fica como estava) o log passa a mostrar
`fopen("scripts\\warnings.pyd"/.dll")` e **para de tentar** `warnings.py` — sinal de que o import
resolveu pelo diretório (o `warnings` deixou de ser problema), enquanto `bf2` continua tentando
`.pyd/.dll/.py/.pyw/.pyc` em `pylib-2.3.4.zip` e em `scripts/` e falhando (`R46_scripts_test.log`).
Mesmo desfecho do boot (exit 0, GOODBYE), **sem `hostServer`**. Ou seja: o caminho do import por
diretório funciona; o que falta é (a) o zipimporter ser consultado para a entrada do zip, ou (b) o
`sys.path` do gamemode (`mods/bfheroes/python`) entrar antes do `import bf2`.
