# t_848200e0 — frames de present 401+ (4 draws): onde estava o erro, medido

Binário final: `/tmp/bfh-t918`  ·  fontes: `com.c` (recompilado por `build_f3d.sh`)
Receitas: `R_TER59.sh` … `R_TER64.sh` (`CLIT=300`, ~6 min por rodada)
Rodadas: TER59 (antes), TER60 (fix A+B), TER61 (gate instrumentado), TER62/63 (A/B câmera), TER64 (binário final)

---

## 1. O que o frame de 401+ realmente é (item 2 do card) — MEDIDO

Não é a UI submetida e mal transformada. **A UI não é submetida.**

`TAG=TER59 DRAWLOG=401,403 ANAT=401,403` — o frame inteiro:

```
BeginScene
SetRenderTarget rt=27 (1280x720)     Clear color=0 flags=0x7
#1 rt=27 pt=4 nv=1500 stride=32 decl=0x30001b80 nel=0 site=0x7001e3e9
#2 rt=27 pt=4 nv=6    stride=32 decl=0x30001bc0 nel=0 site=0x7001e3e9
                                     Clear flags=0x2 (depth)
SetRenderTarget rt=0                 #3 pt=5 nv=3 decl=0x30002340 tex=27  (triângulo full-screen, clip space)
                                     #4 pt=4 nv=6 decl=0x30001bc0 tex=27  (quad do guest, uv 0..1)
EndScene
```

Estável em todo o resto da rodada (`present 420` … `4040`: `draws=4 rt=2 tris=505`).
Sequência de draws por frame na sessão: menu 9–12 (present 20–340) → nível 66 (360–400)
→ **4 (401+ para sempre)**.

O que o guest faz nesses frames (log de `vsprintf_s` da mesma rodada):

```
9441  "Ingame/Flags/Icons/Hud/Score/National/scoreBoard_Flag00.tga"
9441  "Ingame/Flags/Icons/Hud/Score//scoreBoard_Flag00.tga"
 240  "Ingame/Scoreboard/Optionbar/option_active0.tga"
+ "RANK_0" … "RANK_20", percurso de std::map (probe [tree]) em cada frame
```

Ou seja: **é a tela de scoreboard**, e o guest passa a rodada a montar as strings/ícones dela
— mas nenhum draw de UI chega ao device. Os dois únicos draws de geometria são 3D de verdade:

| draw | decl | elementos (lidos do guest) | faixa crua |
|---|---|---|---|
| #1 1500 v | 0x30001b80 | POSITION FLOAT3@0, NORMAL FLOAT1@12, TEXCOORD0 FLOAT1@24, **stream 1** TEXCOORD1@0 | x −780.586..774.333, y −960.281..795.657, z −778.996..778.996 |
| #2 6 v | 0x30001bc0 | POSITION FLOAT3@0, NORMAL@12, TEXCOORD0@24 | ±23.2674 em xy, z=0, uv 0..1 |

Analisando o VBO dumpado (`vb_30001b80_esfera_1500v.bin`): todos os 1500 vértices estão a
**raio 780.5 … 960.3** → é uma **casca esférica** (fundo/backdrop 3D de 500 triângulos).
O quad de 46.53 unidades fica no centro dela (`vb_30001bc0_quad_46u.bin`).
Nenhum `SetTransform` e nenhum `SetVertexShaderConstantF` nesses frames
(`xf=V0/P0/W0 vsc=0`): **não existe matriz nenhuma** para nenhum dos dois.

Conclusão do item 2: `uiunit` não estava "esmagando a UI". Estava esmagando **geometria 3D de
fundo** porque era o único classificador de espaço que sobrava. O que falta nesses frames é
o *passe de UI do scoreboard*, que não é submetido (card de follow-up).

## 2. Item 1 — o discriminador de espaço (achado e corrigido)

A heurística era `max|x|,|y| > 1.5 ⇒ grade de 1/16 px`. Substituída por **dois** critérios,
nenhum deles magnitude:

1. **`decl_is3d(decl)`** — a própria declaração D3D9 diz o que o dado É: se traz
   NORMAL/TANGENT/BINORMAL, um conjunto de TEXCOORD com índice > 0, ou qualquer elemento
   em `stream != 0`, é geometria que uma matriz tem de posicionar → **nunca** a grade 2D.
   A magnitude continua na condição, mas só como a metade "isto definitivamente não é clip
   space". (`DECL3D=0` desliga, para A/B.)
2. **câmera por frame, não por declaração** — ver §4.

E o caminho que devia ter pego esses draws (o de cena) estava **quebrado em silêncio**:

### 2a. `scn_decode()` misturava ponteiro host com endereço guest

`scn_decode(e, ...)` é chamada com `g_mem + offset` (**ponteiro host**); o ramo empacotado
(`p_type==4`) lê bytes crus com esse ponteiro, e por isso o nível (que usa POSITION0
empacotado) sempre funcionou. O ramo genérico chamava `decl_fetch(e + p_off, ...)`, e
`decl_fetch` lê **endereço guest** (`MRF32(a)` = `*(g_mem + a)`). No build nativo `g_mem`
é um ponteiro real, então a leitura ia para `g_mem + (host_ptr truncado)` — região não
commitada → **zero**.

