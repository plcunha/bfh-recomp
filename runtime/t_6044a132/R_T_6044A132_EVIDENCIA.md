# t_6044a132 — a declaração 0x300169d0 é REAL: a posição é MULTI-STREAM e o shim só lia o stream 0

Binário/probe desta rodada: `/tmp/bfh-e10probe` (sondas `DECLRAW`, `DECLSTAT`, `STRMLOG`),
`/tmp/bfh-e12` (diagnóstico de caminho `PDRAW`) e `/tmp/bfh-e13` (o conserto).
Fonte: `/root/bfh-work/bfh-runtime/com.c` (o mesmo `com.c` do `bfh-recomp/runtime/t_e04b4821/src/com.c.t_e04b4821.c`
+ os hunks novos desta rodada). Logs crus: `runtime/t_6044a132/logs/A1..A5_*`.

---

## 1. RESPOSTA À PERGUNTA 1: `0x300169d0` **é** uma D3DVERTEXELEMENT9 de verdade

`DECLRAW=*` despeja o objeto COM e os bytes dos elementos no primeiro draw de cada declaração.
No present 760 (A2):

```
[declraw] decl=0x300169d0 valid=1 iface=9 ref=1 flags=0x2 size=48 ep=0x387e2d00
          vtw=0x300014b0 vtvdecl=0x300014b0
[declraw]   obj words: [-16]=0x00000001 [-12]=0x00000002 [-8]=0x00000000 [-4]=0x00200009
            [+0]=0x300014b0 [+4]=0x387e2d00 [+8]=0x00000030 ...
```

* `iface=9` = `IF_VDECL` e `vtw == g_vtab[IF_VDECL]` ⇒ é um objeto criado pelo
  **`CreateVertexDeclaration`** do HLE, não um mesh/FVF/outro objeto.
* `size=48` = **5 elementos + `D3DDECL_END`** (6 × 8 bytes).
* `MR32(d+4)` é o ponteiro da **cópia** dos elementos que o `CreateVertexDeclaration` fez
  (`gbuf_alloc(bytes)` + `memcpy`), exatamente o mesmo layout do caso `0x30002a00` que já lia certo.

Os 48 bytes e o que cada elemento diz:

```
ep+00: 00 00 00 00 06 00 00 00   st=0 of=0  ty=6  me=0 us=0  ui=0   POSITION0  SHORT2
ep+08: 00 00 04 00 01 00 05 00   st=0 of=4  ty=1  me=0 us=5  ui=0   TEXCOORD0  FLOAT2
ep+16: 01 00 00 00 00 00 00 01   st=1 of=0  ty=0  me=0 us=0  ui=1   POSITION1  FLOAT1  (STREAM 1)
ep+24: 02 00 00 00 03 00 00 02   st=2 of=0  ty=3  me=0 us=0  ui=2   POSITION2  FLOAT4  (STREAM 2)
ep+32: 03 00 00 00 02 00 03 00   st=3 of=0  ty=2  me=0 us=3  ui=0   NORMAL0    FLOAT3  (STREAM 3)
ep+40: ff 00 00 00 11 00 00 00   st=0xFF ty=17  D3DDECL_END
```

**O parser lê os 8 bytes certos** (`ep = MR32(d+4)`, `st=MR16(e)`, `of=MR16(e+2)`,
`ty=MR8(e+4)`, `me=MR8(e+5)`, `us=MR8(e+6)`, `ui=MR8(e+7)`). O erro não está no ponteiro
nem no formato de 8 bytes: está na regra

```c
if (st != 0) continue;          /* stream 0 only */
```

que **descarta três dos quatro streams** — e a posição deste passe é repartida entre eles.

Comparação (mesma sonda) com a declaração BOA de 24 bytes — ela aparece como `0x30016a70`
nuns runs e `0x30014480` noutros (o alocador do HLE muda o endereço; os BYTES são os mesmos,
ver `logs/A1_good_decl_0x30014480.txt`):

```
[declraw] decl=0x30016a70 (== 0x30014480 no A1) valid=1 iface=9 size=40 ep=0x388a0940
ep+00: 00 00 00 00 04 00 00 00   st=0 of=0  ty=4 us=0/0   POSITION0 D3DCOLOR
ep+08: 00 00 04 00 00 00 00 01   st=0 of=4  ty=0 us=0/1   POSITION1 FLOAT1
ep+16: 00 00 08 00 02 00 00 02   st=0 of=8  ty=2 us=0/2   POSITION2 FLOAT3
ep+24: 00 00 14 00 04 00 03 00   st=0 of=20 ty=4 us=3/0   NORMAL0   D3DCOLOR
```

Isto é: a 24 bytes declara a MESMA posição (POSITION0/1/2 + NORMAL0) mas **tudo no stream 0**
(xz empacotado 16.8, y float×256, normal empacotada). A 12 bytes usa os mesmos usages em
streams separados. O `scn_decode` do shim (o hack "packed") funcionava por acidente: acertava
a 24 bytes porque todos os elementos caíam no stream 0.

