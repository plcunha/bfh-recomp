# R39 — card t_cd63d679: o input do front end e a conexão com o Theater 18275

**GATE CUMPRIDO.** `/root/bfh-work/poc/fesl.log`, rodada `R39B` (16:36:27):

```
16:36:27 RX theater CONN no=0 kind=0x40 {'PROT': '2', 'PROD': 'bfwest-pc',
         'VERS': '"1.42.217478.0 "', 'PLAT': 'PC', 'LOCALE': 'en_US',
         'SDKVERSION': '5.0.0.0.0', 'TID': '1'}
16:36:27   -> theater TX CONN {'TIME': '1795376187', 'activityTimeoutSecs': '3600', 'PROT': '2', 'TID': '1'}
16:36:46 theater UDP RX ECHO from ('127.0.0.1', 48606) (plain) {'TID': '1', 'TYPE': '1', 'UID': '1'}
```

Cliente vivo 121 s depois disso (morto só pelo `timeout 190`), **0 SIGSEGV**, `[missing]` **2**
(os dois de baseline), **3600 presents a 19,9 fps**, e a UI mudou de estado 3×
(`52f4dfa0` → `d28f4bc3` → `cbd14c8b`) — prova de pixel de que o clique chegou no filme Flash.

Binário final: **`/tmp/bfh-crt` md5 `59dd2a9464c5e07b83628d4a157c4092`**.
Log da rodada: `/tmp/R39B_GATE.log` (161 KB). Frames: `/tmp/glgate40/`.

```
cd /root/bfh-work/poc/game && DSET=1 \
  BFH_MOUSE="900:move:900,222;905:click:900,222;1000:click:900,222" BFH_MOUSE_LOG=1 \
  nice -n 19 timeout 190 /tmp/bfh-crt ./bfheroes.exe > /tmp/R39B_GATE.log 2>&1
```

## 0. O gatilho, em uma linha

**Clique em (900,222)** — a linha `POCHero` da lista de personas — depois que o front end está
desenhado (~frame 860). A partir daí o cliente emite, sozinho:

```
->N req acct 0xc0000008 {TXN=NuLoginPersona, name=POCHero}
<-N res acct 0x80000008 {TXN=NuLoginPersona, lkey=POC-LKEY-0002, personaId=1, ...}
name: ,port: 18275,address: 2130706433        (2130706433 = 127.0.0.1)
[net] connect(...) sock=ok
->N CONN 0x40000000 {PROT=2, PROD=bfwest-pc, VERS="1.42.217478.0 ", PLAT=PC, LOCALE=en_US, ...}
```

Ou seja: o caminho `UI → NuLoginPersona → GameBrowser → Theater` **já existia** no binário; o que
faltava era o primeiro elo — o clique não chegava ao front end.

## 1. Causa raiz: o handler de mensagens da janela era um *thunk de ILT* fora do lift

O engine registra um **listener de mensagens** numa lista em `[0x11c8384]+8`; a proc da janela
`0x00661402` percorre a lista e faz `call *0x8(%esi)` (`0x006614e6`). O callback registrado é
**`0x0040100a`**, que não é função: é um thunk do linker incremental

```
0x40100a:  e9 12 07 00 00      jmp 0x401721      <-- thunk
0x401721:  push ebp / sub esp,0x5c               <-- o handler de verdade (ESTÁ no lift: sub_00401721)
```

O lift não tem corpo para `0x40100a` (é só um `jmp`), então o dispatcher **engolia o call** —
`[missing] chamada indireta a 0x0040100a ... feita de 0x006614e9` — e **toda** mensagem de janela
morria ali: `WM_SETFOCUS`, `WM_ACTIVATEAPP`, `WM_KEYDOWN`, `WM_CHAR`, `WM_MOUSEMOVE`,
`WM_LBUTTONDOWN/UP`.

Desmontagem de `0x401721` (o que se perdia):

