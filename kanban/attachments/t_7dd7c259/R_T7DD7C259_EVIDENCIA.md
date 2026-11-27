# t_7dd7c259 — congelamento em 0x70041cb3 (descida `std::map<std::string>` do RendDX9)

Medido no harness `/tmp/bfh-map1` (build do workspace), rodadas MAP1..MAP10 com
`FORCEJOIN=1 FJAT=400 FJSRV=350 WALSNAP=1 WALK=1 RDXFIXREG=1` + as sondas novas.
Binário do instrumento: `pool_mapwrap.c` (novo) + `R_T7DD7C259_pair.sh` (novo).

## 0. Resposta curta

`0x70041cb3` **não é** um mapa vazio, nem um `+0x39` errado, nem uma árvore
cíclica. É a descida de `std::map<std::string, …>` sendo chamada com um **`this`
que não é objeto nenhum**: o ponteiro do mapa vem de `[Terrain+0x1b0]`, e o
registrador `esi` que carrega esse `Terrain` foi **destruído por um desvio de
4 bytes na pilha antes do `__SEH_epilog` de `sub_701238c9`** (método de
`hfe::geom::dice::Terrain`). O epílogo então restaura `edi/esi/ebx` de slots
deslocados: `esi` recebe o `edi` salvo (`0x7036eaa8`, um blob de `.rdata` com
`"Vtx_TBase"/"Vtx_Normal"/"Vtx_Position"`), `ebx` recebe o `esi` salvo e `edi`
recebe o cookie de segurança. Com `esi` = `.rdata`, `[esi+0x1b0]` é texto de
`.rdata` (`0x65622074` = `"t be"`), o `std::map` fica em `0x6562209c` e a descida
percorre `.rdata` sem nunca ver `_Isnil` ≠ 0 — laço silencioso, sem fault.

Corrigido o desbalanço (`MAPBAL=1`), a descida daquele caminho fica **sadia**
(medido: `this=0x2a5593f0` = `dice::hfe::geom::Terrain`, `[this+0x1b0]`
commitado, nenhuma `TRANSICAO` para mapa quebrado) — mas a rodada ainda morre
antes de `presents > 351` num **outro** defeito, adiante no mesmo caminho
(`eip=0`, `esp=0xfffffffd`, SIGSEGV em `guest 0x100000000`). Ver §6.

## 1. Instrumento

`pool_mapwrap.c` (novo, em `/root/bfh-work/bfh-runtime/`, incluído no `SRCS` do
`build_f3d.sh`) instala wrappers em símbolos liftados. Knobs, todos OFF por
padrão (pass-through puro):

| knob | o que faz |
|---|---|
| `MAPDBG=n` | despeja o estado do mapa nas n primeiras descidas de `sub_70004f93` |
| `MAPWALK=n` | quantos nós do caminho despejar (default 24) |
| `MAPSTEPS=n` | teto de passos da simulação (default 4096) |
| `MAPEMU=0/1/2` | 1 = emula sempre; 0 = só assume quando a descida não termina |
| `MAPSUMMARY=1` | linha `[map] summary` a cada 2000 chamadas + tabela por mapa |
| `THISDBG=1` | `this` de `sub_70126a0b` e de `sub_70005c81` (o `find`) |
| `THIS2DBG=1` | `this` de `sub_70126b50` + endereço de retorno (quem chamou) |
| `REGDBG=1` | `esi/edi/ebx` antes/depois de `sub_701238c9` (callee-saved) |
| `MAPFIXREG=1` | restaura `esi/edi/ebx` no retorno de `sub_701238c9` |
| `ESPDBG=1` | esp em call-sites conhecidos + layout da pilha no `__SEH_epilog` |
| `MAPBAL=1` | corrige o desbalanço de esp em `sub_7000aa4c` (raiz, ver §5) |

**Armadilha medida (importante para o próximo card):** `objcopy
--redefine-sym` **não serve** aqui. Ele renomeia também as *referências* do
mesmo objeto, e os `call sub_70004f93/sub_70005c81/sub_70126a0b` vivem **dentro
do próprio shard**: a rodada congelava dentro de `sub_70004f93_lifted` com o
wrapper sem ver **uma única** chamada (provado com `gdb -p` no processo: frame
`sub_70004f93_lifted` ← `sub_70007a95`, sem o wrapper no meio). A renomeação tem
de ser feita **só na definição** do `.c` gerado (`sed` da linha
`void sub_XXX(CPU *restrict c) {`), deixando os call-sites intactos.

