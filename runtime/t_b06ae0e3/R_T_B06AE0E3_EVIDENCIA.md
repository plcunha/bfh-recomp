# t_b06ae0e3 — FAULTMAP(bitmap committed) + FAULTBATCH numa rodada COM a rajada

Binário das rodadas: **/tmp/bfh-f3** (base = `/tmp/bfhrt_d5f6` + probe FAULTMAP;
build `RT=/tmp/bfhrt_d5f6 OBJ=/tmp/bfhobj4 RDXOBJ=/tmp/rdxobj_g2 DPOBJ=/tmp/dpobj_dpjt OUT=/tmp/bfh-f3 ./build_f3d.sh`,
paridade de buracos de link conferida com /tmp/bfh-f2: 102 indefinidos / 28 de módulo, idênticos).

Scripts: `run_F_b3.sh <fase> <tag>` (cópia do run_F.sh do card pai com LOGDIR
próprio) + `drive.py` (vigia o log e mata cedo rodada SEM rajada).
Logs: `/root/bfh-work/bfh-recomp/runtime/t_b06ae0e3/logs/<TAG>_client.log`.

## 0. Dois bugs do probe achados antes de medir (e corrigidos)

1. **O crash rc=139 "no present 760" das rodadas anteriores era do PROBE, não do guest.**
   O log das rodadas que morriam **termina exatamente no 1000º fault**, na linha
   `[fmap] n=999 ...` que o `faultmap_periodic()` imprime (`g_fl_total % 1000 == 0`).
   Duas rodadas (F_base do card pai e F_b3 deste card, `FAULTPERIOD` ausente) morreram
   assim; com `FAULTPERIOD=0` (novo knob) a MESMA configuração passou de 2500 faults e
   só morreu pelo `timeout` (rc=124). Ou seja: o `[fmap]` periódico derruba o processo
   dentro do handler de SIGSEGV — o guest nunca caiu ali.
2. **`FAULTBATCH` era inerte na faixa da rajada.** O recorte usava só
   `heap_va_bounds()` (VA manager do heap.c) e a faixa 0x59x..0x5fx está na **arena 2 do
   bump allocator** (`bfh_stubs.c`, 0x50000000..0x6D000000) — caía sempre no ramo
   "fora de região = 1 página". Agora `bfh_stubs.c` exporta
   `heap_arena_bounds()` e o handler recorta o bloco na arena. Sem isso o contador não
   mudaria e o card concluiria errado que "batch não serve".

## 1. RESPOSTA (item 1): `bitmap(committed)` na rajada = **NAO**

Rodada `F_b3c` — `FAULTMAP=1 FAULTPERIOD=0`, banco de knobs do card, rajada PRESENTE,
rc=124 (timeout, **0 crash**), presents=776.

| dado | valor medido |
|---|---|
| faults no arena | **> 2000** (último `[faulttotal]` = 2000; 25 rips distintos) |
| buckets de 1 MB com fault | 114 |
| `bitmap(committed)=NAO` | **113 / 114** |
| `bitmap(committed)=SIM` | 1 (0x59500000 — página de OUTRA alocação no mesmo MB; a página que faultou, 0x5959b1d0, não estava) |
| varredura principal | rip 0x…11d23931, n=1200, guest **0x5959b1d0..0x59bbe030**, passo dominante **+4032 B (1050×)** |
| guest eip no teto do FAULTLOG | **0x70124b25** (renddx9 `sub_701245cb`), esp=0x05fee8d0 ebp=0x05fee998 |
| host rip simbolizado (addr2line) | `sub_701245cb` (+0x18cb0931) e `sub_70126491` (+0x1f1add0c) |

Pilha guest do `[faultsum]` (idêntica à do card pai):
`sub_70194109+0x414` → `sub_70297647` → jogo `sub_007bffd6+0x54` → `sub_7021279c` →
`sub_70213a39` → `sub_70126491` → … → `sub_70040524` → `sub_701269c0`.

**Leitura:** NAO ⇒ o runtime **não tem** essas páginas no bitmap de commit: não é bug de
contabilidade (`mem_commit` chegando ao bitmap e falhando o `mprotect`) — é o **caminho
de alocação que não chama `mem_commit`** para o buffer que o present do RendDX9 percorre
(uma página por fault, +4032 B por fault, ascendente). O chamador está nomeado acima
(`sub_701245cb` = o mesmo nó do caminho de present que o card pai atribuiu).

Observação: `[fmap+]` consulta `mem_is_committed()` na **base do MB**, não na página do
fault — é o que explica o único SIM (base do MB comitada por outra alocação). Para a
faixa varrida o veredito NAO é o mesmo nos 113 buckets.

Observação 2: o **endereço inicial da varredura muda por rodada** (aqui
0x5959b1d0/0x59780130; no card pai 0x5bd36130) — é um buffer alocado pelo próprio jogo,
não uma faixa fixa. O que é estável é a assinatura: 1 fault por página de 4 KB,
passo +4032 B (ou +262080 com batch), ascendente, e o guest eip no caminho do present.

