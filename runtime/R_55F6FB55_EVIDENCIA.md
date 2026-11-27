# t_55f6fb55 — primeiro elo do EABackend: MEDIDO até `enter()` e até o POST (5,20)

Binário desta série: `/tmp/bfh-gate55` (build com `CIGATE`, `CIGATE2`, `CIGATE_FORCE2`,
rename de `sub_004b43b6`). `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7`
(**INTACTO**). 1 writer (`pool_local_probe.c`, `build_f3d.sh`, `R_55F6FB55_pair.sh`),
`flock /tmp/bfh_run.lock`. Rodadas: GT1..GT9 (logs em `/tmp/GT*_client.log`).

---

## 0. Resultado em uma linha

A cadeia **não é** `refreshClients` (0x66fc9f): isso é do **sub-objeto
`EABackend+4`** (vtable `0xd5653c`). A máquina de estados `0x4b43b6` usa a **vtable
primária `0xd565b4`**, onde o slot `+0x5c` é `0x4b2b2e` = **`ret $8` (stub)** e o
slot `+0x58` é `0x4b3dfd` (caminho de erro 1002 / registro de lookup). Medido em roda:
o primeiro elo é **`EABackend vt+0x28` = `0x4b3b1a` ("enter", grava `[eb+0x188/0x1a4/0x1c0]`,
`[eb+0x17c]=1`, `[eb+0x180]=1`)**, que **nunca é chamado** no fluxo natural:
0 chamadas em todas as rodadas. Sem ele `[eb+0x17c]` fica 0, o tick `0x4b492f`
**pula** a máquina de estados, e nada de `addClient`/push/callback acontece
(0 chamadas de `0x66ff61`, `0x670bdc`, `0x670c47`, `0x66fc9f` em GT1..GT9).

---

## 1. Correção estática (medida, não inferida)

`EABackend` = objeto com **três** vtables (ctor `0x4b4a8a`):
`[obj]=0xd565b4`, `[obj+4]=0xd5653c`, `[obj+8]=0xd56534`.

| slot | vtable `0xd565b4` (primária) | vtable `0xd5653c` (+4) |
|---|---|---|
| +0x28 | **0x4b3b1a** ENTER (3 strings) | 0x4b7964 `ret $0xc` |
| +0x2c | **0x4b37ac** wrapper → vt[0x28] | 0x4b3c7a |
| +0x48 | 0x4b492f TICK | 0x4b3c19 |
| +0x54 | 0x4b7a8c (`0x168&4`) | 0x4b796e |
| +0x58 | **0x4b3dfd** (erro 1002 / lookup) | 0x4b7971 `ret $4` |
| +0x5c | **0x4b2b2e `ret $8` (STUB)** | **0x4b4863 → refreshClients 0x66fc9f** |

A máquina de estados faz `mov (%esi),%eax … call *0x5c(%eax)` com `esi = EABackend`
(base confirmada em roda: `[esi+0xb0]` = ClientInterface `0x1bd300b0`). Logo o slot
chamado **não** é o `0x4b4863`. O card anterior leu a vtable do sub-objeto `+4`.

Gate real da máquina de estados, na ordem (disassembly `0x4b43b6`):

```
0x4b43d1  vt[0x34]() == 1            ; == [eb+0x180] (ESTADO)   <-- primeiro
0x4b43dc  [eb+0x184] <= 2
0x4b43f7  vt[0x64]() == 0            ; (0x168 & 0x14) != 0x14
0x4b440a  vt[0x60]() == 0            ; bit 3 de 0x168 livre
0x4b4419  vt[0x54]() == 1            ; bit 2 de 0x168 ("conectado")
0x4b4424  [eb+0x1d4] == 0  -> 0x4b4472
0x4b4472  ([eb+0x19c] || [eb+0x1b8]) ? vt[0x5c](&eb+0x188,&eb+0x1a4)  : vt[0x58](&eb+0x1c0)
```

`0x19c`, `0x1b8` e `0x1d4` são os **tamanhos** de três `std::string` em
`eb+0x188`/`eb+0x1a4`/`eb+0x1c0` (layout MSVC9: `_Mysize` em +0x14), não "campos do
gate": `0x4b3b1a` faz `std::string::operator=` nesses três endereços
(`call *0x12b9520` = `??4?$basic_string…`, resolvido na IAT).

Quem deveria chamar `enter`:

```
0x406a7a(this)   : [0x11df164]->vt[0x14](tipo=5, id=0x14, 0, 0.0f) ; this->0x48 = 1
                   (args medidos no call-site 0x406a87..0x406a95)
chamadores de 0x406a7a: 0x40141d (0x4012ca), 0x407aa8 (0x407823, atrás de
                   Settings::isOn(0x1b)), 0x4e5830/0x4e5973 (0x4e54d2), 0x731c4f
                   (0x731ba0, front-end), jmp 0x406c17
this = [0x115ca84]
```