## 2. O mapa: layout e estado saudável

`sub_70004f93` (VA 0x10004f93 → `jmp 0x10041c99`) é
`std::_Tree::lower_bound/find`. Layout confirmado por medição:

```
node (0x3c bytes)          mapa (0x0c)
 +0x00 _Left                +0x00 _Myproxy
 +0x04 _Parent              +0x04 _Myhead
 +0x08 _Right               +0x08 _Mysize
 +0x0c key std::string
       (_Myproxy +0, _Bx +4, _Mysize +0x14, _Myres +0x18  -> 28 B,
        o layout de ITERADOR DEBUG que este exe usa)
 +0x28 valor (0x10 B)
 +0x38 _Color
 +0x39 _Isnil   <- o byte do `cmp BYTE [esi+0x39],0`
```

`_Isnil` é mesmo `+0x39` (não é "o campo errado"): o cabeçalho criado por
`sub_7000750e` faz `byte[novo+0x39]=1` e `_Myhead->_Left/_Parent/_Right =
_Myhead`; nós comuns ficam com `+0x38=1 +0x39=0`. Medido numa descida saudável:

```
[map] call #1 map=0x105f4158 hdr=0x105f41a0 size=1 root=0x105f4240
      hdr[0..8]=0x105f4240 hdr+38=01 hdr+39=01 root+38=01 root+39=00
      key="DrawShadowMapNV" sim=1 ok
```

Ou seja: mapa íntegro, descida em 1 passo, termina no nó-sentinela. O defeito
não está na árvore.

## 3. A descida quebrada (medido)

```
[map] call #4041 map=0x6562209c hdr=0xdeadbeef size=0xdeadbeef sim=0 BAD=map+4 (_Myhead) fora de memoria
[map]   parada: esi=0xdeadbeef edi=0xdeadbeef sim=0
[map] TRANSICAO mapa=0x6562209c: saudavel ate call #-1, primeira descida quebrada em #4041
```

`map = 0x6562209c` = bytes de **texto** (`9c 20 62 65` = `"\x9c be"`), não um
ponteiro. A chave, essa, é legítima: `0x05feeab4 "Shared_SurroundingTerrain"`.

Cadeia medida (RTTI do vtable + `guest_backtrace`):

```
exe 0x00472c98 . 0x70053411 `call [eax+0xcc]` com ecx=[0x70444c20]
  -> sub_70126b50  this=0x2a554b90  [this]=0x703738c4 = .?AVTerrain@geom@hfe@dice@@
       esi = this
       call sub_70006352 (inc [ecx+0x1d6c])          -> esi intacto
       [esi+0x2e8] != 0 -> call sub_701238c9          -> *** esi destruído ***
       call sub_70126a0b com ecx=esi
            ecx = [esi+0x1b0]  = 0x65622074  (texto de .rdata)
            -> sub_70005c81 (find) this2=esi=0x65622074 -> map = this2+0x28 = 0x6562209c
```

`0x7036eaa8` é um blob de `.rdata` (tabela de semânticas de vértice:
`"Vtx_TBase"`, `"Vtx_Normal"`, `"Vtx_Position"`), não um objeto.

## 4. Por que `esi` virou `.rdata`: desbalanço de 4 B no `__SEH_epilog`

`sub_701238c9` (corpo 0x701238c9..0x701239ea) entra com `push 0x24` +
`__SEH_prolog(0x24, 0x10297425)`. Medição (`REGDBG` + `ESPDBG`):

```
[reg] sub_701238c9 #0 ENTRY this=0x2a54ea90 esp=0x05feeae4
      esi=0x2a54ea90 edi=0x7036eaa8 ebx=0x00000000
[esp] sub_70004052 entrou ret=0x7012395c esp=0x05feea9c     <- E-0x48 = esperado
[esp] __SEH_epilog  ret=0x701239ea esp=0x05feea98          <- E-0x4c = UM dword a mais
      slots: 701239ea  701239e5  7d7d820d  7036eaa8  2a54ea90  00000000
              ^ret     ^espurio  ^cookie   ^edi salvo ^esi salvo ^ebx salvo
[reg] sub_701238c9 #0 esi 2a54ea90->7036eaa8  edi 7036eaa8->7d7d820d  ebx 00000000->2a54ea90
      <<< CALLEE-SAVED PERDIDO
```

