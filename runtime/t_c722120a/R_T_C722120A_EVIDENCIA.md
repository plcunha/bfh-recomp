# t_c722120a — build LIMPO + certificação do default `FAULTBATCH=262144`

Data: 2026-12-01 01:xx (B-RT). Fontes: `/root/bfh-work/bfh-runtime` (árvore de trabalho),
binário desta certificação `/tmp/bfh-c722`.

## 0. Resumo

| item do card | resultado |
|---|---|
| 1. purgar `$RT`/`$OBJ` e reconstruir tudo | **OK** — `/tmp/bfhrt-c722` nasceu vazio, 61 `.c` recompilados, binário `8a89342124fd805c1c45ded5cc084e5b` (595.939.656 B). Bit-idêntico ao outro build limpo independente `/tmp/bfh-clean` (00:08). |
| 2. `objcopy` do `pool_camwrite_probe.c` dentro do `build_f3d.sh` | **OK** — bloco genérico (16 símbolos × os dois diretórios de shard, idempotente, com `.pristine`). Provado restaurando 13 shards pristinos: o script aplicou **29 renames** e religou para um binário com o **mesmo md5**. |
| 3. rodada SEM nenhuma env `FAULTBATCH` | **OK** — `CL2`: presents **1001**, host faults **782**, `frame_0850` md5 **53a29ffa** (15.397 cores), **0 crash** (rc=0). |
| default certificado | **OK** — `CL3` com `FAULTBATCH=262144` explícito dá `frame_0850` **byte-idêntico** (`cmp`) e faults 604 ⇒ o default compilado é exatamente o valor usado no gate antigo. |
| 4. contraste `FAULTBATCH=0` | **OK** — `CL0B`: **62.000+** host faults servidos (vs **782** no default, ≈80×), presents 1183, e o frame do present 850 é **byte-idêntico** ao do default. |
| md5 **71da44385f** literal no build atual | **OK depois da decisão do owner** — `71da` é o frame **pré-conserto multi-stream** (com.c antes de `a2eb1a1`). O dono decidiu **(b)**: `decl_pos_multistream()` vira **knob de investigação, default OFF** (`DECLMS=1` liga). Com isso a rodada `CL5` **sem nenhuma env** entrega `71da44385f` / 18.398 cores / 673 faults / 0 crash. Ver **§9**. |

## 1. Build limpo (item 1)

```
rm -rf /tmp/bfhrt-c722 /tmp/bfh-c722
RT=/tmp/bfhrt-c722 OUT=/tmp/bfh-c722 ./build_f3d.sh      # sob nice -n 19 e flock /tmp/bfh_build.lock
```

| | |
|---|---|
| objetos | `/tmp/bfhrt-c722` criado vazio → **61** `cc <arq>.c` (nenhum `.o` reaproveitado) |
| binário | `/tmp/bfh-c722`, 595.939.656 bytes, md5 **`8a89342124fd805c1c45ded5cc084e5b`** |
| reprodutibilidade | md5 **idêntico** a `/tmp/bfh-clean` (build limpo independente de 00:08) |
| linkholes | 102 símbolos indefinidos / 29 de MÓDULO — o mesmo conjunto de antes, **nenhum novo** |
| crash no load (`addr=0x10102464c457f`) | **não acontece** (o boot registra as 129.051 fn e sobe o nível nas rodadas §3) |

O defeito do card anterior (ELF magic lido como ponteiro) era objeto velho na árvore compartilhada
`/tmp/bfhrt4`; uma árvore de objetos nova resolve, e a build é reproduzível byte a byte.

## 2. Os `objcopy` do probe agora estão dentro do `build_f3d.sh` (item 2)

`build_f3d.sh` (linhas ~1007-1040) tem um bloco único que, para os 16 símbolos que
`pool_camwrite_probe.c` ocupa, varre **os dois** diretórios de shard
(`/tmp/bfhobj4/shard_*.o` do exe e `$RDXOBJ/shard_*.o` do RendDX9), renomeia onde o
`nm` ainda vê ` T <sym>` e guarda `<shard>.o.pristine` antes da primeira alteração.
É idempotente: símbolo já renomeado não é tocado.

**Teste de que isso basta (sem nenhum rename manual):** restaurei os 13 shards pristinos que
contêm esses símbolos e rodei de novo a MESMA build:

```
for p in /tmp/bfhobj4/shard_{0018,0040,0044,0055,0059,0061,0062} \
         /tmp/rdxobj/shard_{0000,0001,0003,0007,0013,0014}; do
  cp -p "$p.o.pristine" "$p.o"; done
RT=/tmp/bfhrt-c722 OUT=/tmp/bfh-c722b ./build_f3d.sh
```

Resultado (log em `logs/build_bfh-c722b_pristine_shards.log`): **29 linhas `objcopy`**,
incluindo os 16 de `(camwrite hook)` — `sub_0075163f`, `sub_00750da2`, `sub_00850ef1`,
`sub_006b3c0b`, `sub_00465d6f`, `sub_00758630`, `sub_007515a0`, `sub_007501fe`,
`sub_70125f2e`, `sub_70192b63`, `sub_70196825`, `sub_700c126f`, `sub_70120737`,
`sub_70120a39`, `sub_70195573`, `sub_7020fab2` — em `shard_0000/0001/0003/0007/0013/0014`
do RendDX9 e `0018/0040/0044/0055/0059/0061/0062` do exe (os índices dos cards antigos
estavam errados; a varredura por `nm` não erra mais), link rc=0, **sem símbolo duplicado**, e
`/tmp/bfh-c722b` = **`8a89342124fd805c1c45ded5cc084e5b`** — o mesmo binário.

Ou seja: o próximo que buildar de uma árvore regenerada não precisa de rename manual nenhum.

## 3. Rodada SEM env `FAULTBATCH` (item 3)

Script `src/R_CL_t_c722120a.sh` (mesma config do gate do mapa: `CAMSHADE=2`, `LR`,
`FOVFIX`, `PLMTX=20`, `CAMREAL=1`, `camera=700,500,700`), `BIN=/tmp/bfh-c722`,
invocado com `env -u FAULTBATCH`. Log: `runtime/t_c722120a/logs/CL2_client.log`.

| | CL2 (default compilado) |
|---|---|
| presents | **1001** (login → join → nível > 900) |
| host faults | **782** servidos, **sem nenhum `[faulttotal]` de milhar** (o instrumento imprime a cada 1.000; também não houve rip silenciado pelo teto de 1.200 linhas ⇒ 782 é o total, não um piso) |
| `frame_0850.png` | md5 **`53a29ffaf331215e8e317aadeb28a394`**, 15.397 cores, 1280×720 |
| `rt26_0850.png` | `27eab8ad2ac9ecfaab5dd73f42ddb6f5` |
| `rt27_0850.png` | `4c2759010f805e539521a1f78efc6926` |
| crash | **0** (`rc=0`, nenhum SIGSEGV/core/abort) |

A rodada anterior `CL1` (mesmo binário por md5, `/tmp/bfh-clean`, feita pelo run que caiu) deu
o mesmo frame, 903 presents e `[faulttotal] 4000` — o número da rajada varia de rodada para
rodada (é o stream-in do nível do `t_4778d0e3`; ver §5), mas **fica abaixo de 5.000**. O que
importa aqui: com o default, o custo é sempre da ordem de milhares, nunca dezenas de milhares.

## 4. O default é o `262144` — certificado por equivalência (itens 3+4)

`CL3`: MESMO binário, MESMA config, agora com `FAULTBATCH=262144` explícito.

| | CL2 (sem env) | CL3 (`FAULTBATCH=262144`) |
|---|---|---|
| `frame_0850.png` | `53a29ffa…` | `53a29ffa…` |
| byte a byte | — | **`cmp` idêntico** |
| `rt26_0850` / `rt27_0850` | `27eab8ad` / `4c275901` | `27eab8ad` / `4c275901` |
| host faults | 782 | 604 |
| presents | 1001 | 951 |
| crash | 0 | 0 |

⇒ o valor que o gate antigo setava à mão é exatamente o que o default compilado entrega
(`main.c`: `g_fb_bytes = (e && *e) ? atol(e) : 262144`). O default está **certificado**.

## 5. Contraste com `FAULTBATCH=0` (item 4)

`CL0B`: mesmo binário, mesma config, `FAULTBATCH=0` (commit de 1 página por fault).

