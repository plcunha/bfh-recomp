# R8925 — card t_8925741e: `hfe::world::PlayerControlObject` (vt `0xe06254`) nunca nasce

Binário de trabalho **`/tmp/bfh-chain`** md5 **`07b2942ae09294f17d557f3d431b73b2`**
(`OUT=/tmp/bfh-chain ./build_f3d.sh`, a partir de `8b04cc7700bdf7ff79134cb9756b76b7` + knob novo `PCODBG`).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto).
Knob novo em `bfh-runtime/pool_local_probe.c`: **`PCODBG=1`** (`PCODBG_AT=<n>`, default 900).
Script de rodada novo: `bfh-runtime/PCO_gate.sh` (flock em `/tmp/bfh_run.lock` = 1 writer).

---

## 0. Veredito

| critério do card | resultado |
|---|---|
| (a) `HEAPSCAN PCO vt=0xe06254 ≥ 1` | **NÃO** — `0` em todas as janelas da rodada canônica |
| (b) ponto exato que cria o PCO, **endereço + chamador medido em runtime** | **SIM, com a premissa do card corrigida** (§1/§3): o criador é `0x51fe44`, o chamador é `0x8603bc` (ret `0x8603bf`) e a cadeia até o executor de `.con` foi medida 20× |
| (c) `CameraTemplate ≥ 1` ou fallback honesto | **fallback**: `CameraTemplate = 0`. O endereço que ainda falta está nomeado (§6): o **call site do slot 5 da vtable do PCO (`0x702130`)**, isto é, a fábrica de instância do `ObjectTemplate`. |
| Bônus PNG novo | **não** — `frame_0900=1cfe5fed…`, `frame_1400/2000=d8b49a88…` (os de sempre) |

---

## 1. PREMISSA DO CARD REFUTADA (medido, não opinião)

> "O criador do PCO é `f_006ff2aa` (… `0x6ff2ed`: `new(N)` + ctor)"

**`0x6ff2aa` não é criador de nada.** Corpo real (`bfh_dis.py 6ff2aa 0x30 --calls`):

```
006ff2aa: push ebp / mov ebp,esp / push ecx / push ecx
006ff2af: lea eax,[ebp+8]      ; arg1
006ff2b3: lea eax,[ebp-8]      ; local
006ff2b7: add ecx,0x474        ; this+0x474 (sub-objeto)
006ff2bd: call 0x47bab8        ; <-- unico efeito
006ff2c3: ret 4
```

* Único chamador de `0x6ff2aa` em todo o `.text`: **`0x57a120`** (0 dword-refs em dados).
* `0x6ff2ed` citado pelo card **não é um `new`**: está dentro do ctor `0x6ff2c6`, e é
  literalmente `mov dword ptr [esi+0x194], 0xe06254` (grava a **sub-vtable** `IPlayerControlObject`).
  O "new(N)" do card era leitura errada de `and dword ptr [esi+0x294], 0`.

---

## 2. A CADEIA REAL (estática: RTTI + disasm sobre `recomp/bin/bfheroes.exe`)

RTTI (`recomp/scripts/rtti_symbols.py`):

```
0xe06444 dice::hfe::world::PlayerControlObject            slot 0..5 = 701dab,701db6,701dbd,701d15,65b0be,702130
0xe06254 / 0xe06224 / 0xe06428  = sub-vtables do mesmo PlayerControlObject
0xe06854 dice::hfe::world::PlayerControlObjectTemplate
0xe1e91c dice::hfe::world::CameraTemplate ; 0xe1eb3c dice::hfe::world::Camera
```

**Registro da classe** (a tabela `{+0 id, +4 std::string "dice.hfe.world.ObjectTemplate.<Classe>", +0x20 creator}`):

```
0x58ae9e  push 0xd930d0  "dice.hfe.world.ObjectTemplate.ObjectSpawner"   creator 0x51fdea
0x58aeef  push 0xd9309c  "dice.hfe.world.ObjectTemplate.PlayerControlObject"
0x58aefd  push 0x51fe44                                                   <-- CREATOR do PCO
0x58af06  push dword ptr [0xe99820]     ; id = 0xc4c2
0x58af16  call 0x416c6a / 0x44c846      ; push_back da entrada
```

