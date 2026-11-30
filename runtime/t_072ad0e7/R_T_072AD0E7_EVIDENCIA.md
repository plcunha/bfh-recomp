# t_072ad0e7 — provedor de spawn do Backend: o PCO do jogador local COLOCADO

Continuação de `t_08703d44` (câmera) e `t_94032453` (portões do spawn). Regra do
card mantida: **nenhuma matriz de câmera injetada** (CAMCOPY/CAMV2 OFF).

Sonda: `pool_camwrite_probe.c` (knobs novos `SPW`, `SPREG`, `SPCID`, `PLACE`,
`PCOBASE`, `PLEYE/PLAT/PLUP`, `PLMTX`, `PLTRY`, `PLFIX`). Builds `/tmp/bfh-pc1..pc6`.
Rodadas `PC1..PC6`: `R_LR.sh` → `R_CAMRUN.sh` → `R_T7A97AC19_pair.sh`,
`FJSRV=350`, `LOADCLK=1`, `FORCEJOIN_SRV2=0`, `CLIT=540`, `LRAT=690`.

---

## 0. TL;DR medido

1. **O terceiro portão do spawn foi fechado por emulação do lado servidor.**
   `GameServer::vt[0x20]` (0x4e3d86) morre em `0x4e3ea4` porque
   `ClientInterface.vt[0x18]` (0x66f1f5) lê `[+0x38] == -1` e devolve NULL.
   A sonda monta o **SpawnInfo com o ctor do próprio jogo (0x69ead3)** e chama
   **`Player::applySpawnData` (0x6b4751)** — o mesmo efeito do backend:
   ```
   [sp] applySpawnData(0x6b4751) -> 00000001 | +164 ffffffff->0000002a +60=00000001
   ```
   (`vt[0x104]` = setter 0x6b7179 grava **player+0x164**; `vt[0x1cc]` = 0x6c4a2e
   grava **player+0x60** — o card tinha +0x198; corrigido abaixo.)
2. **`player+0x198` é escrito por `Player::vt[0x3e8]` (0x6b484e)**, não pelo
   applySpawnData. Chamado com o id: `[sp] Player::vt[0x3e8](42) -> +198=0000002a`.
   `Player::getControlObject` (0x6b4827) continua **0** (ver §4).
3. **O jogador local é registrável no PlayerManager.** `PM.vt[0x10]`
   (0x4f5bc8) insere no mapa `+0x54` com chave `player->vt[0x60]()` =
   `[player+0x140]` (0xff nesta sessão). Medido:
   ```
   [sp] PM.vt[0x10](player) -> 58e85fc0
   [sp]   PM.vt[0x20](000000ff) -> 58e85fc0 vt=00df363c  (Player)
   ```
   Antes do registro, `PM.vt[0x20](i)` para i em 0..63 nunca devolvia o jogador
   (`t_08703d44` B3 = -1). Ou seja: **o registro do jogador no PM é uma peça
   real do spawn do servidor e agora existe.**
4. **Os PCO existem (7–40 interfaces `vt 0xe06254`), mas NENHUM está colocado**:
   `vt[0x78]` = 0x6c826f devolve `this+0x68` = **matriz toda zero** em todos.
5. **A câmera do mundo lê a pose por DOIS caminhos** e ambos dependem de vínculo
   de entidade, não da matriz da câmera:
   - `0x7515a0` modo 6 com `camera+0x9c == -1` → `0x750da2` (compõe de
     `base+0xb0`, que é `parent(vt[0x78]) * local(+0xf4)` via 0x8500ca);
   - `0x7515a0` modo 6 com `camera+0x9c != -1` → **`0x7501fe(base+0x230)`**, que
     resolve `PM.vt[0x20](id)` → Player → `vt[0x54]()` → `0x465d6f` → nó da
     câmera → `vt[0xf0]/vt[0xf4]` (basis). Com o Player registrado, 0x7501fe
     **passa a resolver o jogador** (antes retornava 0), mas a basis sai NaN
     porque o nó da câmera ainda carrega `camera+0x11c` NaN (§4).
