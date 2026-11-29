# t_69ad9b7b — a pose da câmera: quem calcula a matriz, e por que ela é NaN

Binários de gate: `/tmp/bfh-cp1` (só medidas), `/tmp/bfh-cp3` (medidas + fonte da
matriz), `/tmp/bfh-cp4` (o mesmo + `CAMV2`/`CAMCOPY`). Sondas novas:
`pool_campose_probe.c` + extensão `CPBT` em `pool_render_probe.c`; knobs
`CAMV2`/`CAMCOPY`/`CAMCOPYAT` em `com.c`.
Rodadas: **CP1A** (`/tmp/CP1A_client.log`), **CP2A** (`/tmp/CP2A_client.log`),
**CP3A** (`/tmp/CP3A_client.log`). Wrapper: `R_CP.sh`. Um writer por arquivo.

---

## 0. Resultado em uma linha

A view do passe do mundo **não é ausente nem identidade**: ela é calculada **todo
frame** por `f_00472c98` (`0x472e0f`) **a partir da câmera do jogador local** —
`PM[0x11fd0b4]->vt[0x30]()` (getLocalPlayer) → `player->vt[0x1e8](0)` (0x6b946a) →
objeto câmera `0x560765e4` (vt `0xe20024`) → `camera->vt[0x10](t)` (0x7515a0)
devolve **`camera+0x11c`** → `Matrix4::fromTransform` (0x473d18) → setter
`RenderView[0x105ad690]->vt[0x60]`. A matriz que chega ao setter tem as **3 linhas
de rotação NaN** e translação (0,0,0); a 4ª linha é (0,0,0,1). Ou seja: **o
cálculo existe e roda; o dado de entrada da câmera é que está NaN**
(`camera+0x11c` = `0x56076700`).

O outro RenderView (`0x10a3c650`, o de viewport 800×600) recebe basis de
`0x9cf02e` com uma matriz **constante de pilha** — não é pose de jogador.

---

## 1. Quem escreve a basis, medido (CPBT)

`[cpbt]` despeja `ret` (call site), `this`, o argumento e a cadeia de EBP. Em
CP1A/CP2A os escritores de `+0x3c` são:

| this | ret (call site) | quando | matriz de origem |
|---|---|---|---|
| `0x105ad690` (**o do mundo**) | `0x7004e876` (RendDX9 `sub_70047846+0x7030`) | present 0 | identidade com translação (0,+100,0) — **default** |
| `0x10904650` | `0x700529e5` (`sub_70047846+0xb19f`) | present 0 | cópia de `0x105ad6cc` (= `0x105ad690+0x3c`) |
| `0x1bb97840` | `0x7007c41d` (`sub_70079e8c+0x2591`) | 1×/present | identidade (4ª linha (0,0,0,1)) |
| **`0x10a3c650`** | **`0x009cf02e`** | **1×/present ≥ 351** | **constante de pilha 0x05feea3c** |
| **`0x105ad690`** | **`0x00472e12`** | **1×/present ≥ 351** | **`0x05feed20` = NaN** |

Linhas literais:

```
[cpbt] set +0x3c #1 this=0x10a3c650 ret=0x009cf02e src=0x05feea3c present=351
[cpbt]   arg[0] =  +1.000000 +0.000000 +0.000000 +0.000000
[cpbt]   arg[1] =  +0.000000 -1.000000 -0.000000 +0.000000
[cpbt]   arg[2] =  +0.000000 +0.000000 -1.000000 +0.000000
[cpbt]   arg[3] =  +0.000000 +0.000000 +0.020000 +1.000000
[cpbt] set +0x3c #3 this=0x105ad690 ret=0x00472e12 src=0x05feed20 present=352
[cpbt]   arg[0] = +nan +nan +nan +0.000000
[cpbt]   arg[1] = +nan +nan +nan +0.000000
[cpbt]   arg[2] = +nan +nan +nan +0.000000
[cpbt]   arg[3] = +0.000000 +0.000000 +0.000000 +1.000000
```

## 2. O `0x9cf02e` (item 1 do card): quem calcula e quem chama

`0x9cf02e` é o *return address* do `call [eax+0x60]` dentro de
`sub_009cefde` (shard_0063). Corpo liftado (`gen-exe-C/fn_009c8000.c`
`f_009cefde`, e a versão all2 em `shard_0063.c`):

```
0x9cefea  call 0x469c37(&local4x4)         ; ctor/identidade
0x9ceffc  call 0x850216(&local4x4, [0xdcae18])   ; rotação por um ângulo constante
0x9cf006  ecx = [esi+0x6e0]                ; <- o RenderView
0x9cf020  local[3][2] += qword [0xec3b90]  ; translação += constante
0x9cf02b  call [eax+0x60]                  ; = RenderView::setBasisVec (+0x3c)
```

Medido (CPDEF, wrapper por `objcopy --redefine-sym`):

