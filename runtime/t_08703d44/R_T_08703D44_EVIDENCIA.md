# t_08703d44 — câmera: PCO do jogador local via o caminho existente da FreeCamera

Topologia das rodadas: `R_LR.sh` → `R_CAMRUN.sh` → `R_T7A97AC19_pair.sh`
(join antes da carga, `LOADCLK=1`, `FJSRV=350`, `LRAT` = present do disparo).
Sonda: `pool_camwrite_probe.c` (knob `LR`), ligada no MESMO símbolo que o jogo
usa (`sub_006b3c0b` = `Player::tickCamera`), sem knob de injeção de matriz
(`CAMCOPY`/`CAMV2` OFF em todas as rodadas).

## 0. TL;DR medido

1. **O jogador local desta sessão não tem PCO nem entidade de soldado.**
   `Player::getControlObject` (0x6b4827) devolve 0; `player+0x198` (o id que
   `Player::applySpawnData` grava por `vt[0x104]`) é 0; `player+0x164`=0xffffffff;
   `player+0x140`=0x000000ff (não é ponteiro); nenhum dos 34 objetos
   `PlayerControlObject` (vt 0xe06254) tem vínculo com o `Player` em nenhuma
   direção (varredura de 0x400/0x800 bytes).
2. **O acessor que o próprio jogo usa para achar o "PCO" do jogador** —
   `0x91cb47(player->vt[0x54]())`, o mesmo de `0x7501fe`/`0x4882de` — devolve o
   **próprio objeto `FreeCamera`** (base = `camera - 0x194`, vt 0xe1fe6c, e o bit
   0x1000000 de `+0x14` está setado). Ou seja: a câmera do jogador local está
   ligada ao Player, e **não existe PCO atrás dela**.
3. **A causa do NaN foi medida e não é a matriz**: `controller+0xb0` (a matriz do
   próprio `FreeCamera`, que `vt[0x78]`=0x92b8d3 devolve) é composta a partir de
   `[base+0x34]` (parent) + escala `[base+0xf4]`, **só quando o bit 0x80000 de
   `[base+0x14]` está setado**. Como `camera+0x34` (o parent) nunca é escrito em
   nenhum ponto do `.text` alcançável, `+0xb0` fica com o lixo de alocação
   (`7fffff58` = NaN) e contamina `camera+0x11c`.
4. Com um objeto real como parent + o bit de sujeira, o **jogo compõe** `+0xb0`
   finito (`0 0 0 0 … 1`) e `setMode(6, alvo)` grava `camera+0x84=6`,
   `camera+0x198` (handle refcontado) e `camera+0x34`; a view do passe do mundo
   fica **finita** (`1 0 -0 0 / 0 0.06238 0.9981 0 / 0 -0.9981 0.06238 0 /
   0 0.8 -0.05 1`). **Zero matriz injetada.**
5. O que falta para o PNG: os 34 PCO não têm **transform de mundo** (o
   `vt[0x78]` deles devolve matriz toda zero — não são entidades colocadas) e,
   no modo cliente, `Object.create` não roda (`v_arg1 == host`), então não há
   entidade colocada nenhuma. A câmera fica na origem → o passe do mundo colapsa
   (draws 66 → 4, rt 65 → 2). **É exatamente o que a opção (1) — provedor de
   spawn do Backend — forneceria.**

## 1. Critério de identificação do PCO local (medido, não fabricado)

Sonda `LR`, disparo em `present ≈ 660-700` (nível carregado, `draws=66`),
`this` = `Player` (o símbolo `0x6b3c0b` é o tick dele).

```
[lr] == LRSET present=700 player=56915b40 vt=00df363c vt1e8=006b946a
[lr]   player: +ac=9 +140=000000ff +164=ffffffff +198=00000000 +14c=1 +148=1
[lr]   camera=56917b64 vt=00e20024 | +34=00000000 +198=00000000 +19c=00000000 +84=00000001
[lr]   A: vt54=006b5da0 p1=569179d0 found=56917b6c vt=00e1fc5c vt1b8=00752399 state=9
[lr]   A2: Player::getControlObject(0x6b4827) -> 00000000 vt=00000000
[lr]   B: 34 objetos com vt 0xe06254 (=PlayerControlObject)
[lr]    obj[0]=2b978914 vt=00e06254 vt2=00e06224 ref=00000001 p0x0c=1fae3f20 | p->player=0(+0) player->p=0(+0)
[lr]      vt78(006c826f)=2b97892c flags=00000000 parent=2b978fc8 FINITO: 0 0 0 0 0 0 0 0 0 0 0 0
[lr]   B2: 0x91cb47(player->vt[0x54]()) = 569179d0 vt=00e1fe6c +14=7134ca0a bit1000000=1
[lr]       vt[0x78]=0092b8d3 vt[0x90]=0092b69e mat->56917a80: nan 0 nan 0 0 1 0 0 -nan 0 nan 0 vt90=256
[lr]   B3: PlayerManager.vt[0x20] -> indice do jogador local = -1
```

Leitura:

* `player->vt[0x54]()` (0x6b5da0) devolve a **base da `FreeCamera`**
  (`camera = base + 0x194`, exato).
* `0x465d6f(base)` = `base+0x19c` = a interface `0xe1fc5c` da própria câmera;
  `vt[0x1b8]` = `0x752399` (stub) → **9**. Por isso `player+0xac` é sempre 9 e
  `Player::tickCamera` nunca escolhe o modo 6 que monta a matriz.
* `Player::getControlObject` (0x6b4827: `vt[0x54]()` → `0x4f8518` (cadeia
  `+0x34`, devolve o nó com `+0x44 != 0`) → `vt[0x174]()`) = **0**.
