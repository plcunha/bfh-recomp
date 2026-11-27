# T08 — Card t_0ff9be44: Camera (0xe1eb3c) = 0 — quem cria e por que nunca é chamada

## Estado medido (T08MEIA2 e T08MEIA3, bin /tmp/bfh-t96a md5 b6f431f8c428403e0b962d76a85e2d1a)

### T08MEIA2 — baseline com FORCEHOST=1 + FORCELEVEL + HEAPSCAN
```
[forcehost] v_arg1 client -> host (ok, 2 arquivos .con reescritos)
[scan] d=1500 vt=00df90a4 total=42   ObjectSpawner
[scan] d=1500 vt=00dfb1f4 total=6    ControlPoint
[scan] d=1500 vt=00dfa5b4 total=62   SpawnPoint
[scan] d=1500 vt=00e06254 total=19   PlayerControlObject
[scan] d=1500 vt=00e1eb3c total=0    Camera: NENHUMA
[census] present 4460: draws=46 ff=46 ui=45 tris=1118 | mat=0 | xform V=0 P=0 W=0
```
Faults: 916, Presents: 226 (até 4460), PNGs: 1cfe5fed/e4f663df

### T08MEIA3 — FORCEVIEW=new com NEWPLAYER_ARG=0 (Player COM soldado)
```
[forceview] PlayerManager(0x100a7990)::createPlayer(arg=0x0) -> 0x203923e0 vt=0x00df363c (Player!)
[forceview] setLocalPlayer -> getLocalPlayer(0x4f528c)=0x203923e0 [pm+0x6c]=0x203923e0
[forceview] player chain: p=0x203923e0 [p+0xa4]=0x20394630 [p+0xb0]=0x20394630
           | vt+0x54()=0x20394270 (ControlObject VIVO)
           | vt+0x1e8(0)=0x20394404 vt=0x00e20024 (view criada, NÃO Camera!)
           | -> vt+0xc(0)=0x00000000 vt=0x00000000 (castTo da view devolve 0)
[scan] d=1500 vt=00e1eb3c total=0   Camera continua 0
[census] present 6000: draws=46 ff=46 ui=45 tris=1122 | mat=0 | xform V=0 P=0 W=0
```

**Breakthrough!** `FORCEVIEW=new` cria um Player FUNCIONAL com `[p+0xa4]=soldado` (antes só dava 0),
e `vt+0x1e8(0)` retorna **um objeto de view** (`vt=0x00e20024`), mas:
- NÃO é uma Camera (`vt ≠ 0xe1eb3c`)
- `vt+0xc(0)` devolve 0
- O objeto view criado não produz SetTransform

## Quem cria a Camera? NINGUÉM — a cadeia está bloqueada por estado de jogo

A cadeia de criação, medida em 9 rodadas (T96A7, T96A8, t10cam1-6, T08MEIA2, T08MEIA3):

```
loadLevel → Game::startLevel (0x51415e) → 
    CameraManager::init? (flag[0x116f62c]=0x16538a00) →   ✓ FUNCIONA
    ... estado de "partida ativa" ← NUNCA ALCANÇADO →
creator 0x0046667d(lê flag[0x116f62c], chama vt+0x108)   → 0 chamadas (6 rodadas)
factory 0x0074e45f(new 0x470)                              → 0 chamadas (6 rodadas)
ctor 0x0074d4e0(seta vt=0xe1eb3c)                         → 0 chamadas (6 rodadas)
Camera vt 0xe1eb3c na heap                                 → 0 presenças (6 rodadas)
```

### Por que 0x0046667d nunca é chamada?
O `cameraManager[0x116f62c]` é um singleton que loadLevel cria. O método vt+0x108 (que seria
`createCamera`) está na vtable do CameraManager, mas **nenhum código despacha esse slot**
no estado atual — ele é chamado pelo código de gameplay/match ativo que nunca roda.

A prova T08MEIA3 é conclusiva: mesmo com `FORCEVIEW=new` criando um Player **com [p+0xa4]
válido** (Soldier/PCO), a `Player::vt+0x1e8(0)` (getView) cria um objeto de view NOVO
(vt=0x00e20024), mas NÃO é uma Camera. O castTo dessa view devolve 0.

## Quem escreve view/projection? NINGUÉM — sem Camera não há SetTransform

