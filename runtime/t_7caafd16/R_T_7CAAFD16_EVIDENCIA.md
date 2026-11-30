# t_7caafd16 — o PONTO-ALVO da câmera: escrito pelo caminho do jogo a partir do PCO colocado

Continuação de `t_072ad0e7`. Regra do card mantida: **nenhuma matriz de câmera
injetada** (CAMCOPY/CAMV2 não passados; o `CAMV2` virou *fix de código*, ver §6).

Sonda: `pool_camwrite_probe.c` (knob novo `PLMTX=12/13`, prints `BEFORE/AFTER`
no **controlador** da câmera `cam-0x194`, não mais no PCO).
Receitas: `R_PC15.sh` … `R_PC18.sh` (base `R_LR.sh` → `R_CAMRUN.sh` →
`R_T7A97AC19_pair.sh`). Binários `/tmp/bfh-pc15`, `/tmp/bfh-pc17`, `/tmp/bfh-pc18`.

---

## 0. TL;DR

1. **A premissa do card estava trocada, e isso foi medido.** `camera+0x16c`
   (= `ctrl+0x300`) **não é** o ponto-alvo: é o **quaternion de orientação** da
   câmera (x,y,z em `+0x300..+0x308`, w em `+0x30c`). Quem **zera** esse campo é
   `0x74f642`, a primeira coisa que o `setMode(6)` chama (`0x7516cc`), e quem o
   escreve é o update `0x750da2` (`0x4128d2`/`0x4975df`/`0x7313b5`, ver §2).
2. **O ponto-alvo de verdade é `camera+0x17c` = `ctrl+0x310`.** O `setMode(6)`
   copia para lá **`B.vt[0x60]()`** — que é `0x92b898` → linha 4 (`+0xe0`) da
   matriz de mundo composta. O olho vai para `camera+0x15c` = `ctrl+0x2f0`,
   copiado de **`B.vt[0x78]+0x20`** (linha 3 da mesma matriz). Código:
   `0x75178d..0x7517b7`.
3. **Consequência prática:** uma entidade colocada cuja matriz tenha
   **linha 3 = olho** e **linha 4 = alvo** entrega ao jogo, pelo caminho do
   jogo, o par (olho, alvo). Implementado como `PLMTX=12` (e `13` = alvo com Y
   negado, A/B de sinal).
4. **Medido antes/depois (PC18, o print que o card pede):**
   ```
   BEFORE alvo ctrl+310 = (0,0,0)            BEFORE olho ctrl+2f0 = (0,0,1)      BEFORE quat ctrl+300 = (0,0,0)
   AFTER  alvo ctrl+310 = (256,-160,256)     AFTER  olho ctrl+2f0 = (700,-600,700) AFTER quat ctrl+300 = (-70,60,-70)
   ```
   → o alvo, o olho **e** `camera+0x16c` foram escritos pelo fluxo do jogo
   (setMode + update), com o valor vindo do PCO colocado — não de constante
   digitada.
5. **A view composta pelo jogo aponta para o alvo:**
   `0x850ef1(out, pos, alvo, up)` põe em `out+0x20` o **`normalize(alvo - pos)`**.
   Medido `out[2] = (0.604708, -0.518321, 0.604708)` =
   `normalize((256,-160,256) - (221,-130,221))`. E o **RenderView do jogo**
   (objeto com vt `0x1035c304`) passa a carregar exatamente essa base e a
   posição do alvo: `+3c=(0.7071 0 -0.7071) +4c=(0.3666 0.8551 0.3666)
   +5c=(0.6047 -0.5184 0.6047) +6c=(255.02 -159.16 255.02)`.
6. **O PNG continua sem terreno — e agora a causa está medida e NÃO é a
   câmera.** Os draws do terreno vão para `rt=26/27` com matriz por draw e
   coordenadas de clip dentro do viewport (`v0 obj=(16,114,12) →
   clip=(0.0590,-0.8003,0.1141,1.0000)`), mas o composite para o back buffer
   não os mostra (census `draws=2 / tris=501`, PNG 2 cores). Ver §7.

