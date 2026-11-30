# t_c987ca72 — o caminho `0x7501fe` (jogador no PlayerManager) e a view do passe

Continuação de `t_558d87cd` (gate de render com `CAMSNAP=2`+`CAMGAME`).
Objetivo do card: registrar o jogador local no PlayerManager de forma que
`0x7501fe` componha uma view FINITA a partir do PCO/spawn, sem `CAMSNAP`.

Bin: `/tmp/bfh-pc43` (SPCAM/SPDBG), `/tmp/bfh-pc44` (SPCAM=4), `/tmp/bfh-pc45`
(SPCAM=5). Build sempre com `DPOBJ=/tmp/dpobj_dpjt`.

---

## 0. TL;DR do que foi medido

1. `0x7501fe` **não** basta com o Player registrado: o corpo tem um **segundo
   portão** que o card não previa — `player->vt[0x7c]()` = **byte
   `[player+0x15d]`** (0x6c4a58). Nesta sessão ele é **0**, então `0x7501fe`
   sai pelo fallback `base->vt[0x78]()` = `0x92b8d3` = cache `base+0xb0`, que é
   NaN. (A afirmação do card anterior, "com o Player registrado `0x7501fe` passa
   a resolver o jogador", era incompleta.)
2. `base+0x230` **é o mesmo campo** que `cam+0x9c`: é a chave do PlayerManager
   *e* o seletor `0x7501fe` (≠ -1) vs `0x750da2` (== -1) dentro de `0x7515a0` e
   de `0x751803`.
3. Com o flag em 1, `0x7501fe` **roda o corpo inteiro e não produz NaN**: chama
   `0x850ef1(out=base+0x2b0 = cam+0x11c, eye, alvo, up)`. Medido (PC43):
   `eye = alvo = (0, 420, 0)` → `forward = 0` → matriz degenerada (identidade).
   O alvo degenera porque `player->vt[0x54]()` (0x6b5da0) devolve o
   **FreeCamera**, não um PCO: o nó resolvido por `0x465d6f` tem
   `node+0x88 = (0,0,0)` e `node->vt[0x90]()` é um thunk (`xor al,al`).
4. `player+0xa4` é um **handle** (`[h+4]` = objeto) apontando para o FreeCamera
   (medido: h=0x5690bd50 → FreeCamera base). O elo que falta para o `0x7501fe`
   ter olho/alvo é esse handle apontar para o **PCO colocado**.
5. Sanidade do caminho de update (`0x751803`): com `base+0x34 != 0` o update não
   faz nada; com `base+0x34 == 0` e modo 6 ele copia `base+0xb0` para
   `cam+0x11c` (`vt[0x80]` = 0x92be9f) e chama `setMode(6)`. `setMode(6)` **com
   alvo** chama `0x750da2` (a órbita) — é isso que derrubava os draws em
   PC33..PC36; `setMode(6)` **sem alvo** e `cam+0x9c != -1` não faz nada.
6. `0x92b8d3` (`FreeCamera::vt[0x78]`): só recompõe `base+0xb0` quando
   `(base+0x14 & 0x88000) == 0x80000`, e recompõe a partir de
   `[base+0x34]->vt[0x78]()` × `base+0xf4`. **Pai nulo + bit setado = deref de
   0** (crash). Sem o bit, devolve o cache.
7. BUG do harness achado de passagem: o scan de RenderView do `com.c` escolhia
   por escore `cand[2]=0x10904650` (score 6) em vez do RenderView do **passe do
   mundo** `0x105ad690` (score 4) — `CAMREAL=1` estava lendo outro objeto. O
   knob `CAMRV=<addr>` (já existente) fixa o certo.

---

## 1. PlayerManager: layout medido (estático + dinâmico)

Vtable `0xd707ac` (a que contém `0x4f528c` no slot `+0x30`):

| slot | função | semântica medida |
|---|---|---|
| `+0x10` | `0x4f5bc8` | **registrar**: insere no mapa `+0x54` com chave `player->vt[0x60]()` = `[player+0x140]`, insere em `+0x3c` com `player->vt[0x20]()`, chama `vt[0x84](player)` |
| `+0x20` | `0x4f5aee` | **lookup(chave)** no mapa `+0x54` → devolve o objeto (nó+0x10) |
| `+0x30` | `0x4f528c` | **getLocalPlayer** = `[this+0x6c]` |

O lookup é por **chave** (não por índice): em PC4 o registro funcionou
(`PM.vt[0x10](player)` → e `PM.vt[0x20](0x000000ff)` → player), e o laço
`0..63` que o card anterior usou nunca poderia achar (a chave é `[player+0x140]`).

## 2. `0x7501fe` — o corpo inteiro (disasm, x86 original)

```
player = PM.vt[0x20](base+0x230)              ; base+0x230 == cam+0x9c
if (!player)                      -> base->vt[0x78]()      (cache base+0xb0)
if (!player->vt[0x7c]())          -> base->vt[0x78]()      <-- PORTAO NOVO
cam  = player->vt[0x1e8](0)                    ; 0x6b946a
no   = cam->vt[0x0c](0xe9958c)                 ; interface -> base (0x75219a)
M    = no->vt[0x78]()                          ; 0x92b8d3 = base+0xb0
node = 0x465d6f(player->vt[0x54]())            ; 0x6b5da0 -> handle player+0xa4
s    = node->vt[0x90]() ; v = node->vt[0xf0]() (vec3) ; w = node->vt[0xf4]()*s
... monta EYE a partir de M (linhas 0..2 + translacao) e de base+0x27c
0x850ef1(out=base+0x2b0, eye, alvo, up)        ; base+0x2b0 == cam+0x11c
return base+0x2b0
```

`player->vt[0x7c]()` = `0x6c4a58` = `mov al,[ecx+0x15d]; ret`.

Quem escreve `[player+0x15d]`:
* ctor `0x4656b2` (`movb $1,0x15d(%esi)` em 0x465810) → 1;
* reset `0x6bfa5d`/`0x6bfa5e` (lift shard_0033/0034: `MR8(esi+0x15d)=ebx`, ebx=0);
* **`Player::vt[0x78]` = `0x6b3dc4(arg)`** grava `[player+0x15d] = arg` no fim
  (0x6b3e67) — é o setter do próprio jogo (com arg=1 também cria um objeto de
  0x28 bytes via 0x7a221c e o instala com `vt[0x40]`).

## 3. PC43 (`SPCAM=3`: flag + PCO no cache `base+0xb0`) — medido

```
[sc] SPCAM=3 player=58fa4a40 PM=100a7a00 key(+140)=000000ff flag(+15d)=0
[sc] PM.vt[0x10](player) -> 58fa4a40
[sc] estado final cam+9c=000000ff cam+84=6 base+34=00000000
[sc] base+b0: -0.7071 -0.4072 0.5781 0 | 0 -0.8176 -0.5758 0 | 0.7071 -0.4072 0.5781 0 | 0 420 0 1
[c1fe] #0 base=58fa68d0 key=000000ff player=58fa4a40 flag(+15d)=1 mode=6 34=0
[cw] 850ef1 #1 out=58fa6b80 edx=(0 420 0) a1=(0 420 0) a2=(0 1 0)
[c1fe] #0 <- eax=58fa6b80: 1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1
[c1fe] #2 M(base+b0): 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1     <-- o jogo reescreve
[c1fe] #3 M(base+b0): 1 0 0 0 0 -1 0 0 0 0 -1 0 0 0 0 1
```

Leituras:
* flag 0 → 1 **destrava** o corpo (antes: `<- eax=base+b0` = NaN);
* `eye == alvo` porque a cadeia do control object não tem PCO → `0x850ef1`
  devolve identidade;
* o jogo **reescreve `base+0xb0` todo frame** (zera, depois diag(1,-1,-1)):
  escrever o cache direto não persiste;
* `[camreal] present=740 ... ok=1` mas com `view` degenerada (`row2 = 0 0 0 0`)
  → `[census] draws=2`.

## 4. `0x751803` (update da câmera) — quem chama o quê

```
if (base+0x34) return;                       ; com alvo, o update nao faz nada
if (cam+0x84 == 1) { ... 0x7510b0 ; if (cam+0x9c == -1) -> modo=1 }
if (cam+0x84 == 6) base->vt[0x80](base+0x2b0)   ; 0x92be9f: copia base+0xb0 -> cam+0x11c
base->vt[0x18](modo, 0,0,1)  com modo = (cam+0x84==6 ? 6 : 7)   ; setMode
```

`0x75163f` (setMode) modo 6: grava `cam+0x84=6`, copia a matriz do alvo para
`cam+0xa0`, cria o handle do alvo em `cam+0x198`, `base->vt[0x80](M_alvo)`,
`cam+0x17c = alvo`, `cam+0x15c = M_alvo+0x20`, chama **`0x750da2` (órbita)** e
copia o resultado para `cam+0x11c`. Com `alvo == 0` e `cam+0x9c != -1`:
**não faz nada** (0x7517d7 → 0x7517e5 `jne` epílogo).

⇒ o "install do modo 6 derruba os draws" de PC33..PC36 é a **órbita**
(`0x750da2`), não o modo em si: a órbita lê `ctrl+0x2f0/0x310/0x31c` e ignora
`base+0xb0`.

## 5. `player+0xa4` é o HANDLE do objeto controlado — e o que o `0x7501fe` consome

`Player::vt[0x54]` = `0x6b5da0`:

```
h = [player+0xa4];  if (!h) return 0;
o = [h+4];          if (!o) return 0;
if (o->0x14 & 0x20) { release; return 0; }
return o;
```

Medido: `h = 0x5690bed0`, `[h+4] = 0x5690bb10` = **FreeCamera base**.
`0x91cb47(o)` devolve a raiz (`o->0x14 & 0x1000000` → o próprio objeto);
`0x465d6f(o)` sobe a cadeia `o = [o+0x34]` até achar quem implementa
`vt[0x0c](0xe9982c)`.

Com o handle apontando para o **PCO colocado** (`SPCAM=5`, PC45/PC46):
```
[sc5] handle(player+0xa4)=5690bd70 [h+4]=5690b9b0 -> [h+4]=56b21970
[sc5] vt54=006b5da0 ctrl=56b21970 vt=00e06444 root=56b21970 node=56b21b04 nvt=00e06254
[sc5] node+0x88 = 0 0 0
```
e `0x7501fe` continua degenerado: os argumentos que ele passa a `0x850ef1` são
```
[cw] 850ef1 edx(eye) = (0, 1, 0)   a1(alvo) = (0, 0, 0)   a2(up) = (0, 1, 0)
```
⇒ `forward = alvo - eye = (0,-1,0)` **paralelo ao up** → singular; a função cai
no seu tratamento de epsilon e devolve `row2 = (0,-1,0)`, `translation = 0`.
`(0,1,0)` é o fallback de vetor nulo, não a pose.

Por quê: no ramo do nó o corpo usa `node->vt[0xf0]()` (→ `&node+0x88`, um Vec3),
`node->vt[0xf4]()` (→ `flds [node+0x88]`, um float) e `node->vt[0x90]()`
(um float). Para `node` = interface do PCO (vt `0xe06254`):
`vt[0xf0]=0x7522ff`, `vt[0xf4]=0x752306`, **`vt[0x90]=0x6ae957`** — e esse slot é
um **stub** (`xor al,al; ret 0x118`: não devolve float). `node+0x88 = (0,0,0)`.
Ou seja: o `0x7501fe` precisa do **nó de cena do soldado** (posição/offset do
objeto controlado), que o spawn emulado **não cria** (applySpawnData só grava
ids; `getControlObject` = 0).

## 6. `base+0xf4` é PONTEIRO para a matriz LOCAL (correção de premissa)

`0x92b8d3` faz `push 0xf4(%esi)` e chama `0x8500ca(out, local, parent_M)`, que
**desreferencia** o argumento (`flds (%esi)`). Escrever 16 floats em
`base+0xf4` destrói o ponteiro e o produto vira NaN (medido em PC45:
`92b8d3 -> NaN`). Correção aplicada (`SPCAM>=5`): alocar 0x40 bytes pelo
allocator **do jogo** (`0x40329c`) e escrever a identidade lá, deixando
`base+0xf4` = ponteiro. Com isso:
```
[sc5] local matrix: base+0xf4=011df070 alloc(0x40)->56e2e050
[sc5] 92b8d3 -> 5690ba60 M: -0.7071 -0.4072 0.5781 0 | 0 -0.8176 -0.5758 0 |
                             0.7071 -0.4072 0.5781 0 | 0 420 0 1      <- FINITO
```
(o produto `PCO_colocado × identidade` sai exatamente a matriz do PCO).

## 7. Receitas

* `R_PC43.sh` — SPCAM=3 (flag + cache `base+0xb0`), CAMREAL=1
* `R_PC44.sh` — SPCAM=4 (**erro de sonda**: `cam+0x198` não é o handle do
  player; escrever `player+0xa4=cam+0x198` corrompeu o handle do FreeCamera e o
  frame loop parou em present 680)
* `R_PC45.sh` / `R_PC46.sh` — SPCAM=5 (handle `player+0xa4`→PCO + parent da
  câmera + local identidade alocada): M finito, `0x7501fe` ainda degenerado
* `R_PC47.sh` — SPCAM=7 (ramo **genérico** de `0x7515a0`, `cam+0x84` fora de
  {6,7}) com A/B de layout; LRAT=690 caiu antes da carga do nível
  (PCO scan=6) → inconclusivo
* `R_PC48.sh` — idem PC47 com `LRAT=760` (depois da carga)

## 8. O que o card pediu, respondido

| pergunta | resposta medida |
|---|---|
| índice / `+0x230` que o `0x7501fe` consome | **não é índice**: é a **chave** do mapa `PM+0x54`, e o campo `base+0x230` **é o mesmo** que `cam+0x9c`. O jogo grava ali o id do jogador local. |
| registro correto | `PM.vt[0x10](player)` (0x4f5bc8) — já funcionava (`SPREG`), insere com chave `[player+0x140]` |
| por que a view não fica finita | falta o **nó de cena do objeto controlado** (`player+0xa4` → PCO/soldado): `0x7501fe` tira olho/alvo de `node->vt[0xf0]/[0xf4]/[0x90]`, que hoje são o stub/zero do FreeCamera |
| o que É finito e verificável | `0x92b8d3` = `parent(cam+0x34=PCO colocado) × local(identidade)` devolve a matriz do PCO; é o MESMO produto que o `0x7515a0` genérico entrega a `cam+0x11c` |


## 9. PC48 → PC50: a view do JOGO passa a alimentar o CAMREAL (`ok=1`)

Duas correções de método e uma de fonte levaram o caminho até o fim:

1. **`LRAT=760`** (não 690): em metade das rodadas o 690 cai **antes da carga do
   nível** (o scan de PCO devolve 6 objetos em vez de 40) e o ajuste se perde.
2. **`SPHOOK=1`**: reaplicar por frame o estado (modo 1, parent = PCO colocado,
   `base+0xf4` = identidade alocada, chave em `cam+0x9c`, flag do player) — o
   nível **recria a câmera** na carga e um ajuste one-shot não sobrevive.
3. **`cam+0x84` fora de {6,7}** → `0x7515a0` cai no ramo genérico
   (`base->vt[0x78]()` = `0x92b8d3`) em vez do ramo de jogador `0x7501fe`:
   a view é composta por `0x8500ca(parent=PCO_colocado, local=identidade)`,
   código do próprio jogo, a partir do PCO.

Medido (PC49/PC50, `PLEYE=700,500,700 PLAT=256,165,256`):

```
[hks] pronto: player=58e8b950 cam=58e8d974 PCO I=590a3934 B=590a37a0 local=59414790 key=000000ff
[hks] 1a aplicacao present=760 base+34=590a37a0 base+f4=59414790 base+14=513c4a0a 9c=000000ff 84=1
[hks] DUMP present=900 base+b0: 0.7071 0.3328 -0.6239 0 | 0 -0.8823 -0.4707 0 |
                               -0.7071 0.3328 -0.6239 0 | 700 500 700 1
[hks] DUMP cam+11c: (idem — o jogo copiou o produto para a view)
[camreal] ok 0 -> 1 (proj reconstruida pelo CAMZFAR; rv fov era 0.0000)
[camreal] present=900 CAMV2 rv=0x105ad690 ... ok=1
[camreal]        basis +3c=(0.7071 0.3328 -0.6239) +4c=(0 -0.8823 -0.4707)
                       +5c=(-0.7071 0.3328 -0.6239) +6c=(700 500 700)
```

**`ok=1` no RenderView do passe do mundo (`0x105ad690`)**: a view que o passe usa
é a composta pelo jogo a partir do PCO — sem `CAMSNAP`, sem `CAMGAME`, sem
matriz de câmera injetada.

### A correção do `ok` (com.c)

`ok` era medido **antes** do bloco `CAMZFAR` e caía para 0 porque o **fov do
RenderView do mundo é 0** (`rv+0x24 = 0`) → a projeção do jogo vira `inf`
(`proj[0]=inf`), mesmo com a view finita. Agora o `ok` é recomputado depois da
projeção reconstruída (mesmo fov/zn/aspect + `CAMZFAR`), com log
`[camreal] ok 0 -> 1 (...)`.

## 10. O que ainda NÃO fecha: `draws` cai de 66 para 8 com câmera válida

```
[census] present 760: draws=66 tris=66037      <- antes do hook (view ainda degenerada)
[census] present 800: draws=8  tris=5625       <- com a view do jogo valida
[census] present 900: draws=8  tris=5625
[scnlvl] present=900 camera = level union (background excluded)
         mn=(-23.27 -23.27 -5.2e-15) mx=(128 128 5.2e-15)
```

Isto **não é** o bug da câmera: é o **resíduo do t_7aeefe83**. Os 66 draws de
hoje só aparecem porque a view que o culling recebia era **degenerada/NaN** —
com uma view válida o culling do jogo descarta os chunks, cujos volumes de
mundo continuam os **locais 0..128** (o doc anterior: 32 draws com a MESMA bbox
0..128, 16 VBs distintos com coordenadas locais). Ou seja: **"66 draws" e
"câmera real" são gates acoplados**; fechar os dois exige o per-chunk transform
do terreno (PosUnpack/per-patch), que é o card seguinte.

## 11. Artefatos

* `PC50_frame_0900.png` — frame do gate com a view do JOGO (CAMREAL ok=1)
* `PC50_rt27_0900.png` — rt27 composto
* `logs/R_T_C987CA72_EXCERTOS.txt` — excertos dos logs PC43..PC50
* `src/pool_camwrite_probe.c`, `src/com.c`, `src/CHANGES.txt`
* `R_PC43.sh` .. `R_PC50.sh`