* Os 34 objetos com vt `0xe06254` são PCO reais da classe
  (`[obj]=0xe06254`, `[obj+4]=0xe06224`, `[obj+8]` = refcount, `[obj+0xc]` =
  ponteiro), mas **nenhum** guarda o `Player` e o `Player` não guarda nenhum
  deles; e o `vt[0x78]` deles (0x6c826f) devolve **matriz toda zero** — são
  objetos sem posição no mundo (não são as entidades colocadas do nível).
* `PlayerManager.vt[0x20](i)` para i em 0..63 **nunca** devolve o jogador local
  → `camera_base+0x230` (o índice que `0x7501fe` consome no modo 6) não pode ser
  preenchido por essa via.

**Conclusão do item 1 do card**: o PCO do jogador local **não existe** nesta
sessão; identificá-lo exigiria fabricar objeto. O critério medido é o acima.

## 2. Instalação pelo caminho existente (sem matriz sintética)

`LR` (sem `LRNOWRITE`), disparo em `present=700`:

```
[lr]   parent(cam_base+0x34)=2b978914 flags 5134ca0a -> 513c4a0a
[lr]   0x92b8d3 getTransform(base) -> 56917a80: 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1
[lr]   0x758630 updateTarget -> 0000948b +198=00000000
[lr]   0x75163f setMode(6,pco,0,1) -> 00000001 +84=6 +198=56917d90
[lr]   depois: cam+34=569179d0 cam+198=56917d90 cam+84=6 ctrl+b0: 0 0 0 0
[lr]   cam+11c: 1 0 -0 0 0 0.06238 0.9981 0 0 -0.9981 0.06238 0 0 0.8 -0.05 1
```

Gate de estado da câmera:

| item | antes | depois | origem |
|---|---|---|---|
| `camera+0x34` | 0 | `0x569179d0` | campo de alvo do FreeCamera (ponteiro real medido) |
| `camera+0x198` | 0 | `0x56917d90` | gravado por `0x75163f` modo 6 (refcount via 0x4a4436) |
| `controller+0xb0` | `7fffff58` (NaN) | `0 0 0 0` (finito) | composto pelo **jogo** em `0x92b8d3` |
| `camera+0x11c` | `nan nan nan …` | matriz finita acima | `0x750da2`/`0x478dfc`, sem nenhuma matriz nossa |

Nenhuma matriz foi escrita pela sonda: as únicas escritas são
`cam_base+0x34` (ponteiro), o bit de sujeira `0x80000` em `cam_base+0x14`, e as
chamadas aos métodos do jogo `0x92b8d3`, `0x758630` e `0x75163f`.

## 3. Por que o PNG ainda não é terreno

A/B medido — o colapso do passe do mundo **não vem do `setMode`**:

```
LR1  sem instalação nenhuma ................ present 700-1060 draws=66 rt=65 tris=66037  (view NaN)
LR6  parent + setMode(6)     (LRAT=665) .... present 680+      draws=4  rt=2  tris=505
LR7  parent + setMode(6)     (LRAT=700) .... present 680+      draws=4  rt=2  tris=505
LR8  SÓ a matriz do controlador (LRNOINST=1,
     cam+0x34 restaurado a 0, nenhum setMode)
                             ................ present 700 draws=66 (antes do disparo)
                                             present 720+      draws=2  rt=1  tris=501
```

LR8 prova: basta `controller+0xb0` deixar de ser NaN e virar a matriz degenerada
do parent (transform zero) para o culling do mundo rejeitar tudo. O `setMode` e o
alvo não têm culpa — o problema é **não existir entidade colocada** (transform de
mundo) para a câmera seguir.

```
[lr]   parent(cam_base+0x34)=2b925e74 flags 5134ca0a -> 513c4a0a
[lr]   0x92b8d3 getTransform(base) -> 56911550: 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1
[lr]   restore: cam_base+0x34=0 flags=5134ca0a +b0: 0 0 0 0
[lr]   LRNOINST: sem setMode/alvo (so' a matriz do controlador)
```

Um `+0xb0` zero produz view de escala zero → tudo é rejeitado. Com NaN (estado
original) o renderer desenha os 66 draws, mas com uma view inválida (PNG de 303
cores, gradado azul-acinzentado, sem terreno reconhecível).


## 4. O que falta (e o que fazer)

Falta **uma entidade real colocada no mundo** para ser alvo/parent da câmera.
No modo cliente não há nenhuma: `Object.create` está dentro de
`if v_arg1 == host` (`.con`), e o spawn do soldado/PCO do jogador morre no
terceiro portão do Backend (`ClassManager.vt[0x48]("Backend")->vt[0x20]()->
vt[0x18]()` = NULL, medido em t_94032453).

Ou seja: **opção (1)** — implementar o provedor de spawn do Backend. Assim que o
PCO do jogador existir e estiver colocado (transform real, de spawn point), a
mecânica medida aqui (parent + bit 0x80000 + `setMode(6)`) entrega a view finita
sem nenhuma matriz sintética, e o `draws=66` se mantém.

## 5. Ferramentas

* Sonda: `pool_camwrite_probe.c`, knob `LR` (`LRAT`, `LRCAP`, `LRNOWRITE`,
  `LRNOINST`, `LRNORESTORE`, `LRTGT`, `LRPMODE`, `LRMODE`, `LRWIN2_HI`).
* Rodada: `runtime/t_08703d44/R_LR.sh` (→ `R_CAMRUN.sh` → `R_T7A97AC19_pair.sh`).
* Binários: `/tmp/bfh-lr1` … `/tmp/bfh-lr7`.
