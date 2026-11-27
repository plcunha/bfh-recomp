# R52 — BFH partida local: o importador do `bf2` roda, e quatro bugs NOSSOS caíram no caminho

Binário final: **`2d6f62bb3df9719e94abaf8089bf5622`** (`/tmp/bfh-f3d` e `/tmp/bfh-crt`).
Logs: `DED_R52..R71.log`, `CLI52.log`, `/tmp/cli52/`. Todos os números abaixo foram medidos.

---

## 1. O gate NÃO foi cumprido (18567 fechada, cliente não entra no mapa) — estágio nomeado

```
ss -tlnp | grep 18567 .......... 0 linhas   (hostServer nunca é chamado)
cliente ........................ frame_0900 = 1648 cores (menu), 0 SIGSEGV  → sem regressão
dedicado ....................... exit 0, GameManager listening, FESL+Theater completos
```

**Estágio onde para, com nome:**

> **`bf2` package: o `__init__.py` é ABERTO mas o corpo do módulo nunca executa.**
> Depois de `import bf2 # directory scripts\bf2` e de
> `[fopen-ok] "scripts\bf2\__init__.py" mode=rb h=0x0f280080` não há **nenhum**
> sub-import (`bf2.Timer`, `bf2.PlayerManager`…) e **nenhuma** exceção Python
> impressa. Sem `bf2` não há `GameLogic`, não há `hostServer("seaside_skirmish",
> "gpm_tut")`, não há 18567 e o cliente não tem onde entrar.

Estágios da linha inteira, com o estado medido nesta rodada:

| # | estágio | estado |
|---|---|---|
| 1 | dedicado autentica (FESL + Theater) | ✅ R41 |
| 2 | `dice_py.dll` (CPython 2.3.4) liftado e chamado | ✅ R42 |
| 3 | `Py_Initialize` completa | ✅ R44 (`ctype`) |
| 4 | stdlib importa (`warnings.py` do `pylib-2.3.4.zip`-diretório) | ✅ **R52** |
| 5 | `import bf2` — pacote achado, `__init__.py` aberto | ✅ **R52** |
| 6 | **corpo do `__init__.py` executa** | ❌ **MURO ATUAL** |
| 7 | gamemode → `hostServer` → 18567 de pé | ❌ |
| 8 | cliente conecta e mostra o mapa | ❌ |

---

## 2. Causa raiz #1 — `_stat` estourava o `struct _stat` do MSVC 7.1 (SIGSEGV no import)

O HLE de `_stat`/`_fstat` fazia `mem_commit(pp, 0x34); memset(g_mem+pp, 0, 0x34)` —
**0x34 = sizeof(struct stat) do Linux**. O `struct _stat` do MSVC 7.1 (o CRT do
`dice_py.dll`) tem **0x24** bytes:

```
+0x00 _dev(4)  +0x04 _ino(2) +0x06 _mode(2) +0x08 _nlink(2) +0x0a _uid(2)
+0x0c _gid(2)  +0x10 _rdev(4)+0x14 _size(4) +0x18/_0x1c/_0x20 _atime/_mtime/_ctime
```

Resultado medido (sonda `STATDBG=1`, log `DED_R56.log:1243`):

```
[stat] _stat(scripts\bf2\__init__.py) -> ok=1 ... pp=05fee4f8 esp=05fee4e8 ebp=05fee524
        past[24..34]=05fee6e0 0000000c 05fee6a8 70826127
```

O dword em `pp+0x30` é **`0x70826127` — o endereço de retorno do chamador**, dentro do
`import.c` liftado. O `memset` de 0x34 bytes zerava exatamente ele. Antes do conserto:

```
[fatal] SIGSEGV addr=g_mem+0x100000000   guest eip=0x70823f09 esp=0xffffffff ebp=0x7
```

(`esp=0xffffffff` = a pilha desceu por 0 e voltou ao topo do espaço de 4 GB; o `ebp=0x7`
é o frame destruído.) A cadeia: `sub_70823f00` chama `PyThread_get_thread_ident` →
`call *IAT(GetCurrentThreadId)` → a função recupera o controle com o frame já zerado.

Conserto: `mem_commit/memset` passam a usar **0x24** (`fileio.c`, com a sonda de frame
preservada atrás de `STATDBG`). Depois dele: **0 SIGSEGV**, `exit 0`, e o import segue.

## 3. Causa raiz #2 — `ctype`: `isalnum(' ')` era verdadeiro e o tokenizer do CPython colava palavras

O HLE montava as máscaras por composição, e `W32_ISPRINT = W32_ISGRAPH|W32_ISBLANK`
continha `W32_ISALNUM`: **todo caractere imprimível respondia `isalnum` verdadeiro**,
inclusive o espaço. O tokenizer do CPython 2.3.4 continua um NAME enquanto `isalnum(ch)`,
então `import sys\nsys.path = [...]` virava **um único nome** `import sys`:

```
[gstderr] 9: NameError
[gstderr] 32: name 'import sys' is not defined
```

Conserto (mantendo o que o motor precisa — ele trata o separador como `ISPUNCT`):
espaço e TAB são `SPACE|BLANK|PUNCT` e **não** `ISPRINT` (é `ISPRINT` que carrega o bit
`ALNUM` através de `GRAPH`). Assim `isalnum(' ') == 0`, `isalpha('|') == 0` continua, e o
tokenizer volta a separar tokens — medido: com o conserto o bootstrap do `sys.path` não
dá mais `NameError`.

## 4. `_iob` + stdio: o `sys.stderr` do CPython era um ponteiro para o nada

`_iob` é um import de **DADO** do `dice_py.dll`, mas o loader gravava no IAT o escalar
`IMP_MAGIC+idx`. Logo `stderr = _iob + 64` era um u32 dentro da faixa mágica e todo
`PySys_WriteStderr`/traceback escrevia em lugar nenhum (medido: `[fp] unknown
FILE*=0xf00004fe`). Conserto em `module.c`: `_iob` recebe um **array real de 3 FILEs**
com `_file` = 0/1/2; e `fileio.c` passou a honrar FILE* do convidado: `fwrite`, `fprintf`,
**`vfprintf` (novo)**, `fputc`/`putc` (novos), `fflush`, `_fileno`.

Resultado: **o CPython passou a falar** — trace de import, `NameError`, tudo:

```
# installing zipimport hook / import zipimport # builtin
# dep: find_module full=warnings sub=warnings
[zipdbg] fopen("pylib-2.3.4.zip\warnings.py","rb") -> OK h=0x0f280080
import bf2 # directory scripts\bf2
# dep: find_module full=bf2 sub=__init__
[fopen-ok] "scripts\bf2\__init__.py" mode=rb h=0x0f280080
```

## 5. `getenv` (novo) — e o `sys.path` que o exe deveria montar nunca foi montado

`MSVCR71!getenv` era UNIMPLEMENTED. Agora responde **só nomes `PYTHON*`** (o ambiente do
motor segue vazio, como antes): `PYTHONVERBOSE=1` funciona e foi o que abriu todo o
diagnóstico acima.

Medido com ele: o `sys.path` do interpretador é o **default compilado do DLL**
(`pylib-2.3.4.zip;scripts`) — `PYTHONPATH` não é consultado e a string do próprio exe
(`"import sys\nsys.path = [ 'pylib-2.3.4.zip', 'python' , 'mods/bfheroes/python' , 'admin' ]"`,
em `.rdata` 0x94b717) **nunca chega a rodar**. Por isso `mods/bfheroes/python` (onde está
`game/gamemodes/gpm_tut.py`) não está no caminho.

Para o import do `bf2` funcionar já nesta rodada, `scripts/` foi criado como ponte:
`scripts/bf2 -> ../python/bf2`, `scripts/game -> ../mods/bfheroes/python/game`.

## 6. O que falta, com o alvo exato (para o próximo round)

1. `scripts\bf2\__init__.py` abre (`fopen-ok`) e **nada acontece**: nem `import host`
   (builtin, sem I/O), nem `from bf2.Timer import Timer` (deveria abrir `Timer.py`), nem
   exceção. Instrumentar o caminho fonte→código: `Py_CompileString` /
   `PyImport_ExecCodeModuleEx` / o `fread` do `PyTokenizer_FromFile` (o `_fstat` que
   aparece logo depois do open **falha**: `ok=0` — suspeito nº 1 de que o FILE* não é
   válido na leitura e o parser lê EOF, produzindo um módulo vazio, que é exatamente o
   sintoma de "sem sub-import e sem exceção").
2. Fazer o `PyRun_SimpleString` do exe valer (ou injetar `mods/bfheroes/python` no
   `sys.path`, hoje `pylib-2.3.4.zip;scripts`).
3. O `.?AVThread@hfe@dice@@` (purecall em 0x867c24) continua: o objeto `0x10bd1e88` tem a
   vtable **abstrata** de `Thread` (0xe799a0 é escrita só pelo ctor 0x867c2e e pelo dtor
   0x867c56 — nenhuma classe derivada grava nela), ou seja o ctor da derivada não roda.
   Ele mata a thread do PythonHost *depois* do trabalho de import (o frame de retorno é o
   trampolim 0x867c1b).

## 7. Estado do resto

* `18270`/`18275` de pé (pid 2272520, FESL+Theater+Magma).
* Cliente: `frame_0200` = 50.160 cores, `frame_0900` = **1.648 cores** (menu), 0 SIGSEGV
  → **sem regressão** pelo trabalho no `dice_py`/ctype.
* Nada foi tocado em `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.
