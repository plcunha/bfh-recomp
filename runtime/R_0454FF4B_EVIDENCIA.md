# t_0454ff4b — `Backend` **já existe**, `0x408f22` é *state gate* (`GSIsServer`) e o chamador natural do `GameServer` sub-vt[0x20] foi **medido**

Binários: `/tmp/bfh-chain23` `3343ddf72d38ae937b3c3704f73122bf`, `/tmp/bfh-chain24`
`6a3f000ebf7d1de84d95a68eeca02708`, **`/tmp/bfh-chain25` `2eda18c60013ba3ef4b5f4cb9c17ddbc`** (rodada final).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (INTACTO). 1 writer (`pool_local_probe.c`,
`bfh_easyweb.c`, `R_0454_pair.sh`; nenhum hotspot). Rodadas BK1..BK4 (`/tmp/BK{1,3,4}_client.log`,
`R_0454FF4B_GATE.txt`).

---

## 0. Resultado em uma linha

**A premissa do card está errada em dois pontos, e a porta que faltava foi medida:**

1. O `Backend` **não está sem instância** — o *próprio jogo* o cria por `ClassManager.vt[0x40]`
   em `0x860a8c` (ret **`0x860a91`**), com a entrada de registro `dice.hfe.Backend`
   **id `0x1d902`** / creator `0x416f70` (`new(0x208)` + ctor `0x4b4a8a` → vt `0xd565b4`),
   e o ponteiro fica no singleton **`[0x115cdc0]`**.
2. `0x408f22` **não é setter órfão**: é o ramo **SERVIDOR** de `0x408d3b`, atrás do state gate
   `GSIsServer` (`0x408eac` lê `SettingsRepostitory[0x11df15c]->vt[0x50]("GSIsServer")`;
   `0x408ed7 je 0x409093`). O cliente toma — corretamente — o ramo CLIENTE
   `0x4090d4`/ret **`0x4090d7`** (`id2=0x1d8ab` = `dice.bf.gameClient`).
   E o motivo de `GSIsServer` ser sempre 0 no gate é **o próprio runtime**: o hook do FORCEJOIN
   (`fj_bool_get`, `win32_ext.c:1785`) responde 0 para essa chave.
3. Com `GSIsServer=1` (knob já existente **`FORCEJOIN_SRV_AT=800`**) o `0x408f22` **roda**
   (medido, ret `0x408f25`, `id2=0x1d8aa`, `[0x116e390]` = GameServer vt `0xd6bf44`) e o
   **chamador NATURAL** do sub-vt slot 0x20 aparece:

```
[wf] spawn-deserializer 0x4e3d86 #1 this=0x1c1dc768 a1=0x10040378("POCHero") a2=0x00000000 ret=0x004e59ca
```
`0x4e59c7  call dword ptr [edi+0x20]` com `edi=[esi]`, `ecx=esi`, e `esi = [0x116e390]+0xa8`
(`0x1c1dc768 = 0x1c1dc6c0 + 0xa8`) → **dispatch virtual real** da sub-vtable `0xd6c084`, `this` ajustado
em `+0xa8`, exatamente o que o card pedia. Nenhum `guest_call` nosso nesse caminho
(`ret=0x4e59ca` é dentro do jogo, não o sentinela `0x4947c0`).

---

## 1. Gate (a) — `0x408f22` medido, com endereço de retorno

```
[arch] vt+0x40 ret=0x00408f25 this=0x1003ef10 key=0x05feeca8 name="Game" dest=0x0116e390
        id1=0x0001d4c0 id2=0x0001d8aa id3=0x00000002       <- SERVIDOR (roda com GSIsServer=1)
[arch] vt+0x40 ret=0x004090d7 this=0x1003ef10 key=0x05feeca8 name="Game" dest=0x0116e390
        id1=0x0001d4c0 id2=0x0001d8ab id3=0x00000002       <- CLIENTE (rodada normal)
[arch] vt+0x40 ret=0x00860a91 this=0x1003ef10 key=0x10049d78 name="Backend" dest=0x0115cdc0
        id1=0x0001d901 id2=0x0001d902 id3=0x00000002       <- o jogo cria o Backend
```
(`bfh_easyweb.c`: o wrapper do slot `vt+0x40` = `0x8606df` agora imprime **ret=**; é a prova do call site.)