**`0x51fe44` = criador do `PlayerControlObjectTemplate`** (é isto que "cria PCO" no vocabulário do card):

```
0051fe52: test edx,edx ; je 0051fe5a     ; se já existe instância -> devolve 0
0051fe5a: push 0x51c ; call 0x40329c     ; operator new(0x51c)   <-- TAMANHO do new
0051fe72: call 0x6ffb9f                  ; ctor do template (vts 0xe06854/0xe06838/…)
0051fe7d: mov eax,[esi] ; push edi ; call dword ptr [eax+0xc]   ; init(descritor)
```

**`0x6ff2c6` = ctor da INSTÂNCIA `PlayerControlObject`** (tamanho do objeto não vem daqui):

```
006ff2d7: mov dword ptr [esi],       0xe06444   ; vt primária
006ff2dd: mov dword ptr [esi+0xa8],  0xe06428
006ff2e7: mov dword ptr [esi+0x194], 0xe06254   ; IPlayerControlObject  (o vt que o HEAPSCAN procura)
006ff2f1: mov dword ptr [esi+0x198], 0xe06224
```

**Quem chama esse ctor**: um único ponto em todo o binário —

```
0xe06444 slot 5 (+0x14) = 0x702130
00702130: push esi / mov esi,ecx / call 0x6ff2c6 / test byte [esp+8],1 -> push esi; call 0x4032c2
          / mov eax,esi / ret 4
```

ou seja: **construtor por posição** (`this` chega pronto em `ecx`; o flag de `[esp+8]` libera a memória).
Não existe `new(instância) + ctor` estático para o PCO: a memória é alocada por quem despacha esse
slot 5 da vtable da classe (§6).

Correção adicional do card: `ClientConnection::vt[0x18]` (`0x699253`) **não** chama os dois setters
nesta rodada — ver §3: `PlayerActionManager::` setter `0x6b2ee5` = **0 chamadas**,
`GhostManager::` setter `0x69f0e1` = **0 chamadas** em 260 s.

---

## 3. MEDIÇÃO EM RUNTIME

Comando (idêntico à receita do card; `mkdir -p /tmp/match49`; `PCODBG=1` acrescentado):

```
TAG=PCOA CLIT=260 ./PCO_gate.sh          # natural
TAG=PCOFH2 CLIT=150 EXTRA="FORCEHOST=1 FORCELEVEL=1 FORCELEVEL_GAME=1 \
   FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1" ./PCO_gate.sh
```

### 3.1 Rodada canônica (natural, `PCOA`, 260 s)

```
[pco] calls: new=1865 tplCreator(0x51fe44)=0 tplCtor(0x6ffb9f)=0 ctorWrap(0x702130)=0
             ctor(0x6ff2c6)=0 PAsetter(0x6b2ee5)=0 GMsetter(0x69f0e1)=0
[ch] scan Player=0 … 1 (first=0x1cc62730)   PCO=0   CameraTemplate=0   Camera=0
     PCOTemplate=0   SpawnPoint=0   ObjectSpawner=0   ControlPoint=0      (todas as janelas)
host faults = 1520 | presents = 100
[census] present 6000: draws=15 ui=12 tris=458 mat=0 | xform V=0 P=0 W=0
PNG: frame_0900=1cfe5fedfdc973ec464a528e0207898d  frame_1400=frame_2000=d8b49a883e20600b8945e574142ccaae
```

* `Player` (vt `0xdf363c`) aparece **1×** = o `hfe::Player` do netcode (GM type 3) — como no pai.
* `PCO`, `CameraTemplate`, `Camera` = **0**. O ctor do PCO é **0 chamadas**: nada a instanciar.
* Os dois setters de `ClientConnection::vt[0x18]` = **0 chamadas** (premissa do pai cai).

### 3.2 Rodada de referência (`PCOFH2`, com `FORCELEVEL`, 150 s)

Com o nível carregado de verdade o **criador roda 20×**, sempre com a MESMA cadeia medida:

```
[pco] TPL creator 0x51fe44 #1 ecx=0x0000c364 edx=0x00000000
      caller(ret)=0x008603bf <- f0:0x009371bf <- f1:0x00936dfd <- f2:0x00864920 <- f3:0x0080b513
[pco]   tpl -> eax=0x1ed78a60 vt=0x00e06854   (esperado 0xe06854)
… 20× (texttrigger01..11, bri_jeep_willys ×3, bri_jeep_willys_night ×3, bri_plane_spitfire, …)
```

Quem são esses endereços (disasm):

| endereço | o que é |
|---|---|
| **`0x8603bc`** | `call dword ptr [ebp-0x38]` = **chamada do creator** (a função que veio do registro). `0x8603bf` é o retorno. |
| `0x860386` | `ClassManager::createById(this, id, handle, arg3)`: `0x8603ae call 0x86012c` (lookup por id) → `0x8603bc call creator`. **É o `vt[0x30]` do ClassManager.** |
| **`0x9371bc`** | `ClassManager[0x11df160]->vt[0x30](id, [0xe99564]=0xc364, 0)` — o call site que pede a criação. |
| `0x936de1` | thunk virtual: `vt[0x28]()` → `call [edx+0x68](a1,a2,a3)`. |
| `0x864920` | laço do carregador de `.con` (registros de 0x1c bytes, `vt[0x64]/vt[0x78]`). |
| `0x80b513` | executor de console/script (grava `[0x11dbce0]`, `call [eax+0x54]`). |

E **quais** `.con` disparam (path imediatamente antes de cada criação, medido):

```
Objects/vehicles/bri_jeep_willys/bri_jeep_willys.con            (3×)
Objects/vehicles/bri_jeep_willys_night/bri_jeep_willys_night.con (3×)
Objects/vehicles/bri_plane_spitfire/bri_plane_spitfire.con       (1×)
Objects/common/texttrigger/texttrigger01..11.con                 (11×)
```

cada um começando com `ObjectTemplate.create PlayerControlObject <nome>` (conferido nos arquivos).

**Mas nenhuma INSTÂNCIA nasce**: `ctorWrap(0x702130)=0`, `ctor(0x6ff2c6)=0`, `HEAPSCAN PCO=0`,
`PCOTemplate=0` (os templates ficam acima da janela do scan em parte dos casos e são criados no fim
da rodada — o contador `tplCreator=20` é a prova).

### 3.3 Por que o cliente nunca roda essa cadeia

Medido no log da rodada natural (`[script] vt+0x18 path=…`, o loader `0x80c2c1`):

```
natural (PCOA)      : 1587 scripts executados  (Init.con, ClientArchives.con, @HOME@/*, Menu/HUD/…)
                      caminhos do nível         : 0     -> tplCreator = 0
FORCELEVEL (PCOFH2) : 2823 scripts executados  -> tplCreator = 20
                      GamePlayObjects.con       : 0 linhas [script]  (nunca é aberto)
```

e os 62 `Object.create` (a linha que **instancia**) estão todos em
`GameModes/gpm_tdm/<n>/GamePlayObjects.con`, dentro de `if v_arg1 == host` — o próprio script os
pula no cliente (`bfh_easyweb.c` documenta o mesmo; `FORCEHOST` reescreve o argumento, mas o arquivo
nem chega a ser executado na rodada canônica).

---

## 4. Tentativas de forçar a instância (medidas, e o que falharam)

| tentativa | resultado medido |
|---|---|
| `FORCEHOST=1` sozinho (`PCOFH`) | `tplCreator=0`, `PCO=0` — nem os `.con` do nível rodam |
| `FORCEHOST=1 + FORCELEVEL=1…` (`PCOFH2`) | 20 templates, **0 instâncias** |
| `RCEXEC=run` + args `Objects/Common/pco_probe.con` (um `.con` com `ObjectTemplate.create … ; Object.create …`) | `run` é achado (`0x19572634`, vt `0xe703bc`), `setArgs` ok, `execute() -> 0`, **mas nenhum `[script]` para o arquivo**: o handler de `run` não é o loader de script (ele cria `mods\bfheroes\run` via `CreateFileA`) |
| `RCEXEC=Object.create` + args `texttrigger01` | `findCommand("Object.create")` devolve **o mesmo objeto** de `findCommand("run")` (0x19572634) ⇒ o mapa de comandos não serve como sonda de nomes de função de script; inútil |

