# t_c5596296 — qual alvo o composite do present 400 deve amostrar

**Resposta: a fonte atual já é a certa (alvo/textura 27). O `tid=27 … rt=26` do DRAWLOG
não diz "o alvo 26 carrega a textura 27" — o campo `rt=` daquela linha é o alvo
ANTERIOR, impresso antes da atribuição. E `rt26`/`rt27` são dois alvos distintos
(surfaces diferentes: `0x300057d0` e `0x30007ac0`). Nenhum default foi trocado.**

Binário dos A/B: `/tmp/bfh-t927` (= t926 + knob `COMPSRC`), `/tmp/bfh-t928` (= t927 + fix do
`RTIMG`). Default byte-idêntico ao t926 em todos os dumps (`md5 3347628418a7adff…` no 400).

---

## 1. A premissa do card vem de um campo de log lido ao contrário

`com.c`, handler de `SetRenderTarget` (linhas 6963–6986):

```c
uint32_t idx=A(c,1), surf=A(c,2);
if (drawlog_here())
    fprintf(stderr, "  [drawlog] SetRenderTarget idx=%u surf=0x%08x tid=%u type=%u %ux%u rt=%u eip=0x%08x\n",
            idx, surf, MR32(surf+28), MR32(surf+40), ..., g_cur_rt, c->eip);   /* 6965-6971 */
...
if (idx==0 && metal_available()){
    uint32_t tid = MR32(surf+28);                                            /* 6974 */
    g_cur_rt = tid;                                                          /* 6985 */
    metal_set_render_target(tid | ((face & 7u) << 16));                       /* 6986 */
}
```

O `rt=` sai de `g_cur_rt` **antes** de `g_cur_rt = tid`. Logo
`SetRenderTarget … tid=27 … rt=26` significa **"selecionando a textura 27 como alvo (o alvo
anterior era 26)"**, e não "o alvo 26 carrega a textura 27".

A sequência real do present 400 (DRAWLOG=400, `/tmp/matchTER77E`, binário t928) mostra a
atribuição e o estado depois dela nas linhas de `Clear`/`draw`, que leem o valor já atualizado:

```
[drawlog] BeginScene rt=0
[drawlog] SetRenderTarget idx=0 surf=0x30007ac0 tid=27 type=2 1280x720 rt=0     <- alvo passa a 27
[drawlog] Clear count=0 flags=0x7 color=0x00000000 rt=27                         <- confirma 27
[drawlog] SetRenderTarget idx=0 surf=0x300057d0 tid=26 type=2 1280x720 rt=27     <- alvo passa a 26
[drawlog] Clear count=0 flags=0x1 color=0x00000000 rt=26                         <- confirma 26 (só cor)
[drawlog] #1 … #32   rt=26  decl=0x3000f340   (32 draws, 32 768 tris)
[drawlog] SetRenderTarget idx=0 surf=0x30007ac0 tid=27 type=2 1280x720 rt=26     <- alvo volta a 27
[drawlog] #33 … #64  rt=27  decl=0x3000f340   (mesma malha)
[drawlog] #65        rt=27  decl=0x30001b80   (1500 v, 500 tris — backdrop)
[drawlog] Clear count=0 flags=0x2 color=0x00000000 rt=27                         (só Z)
[drawlog] SetRenderTarget idx=0 surf=0x30002470 tid=0  type=1 1280x720 rt=27     <- back buffer
[drawlog] #66        rt=0   tex=27 pt=5 nv=3 decl=0x30002340                     <- composite
[census] 2 offscreen target(s) written this frame: id26=32d/32768t id27=33d/33268t
```

Duas surfaces, dois alvos: `0x300057d0` = textura 26, `0x30007ac0` = textura 27, ambas
1280×720 `type=2` (surface de mip de textura). Os números do próprio card
(`id26=32d/32768t id27=33d/33268t`) batem com esta medição; o "55 draws / 11 draws" do
enunciado não aparece em nenhuma sonda.

## 2. Tabela rt → tinta/cores/mean/bbox (frame 400)

`ab_compsrc.py` (novo, na raiz do `bfh-runtime`), tinta = `max(canal) > 8`:

| imagem                             |  tinta  | cores | mean (r,g,b)             | bbox                       |
|------------------------------------|---------|-------|--------------------------|----------------------------|
| rt26 (RTIMG=400, 32d/32768t)       |  41.76% |  166 | (88.4, 92.7, 101.5)      | (108, 10, 1154, 712)       |
| rt27 (RTIMG=400, 33d/33268t)       |  36.21% |  161 | (77.5, 81.3, 88.5)       | (296, 10, 983, 712)        |
| BACKBUF default (fonte=27)         |  36.21% |  162 | (77.5, 81.3, 88.5)       | (295, 10, 1279, 719)       |
| frame COMPSRC=26                   |  41.75% |  167 | (88.4, 92.7, 101.5)      | (107, 10, 1279, 719)       |
| frame COMPSRC=27 (controle)        |  36.21% |  162 | (77.5, 81.3, 88.5)       | (295, 10, 1279, 719)       |

Diffs (limiar 8, 921 600 px):

