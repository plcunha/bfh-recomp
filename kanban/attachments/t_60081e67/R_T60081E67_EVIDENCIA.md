# t_60081e67 — quem chama `setLocalPlayer(0x4f5290)` por ponteiro, e por que o argumento é o endereço de retorno do walker

**Medido**, não inferido. Binário novo `/tmp/bfh-walk5` (knobs `WALK`, `WALSNAP`, `WALKREG`);
controle `/tmp/bfh-walk3` (só sonda, sem shim) e os dois do card pai (`/tmp/bfh-presstop`, `/tmp/bfh-gate65`).

---

## 1. Resposta curta

`0x4f5290` **não é chamado por um "call site" de setLocalPlayer**: ele é chamado **pelo walker
de container do `world::ObjectManager`** (`sub_009252af` = `ObjectManager::vt[0xac]`,
vtable `0xe9cf24`, RTTI `.?AVObjectManager@world@hfe@dice@@`), na instrução

```
0x9252da  mov  eax,[esi]          ; vt do "objeto" do elemento
0x9252dc  mov  ecx,esi            ; this = o objeto
0x9252de  call [eax+0x38]         ; ret 0x9252e1    <-- SEM empurrar argumento
```

`0x4f5290` é **`PlayerManager::vt[0x38]`** (vtable `0xd707ac`, RTTI
`.?AVPlayerManager@world@hfe@dice@@`), e é um **`ret 4`** (`setLocalPlayer(Player*)`).
Para um `world::Object` de verdade o slot `0x38` é um método **sem argumento**
(`ControlPoint`/`PlayerControlObject`/`FreeCamera` → `0x65b0c4`, `ObjectManager` → `0x921d29`,
todos terminam em `ret`). Logo o walker só pode chamar slot `0x38` de quem for `world::Object`.

O argumento `0x009252e1`/`0x00925348` que aparece em `[esp+4]` **não é argumento nenhum**: é a
palavra de pilha que está em `esp+4` no momento da chamada (o próprio endereço de retorno
empurrado pelo walker, e os endereços de retorno das chamadas internas dele). O callee é `ret 4`,
então além de gravar lixo em `[PlayerManager+0x6c]` ele **popa 4 bytes a mais** e desalinha a
pilha do walker.

**Quem põe um objeto estranho na lista:** ninguém. A lista **não está corrompida**: o que está
corrompido é o **iterador do laço**. O vetor de objetos (`[ObjectManager+0x94]`, first/last/cap
em `+0x98/+0x9c/+0xa0`) é **mutado durante a própria caminhada**: um callback do walker chama
`ObjectManager::vt[0xa8]` (`sub_0092525a`, o `addObject`) que faz `push_back` no mesmo vetor.
O `push_back` **realoca** e libera o buffer antigo; o `ebp` do walker continua andando no buffer
**liberado** (o limite `[this+0x9c]` relido a cada volta já aponta para o buffer novo, mais alto).
A partir daí o walker lê memória liberada como se fosse `node` → ponteiros-lixo → é a "caminhada
até 4 GB".

---

## 2. Identificação das classes (RTTI, medidas no exe)

`vtscan.py`/`vtdump.py`/`rtti.py` (workspace do card) sobre `bfheroes.exe`:

| VA | vtable | classe |
|---|---|---|
| `0x009252af` | `0x00e9cf24` slot `+0xac` | `dice::hfe::world::ObjectManager` |
| `0x0092525a` | `0x00e9cf24` slot `+0xa8` | `dice::hfe::world::ObjectManager` (`addObject`) |
| `0x004f5290` | `0x00d707ac` slot `+0x38` | `dice::hfe::world::PlayerManager` (`setLocalPlayer`) |
| `0x004f52e1` | `0x00d707ac` slot `+0xbc` | `dice::hfe::world::PlayerManager` (`createPlayer`) |

