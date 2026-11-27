# t_a4ec92b7 — BFH câmera: o CHAMADOR da Camera é indireto e o ponto exato onde a cadeia para é `*(engine+0x6c) == 0`

Binário: `/tmp/bfh-cam` (build atual, pool_camera_probe.c + com.c com o dump CAMCHAIN).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto).
`FORCEHOST=1` já provado insuficiente (card pai) — **não repetido como solução**.

---

## 0. Resultado em uma linha (resposta direta: QUEM deveria chamar a fábrica)

A fábrica `0x74e45f` **É o slot `vt[0x50]` da classe `CameraTemplate`** (RTTI
`.?AVCameraTemplate@world@hfe@dice@@`, vtable primária `0xe1e91c`; `0xe1e91c+0x50 = 0xe1e96c`,
onde está `0x74e45f`). Quem dispara a Camera, portanto, é **`CameraTemplate::vt[0x50]`**, chamado
pela maquinaria de template/`Object.create` quando um `CameraTemplate` é instanciado a partir das
definições `.con`/`.tweak` (`ObjectTemplate.create Camera <Name>`, ex.: `SoldierCamera`,
`MultiPlayerOverheadCamera`).

**Por que não dispara (medido):** **não existe nenhuma instância de `CameraTemplate`** no runtime —
`HEAPSCAN vt=0xe1e91c (CameraTemplate) = 0` em todos os frames (idem `0xe1e900`, `0xe1e8c4`).
As definições `ObjectTemplate.create Camera …` ficam em `.tweak` de veículos, `soldiers/common.con`
e `dummyobjects.con` — arquivos da **cadeia de spawn de entidade** (host/veículo/soldado) que a
rodada CLIENTE nunca parseia. Sem `CameraTemplate`, o único chamador da fábrica (o `vt[0x50]`)
nunca é invocado → `Camera` (vt `0xe1eb3c`) = 0 → sem view/proj → `xform V=P=W=0`.

Isso é o aprofundamento do "quem não chamou": a fábrica é o virtual de instanciação de
`CameraTemplate`; o template nunca nasce porque os `.con`/`.tweak` que o declaram só são lidos
no caminho de spawn que o cliente não alcança. Corrobora o card pai: `FORCEHOST=1` não basta —
ele faz rodar `Object.create` do `GamePlayObjects.con` (que não declara Camera), mas não parseia
os `.tweak`/soldier `.con` onde os `CameraTemplate` vivem.

### 0.1 Cadeia medida (estática + runtime), endereços

```
ObjectTemplate.create Camera <Name>   (.tweak/vehicle, soldiers/common.con, dummyobjects.con)
   -> creator 0x5a6791   [new(0x740) + ctor 0x748928 + castTo]   (tabela estática de creators @0xd44f5c)
   -> ctor 0x748928: [obj]=0xe1e91c (CameraTemplate), [obj+8]=0xe1e900, [obj+0x74]=0xe1e8c4, [obj+0x248]=0xe1e894
   -> instância CameraTemplate (vt 0xe1e91c)  ....... HEAPSCAN 0xe1e91c = 0  <<<< NÃO NASCE
   -> Object.create <Name> -> CameraTemplate::vt[0x50]  = 0x74e45f  (fábrica)   <<<< nunca chamado
   -> new(0x470) + ctor 0x74d4e0 (grava vt=0xe1eb3c)  = Camera
   -> Camera vt 0xe1eb3c  ....... HEAPSCAN = 0  ->  sem view/proj -> xform V=P=W=0
```

**Ponto exato de parada:** ausência da instância `CameraTemplate` (vt `0xe1e91c`): nunca é criada,
então seu slot `+0x50` (a fábrica) nunca é despachado. Agravante medido do caminho que eu supunha
antes (creator `Game::vt[0xc4]=0x46667d` -> `esi->vt[0x108]`): `esi = engine->vt[0x30] = *(engine+0x6c)`
é **NULL** o run inteiro (`engine[0x11fd0b4]=0x100a7990`, vt `0xd707ac`; getter `0x4f528c`=`return
*(this+0x6c)`; setter `engine->vt[0x38]=0x4f5290` sem chamador). Ou seja, mesmo o caminho alternativo
(creator) morre em `esi==0` (`je 0x4666be`).

---

## 1. A fábrica e o creator — o que é factual (estático, `recomp/lift/gen-exe-C`)

| item | endereço | evidência |
|---|---|---|
| Camera factory | `0x74e45f` | `fn_00748000.c:24674`; corpo: `new(0x470)` → `ctor 0x74d4e0` |
| Camera ctor | `0x74d4e0` | `fn_00748000.c:19723`; grava `[esi]=0xe1eb3c` em `0x74d50a` (Camera vtable) |
| creator | `0x46667d` | `fn_00460000.c:30899` |
| `0x74e45f` como VALOR | só em `.rdata` guest `0xe1e96c` | busca de bytes no EXE: **1 ocorrência** só |
| `0x46667d` como VALOR | `.rdata` guest `0xd44074`, `0xd6bffc`, `0xd6fc1c` | 3 vtables (Game-family) |
| `0x74d4e0` chamada direta | **0** | só a fábrica o chama (`0x74e487`) |

