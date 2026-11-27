# R8926 — card t_b6bef311: a fábrica de instância do ObjectTemplate e a cadeia medida até o PCO/Camera

Binário de partida **`/tmp/bfh-chain`** md5 **`07b2942ae09294f17d557f3d431b73b2`** (intocado).
Binários MEDIDOS desta rodada:
`/tmp/bfh-chain2` md5 **`0b84a9e093cf6b48393e1f8a659ac62c`** → depois **`e25b29db7069816ad366a5ac572cbcc5`**
(+ `PCOWIDE`/`SCAN` largo e hooks da fábrica) e `/tmp/bfh-chain3` md5 **`e5bfa32addc8c39d30bda27303b552c8`**
(+ `PCODUMP`). `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto).
`0x86012c` **não** foi patchado. `PCO_gate.sh` inalterado (flock `/tmp/bfh_run.lock` = 1 writer).

---

## 0. Veredito do gate

| critério | resultado |
|---|---|
| `HEAPSCAN PCO vt=0xe06254 ≥ 1` | **PASS** — **1** (`first=0x2a5d8ca4` em PCOX2; `0x2a5d0684` em PCOX4) |
| endereço da **fábrica de instância medido** | **PASS** — **`0x6fff30`** = **`vt[+0x50]` do template** (`0xe06854+0x50=0xe068a4`), com **17 chamadas medidas** e os dois call sites: **`0x929768`** (7×) e **`0x7467fb`** (10×) |
| `CameraTemplate ≥ 1` | **PASS** — **1** (`first=0x1ea73720` / `0x1ea6b100`) |
| Bônus PNG novo | **NÃO** — `frame_0400/0900=1cfe5fed…`, `frame_1400/2000=e4f663df…` (todos na lista de exclusão) |

Extras medidos na MESMA janela do scan largo: **`Camera = 1`** (`0x2a28c880`), `PCOTemplate = 13`,
`SpawnPoint = 63`, `ObjectSpawner = 42`, `ControlPoint = 6`, `Player = 1`.

---

## 1. PREMISSAS DO CARD CORRIGIDAS (disasm, não opinião)

O card pedia medir "o caller de `0x702130` = construtor por posição". **`0x702130` não é construtor.**

**`0x6ff2c6` é o DESTRUTOR** de `PlayerControlObject` (não o ctor): o corpo inteiro destrói membros
(`[esi+0x30c]`, `[esi+0x310]`, `[esi+0x318]`, `[esi+0x1d8]`, `[esi+0x1cc]`, `[esi+0x1b8]`… via
`call [eax+4]`/ctores de sub-objeto), decrementa refcounts e termina em `__EH_epilog` (`0x8adfff`).
Não há zero-init nenhum. As escritas de vtable (`[esi]=0xe06444`, `+0xa8=0xe06428`, `+0x194=0xe06254`,
`+0x198=0xe06224`) são o padrão MSVC de dtor (restaurar vtable antes de destruir).

**`0x702130` é o *scalar deleting destructor***:

```
00701dbd: lea eax,[ecx+0x19c]
00701dc3: dec dword ptr [eax]      ; --refcount
00701dc5: mov esi,[eax]
00701dca: jne 0x701dd3             ; refcount != 0 -> nao destroi
00701dcc: mov eax,[ecx]
00701dce: push 1
00701dd0: call dword ptr [eax+0x14]  ; -> 0x702130(this, flag=1)
00702130: push esi / mov esi,ecx / call 0x6ff2c6   ; DESTRUTOR
          / test byte [esp+8],1 -> push esi; call 0x4032c2 (operator delete)
```

ou seja: `0x701dbd` = slot 2 (`vt[+0x8]`) da vtable `0xe06444` = `release()`; `0x702130` = slot 5 =
deleting destructor. (Por isso o pai viu `ctorWrap=0` numa rodada e 17 numa outra: eram **destruições**
no teardown, não construções.)

**O construtor real é `0x6ff4e9`** — o ÚNICO outro ponto do binário que escreve `0xe06444`
(refs a `0xe06444` no `.text`: `0x6ff2d9` no dtor e `0x6ff525` no ctor):

```
006ff4e9: push edi ; push [ebp+8] ; call 0x780fb2     ; ctor da base
006ff523: mov [esi],0xe06444 ; [esi+0xa8]=0xe06428 ; [eax(+0x194)]=0xe06254 ; [ecx(+0x198)]=0xe06224
006ff53f: mov dword ptr [esi+0x19c], 1                ; refcount inicial = 1
006ff54f: mov [esi+0x1a0], edi                        ; guarda o TEMPLATE
```
call sites: `0x6c654f` (ctor de classe derivada), **`0x6fff58` (fábrica)**, `0x7029e2` (ctor de derivada).

**A fábrica de instância = `vt[+0x50]` da vtable do template** (`0xe06854+0x50 = 0xe068a4` → `0x6fff30`):

```
006fff30: push 0x470
006fff43: call 0x40329c          ; operator new(0x470)  <-- TAMANHO REAL do PCO
006fff57: push esi (template)
006fff58: call 0x6ff4e9          ; CTOR
```

**Candidato do card `0x72fdb5` REFUTADO**: é `push 0x2b0; call 0x40329c (operator new); call 0x72f8a3`
— a create-instance de **outra** classe de template (objeto de `0x2b0`, ctor `0x72f8a3`). O card leu
`call 0x40329c` como `call [eax+0x14]`. O PCO é `0x470`/`0x6ff4e9`.

Mesma convenção já usada no item 3 do card para a câmera: `CameraTemplate` `0xe1e91c + 0x50 = 0x74e45f`
→ `Camera`. **Regra medida: `ObjectTemplate` instance factory = slot `+0x50` da vtable do template.**

---

## 2. POR QUE O PCO NUNCA NASCIA — causa raiz (medida)

O elo não era o netcode nem o script: é o **argumento "host"/"client"** que o `startLevel` passa a
TODOS os `.con` do nível.

```
0x514d8b: lê byte[ClientGameLogic+0x51]  (slot vt+0x158 = 0x50edbe)
          0 -> rótulo 0xd75b98 "client"      (todas as 62 Object.create ficam num
          1 -> rótulo 0xd75b90 "host"         `if v_arg1 == host` de GamePlayObjects.con)