## 2. O que há em cada stream (STRMLOG, primeira linha do decl 0x300169d0, present 760)

```
[strmlog] decl=0x300169d0 stride0=12 nv=4095 pt=4
  s0 vb=0x30018f70 valid=1 size=33468 data=0x39436040 off=0 stride=12 v0..2: 000000000000000000000000
                                                                    |010000000000003c00000000
                                                                    |020000000000803c00000000
  s1 vb=0x300191b0 valid=1 size=11156 data=0x39467c00 off=0 stride=4  v0..2: |00005543 |00005643 |00005643
  s2 vb=0x30018f10 valid=1 size=94768 data=0x3941ee00 off=0 stride=16 v0..2: 16 bytes zeros cada
  s3 vb=0x30019210 valid=1 size=33468 data=0x3946a7c0 off=0 stride=12 v0..2: |3a3105bdabba7f3f3a31053d ...
```

* **s0** (stride 12 = 2789 vértices) = `{u16 x, u16 z, float u, float v}`:
  `01 00 | 00 00 | 00 00 00 3c | 00 00 00 00` ⇒ x=1, z=0, u=0.0078125=1/128, v=0.
  Medido sobre os 4095 vértices do draw (DECLSTAT): `u16@0 ∈ [0..32]`, `u16@2 ∈ [0..22]`,
  `f32@4 ∈ [0..0.25]` (= x/128), `u16@10 ∈ [0..15920]` (= v como float, z/128).
* **s1** (stride 4 = 2789 floats) = `0x43550000 = 213.0`, `0x43560000 = 214.0` ⇒ **a altura y**
  em unidades de mundo (dentro da faixa do nível, 113.9..217).
* **s2** (stride 16, FLOAT4) zeros no começo — não entra na posição.
* **s3** (stride 12, FLOAT3) = `(-0.0325, 0.99914, 0.0325)` ⇒ normal unitária.
* Os quatro streams estão **ligados** e o s1 MUDA de draw para draw (VB 0x300190f0 /
  0x300191b0 / 0x30019330 nos `[scat]` do A4) — é o buffer de alturas de cada patch.

O draw é **indexado** (`ntri=5120`/`11264`, `DrawIndexedPrimitive`), e o caminho do HLE
espalha os índices em chunks de 1365 triângulos (`nv=4095`) — por isso os `[tri]` aparecem
como 30 “draws” de 4095/3075/1025 vértices.

## 3. Consequência medida (baseline A1, present 850, binário = E10)

Com `p_off=0 p_type=6` a posição saía `(int16@0, int16@2, 0)` = `(x, z, 0)`: a malha
**deitada no plano z=0**, sem altura.

```
[tric] 30 draws (chunks) de decl=0x300169d0 em rt27:
  22 deles sub1px=1365/1365, sum_px 141.9 .. 374.0
  o melhor: draw#68 sum_px=2087.9, draw#84 sum_px=1693.6
  ndc global [-0.091..0.000] x [-0.030..0.228]
md5 frame_0850.png = 71da44385f94e33e55d21c60c81cc039   (= E10, inalterado)
```

## 4. O conserto (na LEITURA, não no consumidor)

Três hunks em `com.c`:

1. **`SetStreamSource` guarda os quatro streams** (`g_ss_n_vb/off/stride[4]`), não só o 0.
2. **`decl_pos_elems()`** lê os elementos `usage=POSITION` de **qualquer** stream, e
   `decl_pos_multistream()` diz se algum componente está fora do stream 0.
3. No espalhamento do `DrawIndexedPrimitive` (o caminho vivo), cada vértice espalhado
   recebe também a **posição completa**: `x,z` do POSITION0 (SHORT2, índice da grade) do
   stream 0, `y` do POSITION1 (FLOAT1) do stream 1, e o offset do chunk. `draw_up` consome
   `g_posv[]` no lugar do `scn_decode` — o consumidor (`scn_bb_add`/`cam_bb_add`/`scn_xform`)
   não muda.

Escala índice→mundo: `STRMSCALE=4` (a s0 carrega `u = x/128`; 32 índices×4 = 128 = tamanho do
chunk, e a tabela de offsets de chunk medida no card anterior é `0/128/256/384`).

## 5. Medições — A5 (`bfh-e13`), present 850, mesma config do E10

### 5.1 A escala índice→mundo é MEDIDA, não suposta

`MPOS=1` imprime, por draw, o bbox decodificado e o intervalo de índices:

```
[mpos] present=850 draw#64 decl=0x300169d0 nv=4095 chunk=(0,0) world=[0 188 0]..[128 201  88] idx=[0..32]x[0..22]  S=4
[mpos] present=850 draw#65 decl=0x300169d0 nv=4095 chunk=(0,0) world=[0 183 0]..[256 201 152] idx=[0..64]x[0..38]  S=4
[mpos] present=850 draw#66 decl=0x300169d0 nv=4095 chunk=(0,0) world=[0   0 0]..[512 195 256] idx=[0..128]x[0..64] S=4
[mpos] present=850 draw#67 decl=0x300169d0 nv=3075 chunk=(0,0) world=[0   0 240]..[512 189 512] idx=[0..128]x[60..128] S=4
```

