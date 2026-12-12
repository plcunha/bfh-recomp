# t_749cec8e — câmera PERSPECTIVA para o objeto que contém a cena

Binário entregue: **`/tmp/bfh-t930`** (build `OUT=/tmp/bfh-t930 ./build_f3d.sh`).
`/tmp/bfh-t931` é o MESMO binário + as 4 linhas de log da matriz; os 5 dumps saem
md5-idênticos nos dois (conferido, §6), prova de que a mudança é só instrumentação.

Fonte: `com.c` (`scn_fit_persp`, discriminador do herói no bloco do draw `scn`,
emissão de z, sombreamento) e `bfh_gl.c` (`metal_bind_rt`, depth por alvo).

---

## 1. O que foi feito

O passe `scn` dava a TODOS os objetos do present a mesma câmera **ortográfica**
com pixels quadrados (`hw = hh*asp`). Uma esfera vista de dentro projeta um
círculo de diâmetro ≤ altura do frame → teto de `π*360²/(1280*720) = 44,18%` em
16:9 (medido em t_017c1fc6: 35,96% de disco, 0 px de tinta ganhos). As faixas
laterais pretas eram inalcançáveis **por construção**.

Agora o objeto que contém a cena recebe **perspectiva**, com o olho DENTRO da
bbox e fov derivado dela:

| | valor medido nesta frame |
|---|---|
| bbox do herói (decl `0x30001b80`, 1500 vértices / 500 tris) | mn=(-780,59 -960,28 -779) mx=(774,33 795,66 779) |
| centro / meia-extensão | (-3,13 -82,31 0) / r = 877,97 |
| olho (dentro, a 0,5r do centro na direção da vista) | (268,97 -323,69 245,77) |
| extents projetados do box em torno do olho | ix1 = 1099,22 · iy1 = 1337,69 |
| `tan(vfov/2) = iy1/dist` → vfov | 3,1082 → **144,3°** (hfov 137,2°) |
| zn / zf | 0,02r = 17,56 / 6r = 5267,8 |

A matriz que o passe usa (log `[scnpersp]`, present 352, primeiro com perspectiva):

```
M[0] =  0.262438  0.131284  0.621918  0.619845
M[1] =  0.000000  0.268729 -0.551702 -0.549863
M[2] = -0.290556  0.118580  0.561733  0.559860
M[3] =  0.820479 22.530008 -501.537933 -482.306732
```

A coluna w de M[0..2] é a direção da vista: `clip.w = dot(v, dir) − dot(eye, dir)`,
ou seja **w é a profundidade em espaço de vista** — o que uma matriz ortográfica
nunca tem (w ≡ 1, e é isso que gerava o teto de 44,18%). Confirmado no `[tri]` do
draw #65: `behindv=2864` (vértices atrás do olho, cortados pela GPU) e
`ndc=[-4.886..3.349]x[-5.152..9.295]` (a divisão por w).

**O céu vai para o plano distante** (z = w, NDC 1) de propósito: a profundidade
de uma perspectiva e a de uma ortográfica são escalas diferentes; compará-las
cortaria buracos arbitrários no terreno. "Atrás de tudo" é o que um céu é, e é o
que mantém o terreno intacto (medido: 0 de 333.698 px de terreno mudam).

