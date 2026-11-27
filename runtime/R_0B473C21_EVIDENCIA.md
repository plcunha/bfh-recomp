# t_0b473c21 — QUEM chama o setter `0x4f5290` (setLocalPlayer): NINGUÉM (0 chamadas medidas). A premissa do card estava com o rótulo trocado.

Binário de gate **`/tmp/bfh-cam2`** (595 011 280 B; `SWFOBJ=/tmp/swfobj2 RT=/tmp/bfhrt4 OUT=/tmp/bfh-cam2 ./build_f3d.sh`,
pool_camera_probe.c com o rastreio de chamador novo). Rodadas: **C21A** (base+trace), **C21B/C21C** (base+trace+`CAMSPAWN=1`).
Logs `/tmp/C21{A,B,C}_client.log`. `python/bf2/__init__.py` =
**`612c22961dcc64fd13ed129175d6c4f7`** (INTACTO, conferido antes e depois).

---

## 0. Resultado em uma linha

**Nada no binário chama `0x4f5290`.** Medido no runtime com wrapper que imprime o
*endereço de retorno* de cada chamada: `setLocalPlayer(0x4f5290)` = **0 chamadas**,
`createPlayer(0x4f52e1)` = **0**, o orquestrador de slot `0x4f5bc8` = **0**. Em
contrapartida o *getter* `getLocalPlayer(0x4f528c)` roda **~6 000 vezes por rodada e
devolve `0` sempre** (`this=0x100a7990`). O `*(engine+0x6c) == 0` do card **é o Player
local**, não um "scene manager": `[0x11fd0b4]` é `world::PlayerManager` (vt `0xd707ac`)
e `+0x6c` é o ponteiro do **Player local**.

A "premissa de ouro" do card (escrever o `CameraManager` `0x16538a00` em `engine+0x6c`)
é **inválida por dois motivos medidos**: (1) `+0x6c` é o Player, não um scene manager;
(2) **`[0x116f62c]` (CameraManager) = `0x00000000` nesta config de gate** — o card partia
de uma rodada onde `Game::loadLevel` rodou; aqui **não roda**.

---

## 1. (Tarefa 1) O chamador do setter — medido com endereço de retorno

Instrumento novo em `pool_camera_probe.c` (knob `CAMPROBE=1`, OFF por padrão): em cada
wrapper, `[esp]` na entrada = endereço de retorno do `call`/`jmp` que despachou
(`MR32(c->esp)`; `guest_call_this` empurra `0x4947c0` como retorno falso → chamadas do
próprio probe são rotuladas `(probe)`). `[esp+4]` = 1º argumento de pilha.

```
[sl] setLocalPlayer(0x4f5290)   #total = 0     (nenhuma chamada, nem do probe)
[sl] createPlayer(0x4f52e1)     #total = 0
[sl] PM_slot4(0x4f5bc8)         #total = 0     (o único método do PlayerManager que
                                                tem `call [reg+0x38]` no corpo)
[sl] getLocalPlayer(0x4f528c)   #total ≈ 6000  -> eax=0x00000000 SEMPRE
```

`getLocalPlayer` `this=0x100a7990` constante; retornos vistos: `0x008687b1` (código
`.text`), e `0xe6..`/`0x231b..`/`0x76cf..` (trampolins do renderer/DLL). Ou seja **muitos
pontos perguntam "quem é o player local" e todos recebem NULL**.

### 1.1 O candidato estático "slot4 → setter" é um FALSO positivo (resolvido no runtime)

O único método do `PlayerManager` cujo corpo tem `call [reg+0x38]` é o slot `+0x10` =
`0x4f5bc8`. Mas ele **não** chama `this->vt[0x38]`; ele chama
`[[0x1175788]]->vt[0x38](arg)`. Dump `[pm]` no runtime (C21C):

```
[pm] getlocal#500 pm[0x11fd0b4]=0x100a7990 pmvt=0x00d707ac loc[pm+0x6c]=0x00000000
      | G[0x1175788]=0x1046ea00 Gvt=0x7037f74c Gvt[0x30]=0x70168ed2 Gvt[0x38]=0x70168a75
```

`Gvt = 0x7037f74c` está na faixa do **RendDX9.dll** (`0x7xxxxxxx`), e `Gvt[0x38] =
0x70168a75` — **não** é `0x4f5290`. Logo `[0x1175788]` é um objeto do **renderer**, e o
`call [reg+0x38]` de `0x4f5bc8` é um método D3D, não o `setLocalPlayer`. Restou **zero**
caminho de código para `0x4f5290`: ele só existe como valor em `0xd707e4`
(`PlayerManager::vt[+0x38]`) — **1 ocorrência em todo o binário** — e nenhum `call`
o alcança (0 call-sites diretos, 0 indiretos).