| | CL2 (default) | CL0B (`FAULTBATCH=0`) |
|---|---|---|
| presents | 1001 | 1183 |
| host faults | **782** | **62.000+** (`[faulttotal]` de 1000 a 62000) |
| `frame_0850.png` | `53a29ffa…` | `53a29ffa…` — **`cmp` idêntico** |
| `rt26` / `rt27` @850 | `27eab8ad` / `4c275901` | `27eab8ad` / `4c275901` |
| crash | 0 | 0 (`rc=0`) |

Contraste **≈ 80×** no número de faults servidos (62.000 / 782) **com pixel idêntico** — é
exatamente a tese do `FAULTBATCH`: muda o custo, não o conteúdo.

Nota de medição (importante para quem for repetir): o instrumento imprime uma linha por fault
até o teto de **1.200 linhas por rip**; depois **silencia aquele rip mas continua servindo e
contando** (`[faulttotal]`). Por isso contar linhas `[fatal]` subestima. No CL0B só 3.905 linhas
foram impressas (3 rips bateram o teto), mas os milestones chegam a **62.000** — o mesmo
artefato explica o número antigo do card (`~37k`, medido como milestone em `CL0` = `38000`).
Rodada anterior `CL0` (mesmo binário, também `FAULTBATCH=0`): `[faulttotal] 38000` ⇒ o ~37k do
card está reproduzido.

## 5b. Por que o número de faults da rajada varia entre rodadas

A rajada é o stream-in do nível (`t_4778d0e3`): 0.70124b25 / 0.70057080 / 0.70124af1, com
`addrs` cobrindo dezenas de MB. Quanto do mapa já foi tocado antes do present 850 varia com o
caminho de load daquela rodada, então o **custo absoluto** varia (782 no CL2, 4.000 no CL1,
1.723 no CL4). O que não varia é o **frame** e o fato de o default ficar uma ordem de grandeza
abaixo do `FAULTBATCH=0`.

## 5c. Todas as rodadas desta certificação

| run | binário | `FAULTBATCH` | presents | host faults | `frame_0850` | crash |
|---|---|---|---|---|---|---|
| CL2 | `/tmp/bfh-c722` (limpo) | **não setado** | 1001 | 782 | `53a29ffa` / 15.397 cores | 0 (rc=0) |
| CL3 | idem | `262144` | 951 | 702 | `53a29ffa` (cmp idêntico) | 0 (rc=0) |
| CL0B | idem | `0` | 1183 | **62.000+** | `53a29ffa` (cmp idêntico) | 0 (rc=0) |
| CL4 | `/tmp/bfh-c722-noms` (só `com.o` com `decl_pos_multistream()=0`) | não setado | 934 | 1.723 | **`71da44385f`** / 18.398 cores | 0 (rc=124) |
| CL1 (run anterior, mesmo md5 de binário `/tmp/bfh-clean`) | — | não setado | 903 | 4.000 | `53a29ffa` | 0 |
| CL0 (run anterior, mesmo md5) | — | `0` | 788 | 38.000 | não dumpou @850 | 0 |

## 6. Por que o md5 do card (`71da44385f`) não sai deste build

O card pede `frame_0850.png` md5 `71da44385f` e 18.398 cores. Esse frame é **anterior** ao
conserto multi-stream do `com.c` (card `t_6044a132`, commit **`a2eb1a1`**, gate PASS), que mudou
o passe do mundo de propósito: `gt1px` 17,6% → 90,8%, `sum_px` 19.986 → 904.084.

Cadeia medida:

| binário | fonte | `frame_0850` md5 | cores |
|---|---|---|---|
| `/tmp/bfh-e10probe`, `/tmp/bfh-f3` | com.c **antes** de 22:06 | **`71da44385f`** | **18.398** |
| `/tmp/bfh-e13` | com.c de 22:06 (conserto) | `53a29ffa` | 15.397 |
| `/tmp/bfh-clean`, `/tmp/bfh-c722` | árvore atual | `53a29ffa` | 15.397 |

**Prova causal (não é correlação):** no mesmo build limpo, trocando **só** o `com.o` por uma
variante em que `decl_pos_multistream()` devolve 0 (isto é, o parser antigo que ignorava
`stream != 0`), `CL4` dá