---

## 1. Cadeia estática (endereços, para não refazer)

```
0x75163f  Camera::vt[0x18]  setMode(arg0=mode, arg1=entidade, ...)
  0x7516ba  (mode 6) ebx = cam-0x194                       ; o CONTROLADOR
  0x7516cc  call 0x74f642(ctrl)   ; "reset": ctrl+0x230=-1, +0x274=-1,
                                  ; +0x278=1, +0x300..+0x308=0,
                                  ; +0x2fc=0, +0x21c=0   <-- ZERA +0x300
  0x7516f1  B.vt[0x78]() -> 0x478dfc(cam+0xa0, matriz)     ; matriz de mundo do alvo
  0x751704  B.vt[0x18](&handle) -> 0x4a4436(cam+0x198, h)  ; handle refcountado
  0x75178d  B.vt[0x60]() -> 0x4128d2(cam+0x17c, pos)       ; **ALVO = ctrl+0x310**
  0x7517a6  B.vt[0x78]()+0x20 -> 0x4128d2(cam+0x15c, olho); **OLHO = ctrl+0x2f0**
  0x7517bc  call 0x750da2(ctrl, 0.0f) -> view em ctrl+0x2b0 (= cam+0x11c)

0x750da2  construtor da view (por frame, chamado por 0x7515a0 modo 6 com
          cam+0x9c == -1, e por 0x75163f com dt=0):
  ebx = ctrl+0x300                       ; quaternion
  0x750df5  test byte [ent+0x14],1        ; ent = [ctrl+0x32c]+4 (handle do alvo)
  0x750e16  ctrl+0x310 = ent->vt[0x60]()  ; **ALVO atualizado todo frame**
  0x750e25  edi = ctrl+0x2f0              ; olho
  0x750e88  v = normaliza(0.3 - olho)     ; direção "olhar para a origem"
  0x750f19  (quat != 0) ctrl+0x300 = -olho*0.1 ; 0x4128d2 + 0x4975df
  0x750f79  (quat == 0) quat = 0x84f8bb(quat_ant, v) + 0x4975df + 0x7313b5
  0x750fcb  0x4889e5(ctrl+0x320, ctrl+0x310, alpha)      ; alvo suavizado
  0x751038  pos = olho + quat.xyz * f(ctrl+0x2fc, ctrl+0x31c)
  0x751083  0x850ef1(ctrl+0x2b0, pos, ctrl+0x310, up)     ; **lookAt(pos, alvo)**

0x850ef1  monta 4x4: out+0x00/0x10 = base ortonormal, out+0x20 = normalize(alvo-pos),
          out+0x30 = pos (cópia do argumento).
0x7313b5  atribuição de vec4 (x,y,z,w) -> grava o quaternion em ctrl+0x300.
0x74f642  o "reset" acima (zera +0x300..+0x308).
```

## 2. Medição do fluxo (PC18 — o antes/depois que o card pede)

