# R61 — o maplist passa a entregar o nível, o `loadLevel` roda de verdade e morre no mount do `server.zip`

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `40933047201018963d8329c6f9e4cd59`,
594 321 720 B; build anterior desta rodada `c3cae0e8…`/`594 321 720 B` — o md5 muda a cada
rebuild, o tamanho não é assinatura de nada).

Baseline da build final (**sem env algum**, `/tmp/R61_base.log`): `exit 0`, **0 SIGSEGV**,
**0 `[missing]`**, **35 `SettingsManager.`**, **367 `vsprintf_s`**, `guest exit(0)`, 5
`UNRESOLVED` e 1 `bad string` (os MESMOS do R60 — pré-existentes);
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé;
**18567 ausente**; nada novo em `mods/bfheroes/` (só o que o jogo grava).

---

## 1. Resposta curta

O alvo do card (**listener no 18567**) **NÃO foi atingido**, mas o buraco que o card apontava
foi fechado e o muro seguinte ficou nomeado com endereço e medida:

* **O `arg0` (`GSLoadLevel`) vazio nunca foi o bloqueio.** O caminho de sucesso do
  `GameServer::start` (0x4e583a) **não usa o `GSLoadLevel`**: ele pega o mapa corrente da
  **maplist** (`maplist->current(&str)` = 0x48dad6) e só chama `game->vt+0x20` (=
  `Game::loadLevel` 0x4e8f5f) se `str.size() != 0`. Medido antes: `count=1` mas
  `current()` devolvia **`""`**.
* **Causa 1 (sonda): **o `MAPADD` montava as `std::string` num rascunho que o próprio
  `MapList::add` **sobrescrevia com a pilha dele** antes do `0x48f30f` copiá-las — o elemento
  entrava na maplist com level/mode **vazios**. Medido: `built level="seaside_skirmish"
  (sz=16 cap=31)` → `entryCtor leu sz=100592044`. Corrigido (0x1000 de folga): o elemento
  passa a ter `lvl="seaside_skirmish" mode="gpm_tdm"`, `current()` devolve o nome certo e
  **`Game::loadLevel` é chamado** (`[load] … level="seaside_skirmish"`).
* **Causa 2 (runtime, bug real): **o `loadLevel` **travava** dentro do parser de
  `std::istringstream` do engine: o HLE de MSVCP90 não tratava `operator>>(istream&,string&)`
  (`??$?5`), `operator>>(int&)` (`??5?$basic_istream`) nem `?get@`/`?peek@` — caíam no
  `return 1` final **sem consumir nada e sem mexer no iostate**, então os laços
  `while (ss >> a >> n >> b)` (0x4e7f2f…0x4e7fde) e `while ((c = is.get()) != -1)` giravam
  para sempre (medido com gdb: 99% CPU com eip dentro de 0x4e7f..; e **11,3 M** chamadas de
  `?get@`). Implementados em `msvcp_str.c`, junto com o espelho do **eofbit** (bit 1) que
  aquele laço testa (`and cl,6`) — o espelho antigo só escrevia o bit 0 que o parser de
  `.con` (0x80de3d) testa.
* Com isso o `loadLevel` **roda até o fim**: importa o gamemode Python, acha o diretório do
  nível, vê `Levels/seaside_skirmish/server.zip`… e **`LevelManager::startLevel` (0x51415e)
  devolve 0** porque o **mount do arquivo do nível falha**:
  `[0x11d99d0]->vt+0x7c` = **0x805922** (`FileManager::mountArchive`)
  `("Levels/seaside_skirmish/server.zip", "Levels/seaside_skirmish", 1) -> al=0`.
  Sem arquivo montado não há `Objects/`, não há `GamePlayObjects.con`, não há mapa — e sem
  mapa o `GameServer::start` devolve 0 e **não há bind no 18567**.

## 2. O caminho de sucesso do start (releitura do 0x4e54c0) — o que realmente carrega o mapa

