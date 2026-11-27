# R54 — `init_module()` RODA (a premissa do card estava errada); o muro agora é QUEM chama `hostServer`

Binário: **`52d41079f2aca142275bb8f52b6c63e0`** (`/tmp/bfh-f3d` == `/tmp/bfh-crt`).
Logs desta rodada: `/tmp/GTR1..15.log`, baseline final **`/tmp/R54_baseline.log`**.
Arquivo do jogo restaurado ao original (`python/bf2/__init__.py`, 3562 B,
md5 `612c22961dcc64fd13ed129175d6c4f7`) — as sondas foram temporárias.

---

## 1. GATE: o que estava pedido vs. o que foi medido

| # | sinal pedido | medido |
|---|---|---|
| 1 | `init_module` roda (`Python debug mode is OFF`) | ✅ **roda até a ÚLTIMA instrução** — mas a linha não aparece no log do motor, §3 |
| 2 | `find_module game.gamemodes…gpm_tut` / arquivo aberto | ❌ (ninguém carrega o gamemode) |
| 3 | `hostServer` chamado | ❌ — mas o **gatilho exato** do engine foi localizado, §4 |
| 4 | `ss -tlnp \| grep 18567` | ❌ (consequência de 3) |

**A premissa do card não vale mais.** O R53 concluiu "`init_module` não roda" a partir da
ausência de `Python debug mode is OFF` no log. A sonda desta rodada prova que o corpo roda:

```
PROBE: init_module tail reached            <- sonda anexada ao FIM do init_module
PROBE: calling host.rcon_invoke(...)
PROBE: rcon_invoke returned RCON command not allowed
```

Evidência cruzada (sem sonda): com `PYTHONVERBOSE=1` o importador imprime a cadeia relativa
do ÚLTIMO try/except de `init_module` (`bf2.DevOnly` → `pylib-2.3.4.zip\DevOnly` →
`python\DevOnly` → `mods/bfheroes/python\DevOnly` → `admin\DevOnly`, `GTR10.log:1530-1556`).

E `init_module` **devolve sucesso**: `PyObject_CallObject(init_module)` sai com `eax=708ee3a8`
(= `Py_None`), sem exceção Python (`GTR3.log:1432` entrada, `:1731` saída).

## 2. Por que nenhuma mensagem do PythonHost aparece (a causa da conclusão errada do R53)

`host.log` é um `PyCFunction` **do exe** (`host` module: `Py_InitModule4("host")` em
`0x48ff0d`, tabela `PyMethodDef` em `0x10fbcf8`, `log` = **`0x0048fd3f`**). O corpo:

```
eax = [0x1176570]      ; PythonHost (global)
eax = [eax+0x48]       ; o "sink" de log
if (!eax) return Py_None     <-- SILÊNCIO
```

Ou seja: **todo** log do PythonHost (inclusive as mensagens de erro do próprio
`PythonHost.cpp`: "couldn't import the bf2 module", "init_module missing in bf2 module",
"python game mode failed to initialize") é descartado quando `[PythonHost+0x48]` é NULL.
Foi por isso que o R53 não viu nada e deduziu que o `init_module` não rodava.

## 3. O muro novo, com nome: ninguém chama `hostServer`

O engine **sabe** como subir o tutorial — o texto e o caminho estão no binário:

```
0xd28900  "BF2Engine: Failed to start tuturial. !hostServer( \"seaside_skirmish\", \"gpm_tut\" )"
0x40acff  BF2Engine::startTutorial()   -> monta "gpm_tut" e "seaside_skirmish" e chama 0x40a615
0x40a615  BF2Engine::hostServer(map, gamemode)   (2 std::string por referência, __thiscall)
```

Quem chama `startTutorial`: **o dispatcher de eventos de UI/console** `sub_0040f823`
(switch em `0x410a77`, `cmp eax,0x17`), caso **`0x410610`**:

```
410610: mov ecx,esi        ; esi = this do dispatcher (o objeto do engine)
410612: call 0x40acff
```

No `+dedicated 1` **nenhum evento é gerado** (não há front end): o servidor fica parado em
`GM: GameManager listening`, o `init_module` termina, e o motor desliga limpo ~7 s depois
(salva `Usersettings.con`, `Goodbye GOODBYE_CLIENT_NORMAL`, `exit(0)` — `R54_baseline.log:1540`).
A cadeia de shutdown medida (guest stack em `[guestbt]`) passa por `PythonHost` deinit
(`sub_004908c3`) e pela camada de rede (`0x8f8xxx`), e **não** por `hostServer`.

### 3.1 A rota do console está fechada neste estado

`host.rcon_invoke` (0x00490f74) é a porta Python → console: ele chama
`Console::exec(std::string)` em **`0x4947ba`** com `this = 0x117657c`. Medido (oito
comandos numa rodada, `GTR14.log:1453-1460`):

```
sv.serverName PROBE1                        -> RCON command not allowed
help                                        -> RCON command not allowed
hostServer seaside_skirmish gpm_tut         -> RCON command not allowed
hostServer "seaside_skirmish" "gpm_tut"     -> RCON command not allowed
hostServer( seaside_skirmish, gpm_tut )     -> RCON command not allowed
hostServer( "seaside_skirmish", "gpm_tut" ) -> RCON command not allowed
bf2Engine.hostServer seaside_skirmish gpm_tut -> RCON command not allowed
gameLogic.setTeamName 1 Test1               -> RCON command not allowed
```