```
[cw] BEFORE alvo ctrl+310 @590222a0 = (  +0.000000  +0.000000  +0.000000)
[cw] BEFORE olho ctrl+2f0 @59022280 = (  +0.000000  +0.000000  +1.000000)
[cw] BEFORE quat ctrl+300 @59022290 = (  +0.000000  +0.000000  +0.000000)
[cw] **BIND** present=690 this=59022124 arg=6 camera+0x34: 0->59237f50
[cw] 750da2 #1 present=690 ctrl=59021f90 t=0.000000 ret=007517c9   <- chamada do setMode
      c+300 = (0,0,0)  c+2f0 = (+700,-600,+700)  c+310 = (+256,-160,+256)
[cw] 750da2 #1 <- eax=59022240
      out[0] = +0.707107  0.000000 -0.707107  0
      out[1] = +0.366508 +0.855186 +0.366508  0
      out[2] = +0.604708 -0.518321 +0.604708  0        <- normalize(alvo - pos)
      out[3] = +221.000000 -130.000000 +221.000000  1   <- pos
[cw] AFTER  alvo ctrl+310 = (+256.000000 -160.000000 +256.000000)
[cw] AFTER  olho ctrl+2f0 = (+700.000000 -600.000000 +700.000000)
[cw] AFTER  quat ctrl+300 = (-70.000000 +60.000000 -70.000000)      <- o UPDATE escreveu
[cw] 750da2 #2 present=690 t=0.065002 ret=00751619                  <- 1o frame de render
      c+300 = (-70,+60,-70)  c+2f0 = (+700,-600,+700)  c+310 = (+256,-160,+256)
[cw] 850ef1 #2 edx(pos)=(+255.550 -159.614 +255.550) a1(alvo)=(+256,-160,+256) a2(up)=(0,1,0)
      out0ef1[2] = +0.604703 -0.518332 +0.604703                  <- aponta para o alvo
```

Endereços confirmados na mesma rodada: `camera=59022124`, `ctrl=59021f90`,
`ctrl+0x300 = 59022290 = camera+0x16c`, `ctrl+0x310 = 590222a0 = camera+0x17c`.

Valores de `camera+0x16c` (o campo do gate) por chamada:
`(0,0,0)` na entrada → `(-70,60,-70)` depois da 1ª → `(-0.6047,+0.5183,-0.6047)`
nas seguintes (normalizado pelo próprio `0x4975df`). **≠ 0, escrito pelo jogo.**

## 3. Entidade colocada (fonte dos dois valores)

`PLMTX=12` monta a matriz de mundo da entidade como `[right; up; OLHO; ALVO]`
(as linhas 3 e 4 são exatamente os dois campos que `0x75163f` lê):

```
[pl] PLACE pco=... off=+68 layout=12 eye=(700.00 -600.00 700.00) at=(256.00 -160.00 256.00)
[pl]   pco+68: 0.7071 0 -0.7071 0  -0.4058 -0.8189 -0.4058 0  700 -600 700 0  256 -160 256 1
[pw] local mat @05fee3a0 (identidade)
[pw] L12 B.vt78 -> ...: 0.7071 0 -0.7071 0  -0.4058 -0.8189 -0.4058 0  700 -600 700 0  256 -160 256 1
```

`B.parent = I` + `B+0x14 |= 0x80000` fazem `0x92b8d3` compor `parent*local` e
devolver essa matriz; `vt[0x60]` (`0x92b898`) devolve `+0xe0` = linha 4 = alvo.

## 4. O RenderView do jogo recebe a pose (prova de ponta a ponta)

```
[camreal] heap scan: 5 object(s) with vt 0x1035c304
[camreal] cand[2]=10904650 score=6 basis_ident=0
[camreal] pick cand[2]=10904650
[camreal] at rv=0x10904650 fov=0.8200 zn=0.16000 zf=14.84000
          basis +3c=(0.7071 0.0000 -0.7071) +4c=(0.3666 0.8551 0.3666)
                +5c=(0.6047 -0.5184 0.6047) +6c=(255.0184 -159.1585 255.0184)
```

Ou seja: a base é exatamente a de `camera+0x11c` e a posição é o **alvo**
(255.02,-159.16,255.02). O caminho mundo→RenderView→render está com a câmera
que o jogo compôs a partir do PCO.

## 4b. PC19 — o caminho `PLACE` (sem forçar `cam+0x9c=-1`): 66 draws de volta

Mesma entidade (`PLMTX=12`) colocada pelo caminho `PLACE`/`PCOBASE` (o de PC6,
que já dava 66 draws), sem `PCOWORLD`:

