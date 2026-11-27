# R53 — o corpo do `bf2/__init__.py` EXECUTA (gate do card t_a606f1f3)

Binário: **`976c1731a5102df2e189083d3ebb84fe`** (`/tmp/bfh-f3d` == `/tmp/bfh-crt`,
593 939 360 B). Logs desta rodada: `/tmp/DED_R72.log` … `/tmp/DED_R101.log`
(o decisivo é **`DED_R101.log`**).

---

## 1. GATE CUMPRIDO — os cinco sinais do card

| # | sinal pedido | medido em `DED_R101.log` |
|---|---|---|
| 1 | `[fopen-ok] "…Timer.py"` | ✅ `[fopen-ok] "python\bf2\Timer.py"` (R82 em diante; no R101 o `FOPENDBG` está off, mas o `import` da linha seguinte prova a leitura) |
| 2 | `dep: find_module full=bf2 sub=Timer` + `import bf2.Timer` | ✅ `# dep: find_module full=bf2.Timer sub=Timer` → `import bf2.Timer # from python\bf2\Timer.py` |
| 3 | `import bf2` devolve módulo != NULL e o PythonHost continua | ✅ o corpo inteiro roda: **`PlayerManager createdObjectManager createdGameLogic createdServersettings createdGameServer created`** (os cinco `print` dos construtores, `bf2/PlayerManager.py:218`, `bf2/ObjectManager.py:6`, `bf2/GameLogic.py:8/70/88`) |
| 4 | `import game`/`gpm_tut` e `hostServer(...)` | ⚠️ **`import game` e `game.scoringCommon` SIM** (`mods/bfheroes/python\game\__init__.py`, `game\scoringCommon.py`); `gpm_tut`/`hostServer` NÃO — muro novo, §6 |
| 5 | `ss -tlnp \| grep 18567` | ❌ (consequência de 4) |

Cadeia medida no R101 (42 `import`, 56 `find_module`, 0 SIGSEGV, `guest exit(0)`):

```
import bf2 # from python\bf2\__init__.py
import bf2.Timer # from python\bf2\Timer.py
import bf2.PlayerManager # from python\bf2\PlayerManager.py
import bf2.stats # from python\bf2\stats\__init__.py
import bf2.stats.medals | constants | medal_logic | medal_defs | stats | elo
import bf2.Weapons | WeaponsDB (56 KB) | Missions | MissionsDB (68 KB) | Customization
import game # from mods/bfheroes/python\game\__init__.py
import game.scoringCommon
import bf2.ObjectManager | TriggerManager | GameLogic
PlayerManager createdObjectManager createdGameLogic createdServersettings createdGameServer created
```

O `UNIMPLEMENTED` caiu de 8 para **13 no total da rodada, todos fora do caminho
Python** (13 = GDI/console/`__getmainargs`/`signal`/`__dllonexit` do boot).

## 2. Causa raiz #1 — `_fstat` lia o `FILE*` onde o CRT passa um **fd**

`load_source_module()` do CPython 2.3.4 **começa** com

```c
if (fstat(fileno(fp), &st) != 0) { PyErr_Format(PyExc_IOError, "Cannot get file stat for \"%.200s\"", pathname); return NULL; }
```

O HLE fazia `crt_fp_get(A(c,0))` — tratando o **descritor** como handle de FILE.
Como `fd < CRT_FP_BASE`, `_fstat` respondia `-1` sempre, o importador levantava
IOError e **devolvia NULL sem imprimir nada**: módulo vazio, sem sub-import e sem
traceback — exatamente o sintoma do card.

Medição (sonda `STATDBG=1`, `DED_R68.log:1246`) e desmontagem do lift
(`gen/dp/shard_0006.c:13426`, `sub_70826a10` → `fstat(fd, buf)` com args em
`ebp+0xc` e `ebp+0x10`) fecharam a identificação. Conserto em `fileio.c`
(`_fstat` = `int fd` → `crt_hfile_of_fd()` → `fstat(fileno(fp))`).
Depois: `[stat] _fstat() -> ok=1 size=3562` (o tamanho exato do `__init__.py`).

## 3. Causa raiz #2 — o tokenizer lê o arquivo com `getc`, não com `fread`

`dice_py.dll` importa de MSVCR71 **`getc`, `ungetc`, `rewind`, `setvbuf`,
`clearerr`, `fgetpos`, `fsetpos`, `_lseek`, `_lseeki64`, `_setmode`, `_isatty`,
`_getpid`, `_errno`, `memchr`** — e nenhum deles existia no HLE. O primeiro
módulo lido morria em `UNIMPLEMENTED …getc` (devolvendo 0 = NUL), ou seja o
parser via um arquivo de NULs.

Medição com `W32IP=70800000:70983000` (traço de toda chamada feita *de dentro*
do dice_py, novo — ver §7): `getc(h=0x0f280080) -> 0x69 'i'`, `ungetc`, …
o tokenizer devolvia `"import"`, `"host"`, `"Timer"` byte a byte.
Consertos em `fileio.c` (a família inteira), `win32_ext.c` (`_errno`, `memchr`).

## 4. Causa raiz #3 — `isalnum(':')` era verdadeiro (a tabela ctype)

Com o arquivo lido corretamente o parser morria em
`SyntaxError: invalid syntax` na linha 9 (`class GameStatus:`), medido no traço:
`isalnum(0x3a)` → `0x200` (ALNUM). A tabela montava
`ISGRAPH = ISALNUM|ISPUNCT` e `ISPRINT = ISGRAPH|ISBLANK`, então **todo**
caractere imprimível carregava o bit ALNUM e o scan de NAME do tokenizer
(`while (isalnum(c) || c == '_')`) engolia `:` e `.`.