`(5,20)` é o evento que o handler `0x4b4077` espera (`cmp $5,[ebp+0x70]`,
`cmp $0x14,[ebp+0x74]`). Medido no fluxo FORCEJOIN: chegam a `0x4b4077`
**(5,1) ×20, (5,4), (5,5) ×N — nunca (5,20)**.

## 2. Medido em roda

### GT1/GT2/GT3 (CIGATE=1, sem atalho, 280 s)

```
[gt] TICK 0x4b492f eb=0x1004b870 state180=0 n184=0 f168=0x00000005 b17c=0
     s188="" s1a4="" s1c0="" | 0x19c=0 0x1b8=0 0x1d4=0 | ci=0x1bd300b0 vec=0 [+0x38]=0xffffffff
```
- TICK chamado ~2 700× (15 linhas: 12 primeiras + a cada 900).
- `0x17c = 0` sempre ⇒ `0x4b4995 cmpb $0,0x17c ; je` **pula a máquina de estados**.
- **0 chamadas** de `0x4b3b1a` (enter), `0x4b37ac` (wrapper), `0x4b43b6` (SM),
  `0x66f0e1`/`0x66eec5` (ClientInterface vt+0x4/+0x8).
- `0x4b4077` recebe (5,1)/(5,4)/(5,5): **0 de (5,20)**.

### GT4 (CIPOST=1, atalho rotulado) — o handler de (5,20) roda e faz login de rede

`CIPOST` chama o **próprio** poster do jogo `0x406a7a(this=[0x115ca84]=0x1003ed50)`:

```
[gt] POST (5,20) 0x406a7a #1 this=0x1003ed50 bus[0x11df164]=0x10044ca0 ret=0x004947c0
[ci] EABackend-evt 0x4b4077 #337 tipo=5 id=20  <== (5,20) O ALVO | 0x180=0 0x168=0x1
[net] socket(af=2,type=1) fd 40 → connect(127.0.0.1:18270) → send 52 bytes
      → recv WOULDBLOCK ×3
[gt] CIPOST-> state180=0 f168=0x00000003 b17c=0
```
No servidor (`/root/bfh-work/poc/evidence/fesl.log`):
```
18:42:23 == connection from ('127.0.0.1', 53659)
18:42:23 RAW (52 bytes): 16 03 00 00 2f 01 00 00 2b 03 00 … 00 04 00 05 00 04 01 00
18:42:23 first bytes: tls=True record_ver=0x0300 hs_type=1 hs_len=43 ciphers=[RC4-SHA, RC4-MD5]
18:42:23 TLS handshake start (SSLv3..TLS1.0)
18:42:24 !! client error: TLSAbruptCloseError
```
Ou seja: **(5,20) ⇒ tentativa de login TCP/ProtoSSL para 127.0.0.1:18270 (feslPort) ⇒
handshake abortado ⇒ `0x168`: 0x5 → 0x3 (bit2 "conectado" cai, bit1 "erro" sobe) ⇒
nada de código 1000..1004 (0 linhas `[backenderr]` em GT1..GT9).** O nosso
`R100_server.py` escuta **UDP 18567**; o `fesl_poc.py` (18270) está no ar e
**completa** o handshake com a conexão fsys principal (18:36:12 "handshake OK"),
mas aborta com esta segunda conexão.

### GT7 (CIGATE_FORCE2=1, atalho rotulado, nome não-vazio)

`0x4b480c(eb+4)` (liga bit2 de `0x168`) + `vt[0x28]` = `0x4b3b1a(eb,"POCHero","","")`:

```
[gt] ENTER vt+0x28 0x4b3b1a #1 a1="POCHero" ret=0x004947c0
[gt] FORCE2-> state180=1 n184=0 f168=0x00000005 b17c=1 s188="POCHero" | 0x19c=7
[gt] SM 0x4b43b6 state180=1 … → depois: state180=2 n184=1 f168=0x5
```
A máquina de estados **roda pela primeira vez** (46 chamadas, rename do símbolo provou
que o tick chama `0x4b43b6` por `call rel32`), mas com `0x19c=7` ela toma
`0x4b448b → call *0x5c` = **`0x4b2b2e` = `ret $8` (stub)**. Efeito: `0x184++`,
estado → 2, `vec` continua 0, **zero** `refreshClients`/`addClient`/`push`/callback.

### GT8 (CIGATE_FORCE2=1, `CIGATE_NAME=` vazio — a forma do wrapper real)