```
[lr]   ALVO = PCO real do nivel (interface vt 0xe06254) (59283864)
[pl] PLACE pco=592836d0 off=+68 layout=12 eye=(700.00 -600.00 700.00) at=(256.00 -160.00 256.00)
[census] present 740: draws=66 ff=66 ui=0 lines=0 rt=65 tris=66037
[census] present 760: draws=66 ... 900 ... 1200 ... 1600 ... 1620: draws=66 tris=66037
host faults 10 · rc=124 (timeout) · PNG md5 c32b353f… (317 cores)
```

Medição que explica o resto: **o próprio jogo chama `setMode(1)` em present 736**
(4×) e depois `setMode(9)` a cada frame (que em `0x75163f` cai no tail `0x7517f1`
e não faz nada). O `setMode(1)` passa por `0x74f642` e **zera de novo**
`ctrl+0x300..+0x308`; em 736 o `ctrl+0x310` do controlador do jogo medido é
`(0,0,0)`. Ou seja: a instalação do modo 6 em 690 é sobrescrita pelo próprio
jogo 46 presents depois — o estado de 66 draws que segue é o da câmera padrão,
não o nosso.

## 5. Gate (medido nas rodadas PC15…PC19)

| critério | medido | ok? |
|---|---|---|
| `camera+0x16c != 0` e `ctrl+0x300 != 0` escritos pelo fluxo do jogo | `(0,0,0)` → `(-70,60,-70)` → `(-0.6047,0.5183,-0.6047)` (PC18) | **SIM** |
| alvo escrito pelo caminho do jogo, não por constante | `ctrl+0x310: (0,0,0) → (256,-160,256)` = `B.vt[0x60]()` (PC18 BEFORE/AFTER) | **SIM** |
| olho escrito pelo caminho do jogo | `ctrl+0x2f0: (0,0,1) → (700,-600,700)` = `B.vt[0x78]+0x20` | **SIM** |
| view com translação/direção apontando para o mapa | `out[2] = normalize(alvo-pos)`; RenderView +5c = (0.6047,-0.5184,0.6047) | **SIM** |
| PNG 402+ com terreno reconhecível | PC18 `frame_0700..1200`: **2 cores** `(73,77,85)`; PC19 (66 draws) `frame_0760`: 317 cores, md5 `c32b353f…`, mas a imagem é só o **backdrop** (esfera radial: claro no centro, escuro nos cantos) — nenhum terreno | **NÃO** |
| draws≈66 / tris≈66037 sustentados | PC19: `740..1620 = 66 / 66037` (rt=65, ui=0); **com** `PCOWORLD` (força `cam+0x9c=-1`) cai para `2 / 501` (PC15/PC18) | **SIM (PC19) / NÃO (PCOWORLD)** |
| 0 crash / faults < 5000 | rc=124 (timeout do CLIT), **10 host faults** (PC18 e PC19) | **SIM** |
| sem matriz de câmera injetada | `CAMCOPY`/`CAMV2` não passados; `PLMTX` escreve a **transform da entidade**, não `camera+0x11c` | **SIM** |

**Veredito: gate NÃO fechado — 6 de 8 linhas passam, e as duas que faltam não
são da câmera.** O que o card pediu está entregue e medido: o alvo (e o olho, e
`camera+0x16c`) são escritos pelo caminho do jogo a partir do PCO colocado, com
antes/depois. O PNG segue sem terreno porque os draws do terreno vão para
`rt=26/27` e o composite para o back buffer não os mostra (§6a) — o mesmo
sintoma do frame de 66 draws histórico, que também nunca teve terreno.

## 6. O que sobra — medido, com endereço

**a) O PNG não é bloqueado pela câmera.** Os draws do terreno chegam ao passe
com matriz e clip corretos, mas vão para `rt=26/27` e o composite para o back
buffer não os mostra:

```
[scene] draw#1 rt=26 pt=4 nv=4095 decl=0x30016a70 zwrite=1 zfunc=4 cull=3
[scene]   v0 obj=(16 114 12) clip=(0.0590 -0.8003 0.1141 1.0000)   <- dentro do NDC
[census] present 700..7900: draws=2 tris=501 rt=1                  <- só o backdrop
```

O mesmo sintoma existe **sem** esta sonda: `FRAME_0700_CLIENTE_NIVEL_66draws.png`
(66 draws / 66037 tris) também tem **303 cores e nenhum terreno**, e o efeito do
mundo recebe `WorldView` com escala `1e-4` (`0.0001 0 0 0 / 0 -0.0001 …`).
O elo que falta é o **composite dos RTs 26/27** (card de render, não de câmera).

**A/B do composite (PC20).** `SKIPDECL=0x300029c0` (a esfera "container", bbox
`-780..780`, 8 draws) tira o backdrop do frame: `draws 66→65`, `rt 65→64`,
`tris 66037→65537`, e o PNG vira **186 cores, 59% preto puro**, com uma mancha
lisa de céu `(183,192,212)→(226,237,255)` no meio — **sem nenhuma estrutura de
terreno** (gradiente suave, desvio de R = 24 numa janela de 600×300). Ou seja:
mesmo sem o backdrop por cima, o que chega ao back buffer é céu, não o
heightfield. Os dois passes do terreno vão para `rt=26` **e** `rt=27` com a
**mesma** decl `0x300168f0` (102 draws em rt26, 98 em rt27, 65 no frame), e o
composite (`comp=54`) existe — falta provar qual textura/viewport ele amostra.

**Diagnóstico do passe (PC21).** `GATE=760` mostra, draw a draw, que o caminho
de cena **é** tomado para o terreno:
```
[anatgate] #0 pt=4 scn_on=1 prog_nel=0 rt=26 lines=0 nv=4095 stride=24
           decl_ok=1 commit=1 decl=0x30014480 p_type=4 nel=0 nbb=2
```
e `SCNDEPTH=1` (PC22: depth limpo para longe por `(present,target)` + profundidade
real por vértice) deixa o frame **byte-idêntico** ao de PC19
(`md5 c32b353f…`) — ou seja, o depth não é o diferencial. Com o backdrop
removido (PC20) o composite pinta um disco de céu; logo o que está DENTRO de
`rt26/27` é céu, não o heightfield: o raster do terreno não deixa pixel. Falta
nomear, dentro do passe de cena, por que 4095 vértices com `clip` dentro do NDC
não produzem tinta (candidatos medidos: `scn_persp`/`scnoff`/ordem do
`scn_matrix` por draw).

**Controle do pipeline (PC23) — o defeito está no FIT, não no composite.**
Mesma configuração de PC19 (PLACE + `PLMTX=12`, 66 draws), trocando **só** a
câmera do passe inerte para a que t_7aeefe83 usou (`CAMLOOK=1 CAMSHADE=2
CAMEYE=700,-600,700 CAMAT=256,-160,256 CAMUP=0,1,0`):

```
census present 700/720/740: draws=66 tris=66037   (igual a PC19)
frame_0760.png: 6001 cores, md5 489 kB de PNG — TERRENO visível
```

⇒ o caminho `rt26/27 → composite → back buffer` **funciona**; o que não produz
tinta é a câmera **sintética por draw** (`scn_matrix`/fit de bbox) usada quando
`CAMLOOK`/`CAMREAL` estão desligados. `CAMLOOK` injeta matriz de câmera (proibido
pelo gate deste card), então ele serve só de controle: a próxima correção é no
fit (ou entregar ao passe o produto do RenderView do jogo via `CAMREAL`, que não
injeta nada).