O epílogo (`0x102161c9`) faz `pop ecx / pop edi / pop edi / pop esi / pop ebx`
— o duplo `pop edi` descarta o cookie e o segundo pega o `edi` salvo. Com **um
dword extra** na pilha (`0x701239e5`), tudo desliza um slot: `edi`←cookie,
`esi`←`edi` salvo, `ebx`←`esi` salvo, e o `ebx` de verdade nunca é restaurado.

**O dword extra é o endereço de retorno de `sub_7000aa4c`** (`0x701239e5` =
retorno do `call 0x7000aa4c` em 0x701239e0, a última chamada antes do
`__SEH_epilog`). Medido com o guard em `sub_7000aa4c`:

```
[bal] sub_7000aa4c #3835 ret=0x… ecx(this)=0x3fff0000 esp 0x05feea9c->0x05feea9c
      (delta +0, esperado +4)      <- a função NÃO consumiu o próprio retorno
```

`sub_7000aa4c` = `jmp 0x70040884`: `push esi / … / pop esi / ret`, com **três
chamadas de 1 argumento**: `call [ecx+0x108]`, `call [ecx+0x10c]` (virtuais em
`[esi+8]`) e `sub_70004f34` (conferido: `ret 4`). As virtuais são as suspeitas:
uma delas devolve sem limpar o argumento → o endereço de retorno fica na pilha.

Efeito: `MAPBAL=1` (corrige `esp` para `esp_in+4` no retorno de
`sub_7000aa4c`) **conserta sozinho** a restauração de registradores:

```
com MAPBAL:   [reg] sub_701238c9 #0 esi 2a5593f0->2a5593f0  edi 7036eaa8->7036eaa8  (sem perda)
sem MAPBAL:   [reg] sub_701238c9 #0 esi 2a556220->7036eaa8  edi 7036eaa8->b040026d  (CALLEE-SAVED PERDIDO)
```

e a descida do Terrain passa a ser saudável:

```
[this] sub_70126a0b #0 this=0x2a5593f0 [this]=0x703738c4
       [this+0x1b0]=0x2a56ecd0 (committed) [this+0x25c]=0x2a56f0a0
```

## 5. Critério de aceite

Reprodução-base (mesmo `FORCEJOIN`/`FIXREG` da card, sem as correções novas):
`presents` para em 351, `[census]` termina em `present 340`, PNG
`f3a177d8cddae706bdef22ede7c9df42` (constante em MAP1/2/5/6/7/8/9/10),
368–393 host faults — **todos abaixo de 5000**, mas o critério exige
`presents > 351` **com census novo e PNG diferente**: **não cumprido**.
Sequência completa de rodadas (todas param no MESMO ponto):

| rodada | o que mudou | faults | PNG frame_0340 | presents/census |
|---|---|---|---|---|
| MAP1 | sonda pass-through (objcopy) | 368 | f3a177d8… | census 340 |
| MAP2 | rename só-da-definição + sonda do mapa | 376 | f3a177d8… | census 340 |
| MAP5/8 | + THISDBG/ESPEDBG | 373-379 | f3a177d8… | census 340 |
| MAP6/9 | + MAPFIXREG / + MAPBAL | 376 | f3a177d8… | census 340 |
| MAP10 | + BALDBG (this do call final) | 385 | f3a177d8… | census 340 |
| MAP11 | + MAPNULL (call nulo = no-op) | 393 | f3a177d8… | census 340 |

Conclusão do gate: o laço de `0x70041cb3` está **fechado por medição**
(`[map] TRANSICAO` não ocorre mais, a descida do Terrain fica saudável), mas
`presents` não passa de 351 porque a rodada morre antes, no `call 0` do §6.

## 6. O bloqueio seguinte (para o próximo card) — MEDIDO em MAP10

A sonda final (`BALDBG` imprimindo `ecx` = o `this` real e o retorno) fechou a
cadeia de causalidade:

```
[bal] sub_7000aa4c #3835 ret=0x701239e5 ecx(this)=0x00000000 esp 0x05feea9c->0x05feea9c
      (delta +0, esperado +4)
[bal] sub_7000aa4c #3837 ret=0x7012ca50 ecx(this)=0x00000000 ...
```

1. `ret=0x701239e5` = a chamada de 0x701239e0 dentro do **próprio**
   `sub_701238c9`, e ali `mov ecx,[esi+0x1b0]` deu **NULL**: o membro
   `[Terrain+0x1b0]` (o registrador de objetos do mundo) está **0** no momento
   do teardown.
