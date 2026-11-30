# t_8837ef94 — o segundo portão de sub_70195238 (AABB x plano) e quem grava fov/zf no RenderView antes do build do frustum

Medições feitas neste card. Binário `/tmp/bfh-g2` (base `/tmp/bfh-vp7` + as sondas
novas), objetos `RT=/tmp/bfhrt_d5f6 RDXOBJ=/tmp/rdxobj_g2 DPOBJ=/tmp/dpobj_dpjt`.
`/tmp/rdxobj_g2` é uma CÓPIA de `/tmp/rdxobj_t533` com:
* `shard_0006.o` recompilado de uma **cópia instrumentada** do `.c` gerado
  (`src/g2_patch.py` → `/tmp/g2src/shard_0006.c`; o original nunca é tocado);
* `shard_0001.o`: `sub_70120a39 → sub_70120a39_lifted` (wrapper FR no probe);
* `shard_0013.o`: `sub_700c126f → sub_700c126f_lifted` (wrapper FOVFIX).

---

## 1. O segundo portão de `sub_70195238` — MEDIDO, e ele NÃO é o que derruba

Trace in situ em `L_7019527b..L_70195569` (print em cada rótulo + `d` do canto 0
de cada plano + contagem de cantos por plano). Run G2 (view finita,
`PLMTX=20 CAMREAL=1 CAMRV=0x105ad690`), present ~796, a única chamada que chega
ao portão 2 (todas as outras 255 células morrem ANTES, no portão 1):

```
[g2] #1 gate2 this=2d548cf0 node=2d9664d4 flag75=1 F=105ad8cc P=105ad6fc T=0
[g2]   bbox min=(-512 88.8184 -512) max=(512 169.574 512) f4=1 fc=0
[g2]   ponto=(700 500 700)
[g2]   -> teste dos 6 planos (frustum=105ad8cc)
[g2]     plano #0 canto0 d=nan (T=0) w=-nan
[g2]     plano #0: cantos com d>T = 0
... (idem #1..#5, d=nan)
[g2]   => PASSOU o portao 2: f4=6 -> dispatch
```

* `ecx` = contexto de culling (`this`), `node` = nó da árvore; o **ponto do
  observador** é `[this+0x5c] = 0x105ad6fc` (= RenderView+0x6c, o olho) e o
  frustum é `[this+0x58] = 0x105ad8cc` (= RenderView 0x105ad690 + 0x23c).
* **Teste 2D (flag `[this+0x75] != 0`)** — quatro `fcompare`, sem plano:
  `p.x < min.x` ou `p.x > max.x` ou `p.z < min.z` ou `p.z > max.z` ⇒ cai no teste
  de planos; dentro do retângulo ⇒ VISÍVEL. Aqui `p.x=700 > max.x=512` ⇒ teste
  de planos (a comparação que "derruba" o caminho rápido é **p.x vs max.x**).
* **Teste AABB×plano** — para cada um dos 6 planos conta os 8 cantos com
  `d = dot(n,canto) + w > T`, `T = *(float*)0x702c96fc = 0.0` (lido do .rdata do
  RendDX9: `00000000`). `d > T` ⇒ `fcompare` dá C3/C0=0 ⇒ `zf=1` ⇒ `CC_NE`
  falso ⇒ conta o canto; `d <= T` e **unordered/NaN** ⇒ `zf=0` ⇒ não conta
  (NaN NÃO conta aqui, ao contrário do portão 1).
  `#cantos>0` em qualquer plano ⇒ `[node+0xf4]=1` ⇒ **dispatch** (visível);
  `#cantos==0` nos 6 planos ⇒ `f4==6` ⇒ `[node+0xf4]=1` ⇒ **dispatch** também.
  Medido: **o portão 2 nunca rejeita** (é conservador dos dois lados); quem
  rejeita é o portão 1.
