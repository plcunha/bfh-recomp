# t_66480621 — quem popula `ClientInterface+0x2c`: **estático fechado**, fluxo natural **nunca emite**

Binários: `/tmp/bfh-cicli2` `9added552322b1441ec353c9afcd682a` (CT1/CT2),
`/tmp/bfh-cicli3` `ad4023cc48ba32f36a724236ac63ac1c` (CT4, + CIFORCE),
`/tmp/bfh-cicli4` `d7ebf06a65163891e20a123cbde44c30` (CT5/CT6/CT7, + CISTATE). Evidência bruta:
`R_66480621_GATE.txt`.
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**, conferido).
1 writer (`pool_local_probe.c`, `build_f3d.sh`, `R_66480621_pair.sh`), `flock /tmp/bfh_run.lock`.
Receita: `MAPA=4 MAPB=4 ACCEPTROSTER=2 SCRIPT` no servidor, `NETOPIMPL_TXN=9`, `FORCEJOIN_QUIT=0`,
`FORCEJOIN_SRV_AT=800`, `MAPA/MAPB` 4/4, `GLDUMPDIR` criado por `mkdir -p`.

---

## 0. Resultado em uma linha

O **push existe, é único e está identificado**: `0x66ffb9  call 0x670bdc` dentro de
`ClientInterface::addClient(Client*)` = `0x66ff61`; o vetor é o **container em `ClientInterface+0x28`**
(begin `+0x2c`, end `+0x30`, cap `+0x34`, elemento de 4 B) e o `std::vector::push_back` é
`0x670bdc` (cresce por `0x670b3c`→`0x67097f`, grava o elemento em `0x670ae4`, atualiza `[vec+8]`
em `0x670c04`). **Esse push não é chamado por nenhum evento que o nosso cliente emita**: a cadeia
inteira (`EABackend` slot 23 → `ClientInterface::refreshClients` → registro do
`LocalSoldierLookupCallback` → callback slot `+0x0c` → `addClient`) **nunca roda**, medido com
símbolo ocupado (pega call direto *e* indireto). O gate que falta está medido em roda, com nome e
endereço: `EABackend+0x19c`, `+0x1b8`, `+0x1d4` = **0** e a coleção de origem (`EABackend+0x188`)
**sem vtable** (0). Consequência: `[+0x38]` continua `-1`, `vt[0x18]` → 0, `0x4e3d86` → `0xff`,
`applySpawnData` = 0 chamadas, `[+0x164]` = `0xffffffff`.

---

## 1. Estático: a cadeia completa do push (endereços medidos no binário)

```
0x66ff61  ClientInterface::addClient(Client* c)      [não-virtual; 1 chamador em todo o .text]
  0x66ff78  eax=[c];  call [eax+0xbc](1)            ; c->vt[0xbc](1)
  0x66ff7a  ebx = &this+0x28                        ; o CONTAINER do vetor
  0x66ff7d  ecx = [ebx+8]-[ebx+4] >> 2              ; count = (end-begin)/4
  0x66ff89  call c->vt[0x24](count)
  0x66ff92  call this->vt[0x38]()                   ; (slot 14 = 0x66f8c2)
  0x66ff98  call c->vt[0x30](eax)
  0x66ffa8  call [this+8]->vt[0x7c](&tmp)           ; EABackend -> string de contexto
  0x66ffb7  ecx = ebx
  0x66ffb9  call 0x670bdc                           ; <== O PUSH  (ret 0x66ffbe)
  ...      compara nome com [this+0x74]/[this+0x10] via memcmp(*0x12b98b0)
  0x67002a  call 0x66f2b9                           ; grava [+0x38] se o nome casar
```

`0x670bdc` = `push_back(container*, value)`:

```
0x670be3  edi = [esi+8]                 ; end
0x670be6  call 0x6701c0                 ; capacidade
0x670bf0  ecx = (edi - [esi+4]) >> 2    ; count
0x670bfa  jae 0x670c09                  ; se cabe:
0x670bfe  push edi / push 1 / call 0x67095f  ; constrói no fim -> eax
0x670c04  mov %eax,0x8(%esi)            ; END = novo
0x670c0e  (senão) call 0x670b3c -> 0x67097f (insert com realocação)
elemento é gravado em 0x670ae4  mov %ebx,(%eax)
```

Quem chama `addClient` (único chamador, medido por varredura de `call rel32` em todo o .text):

