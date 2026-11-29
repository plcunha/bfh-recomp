# t_5af57d9d — Camera::vt[0x18] → 0x750da2 → 0x850ef1: por que a pose fica default

Rodada desta sessão (binários `/tmp/bfh-cw1 .. /tmp/bfh-cw8`, topologia CP:
join ANTES da carga, `LOADCLK=1`, `FJSRV=350`, `FJAT=200`, `CLIT=420-430`,
`GLDUMP=700,800,900,1000,1100`). Sonda: `pool_camwrite_probe.c`
(knobs `CW`, `CW_CHAIN`, `CWMODE`, `CWTGT`, `CWDAP`, `CW_CAP`, `CW_EVERY`),
armada por `objcopy --redefine-sym` de 6 corpos (build_f3d.sh, card t_5af57d9d).

## 1. O escritor está no lift — e não é o que o card supunha

| endereço | o que é | evidência |
|---|---|---|
| 0x75163f | `FreeCamera::vt[0x18]` (setMode) | vtable `0xE20024` = `.?AVFreeCamera@world@hfe@dice@@` (RTTI: COL@vt-4 → TypeDescriptor+8), slot +0x18 |
| 0x750da2 | construtor da matriz do controlador; grava em `ctrl+0x2b0` **= camera+0x11c** e devolve esse ponteiro | CW: `out` do 750da2 = camera+0x11c |
| 0x850ef1 | monta a 4x4 (out, edx=vecB, [esp+4]=vecA, [esp+8]) | CW roda e devolve matriz finita (ver §4) |
| 0x478dfc | cópia de matriz (ecx=dest, arg=src) — no 0x7517d5 é **dest==src** | inócuo |
| 0x7515a0 | `FreeCamera::vt[0x10]` — **getter da view do passe do mundo** (ret=0x472dd3) | ver §3 |

`0x478dfc` em 0x7517d0 é cópia sobre si mesmo (`dest = ecx = camera+0x11c`,
`src = eax = ctrl+0x2b0 = camera+0x11c`). Ele nunca foi a origem do NaN.

## 2. Medido: o arg que chega é 9 — e 9 não tem case

`Player::tickCamera` = 0x6b3c0b (vtable `0xDF363C` = `.?AVPlayer@hfe@dice@@`)
chama, todo frame, `camera->vt[0x18]([player+0xac], 0, 0, 0)` em 0x6b3d4d.

```
[cw] 75163f #1  present=674 this=5690c8e4 arg=1 ret=0050f686   (attach, 4x)
[cw] 75163f #5  present=674 this=5690c8e4 arg=9 ret=006b3d4d
[cw] 75163f #200 present=869 this=5690c8e4 arg=9 ret=006b3d4d m84=1
...  (9 em TODO frame; m84=[camera+0x84] fica 1 para sempre)
```

O switch de 0x75163f só trata `arg-1==0` (1), `arg-6==0` (6) e `arg-7==0` (7);
9 cai no default 0x7517f1: **não escreve camera+0x11c**.

De onde vem o 9 (CADEIA MEDIDA, CW_CHAIN=1):

```
Player::vt[0x54] (0x6b5da0) -> objeto em [[player+0xa4]+4]
  = 0x5690c750 = objeto COMPLETO do FreeCamera (camera = esse +0x194)
find por tag (0x465d6f, tag lida de [0xe9982c]) devolve camera+8
  vt = 0xE1FC5C (2a vtable do MESMO FreeCamera)
  vt+0x1b8 = 0x752399 = "push 9 ; pop eax ; ret"   <-- constante 9
[player+0xac] = 9  (todo frame)
```

O caminho de "refresh" em 0x6b3d14 existe justamente para resolver o 9 e
resolve para o **id constante da própria classe (9)** — circular. Ou seja:
`[player+0xac]` é o "modo de câmera pedido" e neste cliente ele NUNCA sai de 9.

## 3. O passe do mundo chama vt[0x10] com dt != 0 → RECALCULA e pega o cache NaN

O site que o card apontou (0x472dd3/0x472ddc, `Matrix4::fromTransform`):

```
[cw] 7515a0 #2 present=655 this=5690bb44 arg=0.066667 ret=00472dd3 -> 5690bc60 m84=1
      view[0..2] = +nan +nan +nan +0     <-- resultado do passe do mundo
```

`0x7515a0(arg)`: com `arg==0` devolve o cache `camera+0x11c`; com `arg!=0`
recalcula. **m84 != 6**, então o caminho é 0x7515da:
`controller(=-0x194)->vt[0x78]` = `0x92b8d3` → devolve `ctrl+0xb0` → copiado
para `camera+0x11c` → `0x6cbe36(view, camera+0x13c, camera+0x1d0)`.