* Com os planos **NaN** (fruto do fov degenerado) a contagem é 0 em todos os 6
  ⇒ `f4=6` ⇒ dispatch — exatamente o que o trace mostra. Isso explica o
  resultado do card anterior (`VPV_FORCE` não repovoava a lista): **não existe
  um segundo portão que descarte**; o descarte é o portão 1
  (`sub_7020fab2`, esfera×plano), chamado dentro do mesmo `sub_70195238` e
  também em `sub_70194109`: com o frustum degenerado ele rejeita as 256 células
  e só a raiz do mapa (±512) sobrevive — e essa raiz não tem filhos a empurrar.

Nota de instrumentação: o print do tipo em `L_701954f9` foi lido antes de
`c->edi = [ebp-0x10]` e por isso mostrou `[frustum+0x70]=0x80000000`; o tipo real
do contexto é `[this+0x70] = 3` (lido pelo FR), que é justamente o galho
`sub_70194109` (o que empurra). O bug era da sonda, não do jogo.

## 2. O frustum: quem o constrói, de que campos, e quem grava esses campos

### 2.1 O construtor (medido pelo watchpoint + leitura do lift)

`[cull_ctx+0x58]` vem de `renderer->vt[0x74]()` (chamada em `sub_70195573`,
logo antes do walk). O slot 0x74 do vtable do RenderView (`vt=0x7035c304`) vale
**`0x700c126f` = `sub_700c126f`**, e ele é *lazy*:

```
sub_700c126f(rv):
  if (rv->byte[+0x429] == 0) return;            // nada sujo -> não reconstrói
  ... = rv->fov(+0x24), rv->zn(+0x28), rv->zf(+0x2c), rv->asp(+0x30), basis(+0x3c)
  if (rv->mode[+0x18] == 1)  sub_702101e7(frustum, basis, w[+0x34], h[+0x38], zn, zf+zn)
  else                       sub_7020ff2d(frustum, fov[+0x24], asp[+0x30], zn[+0x28], zf+zn[+0x2c])
  rv->byte[+0x429] = 0;                          // limpa a sujeira
```

`sub_7020ff2d` (galho `mode==0`) grava `fov/asp/zn/zf+zn` em `frustum+0x1c8..`
e monta os 6 planos em `frustum+0x00..0x50` (`sin/cos(fov/2)/asp`, direções da
basis). Os planos degenerados medidos no card anterior são exatamente o que sai
com `fov ≈ 0`: as laterais ficam com `w=±0`, frente/trás separadas por
`zf(+0x2c) = 18`.

O watchpoint de hardware confirma o construtor em execução (G3):

```
[GDB] WATCH frustum+23c guest=0x105ad8cc valor=0xbf800000 guest_eip=0x70210027
#0 sub_70001ef6 <- sub_7012ad9c <- sub_7020ff2d <- sub_700c126f <- ... <- sub_00472c98_lifted
[GDB] WATCH frustum+23c valor=0x3f3504f3 (0.70710677) guest_eip=0x70210102
#0 sub_700c1c81 <- sub_70214e02 <- sub_7020ff2d <- sub_700c126f <- ...
```
Ele roda **todo frame** (40 hits em ~40 presents), ou seja: consertar `fov` e
marcar `+0x429=1` surte efeito no mesmo frame, no ponto exato do culling.

### 2.2 Quem grava `fov (+0x24)` e `zf (+0x2c)` — watchpoint de HARDWARE

Armado por `vpw_gdb_armw()` (gdb lê `g_armw[]`), no primeiro frame em que o RV
0x105ad690 está mapeado (present 801 no G3; o arm imprime o estado: `fov=1.2`,
`zf=765`, plano0=(-0.483,0,-0.8756,-0)). Hits:

```
[GDB] WATCH fov+24 valor=0x1 (1.4e-45) guest_eip=0x700c106f
#0 sub_700c0fe3  #4 sub_700c0fc1  #8 sub_00472c98_lifted   <- exe, cenario do frame

[GDB] WATCH zf+2c valor=0x41900000 (18.0)  guest_eip=0x472e72   <- exe, direto
#0 sub_700c10f8 <- sub_00472c98_lifted
[GDB] WATCH zf+2c valor=0x451c4000 (2500.0) guest_eip=0x70173938
[GDB] WATCH zf+2c valor=0x43480000 (200.0)  guest_eip=0x7010bff0
[GDB] WATCH zf+2c valor=0x42960000 (75.0)   guest_eip=0x7018135f
```

Leitura do lift do exe (`gen/all2/shard_0020.c`, bloco 0x472d78..0x472e80, dentro
de `sub_00472c98` = o "scene render" do frame):

```
0x11fd0b4 -> vt+0x30 -> camera -> vt+0x1e8(0) -> ... -> vt+0xb0()   // fov da camera
  push fov;  rv = renderer->vt[0x54]();  call rv->vt+0x18(fov)      // 0x472dff
  ...
  zf = int(param 500 /*0x1f4*/) * camera->vt[0x34]()                // 0x472e57
  rv->vt+0x38(zf)                                                   // 0x472e72 / 0x472e80
```