```
0x670c53  call 0x66ff61         dentro de 0x670c47
0x670c47  = slot +0x0c da vtable 0xdd3bdc
0xdd3bdc  RTTI .?AVLocalSoldierLookupCallback@backend@hfe@dice@@
          objeto de 0xc B alocado em 0x66fc5c e 0x66fd10 com {vt=0xdd3bdc, +4=0, +8=ClientInterface}
```

Quem registra esse callback:

```
0x66fc9f  ClientInterface::refreshClients(collection)      [não-virtual; 1 chamador]
  0x66fcb0  orl $-1,[this+0x38]                  ; reseta o índice
  0x66fcb7  call 0x670924(&this+0x28)            ; limpa o VETOR de clientes
  0x66fcbc  call 0x41629d(&this+0x40)            ; limpa o std::map nome->???
  0x66fce2  call collection->vt[0]()             ; COUNT da coleção de origem
  loop i < count:
    0x66fced  call collection->vt[4](i)         ; item
    0x66fd09  call 0x414deb(&this+0x40, ...)    ; map insert
    0x66fd10  new(0xc) LocalSoldierLookupCallback{vt=0xdd3bdc, +8=this}
    0x66fd35  eax = [this+8]->vt[0x78]()        ; EABackend -> serviço de lookup
    0x66fd43  call [eax_vt+0x08](&nome, cb)     ; registra o lookup por NOME
```

Quem chama `refreshClients`:

```
0x4b48d9  call 0x66fc9f        dentro de 0x4b4863
0x4b4863  = slot +0x5c (índice 23) da vtable 0xd5653c (EABackend, .?AVEABackend@backend@hfe@dice@@)
0x4b449d  call *0x5c(%eax)     dentro de 0x4b43b6 — a MÁQUINA DE ESTADOS do EABackend,
                               chamada como slot 0 da vtable 0xd56534 (0x4b4077)
```

Gate exato do slot 23, no disassembly de `0x4b43b6`:

```
0x4b43d9  if ([eb+0x184] > 2) { [eb+0x180] = 3; return; }        ; contador de tentativas
0x4b43f7  if (eb->vt[0x64]()) { eb->vt[0x44](); return; }
0x4b440a  if (eb->vt[0x60]()) return;
0x4b4419  if (!eb->vt[0x54]()) return;                            ; stub `ret` -> passa
0x4b4424  if ([eb+0x1d4] == 0) goto 0x4b4472
0x4b442c  if ([eb+0x19c] == 0 && [eb+0x1b8] == 0)  -> 0x4b4450 -> ...
0x4b4472  if ([eb+0x19c] != 0 || [eb+0x1b8] != 0)
0x4b449d     call eb->vt[0x5c](&eb+0x188, &eb+0x1a4)             ; == 0x4b4863(refreshClients)
```

Ou seja: **o evento que popula o vetor é o "sync de clientes/soldados" do EABackend**
(slot `+0x5c`), disparado pela máquina de estados de `0x4b43b6`, que exige
`[eb+0x1d4] != 0` **e** (`[eb+0x19c] != 0` **ou** `[eb+0x1b8] != 0`). Esses campos são zerados
pelo reset de settings do EABackend (`0x46587e`/`0x46589d`/`0x4658bc` = `0`), e só ganham valor
no fluxo de join/game do backend — que a injeção do FORCEJOIN não percorre.

---

## 2. Estático: o setter de `[+0x38]` (`0x66f2b9`) e os dois chamadores

```
0x66f2b9  ClientInterface::setSelectedIndex(int)         [1 instrução útil: [this+0x38] = arg]
   chamador A: 0x66fc28 dentro de 0x66fba4  ClientInterface::selectClient()
   chamador B: 0x67002a dentro de 0x66ff61  addClient()   (só quando o nome do cliente casa)
```

`0x66fba4 selectClient()` (função-medida, corpo lido):

```
0x66fbb2  flags = (flags & ~5) | 2
0x66fbbb  push $0xdd3958 -> std::string           ; chave de settings
0x66fbd8  SettingsRepostitory[0x11df15c]->vt[0x44](&key, &this+0xc)   ; valor -> this+0xc
0x66fbf5  eax = this->vt[0x20](&this+0xc)         ; slot 8 = 0x66f207 = findByName(name)
0x66fbfe  se achou:  vt[0x24]() = count, compara com c->vt[0x20]() (índice do cliente)
0x66fc28     call 0x66f2b9(indice)                ; <== ESCREVE [+0x38]
0x66fc2f  se NÃO achou: lookup no map this+0x40 e registra outro LocalSoldierLookupCallback
```

