# t_958b2604 — "draw em render target não gera fragmento": o draw GERAVA fragmento, preto com alfa 0

Binário: `/tmp/bfh-t907` (fontes tocadas: `bfh_gl.c`, `com.c`; backups
`bfh_gl.c.t958b2604_probe`, `com.c.t958b2604_scncol`). Scripts `R_TER46.sh`..`R_TER48.sh`.
1 writer (`flock /tmp/bfh_run.lock`).

## 0. Veredito curto

A premissa do card ("nenhum fragmento de `glDrawArrays` chega ao alvo offscreen") **estava errada**, e a
medição que a sustentava era cega: `frame_stats` chama de `distinct=1, ink=0` qualquer alvo em que
**todos os pixels são iguais ao pixel (0,0)**. Um draw que pinta o alvo inteiro **preto sobre um clear
preto** é indistinguível de um draw que não fez nada. Era exatamente esse o caso.

Duas medições fecharam o assunto:

1. **Repro mínimo fora do emulador** (`repro_egl.c`, ~200 linhas, EGL surfaceless + GLES2 + llvmpipe):
   textura por `glTexImage2D(GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, calloc)` + FBO + depth
   renderbuffer 16-bit **compartilhado entre dois alvos**, mesmo `VS_TV`/`FS_TV`, 3 triângulos grandes.
   **Desenha** (o alvo inteiro vira vermelho: `px(0,0)` = `(0,0,255,255)` depois do clear →
   `(255,0,0,255)` depois do draw). Também desenha com FBO único re-anexado (`R_REUSE=1`), sem depth
   (`R_NODEPTH=1`), com `glTexImage2D(...,NULL)` (`R_NULLTEX=1`) e com z=-1/0/0.5. Ou seja: o par
   (textura,FBO) como `metal_create_texture_ex`/`metal_bind_rt` o criam **não tem nada de errado**.
2. **Sonda `GLMINI=1` dentro do backend**, no MESMO FBO do rt26, em quatro etapas com leitura crua de
   pixels (não estatística de cores):

```
[mini] state: depth=1 blend=0 cull=0 stencil=0 scissor=0 dither=1 colormask=1,1,1,1 depthmask=1
       depthfunc=0x203 depthrange=[0.000..1.000] viewport=0,0 1280x720 program=3 isprog_tv=1 rt=26
[mini]1.clear-magenta  px(0,0)=(255,0,255,255) min=(255,0,255,255) max=(255,0,255,255) diff=0/57600
[mini]2.static-triangle px(0,0)=(0,255,0,255)   min=(0,255,0,255)   max=(0,255,0,255)   diff=0/57600
[mini]3.reclear         px(0,0)=(255,0,255,255) min=(255,0,255,255) max=(255,0,255,255) diff=0/57600
[mini]4.guest-draw      px(0,0)=(255,0,255,255) min=(0,0,0,0)       max=(255,0,255,255) diff=393/57600
[mini] v0 pos=(-0.2447 -0.4053 -1.0000 1.0000) col=(0.0000 0.0000 0.0000 0.0000) hastex=0 atest=0
```

Etapa 1: o clear escreve. Etapa 2: **um triângulo de tela cheia, dados estáticos, mesmo programa,
MESMO FBO — pinta o alvo inteiro de verde.** Etapa 3: o FBO continua limpo/escrevível. Etapa 4: os
vértices do guest **rasterizam** (393 pixels deixam de ser magenta, `min=(0,0,0,0)`), mas o fragmento
que chega é **(0,0,0,0)** — e o `v0` do array entregue ao `metal_draw_tv` já vem com
`col=(0,0,0,0)`. Não era estado de pipeline, não era FBO, não era depth/blend/cull/alpha test/scissor:
era a **cor do vértice zerada em `com.c`**.

## 1. Causa raiz (com.c, `draw_up`, ramo `scn`)

O passe de cena calcula um sombreado por profundidade e escrevia **direto nos campos do vértice**:

```c
if (scn){
    ...
    float sh = 1.20f - 0.85f * zc;
    out->r = sh * 0.82f; out->g = sh * 0.86f; out->b = sh * 0.95f;
    out->a = 1.f;                       /* <- escreve out->* */
} else if (uiunit){ ... } else { ... }
out->r = col[0]; out->g = col[1]; out->b = col[2]; out->a = col[3];   /* <- tail do else SOBRESCREVE */
```