E o wrapper `sub_700c0fc1` (chamado de 0x472dXX, host frame #4 no hit de fov):

```
fov = rv->asp[+0x30] * arg / 0.75;    call rv->vt+0x1c(fov)   // setFov -> +0x24
```
(o `0.75` é o double em `0x7035c260`, lido do .rdata do RendDX9).

**Resposta ao item 2 do card:** no caminho normal quem escreve `fov`/`zf` no
RenderView do passe é o **cenário do exe (`sub_00472c98`)**, uma vez por frame:
`zf` direto em `0x472e72` (valor 18.0, derivado do parâmetro 500 ×
`camera->vt[0x34]()`) e `fov` por `sub_700c0fc1` ← `0x472dff`, copiado de
`camera->vt[0xb0]()`. O valor que chega é **bit-pattern 1 (1.4e-45)** — a câmera
de onde ele é copiado tem esse campo inválido; logo o RV nasce com
`fov≈0, zf=18` e o construtor do frustum (2.1) produz os 6 planos degenerados.
Não é um write "perdido": é o **caminho normal escrevendo lixo** porque a
projeção da câmera do jogador nesse caminho (cliente sem o setup completo do
PCO) está zerada.

## 3. A cadeia inteira, provada por intervenção no ponto exato (FOVFIX)

`FOVFIX=1` (wrapper de `sub_700c126f`, i.e. `renderer->vt[0x74]()`): se o fov do
RV é degenerado, escreve `fov=1.0472 rad (60°)`, `zn=0.25`, `zf=4000` e marca
`+0x429=1` — o construtor é o do próprio jogo (`sub_7020ff2d`); a **view não é
tocada** (`PLMTX=20`, `CAMREAL=1`, `CAMRV=0x105ad690` iguais aos do G2).

Run G5:

```
[fovfix] present=729 rv=105ad690 fov era 1.40129846e-45 (bits 00000001) zf era 18
         -> fov=1.04720 rad zf=4000.0 zn=0.250; +429=1
...
[census] present 740: draws=66 ... rt=65 tris=66037      <== os numeros de referencia
[census] present 760: draws=66 ... rt=65 tris=66037
[census] present 780: draws=16710 ... rt=16708 tris=570587
```

E o `[cp]` do frame mostra a basis real do jogo com o olho do PLMTX:
```
tr[0]=(-0.707107 0 +0.707107 0) tr[1]=(-0.332844 0.882286 -0.332844 0)
tr[2]=(-0.623871 -0.470713 -0.623871 0) tr[3]=(700 500 700 1)
```
cujo forward `(-0.6239,-0.4707,-0.6239)` aponta de (700,500,700) para o centro do
mapa (256,165,256) — a view é a do jogo, coerente.

**Conclusão causal medida:** o único elo que faltava é o `fov` do RenderView do
passe. Com ele degenerado, o frustum nasce com os 6 planos passando pelo olho e
o **portão 1** rejeita as 256 células; com ele válido, a coleta volta a
acontecer (66 draws/66.037 tris no intervalo 740–760 e, depois, o passe do mundo
passa a submeter o mapa inteiro — 894 draws/frame a partir de 780, incluindo o
decl de terreno `0x30016a70` bbox (0,113.9,0)..(128,138.4,128) que aparece em
`[camreal] present=828`).

## 4. Snapshot do `sub_70195238` (para o próximo card)

| passo | endereço | o que decide |
|---|---|---|
| portão 1 | `sub_7020fab2` (frustum, ponto, R) | `d = dot(n,p)+w`; `d < R` ⇒ descarta (NaN passa) |
| teste 2D | `L_70195281..L_701952ae` | `p.x/p.z` fora do rect do bbox ⇒ teste de planos; dentro ⇒ visível |
| portão 2 | `L_701952d0..L_701954e8` | 8 cantos × 6 planos, conta `d > T=0.0`; `f4==6` ⇒ visível |
| dispatch | `L_701954f9` | `[this+0x70]` = tipo 1..6; tipo 3 ⇒ `sub_70194109` (empurra) |

O `this` do portão 2 é o **contexto de culling** (no G2 `2d548cf0`), com
`+0x58` frustum, `+0x5c` olho, `+0x70` tipo, `+0x75` flag do teste 2D — não é o
objeto do viewport (`obj+0x38` = lista de draw entries) que o `sub_70195573`
percorre.

---

## 5. Estado do gate nesta rodada (o que foi e o que NÃO foi provado)

Run G6B (mesma view do G2 + `FOVFIX=1`, `CLIT=760`):

```
[fovfix] present=781 rv=105ad690 fov era 1.40129846e-45 (bits 00000001) zf era 18
         -> fov=1.04720 rad zf=4000.0 zn=0.250; +429=1     (dispara TODO frame: o exe reescreve fov/zf a cada frame)
[camreal] present=781 CAMV2 rv=0x105ad690 view@0x105ad70c proj@0x105ad7cc ok=0
[camreal] present=782 CAMV2 rv=0x105ad690 view@0x105ad70c proj@0x105ad7cc ok=1   <== ok=1
[census] present 740: draws=52    tris=1098     rt=0      (ainda pre-nivel)  (*)
[census] present 780: draws=58    tris=1182     rt=0
[census] present 860: draws=68767 tris=1157211  rt=68764
[census] present 900: draws=104127 tris=1555051
[census] present 920: draws=121807 tris=1753971
[camreal] present=800 first draw decl=0x30016a70 bbox mn=(0 113.9 0) mx=(128 138.4 128)
```

Run G5 (mesmo FOVFIX, `CLIT=560`) — com o mundo ja' em quadro nesse run:

```
[census] present 740: draws=66 tris=66037 rt=65     <== os numeros de referencia
[census] present 760: draws=66 tris=66037 rt=65
[census] present 780: draws=16710 tris=570587 rt=16708
```

(*) O contador do censo e' zerado no fim de cada `com_census_frame` (com.c:2909),
que roda 1x por Present mas so' imprime a cada 20 — logo `draws` e' o total de
**20 presents** (ex.: 68767/20 = 3.438 draws/frame; 9/20 = 0,45 draw/frame).

* **`[camreal] ok=1` e `draws>=66` no mesmo intervalo: SIM.** Com o fov válido a
  projeção do RenderView (`vt+0x6c`) é finita e o `ok` sobe para 1 já no present
  782 (antes, com fov=0, só `CAMZFAR` reconstruía a projeção e imprimia
  "ok 0 -> 1"). O censo do intervalo salta de **9 draws** (sem FOVFIX, G2/G3) para
  58 (pré-nível) e depois **68.767–121.807 draws** e 1,15M–1,75M tris (3,4k–6,1k
  draws por frame); a
  declaração de terreno (`0x30016a70`, bbox (0,113.9,0)..(128,138.4,128)) passa
  a aparecer em 800.
* **`terreno visível` NÃO está provado — e o FOVFIX não muda o pixel.** Dois
  frames capturados depois da correção (G6B present 850 e G8 present 940) são
  chapados — 2 cores, `(73,77,85)` em 94 % + preto — com o **mesmo md5
  `472e83f0`** dos frames 900/780 dos runs SEM FOVFIX (`/tmp/matchG5`,
  `/tmp/matchG6B`, `/tmp/matchG8`). Ou seja: a culling foi destravada (draws
  0,45 → ~4.400/frame, decl de terreno `0x30016a70` na fila) mas esses draws
  não chegam ao backbuffer — o elo seguinte é o **composite/HLE do passe do
  mundo**, não o culling.
* Sem o FOVFIX (G2/G3): `draws=9 tris=5635` por intervalo, `camreal ok` fica 0
  (o `CAMZFAR` do com.c "conserta" a projeção e imprime `ok 0 -> 1`, mas o
  culling do RendDX9 usa o frustum do RV, não a matriz do com.c).

### 5.1 O frustum ANTES e DEPOIS (mesma sonda FR, o número que decide)

`FR=1` no present 860 do G6B (com FOVFIX), RV `fov=1.0472 zn=0.25 zf=4000`:

```
plano+00 n=( 0.922676  0.377570  0.078166) w=-889.375
plano+10 n=( 0.078166  0.377570  0.922676) w=-889.375
plano+20 n=( 0.023684  0.999439  0.023684) w=-532.876
plano+30 n=( 0.600187 -0.528726  0.600187) w=-575.899
plano+40 n=( 0.623871  0.470713  0.623871) w=-1108.53
plano+50 n=(-0.623871 -0.470713 -0.623871) w=-2891.47
```

Com o olho `(700,500,700)` (o do PLMTX=20):
* frente: `d = dot(n,eye)+w = 0.25` = **zn** exato; trás: `d = -0.25` sobre
  `4000-0.25` ⇒ **far = 4000**;
* laterais/up/down passam pelo olho (é o esperado para um frustum de
  perspectiva) mas agora com as direções da **basis do jogo** e abertura de 60°,
  não a coroa degenerada de antes (`±0.707107,0,∓0.707107 w=0` e frente/trás a
  18 = zf).

Antes (sem FOVFIX, G2/G3) os 6 planos são `±(0.707107,0,-0.707107) w=±0` e
`±(-0.332844,0.882286,-0.332844) w=±24.8392` / `±(0.623871,0.470713,0.623871)
w=-1108.53/+1090.53` (18 de distância): o `fov≈0` colapsa as laterais e o `zf=18`
colapsa frente/trás — nenhuma célula do mapa cai dentro.

### Onde exatamente parou

1. O portão 2 **não** é o que zera a lista — medido com operandos (seção 1).
2. O que zera é o **portão 1** com o frustum degenerado, e o frustum é
   reconstruído **todo frame** por `sub_700c126f` a partir de `fov(+0x24)`
   degenerado (bit-pattern 1) e `zf(+0x2c)=18`, ambos escritos **todo frame**
   pelo cenário do exe `sub_00472c98` (0x472e72 para zf, 0x472dff →
   `sub_700c0fc1` para fov, copiado de `camera->vt[0xb0]()`).
3. Corrigir o fov no ponto do getter (`FOVFIX`) prova a cadeia: `camreal ok=1` +
   `draws` 9 → 66/16.710/121.807 e o frustum passa de degenerado a uma
   perspectiva real (5.1).
4. **Não fechado:** o métrico do gate (`[camreal] ok=1` + `draws>=66`) é
   atingido, mas o frame continua chapado em 850 e em 940 (mesmo md5 do run sem
   FOVFIX). O próximo elo é o composite/HLE do passe do mundo — com o FOVFIX
   como pré-condição; sem ele o mundo nem entra na fila.