```

Com o **`CGLSRV=1` que o próprio `PCO_gate.sh` já liga** (`byte[cgl+0x51] 0 -> 1` no dispatch 900),
o nível passou a rodar no ramo **host** e o mundo nasceu:

```
[cglsrv] d=900 byte[cgl+0x51] 0 -> 1 (rotulo "host")
[script] vt+0x18 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x2a1dae60
[pco] FACTORY 0x6fff30 #1 …        <- 17 criações
```

**Controle (PCOX3)**: rodada **sem `FORCEHOST`**, só `FORCELEVEL` + `CGLSRV=1` (default do script) —
`factory = 17`, `PCO=1`, `CameraTemplate=1`, `Camera=1`. Portanto **o interruptor é o `CGLSRV`**
(v_arg1="host"), não o `FORCEHOST` (que só reescreve a string de `GameModes/`).

O pai tinha razão no diagnóstico do muro (`GamePlayObjects.con` não era executado), mas a rodada
`PCOFH2` dele tinha `CLIT=150`: o nível só chega lá depois (~getLocalPlayer #2020, present ~1040).

---

## 3. A CADEIA MEDIDA (17 criações, PCOX2/PCOX3/PCOX4)

```
[pco] FACTORY 0x6fff30 #1 template=0x24e37d90 tplvt=0x00e06854 arg1=0x24e37d90
[pco]   factory caller(ret)=0x00929768 <- f0:0x00936ea7 <- f1:0x05fedfa4
[pco]   factory -> obj=0x2a5d8b10 vt=0x00e06444 +0xa8=0x00e06428 +0x194=0x00e06254
                    +0x198=0x00e06224 refc+0x19c=1 tpl+0x1a0=0x24e37d90
