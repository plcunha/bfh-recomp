# t_09a57850 — BFH mundo 9: o spin de `sub_701bf22d` tem causa medida (float bits como `this`) e o `xform=0` é `Camera=0`

Binário de trabalho: **`/tmp/bfh-t09a`** (594 993 184 B, md5 `7f0a2b878a6124445e7bd1b1a4fd3b29`),
construído de `/tmp/bfhrt4` + `/tmp/bfhobj4` + `/tmp/rdxobj` pela árvore atual
(`build_f3d.sh`, que ganhou o wrapper `pool_rdxwrap.c` + o `objcopy --redefine-sym
sub_701bf22d=sub_701bf22d_lifted` em `rdxobj/shard_0015.o`).
`python/bf2/__init__.py` intacto (não tocado).

Rodadas (todas com `R290_pair.sh` pareado — servidor+cliente juntos; rodar o cliente
contra um servidor já consumido dá `FORCEJOIN al=0` e derruba a medição):
`t09pair` (cliente saudável, base), `t09cgl`/`t09kill`/`t09kill0` (`CGLSRV=1` + wrapper),
`t09final` (cliente + `MAPADD` + `HEAPSCAN` de câmera).

---

## 0. Resultado em uma linha

Dois defeitos, duas causas medidas:

1. **`CGLSRV=1` spin** — `sub_701bf22d` (RendDX9, RVA 0x1bf22d) **é chamado com `this`
   (`ecx`→`esi`) = bits de FLOAT**, não ponteiro de objeto: `0x3fff0000` (≈1.99) e
   `0x7f800000` (`+Inf`). O corpo faz `MR32(esi+4)` → `0x7f800004` e anda a memória
   página a página → os 199k host faults. **A 1ª chamada é válida** (`manager=0x18fcd640`,
   `scn=0x703738b4`, faz `DrawIndexedPrimitive` de `0x7001e3e9`); o desync vem DEPOIS.
   Com o `RDXKILL` (skip stack-safe, RET 4) os faults caem **107 779 → 594** — prova que
   a tempestade é exatamente essa caminhada. **Mas a `present` continua parada em ~1040**
   porque o stall do `CGLSRV=1` também está na CARGA (D3DXCreateEffect/level-load), não
   somente neste walk.

2. **`xform V=P=W=0` (os dois caminhos)** — medido com `HEAPSCAN` na heap inteira:
   **`Camera` (vtable `0xe1eb3c`) = 0.** Existem **19 `PlayerControlObject`** (`0xe06254`)
   e **62 `SpawnPoint`** (`0xdfa5b4`), mas **nenhuma `Camera`**. Sem Camera não há
   view/projection → nenhum `SetTransform(VIEW/PROJECTION)` chega ao renderer →
   `xform` nunca sai de 0. Bate com o R381 (`PCO=19, Camera=0`).

---

## 1. Baseline reproduzido (o card pedia comparar contra isto)

`t09pair` (cliente, sem `CGLSRV`, servidor pareado, `FORCEJOIN_AT=900`):

```
[forcejoin] fase CLIENTE -> eax=0x1004ad01 al=1 [0x116e390]=0x15cc26f0
[forcelevel] Game::loadLevel(0x4e8f5f) this=0x160b6e30 -> eax=0x00000001 al=1 | depois [+110]=2 [+9c]=0 [+1bd]=0
[script] vt+0x18 ... path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x19af0400
[census] present 3980: draws=46 shader=0 ff=46 ui=45 lines=1 rt=0 tris=1060 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
host faults: 843
```

Isto é **o baseline do card** (`draws=46 xform=0`; tris 1060 vs 1120 — ruído de rodada).
PNG `frame_1400/2000/2600 = e4f663df9122903e8215596b3693e8da` (o mesmo de sempre — não é
o mundo). `[hle] UNIMPLEMENTED` = **0**.