`0x66f207` (vt[0x20]) = `findByName(std::string*)`: itera `i` em `[0, vt[0x24]())`, pega
`vt[0x1c](i)` (get) e compara com `c->vt[0x14]()` por `memcmp`.

Quem chama `selectClient`:

```
0x4b38d4  call 0x66fba4        dentro de 0x4b38bb
0x4b38bb  = slot +0x08 (índice 2) da vtable 0xd5653c (EABackend)
0x4b38ce  ecx = [EABackend+0xb0]     ; == ClientInterface
```

Conclusão do item 2 do card: **os dois caminhos que escrevem `[+0x38]` dependem do MESMO evento**
(o sync/refresh que enche o vetor); sem cliente no vetor, `selectClient` não acha o nome
`GSPlayerName` e não escreve nada.

---

## 3. Medido em roda

### CT2 — binário `/tmp/bfh-cicli2`, símbolos ocupados (pega call DIRETO e indireto)

Os 5 pontos chamados por `call rel32` (ctor `0x66fe36`, `addClient` `0x66ff61`,
`refreshClients` `0x66fc9f`, `selectClient` `0x66fba4`, `push_back` `0x670bdc`) foram
**renomeados no shard** por `build_f3d.sh` (`objcopy --redefine-sym ..._lifted`) e
`pool_local_probe.c` passou a ocupar os símbolos — é a única forma de medir call direto
(a armadilha do `0x80a45a`/`0x80904d`).

```
[ci] CICLI armed: simbolos diretos 0x66fe36/0x66ff61/0x66fc9f/0x66fba4/0x670bdc ocupados
     | cb=1 s23=1 s2=1
[ci] ctor 0x66fe36 #1 parent=0x1004b870 -> obj=0x1bd300b0 vt=0x00dd3c1c vec=0 [+0x38]=0xffffffff
     ret=0x004b5538
```
**Uma única construção** do `ClientInterface` na rodada inteira (a do init do EABackend,
`ret 0x4b5538` = `0x4b5533 call`), **com o vetor vazio**, e **zero** chamadas de
`addClient`/`refreshClients`/`selectClient`/callback/push/slot23/slot2 até o fim da rodada:

```
grep -c '\[ci\]'  = 2   (só o "armed" e o ctor)
```

### CT4 — `/tmp/bfh-cicli3` com `CIFORCE=1` (mede o gate no instante do `0x4e3d86` natural)

```
[forcejoin] fase SERVIDOR: 0x408d3b this=0x1003ed50 (dispatch 800)
[wf] spawn-deserializer 0x4e3d86 #1 this=0x1caa9a38 a1=0x10040378("POCHero") ret=0x004e59ca
[ci] force: EABackend=0x1004b870 ci=0x1bd300b0 vec=0 [+0x38]=0xffffffff
     | eb+0x180=0 +0x184=0 +0x19c=0 +0x1b8=0 +0x1d4=0
[ci] force: fonte eb+0x188 sem vtable valida (vt=0x00000000)
[ci] force: fonte eb+0x1a4 sem vtable valida (vt=0x00000000)
[ci] force: final vec=0 [+0x38]=0xffffffff
[wf] spawn-deserializer 0x4e3d86 #1 -> eax=0x000000ff (255) | applySpawnData #0 | [+0x164]=0xffffffff
```

Isto fecha o item 2 e metade do 3 **por medição, não por inferência**:
- `[+0x38] = -1` (o setter nunca roda porque não há cliente para achar);
- os três campos do gate do slot 23 estão **0** — a máquina de estados não tem como chamar
  `refreshClients`;
- a **coleção de origem** que ela passaria (`EABackend+0x188` / `+0x1a4`) está **sem vtable (0)**:
  nem forçando `refreshClients` na mão haveria item para iterar.

### CT5/CT6 — `CISTATE`: o handler do EABackend RODA, com o gate em zero (rodada completa CT6)