6. **Classe do PCO**: o ctor `0x6ff2c6` grava `[esi]=0xe06444`,
   `[esi+0xa8]=0xe06428`, `[esi+0x194]=0xe06254`, `[esi+0x198]=0xe06224`.
   O hit da varredura (dword `0xe06254`) é a **interface em obj+0x194**; a base é
   `hit-0x194`. `vt[0x78]` da interface = `this+0x68` (cache); `vt[0x78]` da base
   = **0x92b8d3** (a MESMA composição parent*local da câmera). Por isso escrever
   a matriz no PCO exige escrever **`base+0xb0`** (cache composto) com o bit
   `0x80000` de `base+0x14` limpo, ou `base+0xf4` (local) + parent.
7. **`camera+0xf4` (matriz LOCAL do FreeCamera) nasce com lixo de alocação**
   (`2.9e-38`, `2.2e+15`) nesta topologia; sem `PLFIX` (identidade) o produto
   `parent*local` vira `inf`. O ctor 0x751bb5 não toca `+0xf4` (medido).

---

## 1. Cadeia medida do spawn (para não reabrir)

```
0x4e59c7  GameServer.vt[0x20] = 0x4e3d86 (chamado pelo jogo, nome "POCHero")
0x4e3dac  entidade = Player (0x4e36fd)
0x4e3e46  ClassManager[0x11df160].vt[0x48]("Backend")   -> classe   OK
0x4e3e8e  classe.vt[0x20]()                            -> provedor OK
0x4e3ea4  provedor.vt[0x18]() = ClientInterface 0x66f1f5 -> NULL     <- portão 3
0x4e3f56  entidade.vt[0x520] = Player::applySpawnData 0x6b4751
```

`ClientInterface` (vt 0xdd3c1c) mantém o vetor de clientes em `+0x2c/+0x30` e o
índice em `+0x38`; `vt[0x18]` devolve `vetor[+0x38]` e `vt[0x1c]` é o indexador
(0x66f493). No cliente o vetor nasce vazio e `+0x38 = -1` → NULL.

## 2. Emulação do Backend (implementada, medida)

```c
si = scratch; bfh_gcall(c, 0x69ead3, si, 0, 0);   /* SpawnInfo ctor do jogo */
MR32(si+0x34) = pco_id;  MR32(si+0x38) = soldier_id;
bfh_gcall(c, 0x6b4751, player, &si, 1);           /* applySpawnData */
```

Efeito medido (PC2..PC6, todas as rodadas):
```
[sp] SpawnInfo @05fee5a0 vt=00dea0a8 (ctor 0x69ead3)
[sp] applySpawnData(0x6b4751) -> 00000001 | +164 ffffffff->0000002a +60=00000001
[sp] Player::vt[0x3e8](42) -> 0000002a | +198=0000002a
[sp] getControlObject(0x6b4827) -> 00000000
```
Layout do SpawnInfo confirmado no desmontador (`0x4e3d86`): `+0x08/+0x0c`
(vt[0x10]), `+0x10` (vt[0xc]), `+0x34` (vt[0x108]→player+0x164), `+0x38`
(vt[0x10c]→player+0x60), `+0x3c..0x44` (vt[0xd4]), `+0x48..0x50` (vt[0xe0]),
`+0x54` (byte). `applySpawnData` também chama `vt[0x340]`, `vt[0x378]`,
`vt[0x5b8]`, `vt[0x490]` — todos setters simples (medidos, sem deref perigoso).

## 3. PCO: inventário e classe

Varredura ampliada (3 janelas, o heap muda de base por ASLR — medido player em
`0x5691..` e `0x58e8..`):
```
[lr] B: 40 objetos com vt 0xe06254      (PC2: 40, PC3: 7, PC5: 7, PC6: ...)
obj[0]=2df80b04 vt=00e06254 vt2=00e06224 ref=00000001
  vt78(006c826f)=<hit>+0x68 FINITO: 0 0 0 0 0 0 0 0 0 0 0 0   <- NÃO colocado
```
Ctor do PCO `0x6ff2c6`: `[esi]=0xe06444`, `[esi+0xa8]=0xe06428`,
`[esi+0x194]=0xe06254`, `[esi+0x198]=0xe06224`.