```
4e5527  cmp [esi+0x2c],0 ; je 0x4e554d          ; já iniciado? -> devolve 0
4e554d  new(0x590) + ctor 0x828c30             ; o "net server" (vt 0xe6a594, porta 18567 em +0x458)
4e5609  if ([esi+0x2c]) [vt+0x10](&level, arg1=18567, 1)
4e563d  cmp [ebp+0x46] (GSMigrating) ; jne 0x4e5787   ; <- MIGRANDO pula o append
        ; senão: settings vt+0x40("", "GSLoadLevel") -> [ebp+0x40]
        ;        if (GSLoadLevel.size != 0) settings vt+0x40("gpm_cq","GSGameMode") -> edi
        ;        if (getBool("GSMenu")) maplist->add(GSLoadLevel, GSGameMode, 0, 0)
4e5787  maplist->count() ; jne 0x4e583a          ; count==0 -> "No maps in maplist, exiting."
4e583a  maplist->0x48e0d1()  (advance)           ; [mapadd] idx 0 -> 0 flag85 0 -> 0
        maplist->0x48dad6(&str) (current)        ; [maplist] current(...) -> "seaside_skirmish"
        settings vt+0x44(&str, "GSLevelName"/…)  ; 0xd68d2c
        [0x11e23d4]->vt+0x28()
        if (str.size != 0 /* ebp+0x5c = _Mysize, layout debug 28 B */)
            [0x116e390]->vt+0x20(&str) = 0x4e8f5f = Game::loadLevel
4e597d  if (GSDedicated) return 1 ...            ; o al=1 do R60 vinha daqui (loadLevel nem rodava)
```

Com a maplist certa, `loadLevel` **é** chamado; a partir daí o valor de retorno do start passa
a depender dele (`al=0` quando o nível não carrega).

## 3. O elemento da maplist: layout medido

`[0x117656c]` = `MapList` (0x011764e0). Deque em `+0x20` (`+0x38` = offset do começo,
`+0x3c` = count, accessor `0x48d676(idx)` → elemento de 0x54 B):
`+0x00` `std::string` level · `+0x1c` `std::string` mode · `+0x38` WORD maxPlayers ·
`+0x3c` container extra. `0x48f30f(ecx=temp, level, mode, max)` copia os dois strings
(`??0?$basic_string@D…ABV01@@Z`, `[0x12b9540]`) e `0x48f41b` empurra no deque.

Medida A/B da sonda (`MAPADDDBG=1`):

```
[mapadd] built level="seaside_skirmish"(sz=16 cap=31 @0x05fee9b0) mode="gpm_tdm"(sz=7 cap=15 @0x05fee9e0)
[maplist] entryCtor(0x48f30f) temp=0x05feea44 level=""(sz=100592044 cap=100592144 @0x05fee9b0) …   <- ANTES
[maplist] elemCopy out dst=0x122a9930 lvl=""(sz=0 cap=15)                                            <- elemento vazio
[maplist] current(&…) -> "seaside_skirmish" … elem=0x122a9930 lvl="seaside_skirmish"(size=16 cap=31)
          mode="gpm_tdm" max=0                                                                       <- DEPOIS
```

Ou seja: **não era o engine** — era o rascunho de pilha da sonda 0x100 bytes abaixo do esp
que o `add` recebia (o `add`/`find` empilham mais que isso). Também foi removido o `MAPADD`
velho que vivia em `0x408d3b` (mesmo defeito, e rodava antes do scan de `Levels`, então o
`find` nem casava).

## 4. Os três métodos de stream que faltavam (bug de runtime, corrigido)

`msvcp_str.c` (side table `g_ss` do `basic_istringstream`):

| nome mangled | o que e' | antes |
|---|---|---|
| `??$?5DU…AAV?$basic_string@D…` | `operator>>(istream&, string&)` (cdecl) | caía no `return 1` final: **não consumia**, iostate intacto |
| `??5?$basic_istream…AAH@Z`/`AAI`/`AAG`/`AAE`/`AAM`/`AA_J`… | `operator>>(int&)`/… | idem |
| `?get@?$basic_istream@DU…QAEHXZ` | `istream::get()` → char ou **-1** | devolvia `this` (não-zero): laço infinito |
| `?peek@…` | `istream::peek()` | idem |