```
[ci] EABackend-hook 0x4b4077 #1   eb=0x1004b870 ... +0x19c=0 +0x1b8=0 +0x1d4=0 | ci.vec=-1 (ci ainda nulo)
[ci] ctor 0x66fe36 #1 parent=0x1004b870 -> obj=0x1bd300b0 vec=0 [+0x38]=0xffffffff ret=0x004b5538
[ci] EABackend-hook 0x4b4077 #1200 eb=0x1004b870 ... +0x19c=0 +0x1b8=0 +0x1d4=0 | ci.vec=0
```
O handler `0x4b4077` (slot 0 da vtable `0xd56534` do EABackend) **é chamado o tempo todo**
(≥1200 chamadas medidas, amostragem a cada 1200) — ou seja, **não é "evento que não chega": a
máquina de estados roda e o gate é que está fechado**. Os três campos que destravam o slot 23
seguem `0` do início ao fim, inclusive depois do `ClientInterface` existir (`ci.vec=0`).
(`*_a`/`*_b` do log são `[ebp+0x70]/[ebp+0x74]` do frame do chamador — valores de pilha
não interpretados; a função não monta o próprio `ebp`.)

---

## 4. Gate — item por item

| item | resultado |
|---|---|
| (1) quem faz push em `ClientInterface+0x2c` | **FECHADO estático**: `0x66ffb9 call 0x670bdc` em `0x66ff61` (`addClient`), vetor = container em `+0x28`. **Medido: 0 chamadas** no fluxo natural |
| (1) qual evento do backend dispara | **FECHADO**: `EABackend` vt `0xd5653c` slot `+0x5c` (`0x4b4863` → `refreshClients`), chamado por `0x4b449d` na máquina de estados `0x4b43b6`, gate `[eb+0x1d4]≠0 && ([eb+0x19c]≠0 || [eb+0x1b8]≠0)`. **Medido: 0 chamadas; gate = 0/0/0; coleção = 0** |
| (2) setter de `[+0x38]` no fluxo real | **FECHADO**: `0x66f2b9`; chamadores `0x66fba4` (`selectClient`, de `EABackend` slot 2 `0x4b38bb`, `ret 0x4b38d4`) e `0x66ff61` (`addClient`). **Medido: 0 chamadas** |
| (3) com 1 cliente no vetor, `0x4e3d86` pelo chamador natural | **NÃO EXECUTÁVEL no fluxo natural** (o vetor só é populável pelo evento acima, que o cliente fake não emite). Sem 1 cliente, medido: `vt[0x18]`→0, `0x4e3d86`→`0xff`, `applySpawnData` 0✅, `[+0x164]`=`0xffffffff` |
| `[census]` V/P/W | **0/0/0** (present 780/800 em CT2) |
| PNG novo | **NÃO** — a rodada termina antes do `GLDUMP=900` (último present útil ≈ 800; nenhum `frame_*.png` em `/tmp/match66480621b`) |
| `0x4b4077` (dono da máquina de estados) roda? | **SIM** — ≥1200 chamadas na rodada CT6, campos `+0x19c/+0x1b8/+0x1d4` = 0 em todas |
| host faults (atribuídos) | **CT7 `FAULTSTOP=1500`**: o rip que repete 1500× é `sub_701bf22d_lifted+0xa094` (= corpo liftado do **RendDX9.dll `0x701bf22d`**, guest `eip=0x701bfb8a`, `eax=ecx=0x46ce5000`, `edi=0`), com a pilha do guest em `renddx9.dll sub_701bf22d +0xb8` ← `sub_702a2e7f` ← `sub_70125f2e+0x38d` ← `sub_006e6943`. Ou seja: **walk/cópia do RendDX9 em 0x46ce5000 (janela 0x4000_0000-0x6D00_0000), uma página não comprometida por 4 KB** → um host fault por página (o pager de demanda commita e o guest repete). **Não é PCOWIDE** (knob desligado) e **não é libGL/llvmpipe** nem o walk de container do `0x69a970`. |
| host faults (número) | CT6 **121 842** / CT2 **174 000** (`[faulttotal]`) / CT1 **99 543** (`grep -c`) / CT7 23 903 (rodada morta de propósito pelo FAULTSTOP). Distribuição CT6: topo `rip` ×100 695 com `rdi` andando de 0x1000 em 0x1000 e `rsi` constante — walk linear de páginas, coerente com a atribuição acima. Contraste: BK5 (fase servidor **sem** nível/spawn) = **431**; é a rodada limpa. |

---

## 5. Instrumentos novos (OFF por padrão)