## 2. RESPOSTA (item 2): FAULTBATCH=262144 colapsa o contador e mantém o pixel

Rodada `F_b256` — `FAULTMAP=1 FAULTBATCH=262144 FAULTPERIOD=0`, MESMA condição,
rajada PRESENTE, rc=124 (**0 crash**).

| métrica | sem batch (F_b3c) | com batch 256 KB (F_b256) |
|---|---|---|
| host faults na rodada inteira | **> 2000** | **581** |
| `[faulttotal]` (marcos de 1000) | 2 | **0** |
| presents alcançados | 776 (travou na rajada) | **953** |
| varredura | 1200 faults, passo +4032 | **304 faults**, guest 0x59780130..0x5fbc0030, passo dominante **+262080** (=262144−64) |
| md5 frame_0850 | (não chegou ao 850) | **71da44385f94e33e55d21c60c81cc039** |
| md5 frame_0880 | — | **71da44385f94e33e55d21c60c81cc039** |

Gate: **faults 581 < 5000 até o present 900** (rodada terminou em 953) **+ md5 igual
(nos dois frames) + 0 crash (rc=124 timeout)** ⇒ PASSA numa rodada QUE TEM a rajada.
`bitmap(committed)` nos 262 buckets: 261 NAO, 1 SIM (0x59700000, base de MB de outra
alocação) — mesma leitura do item 1.

## 3. RESPOSTA (item 3): A/B explícito do FOVFIX

`FOVFIX=0 FOVFIX_CAP=0` chegam DEPOIS de `FOVFIX=1 FOVFIX_CAP=20` no `$EXTRAK` (o
pair script faz `env $EXTRA`, então o último vence — conferido na ordem montada por
run_F_b3.sh/R_CAMRUN.sh). Duas rodadas, as duas SEM rajada:

| rodada | presents | faults | resultado |
|---|---|---|---|
| `F_nofov`  | 760 | 12 | **rc=139**: `SIGSEGV addr=g_mem+0x100000000` (uma página ACIMA do arena de 4 GB), guest eip=0x0095610d |
| `F_nofov_r1` | 870 (morta pelo vigia, rc=137) | **15** | sem rajada, sem crash |

Censo do stream-in nas duas: present 740/760 com `draws=66 rt=65 tris=66037`
(idêntico ao da rodada com FOVFIX=1) — a janela FOI atravessada. A diferença está no
780: com FOVFIX=1 a lista de draw entries vai a **5119 draws** (F_b256, tris=441099) e a
rajada aparece; com FOVFIX=0 ela **colapsa para 8 draws** e não há rajada alguma.

Leitura: a rajada acompanha o **volume de draws do stream-in** (5119 draws ⇒ varredura de
páginas pelo present), e o `FOVFIX=0` mata a rajada *porque* mata a lista no 780 (o
colapso "view finita" já documentado). Não é "rajada do render" no sentido de
CAMSHADE/knobs de render (o card pai mediu E1 e E10 com o MESMO ~37k), mas o contador
é sensível ao caminho da câmera/projeção. A/B entregue: **FOVFIX=1 → rajada + 776
presents travados; FOVFIX=0 → 0 rajada, 870 presents, e um crash diferente (escrita em
g_mem+4 GB) numa das duas rodadas.**

## 4. Resumo das rodadas

| tag | knobs extras | presents | faults | md5 frame 850 | rc | rajada |
|---|---|---|---|---|---|---|
| F_b3 (bfh-f2) | FAULTMAP | 768 | ~1000 (crash) | — | 139 | não medida (probe caiu) |
| F_b3c (bfh-f3) | FAULTMAP FAULTPERIOD=0 | 776 | >2000 | — (não chegou ao 850) | 124 | **SIM** |
| F_b256 (bfh-f3) | + FAULTBATCH=262144 | **953** | **581** | **71da44…** (= 880) | 124 | **SIM** |
| F_nofov | + FOVFIX=0 | 760 | 12 | — | **139** | não |
| F_nofov_r1 | + FOVFIX=0 | 870 | 15 | — | 137 (morta pelo vigia) | não |

## 5. Gate

**PASS** em `F_b256`, numa rodada QUE TEM a rajada (varredura 0x59780130..0x5fbc0030,
304 faults, passo +262080 = bloco de 256 KB):
`faults 581 < 5000 até o present 900 (rodada foi a 953)` + `md5 frame 850 = 71da44…`
(idem no 880) + `0 crash (rc=124 timeout)`.

## 6. Método / comandos

```
bash run_F_b3.sh base F_b3c        # FAULTMAP=1 FAULTPERIOD=0
bash run_F_b3.sh batch256 F_b256   # + FAULTBATCH=262144
bash run_F_b3.sh nofov F_nofov     # + FOVFIX=0 FOVFIX_CAP=0
```
O caminho do binário nunca entra no argv do shell do worker (o pair script faz
`pkill -9 -f "$BIN"`); `drive.py` mata a rodada cedo (via `/proc/*/comm == bfh-f3`)
quando em present ≥ 830 não apareceu nenhum bucket 0x5b..0x5f, para não gastar 15 min
numa rodada sem rajada.