Efeito medido (TER61, com `GATE=402`, todas as condições do gate verdadeiras):

```
[anatgate] #0 pt=4 scn_on=1 prog_nel=0 rt=27 lines=0 nv=1500 stride=32 decl_ok=1 commit=1
                decl=0x30001b80 p_type=2 nel=0 nbb=2
[scnbb] present=402 draw#0 decl=0x30001b80 n=1 mn=(0 0 0) mx=(0 0 0) scn=0
```

A bbox da malha de 1560 unidades colapsava em **um ponto na origem** → `scn_fit()` recusava
a câmera → `scn=0` → o draw caía na heurística de magnitude → blob de 45×45 px em ndc
x −1.07..−0.92. Toda declaração com POSITION FLOAT3 (não-empacotada) estava nessa situação.

### 2b. A tabela de bbox nunca era resetada

`g_scn_bb[SCN_MAXDECL=12]` acumulava pela sessão inteira: depois de 12 declarações distintas
(menu + nível) `scn_slot()` devolvia −1 para **qualquer** declaração nova e `scn_matrix()`
dava 0. Os dois decls de 401+ são justamente os primeiros novos depois disso.
Agora a tabela é **por present** (acumular dentro do frame continua a ser o comportamento
pretendido: "o chunk e o nível visto até aqui").

## 3. Resultado (present 402, o frame de 4 draws)

| rodada | o que mudou | frame 402 |
|---|---|---|
| TER59 `/tmp/bfh-t914` | antes | 0.2% de tinta, 116 cores, tudo preto menos 4 px no canto |
| TER60 `/tmp/bfh-t915` | decl_is3d + reset da tabela | 0.0% de tinta, 1 cor (parou de esmagar, mas sem câmera não desenha) |
| TER62 `/tmp/bfh-t917` | + `scn_decode` corrigido, câmera por decl | **16.1% tinta, 183 cores** — esfera + quad inflado (dois wedges sobrepostos) |
| TER63/64 `/tmp/bfh-t918` | câmera = união do frame (default) | **10.5% tinta, 129 cores** — esfera sombreada coerente, quad 66 px no centro |

`[tri] present=402` no binário final: esfera 500/500 triângulos com área > 1 px,
ndc x −0.284..0.286 y −0.476..0.580 (192.869 px); quad 66.4 px (ndc ±0.005, 0.027..0.064).

## 4. A/B da câmera (por decl vs união do frame)

Com duas câmeras diferentes no mesmo frame, cada objeto é inflado até encher a tela e as
posições relativas são inventadas; com uma câmera só, a escala relativa (esfera de raio ~870
× quad de 46 unidades) é preservada. `SCNUNION=1` passou a ser o default (`SCNUNION=0` volta
ao antigo). **Frame do nível (400) é byte-idêntico nos dois modos** (63.8% de tinta, 4096
cores, PNG de 371866 bytes nas duas rodadas) — os draws do nível são pedaços de uma mesma
superfície e a bbox acumulada dá a mesma caixa → sem regressão no que o card pai fechou.

## 5. Regressão / estado do frame do nível (item 3, ainda aberto)

`present 400`: 63.8% de tinta, 4096 cores, mean (118.0,114.3,110.4), bbox [4,0..1276,716]
— igual ao card pai (64.0%). Os ~36% de preto continuam sendo margem do fit `*1.15` sobre a
bbox do nível inteiro + ausência de passe de céu naquele frame. Não foi tocado aqui (o card
manda olhar depois); fica como item aberto.

Menu (present 300–340) continua com `ui=11` draws na grade de 1/16 px
(`raw x=[-0.5 20479.5] y=[-1 15359.5]`, exatamente 16 sub-pixels por pixel): a mudança não
mexeu no caminho que já funcionava.

## 6. Knobs novos

| knob | efeito |
|---|---|
| `ANAT=<p0>[,<p1>[,<max>]]` | anatomia por draw: site do guest, alvo/tex/vs/ps/decl/fvf, decl elemento a elemento (usage/usageIndex/type/method), faixa do campo de posição em todo o stream, dwords crus dos 3 primeiros vértices, `vsk c0..c3`, últimos uploads de constantes |
| `GATE=<present>` | por que o caminho de cena não pegou o draw, condição por condição |
| `SCNUNION=0` | volta à câmera por declaração (default = união do frame) |
| `DECL3D=0` | volta a deixar a magnitude classificar tudo (A/B) |

## 7. Lição

"Coordenada grande" não é espaço: a declaração D3D9 é. E um caminho de render que devolve
`0` em silêncio (bbox degenerada → sem câmera) faz um heurístico de último recurso parecer
a causa. Antes de acusar o heurístico, instrumentar o gate e medir a bbox.
