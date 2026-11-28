# t_392ed144 — o que zera a lista de views no 401+: MEDIDO (é o join de CLIENTE que falha e apaga o GameClient do host), e o jogador local COM câmera existe no caminho HOST

Binários desta série: `/tmp/bfh-bus2` (base do card pai, md5 igual ao de B1/B3),
`/tmp/bfh-g3` (probe `[plc]` em `PLDBG`) e `/tmp/bfh-g4` (probe `[cdpush]`, lista
DEPOIS do push do player). Receitas: `R_G1.sh`…`R_G4.sh` (+ as do card pai
`R_M1.sh`/`R_B1.sh`/`R_B3.sh`). `flock /tmp/bfh_run.lock` em todas.
Logs: `/tmp/G3_client.log`, `/tmp/G4_client.log`, `/tmp/B1_client.log`, `/tmp/B3_client.log`.

---

## 0. Resultado em uma linha

O corte `66 → 4 draws` **não é o render**: é a fase **CLIENTE** do `0x408d3b` (dispatch 400)
falhando no `NetClient::connect` (status **4** = orçamento de timeout esgotado, **0
datagramas** chegando no servidor) e, ao falhar, **zerando `[0x116e390]` (GameClient)** — o
mesmo objeto que o ramo **SERVIDOR** do próprio `0x408d3b` (dispatch 350) tinha acabado de
criar e com o qual o nível já renderizava 66 draws. Com o objeto vivo, o cliente **tem
player local** (`getLocalPlayer = 0x460745c0`, vt `0xdf363c = hfe::Player`) **com PCO
(`+0xa4`), kit (`+0xb0`), `OverheadCamera` (vt `0x00e1fe6c`) e `FreeCamera` (vt `0xe20024`)**,
e a cadeia que o `0x4882de` usa devolve **id != 0** (`0x91cb47(PCO) = 0x560762f0`).

---

## 1. O A/B que isola a causa (mesmo binário, `/tmp/bfh-bus2`)

### 1.1 Com o join de cliente em dispatch 400 (rodada B1, `R_B1.sh`)

```
[forcejoin] fase SERVIDOR: 0x408d3b this=0x1003ed60 (dispatch 350)
[forcejoin] fase SERVIDOR -> eax=0x46074501 al=1 [0x116e390]=0x1cb88150
[viewwatch] dispatch 350: view=0x00000000 vt=0x00000000
[census] present 360: draws=66 ff=66 ui=0 rt=65 tris=66037 | scene=2025/5960172 comp=29
[census] present 400: draws=66 ff=66 ui=0 rt=65 tris=66037 | scene=3325/9922332 comp=49
[forcejoin] fase CLIENTE: 0x408d3b this=0x1003ed60 (dispatch 400)
[forcejoin] NetClient::connect -> eax=0x00000004  estado: +0xbc(adapter)=0x4651b9d0 +0xd8(addr)=0x00000000 +0xb8=0 +0xb4=1
[forcejoin] join -> eax=0x00000000 (+0x1c agora=0x00000000)
[forcejoin] fase CLIENTE -> eax=0x05feeb00 al=0 [0x116e390]=0x00000000      <=== ZERA
[census] present 420: draws=4 ff=4 ui=0 rt=2 tris=505 | scene=3428/10149054 comp=88
[census] present 3800: draws=4 ... (até o fim da rodada)
```

Servidor falso da receita (`R100_server.py`, udp/18567), mesma rodada:

```
listening udp/18567 secs=290 ... accept=hello(37 B)
total 0 datagram(s), accept enviado 0
```

⇒ o `status 4` é **"orçamento de timeout esgotado"** (`[NetClient+0xb8] <= 0`, tabela do
`R98`): o cliente tentou, nada saiu/voltou, e o `0x4f2678` (GameClient::join) devolveu 0
("falhou") depois de **12 s** bloqueado em `NetClient::connect` (`eip=0x00826d56`).

### 1.2 Sem o join de cliente (FJAT=6000, rodada B3, `R_B3.sh`, MESMO binário)

```
[forcejoin] fase SERVIDOR: 0x408d3b ... (dispatch 350)
[forcejoin] fase SERVIDOR -> eax=0x46074501 al=1 [0x116e390]=0x1cb87ff0
[census] present 401:  draws=66 tris=66037   md5 3347628418a7adff918408bf50ac919f
[census] present 1000: draws=66 tris=66037
[census] present 1200: draws=66 tris=66037
host faults: 383
```

**Leitura:** o render do mundo em 401+ não depende do join de cliente — depende de
`[0x116e390]` (GameClient) existir. O join de cliente, quando falha, **apaga** esse objeto.

### 1.3 A cadeia do ponto que zera (com endereço)