O corpo do creator (`0x46667d`) é a cadeia inteira, lida no lift:

```
46667d: mov ecx,[0x11fd0b4]        ; engine
466683: mov eax,[ecx]              ; engine->vtable (=0xd707ac medido)
466686: call [eax+0x30]            ; = 0x4f528c => return *(engine+0x6c)   <-- SCENE MGR
466689: mov esi,eax
46668d: je 0x4666be               ; se esi==0 PULA TUDO (não cria camera)
46668f: mov eax,[0x116f62c]        ; CameraManager (OK: 0x16538a00)
466696: je 0x4666be
46669b: mov eax,[esi]              ; esi->vtable
4666a1: call [eax+0x60]
4666ad: call [eax+0x108]           ; <-- AQUI a Camera é produzida (slot do factory)
4666ba: call [edi+0x38]            ; registra na CameraManager
```

As 3 vtables que contêm `0x46667d` são classes **Game-family**: a base `0xd6bf38` tem em
`+0x2c`(slot 11) `Game::loadLevel 0x4e8f5f` e em `+0x08` `GameServer::init 0x4e9503`; `+0xc0`(slot 48)
`0x46663a`, `+0xc4`(slot 49) **creator 0x46667d**. (vt-A `0xd43fb8` tem o mesmo bloco deslocado.)

---

## 2. O que o runtime mostra (medição no `/tmp/bfh-cam`)

Knobs: `CAMPROBE=1 CAMCHAIN=1 CENSUS=1 [HEAPSCAN=... CGLSRV=1]`, `FORCEJOIN_AT=900`, `MAPA=4 MAPB=4`.

### 2.1 O objeto engine e o ponteiro do scene-manager (dump `[chain]`, todo frame)

```
[chain] present 1:   game[0x11fd0b4]=0x100a7990 gvt=0x00d707ac
   | vt[0x2c]=0x004f537c vt[0x30]=0x004f528c vt[0x60]=0x004f636b vt[0xc4]=0x004f59e7 vt[0x108]=0x3f800000
   | d164=0x10044ca0 d164vt=0x00e7a6b4 d164vt[0x14]=0x008689bd
   | sceneMgr[game+0x6c]=0x00000000 smvt=0x00000000 (NULL!)
```
Idêntico em todos os frames (1, 20, …, 440, …, 5580). **`*(engine+0x6c) = 0` sempre.**

* `[0x11fd0b4] = 0x100a7990` é o engine; vtable **`0xd707ac`** (não `0xd6bf38`!).
* `vt[0x30]=0x4f528c` = `return *(this+0x6c)` (getter do scene-manager).
* `vt[0x38]=0x4f5290` = `*(this+0x6c)=arg` (setter do scene-manager).
* `vt[0xc4]=0x4f59e7` = thunk `this+0x30 → 0x4f72b7` — **NÃO é o creator 0x46667d**.
  (O engine vivo é de OUTRA classe; o creator pertence às classes de vtable `0xd6bf38/0xd6fb58`.)

### 2.2 Heap-scan (objetos vivos por vtable)

```
[scan] d=1400 vt=00d6bf38 total=0     <- Game-family (carrega creator em +0xc4): NÃO INSTANCIADA
[scan] d=1400 vt=00d6fb58 total=0     <- idem
[scan] d=1400 vt=00e1e864 total=0     <- scene manager (fábrica no slot +0x108): NÃO EXISTE
[scan] d=1400 vt=00d707ac total=1     obj=100a7990   <- só o engine
[scan] d=1400 vt=00e1eb3c total=0     <- Camera: NENHUMA
[scan] d=1400 vt=00e06254 total=0     <- PCO: 0 nesta config (aparecem com entidades)
```

### 2.3 Contadores de chamada (wrappers `dispatch_patch`)

`[cam] CREATOR(0x46667d)` = **0**; `[cam] factory(0x74e45f)` = **0**; `[cam] ctor(0x74d4e0)` = **0**.
(Inclusive na rodada fiel ao gate com `CGLSRV=1`, 5580 presents, 1508 host faults.)

### 2.4 Census / PNG (rodada fiel ao gate, `/tmp/match43`)