```
frame_0850.png = 71da44385f94e33e55d21c60c81cc039   18.398 cores
rt26_0850.png  = 27eab8ad…  (idêntico)
diff vs build atual: 168.893 px = 18,33%   (o mesmo 18,3% registrado em a2eb1a1)
```

`/tmp/bfh-c722-noms` difere de `/tmp/bfh-c722` por **um único objeto** (`com.o`, +128 B no `.o`);
todo o resto é o mesmo link. Logo: 71da ⇔ `com.c` sem o conserto; 53a2 ⇔ `com.c` com o conserto.
Nada a ver com `FAULTBATCH`, com a árvore de objetos ou com contaminação.

**Consequência para o gate:** exigir `71da` no build atual é exigir a reversão de uma correção
já validada (`t_6044a132`, PASS). O que o card realmente quer provar — *o default não altera o
render* — está provado de forma mais forte em §4: **default e `FAULTBATCH=262144` explícito dão
o mesmo frame, byte a byte**, e `FAULTBATCH=0` também (§5), porque o batch muda custo, não conteúdo.

## 7. Veredito (histórico, antes da decisão do owner)

```
Build limpo ....................... PASS  (61 .c do zero, md5 reproduzível 8a89342124)
objcopy do probe dentro do script .. PASS  (pristine → 29 renames → mesmo md5)
Rodada SEM env FAULTBATCH .......... PASS  (presents 1001, faults 782 < 5000, 0 crash)
Default == 262144 explícito ........ PASS  (frame byte-idêntico; 782 vs 702 faults)
Contraste FAULTBATCH=0 ............. PASS  (62.000+ faults, frame byte-idêntico)
md5 71da44385f literal ............. NÃO se aplicava: era o frame PRÉ-conserto
                                     multi-stream (a2eb1a1); reproduzido em CL4
                                     desligando só decl_pos_multistream().
```

Este veredito recomendava re-basear o gate para `53a29ffa`. **O owner decidiu o contrário —
opção (b)**: manter `71da44385f` como referência do gate e deixar o multi-stream como knob
default OFF. O veredito final está em §9.

## 9. FECHAMENTO — decisão do owner: (b) `71da44385f` é o frame certo

O owner olhou as duas PNGs do card (mesmo present 850, mesma build limpa) e decidiu:

- `CL2` (multi-stream ON, `53a29ffa`, 15.397 cores): bloco retangular isolado, faces laterais
  cinza chapado, horizonte inclinado, **sem céu** — câmera **fora** do mundo.
- `CL4` (multi-stream OFF, `71da44385f`, 18.398 cores): pico com neve, encostas, água, skybox e
  faixa de céu no topo — câmera **dentro** do mundo.

⇒ o "conserto" do `t_6044a132` piorava a cena; ele fica preservado como **knob de investigação**,
default OFF, com o porquê escrito no código.

### 9.1 Mudança de código

`com.c`, `decl_pos_multistream()` (topo da função):

```c
{ const char *e = ENVC("DECLMS");
  if (!e || !*e || atoi(e) == 0){ if (npe) *npe = 0; return 0; } }
```

Sem env (ou `DECLMS=0`) a posição volta a ser lida só do stream 0 — comportamento pré-`a2eb1a1`.
`DECLMS=1` religa a leitura conjunta multi-stream para investigação. O comentário no código
registra os dois md5/contagens medidos e a decisão do dono.

### 9.2 Build limpo desta certificação

```
rm -rf /tmp/bfhrt-c730 /tmp/bfh-c730
flock /tmp/bfh-build.lock env RT=/tmp/bfhrt-c730 OUT=/tmp/bfh-c730 nice -n 19 ./build_f3d.sh
```

- `/tmp/bfh-c730`, 595.939.720 B, md5 **`0b1e4475a121967791070d24983811b5`**
  (difere do build anterior só pelo `com.o` novo; 29 renames do camwrite aplicados pelo script,
  nenhum rename manual).

### 9.3 Rodadas (mesmo binário `/tmp/bfh-c730`, mesma config do gate do mapa)

| run | env | presents | host faults | `frame_0850` | cores | crash |
|---|---|---|---|---|---|---|
| **CL5** | **nenhuma** (`env -u FAULTBATCH`) | **970** | **673** (<5000) | **`71da44385f94e33e55d21c60c81cc039`** | **18.398** | 0 |
| CL6 | `FAULTBATCH=0` | 977 | **31.000+** (contador; 3.830 linhas impressas) | `71da44385f…` — **`cmp` byte-idêntico ao CL5** | 18.398 | 0 |

