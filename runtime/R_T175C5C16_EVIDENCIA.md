# t_175c5c16 — o nível é DESMONTADO pelo join forçado do CLIENTE (0x408d3b), não por
# evento do servidor nem por `LevelManager::stopLevel`. Invertida a ordem (join ANTES
# da carga), o nível renderiza 66 draws / 66.037 tris de present 680 a 5.967.

Binário: `/tmp/bfh-xl4` (md5 `c703395540a2a5a0ec2909780e8edf68`, LOADCLK + XLINETGT).
**Nenhuma linha de código mudou neste card** — a rodada é a MESMA topologia do
XL6 do card pai (`/root/bfh-work/bfh-runtime/R_XL1.sh`, ENG3), com **duas variáveis
de ordem** trocadas (`FORCEJOIN_AT=200`, `FORCEJOIN_SRV_AT=350`), `LOADCLK=1`,
`XLINETGT=0`, `FORCEJOIN_SRV2=0`, `CLIT=900`, `nice -n 19`.

Repro: `artifacts_t_175c5c16/R_XL7.sh` (log completo em `XL7_client.log.gz`,
recortes em `XL7_EXCERTOS.txt`).

---

## 1. O que desmonta o nível entre present 700 e 720 (medido, não suposto)

O intervalo 700→720 é o **join forçado do CLIENTE**, que é uma chamada NOSSA
(`FORCEJOIN_AT=400` → `0x408d3b` fase CLIENTE), não um evento do servidor, não
`LevelManager::stopLevel`, não troca de mapa e **não o `FORCEJOIN_SRV2`** (a
rodada XL6 do pai tem `SRV2=0` e desmonta igual).

Ordem medida no `XL6_client.log` (join depois da carga):

```
35986  [forcejoin] fase SERVIDOR: 0x408d3b (dispatch 350)        <- carga do nivel
36519  [loadctl] ENTER ... presents=349
66583  [loadctl] EXIT em 277.3s: eax=0x1 presents=662 -> a carga RETORNOU
66585  [forcejoin] fase SERVIDOR -> eax=0x56908f01 al=1 [0x116e390]=0x1cb8b7d0

69016  [census] present 700: draws=66 ui=0 rt=65 tris=66037      <- NIVEL (mgr 1e07b400)
69489  [rnd] render #51 ... mgr=1e07b400 ... presents=711        <- ultimo frame do nivel
69491  [scnpersp] present=711 draw#64
69494  [forcejoin] fase CLIENTE: 0x408d3b (dispatch 400)         <- AQUI
77488  [forcejoin] join -> eax=0x1 (+0x1c agora=0x56e4a660)
77491  [forcejoin] fase CLIENTE -> eax=0x1004ae01 al=1 [0x116e390]=0x56e487d0
77511  [rnd] render #52 ... mgr=56e48b00 ... presents=712        <- OUTRO Game/manager
77519  [scnpersp] present=712 draw#8
77731  [census] present 720: draws=16 tris=4613
```

Cadeia causal completa:

1. `0x408d3b` fase CLIENTE → `NetClient::connect` + `join self` (log `77488`);
2. o `join` **troca o objeto Game**: `[0x116e390]` `0x1cb8b7d0` → `0x56e487d0`
   (linha `77491`, o próprio wrapper imprime antes/depois na mesma linha);
3. o manager de cena lido por `[0x116f628]` (o objeto que tem `vt+0x14 =
   LevelManager::startLevel 0x51415e` — ver `pool_screen_probe.c`, bloco do card
   t_220eb6a4) passa de `1e07b400` para `56e48b00` no frame seguinte;
4. com isso os draws de cena caem de `draw#64` para `draw#8` e o censo de 66/66.037
   vira 16/4.613 — **o nível fica no manager antigo, que o join descarta.**

Ou seja: o nível não é "descarregado" pelo motor; ele é **deixado para trás** quando
o join constrói o Game do cliente. É consistente com o `[loadctl] ENTER ...
presents=1018` do XL5 (com `SRV2=700`): lá a segunda carga começa **depois** do
desmonte, então nem o `SRV2` nem a carga pós-join são a causa — a causa é o join.

## 2. A/B: com o join ANTES da carga, o nível sustenta (rodada XL7)

Mesmo binário, mesmos knobs. Só a ORDEM muda: `FORCEJOIN_AT=200` (join) <
`FORCEJOIN_SRV_AT=350` (carga do nível). `FORCEJOIN_SRV2=0`.