O census mostra `xform V=P=W=0` em TODAS as rodadas porque:
1. A coleta de views (`0x4882de`) nunca empurra elementos de 0x90 B para o vetor
   (medido: lista vazia, R318/R320)
2. Sem view registrada, `0x4886b5` nunca chama SetTransform(VIEW/PROJECTION)
3. O FORCEVIEW=level (T96A7/A8) só troca a view do frame para ClientGameLogic,
   que também não tem câmera e entra em laço de HUD (sem presents novos)

### A prova do R320 é cristalina:
```
Player::vt+0x54 = 0x6b5da0 (lê [this+0xa4]→+4, control object)
Player::vt+0x1e8 = 0x6b946a (getView, primeiro tenta [this+0xa4] vt+0xd0,
                    depois [this+0xb0]→+4 (kit) e por fim vt+0x54())
```
Mesmo com `FORCEVIEW=new` dando `[p+0xa4]` e `vt+0x54()` válidos,
`vt+0x1e8(0)` devolve um view object (0xe20024) que **NÃO TEM Camera**.

## Candidatos refutados com evidência

| candidato | endereço | status | por que |
|-----------|----------|--------|---------|
| Player::vt+0x1e8 (getView) | 0x6b946a | **DESCARTA** | Cria objeto vt=0xe20024, NÃO Camera |
| collectViews (0x4882de) | 0x4882de | **BLOQUEADO** | Lista vazia: sem Camera não há view para registrar |
| FORCEVIEW=level/setGameMode | 0x4074b4 | **DESCARTA** | T96A7/A8: entra em laço de HUD, zero presents |
| Flag [0x116f62c]=0 | — | **REFUTADO** | Setado para 0x16538a00 por loadLevel |
| Camera creator(0x46667d) | 0x0046667d | **NUNCA CHAMADO** | Nenhuma vtable o referencia em posição despachada |
| Camera factory (0x74e45f) | 0x0074e45f | **NUNCA CHAMADO** | Idem |
| Camera ctor (0x74d4e0) | 0x0074d4e0 | **NUNCA CHAMADO** | Idem |

## Conclusão para o próximo card

A Camera NÃO é criada porque o código de gameplay que a instancia depende de estado
de partida ativa (match running, player spawnado). O caminho existe:

1. `CameraManager[0x116f62c]` → está vivo (0x16538a00)
2. `CameraManager::vt+0x108` → é o createCamera que chama 0x46667d
3. O despacho desse slot só acontece DENTRO do engine quando a partida está rodando

Solução para o próximo card:
**FORCECAM** — chamar `guest_call_this(c, 0x0046667d, flag[0x116f62c], args, 1)` direto
do win32_ext.c depois do loadLevel, com o cameraManager que loadLevel depositou em
`[0x116f62c]`. Isso contorna o gate de estado de jogo e fábrica a Camera manualmente.

Alternativa: **CGLSRV=1** + RDXKILL (já instrumentado) — faz o engine entrar no ramo
"host/server" onde o código de gameplay ativo cria as câmeras, mas quebra no walk de
sub_701bf22d. RDXKILL contorna o walk mas o stall de present/efeitos continua.

## Gate — NÃO fechado

| critério | resultado |
|----------|-----------|
| HEAPSCAN vt=0xe1eb3c > 0 | ✗ (total=0) |
| xform V≠0 ou P≠0 ou W≠0 | ✗ (V=P=W=0) |
| draws > 46 | ✗ (draws=46, UI/tris de front-end) |
| UNIMPLEMENTED = 0 | ✓ (0) |
| faults < 1000 | ✓ (916-1181) |

## Evidência crua

- T08MEIA2: `/tmp/T08MEIA2_client.log` (35k linhas, 74 presents)
- T08MEIA3: `/tmp/T08MEIA3_client.log` (38k linhas, 100 presents, FORCEVIEW=new)
- Binário: `/tmp/bfh-t96a` md5 b6f431f8c428403e0b962d76a85e2d1a
- PNGs frame 900/1200/1400/1500 em /tmp/match_t08b/ e /tmp/match_t08c/
- Instrumentos: `pool_camera_probe.c` (knobs CAMPROBE/CAMCTOR, OFF por padrão)
  `pool_rdxwrap.c` (knobs RDXPROBE/RDXKILL)