> Nota honesta sobre o "1702 ObjectTemplate.create" do card pai: aquelas linhas só
> aparecem com **`LINEDBG`** ligado (são o `[line] #N ... -> eax=` do executor). A
> receita do card NÃO liga `LINEDBG`, então `grep ObjectTemplate.create` dá 0 — não é
> regressão, é instrumento desligado. O `GamePlayObjects.con` É aberto e lido (linha
> `[script] vt+0x18 ... GamePlayObjects.con -> 0x19af0400` acima).

---

## 2. O spin do `CGLSRV=1` — causa raiz (wrapper RDXLOOP)

### 2.1 A instrumentação

`build_f3d.sh`: `objcopy --redefine-sym sub_701bf22d=sub_701bf22d_lifted` em
`$RDXOBJ/shard_0015.o`; `pool_rdxwrap.c` ocupa `sub_701bf22d` e chama o corpo liftado.
Knobs (todos OFF por padrão):
- `RDXPROBE=<n>`: imprime `this`(`esi`), `scn=[esi+4]`, `scn_vt`, bytes `+0x354`/`+0x40a`.
- `RDXKILL=<n>`: a partir da chamada `<n>`, pula o corpo com RET 4 stack-safe
  (`POP32(eip); esp+=4`) — o caller fez `PUSH32(arg); PUSH32(0x701262bb)`, então pular
  tem de reproduzir o `ret 4` do corpo.
- `RDXZEROFLAG=1`: força `byte[scn+0x354]=0` (faz o corpo ir para a saída de cena vazia
  `L_701bf7b9`).

### 2.2 A medida (`t09cgl`, `CGLSRV=1 RDXPROBE=50`): 107 779 faults, 17 presents

```
[rdx] sub_701bf22d calls=0 manager=0x18fcd640 scn=0x703738b4 vt=0x70120346 +354=115 +40a=111   <- VÁLIDO
[rdx] sub_701bf22d calls=1 manager=0x3fff0000 scn=0x00000000 vt=0x00000000 +354=255 +40a=255   <- LIXO
[rdx] sub_701bf22d calls=2 manager=0x3fff0000 ...  (idem)
[rdx] sub_701bf22d calls=4 manager=0x7f800000 ...  (= +Inf em float)                          <- LIXO
... até calls=49, todas 0x7f800000
```

`0x3fff0000` e `0x7f800000` são **padrões de bit de float** (≈1.99 e +∞), não ponteiros
da heap (`0x10000000..0x60000000`). `MR32(0x7f800004)` cai fora → host fault. O
`sub_70125f2e` (o walk de objetos de render, shard_0014.c:157192 `L_70126296`) passa
esses valores como `ecx`/`this` de `sub_701bf22d` — ou seja, ele está lendo **dados de
float (matrizes/vértices) como se fossem uma lista de ponteiros de objeto**.

### 2.3 A prova de que É este walk (RDXKILL)

`t09kill` (`CGLSRV=1 RDXPROBE=8 RDXKILL=1` — deixa a 1ª chamada rodar, pula o resto):

```
== faults: 594        (era 107 779)
```

`t09kill0` (`RDXKILL=0` — pula TODAS): `faults: 590`, e as 3 chamadas logadas ficam
**todas válidas** (`manager=0x18fbae00` em todas):

```
[rdx] sub_701bf22d calls=0 manager=0x18fbae00 scn=0x703738b4 vt=0x70120346 +354=115 +40a=111
[rdx] sub_701bf22d calls=1 manager=0x18fbae00 ... (válido!)
[rdx] sub_701bf22d calls=2 manager=0x18fbae00 ... (válido!)
```

**Leitura:** quando o CORPO não roda, a lista fica válida; quando roda, ele/algum filho
**corrompe o iterador** e as chamadas seguintes viram float. Logo o desync nasce DENTRO
de `sub_701bf22d` (ou numa chamada sua), não na montagem da lista.

### 2.4 O spin do walk NÃO é o único stall do `CGLSRV=1`