```
rt27 bruto     x back buffer (fonte 27):  0.3237%  (2983 px)  -> 1:1 exceto borda/cobertura
rt26 bruto     x frame COMPSRC=26:        0.3957%  (3647 px)  -> 1:1 exceto borda/cobertura
frame fonte 27 x frame fonte 26:         15.9134% (146658 px)  -> a escolha é MATERIAL
frame default  x frame COMPSRC=27:        0.0001%      (1 px)  -> controle passa
```

O único pixel do controle é o canto (1279,719): `COMPSRC` no t927 era override
incondicional, então em frames sem alvo de cena (menus, `g_last_scn_rt==0`) ele injetava a
textura 27 onde o default não injetava nada. No t929 o knob só re-aponta um composite que já
existe (`csrc > 0 && g_last_scn_rt`), o que fecha essa diferença; o default não muda.

## 3. A/B no mesmo binário: o que muda e o que não muda

* `COMPSRC=26` → back buffer == conteúdo do rt26 (tinta 41.75% vs 41.76%, mean idêntico).
* `COMPSRC=27` → back buffer == default (36.21%, mean idêntico, 1 px de borda).
* Logo o composite mapeia a fonte 1:1 (não há tiling/reescala em nenhuma das duas).

**Tinta NÃO é critério.** rt26 tem mais tinta (41,8%) que rt27 (36,2%), e escolher por
"mais tinta" seria repetir o erro do card anterior (o 63,8% era tiling). Aqui a diferença
entre as duas fontes é 15,9% dos pixels, e ela vem de dois fatores que não são qualidade:

1. os dois passes desenham **a mesma malha** (`decl=0x3000f340`, mesmo padrão de chunks
   4095/2049 vértices), mas o rt27 leva **também o backdrop** (draw #65, 500 tris) e um
   `Clear` completo (`flags=0x7`), enquanto o rt26 leva `Clear` só de cor (`flags=0x1`);
2. o fit de câmera deste runtime é recalculado a cada draw sobre o bbox acumulado do
   present, então o passe do rt26 foi enquadrado só com o terreno e o do rt27 com
   terreno+esfera. Parte dos 15,9% é artefato nosso, não diferença do guest.

## 4. Quem amostra o quê (TEXLOG=400,401)

`[texlog]` nos presents 400 e 401 só tem 8 linhas, todas
`stage=0..7 obj=0x00000000 tid=0 site=0x7004b867 fx=0` — o unbind de 8 estágios do
wrapper `0x7004b84e`. Ou seja: **o guest não liga nem a textura 26 nem a 27 pelo device
neste frame**; `g_cur_tex` fica 0 e a textura do composite não é observável por TEXLOG.
Isso não favorece nenhuma das duas fontes — apenas confirma que o fallback do runtime é
quem escolhe. O que a ordem do frame diz é que o composite vem **imediatamente depois do
passe que escreveu o rt27** e imediatamente antes do unbind dos estágios: a fonte natural é
o último alvo escrito, que é o 27.

## 5. Decisão

* **Default mantido**: `g_last_scn_rt` (= 27 no present 400).
* `COMPSRC=<rt>` fica como knob de medição (default OFF), para repetir esta tabela.
* Nada de rt26 aparece no frame composto; rt26 é um passe separado (sem backdrop, clear só
  de cor) que **não é consumido neste present**.

## 6. Correções de instrumento aplicadas

| arquivo | mudança |
|---|---|
| `com.c` | `COMPSRC=<rt>` escolhe a fonte do composite; só re-aponta um composite existente (`csrc>0 && g_last_scn_rt`); imprime `[comp] … COMPSRC=… (last_scn_rt=…)` |
| `bfh_gl.c` / `com.c` | `RTIMG=<present>` **nunca gravava PNG de alvo**: o dump de alvos roda em `com_census_frame()`, antes de `metal_present()` incrementar `g_frames`, então `rtimg_here()` comparava com `present-1`. Agora `metal_tex_stats_at(id, tag, frame)` recebe o present e o `rtimg_here_frame(f)` compara com ele |

Prova de que nada disso mexeu no comportamento: `frame_0400.png` do t926, do t927 e do t928
têm o mesmo `md5 3347628418a7adff918408bf50ac919f`.

## 7. Reprodução

```bash
OUT=/tmp/bfh-t927 ./build_f3d.sh            # COMPSRC
cd /root/bfh-work/bfh-runtime
TAG=TER76A BIN=/tmp/bfh-t927 CLIT=270 SRVT=260 GLDUMP=399,400,401,402 \
  EXTRA="…baseline… COMPDBG=1 DRAWLOG=400 RTDUMP=400 RTIMG=400 RTLOG=400 GATE=400" \
  ./R_TER77.sh                              # script: R_TER76.sh (A/B/C) e R_TER77.sh (dumps+texlog)
python3 inkmap.py  /tmp/matchTER77E/rt26_0400.png /tmp/matchTER77E/rt27_0400.png
python3 ab_compsrc.py
```

Artefatos desta card: `rt26_0400.png`, `rt27_0400.png`, `bb_0400_default_src27.png`,
`frame_0400_default_src27.png`, `frame_0400_compsrc26.png`,
`frame_0400_compsrc27_controle.png`.