```
[gt] ENTER vt+0x28 0x4b3b1a #1 a1="" 
[gt] FORCE2-> state180=1 f168=0x5 b17c=1 s188="" | 0x19c=0 0x1b8=0
[gt] SM 0x4b43b6 state180=1 → depois: state180=2 n184=1 f168=0x0000002d
```
Com strings vazias a máquina toma o **outro** ramo: `vt[0x58] = 0x4b3dfd`
(aloca um callback de 0xc B com vt `0xd56454`, chama `vt[0xa0]`=`0x4b3f02` e
`call *0x5c` do objeto devolvido). Bits de `0x168` vão a **0x2d** (bit2 + bit3 +
bit5), **sem** `[backenderr]` 1002 — ou seja: o registro "passa", o estado vira
**2 = aguardando o lookup do soldado**, e `ClientInterface` continua `vec=0`,
`[+0x38]=-1`. `LocalSoldierLookup` (0x670c47) = **0 invocações**.

---

## 3. Gate, item por item

| item | resultado |
|---|---|
| (a) `EABackend vt[23]` chamado por código do jogo + callback registrado | **NÃO**. O slot 23 da vtable primária é stub `ret $8`; na vtable `+4` (`0x4b4863`) nunca é chamado. `enter` (vt+0x28) = **0 chamadas naturais** |
| (b) `ClientInterface+0x2c > 0`, `addClient` com `ret` medido | **NÃO** — 0 chamadas de `addClient`/`push`/`refreshClients` em GT1..GT9; `vec=0`, `[+0x38]=0xffffffff` |
| (c) `[census] mat≠0` ou PNG novo | **NÃO** — `mat=0`, `xform V=0 P=0 W=0`; único PNG `frame_0900` md5 `1cfe5fed…` (antigo) |
| quem deveria chamar `vt[23]`/`enter` | **FECHADO**: `0x406a7a` (post (5,20)) ← 0x4012ca / 0x407823 / 0x4e54d2 / 0x731ba0 — **nenhum rodou** no fluxo FORCEJOIN |
| ponto exato onde para | `[eb+0x17c]==0` (nunca `enter`) ⇒ tick pula SM; e, forçando `enter`, o ramo `0x4b3b1a`→`0x4b3dfd` termina em **estado 2** esperando o lookup do soldado que o servidor não fornece |
| server-side | **É server-side**: (5,20) dispara login **TCP 18270 ProtoSSL** (52 B ClientHello) que **aborta** (`TLSAbruptCloseError`) — sem resposta de login não há código 1000..1004, não há `enter`, não há slot 23 |
| host faults | GT1 **228 000** (tempestade RendDX9), GT2 2 727, GT4..GT9 **109–519**. Em GT9 (`FAULTSTOP=1500`, 150 s) só **430** faults — a tempestade só começa depois do carregamento do nível; atribuição a `RendDX9+0xa094` segue a medida do card t_66480621 (rip `sub_701bf22d+0xa094`, walk página a página em `0x46ce5000`) |

## 4. Instrumentos novos (OFF por padrão)

| knob | o que faz |
|---|---|
| `CIGATE=1` | ocupa `0x4b3b1a` (enter), `0x4b37ac` (wrapper), `0x4b398b` (código), `0x4b43b6` (SM, via rename no shard), `0x4b492f` (tick), `0x66f0e1`/`0x66eec5` (CI vt) e loga estado/`0x168`/`0x17c`/strings/`ret` |
| `CIGATE=1` + `CIGATE2` | `0x406a7a` (o POST (5,20)), seus chamadores `0x4012ca`/`0x407823`/`0x731ba0`, e `Settings::isOn` (`0x413665`) |
| `CIPOST=1` | **atalho**: chama o poster do próprio jogo `0x406a7a([0x115ca84])` |
| `CIGATE_FORCE2=1` | **atalho**: `0x4b480c(eb+4)` + `0x4b3b1a(eb, CIGATE_NAME,"","")` |
| `CIGATE_NAME=<s>` | string passada ao `enter` no atalho (default `POCHero`; vazio = forma do wrapper `0x4b37ac`) |
| rename `sub_004b43b6` | `build_f3d.sh` renomeia no `shard_0039.o`; sem isso `dispatch_patch` **não vê** a máquina de estados (o tick a chama por `call rel32` em `0x4b49a0`) |

## 5. Próximo passo (o que ficou aberto)

1. Fazer o **login TCP 18270 (ProtoSSL)** desta segunda conexão completar: ela é
   aberta por `0x4b4077` após (5,20) e abortada em <1 s. Comparar com a conexão fsys
   que completa — se o aborto for do cliente (timeout de poll no HLE), é runtime; se
   for do servidor (ServerHello/cert), é `fesl_poc.py`.
2. Com login OK: códigos 1000..1004 em `0x4b398b` → `enter` → estado 1 → SM →
   `0x4b3dfd` (registra lookup) → estado 2 → resposta de soldado → callback
   `0x670c47` → `addClient 0x66ff61` → `push 0x66ffb9` → `[+0x38]` → `vt[0x18]`.
3. **Não** reabrir: a vtable base (medida), o stub `0x4b2b2e`, e o fato de
   `0x66fc9f`/`0x4b4863` pertencerem ao sub-objeto `+4`.