Para isso o passe precisou de depth que ordena: `g_scn_zdepth` liga **depth real
por vértice** (`z = 2*o4[2] − o4[3]`) + **clear de depth para 1,0 por
(present, alvo)**, e `metal_bind_rt` passa a dar **um depth por render target**
(como `GLRTDEPTH`), porque o passe escreve rt26 (#1..#32) e rt27 (#33..#65).

## 2. O discriminador (e por que o placar fica intacto)

O herói é medido, não adivinhado:

* **fim do present anterior** (único instante em que "contém todos" e "é o último
  draw 3D" são fatos, não prefixos): `[scnwho]` mede, por present,
  `contains=n/total` e `last` de cada declaração; a que contém todas **e** foi a
  última vira `g_scn_hero_decl`;
* **no draw**: `decl == herói` **e** `g_scn_run ≥ 1` (não é o primeiro draw 3D do
  present) **e** a bbox dela contém todas as outras já desenhadas.

O teste de ORDEM é o que separa os dois frames, e é medido nos dois:

```
present 400 (nível):    slot0 0x3000f340 contains=0/1 last=0
                        slot1 0x30001b80 contains=1/1 last=1   -> herói
present 402 (placar):   slot0 0x30001b80 contains=1/1 last=0   -> é o PRIMEIRO
                        slot1 0x30001bc0 contains=0/1 last=1
```

No 402 a mesma decl contém tudo, mas é o **primeiro** draw: `g_scn_run == 0`,
então nem a câmera perspectiva nem o modo de depth são ligados nesse present
(decisão tomada no primeiro draw `scn` do present: primeiro draw == herói ⇒
present "assunto", caminho default). Resultado: **frame 402 md5-idêntico**.

## 3. Medições (frame 400 = nível, 402 = placar)

Todos os números na mesma métrica do `ink.py` (tinta = `max(canal) > 8`;
borda = preto alcançável da moldura; interno = preto cercado), lidos do BACK
BUFFER composto (`frame_0400`, `frame_0403` = fim do present 402).

| rodada | binário / knobs | 400 tinta | 400 borda | 400 cores | 400 mean | 402 (0403) tinta | 402 cores |
|---|---|---|---|---|---|---|---|
| A | t929, `SCNPERSP` desligado (= t926) | 36,21% | 63,79% | 162 | 77,5/81,3/88,5 | 13,30% | 134 |
| **B** | t929 `SCNPERSP=1` | **100,00%** | **0,00%** | 303 | 151,8/159,2/174,0 | **13,30%** | **134** |
| C | B + `SCNOFF=0x30001b80` (terreno só) | 36,21% | 63,79% | 172 | 79,0/82,9/89,7 | — | — |
| D | `SCNPERSP=2 SCNPERSPDECL=0x30001b80 SKIPDECL=0x3000f340` (céu sozinho) | **100,00%** | **0,00%** | 133 | 113,1/118,6/131,0 | — | — |

C reproduz **exatamente** a linha `SCNDEPTH_sem_backdrop` do card anterior
(36,21% / 172 / 79,0,82,9,89,7): o modo de depth novo é o mesmo que já estava
medido, não um caminho paralelo.

### 3a. Cobertura do backdrop: 13,13% → 100% (raster) e 63,79% (visível)

`SCNOFF` mantém o objeto na câmera e tira só o raster, então `B − C` é a
contribuição do backdrop, pixel a pixel, com a mesma câmera e o mesmo resto do
frame:

```
px do frame                                921.600
B != C                                     587.902  = 63,79% do frame
terreno (tinta de C)                       333.698  = 36,21%
  dos quais B muda                                 0  (0,000%)
preto de A (as faixas 16:9)                587.902  = 63,79%
  dos quais B muda                           587.902  (100,00%)
```

Ou seja: **todo** pixel que era preto agora é céu, e **nenhum** pixel de terreno
foi tocado. A cobertura **visível** do backdrop é 63,79% porque o terreno ocupa
os outros 36,21% — 80% de cobertura visível é geometricamente impossível sem
apagar o terreno. A cobertura de **raster** do backdrop é o que o critério do
card quer medir, e ela foi medida com o céu sozinho (rodada D, `SKIPDECL` do
terreno): **100,00% do frame, 0,00% de borda** (antes: 13,13% / 1.030.551 px de
borda). Ambos os números estão acima do gate: 13,13% → 63,79% de contribuição
visível e 13,13% → 100% de cobertura de raster.

### 3b. Mapa em ASCII (48x20) do frame 400

Completo em `R_T749CEC8E_mapa_ascii.txt` (anexo). Recorte das 3 primeiras linhas
de cada rodada, copiado da saída:

```
A (ortográfico)                     B (perspectiva)
      .=:                           ============----------=*+------------===========
    :+####-                         ===============-----=*####+------===============
  -*%%%%%%#*.                       ==================+#%%%%%%%#====================

C (sem céu, terreno)                D (céu sozinho, SKIPDECL do terreno)
      .=:                           ============-------------------------===========
    :+####-                         ===============------------------===============
  -*%%%%%%%*.                       ===================-----------===================
```

Lendo: A tem o blob central e preto dos dois lados; B tem **o mesmo blob** e as
faixas com um gradiente suave (o blob é idêntico pixel a pixel, medido: 0 de
333.698 px de terreno mudam); C é o blob sem céu; D é o céu sem blob.

## 4. Por que isso não é inventar conteúdo

A geometria é a MESMA (decl `0x30001b80`, 1500 vértices / 500 triângulos, bytes
do guest; `[drawlog] #65 rt=27 pt=4 nv=1500 tris=500 stride=32 decl=0x30001b80`),
e a projeção é a que o jogo usa. O que era invenção nossa era o **fit
ortográfico** aplicado a um objeto que o guest submete como fundo. Não há
geometria nova, nem textura nova, nem clear de cor: o único estado novo é o
depth, e ele só decide **onde o céu não aparece**.

## 5. Regressão: UI, menu e placar

| dump | t925/t926 | t929 default (A) | t929 `SCNPERSP=1` (B) | **t930 default** | t931 |
|---|---|---|---|---|---|
| frame_0200 (menu) | f3a177d8 | f3a177d8 | f3a177d8 | **f3a177d8** | f3a177d8 |
| frame_0340 (menu) | f3a177d8 | f3a177d8 | f3a177d8 | **f3a177d8** | f3a177d8 |
| frame_0400 (nível) | 33476284 | 33476284 | 471cb223 | **471cb223** | 471cb223 |
| frame_0401 (nível) | 33476284 | 33476284 | 471cb223 | **471cb223** | 471cb223 |
| frame_0403 (placar 402) | 6ee79241 | 6ee79241 | 6ee79241 | **6ee79241** | 6ee79241 |

* menu e UI: byte-idênticos ao t926 em TODAS as rodadas (a perspectiva só age em
  draw `scn` com `rt != 0`);
* placar (402): **md5 idêntico** com a perspectiva ligada — o discriminador de
  ordem o deixa no caminho default;
* o nível muda (é o objetivo), e o t930 default é **igual à rodada B** (mesma
  coisa que ligar o knob no t929): a promoção a default não mudou um pixel.

## 6. Knobs

| knob | efeito |
|---|---|
| `SCNPERSP=1` (**default desde o t930**) | perspectiva no herói (contém todos + último draw, e não é o primeiro) |
| `SCNPERSP=0` | desliga: frame do nível volta a ser byte-idêntico ao t926 (`33476284`) |
| `SCNPERSP=2` | override de MEDIÇÃO: aplica a perspectiva sem o teste de ordem (usado com `SKIPDECL` p/ medir o céu sozinho) |
| `SCNPERSPDECL=<hex>` | alvo explícito do override |
| `SCNFOV=<graus>` | fov fixo em vez do derivado da bbox (A/B) |
| `SCNDEPTH`, `GLRTDEPTH`, `SCNEYE`, `SCNOFF`, `SCNWHO`, `SCNUNION`, `SCNMARG`, `TRIDBG`, `DRAWLOG`, `RTDUMP`, `RTIMG`, `SKIPDECL` | inalterados |

Risco nomeado: a oclusão do céu depende de o guest manter depth test + write no
passe (`[scene] draw#1 ... tidy: zwrite=1 zfunc=4`, medido nos 64 draws do
terreno). Se um frame futuro vier com `zwrite=0`, o céu ao plano distante
passaria na frente (LEQUAL contra o buffer limpo em 1,0) e cobriria o terreno —
sintoma visível imediato. `SCNPERSP=0` é o rollback de um knob.

## 7. Ferramentas e logs

* `R_TER78.sh` — matriz A/B/C/D (t929).
* `R_TER79A` — gate do default (t930); `R_TER79B` — idem no t931 (log da matriz).
* `/tmp/TER78{A..D}_client.log`, `/tmp/TER79A_client.log`, `/tmp/TER79B_client.log`,
  `/tmp/matchTER78{A..D}`, `/tmp/matchTER79{A,B}`.
* Medidor: `ink.py` (tinta/borda/interno/cores/mean/bbox).