Arquivo de sonda criado e **removido** (`poc/game/Objects/Common/pco_probe.con`). Nada de knob
"fabricar objeto" foi deixado ligado por padrão.

---

## 5. Regras cumpridas

* `0x86012c` **não** foi patchado (só lido; o lookup é chamado por `0x8603ae` no fluxo normal).
  Nenhum patch novo fora dos ganchos de **medição** (`0x40329c`, `0x6ff2c6`, `0x702130`, `0x51fe44`,
  `0x6ffb9f`, `0x6b2ee5`, `0x69f0e1`), todos atrás de `PCODBG=1` (default OFF) e nenhum deles cria objeto.
* `NETOPIMPL_TXN=9`, `SCRIPT` no servidor, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `mkdir -p` do GLDUMPDIR,
  md5 por frame, host faults reportados (1520 / 489), **1 writer** (`flock /tmp/bfh_run.lock`).
* `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (inalterado).
* Armadilha descoberta: `dispatch_patch` **não intercepta chamada direta do lift** (o lift gera
  `f_00xxxxx(c,…)` como chamada C). Por isso `0x6ff2c6`/`0x6ffb9f` medem 0 mesmo quando o
  `0x702130`/`0x51fe44` (chamados por ponteiro de vtable/registro) são vistos. Para o ctor da
  instância, o contador válido é o do `0x702130`.

---

## 6. O que ainda falta, com endereço (fallback honesto)

O elo não medido é **quem despacha o slot 5 da vtable do PCO** (`0xe06444+0x14 = 0x702130`), isto é,
a fábrica `ObjectTemplate::createInstance` do engine:

1. O caminho natural do cliente **não é script** (`Object.create` é host-only, medido).
   É o **netcode**: o servidor manda o "spawn/create object" com o template e a posição, e o cliente
   instancia o PCO localmente. No servidor de mentira (`R100_server.py`) esse GM **não existe**:
   os tipos que ele envia são 3 (roster → `hfe::Player`, medido), 5 e 9.
2. Prova de que a fábrica de instância existe e não é o que falha: nada no processo cria sequer o
   **template** no cliente natural (§3.3), então o slot 5 nunca teria o que despachar.
3. Candidato estático para a fábrica (não verificado em runtime, próximo card):
   `0x72fdb5` — `push 0x2b0` (`operator new`) seguido de `call dword ptr [eax+0x14]` sobre o objeto
   de classe, o único ponto do `.text` com essa assinatura exata (`new(tamanho)` +
   `vt[+0x14]`) sem argumentos extras de física.

**Próximo passo mínimo e testável**: no cliente, com `FORCELEVEL` (para ter o template), forçar
**um** `Object.create <template>` e medir `0x702130` — o `ret` do gancho dará o call site da fábrica.
Se ele aparecer, o caminho `PCO → CameraTemplate (0xe1e91c) → vt[0x50] 0x74e45f → Camera (0xe1eb3c)`
já está mapeado (cards `t_96f4a766` / `t_0b473c21`) e pode ser seguido no mesmo run.

---

## 7. Artefatos

```
/tmp/bfh-chain                 md5 07b2942ae09294f17d557f3d431b73b2   (PCODBG)
bfh-runtime/pool_local_probe.c knob PCODBG (mede 0x51fe44/0x6ffb9f/0x702130/0x6ff2c6/0x6b2ee5/0x69f0e1)
bfh-runtime/PCO_gate.sh        rodada do gate (flock, 1 writer)
/tmp/PCOA_client.log           natural, 260 s — PCO=0, tplCreator=0, 1520 faults, 100 presents
/tmp/PCOFH2_client.log         FORCELEVEL — tplCreator=20 com a cadeia de chamada medida
/tmp/PCOB_client.log           tentativa RCEXEC=run (falhou, medido)
/tmp/match49/frame_{0900,1400,2000}.png   1cfe5fed / d8b49a88 / d8b49a88
```