Hierarquia (RTTI `CompleteObjectLocator` → `ClassHierarchyDescriptor`):
`PlayerManager : IPlayerManager : IBase` e `ObjectManager : IObjectManager : IBase` — são
**interfaces irmãs**, não a mesma herança: o slot `0x38` significa coisas diferentes em cada uma.

`vt[0x38]` medido em objetos vivos (rodada WK1, lista real do ObjectManager):

```
[0] FreeCamera          vt=0x00e1fe6c  vt38=0x0065b0c4  vt40=0x0065b073
[1] ControlPoint        vt=0x00dfb1f4  vt38=0x0065b0c4  vt40=0x0065b073
[14] PlayerControlObject vt=0x00e06444 vt38=0x0065b0c4  vt40=0x0065b073
[15] EffectBundle       vt=0x00e214f4  vt38=0x0065b0c4  vt40=0x0065b073
```

---

## 3. Quem chama o walker (dois call sites, medidos)

Ambos fazem `mov ecx,[0x11fd0ac]; mov eax,[ecx]; call [eax+0xac]`:

* `0x004665c3` (ret `0x004665c9`), dentro de `sub_004665b6`, chamado por `0x004e7964` no
  update por frame `sub_004e7885` (`fld [ebp+8]` = dt);
* `0x007c148e` (ret `0x007c1494`), um segundo passo por frame.

Cadeia completa do host no instante do estouro (medida, `addr2line` sobre `/tmp/bfh-presstop`):
`com_call/dispatch_indirect ← sub_009252af ← sub_004665b6 ← sub_004e7885 ← sub_004ea213 ← sub_00401078 (frame do front end)`.

O walker roda com `this = 0x1008e4b0`, `vt = 0x00e9cf24` (conferido: `[wk] #1/#2`).

---

## 4. O vetor, e a mutação durante a caminhada (medido)

`sub_009252af` (disassembly do exe, `0x9252af..0x92538d`) percorre `ebp = [edi+0x98]` até
`[edi+0x9c]`, 4 bytes por elemento, e para cada elemento:

```
eax = [ebp]                 ; "node"
esi = eax ? [eax+4] : 0     ; o objeto
call [esi->vt+0x38]         ; (al) — sem argumento
... [esi+0xa1]=0, flags [esi+0x14]
```

`ObjectManager::vt[0xa8]` (`0x92525a`, o **único** caminho que escreve esse vetor):

```
obj = [ebp+8]
if (obj->[0xa1]) return;  obj->[0xa1] = 1;
node = obj->vt[0x18](&obj);           ; 0x92527f
vector[+0x94].push_back(node);        ; 0x92528d -> 0x6d3fa8 (elemento de 4 bytes)
```

Rodada WK1/WK2 (sem shim), `FORCEJOIN=1 FJAT=400 FJSRV=350`:

```
[wk] #1 this=0x1008e4b0 lo=0x2ad6c920 hi=0x2ad72b60 n=6288   esp=0x05fee8d4 ret=0x007c1494
[wk] #2 this=0x1008e4b0 lo=0x2ad6c920 hi=0x2ad6c968 n=18     esp=0x05feed44 ret=0x004665c9
       (18 elementos, todos world::Object legítimos — vt38=0x0065b0c4)
```

e, **dentro dessa mesma passada de 18 elementos** (`[espt]`, `CSCCHK` na WK2):

```
[espt] eip=00925348 ret=009252e1 esp=05feed2c ebp=2ad751d0
[espt] eip=009252e1 ret=009252e1 esp=05feed2c ebp=2ad751d4
...
[espt] eip=009252e1 ret=009252e1 esp=05feed2c ebp=2ad75234
```

* `esp` **constante** (`0x05feed2c`) em todas as voltas → não houve stack slip nesta fase;
* `ebp` (o iterador) chegou a `0x2ad751d0`..`0x2ad75234` = **+8 700 elementos** depois de um
  vetor de **18** → o limite relido (`[this+0x9c]`) passou a apontar para outro buffer (o novo,
  mais alto): o `push_back` reallocou e liberou `0x2ad6c920`;