O cache do controlador é a fonte do NaN:

```
[cw] ctrl=5690b9b0 +14=713cca0a +34=00000000 +f4=011df070
[cw] ctrl.b0[0] =  +nan  +0.000000  +nan  +0.000000
[cw] ctrl.b0[1] =  +0.000000 +1.000000 +0.000000 +0.000000
[cw] ctrl.b0[2] =  -nan  +0.000000  +nan  +0.000000
[cw] ctrl.b0[3] =  +0.000000 +0.000000 +0.000000 +1.000000
```

`0x92b8d3` só recompõe (`sub_008500ca`) quando `[ctrl+0x14] == 0x80000`;
medido `0x713cca0a`/`0x7134ca0a` (não é o sentinela) → devolve o cache NaN.

## 4. A/B (o construtor do JOGO funciona; falta a entrada)

* `CWMODE=6` (reescreve arg 9→6 no call): **não muda nada**. O modo 6 exige um
  *alvo* (`arg2` ou `[camera+0x198]`); medido `lst34=0` e `tgt198=0`, então
  0x7516f1 não roda e cai em 0x7517d7, que devolve m84=1. PNG = b3293d9b.
* `CWTGT=1` (chama `FreeCamera::updateTarget` 0x758630 antes do update):
  `+198` continua 0 (a busca exige a lista em `camera+0x34`, que é 0). PNG igual.
* `CWMODE=7`: m84=7 e escreve matriz, mas o modo 7 copia `found->vt[0x418]`
  = **identidade**; frame muda (cecb218d) mas é um blob preto/azul, não mapa.
* `CWDAP=1` (chama o construtor do próprio jogo 0x750da2 com `ctrl=camera-0x194`,
  arg 0.0 — como o modo 6 faz):
  ```
  dap[0] = +1.000000  +0.000000  -0.000000  +0.000000
  dap[1] = +0.000000  +0.529999  +0.847998  +0.000000
  dap[2] = +0.000000  -0.847998  +0.529999  +0.000000
  dap[3] = +0.000000  +0.800000  -0.500000  +1.000000
  ```
  **Matriz VÁLIDA e finita** — mas com translação (0, 0.8, -0.5): é a pose de
  spawn do controlador, não uma posição no nível (mundo em y 113..162).
  E o passe do mundo nem a usa: vt[0x10](dt!=0) reescreve +0x11c a partir de
  `ctrl+0xb0` no mesmo frame.

## 5. Conclusão (o que exatamente falta)

1. O escritor **está** no lift: `0x750da2`/`0x850ef1` produzem matriz finita;
   `0x478dfc` em 0x7517d0 é auto-cópia.
2. O NaN que o passe do mundo consome vem de **`controller+0xb0`** (cache da
   view do controlador do FreeCamera), devolvido por `0x92b8d3` (vt[0x78]) e
   copiado para `camera+0x11c` por **`0x7515a0` chamado com dt≠0 em 0x472dd3**.
3. A causa do "pose default":
   * `Player::tickCamera` passa **9** (id constante da própria classe, via o
     stub `0x752399`), que `FreeCamera::vt[0x18]` não trata → o update nunca roda;
   * o modo 6 (único que chama o construtor de matriz) exige **alvo de visão**:
     `camera+0x34` (lista de alvos) = 0 e `camera+0x198` = 0;
   * a pose do controlador é a de **spawn (0, 0.8, -0.5)**: nenhum código escreve
     `ctrl+0x2f0/0x300/0x310` fora do construtor (0x751bb5).
4. Falta, portanto, **o vínculo câmera↔dono/alvo do mundo** (quem instala a lista
   em `camera+0x34` e move a pose do controlador para a posição do jogador no
   nível). Num cliente com join forçado esse vínculo é feito pelo *spawn do
   soldado* (lado servidor) — nada no lift do exe pode inventá-lo sem sintetizar
   matriz, o que o card proíbe.

Gate desta rodada: **NÃO passa** (`b3293d9b`, 303 cores; nenhuma variante
produziu mapa). 0 crash em todas as rodadas, 10 host faults, draws=66 /
tris=66037 sustentados (census em CW7/CW8).

## Arquivos

* `pool_camwrite_probe.c` — sonda (wrappers + RTTI + knobs)
* `CW1_modes.txt`, `CW3_chain.txt` — modos e cadeia do 9
* `CW5_mode7.txt`, `CW6_tgt.txt`, `CW7_cwdap.txt` — A/B
* `CW8_view_7515a0.txt` — o passe do mundo e o cache do controlador
* `CW8_campose.txt`, `CW8_census.txt`
* `frames/` — CW3 baseline (b3293d9b), CW5 mode7 (cecb218d), CW7 cwdap