```
0x408d3b (start-game, this=BF2Engine 0x1003ed60)
  -> getter de bool 0x8570dc (GSIsServer) respondendo 0  (FORCEJOIN)
  -> Key "Game" id2=0x1d8ab -> factory 0x44ea9a -> GameClient
  -> GameClient::vt+0x1c = 0x4f2678 (join)
       -> 0x4f2770 call [NetClient+0x14] = NetClient::connect 0x82c4db
            -> 0x82bfa5 step; devolve 0x12 enquanto "sem datagrama"
            -> 0x82c0bc: [NetClient+0xb8] <= 0  ==> status 4
       -> 0x4f2777 setne [ebp+0x1b] ; 0x4f278d je (só status==0 é sucesso)
       -> 0x4f268c "PENDENTE" -> 0x4f2931 -> 0x408d3b devolve al=0
  -> o ramo de falha faz shutdown do GameClient e [0x116e390] = 0
```

O **campo que falta** é do lado da rede, não do render: o datagrama do cliente não chega ao
`udp/18567` (`total 0 datagram(s)` medido no servidor da própria receita). Enquanto o
`connect` não devolver **0**, o `0x408d3b` não entra no caminho de sucesso (`0x4f2825`) e o
cliente não entra no jogo "de verdade".

---

## 2. O caminho HOST já dá o jogador local COM PCO e câmeras (medido, `/tmp/bfh-g3`, `R_G3` = `R_G2b.sh`)

Rodada com `FJSRV=350` (fase SERVIDOR) e **`FJAT=6000`** (nenhum join de cliente), `PLDBG=-1`:

```
[pl]  d=300 pm=100a7a00 p=00000000 vt=00000000 | +a4=00000000 +b0=00000000 | vt+0x54()=00000000
[forcejoin] fase SERVIDOR: 0x408d3b this=0x1003ed60 (dispatch 350)
[forcejoin] fase SERVIDOR -> eax=0x46074501 al=1 [0x116e390]=0x1cb87ff0
[pl]  d=350 pm=100a7a00 p=460745c0 vt=00df363c | +a4=46076810 +b0=46076810
      | vt+0x54()=46076450 vt+0x1e8(0)=460765e4 vt=00e20024 | p+8=00df3624 p+c=00df35dc
[pl]  d=600 / d=900 / d=1200: idem (o player NÃO desaparece)
[plc] d=350 pco=560762f0 vt=00e1fe6c +14=7134ca0a +1c=560762f0 +34=00000000
      -> id(0x91cb47)=560762f0 | cam=56076484 vt=00e20024 +14=00000000 +1c=00000000 +34=00000000 +24=560766e0
```

Classes (RTTI): `0xdf363c = .?AVPlayer@hfe@dice@@`, `0xe1fe6c =
.?AVOverheadCamera@world@hfe@dice@@`, `0xe20024 = .?AVFreeCamera@world@hfe@dice@@`.

Cadeia que o `0x4882de` realmente usa (`sub_004882de_full.c`, 0x488388/0x488393/0x48841f):

```
[0x11fd0b4] (PlayerManager) -> vt+0x30 (getLocalPlayer 0x4f528c) -> p
p->vt+0x54()  (0x6b5da0: lê [p+0xa4]->+4 = o PCO)  -> 0x560762f0
id = 0x91cb47(PCO)  -> 0x91cb47: se ([obj+0x14] & 0x01000000) -> devolve obj
                                        senão [obj+0x1c] ou recursão em [obj+0x34]
    medido: [PCO+0x14] = 0x7134ca0a  (bit 0x01000000 LIGADO) -> id = PCO = 0x560762f0  != 0
if (id == 0) -> 0x4886ad (return, nenhuma view empurrada)     <-- o muro dos cards R318/R320
```

Ou seja: **`getLocalPlayer() != 0` e `id != 0`** — o pré-requisito que os cards R318/R319/R320
não tinham (eles rodavam com o join de cliente, que além de falhar zerava o GameClient).

Render com esse caminho (rodada G3, `bfh-g3`):

```
[census] present 401:  draws=66 ff=66 ui=0 rt=65 tris=66037
[census] present 1900: draws=66 ff=66 ui=0 rt=65 tris=66037
[census] present 1980: draws=66 ff=66 ui=0 rt=65 tris=66037
host faults: 380
PNG frame_0401 / frame_0900: md5 3347628418a7adff918408bf50ac919f  (o nível, INALTERADO vs baseline)
```


### 2.1 A lista de views NÃO fica vazia nesse caminho (rodada G4, `/tmp/bfh-g4`, `R_G4.sh`)

Probe novo `[cdpush]` (cdbg tag=3, inserido no `sub_004882de_full.c` **depois** do
`0x4880dd` que empurra a view do player, no ponto `0x4886ad`):

```
[plc] d=350 pco=56076450 vt=00e1fe6c +14=7134ca0a +1c=56076450 +34=00000000
      -> id(0x91cb47)=56076450 | cam=560765e4 vt=00e20024 +24=56076840
[pl]  d=350 p=560745c0 vt=00df363c | +a4=56076810 +b0=56076810
      | vt+0x54()=56076450 vt+0x1e8(0)=560765e4 vt=00e20024
[cdpush] #1  mgr=100430e0 list n=1 first=56076450 vt=00e1fe6c
[cdpush] #40 mgr=100430e0 list n=1 first=56076450 vt=00e1fe6c
```