```
[cp] sub_009cefde #1 this=0x10a3bc90 ret=0x009ce78d [this+0x6e0]=rv 0x10a3c650  (present=351)
```

- `this` = `0x10a3bc90` (objeto com vt `0x00ec3c4c`), `[this+0x6e0]` = o RenderView
  `0x10a3c650`. Chamador: `0x9ce78d` dentro de `f_009ce773`, que é o slot
  **vt `0xec3c4c + 0xa8`** desse objeto (`[ter9] 1a entrada de 9cd7a7:
  this=0x10a3bc90 vt=0x00ec3c4c alvo[0xa8]=0x009ce773`).
- A matriz não vem de nenhum jogador: é um 4×4 montado **na pilha** por duas
  funções com constantes (`0xdcae18`, `0xec3b90`) — resultado: identidade com
  eixo Z invertido e olho (0,0,-0.02). É o "default" da câmera.

## 3. Onde morre a câmera do jogador (item 2 do card): `camera+0x11c` é NaN

O caminho que calcula a view **do passe do mundo** está inteiro em
`f_00472c98` (lift `fn_00470000.c`):

```
0x472d78  ecx = PlayerManager[0x11fd0b4]
0x472d80  eax = PM->vt[0x30]()              ; 0x4f528c = getLocalPlayer()
0x472d85  je 0x472e12                       ; se 0, não há câmera
0x472d9e  eax = player->vt[0x1e8](0)        ; 0x6b946a = getCameraTransform-or-object
0x472da6  je 0x472e12
0x472db9  eax = player->vt[0x1e8](0)
0x472dc2  edx = [eax]
0x472dd0  call [edx+0x10]                   ; 0x7515a0 = Camera::getTransform(t)
0x472dd3  push eax
0x472dd7  call 0x473d18                     ; Matrix4::fromTransform(&m, transform)
0x472e0f  call [edx+0x60]                   ; WRITE na RenderView 0x105ad690
```

Medido com wrapper em `0x473d18` e em `0x6b946a` (CPSRC=1, CP2A):

```
[cp]   -> camera=0x560765e4 vt=0x00e20024 present=351
[cp]   cam[+00..+4c] = 00e20024 00e1fe30 00e1fc5c 00000001 00000000 00000000 00000000 00000000
                       00000000 56076840 00000000 00000000 56076870 00000000 ...
[cp] Matrix4::fromTransform #5574 out=0x05feed20 transform=0x56076700 ret=0x00472ddc present=351
[cp]   tr[0] =        +nan        +nan        +nan   +0.000000
[cp]   tr[1] =        +nan        +nan        +nan   +0.000000
[cp]   tr[2] =        +nan        +nan        +nan   +0.000000
[cp]   tr[3] =   +0.000000   +0.000000   +0.000000   +1.000000
```

`0x56076700` = `camera + 0x11c` — exatamente o `lea eax,[esi+0x11c]` de
`f_007515a0` (`Camera::getTransform`, vt+0x10 do vt `0xe20024`). Isto é: **a
matriz da câmera (rotação) está NaN**; o passe do mundo a copia fielmente para a
RenderView e o getter de view (`vt+0x68` → `0x1020e9dc`) propaga o NaN.

Repetido na rodada CP3A com a câmera recriada após a troca de nível
(`transform=0x569115f0` = `camera 0x569114d4 + 0x11c`, mesmas linhas NaN em
present 678/1200).

**Correção da premissa anterior:** neste caminho o `getLocalPlayer()` **não**
retorna 0 e a câmera **existe** (`0x560765e4`, vt `0xe20024`) — o que falta é o
conteúdo de `camera+0x11c`. A falha não é "Game==0 não cria a câmera"; é "a
câmera existe e o seu transform nunca é preenchido".

`f_007515a0` escolhe o caminho pelo estado `[camera+0x84]`:

```
0x7515ae  jne 0x7515c5        ; flag != 0  -> interpola (usa [esi+0x84] - 6)
0x7515bb  return &this[0x11c] ; flag == 0 e t <= 0  -> devolve a matriz pronta
0x7515c5  eax = [esi+0x84]; eax -= 6; ...  ; 6/7/... = modos de interpolação
```

Ou seja: quem deveria **escrever** `+0x11c` é o caminho de interpolação do
controlador da câmera (os ramos de `[camera+0x84]`), e ele entrega NaN.

## 4. Semântica dos getters do RenderView (correção de um erro do com.c anterior)

Lido no lift do RendDX9 (`fn_100c0000.c`):

- `vt+0x68` = `0x100c11df` → monta **a VIEW** em `+0x7c` a partir das 4 linhas
  `+0x3c/+0x4c/+0x5c/+0x6c` (`0x1020e9dc`).
- `vt+0x6c` = `0x100c1431` → `0x100c12f0` monta **a PROJEÇÃO** em `+0x13c` a
  partir de `mode/fov/zn/zf` (`+0x18`,`+0x24..+0x38`).