Descritor = o ctor do engine `0x4065fc`: `+0x1c`=dest, `+0x20`=id1, `+0x24`=id2, `+0x28`=flags
(`ret 0x14`, 5 args, std::string no `+0`).

**Instanciação pelo caminho do jogo, medida por nós (BK4):**
```
[bk] desc{name="Backend", dest=0x05fedea0, 0x1d901, 0x1d902, 2}
[bk] ClassManager.vt[0x40]=0x008606df(desc) -> eax=0x05feec01
       | [dest]=0x41c1a640 vt=0x00d565b4   (= dice::hfe::backend::EABackend; singleton = 0x1004b870)
```
Ou seja: **segunda instância do `Backend` criada pelo `vt[0x40]`**, com os ids reais lidos do
registro (id2 = entrada `dice.hfe.Backend`; id1 = `0x1d901`, o mesmo par do descritor do jogo).

Registro do ClassManager (298 entradas, `this+0x24`/`+0x28`, nó de 0x28): `fn`, `id`, `nome`,
`val`. Entradas relevantes:
```
[  5] id=0x1d8aa fn=0x0044ea40 nome="dice.bf.gameServer"
[  6] id=0x1d8ab fn=0x0044ea9a nome="dice.bf.gameClient"
[  7] id=0xc374  fn=0x0044eaf4 nome="dice.hfe.world.PlayerManager.Standard"
[ 15] id=0x1d902 fn=0x00416f70 nome="dice.hfe.Backend"        <- new(0x208) + ctor 0x4b4a8a
[ 38] id=0x1d8ae fn=0x0045284c nome="dice.bf.clientGameLogic"
[ 39] id=0x1d8af fn=0x004527f2 nome="dice.bf.serverGameLogic"
```
→ o nome curto `"Backend"` (usado por `vt[0x48]`, ret `0x8604bd`) **não** é o nome do registro
(`"dice.hfe.Backend"`); por isso minha primeira tentativa com `id1=0` devolveu `Unknown ID 0`.

## 2. Gate (b) — o chamador natural do `GameServer` sub-vt slot 0x20

Cadeia medida durante `startServer` no modo servidor (BK3/BK4). A função chamadora começa em
**`0x4e5386`** (método do GameServer que trabalha sobre a interface `+0xa8`: `0x4e5632 lea
ecx,[esi-0xa8]` devolve o objeto base):

```
0x4e59aa  ecx = [0x11df15c]                             ; SettingsRepostitory
0x4e59c1  call [eax+0x40]("player","GSPlayerName",&out)  ; -> std::string com o nome
0x4e59c5  mov ecx, esi                                  ; esi = GameServer+0xa8
0x4e59c7  call [edi+0x20]                               ; edi=[esi]=0xd6c084 -> 0x4e3d86
0x4e59ca  cmp eax,-1 / sete [ebp+0x46]                  ; trata falha
```
`this == [0x116e390] + 0xa8` conferido em roda (`0x1c1dc768 = 0x1c1dc6c0 + 0xa8`), e
`[obj+0xa8] = 0xd6c084` desde o ctor `0x4e97e4` (`0x4e9812`). É o caminho que o card exigia:
**indireto pela sub-vtable, não `guest_call` na mão**.

Resultado da chamada natural (BK4):
```
[wf] spawn-deserializer 0x4e3d86 #1 -> eax=0x000000ff (255) | applySpawnData #0 | [+0x164]=0xffffffff
```
`0x4e3fa7  player->vt[0x60]()` é o valor devolvido (0xff). **`applySpawnData` (`0x6b4751`) NÃO foi
chamado** → o deserializador desiste antes, no mesmo muro já medido, agora com endereço exato:

```
0x4e3e46  "Backend" -> ClassManager.vt[0x48]           -> EABackend 0x1004b870 (vt 0xd565b4)
0x4e3e8e  EABackend.vt[0x20] = 0x4b79b2 (getter de [this+0xb0]) -> ClientInterface
0x4e3ea4  ClientInterface.vt[0x18] = 0x66f1f5
             if ([this+0x38] == -1) return 0
             else return ((void**)[this+0x2c])[[this+0x38]]     <- vetor de clientes
0x4e3ea9  test eax,eax / je 0x4e3f68                    <- DESISTE
```
Medido em todas as rodadas (`[bk]`):
```
[bk] ClientInterface=0x1b45df50 vt=0x00dd3c1c | [+0x2c]=0 [+0x30]=0 -> 0 clientes
     | [+0x38](id)=0xffffffff | vt[0x18]=0x0066f1f5
[bk] ClientInterface.vt[0x18]=0x0066f1f5() -> 0x00000000  (0 == MURO do 0x4e3eab)
```
Ou seja: **o `Backend` e o `ClientInterface` existem; o que não existe é CLIENTE nenhum no vetor do
backend** (`+0x2c`/`+0x30` vazios, `+0x38 = -1`). O vetor só é preenchido pelo fluxo de conexão do
EABackend, e `[+0x38]` só é escrito pelo setter `0x66f2b9` (chamado de `0x66fc28` e `0x67002a`,
ambos métodos do `ClientInterface`). Nada disso roda com um servidor de protocolo falso: o backend do
jogo nunca vê um cliente conectado.

## 3. `host faults` — atribuição (importante para ler a série inteira)

`host faults` nesta série **é dominado pelas varreduras de heap do probe**, não pelo guest:
`lp_scan_multi` com `PCOWIDE` cobre `0x40000000..0x6D000000` (≈185 mil páginas) e cada página não
comprometida custa um fault host.

| rodada | faults | varredura rodou? |
|---|---|---|
| **BK5 (fase servidor, SEM knobs de nível/scan)** | **431** | **não** — abaixo do baseline 1508 |
| BK1 (BACKEND=3, sem fase servidor) | 490 | não (nível não chegou ao `LEVELDONE`) |
| BK3 (fase servidor + nível) | 20 730 | sim (1×) |
| BK4 (fase servidor + nível + probe) | 48 483 | sim (2×: `pos-game` + `pos-fpgame`) |

BK5 é a rodada **limpa**: `WRFIELD=1 ARCHDBG=1 FORCEJOIN_SRV_AT=800` e nada de `FORCELEVEL`/
`PCOWIDE`/`FPGAME` → **431 host faults** e o `0x408f22` medido (`ret=0x00408f25`). Sem os knobs de
nível o `0x4e3d86` natural não chega a ser chamado (a etapa de spawn do GameServer é parte do start
do nível, ver BK4).

Faults por rip em BK4: `26946/5000/5000/5000` em quatro rips fixos (o laço de varredura). Portanto
o número **não** mede dano no guest; mede quantas páginas o probe tocou. Pela regra do card
(`>5000 invalida a rodada`) BK3/BK4 **não valem como rodada de gate de frame** — e de fato não houve
frame: `[census] xform V=0 P=0 W=0` e **nenhum PNG** novo (`/tmp/match50` sem `frame_*.png`; a
rodada morre por volta do `present 800`).

## 4. Gate — item por item

