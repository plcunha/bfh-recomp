# R62 — o `server.zip` do nível MONTA: dois bugs de HLE de MSVCP90 no caminho do `FileManager`

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `f6ab14fca2f14bde36a1ef009b1c805f`,
594 326 208 B — cresceu 4 488 B com as sondas novas).

Baseline do binário final (**sem env**, com o `BFH_CMDLINE` da rodada, `/tmp/R62_base2.log`):
`exit 0`, **0 SIGSEGV**, **0 `[missing]`**, **35 `SettingsManager.`**, **367 `vsprintf_s`**,
5 `UNRESOLVED` e 1 `bad string` (os MESMOS do R61 — pré-existentes), `guest exit(0)`,
22 102 160 import calls, 1562 linhas (R61: 1547); `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`;
18270/18275 de pé (pid 2272520); **18567 ausente**.

---

## 1. Resposta curta

O alvo do card (**listener no 18567**) **NÃO** foi atingido, mas o **muro que o card nomeou
caiu**: o `FileManager::mountArchive` (**0x805922**) agora **devolve o `ZipArchive`** do nível
(`eax=0x122fd650`, `vt=0x00e70b5c`) e o `FileManager` passa de `mapSize=0` para **`mapSize=1`**.
A cadeia medida no `/tmp/R62_gate_final.log`:

```
[file] pre-mount  this=0x1005dcb0 vt=0x00e6250c mapSize=0 listHead=0x1005ddf0 b6d=01
[file]   searchpath[0] = "mods/bfheroes/"     searchpath[1] = ""
[file]   handlers begin=0x100bafa0 end=0x100bafa4 -> 1   (vt=0x00e65a14, openFn=0x008418a2)
[file] open() path="Levels/seaside_skirmish/server.zip" flag=1
[file] fs.exists("mods/bfheroes/Levels/seaside_skirmish/server.zip") -> 1
[file] open() -> outSize=48 out="mods/bfheroes/Levels/seaside_skirmish/server.zip"
[file] handlerTry IN obj=0x05fee738 sz=48 res=63 dataPtr=0x71855940 committed=1
       path="mods/bfheroes/levels/seaside_skirmish/server.zip"
[file] zipHandlerOpen(0x8418a2) path="mods/bfheroes/levels/seaside_skirmish/server.zip"
[file] zipHandlerOpen -> 0x122fd650 vt=0x00e70b5c
[mount] archive(0x805922) ... -> eax=0x122fd650
[file] pos-mount  ... mapSize=1
[level] startLevel(0x51415e) ... f50=0 f220=0 f9c=0 v374=0x00515578 -> al=0
```

O `al=0` do `startLevel` agora é **outro** muro, depois do mount (ver §4).

## 2. Causa 1 (bug real de HLE): `find_first_of` com um **conjunto que é `std::string`**

O caminho do mount não morre mais no `open` — ele resolve e **chama o handler de arquivo**.
Quem decide se um handler atende o caminho é `0x80461a` (FileManager `vt+0x74`):

```
804651  mov ebx,[esi+0x1c]            ; vetor de archive handlers (begin)
804656  mov edi,[ebx]                 ; handler
80465c  call [eax+0x14]               ; handler->vt+0x14()  = 0x840cea -> "ZIP PK3"
804661  ... 0x85960a(...)             ; vira um std::string
804669  push 0                        ; pos
80466b  push &[ebp-0x2c]              ; o "set" (extensão/derivado do caminho)
804675  call [0x12b9414]              ; ?find_first_of@...QBEIABV12@I@Z  (const string&, pos)
80467b  cmp eax,[0x12b95c8]           ; == npos ?
804686  setne [ebp-0x2d]              ; se != npos -> chama vt+0x10 (cria o archive)
```