- `vt+0x84` = `0x100c123b` → produto.

O `rv_matrix()` do `com.c` chamava-as trocadas e usava o produto. Knob novo
**`CAMV2=1`** usa o par certo e multiplica em row-major (`M = V*P`), que é o que
`scn_xform` consome; e imprime `[camreal] view[0..3]` (a exigência alternativa
do gate). **`CAMCOPY=<hex>`** copia a pose (`+0x18..+0x74`) de outro RenderView
para o que o passe lê e marca as flags de sujo; `CAMCOPYAT=<present>` atrasa a
cópia (para medir o NaN antes e a cópia depois na mesma rodada).

## 5. Gate (rodada CP3A, `/tmp/bfh-cp4`, CLIT=1080)

```
PASS  draws≈66 / tris≈66037        : [census] present 7620: draws=66 ff=66 ui=0 rt=65 tris=66037
                                     (sustentado de ~1200 a 7620)
PASS  host faults < 5000           : 10
PASS  0 crash                      : rc=124 = timeout do CLIT, não crash
FALHA PNG de nível com a matriz do jogo (gate primário):
      CAMV2+CAMCOPY=0x10a3c650 -> ok=1 (view/proj reais do RenderView do jogo)
      md5 b21539375d7bd5b95ab91a080dcbf0e1 = o MESMO frame branco do CAM9
      (2 cores): a pose que o exe configura é a default (olho 0,0,-0.02, eixos
      identidade com Y/Z invertidos) — o mundo (y 113..162) cai fora do frustum.
      Não há pose de jogador sã para enquadrar o nível.
CUMPRE a alternativa do gate:
      [camreal] view[0..3] impressa nos dois casos + o endereço de quem calculou:
        - NaN (o do mundo, present 678/1200):
            view[0] = +nan +nan +nan +0.00000   (…view[1], view[2], view[3] idem)
            calculada por 0x472ddc -> 0x473d18 (Matrix4::fromTransform) sobre
            transform=0x569115f0 = camera(0x569114d4)+0x11c
        - real (present 1400, pose copiada de 0x10a3c650):
            view[0] = +1.00000 +0.00000 +0.00000 +0.00000
            view[1] = +0.00000 -1.00000 +0.00000 +0.00000
            view[2] = +0.00000 -0.00000 -1.00000 +0.00000
            view[3] = -0.00000 +0.00000 +0.02000 +1.00000
            proj[0] = 0.00250 / proj[1] = 0.00333 / proj[2] = 0.00500
            (fov 60°, 800×600, zn .01, zf 200 → cot(30°)/1.333, cot(30°), 1/(zf-zn))
```

## 6. O escritor de `camera+0x11c` (o elo seguinte, nomeado)

No lift do próprio módulo da câmera (`fn_00750000.c`), `Camera::vt[0x18]`
(`f_0075163f`, o update da câmera) faz:

```
0x7517bc  fldz / push ecx                     ; argumento float 0.0
0x7517c2  ecx = ebx (o controlador)
0x7517c4  call 0x750da2                       ; f_00750da2(ctrl, 0.0f)
0x7517c9  push eax
0x7517ca  lea ecx, [esi+0x11c]                ; destino = a matriz da câmera
0x7517d0  call 0x478dfc                       ; escreve camera+0x11c
```

Ou seja: quem **deveria** preencher `camera+0x11c` é o `Camera::vt[0x18]`
(chamado pela atualização do controlador, com o resultado de `0x750da2`), e o
valor que chega ao RenderView do mundo é NaN — logo ou esse update não roda, ou
`0x750da2`/`0x478dfc` recebem entrada não inicializada. É o próximo elo
instrumentável (wrapper em `0x478dfc` e em `0x750da2`).

## 7. Resumo das correções à premissa dos cards anteriores

1. `vt+0x68` monta a **view** (a partir de `+0x3c/+0x4c/+0x5c/+0x6c`); `vt+0x6c`
   monta a **projeção**. O `com.c` chamava-as trocadas (`CAMV2=1` conserta e
   imprime `view[0..3]`).
2. O passe do mundo **não** lê um RenderView "sem pose por falta de câmera": ele
   lê um RenderView cuja pose foi escrita pelo caminho do **jogador local**, com a
   matriz da câmera NaN.
3. `getLocalPlayer()` **não** é 0 neste caminho e a câmera **existe** (vt
   `0xe20024`, objetos `0x560765e4` em CP2A e `0x569114d4` em CP3A — recriada na
   troca de nível). A pré-condição que falha é o **conteúdo de `camera+0x11c`**.
4. O RenderView `0x10a3c650` (800×600) recebe pose de `0x9cf02e`, mas é uma
   matriz **constante** montada na pilha (identidade com Y/Z invertidos, olho
   (0,0,-0.02)) — default, não câmera de jogador.