| item | resultado |
|---|---|
| (a) `Backend` instanciado via `ClassManager.vt[0x40]` | **SIM** — `desc{Backend,0x1d901,0x1d902,2}` → `[dest]=EABackend vt 0xd565b4`; e o próprio jogo o cria em `0x860a8c` |
| (a) `0x408f22` medido **com endereço de retorno** | **SIM** — `ret=0x00408f25`, `name="Game" id2=0x1d8aa`, com `GSIsServer=1` (`FORCEJOIN_SRV_AT=800`) |
| (b) `GameServer` sub-vt slot 0x20 chamado pelo chamador NATURAL | **SIM** — `0x4e59c7 call [edi+0x20]`, `this=Game+0xa8`, `ret=0x004e59ca` |
| (b) efeito do spawn (`applySpawnData`) | **NÃO** — desiste em `0x4e3eab`: `ClientInterface` sem clientes (`+0x2c/+0x30 = 0`, `+0x38 = -1`) |
| `[census] V/P/W ≠ 0` | **NÃO** — `V=0 P=0 W=0` em todos os presents |
| PNG com md5 novo | **NÃO** — nenhum PNG gerado (rodada termina antes do `GLDUMP=900`) |
| host faults | **431 (BK5, rodada limpa)** / 490 (BK1) / 20 730 (BK3) / 48 483 (BK4) — os altos são a varredura, ver §3 |

**PASS parcial, honesto:** (a) fechado e (b) fechado *como caminho* (o dispatch natural existe e foi
medido); o que falta não é mais o `Backend` — é um cliente no vetor do backend e o resto da cascata
de render, que segue independente.

## 5. Instrumentos novos (OFF por padrão)

| knob / função | o que faz |
|---|---|
| `BACKEND=<1..3>` (`pool_local_probe.c`) | despeja registro do ClassManager (298 entradas), `vt[0x48]("Backend")`, EABackend (`+0xac/+0xb0/+0xb4`), `ClientInterface` (`+0x2c/+0x30/+0x38`, vetor de clientes, `vt[0x18]`), e cria um `Backend` pelo descritor `0x4065fc` + `ClassManager.vt[0x40]`. `>=2` chama `0x4e3d86` (rotulado) e `>=3` usa o setter `0x66f2b9`. Roda depois do `startServer` e no `LEVELDONE` (até 3×). |
| `GSSERVER=1` | escreve `GSIsServer` pelo setter do jogo (`SettingsRepostitory vt[0x54]` = `0x857561`→`0x85736b(name,&byte)`) antes do `startServer`. **Nota:** com FORCEJOIN o hook `fj_bool_get` continua respondendo 0 — o caminho que funciona é o knob já existente **`FORCEJOIN_SRV_AT=<dispatch>`**, que liga `g_fj_want_server` e faz o hook devolver 1. |
| `bfh_arch_dump` (slot `vt+0x40`) | agora imprime **`ret=`** → prova do call site (`0x408f25` servidor / `0x4090d7` cliente / `0x860a91` módulos). |
| `R_0454_pair.sh` | gate desta série (server `MAPA=4 MAPB=4 ACCEPT/ACCEPTROSTER/SCRIPT`, cliente `NETOPIMPL_TXN=9`, `FORCEJOIN_QUIT=0`, `CENSUS`, `GLDUMP`), com `flock /tmp/bfh_run.lock`. |

## 6. Próximo endereço

1. **Popular o vetor do backend**: achar quem faz push em `ClientInterface+0x2c` (crescimento do
   vetor de 4 bytes) e o evento de backend que o dispara. `0x66fe36` (ctor do `ClientInterface`) tem
   **1** chamador: `0x4b5533` (ctor do EABackend) — logo o vetor nasce vazio por construção e só o
   fluxo de conexão do EABackend o alimenta.
2. **Não reabrir o `Backend`**: ele existe (`[0x115cdc0]`, vt `0xd565b4`) e é criado pelo jogo em
   `0x860a8c`. O `[+0x38] = -1` é estado normal de "nenhum cliente".
3. A cascata de render (`PCO`/`Camera`/`SetTransform`) é independente deste muro: mesmo com o
   `GameServer` vivo e o spawn deserializado, `applySpawnData` não roda e nenhuma câmera é criada.