**Correção medida em PC6**: a varredura por `dword == 0xe06254` **não** garante
`base = hit-0x194` com vtable 0xe06444 — o mesmo dword aparece como interface
embutida em outras classes (PC6 obj[0]=`2b9576d4`, e `hit-0x194`=`2b957540` tem
vt **0xe9d934**, não 0xe06444). Para achar a base PCO de verdade é preciso
`cw_get(hit-0x194) == 0xe06444` (ou `vt[0x78]==0x92b8d3`); sem esse teste a
colocação escreve no campo errado.

| sub-objeto | vtable | vt[0x18] | vt[0x78] | vt[0x60] |
|---|---|---|---|---|
| base | 0xe06444 | refcount 0x92b2a7 | **0x92b8d3 (compõe)** | 0x92b898 |
| interface +0x194 | 0xe06254 | **bool 0x6fb9bc** | **this+0x68 (cache)** | 0x6fc94c |
| interface +0x198 | 0xe06224 | 0x6c8249 | 0x6fb145 | 0x6f9e9f |

Consequência dura: `setMode(6)` (0x75163f) faz `alvo.vt[0x18](&handle)` para
instalar `camera+0x198`; a interface 0xe06254 devolve **bool**, então o alvo
correto do setMode é a **BASE (0xe06444)**, cujo vt[0x18] é refcount de verdade.
(Por isso as rodadas PC3/PC4 com alvo=interface deram `camera+0x198=0`.)

**PCOWORLD (PC7–PC9): a cadeia que faz a câmera seguir o PCO pelo caminho do
jogo.** Interface `I = hit`, base `B = hit-0x194` (com `[B] == 0xe06444`):

1. matriz de mundo em `I+0x68` (é o que `I.vt[0x78]=0x6c826f` devolve);
2. `B.parent (+0x34) = I`, `B+0x14 |= 0x80000`, e **`B+0xf4 = ponteiro` para uma
   matriz LOCAL identidade** (ver abaixo);
3. câmera: `cam+0x34 = B`, `cam+0x19c = 1`, `updateTarget` (0x758630) e
   `setMode(6, B, 0, 1)` (0x75163f).

Medido em PC8/PC9:
```
[pw] B.vt78 -> 0.7071 -0.4058 -0.5791 0 / 0 -0.8189 0.5739 0 / -0.7071 -0.4058 -0.5791 0 / 700 -600 700 1
[pw] cam+34=5923d8a0 cam+198=5923dd50 cam+84=6
[pw] cam+11c: 0.7071 0 -0.7071 0 / 0.3665 0.8552 0.3665 0 / 0.6047 -0.5183 0.6047 0 / -35.58 30.57 -35.58 1
```

Ou seja: **`camera+0x34 != 0` e `camera+0x198 != 0` (handle refcountado do
jogo)**, `controller+0xb0` finito e `camera+0x11c` **FINITA** (saiu do NaN) —
três linhas do gate fechadas sem nenhuma matriz de câmera injetada.

**Descoberta-chave: `base+0xf4` é um PONTEIRO para a matriz local**
(`0x92b8d3`/`0x92b898` fazem `push DWORD PTR [esi+0xf4]`). Ele nasce com lixo
(`2.9e-38`, `2.2e15`) nesta topologia, então `parent*local` virava NaN/inf.
Apontando `+0xf4` para uma identidade em scratch, a composição devolve **a
matriz de mundo exata** (linha `[pw] L0 B.vt78` acima). O `PLFIX` antigo que
escrevia floats no slot estava errado e foi substituído.

**Segunda descoberta**: `setMode(6)` copia `base.vt[0x78] + 0x20` para
`camera+0x15c` (ctrl+0x2f0), que `0x750da2` trata como a POSIÇÃO da câmera.
Então a translação da matriz de mundo precisa estar em **+0x20** (layouts 4..7),
não em +0x30. Com layouts 0..3 a view saía com translação ~0 (draws=4).