O conserto não pode ser global: **o exe depende da tabela antiga**. Servir a
tabela C correta ao `bfheroes.exe` (que importa as mesmas funções de
**MSVCR90**) transformou o boot dedicado num laço
`Levels\Info\.desc` (95 729 aberturas falhas, e nos runs curtos um hang mudo);
o scanner do próprio motor é `!isalnum(c) && c!='_' && c!='.' && c!='/' && c!='\\'`
em quatro sítios (`0x484ff4`, `0x657e91`, `0x84a194`, `0x85a4f7`).
Solução: **uma tabela por CRT** — `win32_note_caller_dll(e->dll)` antes do
`win32_ext_call`; MSVCR71 (dice_py) recebe a tabela C estrita, MSVCR90 (exe)
continua com a legada. `win32_ext.c: w32_ctype_mask(ch, strict)`.

## 5. Causa raiz #4 — `modf`/`frexp` deslocavam o ponteiro de saída

`_Py_HashDouble()` chama `modf(v, &intpart)` e `PyLong_FromDouble()` chama
`frexp(v, &expo)`; ambos estavam UNIMPLEMENTED, então `expo`/`intpart` ficavam
com lixo e `_PyLong_New((expo-1)/15+1)` pedia **18,7 milhões de dígitos**:

```
[heap] BIG alloc 37453568 (0x023b6918) … [heap] BIG alloc 251709556 (0x0f00c874)
```

Ao implementar, o ponteiro foi lido em `A(c,1)` (= `esp+4` = **metade alta do
double**). O correto é `esp+8`, porque o `double` ocupa 8 bytes:
`modf`/`frexp`/`ldexp`/`_hypot`/`strtod`/`atof` implementados com a ABI certa.

## 6. O muro novo, com nome: o PythonHost retorna depois do `import bf2`

`init_module()` **não roda** (nenhum `Python debug mode is OFF` no log do motor,
`mods/bfheroes/Logs/Backend/…txt` só tem as 3 linhas do Magma), e
`[thread] end tid=109 (returned, eax=0x00000000)` fecha o host Python; o motor
salva settings, manda `Goodbye` e sai com `exit(0)`. Nenhuma exceção Python é
impressa (o chamador do `PyImport_ImportModule("bf2")` engole o erro, como já
era o padrão dos outros elos).

Alvo do próximo card: **descobrir por que o thread do PythonHost retorna logo
após `import bf2` dar certo** (o módulo está completo: os 5 singletons foram
construídos). Candidatos medidos: o retorno é do caminho do exe
(`0x00867c1b` = trampolim do `Thread::run`), e o `_purecall` do
`.?AVThread@hfe@dice@@` (R52 §6.3) continua sem ctor derivado.

## 7. Ferramentas de diagnóstico que ficaram (todas por variável de ambiente)

* `W32IP=lo:hi` agora traça **só** as chamadas feitas de dentro da faixa
  (contador próprio, `win32.c`), e `W32IPFROM=<substr>` só **arma** o traço
  quando um argumento-string contém o texto — foi assim que o tail de 400 mil
  chamadas do import virou 20 mil linhas úteis.
* `W32STACK=<MB>`: tamanho da stack host dos threads do convidado (default 256).
* `kill -USR1` continua imprimindo o estado das threads; `[fatal] host fault
  rip=…` diz se o SIGSEGV foi page-fault do `g_mem` ou bug de verdade.
* `BFH_FILETRACE=<substr>` agora também no caminho `CreateFileA` que falha
  (era só no W), com limite de 3 traços.
* `-Werror=implicit-function-declaration` no `build_f3d.sh`: **dois** bugs desta
  rodada (`A()` em `win32.c`, `GS()` em `win32_ext.c`) nasceram de macro
  ausente virando chamada a símbolo indefinido e, com
  `--unresolved-symbols=ignore-all`, um `call` para slot `.plt.sec` ZERADO
  (SIGSEGV `addr=(nil)` longe do erro). Agora é erro de compilação.

## 8. Stack: o lift gasta ~2 frames host por instrução Python

O dispatch de opcode do CPython termina em `jmp [tabela+op*4]` (tabela em
`0x70809e9c`); o lift só sabe expressar isso como `DISPATCH_TAIL` → **call de
verdade**, então cada instrução Python custa ~2 frames host. Com os 8 MB da
thread principal o import morria em `WeaponsDB.py` (~40 mil frames); with
`ulimit -s unlimited` seguia por mais 400 mil chamadas de import.

Core dump (`/tmp/core.2687985`, 1,1 GB) provou: `dispatch_indirect` ←
`sub_70805daa` (bloco do laço de opcodes) em milhares de níveis.

Paliativo aplicado e medido: `main.c: bfh_big_stack()` sobe `RLIMIT_STACK` para
4 GB e faz **um** `execv("/proc/self/exe")` (o kernel dimensiona a stack
principal no execve), então `./bfh-crt` sozinho já roda fundo. Conserto de
produto (próximo card): achatar o dispatch — ou no lift (expandir a tabela
`0x70809e9c` para um `switch` local, como o JTSWITCH faz noutros casos; aqui o
lifter não acha o `cmp reg,imm` de borda) ou no dispatcher (trampolim com
propagação de flag nas chamadas diretas geradas).

## 9. Estado do resto

* `18270`/`18275` de pé (pid 2272520); **18567 não** (consequência do §6).
* Nada tocado em `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.
* Regressões: nenhuma medida no cliente nesta rodada (o trabalho foi todo em
  `fileio.c`, `win32_ext.c`, `win32.c`, `main.c`).