```
0x4017a5  cmp edi,0x200 ; je 0x401a09        ; WM_MOUSEMOVE
0x4018d5  (msg 0x100)                        ; WM_KEYDOWN
0x401a09  ... 0x115cdc8 = input system
0x401a79  mov edx,[ebp+0x6c]                 ; lParam (x|y<<16)
0x401a84  shr edx,0x10 ; push edx            ; y
0x401a88  movzwl [ebp+0x6c],edx ; push edx   ; x
0x401a8d  call *0x4c(%eax)                   ; input->OnMouseMove(x,y)
...
0x401c83  call *0x54(%eax)                   ; OnMouseDown / OnMouseUp / OnMouseWheel
```

### O conserto (genérico, em `dispatch.c`)

Ao lado do caso `ff 25 <slot>` que já existia, o dispatcher agora reconhece o **thunk `e9 <rel32>`**:
se o alvo não tem corpo e os bytes são `e9`, re-despacha no alvo do salto (limite de 8 avisos):

```c
if (addr - TEXT_BASE < TEXT_SIZE && MR8(addr) == 0xe9){
    int32_t jrel = (int32_t)MR32(addr + 1);
    uint32_t jt = addr + 5u + (uint32_t)jrel;
    if (jt != addr && jt - TEXT_BASE < TEXT_SIZE){
        fprintf(stderr, "\n  [thunk] 0x%08x: jmp 0x%08x (ILT jump thunk outside the lift, re-dispatched)\n", addr, jt);
        g_stat_indirect_ok++; dispatch_indirect(c, jt); return;
    }
}
```

Isso conserta de uma vez os ~24 thunks de `0x401000..0x401077` (o `/INCREMENTAL` do MSVC põe
todos ali), não só este. Medido: `[thunk] 0x0040100a: jmp 0x00401721` e o handler passa a receber
`msg=0x200/0x201/0x202 hwnd=0x00b00020` (confirmado em `gdb`, breakpoint em `sub_00401721`).

## 2. Os quatro stubs que matavam o cliente depois do CONN

Com o clique funcionando, o caminho novo (`Plasma`/GameBrowser) chamava por vtable quatro
stubs minúsculos que estavam fora do lift — cada um deixava **4 bytes de argumento na pilha**
(`ret 4` que nunca acontecia), e o cliente morria com SIGSEGV logo após mandar o `CONN`:

| alvo | bytes | chamado de |
|---|---|---|
| `0x8f9ecd` | `xor eax,eax; cmp [esp+8],al; je; mov eax,0x40000000; ret 0xc` | `0x008f9152` |
| `0x8f7501` | `xor al,al; ret 4` | `0x008f9525` |
| `0x8f750b` | `xor al,al; ret 4` | `0x008f8df3` |
| `0x8fc0b0` | `mov eax,[ecx]; jmp *0x10(eax)` (thunk de vtable) | `0x008caaac` |
| `0x8f9edd` | `xor al,al; ret 4` (irmão, medido depois) | `0x008f9561` |
| `0x8b183e` | `mov eax,[ecx+4]; test; je; add eax,0x84; ret` (accessor) | `0x008d9789` |

Os seis foram adicionados a `missing_targets.txt` (com o motivo em cada linha) e o
`build_f3d.sh` regenera `sub_missing.c` por `tools/lift_missing.py` — mesmo método dos cards
anteriores. Efeito medido: rodada `I4` (antes) morria com exit 139; `I5` (depois) sobreviveu
86 s com o Theater conectado.

## 3. O laço de UI que trata o clique foi liftado sem `JTSWITCH=1`

`sub_0067b598` é o laço que trata o clique na linha da persona. O shard (`gen/all2/shard_0032.c`)
veio **sem** `JTSWITCH=1`, então o switch MSVC em `0x67b608`

```
67b600  jmp dword [eax*4+0x67b978]     ; tabela de 4 bytes em .text
```