```
34287  [rdx] EndFrame #199 ... presents=198
34288  [forcejoin] fase CLIENTE: 0x408d3b (dispatch 200)     <- JOIN, present 198
42800  [forcejoin] join -> eax=0x1 (+0x1c agora=0x1c674c50)
42803  [forcejoin] fase CLIENTE -> eax=0x1004ae01 al=1 [0x116e390]=0x1c670270
44773  [forcejoin] fase SERVIDOR: 0x408d3b (dispatch 350)
45449  [loadctl] ENTER ... presents=349                      <- carga DEPOIS do join
78517  [loadctl] EXIT em 285.9s: eax=0x1 presents=665 -> a carga RETORNOU
78519  [forcejoin] fase SERVIDOR -> eax=0x56904f01 al=1 [0x116e390]=0x1cce7600

79078  [rnd] render #2 ... mgr=1e1d7160 ... presents=665      <- nivel no Game do join
80057  [census] present 680: draws=66 ui=0 rt=65 tris=66037
90790  [census] present 1000: draws=66 ui=0 rt=65 tris=66037
146697 [census] present 3000: draws=66 ui=0 rt=65 tris=66037
229909 [census] present 5960: draws=66 ui=0 rt=65 tris=66037
```

- manager `mgr=1e1d7160` **nunca troca**: é o único valor em todos os `[rnd]` de
  present 665 até o fim (o `mgr=00000000` é o render #1 de boot, antes da carga);
- 265 dos 301 censos têm exatamente `draws=66 ... ui=0 ... rt=65 ... tris=66037`;
  os 36 restantes são boot/menu (present 1..340, antes da carga);
- `[pp] HB t=896.2s presents=5967` — o cliente apresentou 5.967 frames, ou seja
  ~5.300 frames consecutivos com o nível montado (o anterior durava 2);
- o cliente está **conectado**: o servidor recebeu 264 datagramas do cliente
  (`XL7_server.log`: `total 264 datagram(s), accept enviado 1`), então o render
  sustentado é pós-join de verdade, não uma sessão isolada;
- `host faults = 10` (os 10 benignos de sempre, < 5000), `0` crash, `0`
  `guest exit`, nenhum `[fatal]` novo; o processo só termina pelo `timeout` de
  900 s do runner (`rc=124`).

## 3. PNG: é a imagem do nível, idêntica à do host (critério do md5 corrigido)

10 frames dumpados (`GLDUMP=680,700,720,780,840,900,1000,1100,1200,1400`), todos
`1280x720`, `distinct=299` cores, `nonuniform_px=57599/57600 (100%)`,
`mean=(151.8,159.2,174.1)` — render 3D real, não tela preta/loading:

```
b3293d9b5825f56c8215a76c633a7b0b  frame_0680.png   (181.291 B)
b3293d9b5825f56c8215a76c633a7b0b  frame_0700.png
b3293d9b5825f56c8215a76c633a7b0b  frame_0720.png
...                                (todos os 10 iguais)
b3293d9b5825f56c8215a76c633a7b0b  frame_1400.png
```

O md5 é **b3293d9b…**, o mesmo do host no gate de TELA — e é o mesmo em 680 e em
1400 porque a câmera é estática (o mundo é re-desenhado igual a cada frame; o
contador `scene=` cresce 1115→344315, o pixels não). O critério "md5 ≠ b3293d9b"
do card pai está errado pela decisão do dono: `b3293d9b` **é** a imagem correta do
nível. Um md5 diferente aqui só apareceria mudando câmera/cena — não é ganho, é
outro conteúdo.

## 4. Gate (este card)

```
unload nomeado                : SIM — join forçado do CLIENTE (0x408d3b, dispatch 400 /
                                present 711) troca Game [0x116e390] e o manager de cena
                                [0x116f628] 1e07b400 -> 56e48b00 (draw#64 -> draw#8)
draws=66 em 402+              : SIM — 265 censos, present 680..5960 (nivel montado de 665
                                a 5967; antes eram 2 frames)
tris≈66037                    : SIM — 66037 exato em todos
presents crescendo            : SIM — 349 (carga) -> 665 -> 5967
0 crash / 0 [fatal] novo      : SIM — 10 host faults (< 5000), nenhum crash
PNG                           : 10 frames, 1280x720, md5 b3293d9b (imagem do nivel,
                                igual ao host) — frame_1400.png anexado
LOADCLK                        : mantido (LOADCLK=1); baseline sem o knob intocado
```

## 5. O que isso muda no caminho

- O `FORCEJOIN_AT=400` (depois da carga) **era** o desmonte: no repro, o join tem
  que vir ANTES do `Game::loadLevel` para o nível nascer no Game do cliente.
- Continua faltando o elo "real": aqui o mapa é carregado pelo **maplist local**
  (fase SERVIDOR de `0x408d3b`), não pelo nome que o servidor manda. O cliente
  está conectado (264 datagramas) e recebe heartbeat/ack, mas nenhum snapshot de
  mundo — o que renderiza é o nível local pós-join.
- Nada de código foi alterado: o ganho é de **ordem de chamada** (knobs), então
  não há regressão possível no baseline (sem os knobs, nada muda).