| knob / símbolo | o que faz |
|---|---|
| `CICLI=1` (`pool_local_probe.c`) | ocupa os símbolos de `0x66fe36/0x66ff61/0x66fc9f/0x66fba4/0x670bdc` (call direto!) e faz `dispatch_patch` em `0x670c47` (callback), `0x4b4863` (slot 23), `0x4b38bb` (slot 2), `0x4b4077` (handler do EABackend). Loga `vec`, `[+0x38]`, nome do cliente (`vt[0x14]`), contagem da coleção. |
| `CIFORCE=1` | no 1º `0x4e3d86` mede o gate (`0x180/0x184/0x19c/0x1b8/0x1d4`) e tenta as duas fontes (`eb+0x188`, `eb+0x1a4`): se a coleção tiver `count>0`, chama `refreshClients`+`selectClient` de verdade. |
| rename no `build_f3d.sh` | bloco novo (idempotente) que troca `sub_0066fe36/…` por `…_lifted` no shard — **obrigatório** para medir funções chamadas por `call rel32` (o `dispatch_patch` só pega `g_dtab`). |
| `R_66480621_pair.sh` | gate da série (servidor `MAPA=4 MAPB=4 ACCEPTROSTER=2 SCRIPT`, cliente `NETOPIMPL_TXN=9 FORCEJOIN_QUIT=0 FORCEJOIN_SRV_AT=800`, `GLDUMP`, `flock`). |

### 5.1 CT5 — o handler do EABackend (`0x4b4077`) roda na rodada?

_PREENCher depois da rodada CT5._

---

## 6. Fallback honesto (o que este card entrega como conclusão)

O vetor `ClientInterface+0x2c` **só é populável pelo EABackend de verdade**: o push está em
`0x66ffb9` (`addClient`) e o único caminho até ele é o `LocalSoldierLookupCallback` registrado por
`refreshClients`, que por sua vez só é chamado pelo slot `+0x5c` do EABackend quando
`[eb+0x1d4] != 0 && ([eb+0x19c] != 0 || [eb+0x1b8] != 0)` e com uma coleção de origem válida em
`eb+0x188`. No nosso fluxo (join injetado, servidor de protocolo falso) **os três campos são 0, a
coleção é 0 e nenhuma das 8 funções da cadeia é chamada** — então `0x4e3ab`/`0x4e3eab`
(`[+0x38] == -1` → `vt[0x18]` = 0) não é um bug a corrigir no cliente: é o backend do jogo sem
nunca ter visto cliente nenhum.

Para destravar por medição honesta seria preciso um `EABackend` real (Blaze/PlayNow/EA Nation
respondendo ao lookup de soldado) **ou** um harness que injete um objeto `Client`/`Soldier`
válido no vetor — o que exige construir a vtable desses objetos em memória (os campos consumidos
por `0x4e3d86` são `vt[0x10]`, `vt[0xc]`, `vt[0x20]`, não apenas um ponteiro), e por isso **não
foi feito**: injetar um ponteiro arbitrário derrubaria o guest em `0x4e3ec7` (`mov (%eax),%ecx`
sobre o retorno de `vt[0x10]`).

---

## 7. Observações de método (para o próximo card)

- **`call rel32` não passa por `g_dtab`**: medir `0x66fe36/0x66ff61/0x66fc9f/0x66fba4/0x670bdc`
  só funcionou depois de renomear o corpo no shard (`objcopy --redefine-sym ..._lifted`) e
  ocupar o símbolo em `pool_local_probe.c`. A rodada CT1 (só `dispatch_patch`) mostrou **0**
  eventos e daria a conclusão errada ("nunca roda") por um motivo falso; a CT2 provou o mesmo
  resultado pelo motivo certo.
- **`FAULTSTOP=<n>` mata** (`_exit(99)`) no n-ésimo fault consecutivo do MESMO rip: serve para
  atribuir (dladdr + pilha do guest + base do binário), **não** para rodada de gate. `FAULTMARK`
  (mesmo contador, não mata) só imprime se um rip repetir em sequência; no storm medido os rips
  intercalam, então `FAULTMARK=3000` não imprimiu nada e `FAULTSTOP=1500` sim.
- Base do binário PIE recoverável da própria pilha do host: `backtrace` traz
  `/tmp/bfh-cicli4(+0x…)` junto com o endereço absoluto; `base = absoluto - offset`
  (CT7: `0x568b7dee7000`), e aí `nm -n` resolve o rip para `símbolo + delta`.