Implementados sobre o cursor `g_ss[ix].pos` (sentry de espaço, token até espaço, número com
sinal, `-1` no fim) e `ss_state_bit()` passou a espelhar **bit0 (compat com o parser de
`.con`) + bit1 (eofbit)**, que é o que o laço do `GameServer` testa (`and cl,6`).

Detalhe que virou regressão e foi corrigido na mesma rodada: a forma **manipuladora**
`??5?$basic_istream…@P6AAAV01@AAV01@@Z@Z` (`>> std::ws`) chegava com o "arg" = endereço de um
bridge do Win32 (`0xf00001xx`) e escrever nele dava `[fatal] host fault`
(`/tmp/R61_f.log`); hoje só tipos escalares (`@AAH@Z`, `@AAI@Z`, …) são escritos.

Efeito medido do conserto (`/tmp/R61_f.log`, `MSDBG2=1`): o parser de settings do engine
volta a andar (`pos=3/22 → 33/35 → eof=1`) e o `loadLevel` segue adiante em vez de girar.

## 5. Onde o nível morre agora (muro seguinte, medido)

`SRVFORCE=ded` (liga `GSDedicated` = `[0x1174d99]`; com o `+dedicated 1` do argv ele continua 0)
é necessário para o caminho **dedicado** do `startLevel` — o não-dedicado passa por
`SwiffHost`/Flash (0x5141dc…0x51435c) e morre antes. E dedicado **rejeita `gpm_tut`**
(`MapList::find` 0x48d150: `if (GSDedicated) if (mode.find("gpm_tut") != npos) return 0` —
a leitura do R60 estava invertida); `gpm_tdm` entra.

```
[mapadd] pre-start append("seaside_skirmish","gpm_tdm") maplist=0x011764e0 -> al=1 count 0 -> 1
[maplist] current(&…) -> "seaside_skirmish" | elem=0x122a9930 lvl="seaside_skirmish" mode="gpm_tdm"
[level] startLevel(0x51415e) this=0x122a8110 level="Levels/seaside_skirmish/" f50=0 f220=0 f9c=0 -> al=0
[mount] archive(0x805922) this=0x1005dcb0 path="Levels/seaside_skirmish/server.zip"
        prefix="Levels/seaside_skirmish" flag=1 -> al=0
[load]  Game::loadLevel(0x4e8f5f) this=0x10db85e0 level="seaside_skirmish" -> al=0
[srv]   GameServer::start(0x4e54c0) … maplist.count=1 -> al=0 ; game=[0x116e390]=0
```

Cadeia do `startLevel` (0x51415e, dedicado): `[ebx+0x1dc]` = "<dir>/" → monta
`<dir>/server.zip` (0x5143b3…0x5143d5) → carrega `<dir>/ServerArchives.con` (0x5144d1, arquivo
que **não existe** na instalação) → laço 0x5147aa… → 0x51498f → **0x514b5a**:
`[ebx]->vt+0x374` = **0x515578 `loadTemplates("Objects/")`**; se ele devolver 0 o
`startLevel` dá `jmp 0x514902` e devolve 0. No run medido o `loadTemplates` **nem é chamado**
(0x514b64 imprime "Loading Templates.." — que não aparece no log), então o aborto é antes.

**Dentro do mount (0x805922):**

```
805948  cmp BYTE [esi+0x6d],0 ; jne 0x8059f7     ; flag do FileManager
        ; flag==0 -> erro "not supported in runtime" (FileManager.cpp:0x250) e return 0
8059f7  [esi]->vt+0x50(&struct, arg0=path, 1)    ; abre o arquivo/arquivo zip
805a05  cmp [ebp+0x40],0 ; jne 0x805a17 …        ; struct+0x14 == 0 -> return 0
```

