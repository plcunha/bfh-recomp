# t_e2e36893 — BFH mundo 10: Camera = 0 apesar de 19 PCO vivos — rastreio completo

Binário: `/tmp/bfh-t09a` (594 993 672 B, md5 `26aacf6c2c7ade30e73a45738694a211`)
PCO ctor: `sub_006ff2c6` (shard_0062.o:23967, shard_0032.o:20578)
Camera ctor: `sub_0074d4e0` (shard_0011.c:24096, shard_0025.c:44324)
Camera factory: `sub_0074e45f` (shard_0005.c:26072, shard_0030.c:38477)
Creator (chama vt+0x108): `sub_0046667d` (shard_0019.c:2617)
Flag `[0x116f62c]`: só é escrito em `sub_004e8f5f` (Game::loadLevel, shard_0016.c:6602)

## Instrumentação criada

`pool_camera_probe.c`: wrapper dispatch_patch para 3 funções-chave.
`build_f3d.sh` SRCS + `main.c` chamam `pool_camera_init()`.

Campos:
- `CAMPROBE=1` instala wrappers de factory, ctor, creator, loadLevel
- `CAMCTOR=1` idem para ctor

## Medições (todas com `R290_pair.sh` pareado, FORCEJOIN_AT=900, seaside_skirmish gpm_tdm)

### t10cam: factory + ctor dispatch_patch + HEAPSCAN
CAMPROBE=1 CAMCTOR=1 HEAPSCAN=e1eb3c,e06254,df90a4,dfa5b4
```
[cam] factory wrapper installed at 0x74e45f
[cam] ctor wrapper installed at 0x74d4e0
[scan] d=1500 vt=00e1eb3c total=0     <- Camera: 0
[scan] d=1500 vt=00e06254 total=19    <- PCO: 19
[scan] d=1500 vt=00dfa5b4 total=62    <- SpawnPoint: 62
```
**Resultado: factory = 0 chamadas, ctor = 0 chamadas, HEAPSCAN Camera = 0**

### t10cam2: criar também wrapper para creator (sub_0046667d)
```
[cam] probe sub_0046667d installed
[cam] factory wrapper installed
[cam] ctor wrapper installed
```
**Resultado: sub_0046667d = 0 chamadas também.**

### t10cam3: medição de [0x116f62c] e engine
```
[cam] PERIODIC engine=0x00000000 flag[116f62c]=0x00000000 view=0x00000000
```
No boot engine=0 é normal.

### t10cam5: wrapper loadLevel (sub_004e8f5f)
A função loadLevel RODA e o flag é setado!

### t10cam6: loadLevel + HEAPSCAN (FORCEJOIN_QUIT=0, SRVT=220 CLIT=300)
```
[cam] loadLevel #1 this=0x160b4d20 [+110]=0 [11df160]=0x1003ef10 [116f62c]=0x00000000
[cam] loadLevel #1 DEPOIS [+110]=2 [116f62c]=0x16538a00 eax=0x00000001
[scan] d=1500 vt=00e1eb3c total=0
[scan] d=1500 vt=00e06254 total=19
[scan] d=1500 vt=00dfa5b4 total=62
```
**Flag [0x116f62c] = 0x16538a00 (ponteiro VÁLIDO na heap!) depois de loadLevel.**
O flag NÃO é o problema — é setado corretamente.

## Resultado final — a parede é real e a causa é nomeada

### O que NÃO é a causa (refutado):
1. `new(0x470)` na factory não falha (a factory nunca é chamada)
2. Flag `[0x116f62c]` == 0 (flag é SETADO corretamente para 0x16538a00)
3. Falta de memória (há PCOs vivos, heap funciona)

### O que foi medido:
1. `sub_0046667d` (creator da Camera, que lê [116f62c] e chama vt+0x108) → **0 chamadas**
2. `sub_0074e45f` (Camera factory, new(0x470)+ctor) → **0 chamadas**
3. `sub_0074d4e0` (Camera ctor, seta vt=0xe1eb3c) → **0 chamadas**
4. `sub_004e8f5f` (Game::loadLevel) → **1 chamada**, flag setado corretamente

### Causa raiz:
A **Camera nunca é criada** porque o caminho de código que deveria criá-la não é executado. Especificamente:

- `sub_0046667d` (em g_fn_addr como slot vtable) **nunca é despachada** — nenhuma vtable existente a referencia numa posição que é chamada
- `sub_0074e45f` (também em g_fn_addr) **nunca é despachada** — idem
- O único código que invoca vt+0x108 de algum objeto são os call-sites da RendDX9 (sub_702970a0), que recebem objetos da cena de render (scene graph da RendDX9), não PCOs

### Hipótese principal:
A criação da Camera não é automática no level load — ela depende de um estado de jogo que não alcançamos como CLIENTE. Os PCO são criados pelo script, mas a Camera de cada PCO precisa ser instanciada por código de gameplay que só roda quando o jogo está num estado específico (jogador spawnado, match iniciado, etc.) — um estado que nunca alcançamos nas rodadas CLIENTE atuais.

### Gate — não fechado
| item | resultado |
|------|-----------|
| `HEAPSCAN vt=0xe1eb3c total > 0` | **NÃO** (0) |
| `[census] xform V≠0 / P≠0 / W≠0` | **NÃO** (V=P=W=0) |
| `draws > 46` com draw de mundo | **NÃO** (draws=11 UI, xform=0) |
| `UNIMPLEMENTED=0` | SIM |

### Recomendação para o próximo card:
A criação da Camera não é uma rotina chamada automaticamente — é um comportamento do PlayerControlObject que depende do estado de jogo. Os caminhos a explorar:
1. **FORCEHOST=1** with server: talvez o HOST crie câmeras (o `if v_arg1 == host` no .con)
2. **Simular o início de partida**: enviar mensagens de rede que façam o cliente acreditar que uma partida começou (marcar estado `inGame` ou similar)
3. **Medir com WATCH** qual função escreve no vetor de câmeras do PCO (se existir um)

O pool_camera_probe.c fica no build como infra permanente (knobs CAMPROBE/CAMCTOR, OFF por padrão) para o próximo card usar.