A import é `?find_first_of@?$basic_string@DU?...QBEIABV12@I@Z` — a sobrecarga
**`(const basic_string&, pos)`**, em que o CONJUNTO é outro objeto `std::string`.
`msvcp_str.c` só tratava `PBD`/`PBG` (ponteiro) e o caso `(_Elem ch, pos)`; a forma `ABV12`
caía no `else`, que monta um conjunto de **1 byte tirado do endereço do objeto**
(`a0 & 0xFF`) — nunca casa. Efeito: **nenhum** handler era chamado, `0x80461a` devolvia 0 e o
`mountArchive` dava `al=0` sem sequer tentar abrir o `.zip` (era o "nenhum `CreateFile` de
`server.zip`" do R61).

Correção (`msvcp_str.c`, ramo novo antes do de ponteiro):

```c
if (has(n, "ABV12")){                    /* find_[first|last]_of(const string&, pos) */
    set = a0 ? g_mem + DATA_EL(a0, el) : "";
    setlen = a0 ? SIZE(a0) : 0u;
    from = a1;
}
```

Prova do efeito: antes, `[file] handlerTry ... -> 0` sem `zipHandlerOpen`; depois,
`zipHandlerOpen` roda e devolve `0x122fd650`.

## 3. Causa 2 (bug real de HLE): a free-list do arena de strings dava bloco **não mapeado**

Com o handler já chamado, o mount **ainda** falhava no **primeiro** candidato:

```
[file] handlerTry IN obj=0x05fee738 sz=48 res=63 dataPtr=0xb9d2cef7 committed=0 path=""
[file] zipHandlerOpen path="" -> fopen("") -> NULL
[op]   a=100bafb8(14,"mods/bfheroes/") b=05fee78c(34,"levels/seaside_skirmish/server.zip")
       ret=05fee738 from 00805a7f          <-- o operador+ rodou e "gravou"
```

O objeto tinha `_Mysize=48` / `_Myres=63` (o `operator+` **fez** a conta) mas o `_Bx._Ptr`
era `0xb9d2cef7` — lixo fora de `g_mem`. Ou seja: `str_take()` entregou um bloco vindo da
free-list (`g_strfree`) cujo `buf` era um ponteiro inválido, e `str_append` escreveu o texto
nesse "bloco"; a string ficou ilegível. O **segundo** candidato (`"" + "levels/..."`) pegou um
bloco bom e por isso aparecia certo.

Correção (defensiva, sem knob): `str_take` só entrega bloco **mapeado** e `str_give` só
devolve bloco **mapeado**.

```c
if (g_strfree[i].bytes >= bytes && g_strfree[i].buf && mem_is_committed(g_strfree[i].buf)) ...
if (!buf || buf < STR_BASE || buf >= STR_TOP || !mem_is_committed(buf)) return;
```

Com isso o primeiro candidato passa a valer
(`mods/bfheroes/levels/seaside_skirmish/server.zip`, `committed=1`) e o `fopen` dele
**funciona** — o `pack_resolve`/`resolve` do `fileio.c` já é case-insensitive (o caminho do
engine vem em minúsculas porque o `mountArchive` faz `to_lower` em 0x805a58 antes de juntar).

## 4. O muro seguinte, com endereço (medido)

`LevelManager::startLevel` (**0x51415e**) chega até a parte final e **não** chama o
`loadTemplates` (`vt+0x374` = **0x515578**, hook instalado — nunca dispara):

```
514b5a  mov eax,[ebx] ; call [eax+0x380]        ; 0x50ebd4 (roda: só um lookup no registry)
514b66  mov ecx,[0x11df164] ; call [eax+0x14]   ; console print "Loading Templates.." (0xd75b44)
514b98  call [eax+0x374]                        ; = 0x515578 loadTemplates("Objects/")
514bb4  cmp byte [ebp+0x1b],0 ; je 0x514bc2     ; só segue se loadTemplates != 0
```

Medido no `/tmp/R62_ded1.log` e `/tmp/R62_c1.log`: `ded(0x1174d99)=1` na ENTRADA do
`startLevel`, `df15c=0x1003f0e0 df160=0x1003edc0 df164=0x10044080` (o objeto de console
existe, `vt=0x00e7a6b4`, **`vt+0x14 = 0x8689bd`**, dentro do `.text`, válido), `0x50ebd4`
roda, mas **nem o print "Loading Templates.." nem o hook do `0x515578` aparecem**, e logo
em seguida vem um `[fatal] host fault`.

```
514b5e  call [eax+0x380]      ; 0x50ebd4  (roda: lookup no registry, sem retorno)
514b64  fldz ; push ecx ; fstp dword [esp]      ; 0.0f
514b72  push 0xd75b44 ("Loading Templates..") ; push 6 ; push 0xa
514b7b  call [eax+0x14]       ; 0x8689bd  = sub_008689bd (console print)
514b98  call [eax+0x374]      ; 0x515578 loadTemplates("Objects/")   <- NUNCA chega
```

O `sub_008689bd` (print de console com `%s` + float varargs) é exatamente o frame que
aparece no stack trace do fault: `[15] return 0x00868a78 (sub_008689bd + 0xbb)`. Isto é:
o print do "Loading Templates.." falha, o SEH do `startLevel` transforma isso em
`return 0`, e o `loadTemplates` nunca roda. Próximo round: destravar
`[0x11df164]->vt+0x14` = **0x8689bd** com os args `(0xa, 6, "Loading Templates..", 0.0f)`.

Nota de caminho: com `SRVFORCE=ded` o flag `[0x1174d99]` era ligado **só** no
`GameServer::start` (0x408d3b), que roda DEPOIS do `startLevel`; o `startLevel` testa
`0x46659c` = `[0x1174d99]` em **0x51499f** e sem o flag cai no caminho do front end
(WebBrowser/SwiffHost, com os `fopen("16"/"32"/"48"/"64"/"128")`). A sonda agora aplica o
`SRVFORCE=ded` **antes** do `startLevel` também (§6), então o `startLevel` é medido no caminho
dedicado (o `0x50ebd4`/`0x514b72` acima é o primeiro passo dele).

## 5. O que se sabe agora do `FileManager` (layout medido, não inferido)

```
this+0x00  vtable 0x00e6250c
this+0x0c  std::map<head> de MOUNT POINT -> vetor de archives   (+0x10 = size)
this+0x14  o objeto de filesystem (vt 0x00e6f544; vt+0x1c = "existe?")
this+0x1c  std::vector de ARCHIVE HANDLERS (begin/end/cap em +0x1c/+0x20/+0x24)
this+0x28  outro container
this+0x5c  std::list<head> de SEARCH PATHS (+0x60 = head; nó->+8 = std::string)
this+0x6c/+0x6d  flags (0x803ec4 = vt+0x78 grava +0x6d)
```

* As search paths nascem no ctor (0x805d2b) + `addSearchPath` (`vt+0x94` = 0x80538b): o
  ctor chama `addSearchPath("")` e o IO init (0x803871) registra `mods/bfheroes/`.
  Medido: `searchpaths=2` = `mods/bfheroes/` e `""`.
* O handler de ZIP é `dice.hfe.io.ArchiveHandler.ZIP` (factory 0x81d769 -> ctor 0x840316,
  obj de 0x20) e **está** registrado: `handler[0] vt=0x00e65a14`, `vt+0x14` = 0x840cea
  (devolve o estático `"ZIP PK3"`), `vt+0x10` = 0x8418a2 (cria `ZipArchive` 0x88 + 0x841499).
* `FileManager::open` (0x804dc2) **devolve o caminho resolvido** (`std::string`), não um
  stream; `flag=1` (o do mount) pula o mapa de mount points e usa só as search paths.

## 6. Sondas desta rodada (todas por env, desligadas por padrão)

| knob | o que faz |
|---|---|
| `FILEDBG=1` | dump do `FileManager` (vt, mapa de mount points, **search paths**, **handlers** com `vt`/`extFn`/`openFn`), `open()` (pré/pós), `fs.exists` (só dentro do mount), `handlerTry` (0x80461a, pré/pós) e `zipHandlerOpen` (0x8418a2, pré/pós) |
| `SRVFORCE=ded` | idem ao anterior **e agora também** liga `[0x1174d99]` antes do `startLevel` (o `startLevel` lê esse flag em 0x51499f, antes de o `GameServer::start` rodar) |
| `FILEDBG` + `SRVDBG` | A linha `[level]` ganhou `vt`, `v374`, `v380`, `df15c`, `df160`, `df164` |

Hooks objcopy novos: **`sub_00804dc2`** (FileManager::open), **`sub_00836b38`** (fs "existe"),
**`sub_0080461a`** (FileManager `vt+0x74` = tenta cada archive handler),
**`sub_008418a2`** (ZipArchiveHandler `vt+0x10` = cria o `ZipArchive`). Wrappers em
`bfh_easyweb.c`.

## 7. Regras respeitadas

`nice -n 19` em tudo; 1 writer; `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser`
não tocados; `python/bf2/__init__.py` intacto (md5 acima); baseline sem env = `exit 0` /
0 SIGSEGV / 0 `[missing]` / 35 `SettingsManager.` / 367 `vsprintf_s` / `guest exit(0)` /
5 `UNRESOLVED` + 1 `bad string`; 18270/18275 de pé; **18567 ausente**.

Observação de estabilidade (pré-existente, não é regressão desta rodada): em ~1 de cada 3
execuções o boot morre com SIGSEGV dentro do caminho do import de `python\game\gamemodes\*`
(pilha `sub_004e50c6 <- sub_004e5f71 <- sub_004e8f5f`); a mesma rodada repetida passa. O
`[fatal] host fault` do módulo de Python (rip em `dice_py`) também aparece em toda rodada
logo antes do mount e é a mesma classe de falha que já existia no R61.