Mesmo com `RDXKILL=0` (faults 590), a `present` para em ~1040 e o último activity é
`D3DXCreateEffect(... 20210 bytes)`/`D3DXGetImageInfoFromFileInMemory(698496 bytes)` —
ou seja, a carga de assets/efeitos do nível também trava/pesa no caminho host. O walk é
uma das tempestades; a `present` parada tem mais de uma causa.

---

## 3. `xform=0` — a causa é `Camera=0` (medido)

`t09final` (cliente + `MAPADD` + `FORCEJOIN` pareado + `HEAPSCAN=e1eb3c,e06254,df90a4,dfa5b4`):

```
[scan] d=3400 vt=00e1eb3c total=0     <- Camera: NENHUMA
[scan] d=3400 vt=00e06254 total=19    <- PlayerControlObject: 19 VIVOS
[scan] d=3400 vt=00df90a4 total=0     <- ObjectSpawner (entidade): 0
[scan] d=3400 vt=00dfa5b4 total=62    <- SpawnPoint: 62
[census] present 3560: draws=46 ff=46 ui=45 lines=1 tris=1030 | mat=0 | xform V=0 P=0 W=0
```

Há **19 PCO** vivos, **62 SpawnPoints**, mas **0 Camera**. A cadeia
`Player → PCO → getCameras() → Camera → view → SetTransform(VIEW/PROJECTION)` para no
último elo: o PCO existe mas a **Camera** dele não é instanciada. Por isso `xform` fica
em 0 nos dois caminhos (é o mesmo motivo: sem Camera não há view/proj). Bate 1:1 com o
R381 (`PCO=19, Camera=0`).

PNGs desta rodada: `frame_1400/2000/2600 = e4f663df…` (front-end já conhecido, NÃO o
mundo) — critério (a)/(b) do gate **não** fechado, com causa nomeada: **Camera=0**.

---

## 4. Gate — honestidade

| item | resultado |
|---|---|
| (a) `xform V≠0` ou `P≠0` ou `W≠0` | **NÃO** (`V=P=W=0`; causa: `Camera=0`) |
| (b) `draws > 46` com draw de mundo | **NÃO** (`draws=46`, 45 UI + 1 linha) |
| (c) `[hle] UNIMPLEMENTED = 0` | **SIM** (0 nas rodadas) |
| spin `CGLSRV=1` | tempestade de faults caracterizada e reduzida 107 779→594 (RDXKILL); causa (`this`=float bits) provada; stall de `present` tem outra causa (level-load/efeitos) |
| `python/bf2/__init__.py` | intacto |

**Critério do card não fechado.** O que FALTA, com endereço: a **`Camera` (vt 0xe1eb3c)**
nunca é criada mesmo com 19 PCO — a instanciação da câmera a partir do PCO
(`pco->getCameras()` em 0xdf1040/`0xdf...`) é o muro do render. Enquanto `Camera=0`,
`SetTransform(VIEW/PROJECTION)` nunca chega e `xform` fica 0 (o `mat=0` é o mesmo efeito
no pipeline de material). É o próximo card, e não é o spin do walk.

---

## 5. Instrumentos entregues (reusáveis)

- `pool_rdxwrap.c` + `build_f3d.sh`: wrapper de `sub_701bf22d` com `RDXPROBE`/`RDXKILL`
  (RET 4 stack-safe)/`RDXZEROFLAG`. Liga/desliga por env; sem knob o comportamento é o
  do corpo liftado (idêntico).
- Armadilha registrada: `R290_pair.sh` tem de ser usado — cliente contra servidor já
  consumido dá `FORCEJOIN al=0 [0x116e390]=0`, `maplist=0`, `loadLevel` não roda e a
  medição inteira é lixo. Cada rodada = 1 servidor novo + 1 cliente.
- `sub_701bf22d` recebe `this` por `ecx` (o caller faz `c->ecx = MR32([ebp-0x20])` antes
  do `PUSH32(arg)`), e o corpo salva `esi=ecx` na entrada — por isso o wrapper lê `c->esi`.