Os índices são **globais** (0..128 numa grade de 128 células) e `S=4` põe os patches exatamente
sobre `0..512` — a união do nível medida pelo próprio jogo (`[scnlvl] mx=(512 217 512)`).
Y fica em 177..214, dentro da faixa do nível (0..217). O `chunk=(0,0)` mostra que o offset de
chunk **não é necessário** para este passe: a origem já vem nos índices.

### 5.2 Cobertura dos 30 chunks de `decl=0x300169d0` em rt27

| | baseline A1 (`p_type=6`) | A5 (`bfh-e13`) |
|---|---|---|
| chunks / tris | 30 / 37.888 | 30 / 37.888 |
| `sub1px` | 31.232 | **3.472** |
| `gt1px` | 6.656 (17,6 %) | **34.416 (90,8 %)** |
| `sum_px` total | 19.986 | **904.083,8** (45×) |
| menor `sum_px` de um chunk | 141,9 | **1.693,5** |
| maior `sum_px` | 2.087,9 | **151.088,6** |
| `ndc` | `[-0.091..0.000]x[-0.030..0.228]` | `[-0.512..0.481]x[-1.165..0.345]` |

10 dos 30 chunks têm `gt1px == nt` (todos os triângulos > 1 px); os 20 restantes ficam entre
96 % e 99 % (o resto é triângulo de borda/`sub1px`).

### 5.3 O frame e os outros alvos

```
[gl] frame rt26@850(32d,32768t): distinct=2518 mean=(12.2,13.3,12.1) bbox=[316,144..944,436]
[gl] frame rt27@850(67848d,1114484t): distinct=4096 mean=(121.7,128.1,127.0) bbox=[0,0..1276,716]
[gl] frame BACKBUF@850: distinct=4096 mean=(121.9,128.3,127.2)
md5 frame_0850.png = 53a29ffaf331215e8e317aadeb28a394     <- NOVO
md5 rt26_0850.png  = 27eab8ad2ac9ecfaab5dd73f42ddb6f5     <- IDÊNTICO ao baseline (o passe de 24 bytes não muda)
png inteiro: 15.397 cores; 18,3 % dos pixels amostrados mudaram vs baseline
cor mais comum depois de preto/branco: (58,64,50) = terreno (baseline: (201,208,217) = céu)
```

## 6. Gate

```
PASS = [tri] dos draws de 0x300169d0 com sum_px > 0 ................ SIM  (30/30, mín 1.693,5 px)
     E gt1px > 80% dos tris ....................................... SIM  34.416/37.888 = 90,8 %
     E frame 850 com md5 != 472e83f0/eb426640/75492172/503e518a .... SIM  53a29ffaf331215e8e317aadeb28a394
     E 0 crash .................................................... SIM  rc=124 (o `timeout`), sem crash
```

Host faults: 15.000+ (o teto de log), a MESMA rajada do pager já nomeada no card
`t_4778d0e3` (`guest eip=0x7005708c`) — não é crash e não muda com este conserto.

## 7. Reprodução

```
TAG=A5P BIN=/tmp/bfh-e13 CLIT=720 ./R_A5P_t6044a132.sh     # variante sem flock (roda em paralelo)
TAG=A5  BIN=/tmp/bfh-e13 CLIT=720 ./R_A5_t6044a132.sh      # variante com flock (fila)
CAMEXTRA=... DECLRAW=* MPOS=1 PDRAW=1 TRIDBG=850 DRAWLOG=850 RTIMG=850 RTDUMP=850
```

Sondas novas em `com.c` (todas inertes sem env):
`DECLRAW=<decl|*>` (objeto COM + bytes dos elementos + 4 vértices),
`STRMLOG=<decl|*>` (VB/tamanho/offset/stride/dados de cada stream),
`MPOS=1` (bbox por draw da posição decodificada), `PDRAW=1` (caminho que chamou draw_up).

## 8. Hunks desta rodada (em `com.c`)

1. `SetStreamSource` guarda **os quatro** streams (`g_ss_n_vb/off/stride[4]`).
2. `decl_pos_elems()` + `decl_pos_multistream()`: leem os elementos `usage=POSITION` de
   qualquer stream e dizem se a posição é multi-stream (`npe`, `maxs`).
3. `posv_fill()`: posição do vértice = x,z do POSITION0 (SHORT2, índice × `STRMSCALE`) do
   stream 0 + y do POSITION1 (FLOAT1) do stream 1 (+ offset de chunk).
4. No espalhamento do `DrawIndexedPrimitive` (e no `DrawPrimitive`), cada vértice espalhado
   preenche `g_posv[]`; `draw_up` consome `g_posv[]` no lugar do `scn_decode` quando
   `g_posv_n == nv`. O consumidor (`scn_bb_add`/`cam_bb_add`/`scn_xform`) **não muda**.
`STRMSCALE=<n>` troca a escala (default 4, medido acima); `DECLRAW/STRMLOG/MPOS/PDRAW` são só sonda.