**Terceira descoberta (PC11/PC12)**: com olho `E` em +0x20, a translação da view
sai **`-E/20`** (há um fator ~0.05 na composição de `0x750da2`); usando
`byte/olho x20` a view sai exatamente `-E`:
```
[pw] cam+11c: 0.7071 0 -0.7071 0 / 0.3665 0.8552 0.3665 0 / 0.6047 -0.5183 0.6047 0 / -699.4 599.5 -699.4 1
```
E a ROTAÇÃO da view é sempre `zaxis = normalize(E)` — isto é, a câmera olha para
a **origem** (o ponto-alvo fica em `camera+0x16c`/ctrl+0x300, que o ctor deixa 0
e o `setMode` não escreve). Por isso `draws` cai para 4/2: a câmera está em `(700,
-600, 700)` olhando para fora do mapa. Para enquadrar o terreno com esse alvo
fixo na origem, o olho tem de estar na direção oposta ao mapa (ex.: `E=(-8000,
12000,-8000)` → view em `(-400,600,-400)` olhando para a origem, onde o mapa tem
seu canto em `(0,114,0)`).


## 4. O que ainda falta (medido, não suposto)

`Player::getControlObject` (0x6b4827) = `vt[0x54]()` (0x6b5da0 → objeto de
`player+0xa4`) → `0x4f8518` percorre a cadeia `+0x34` procurando um nó com
`+0x44 != 0` → `vt[0x174]`. Medido: **0**. O nó da câmera existe
(`0x465d6f` acha `vt 0xe1fc5c`), mas nenhum nó tem `+0x44` (o vínculo
"possess" do PCO). Esse é o elo que o evento de spawn do servidor criaria ao
aplicar o PCO ao jogador — e ele ainda não existe.

E a basis de `0x7501fe` sai NaN porque o nó da câmera lê `camera+0x11c`, que só
é preenchido por `0x750da2`/`0x7501fe` — circular enquanto não houver posse.

## 5. Gate (medido)

| critério | medido | ok? |
|---|---|---|
| `player+0x198 != 0xffffffff` | `0x0000002a` (PC2..PC6) | **SIM** |
| `Player::getControlObject != 0` | `0` | **NÃO** |
| `camera+0x34 != 0` / `camera+0x198 != 0` | `5923d8a0` / `5923dd50` (PC8/PC9) | **SIM** |
| `controller+0xb0` finito | `0.7071 -0.4058 -0.5791 0` (PC8/PC9) | **SIM** |
| `camera+0x11c` finita não-degenerada | finita em PC8/PC9 (sem NaN); translação errada → draws=4 | **PARCIAL** |
| PNG 402+ terreno/céu | 303 cores (PC3/PC4) / 135 cores escuras (PC13/PC14); sem terreno | **NÃO** |
| draws≈66 / tris 66037 | 66 / 66037 sustentado (present 680–780) | **SIM** |
| 0 crash / faults < 5000 | rc=124 (timeout), 11 host faults (PC6) | **SIM** |
| CAMCOPY/CAMV2 OFF | nenhum knob ligado | **SIM** |

## 6. Ferramentas

* Sonda: `pool_camwrite_probe.c.t_072ad0e7` (knobs `SPW SPWID SPWSLD SPREG SPCID
  CAMPATH1FE PLACE PCOBASE PLEYE PLAT PLUP PLMTX PLTRY PLFIX`, além dos `LR*`).
* Rodada: `R_PC6.sh` (base `R_LR.sh`).
* Binários: `/tmp/bfh-pc1 … /tmp/bfh-pc6`.

## 7. PC13/PC14 — tentativa de enquadrar o terreno com o alvo fixo na origem

Com o alvo fixo em `(0,0,0)`, a view é um lookAt para a origem. Tentativas:
`E=(-8000,12000,-8000)` e `E=(-10240,6400,-10240)` (olho x20). Medido:

```
[pw] L4 cam+11c: -0.7071 0 0.7071 0 / -0.001176 1 -0.001176 0 / -0.7071 -0.001663 -0.7071 0 / 512.6 0.8 512.6 1
```

A translação acompanha `-E/20` mas o eixo Y entra como direção, não como posição
— o consumidor de `ctrl+0x300` (alvo) e a montagem de eixos de `0x750da2` não
foram fechados. `draws=2`, PNG 135 cores `(30,31,33)`: ainda **não** é terreno.
Para enquadrar o mapa é preciso escrever o ALVO (`camera+0x16c`/ctrl+0x300, que o
ctor deixa 0) ou completar a cadeia de eixos do controlador — não a matriz da
câmera (proibido pelo card).