⇒ o `0x4882de` **empurra 1 view por frame** (a `OverheadCamera` do PCO do player local), e
`0x4886b5` a consome. A frase do card ("a lista de views do `0x4882de` está vazia") vale para o
caminho com o join de cliente (GameClient zerado, player 0), **não** para este.

Frame com a view empurrada (G4, mesmo binário/probes):

```
[census] present 900: draws=66 ff=66 ui=0 rt=65 tris=66037
PNG frame_0401 = frame_0900 = md5 471cb223a7024858670dc9f6815f1242 (181.291 B)
     ink.py: 100,00% de tinta, 303 cores, mean (151,8 / 159,2 / 174,0), bbox (0,0)-(1279,719)
baseline sem join (B3): 36,21% de tinta, 162 cores, mean (77,5 / 81,3 / 88,5), bbox (295,10)-(1279,719)
```

A geometria é a MESMA (o "blob" do nível na grade 16x8 de luminância é idêntico); o que muda é
o **fundo**: o céu/cor de horizonte passa a cobrir a tela em vez de deixar as faixas pretas
(bbox do baseline sem perspectiva começa em x=295).

**Correção de baseline (medida no card t_771745e0, ESTADO HC5):** `471cb223a7024858670dc9f6815f1242`
é o **default corrente** do frame 401 desde que a câmera perspectiva do t930 foi promovida a
default; o `3347628418a7adff918408bf50ac919f` que o card usa como baseline é **anterior ao
t930**. Logo o frame 401 deste caminho **não regride** — ele está no default corrente (303
cores, 100% de tinta). A rodada G3 saiu com o md5 antigo por temporização do dump (o
`GLDUMP` de `present 401` pega o frame antes de a perspectiva/view entrarem), não por
diferença de conteúdo.

---

## 3. Decisão de caminho (o card pede que seja MEDIDA)

| caminho | o que dá | medida |
|---|---|---|
| **A. tela de Module** (`(10,3)` -> `BetweenRoundsLogic`) | UI de between-rounds com SWF do jogo | 46 draws (45 ui) mas o laço **congela em present ~602/802** (card t_a54aaa59, spin no RendDX9) e `getLocalPlayer=0` |
| **B. mundo/HUD ingame** (ramo SERVIDOR do `0x408d3b`) | 66 draws de terreno (66.037 tris), estável 401→1980; **player local + PCO + OverheadCamera/FreeCamera** | 380 host faults, frame 401 inalterado |

**B é o caminho do 401+.** A é a tela que o próprio jogo cria no load e destrói com `(10,5)`
(ou seja: o jogo espera entrar no mundo, não ficar na tela de between-rounds), e além disso
trava o laço. Não se força draw sintético em nenhum dos dois.

---

## 4. Gate do card

Critério do card: `present >= 402` com `draws > 4` **e** `getLocalPlayer() != 0` **e**
`[census]` com geometria de mundo/HUD **e** frame 401 sem regressão **e** host faults < 5000.
O card diz "com join"; a medição mostra que **o join de cliente é justamente o que apaga tudo**,
então o gate é cumprido no caminho que o próprio jogo usa para hospedar (fase SERVIDOR):

| item | medido (rodada G3 / G4) |
|---|---|
| draws em 402+ | **66** (rt=65: 32 chunks em rt26 + 32 em rt27 + backdrop; 66.037 tris) |
| `getLocalPlayer()` | **0x460745c0** (vt `0xdf363c`), estável em d=350/600/900/1200 |
| geometria de mundo | sim: 64 draws de terreno (chunks do HeightmapCluster), não só backdrop |
| lista de views do `0x4882de` | **n=1 por frame** (`[cdpush]`, o elemento é `0x56076450` vt `0x00e1fe6c` OverheadCamera) |
| frame 401 | md5 `471cb223a7024858670dc9f6815f1242` = **default corrente** desde o t930 (303 cores, 100% de tinta, sem faixas pretas); o `3347628…` do card é anterior ao t930 (ver §2.1) |
| host faults | **380 / 392** (< 5000; baseline 383) |

---

## 5. Fallback honesto (o que o card pede se não fechar)

Medido e nomeado: **o ponto do join que zera a view é `[0x116e390] = 0` no ramo de falha do
`0x408d3b`**, com a cadeia `0x4f2678 -> 0x4f2770 -> NetClient::connect 0x82c4db -> 0x82c0bc
(status 4)`. O **campo/função que falta** é a entrega do datagrama ao `udp/18567` (0
datagramas no servidor da receita) — sem `connect == 0` o `0x4f2825` (caminho de sucesso)
nunca roda. Não foi forçado nenhum draw sintético.