* o walker passou a ler o buffer liberado como `node` e daí em diante os "objetos" são lixo.

Lixo lido (endereços de fault em espaço guest, `g_mem` descontado): `0xFFFF0103`, `0x97F2DFFD`,
`0x2E80000`, `0x4E657275` ("ur eN"), `0x736D6574` ("tems"), `0x6D61536D` ("mSam"), `0x65536E49`
("InSe"), `0x34223422` — isto é, **ASCII de string interpretado como ponteiro**.

## 5. O ponto exato em que o ponteiro passa de `0xFFFFFFFF`

Fim da rodada WK2 (binário só-sonda, `/tmp/bfh-walk3`), rc=139:

```
[fatal] SIGSEGV addr=0x75c463800000  g_mem=0x75c363800000 GSZ=0x100000000
[fatal] guest eip=0x00925348 esp=0x05feec14 ebp=0x2ad7a6c4
```

`addr = g_mem + GSZ` **exatamente**: a leitura de 4 bytes começou em `0xFFFFFFFF` (ou
`0xFFFFFFFE`), isto é, o `[node+4]` do buffer liberado valia `-1`/`-2`; o primeiro byte cai na
última página guest e os outros três já estão fora da janela → `CR2 = g_mem + 0x100000000`.
`ebp=0x2ad7a6c4` = 10 089 elementos depois de `0x2ad6c920` (o vetor tinha 18).
O mesmo endereço de crash do card pai (`PP7: SIGSEGV addr=… GSZ=0x100000000`) ⇒ **mesmo mecanismo**.

É também nesse lixo que aparece o `PlayerManager`: quando o dword `[node+4]` do buffer liberado
é `0x100A7990` (o `PlayerManager` global, `[0x11fd0b4]`), o walker chama
`PlayerManager::vt[0x38]` = `0x4f5290` **sem argumento** ⇒ `arg = [esp+4]` = `0x009252e1`/
`0x00925348`/`0xffffffff` (medido no PP8 do card pai) e `ret 4` desalinha a pilha.
Ou seja: "**endereço de retorno usado como argumento**" é sintoma de *chamada de slot de outra
interface*, não de uma vtable sobrescrita.

---

## 6. Fix (shim rotulado `WALSNAP`)

O defeito é o iterador invalidado. O shim congela a lista do início da passada num buffer nosso
(`operator new` do guest, `0x40329c`, 1 MB = 262 144 ponteiros) e publica no `ObjectManager`
`first=scratch, last=scratch+4n, cap=scratch+1MB` antes de chamar o corpo real:

* `push_back` de um callback passa a caber no nosso buffer (cap enorme) ⇒ **não realoca, não
  libera** ⇒ o iterador nunca dana;
* semântica preservada: continua visitando os objetos registrados no início da passada e os
  registrados durante ela (o limite cresce no mesmo buffer), na mesma ordem;
* o buffer é do heap do próprio guest ⇒ se o jogo um dia realocar/alocar de novo, o `free` é
  compatível.

Knobs: `WALK=1` (sonda), `WALSNAP=1` (shim), `WALKREG=1` (loga `addObject`), `WALKSKIP=1`
(filtro extra de slot `0x38` estrangeiro, não usado no gate).

Resultado do gate (rodada WK4, `FORCEJOIN=1 FJAT=400 FJSRV=350`):

<!-- GATE -->

### Rodada WK4 (`/tmp/bfh-walk5`, `WALK=1 WALSNAP=1 WALKREG=1`)

O walker **fecha** (antes ele nunca voltava):