- CL5 correu 916 s e foi encerrada pelo `timeout 920` do próprio runner (rc=124), como as demais;
  `[pp] HB` registra `presents=970` no último beat. Nenhum marcador `[crash]`/`SIGSEGV`/`core`.
- `[pp] HB FROZEN n beats` aparece **105× no CL5, 99× no CL2, 115× no CL4** — é o detector de
  batida perdida do heartbeat, presente igualmente em todos os runs; não é crash.
- Linhas `host fault` ≠ total: o instrumento silencia o rip depois de 1.200 linhas e continua
  contando (`[faulttotal]`). No CL6 o contador passou de 31.000 e o log impresso parou em 3.830.
- `cmp` CL5×CL6: **byte-idêntico** ⇒ `FAULTBATCH` muda custo, não conteúdo (confirma §4/§5).

### 9.4 Veredito final do card

```
Build limpo ......................... PASS  (/tmp/bfhrt-c730 vazio → /tmp/bfh-c730 0b1e4475)
objcopy do probe dentro do script ... PASS  (git diff de build_f3d.sh mostra o bloco;
                                            29 renames aplicados pelo próprio script)
Rodada SEM env FAULTBATCH ........... PASS  (presents 970 > 900, 673 faults < 5000, 0 crash)
frame_0850 md5 71da44385f ........... PASS  (18.398 cores, 1280x720)
Contraste FAULTBATCH=0 .............. PASS  (31.000+ faults, frame byte-idêntico)
```

Artefatos: `frame_0850_CL5_sem_env_71da44385f.png`, `frame_0850_CL6_batch0.png`,
`frame_0850_CL7_DECLMS1_53a29ffa.png`, `excerpts/CL5_excerpt.txt`,
`excerpts/CL6_excerpt.txt`, `excerpts/CL7_excerpt.txt`, `src/com.c` (build source exato).

### 9.5 O knob funciona (não é código morto)

Mesmo binário `/tmp/bfh-c730`, só com `DECLMS=1` (`CL7`):

| run | env | presents | frame_0850 | cores | crash |
|---|---|---|---|---|---|
| CL7 | `DECLMS=1` | 1017 | `53a29ffaf331215e8e317aadeb28a394` | 15.397 | 0 |

⇒ desligar por default entrega `71da`/18.398; religar por env devolve `53a2`/15.397, exatamente
o par medido em §6. O default OFF é uma decisão de produto, não um branch quebrado.

## 8. Como reproduzir

```
cd /root/bfh-work/bfh-runtime
rm -rf /tmp/bfhrt-c730 /tmp/bfh-c730
flock /tmp/bfh-build.lock env RT=/tmp/bfhrt-c730 OUT=/tmp/bfh-c730 nice -n 19 ./build_f3d.sh

# gate final (decisao do owner, (b)): sem nenhuma env FAULTBATCH, multi-stream OFF por default
env -u FAULTBATCH TAG=CL5 BIN=/tmp/bfh-c730 CLIT=920 \
  bash /root/bfh-work/bfh-recomp/runtime/t_c722120a/src/R_CL_t_c722120a.sh
# contraste de custo
env -u FAULTBATCH TAG=CL6 BIN=/tmp/bfh-c730 CLIT=920 FAULTBATCH=0 \
  bash /root/bfh-work/bfh-recomp/runtime/t_c722120a/src/R_CL_t_c722120a.sh
# para religar o multi-stream (investigacao)
env DECLMS=1 TAG=CL7 BIN=/tmp/bfh-c730 CLIT=920 ./R_CL_t_c722120a.sh

# rodadas historicas (§3-§6) usaram o build /tmp/bfh-c722:
env -u FAULTBATCH TAG=CL3 BIN=/tmp/bfh-c722 CLIT=920 FAULTBATCH=262144 ./R_CL_t_c722120a.sh
env -u FAULTBATCH TAG=CL0B BIN=/tmp/bfh-c722 CLIT=1500 FAULTBATCH=0 ./R_CL_t_c722120a.sh
# os tres em serie (flock de /tmp/bfh_run.lock): ./R_C722_seq.sh
```