**PC24 (`CAMREAL=1` no caminho PLACE, `LRAT=780`).** 66 draws mantidos
(`present 780: draws=66 tris=66037`), mas o RenderView do jogo está **NaN** nesse
ponto (`basis +3c=(nan nan nan)`, `ok=0`) — no caminho `PLACE` a view do jogo vem
de `0x7501fe` (PlayerManager) e é NaN; só o `PCOWORLD` (`cam+0x9c=-1` →
`0x750da2`) produz pose finita, e ele derruba o render para 2 draws.

**Caminho mais curto para fechar o gate (não executado: sem rebuild).** O
`PCOWORLD` derruba os draws por causa do `player+0xac=6` (o tickCamera passa a
pedir modo 6). O patch já está na árvore viva (`pool_camwrite_probe.c`, knob
`PLPMODE`, default 1): `PCOWORLD=1 PLPMODE=0 CAMREAL=1 PLMTX=12` deveria manter
os 66 draws, deixar `camera+0x11c` com a nossa pose (via `0x750da2`) e o
`CAMREAL` levar essa pose ao passe inerte. **Não foi medido porque o link
quebrou**: `/tmp/rdxrt`, `/tmp/swfobj` e `/tmp/dpobj` estão **vazios** (limpeza de
/tmp depois das rodadas) — `build_f3d.sh` morre em
`cannot find /tmp/rdxrt/rdx_impargs.o`. Os binários prontos desta série
(`/tmp/bfh-pc15`, `/tmp/bfh-pc18`) continuam válidos para rodar; para compilar é
preciso regerar os três diretórios de objetos auxiliares.

**b) O `mode 6` puxa a câmera para o alvo.** Medido: `pos = olho + quat.xyz *
f(ctrl+0x2fc, ctrl+0x31c)` com `quat = -olho*0.1` (o jogo aponta a câmera para
a **origem** quando não há input) — no 1º frame de render a posição saiu de
`(700,-600,700)` para `(255.55,-159.61,255.55)`, isto é em cima do alvo
(`c+2fc=+0.500`, `c+31c=+3.000`). Com um PCO real (olho a ~2 m do alvo) esse
deslocamento é desprezível; com o olho a 1 km ele domina. Se o próximo card
quiser a câmera **fora** do mapa, o par a colocar é
`olho = alvo + offset_pequeno` (o `ctrl+0x2f0` é *pivô*, não ponto de vista).

**c) `CAMV2` virou fix de código (não knob).** Medido: `vt+0x68` devolve a
**view** (a partir de basis+olho) e `vt+0x6c` a **projeção**
(`1.29420/2.30080/1.01078/-0.16173` = `1/(tan(fov/2)*aspect)`,
`zf/(zf-zn)`, `-zn*zf/(zf-zn)` com `fov=0.82 rad, zn=0.16, zf=14.84`). O par
estava trocado; o produto correto (`V*P`, row-major) passou a ser o default em
`com.c` (basta `CAMV2=0` para o A/B do caminho antigo). Isso **não** injeta
matriz: as duas vêm do RenderView do jogo.

## 7. Ferramentas

* Sonda: `pool_camwrite_probe.c.t_7caafd16` (knob `PLMTX=12/13`; prints
  `BEFORE/AFTER` no controlador; `CW=1` imprime `c+2f0/c+300/c+310` e a view).
* Receitas: `R_PC15.sh` (medida do fluxo), `R_PC16.sh` (CAMREAL com o picker
  antigo), `R_PC17.sh` (picker por escore), `R_PC18.sh` (fix `V*P` default),
  `R_PC19.sh` (caminho PLACE: 66 draws com a entidade olho/alvo).
* `com.c`: `rv_score`/`rv_basis_ident` (escolha do RenderView) e o default do
  `CAMV2` — diff em `com.c.diff.t_7caafd16`.
* Logs completos: `/tmp/PC15_client.log`, `/tmp/PC16_client.log`,
  `/tmp/PC17_client.log`, `/tmp/PC18_client.log`; PNGs em `/tmp/matchPC15..18/`.