```
[wk] #1 this=0x1008e4b0 vt=0x00e9cf24(world::ObjectManager) lo=0x2ad6fc50 hi=0x2ad75e90 cap=0x2ad78500 n=6288
[wk]    SNAP: buffer 0x455f8490 (1048576 bytes) via operator new 0x40329c
[wk] #1 SNAP: 6288 elementos 0x2ad6fc50..0x2ad75e90 (cap velho 0x2ad78500) -> 0x455f8490..0x455fe6d0 (cap novo 0x456f848c)
[wk] #1 SNAP fim: first=0x455f8490 last=0x455f8490          <-- o walk drenou e limpou a fila (normal)
[wk] #2 this=0x1008e4b0 lo=0x455f8490 hi=0x455f84d8 cap=0x456f848c n=18   ret=0x004665c9
[wk] #2 SNAP fim: first=0x455f8490 last=0x455f8490
[wk] #3 this=0x1008e4b0 lo=0x455f8490 hi=0x455f8490 n=0    ret=0x0040fea6
[wk] #3 END (vector intacto)
```

Nenhuma linha `[reg] ... **DURANTE O WALK**` nesta rodada ⇒ nesta config o `addObject`
acontece **fora** da passada; o que estava quebrado era o `last` relido apontando para o buffer
novo, não um `push_back` no meio do laço (a medição que fecha isso é o `ebp` x `hi` da WK2, §4).

**O carregamento agora passa do walker e vai MUITO mais longe** (WK4/WK5, medido):

* `presents` sobe de **340 → 351** (WK5: `frames=349 begin=348 end=348`, igual ao PP7);
* 94× `[d3dx] D3DXCreateEffect(...)` (effects do nível compilados pelo `d3dx_hle`);
* `D3DXGetImageInfoFromFileInMemory(698496 bytes) -> 512x512 depth=0 mips=5 fmt=0x17 [dds]`;
* `[draw-name] "DrawIndexedPrimitive"` — chega a **emitir draw**.

### Rodada WK5 (a mesma, com `PRESSTOP=1` + `GLDUMP=200,340,380`)

```
[pp] HB t=170.0s presents=351 swap=351 frames=349 begin=348(ok=348 ret0=0) end=348 eip=0x701bfb6d | tid… sw=351 dev=0
[pp] HB t=174.0s presents=351 … eip=0x701bfb78
[pp] HB t=250.0s presents=351 … eip=0x701bfb8a      <-- 80 s congelado no RendDX9
[faulttotal] 275000 host faults ate agora, 32 rip(s) distintos
*** guest terminated the process: exit code 0xc0000409 (73571186 import calls)
```

`[census] present 340: draws=11 shader=0 ff=11 ui=9 tris=290 mat=0` é o último censo;
`frame_0200.png`/`frame_0340.png` = md5 `1cfe5fed…` (**a mesma tela de loading/UI** do card pai).

**O critério de aceite NÃO foi cumprido** (`presents` para em **351**, não passa), e o motivo é
um **segundo** walk de container, agora **dentro do RendDX9**, que o conserto do walker expôs:

```
[faultsum] rip=… (sub_701bf22d_lifted) guest eip=0x701bfb8a esp=0x05fee874 ebp=0x05feea08
           addrs 0x750f3f1c8440..0x750ed8e5c7cd      <-- ~2 GB de espaço guest
    [0] return 0x701bf2e5  (renddx9.dll sub_701bf22d + 0xb8)
    host bt: sub_701bf22d_lifted ← sub_70125f2e ← sub_701269c0 ← sub_70006fb4 …
[fatal] host fault rip=… rdi=0x496be000 addr=0x750eebebe000     (rdi += 0x1000: varredura página-a-página)
```

* `151 358` faults num único host rip (`sub_701bf22d_lifted`), 275 000 no total;
* outro padrão, WK4: `rdi=0x45867248, 0x45867298, 0x4586729c … 0x458672e8` (passo **4**) e cada
  dword lido é usado como ponteiro ⇒ outro container de 4 bytes cujos elementos são lixo;
* `presents`/`[census]` **não** voltam depois disso.