`Console::exec` devolve `false` para **tudo**, inclusive `help` e um comando de settings
que existe de fato. Dentro dele (`0x49485b-0x4948e5`) o caminho é: `std::map::find` do nome
(`0x493988`, iteradores em `this+4`/`this+8`) → se não achou, tenta `0x464120` → depois o
segundo mapa em `this+0x14`/`this+0x18`. Falhar nos três = mapa sem os comandos **ou**
`find` quebrado. É o próximo alvo (§6).

## 4. Defeito real consertado: `0x00490f74` não estava no lift

Primeira medição do `rcon_invoke`, antes do conserto:

```
[missing] tail dispatch a 0x00490f74 (dentro do .text, FORA do lift): sem retorno na pilha
          (esp=0x05fee778, topo=0x7085b525); se for case de jump table, liftar com JTSWITCH=1
PROBE: rcon_invoke EXC error return without exception set
```

`0x490f74` existe **só** como entrada da tabela `PyMethodDef` do módulo `host`, então o
lift nunca o viu como função; o `PyCFunction_Call` de dice_py faz tail dispatch, o
dispatcher engole o call e o `PyCFunction` devolve NULL **sem setar exceção** (daí o
`SystemError` do CPython). Conserto: `missing_targets.txt` + `0x490f74` (o `build_f3d.sh`
roda `tools/lift_missing.py` → `sub_missing.c`, 26 funções agora). Depois dele:

```
PROBE: rcon_invoke returned RCON command not allowed      <- a função roda de verdade
```

## 5. Ferramentas novas (todas por variável de ambiente, desligadas por padrão)

| knob | o que faz |
|---|---|
| `PYHOSTDBG=1` | no `guest_thread_main`, para entry `0x867c1b`: imprime o objeto, a vtable e os 8 primeiros slots (foi assim que se achou `Run=0x6b12e5`, vtable `0x00deff10`, do `dice::hfe::Thread` do PythonHost) |
| `EXITHOST=1` | backtrace **host** no `exit`/`ExitProcess` (o lift é um interpretador recursivo: 1 frame C por frame guest). No `exit(0)` a pilha guest já desenrolou, então isto nomeia só `win32_call ← dispatch_indirect ← sub_008ae4ff` |
| `HOSTBT=<substr>` | **guest stack scan** no `CreateFileA` de escrita cujo caminho contém `<substr>` (ex.: `Usersettings`) — foi o que deu a cadeia do shutdown |
| `HOSTBTH=<substr>` | o mesmo, mas backtrace **host** |
| `BTONPRINT=<substr>` | guest stack na primeira linha de log (`printf`) que contém `<substr>` — usado para pegar quem manda o `Goodbye` |
| `GUESTCALL=<entry>:<ecx\|&addr>:<ms>` (+ `GUESTCALL_WAITPY=1`, `GUESTCALL_ARG=`) | cria **uma** thread guest chamando `<entry>` com `ecx` escolhido (aceita thread `__thiscall`), depois de `<ms>`. `&addr` lê o ponteiro da memória guest. Foi usado para tentar `startTutorial` (§6). Fica no runtime como sonda |

## 6. O que o próximo card precisa (medido, não suposto)

1. **Descobrir o `this` de `BF2Engine`** para chamar `0x40acff`/`0x40a615` sem a UI.
   O objeto é o `esi` do dispatcher `sub_0040f823`; essa função **não é referenciada
   estaticamente** (nem no `.text`, nem em vtable do arquivo — varredura de todos os dwords
   do PE) e o lift também não a tem: a vtable desse objeto é construída em runtime, então o
   caminho é achar o ctor (quem escreve uma vtable cujos slots caem em `0x40a2xx..0x40c0xx`)
   ou capturá-la com `PYHOSTDBG`/`BFHSITE` numa rodada em que o dispatcher rode.
   Tentativa desta rodada: `GUESTCALL=0x40acff:&0x11df164:1500` com `GUESTCALL_WAITPY=1`
   (`GTR15.log`) — o gate só viu `[PythonHost]+4 != 0` **39 s** depois (já no shutdown) e o
   call com `ecx=[0x11df164]` **crashou** (`esp=0x00000010`, `eip=0x004024c0`): `0x11df164`
   **não** é o BF2Engine. Não repetir esse endereço.
2. **Ou abrir o console**: achar por que o mapa de comandos de `0x117657c` está vazio /
   por que `std::map::find` (`0x493988`) falha. Se os comandos existirem, `rcon_invoke`
   passa a funcionar e `hostServer seaside_skirmish gpm_tut` é uma linha de Python.
   Suspeita medida: a **comparação** dentro do `find` (string MSVCP90) — `help` também falha,
   então não é permissão nem nome.
3. Só depois disso: `PythonHost::loadGameMode` (`0x4903a0`-`0x490620`, strings
   `python/game/gamemodes/`, `import game.gamemodes.`) → `gpm_tut.py` → `18567`.

## 7. Estado do resto

* `18270`/`18275` de pé (pid 2272520); **18567 não**.
* Baseline final (`/tmp/R54_baseline.log`, binário desta rodada, sem nenhuma var de sonda):
  `GM: GameManager listening`, `init_module` roda, shutdown limpo, **0 SIGSEGV**, **0
  `[missing]`**, 20 992 887 import calls.
* Nada tocado em `/root/bfh-recovery` nem em `/root/pool/projects/bfh-browser`.
* `python/bf2/__init__.py` restaurado byte a byte (3562 B).