```
[census] present 5580: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | vsc=0 mat=0
         | fx mat=0 vec=0 | xform V=0 P=0 W=0
PNG: frame_0900.png=1cfe5fed…  frame_1400.png=d8b49a88…  frame_2000.png=d8b49a88…
```
`d8b49a883e20600b8945e574142ccaae` não está na lista de md5 conhecidos, **mas o census do mesmo
frame tem `xform V=P=W=0` e `draws=11` (só UI)** — é um frame de UI diferente, **não** um render de
mundo. Não conta como "cena desenhada". Gate (b) **não** fechado por honestidade.

---

## 3. A cadeia de chamadores até `0x74e45f` e o ponto EXATO onde para

```
[algum driver de gameplay] -> engine->vt[0x38]  (=0x4f5290, setter do scene-manager)   <-- NUNCA CHAMADO
        (0 sites de `engine->vt[0x38]` em todo o .text)

engine [0x11fd0b4]=0x100a7990  (vt 0xd707ac)
  +0x6c  = 0x00000000   <<<<<<<<<<<< O PONTO ONDE PARA (medido todo o run)

creator Game::vt[0xc4] = 0x46667d                                                     <-- 0 chamadas
  esi = engine->vt[0x30]() = *(engine+0x6c) = 0  ->  je 0x4666be (bail, nem chega na fábrica)
  [se esi!=0] esi->vt[0x60]  ->  esi->vt[0x108] = fábrica
                                                       |
Camera factory 0x74e45f  (1 ocorrência só: .rdata 0xe1e96c)                          <-- 0 chamadas
  new(0x470) -> ctor 0x74d4e0  (grava vt=0xe1eb3c)                                    <-- 0 chamadas
                                                       |
Camera vt 0xe1eb3c = 0 instâncias  ->  sem view/proj  ->  xform V=P=W=0
```

**Por que o chamador não despacha (a medição):** o único caminho que produz a Camera parte de
`esi = *(engine+0x6c)` (o world/scene manager). Esse ponteiro está **NULL** em toda a rodada, e
o setter que o preencheria (`engine->vt[0x38] = 0x4f5290`) **não tem chamador**. Adicionalmente,
o virtual que *é* o creator (`Game-family vt[0xc4]`) pertence a classes (`0xd6bf38/0xd6fb58`) que
**nunca são instanciadas** (heap-scan 0). Não é falha da fábrica: é **quem não chamou** — o driver
de gameplay que deveria (a) criar o world/scene manager (vt `0xe1e864`, 0 instâncias) e (b) chamá-lo
via `engine->vt[0x38]`, e o driver que deveria disparar o creator `Game::vt[0xc4]`.

---

## 4. Instrumento (permanente, knob OFF por padrão)

* `com.c` — `com_census_frame()`: bloco `CAMCHAIN` imprime a linha `[chain]` por frame
  (engine, vtable, slots 0x2c/0x30/0x60/0xc4/0x108, `sceneMgr[game+0x6c]`, e `smvt[0x108]`).
  Roda no emissor do `[census] present` (host), que é o único ponto que roda TODO frame
  (o `0x4884fd` do probe antigo não existe como função liftada — `guest_fn_at_addr=NULL`).
* `pool_camera_probe.c` — `CAMPROBE` agora também faz `dispatch_patch` em `0x46667d`
  (wrapper `cam_creator`) para provar contagem 0; `cam_chain_dump()` chamado após `loadLevel`.

## 5. Não-regressão

| rodada | binário | knobs | faults | presents | census | PNGs |
|---|---|---|---|---|---|---|
| CAMCHAIN1 | /tmp/bfh-cam | CAMPROBE+CAMCHAIN+CENSUS | 1323 | 79 (CLIT=210) | draws=11 mat=0 V=P=W=0 | 1cfe5fed/d8b49a88 |
| CAMCHAIN3 | /tmp/bfh-cam | idem (+sceneMgr read) | — | — | idem | idem |
| GATE43 | /tmp/bfh-cam | +CGLSRV=1+HEAPSCAN | 1508 | 5580 | draws=11 mat=0 V=P=W=0 | 1cfe5fed/d8b49a88 |

`python/bf2/__init__.py` `612c2296…` intacto. `FORCEJOIN_QUIT=0`, `MAPA=4 MAPB=4`, 1 writer (flock).

## 6. Próximo passo natural (para o card que abrir a câmera)

1. Achar quem **deveria** instanciar o world/scene manager (classe cujo vtable é `0xe1e864`/contém
   a fábrica em `0xe1e96c`) e o driver que chama `engine->vt[0x38]` (=`0x4f5290`). Enquanto
   `*(engine+0x6c)==0`, nenhuma câmera pode nascer, por construção.
2. Alternativa medida: semear `*(engine+0x6c)` com um world manager válido e então disparar
   `creator -> 0x46667d` — mas sem o ctor do world manager (vtable `0xe1e864` não é escrita por
   nenhum `mov [x],0xe1e864` no binário) o objeto não existe; isso precisa do lift desse ctor.