### 1.2 Estrutura da vtable `0xd707ac` (`world::PlayerManager`) — confirmada

`[0x11fd0b4]` → vt `0xd707ac` (52 slots). Slots-chave:

| slot | offset | função | papel |
|---|---|---|---|
| 12 | `+0x30` | `0x4f528c` | **getLocalPlayer** = `mov eax,[ecx+0x6c]; ret` |
| 14 | `+0x38` | `0x4f5290` | **setLocalPlayer** (`[ecx+0x6c]=arg; call arg->vt[0x394]`) — 0 chamadas |
| 16 | `+0x40` | `0x4f5284` | `return [0x1175788]` (devolve o objeto do renderer) |
| 47 | `+0xbc` | `0x4f52e1` | **createPlayer** (new 0x9a8 + ctor 0x6bfa5d + `this->vt+0xc0`) — 0 chamadas |
| 5  | `+0x14` | `0x4f59f7` | destroy/uninstall player — **limpa** `[this+0x6c]` (é o que ZERA) |

`cam_pm_dump` mede `loc[pm+0x6c] = 0` nos dumps 2/500/2000/4000 (a rodada inteira).

---

## 2. (Tarefa 2) Qual estado deveria disparar o setter — e o que falta

`setLocalPlayer` (`vt[+0x38]`) seria chamado pelo **fluxo de spawn/join** do servidor
(quando o cliente recebe a própria entidade de player e a registra como local). Esse
fluxo **nunca instancia entidade nenhuma** nesta config, então o setter nunca roda. As
três peças que o creator `0x46667d` exige estão TODAS ausentes/zeradas, medidas:

```
creator 0x46667d (Game-family vt[0xc4]):        (0 chamadas — classe vt 0xd6bf38 nunca instanciada)
  esi = getLocalPlayer()  == 0   -> je bail          [0x11fd0b4]+0x6c = 0        (medido)
  eax = [0x116f62c]       == 0   -> je bail          CameraManager = 0x00000000    (medido!)
```

Contraste com a rodada do card anterior: lá `[0x116f62c]=0x16538a00`. **Aqui
`[0x116f62c]=0`** porque `Game::loadLevel` (`0x4e8f5f`) **não roda nesta config** — é
por isso que o `CameraManager` nem nasce. (Nota de instrumentação: `0x4e8f5f` é chamada
DIRETA no lift; `dispatch_patch` só intercepta chamada indireta, então o wrapper de
loadLevel não disparou — `loadLevel` provavelmente não roda mesmo, visto o CameraManager
nulo, mas a instrumentação não é a prova; o estado medido é.)

**O que falta entre loadLevel e o creator é o INTEIRO caminho de spawn:** o objeto
`Game` (vt `0xd6bf38`) não existe (HEAPSCAN 0), o `CameraManager` não existe
(`[0x116f62c]=0`), o Player local não existe (`[pm+0x6c]=0`), e nenhum PCO/Soldier/Kit
existe. Não há um "flag" a ligar — há um subsistema (rede→entidades) inteiro ausente.

Confirmado no próprio dump `[chain]` do com.c ao longo de 90 presents:
```
[chain] present 1/1940/3940: game[0x11fd0b4]=0x100a7990 gvt=0x00d707ac
   vt[0xc4]=0x004f59e7  (thunk, NÃO é o creator 0x46667d)  sceneMgr[game+0x6c]=0x00000000
```

---

## 3. (Tarefa 3) Teste de caminho — `CAMSPAWN=1` (knob OFF por padrão)

Como a premissa do card (`engine+0x6c = CameraManager`) é inválida, fiz o teste
equivalente e honesto: **construir uma Camera REAL pelo próprio ctor** `0x74d4e0`
(object `new(0x470)` + ctor com template dummy) e ver se o render a consome.

```
[spawn] ctor(0x74d4e0) obj=0x155c96a0 ret=0x155c96a0 vt=0x00e1eb3c (Camera=YES)
        | HEAPSCAN vt=0xe1eb3c before=0 after=1 first=0x155c96a0
[cam] ctor #1 this=0x155c96a0 vt=0x00e1eb3c (Camera!)
[spawn] register: CameraManager[0x116f62c]=0x00000000 vt=0x00000000 vt[0x38]=0x00000000 (skip)
```