2. Com `this` = NULL, `sub_7000aa4c` lê `[0+0x6c]`/`[0+8]` (o pager de demanda
   serve zeros), a vtable vira 0 e `call [ecx+0x10c]` vira **`call 0`** — é
   exatamente o `guest eip=0x00000000 esp=0xfffffffd` do `[fatal] SIGSEGV`
   (e a chamada que não limpa o argumento deixa o endereço de retorno na pilha,
   produzindo o delta +0 medido).
3. Ou seja: os dois sintomas têm a MESMA origem — `[Terrain+0x1b0]` inválido no
   teardown. Num caso ele vem **garbage** (0x65622074, via rotação de
   registradores do §4), no outro **NULL** (chamada virtual nula).

A pergunta que sobra (para o próximo card) é de estado do objeto, não de
`std::map`: **quem deixa `[Terrain+0x1b0]` em 0/garbage** — o ctor do Terrain
(VTX 0x701239eb+) nunca o setou neste caminho, ou `sub_70004052` (o "release"
chamado duas instruções antes com o MESMO ponteiro) o zera/derruba antes do
último uso. Instrumento recomendado: hook na escrita de `[esi+0x1b0]` com
`MPROT`/`mprot_arm` (já existe em mem.c) sobre o `Terrain`, mais wrapper em
`sub_70004052` logando `[this]`/`[this+0x1b0]` antes e depois.

### Diagnóstico anterior (mantido, mesma rodada)

Com o desbalanço corrigido (`MAPBAL=1`) a descida do mapa fecha, o
`[map] TRANSICAO` desaparece e a rodada continua — e morre alguns milissegundos
depois, sempre no mesmo ponto:

```
[bal] sub_7000aa4c #3835 ecx(this)=0x3fff0000 delta +0 (esperado +4)
[bal] sub_7000aa4c #3837 ecx(this)=0x3b480009 delta +0 (esperado +4)
[fatal] SIGSEGV addr=<g_mem+0x100000000>   guest eip=0x00000000 esp=0xfffffffd ebp=0
        eax=ffffffe4 ecx=53078bf8 esi=701f6cf6 edi=1
host:  sub_009cd7a7 <- dispatch_indirect <- sub_00945dbf <- sub_7000a353
       <- sub_70006fb4 <- sub_00472c98 (exe)
```

Dois fatos:

1. `this=0x3fff0000` é **exatamente** a assinatura de float do card pai
   (t_d624f20f): um `esi`/`this` que devia ser ponteiro voltou com um float
   derramado. Ou seja, há **outra** função, adiante neste mesmo caminho,
   destruindo um registrador callee-saved — mesma classe do §4, outro alvo.
2. Os dois casos têm delta **+0** (a função consumiu o retorno e um callee
   popou 4 a mais), o oposto do §4 — sinal de que a(s) chamada(s) virtual(is)
   `[ecx+0x108]/[ecx+0x10c]` sobre um `this` inválido entram no HLE/COM com
   contagem de argumentos diferente da que o chamador empilhou.

O próximo passo medido-recomendado: hookar `sub_7000a353` e `sub_009cd7a7`
(mesma técnica de renomear só a definição) imprimindo `ecx`, `[ecx]`, os
slots de vtable e `esp` na entrada/saída, com `MAPBAL=1` ligado; o alvo é achar
o callee que consome +4 e o que devolve `0x3fff0000` em `esi`.

## 7. Arquivos

* `pool_mapwrap.c` — instrumento (sondas + guards) — `/root/bfh-work/bfh-runtime/`
* `R_T7DD7C259_pair.sh` — rodada servidor+cliente com lock e convivência
* `build_f3d.sh` — `pool_mapwrap` no `SRCS`; renomeações só de definição em
  `shard_0013` (`sub_70004f93`), `shard_0001` (`sub_70126a0b`), `shard_0002`
  (`sub_70126b50`, `sub_701238c9`), `shard_0005` (`sub_70004052`),
  `shard_0003` (`sub_702161c9`), `shard_0006` (`sub_7000aa4c`).
  Backups `.defpristine` ao lado de cada `.c`.
* logs: `/tmp/MAP{1,2,3,4,5,6,7,8,9,10}_client.log` (+ `_run.log`),
  PNGs em `/tmp/matchMAP*/frame_0340.png`.