O tail do `else` roda **incondicionalmente** e reescreve a cor a partir de `col[]`, que veio de
`decl_fetch(o + c_off, c_type, col)` — e a declaração do mundo (`0x3000f340`) **não tem elemento
COLOUR**, então `col[]` é `(0,0,0,0)`. Resultado: o mundo era desenhado com a geometria certa e
**preto com alfa 0**, sobre um alvo limpo em preto. Daí "nenhum fragmento".

Fix (3 linhas): a cor do passe passou a ir por `col[]`, que é a única fonte que o tail respeita.

## 2. Prova depois do fix (TER47, present 395/400/401)

`RTDUMP` (leitura do alvo inteiro, `metal_tex_stats` → `metal_read_texture`):

```
antes  (TER45)  rt26@400: distinct=1    nonuniform_px=0/57600      mean=(0,0,0)        bbox=[0,0..0,0]
depois (TER47)  rt26@400(32d,32768t): 1280x720 distinct=178 nonuniform_px=10953/57600 (19.0%)
                     mean=(39.2,41.1,45.2) bbox=[432,24..848,696]
depois (TER47)  rt27@400(33d,33268t): 1280x720 distinct=302 nonuniform_px=11077/57600 (19.2%)
                     mean=(39.5,41.4,45.5) bbox=[0,24..848,716]
depois (TER47)  BACKBUF@400: distinct=4096 nonuniform_px=57599/57600 (100.0%) mean=(176.4,162.3,148.7)
```

E o `postdraw` imediato ao draw (mesma leitura, agora com significado): `distinct=87..113` em vez de 1.

- rt26: **de 1 cor para 178 cores**, 19% dos pixels com tinta, bbox de 416x672 px ⇒ o alvo de cena do
  mundo deixou de ser preto uniforme.
- rt27: **de 1 cor para 302 cores**, 19,2%.
- back buffer: 4096 cores, 100% não uniforme (a tela de carregamento que já existia desde o fix do
  `clear_now`).

## 3. Depois do fix da cor: o composite também estava partido (dois bugs achados e corrigidos)

`rt26` passou a ter conteúdo, mas o back buffer continuava **byte-idêntico** ao da rodada
anterior (`md5 e4f663df9122903e8215596b3693e8da`) — logo o composite não pintava nada. Medido com
`COMPDBG=1` (novo), na origem:

```
[comp] present=351 idx=… nv=3 pt=5 stride=24 tex=27 p_off=0 p_type=3 t_off=16 t_type=1 depth=0x11 blend=0x0
  raw v0: bf80199a(-1.00078) 3f802d83(1.00139) 0 1 | uv 0,0
  raw v1: 403ff333( 2.99922) 3f802d83(1.00139) 0 1 | uv 2,0
  raw v2: bf80199a(-1.00078) c03fe93f(-2.99861) 0 1 | uv 0,2
```

Os vértices crus do composite são `(-1,1) (3,1) (-1,-3)`, o **triângulo de tela cheia canônico em
CLIP SPACE**. Dois bugs independentes o anulavam:

1. **Heurística `uiunit` (com.c) sequestrava o composite.** Ela trata `max|x|,|y| > 1.5` como "isto é
   a grade 1/16 px do Flash" e aplica `x*(2/20480)-1`. Com `|x|=3` o triângulo de tela cheia virava
   `x=(-1.0001..-0.9997) y=(0.9998..1.0005)` — **0,5 px no canto superior esquerdo**. Fix: não aplicar
   `uiunit` ao composite (os vértices dele são clip space por construção).
2. **O blit herdava o color mask do guest.** O primeiro override do blit (`metal_draw_tv_blit`) zerava
   `g_blend_key` para desligar o blend — mas `apply_blend()` deriva **`glColorMask` dos bits 14-17 dessa
   mesma chave**, então zerar a chave virava `glColorMask(0,0,0,0)`: o triangle certo, desenhado, e
   **nada escrito**. Fix: `g_blend_key = bl | 0x3C000` (mantém COLORWRITEENABLE, dropa só o blend).