- **O ctor funciona**: um objeto com `vt=0xe1eb3c` (Camera) nasce; HEAPSCAN=1 no
  instante seguinte. ⇒ a **fábrica/ctor estão íntegros**.
- **Mas a câmera não persiste nem é consumida**: o dump `[pm]` seguinte
  (`getlocal#2000`, DEPOIS do spawn) mostra `Camera live=0`; e o `[census]` de **todos
  os 90 presents** fica `draws=11 ui / tris=332 / xform V=0 P=0 W=0`. Não há
  `CameraManager` para registrar (`=0`), não há PCO/view para empurrar.
- **Conclusão provada**: uma Camera avulsa **não liga o render**. O que liga é o
  **estado de spawn/registro** (Player local + PCO + CameraManager + Game), não um
  objeto-câmera fabricado. É exatamente o que o card intuiu ("o conserto real é o
  item 2 — o estado —, não o atalho"), agora medido.

PNGs do gate (md5 — idênticos aos baseline conhecidos; **nenhum render de mundo**):
```
frame_0400.png = f3a177d8…   frame_0900.png = 1cfe5fed…
frame_1400.png = d8b49a88…   frame_2000.png = d8b49a88…
```
(`d8b49a88` NÃO está na lista de md5 "proibidos" do card, mas o census do MESMO frame
tem `xform V=P=W=0` e `draws=11` só de UI ⇒ **não** é cena desenhada; gate (b) **não**
fechado honestamente.)

---

## 4. Gate — status honesto

| item | resultado |
|---|---|
| (a) chamador/estado com endereço + medição | **FECHADO**: `setLocalPlayer(0x4f5290)`=0, `createPlayer(0x4f52e1)`=0, `slot4(0x4f5bc8)`=0 chamadas; `getLocalPlayer(0x4f528c)`≈6000×→0; `[0x1175788]`=RendDX9 (não é o setter); `[0x116f62c]`=0 |
| (b) Camera≥1 / V,P,W≠0 / PNG novo | **NÃO fechado como render**: Camera existe só transitoriamente (HEAPSCAN=1 logo após o ctor) e `xform V=P=W=0` nos 90 presents; fábrica/ctor íntegros, mas nada consome a câmera sem o estado de spawn |
| fallback (cadeia do setter com ponto exato) | **ENTREGUE** (§1–§2) |

Não-regressão: 90–94 presents, 1443–1513 host faults (baseline CGLSRV=1 do card anterior
= 1508), `xform V=P=W=0`, `python/bf2/__init__.py` intacto, `MAPA=4 MAPB=4`,
`FORCEJOIN_QUIT=0`, 1 writer (flock).

---

## 5. Ponto exato onde a cadeia não é chamada (fallback)

```
[ nenhum driver de spawn/join do cliente ] ──► PlayerManager::vt[0x38] = setter 0x4f5290
        (0 chamadas: nenhum `call [vt+0x38]` no binário inteiro alcança 0x4f5290;
         o único `call [reg+0x38]` do slot4 0x4f5bc8 vai p/ [[0x1175788]] = RendDX9,
         Gvt[0x38]=0x70168a75 ≠ 0x4f5290)                                        ◄── AQUI
        │
        └─ por isso [0x11fd0b4]+0x6c = 0 o run inteiro
             └─ creator 0x46667d: esi=getLocalPlayer()=0 -> je 0x4666be (bail)
                e ainda: [0x116f62c]=CameraManager=0 -> je 0x4666be (bail)
                   └─ Camera (vt 0xe1eb3c) = 0 -> xform V=P=W=0
```

## 6. Instrumentos novos (permanentes, OFF por padrão, neste binário)

`pool_camera_probe.c`, tudo sob `CAMPROBE=1`:
- `cam_setlocal` `0x4f5290`, `cam_createplayer` `0x4f52e1`, `cam_slot4` `0x4f5bc8`,
  `cam_destroy` `0x4f59f7`, `cam_getlocal` `0x4f528c` — logam `this`, `arg`, **`ret`**
  (endereço de retorno) e `(probe)` quando a chamada é do próprio probe.
- `cam_pm_dump` — identidade `[0x11fd0b4]` (PlayerManager) vs `[0x1175788]` (RendDX9),
  `[pm+0x6c]`, e contagem viva de Camera (`vt=0xe1eb3c`).
- `CAMSPAWN=1` — constrói uma Camera real (`new(0x470)`+ctor `0x74d4e0`) e tenta
  registrá-la no `CameraManager`; mede HEAPSCAN antes/depois. OFF por padrão.