virou `DISPATCH_TAIL(c, MR32(c->eax*4+0x67b978u))` e os alvos (`0x67b65e`, `0x67b5d0`, …) não são
bloco nem função registrada → `[missing] tail dispatch a 0x0067b65e` no caminho pós-CONN, e a
tela **parava de apresentar** (plateau em `present=1380` com 60× `[COM] invalid interface/method`
= chamada virtual num objeto lixo).

Conserto: `sub_0067b598_full.c` (lift da MESMA função com `JTSWITCH=1`), com o `.o` do shard
renomeado por `objcopy` — o mesmo padrão de `sub_00401078_full.c`/`sub_008ba509_full.c`.
Prova de que o lift novo é aditivo antes de usar: **83 blocos contra 8, 75 adicionados,
0 removidos**.

Efeito medido (rodada final `R39B`): `[family] invalid COM` = **0** (era 60), `present=3600`
a 19,9 fps até o fim (não estagna mais), `[missing]` volta a **2**.

## 4. Antes e depois (medido)

| medida | R38 (binário `541d7417`) | R39B (binário `59dd2a94`) |
|---|---|---|
| conexões em 18275 | 0 em 19 min / 11 rodadas | **1 TCP + 4 datagramas UDP ECHO** |
| `NuLoginPersona` | nunca | 16:36:27 (1 clique) |
| reação da UI ao clique | 0 pixel em 24 cliques | 3 estados de frame distintos |
| `[missing]` | 3 (baseline) | 2 (baseline) |
| `[COM] invalid interface` | — | 0 |
| presents / fps | 2700 / 19 | 3600 / 19,9 |
| SIGSEGV | 0 | 0 |

Os três estados de frame (md5, 1280×720):

```
frame_0860  52f4dfa0…  menu: logo BATTLE + painel bege + linha "POCHero / 0" + scrollbar
frame_1000  d28f4bc3…  o clique abre um painel/dropdown vazio em (928,257)-(1268,333)
frame_1700  cbd14c8b…  diálogo com retrato de personagem e a opção "NO"  <-- UI viva
```

## 5. O que fica aberto (próximo card, não é bloqueio deste)

O `CONN` do Theater foi aceito e o cliente **continua** o handshake (UDP `ECHO` a cada ~6 s;
mais dois `rank/GetStats` com as 30 chaves de cosméticos). O que ele **ainda não** manda é o
`USER`/autenticação do Theater (`theater USER lkey=…`, que o `fesl_poc.py` já sabe ler) — é o
próximo elo, provavelmente atrás de mais um ou dois diálogos do front end (o "NO" na tela é uma
escolha pendente). Nada disso impede o gate deste card.

## 6. Knobs e comandos usados

```
BFH_MOUSE="900:move:900,222;905:click:900,222"   injetor (frame:evento:x,y)
BFH_MOUSE_LOG=1      imprime o que é despachado para o guest
GLDUMP="860,1000,1700" GLDUMPDIR=/tmp/glgate40    PNG por frame
INPLOG=1             GetCursorPos/GetAsyncKeyState/GetKeyState
MTRACE=1             chamadas no device de mouse do DirectInput
./linkholes.sh /tmp/bfh-crt   (o build já chama)
```

Build: `cd /root/bfh-work/bfh-runtime && OUT=/tmp/bfh-crt ./build_f3d.sh` (~2-3 min).

### Arquivos tocados nesta rodada

* `dispatch.c` — thunk `e9 <rel32>` re-despachado (o conserto central).
* `missing_targets.txt` + `sub_missing.c` (regenerado) — 6 alvos, com motivo por linha.
* `sub_0067b598_full.c` (novo) + `build_f3d.sh` (`objcopy` do `shard_0032.o`, `SRCS`).
* Nada de servidor mudou (`fesl_poc.py`/`magma_https.py` intactos; supervisor não foi tocado).