Além disso o blit deixou de herdar `depth`: um `LEQUAL` herdado do passe de UI rejeita todo fragmento
de um blit de tela cheia. `metal_draw_tv_blit()` (bfh_gl.c) é o desenho sintético com depth off.

## 4. TER54: o composite pousa no back buffer (medido)

```
[census] present 400: draws=66 shader=0 ff=66 ui=65 lines=0 rt=65 tris=66037 | scene=3276/9848832 comp=49
[gl] frame rt26@400(32d,32768t): distinct=178 nonuniform_px=10953/57600 (19.0%) mean=(39.2,41.1,45.2)
[gl] frame rt27@400(33d,33268t): distinct=302 nonuniform_px=11077/57600 (19.2%) mean=(39.5,41.4,45.5)
[comp] present=400 idx=66 nv=3 pt=5 stride=24 tex=27 ...      <- o composite e' o ULTIMO draw do frame
[gl] frame AFTERBLIT@400: distinct=303 nonuniform_px=11088/57600 (19.2%) mean=(39.5,41.4,45.6)
[gl] frame BACKBUF@400:   distinct=303 nonuniform_px=11088/57600 (19.2%) mean=(39.5,41.4,45.6)
```

`BACKBUF@400 == AFTERBLIT@400` ⇒ o blit é o último draw e é ele que define o frame. O PNG de present
400 mudou (`md5 6db0f96dc1518cdfb0607dfb43b9c65f`) e agora mostra a geometria do mundo: 2158 cores,
uma cunha clara de ~15% dos pixels (192..224 de intensidade, o sombreado por profundidade) sobre preto.

## 5. O que NÃO está provado / não está fechado

- **Cobertura do passe de cena**: 32768 triângulos pintam 19% dos pixels, numa faixa diagonal
  (rt26 bbox [432,24..848,696]). O frame composto tem 80,7% de preto. Isso é geometria/expansão de
  índice no `draw_up`, não camada GL — próximo card.
- **Camadas do frame**: com o composite a funcionar, o back buffer passou a ser exatamente o alvo
  composto (rt27) e **a tela de carregamento que antes sobrava no back buffer (desenho direto de um
  frame antigo, nunca limpo) deixou de aparecer por cima**. O frame visível agora é o que o guest
  compõe de fato: a cunha da cena sobre preto. Se a UI do menu deve entrar no mesmo alvo composto é a
  próxima pergunta — hoje 65 dos 66 draws do frame vão para rt26/rt27 e só o composite toca o back buffer.
- Em present 401 há **dois** draws classificados como composite (`idx=3 nv=3 pt=5 tex=27` e
  `idx=4 nv=6 pt=4 stride=32 tex=27`); o segundo pinta a tela de preto (`AFTERBLIT@401 distinct=1`).
  Precisa de card próprio (o segundo é o blit real do guest, com 6 vértices, e amostra preto).


## 4. Sondas deixadas no binário

| knob | efeito |
|---|---|
| `GLMINI=1` | experimento escalonado de 4 etapas no 1º draw para RT, com leitura crua de pixels (`[mini]`) |
| `GLRTDBG=1` | (já existia) estado do FBO + `postdraw` por draw |
| `RTDUMP=<presentes>` / `RTLOG=<presentes>` | conteúdo de cada alvo escrito no frame e do back buffer |

`repro_egl.c` (no workspace do card) é o repro mínimo; `R_SHARED/R_NODEPTH/R_NULLTEX/R_REUSE/R_Z`
variam o cenário. Build: `gcc -O1 -o repro_egl repro_egl.c -lEGL -lGLESv2 -lm`.

## 5. Lição de medição

`frame_stats` responde "quantas cores diferentes do pixel (0,0)". Isso **não** responde "o draw
escreveu?". Duas armadilhas medidas nesta rodada: (a) um alvo pintado de uma cor só é reportado como
`distinct=1, ink=0`, idêntico a um alvo intocado; (b) uma cor preta sobre clear preto é invisível para
qualquer estatística de cor. Para separar "não desenhou" de "desenhou invisível" é preciso **limpar
com uma cor de contraste conhecida e ler pixels crus** — é o que `GLMINI` faz.