A sonda `MOUNTFIX=1` (força `FileManager+0x6d = 1`) **não imprimiu nada**, isto é, o flag já
era 1 — a recusa vem do **segundo** gate: o `struct` que `FileManager->vt+0x50` devolve tem
`+0x14 == 0`. E no `FILELIST=1` (`/tmp/R61_m.log`) **não há nenhum `CreateFile` de
`server.zip`** — só o `FindFirstFileW(...\Levels\seaside_skirmish\server.zip) -> found` feito
pelo próprio `startLevel`.

A sonda agora imprime a vtable: **`[0x11d99d0]` vt = `0x00e6250c`** e **`vt+0x50` = `0x804dc2`**
(`/tmp/R61_gate.log`). Lendo `0x804dc2`: ele **não abre arquivo pela API do sistema** — chama
`0x804a1b(this, &path)` (lista de arquivos/raízes que contêm o caminho) e percorre os
candidatos chamando `[eax+0x1c](&path)`; se nenhum casar, cai em `0x804f20`, devolve o
`std::string` padrão (vazio) e o `out+0x14 == 0` que o mount testa em `0x805a05`. Ou seja: o
`FileManager` não encontra `Levels/seaside_skirmish/server.zip` em nenhuma raiz registrada —
**é isso que falta destravar**. Próximo round: `0x804a1b` + a lista `this+0x60`
(raízes/arquivos registrados) e por que o caminho do nível não está nela.

## 6. Sondas e hooks desta rodada (todas por env, desligadas)

| knob | o que faz |
|---|---|
| `MOUNTFIX=1` | força `FileManager+0x6d = 1` antes do mount (mede se o gate "not supported in runtime" é o único) |
| `MAPADDDBG=1` | agora também dumpa o elemento do deque (`0x48d676`), o `entryCtor` e o `elemCopy` |
| `SRVDBG=1` | + `[maplist] current/advance`, `[load] Game::loadLevel`, `[level] startLevel`, `[mount] archive`, e o dump de `this+0x2c` (net server, vt, porta) no `start` |
| `MSDBG2=1` | (R56) + `[ms2] >>` das extrações da side table |
| `BFHSITE=<hex>`, `CALLTRACE=_FROM/_TO`, `NOFUNC`, `FILELIST`, `FATALBT` | instrumentos existentes, usados para achar os portões |

Hooks objcopy novos: **`sub_0048dad6`** (maplist current), **`sub_0048e0d1`** (advance),
**`sub_004e8f5f`** (`Game::loadLevel`), **`sub_0048f30f`** (entry ctor), **`sub_0048f20f`**
(cópia do elemento), **`sub_0051415e`** (`LevelManager::startLevel`), **`sub_00805922`**
(`FileManager::mountArchive`), **`sub_00515578`** (`loadTemplates`).

## 7. Regras respeitadas

`nice -n 19` em tudo; 1 writer; `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser`
não tocados; `python/bf2/__init__.py` intacto (md5 acima); nenhum arquivo novo em
`mods/bfheroes/`; baseline sem env = `exit 0` / 0 SIGSEGV / 0 `[missing]` / 35
`SettingsManager.` / 367 `vsprintf_s` / `guest exit(0)` / 5 `UNRESOLVED` + 1 `bad string`
(pré-existentes); 18270/18275 de pé; **18567 ausente**.

Baseline do binário FINAL (`/tmp/R61_base3.log`, sem env, com o `BFH_CMDLINE` da rodada):
`exit 0`, 0 SIGSEGV, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 5 `UNRESOLVED`,
1 `bad string`, `guest exit(0)`, 1547 linhas. (Rodar o exe **sem** `BFH_CMDLINE` cai no
front end/renderização e termina em `timeout` — não é baseline de nada; ficou registrado
porque aconteceu uma vez nesta rodada: `/tmp/R61_base2.log`, `exit 124`.)

Observação de higiene: o próprio runtime, ao servir o client/menu, **extrai** entradas de zip
para o lado do arquivo esperado (`[pack] …`), então apareceram `mods/bfheroes/Menu/Atlas/*`,
`mods/bfheroes/menu/atlas/*` e `Objects/Effects/decals/…`; é cache do `pack_resolve` (mesma
classe de `Usersettings.con`/`Logs/Backend/*` que o jogo grava), não artefato de build.