```

* **objeto**: `[0]=0xe06444`, `+0xa8=0xe06428`, `+0x194=0xe06254`, `+0x198=0xe06224`, refcount `+0x19c=1`,
  template guardado em `+0x1a0` — exatamente o layout que o card supunha para o PCO.
* **call sites do slot `+0x50`** (17 medidas, dois caminhos):
  * **`0x929768`** (7×) dentro de `0x929755` — método virtual do template:
    `if (!(vt[0x44] & 0x20)) { o = vt[0x50](this); o->vt[0x1c](); o->vt[0x34](); }`
  * **`0x7467fb`** (10×) dentro de `0x7467d0…` — `o = vt[0x50](this); o->vt[0x110](arg);
    registry->vt[0xf0](o); o->[+0x24]->vt[0xc](...)` (registro no mundo).
  * os dois vêm do thunk `0x936ea7` ← `0x5fedfa4` (o interpretador/script).
* `arg1=0xd727c4` em 10 das chamadas: argumento constante do caminho de spawn registrado.

**HEAPSCAN largo (PCOWIDE) — janela nova `0x2a000000..0x2b000000`** (as entidades do mundo vivem em
`0x2a……`, fora da janela herdada `0x10000000..0x20000000` — era só isso que dava `PCO=0`):

```
[pco] == HEAPSCAN pco-first-instance (getLocalPlayer #2020) ==
[ch] scan Player         vt=0x00df363c = 1 (first=0x1cc62730)
[ch] scan PCO            vt=0x00e06254 = 1 (first=0x2a5d8ca4)
[ch] scan CameraTemplate vt=0x00e1e91c = 1 (first=0x1ea73720)
[ch] scan Camera         vt=0x00e1eb3c = 1 (first=0x2a28c880)
[ch] scan PCOTemplate    vt=0x00e06854 = 13
[ch] scan SpawnPoint     vt=0x00dfa5b4 = 63
[ch] scan ObjectSpawner  vt=0x00df90a4 = 42
[ch] scan ControlPoint   vt=0x00dfb1f4 = 6
```

**Dump do objeto (PCOX4, `PCODUMP=1`)** — `Camera` achada em `0x2a284260`:
`[0]=0x00e1eb3c` e **`[+0x24]=0x1ea6b100` = o `CameraTemplate`** (a câmera tem template e existe
como instância); `PCO` achada em `+0x194=0x2a5d0684` (objeto em `0x2a5d04f0`).

**Destruições (teardown)**: `wrap-antigo obj=0x2a5e5770 vt=0x00e9d934 +0x194=0x00e06254
+0x1a0(tpl)=0x24e39e80` — o objeto destruído mantém `+0x194=0xe06254` e o ponteiro do template
`+0x1a0`, provando que os `0x702130` do pai eram **destruições de PCOs reais**.

---

## 4. O que ainda NÃO está feito (endereço exato)

1. **Nenhum frame do mundo**: `[census] draws=11 ui=10 tris=332 mat=0 xform V=0 P=0 W=0` até
   `present 1040+`; os PNGs 1400/2000 são a tela de carregamento (`e4f663df`). A `Camera` existe
   (instância + template) mas não é a view ativa — falta o passo "PCO do jogador local → possess →
   camera" (o nível cria câmeras/spawners, não a do jogador).
2. **Stack overflow no interpretador** em 2 de 3 rodadas host-mode (`rc=139`): recursão infinita
   `guest eip=0x0080907b` (`sub_0080904d` = busca no scope-stack do console, `+0x8b8`/`0x94`) via
   `0x839d22 → 0x81f001/0x81f2bb`; `addr2line` do frame host: `sub_0080f9a6`. Acontece
   imediatamente depois das 17 criações (durante o mesmo `GamePlayObjects.con`), **não** é causada
   pela instrumentação (a rodada PCOX1 com o binário antigo/sem hooks da fábrica também deu `rc=139`).
   Na rodada PCOX4 (binário `bfh-chain3`) o cliente sobreviveu aos 300 s (`rc=124`, 489 host faults).
3. Depois disso: `Object.setControlPointId/layer` sobre os `ObjectSpawner` criados, e o
   netcode de spawn (o `R100_server.py` continua mandando só tipos 3/5/9).

---

## 5. Regras cumpridas

* `flock /tmp/bfh_run.lock` (1 writer) — todas as rodadas via `PCO_gate.sh`.
* `NETOPIMPL_TXN=9`, `SCRIPT` no servidor, `MAPA=4 MAPB=4`, `mkdir -p $GLDUMPDIR`, md5 por frame,
  host faults reportados (489 / 34684 / 37573 / 1520 baseline).
* `python/bf2/__init__.py` `612c22961dcc64fd13ed129175d6c4f7`; **`0x86012c` não patchado**.
* Nada de knob ligado por padrão: `PCOWIDE`, `PCOWIDE_LO/HI`, `PCODUMP` e os hooks da fábrica
  (`0x6fff30`) e do ctor (`0x6ff4e9`) só existem sob `PCODBG=1` (+ as envs acima). Nenhum deles cria objeto.
* Arquivo de sonda `poc/game/Objects/Common/texttrigger/pco_probe.con` (tentativa RUNCON) foi
  criado e **removido**; `RUNCON` nunca disparou no fluxo real (o tick exige `fjn >= RUNCON_AT`;
  a rodada morre antes) — não é caminho necessário: o `CGLSRV` resolve.

## 6. Rodadas

| tag | binário | env extra | resultado |
|---|---|---|---|
| PCOX1 | `/tmp/bfh-chain` (07b2942a) | FORCEHOST+FORCELEVEL | 17 `ctorWrap 0x702130` (destruições) → motivou o disasm; `rc=139` |
| PCOX2 | `/tmp/bfh-chain2` (e25b29db) | idem + `PCOWIDE` | **factory=17**, PCO=1, CameraTemplate=1, Camera=1; `rc=139`, 37573 faults |
| PCOX3 | `/tmp/bfh-chain2` | `FORCELEVEL` só (sem FORCEHOST) | **factory=17**, PCO=1, CamTpl=1, Camera=1 → `CGLSRV` é o interruptor; `rc=139`, 34684 faults |
| PCOX4 | `/tmp/bfh-chain3` (e5bfa32a) | idem + `PCODUMP` | PCO=1 (`+0x194=0x2a5d0684`), Camera=1 (`0x2a284260`, `[+0x24]=CameraTemplate`), CamTpl=1; `rc=124` (sem crash), 489 faults |

Artefatos: `/tmp/PCOX{1,2,3,4}_client.log`, `/tmp/PCOX{1,2,3,4}_gate.out`,
`/tmp/match5{0,1,2}/frame_*.png`.
Código: `bfh-runtime/pool_local_probe.c` — `PCOWIDE`/`PCOWIDE_LO`/`PCOWIDE_HI` (janela do HEAPSCAN),
`PCODUMP` (dump hex+floats do 1º PCO/Camera), hooks `0x6fff30` (fábrica) e `0x6ff4e9` (ctor real),
e o `wrap-antigo` que prova o que o `0x702130` destrói.