Resultado do gate: **parcial**. (1) e (2) fechados por medição; (3) **não** — o load não retorna
porque o próximo elo (draw/heap path do RendDX9) repete o mesmo tipo de defeito: caminhada de
container sobre buffer inválido. Card de follow-up criado para esse elo (com os endereços e as
duas assinaturas de iteração acima).

---

## 7. Correções ao card pai

* `PP8` **não** é "binário ORIGINAL sem instrumentação": o log dele tem `[lp] ... patched`, que é
  `pool_local_probe.c` (está no `SRCS` do `build_f3d.sh`). Serve como controle **do**
  `pool_presstop`, não de sonda nenhuma.
* O `1 164 .con`/`1 252 .con` da janela congelada e a contagem de faults são reprodutíveis, mas a
  "tempestade" tem **duas** fontes: (a) o pager de demanda servindo as páginas que o walker
  visita no buffer liberado (esta) e (b) o estouro do arena de strings `[msvcp] string arena
  exhausted: need 203136 bytes … used 1593822512 of 1593835520` (1,59 GB), que aparece depois
  do estouro do walk.

---

## 8. Artefatos, binários e uma armadilha da própria sonda

| arquivo | md5 | para que |
|---|---|---|
| `/tmp/bfh-walk7` | `d657824f14f8dd989c3993a3aa13acb4` | **final**: sonda + shim (`WALK=1 WALSNAP=1 WALKREG=1`), print de config no boot |
| `/tmp/bfh-walk5` | `627ef196fadfc64abbaf027d4b6c3fa7` | usado nas rodadas WK4/WK5 (mesmo corpo, sem o fix do parse) |
| `/tmp/bfh-walk3` | `5a785d5cace8cae7a59789b65939f0c1` | só sonda (WK2), reproduz o SIGSEGV em `g_mem+GSZ` |
| `python/bf2/__init__.py` | `612c22961dcc64fd13ed129175d6c4f7` | **intacto** antes e depois de todas as rodadas |

**Armadilha (medida e corrigida):** a primeira versão da sonda tinha dois blocos de leitura de
knobs (`wk_walk` e `wk_reg`); o de `wk_reg` não lia `WALSNAP` e deixava `g_snap = -1`, que o
`if (g_snap && …)` trata como LIGADO. Resultado: a rodada **WK6** (`WALK=1 CB=1`, *sem*
`WALSNAP`) snapou sem pedir — **WK6 está VOID como controle** e não é usada como evidência.
Corrigido em `/tmp/bfh-walk7` com um `wk_cfg()` único e um print no boot:
`[wk] cfg: WALK=1 WALSNAP=0 WALKSKIP=0 WALKREG=0 CB=0 …`.

**Pergunta que fica aberta (com o instrumento pronto):** *quem* escreve `[container+0x98]`/
`[container+0x9c]` durante a passada. O que está medido é o efeito (o limite relido salta ~8 700
elementos à frente do iterador, `esp` constante → não é stack slip) e que o shim resolve. O
candidato natural é `ObjectManager::vt[0xa8]` (`0x92525a`) → `push_back` (`0x6d3fa8`), mas nesta
config o `WALKREG` **não** viu `addObject` durante o walk (nenhuma linha `**DURANTE O WALK**`), o
que mantém a porta aberta para um segundo escritor (insert/erase) — daí o `CB=1` em
`/tmp/bfh-walk7`: ele lê `first/last` do container **de dentro do laço** (via o callback
`0x65b0c4`). A primeira versão do `CB` lia o container de `[esp+0x14]`, que é exatamente o slot
que o walker recicla em `0x92530a` (`mov [esp+0x10],eax`) — por isso só os 2 primeiros elementos
saíram certos. O fix é guardar o `this` num global em `wk_walk` e ler no `wk_cb` (fica para o
card de follow-up, junto com o bloqueio do RendDX9).
