# R120 — o laço do `74 xx` (~11,5k datagramas/s) ERA o `eax` do tick lido como comprimento; e o mapa: `client.zip` MONTA

Card **t_718a8c90**. Binário final `/tmp/bfh-crt` **md5 `2634e2b35c6d650d0d0dd09ba3e741e9`**
(594 661 648 B), build `OUT=/tmp/bfh-f3d ./build_f3d.sh` + `cp -f /tmp/bfh-f3d /tmp/bfh-crt`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido antes de cada build).
Servidor `R100_server.py`, `MAPA=4 MAPB=4`, `SCRIPT="0.5:3:<44B>,1.0:5:<44B>,1.5:9:80000000"`
(registro canônico de 44 B do `R86_EVIDENCIA.md` §1.1). Rodada: `R120_pair.sh` (teto de log por watchdog).

---

## 0. Resultado em uma linha

O laço **não** era re-parse do `connect step` nem do reader velho: era o **`net_guest_call` não restaurar
`c->eax`** — `tx_drive_tick` (0x8ed509) deixava no `eax` do `recv` o **retorno do tick** (um ponteiro de
heap, medido `0x14872900`), e o `NetClient::step` (0x82c55c) faz `mov ebx,eax` + `jg` → **sempre** cai no
parse, reinicializa o reader com `len = ponteiro` e relê o buffer velho do CHALLENGE (classe 2) → o
respondedor `0x82b363` remanda `74 xx`, tudo **dentro do mesmo step** (o `jg 0x82c64f` volta para o
classificador). Com o `eax` preservado: **0 laços**, 38–40 datagramas em ~200 s e frames até o fim.
E o mapa: `Levels/seaside_skirmish/client.zip` (24 567 164 B) **monta** (`0x805922` devolve o ZipArchive) e
o cliente entra na **tela de carregamento** (PNG novo `e4f663df…`, 382 092 B, 31 946 cores,
`present 900: 46 draws, 417 420 tris`) — o que falta para *geometria de mundo* é
`loadTemplates("Objects/")` = `0x515578`, que devolve **0** (§5).

---

## 1. A causa raiz do laço, com endereços

### 1.1 O caminho medido, linha por linha

`NetClient::step` (`0x82c55c`, lift em `gen/all2/shard_0018.c`, 44 blocos — lido, não inferido):

```
0x82c75f  mov ecx,[esi+0xd8]     ; adapter de endereco
0x82c765  mov eax,[ecx]
0x82c767  push 0x5c0             ; len
0x82c76c  push [esi+0xd4]        ; buf
0x82c772  call [eax+0x10]        ; -> 0x787a10 (recv do PUMP) = nc_recv2_hook
0x82c775  mov ebx,eax            ; ebx = "comprimento"
0x82c777  test ebx,ebx
0x82c779  jg 0x82c64f            ; <== com ebx > 0 vai para o PARSE
0x82c64f  push ebx / push buf / call 0x829bd6   ; demux (nc+0x120)
0x82c6cd  call 0x81408c(reader=[nc+0xfc], buf, EBX)  ; nbits = EBX*8
0x82c6f3  call 0x8492e9(reader)  ; 4 bits classe + 8 bits flags
0x82c74e  call 0x82bec6          ; classe 2 = CHALLENGE -> 0x82b363 -> send "74 xx"
0x82c75f  ...                    ; e o recv outra vez: o laço fecha DENTRO do step
```

O `jg` é o único caminho para `0x82c64f`. Logo, **`eax` do recv era > 0** em todas as voltas — mas o hook
imprimia `-1` (`[nc] RECVPUMP … -> eax=0xffffffff`). A diferença estava **depois** da impressão:

```c
/* win32_ext.c — nc_recv2_hook, ANTES */
if (g_nc_recv2_o) g_nc_recv2_o(c);     /* corpo do jogo: 0 = anel vazio */
c->eax = 0xFFFFFFFFu;                  /* "sem datagrama" */
if (cnt++ < 8) fprintf(… "-> eax=-1\n");   /* <— a linha que aparecia no log */
tx_drive_tick(c);                      /* net_guest_call(0x8ed509) ... */
```

`net_guest_call` (**win32_ext.c:2522**) salva `esp/ecx/ebx/esi/edi/ebp`, chama o corpo e
`c->esp = se; c->ecx = secx; …` — **não restaura `c->eax`**. O `tx_drive_tick` roda o tick da conexão
(`0x8ed509`), que com o GM pendente devolve um **ponteiro de heap**; ao voltar do hook, `c->eax` era esse
ponteiro. Tudo casa com o que tinha sido medido sem explicação:

* `ebx = 0x14872900` **constante** em todas as voltas (não é comprimento: é o retorno do tick);
* `bits = 0xA43B0000` no reader (é `ptr*8` truncado, não 7*8);
* `bitpos 0->12` em toda volta (o reader é reinicializado em `0x81408c` a cada parse, e o **buffer**
  `[nc+0xd4]` ainda tem o CHALLENGE de 7 B → classe 2, flags 4);
* `ret=0xe57ae36a` na entrada do hook (a "chamada de host" é o nosso próprio `net_guest_call`: o topo da
  pilha é o `ret` de mentira/host que ele empilhou, não `0x82c775`);
* `R108A/R109A/R114A` não pararem o laço: mexer no recv **do jogo** não muda o que a HLE deixa em `eax`
  depois do tick.

O mesmo defeito existia no outro recv (`nc_recv_hook`, vt+0xc → `nc_tick_if_pending` → `tx_drive_tick`).

### 1.2 O conserto (2 pontos, mesmo padrão)

```c
/* nc_recv_hook (vt+0xc) */
uint32_t got = c->eax;
nc_tick_if_pending(c);
c->eax = got;                  /* net_guest_call deixa o eax do tick */

/* nc_recv2_hook (vt+0x10) — o do step */
if (g_nc_recv2_o) g_nc_recv2_o(c);
uint32_t got = g_nc_recv2_o ? c->eax : 0u;   /* comprimento copiado pelo corpo */
if (got == 0u || got > len) got = 0xFFFFFFFFu;   /* 0 = anel vazio -> SOCKET_ERROR */
c->eax = got;
tx_drive_tick(c);
c->eax = got;                  /* <== o conserto */
```

Semântica: o recv passa a devolver **o que o corpo do jogo copiou** (≤ `len`) ou `SOCKET_ERROR`, que é o
que o step espera; o `ret 8` continua emulado só no caminho da ponte (o caminho que chama o original já
faz o pop dentro do lift — emular nos dois trava o connect, medido em R70).

### 1.3 Prova A/B (o MESMO `SCRIPT` que antes gerava 750k–1,5M)

| rodada | mudança | tráfego no servidor | parse `0x8492e9` | frames |
|---|---|---|---|---|
| `R103A`/`R104A` (**antes**) | SCRIPT completo | **750 380** / **1 552 863** datagramas em 171/181 s | milhares | nenhum |
| `R120A` (**depois**) | SCRIPT completo, sem `FORCELEVEL` | **40** datagramas / 200 s | **1** (`bitpos 0->12 bits=56 class=2`) | 400/900/1400 ✓ |
| `R128A` (**depois**, canônica) | SCRIPT + `FORCELEVEL` | **38** datagramas / 205 s (2×t1 78 B, 2×t4 2 B, **1×t4 1 B** = roster ack, 2×t15 13 B, 19×t7 12 B, 6×t5 6 B, 6×t3 29 B sysf MemCheck) | **1** | `400: 12 draws, 130 120 tris`; `900: 46 draws, 417 420`; `1400: 46 draws, 973 420` |

O único `0x8492e9` é o CHALLENGE real (`bits=56` = 7 B × 8). Não há `conn broken`, nem Goodbye, nem
`forcejoin quit`.

---

## 2. O mapa: quem carrega o nível no CLIENTE (medido, não inferido)

### 2.1 `GameClient` NÃO tem `loadLevel`

* `[0x116e390]` = o objeto `dice.bf.gameClient`; no `R120A` medido `0x1472a9c0`, vtable **`0x00d6fb64`**.
* o slot que no `Game` é `loadLevel` (`0x20`) vale aqui **`0x0046d743`** = `xor al,al; ret 4` — o
  **stub** da classe base (`vtable 0xd6fb64` +0x20 lido do binário e confirmado no objeto vivo). Chamá-lo
  devolve 0 e não faz nada (`R121A`).
* a vtable do `Game` do servidor é `0x00d6bf44` e o slot +0x20 é **`0x4e8f5f`** (`Game::loadLevel`) — por
  isso o caminho dedicado (R61/R64) carregava o nível e o do cliente não.

### 2.2 O carregador de verdade: `LevelManager::startLevel` (0x51415e)

`[0x116f628]` = LevelManager; `vt+0x14` = **`0x51415e`** (`startLevel(this, const std::string& level)`),
o MESMO que o `Game::loadLevel` chama. Knob novo `FORCELEVEL` (win32_ext.c, `fj_level_tick`, dispara
`FORCELEVEL_AT` dispatches depois do FORCEJOIN; `FORCELEVEL_NAME` = `Levels/seaside_skirmish/`):

```
[forcelevel] chamando startLevel(0x0051415e, this=0x14732340, "Levels/seaside_skirmish/")
[mount] archive(0x805922) this=0x100649b0 path="Levels/seaside_skirmish/server.zip" prefix="Levels/seaside_skirmish" flag=1 -> eax=0x152e4900
[mount] archive(0x805922) this=0x100649b0 path="Levels/seaside_skirmish/client.zip" prefix="Levels/seaside_skirmish" flag=1 -> eax=0x152f6150
[level] startLevel(0x51415e) … -> al=0
```

`eax` do `mountArchive` é o **objeto ZipArchive** (R62 mediu o mesmo caminho para `server.zip`:
`zipHandlerOpen -> vt 0x00e70b5c -> mountArchive devolve o ZipArchive`), então **os dois archives montam** —
inclusive o `client.zip` de **24 567 164 B** que o gate pede.

**Os `ClientArchives.con`/`ServerArchives.con` do nível NÃO são necessários** (A/B): o `startLevel` chama
`mountArchive` ele mesmo; sem os `.con` os dois mounts acontecem igual e o PNG sai idêntico
(`R124A` com os `.con` × `R128A` sem — mesmo `e4f663df…`). Eles foram criados no R123A e **removidos**;
`mods/bfheroes/Levels/seaside_skirmish/` voltou a ter só `Info/`, `archive.md5`, `client.zip`, `server.zip`.

### 2.3 O que aparece na tela

Com os archives montados o cliente **entra na tela de carregamento** (`06_bgLoading.png` de
`Menu_client.zip`, `endOfRound_west.dfm` de `Menu_server.zip`, `Fonts_client.zip`):

| frame | md5 | cores | `present N` |
|---|---|---|---|
| `frame_0400.png` | `f3a177d8cddae706bdef22ede7c9df42` | 97 764 | `12 draws, 130 120 tris` |
| `frame_0900.png` | **`e4f663df9122903e8215596b3693e8da`** | **31 946** | `46 draws, 417 420 tris` |
| `frame_1400.png` | **`e4f663df9122903e8215596b3693e8da`** | 31 946 | `46 draws, 973 420 tris` |

`e4f663df…` ≠ `d9ec33d3…` (carregamento antigo), ≠ `f3a177d8…` (logo) e ≠ `b787881f…` (modal
`#0d0d0d/#8f3435`): paleta creme (`a49987`, `e0dcd3`, `dfdbd2`) = a tela de carregamento do nível.
PNG copiado para `R120_match15/`.

---

## 3. O muro seguinte, com endereço (para o próximo card)

**BLKTRACE em `sub_0051415e`** (98 blocos, inseridos com `bfh_blk` a partir de uma cópia
`/tmp/shard_0047_instrumented.c`; a árvore `gen/all2/shard_0047.c` foi restaurada e o `.o` voltou do
`.pristine2` depois da medição). Caminho executado, em ordem (`BLKTRACE=4000`, R127A):

```
51415e 514191 51419e 5141dc 51424c 514270 514287 5142a4 5142b2 5142b8
51435c 51455f 514761 514844 5147aa (×5, o laço dos mounts) 514865 514939
5149ac           <- ramo de CLIENTE (ded=0)
5149b5
514b5a           <- merge: [ebx+0x380]=0x50ebd4 + print "Loading Templates.." + [ebx+0x374]=0x515578
514bba           <- sai por aqui => return 0
514902           <- epílogo: xor al,al
```

O teste que mata o carregamento, no binário (`0x514b94..0x514bba`):

```
514b98  call [eax+0x374]        ; LevelManager::loadTemplates("Objects/") = 0x515578
514b9e  neg al / sbb al,al / inc al      ; al = (ret == 0) ? 1 : 0
514ba7  mov [ebp+0x1b],al
514bb4  cmp BYTE [ebp+0x1b],0
514bb8  je  0x514bc2            ; ret != 0 -> CONTINUA o startLevel
514bba  ...                     ; ret == 0 -> return 0   <== estamos aqui
```

Ou seja: **`loadTemplates("Objects/")` (0x515578) devolve 0** e o `startLevel` aborta. O `0x50ebd4`
(slot +0x380) roda antes e o print `"Loading Templates.."` (`0xd75b44`, console
`[0x11df164]->vt[0x14](0xa, 6, …)`) é emitido. O wrapper `sub_00515578` (bfh_easyweb.c:1102,
`SRVDBG=1`) **não imprimiu** na rodada: a chamada é indireta (`[ebx+0x374]`), então vale conferir se o
alvo está no `fntab`/`dispatch_patch` antes de confiar no silêncio — o que se sabe com certeza é o
**retorno 0** e o bloco de saída (`0x514bba`).

Ordem sugerida para o próximo card:
1. instrumentar `0x515578` (wrapper via `dispatch_patch`, como os outros) e dump do diretório `Objects/`
   que ele enumera (ele carrega os `*.con` de template) — comparar com a rodada dedicada do `R63`
   (`loadTemplates -> al=1`) que usava o MESMO binário e o MESMO mod;
2. suspeita medida a confirmar: com `client.zip` montado no prefixo `Levels/seaside_skirmish`, o
   `Objects/` pode passar a resolver dentro do archive do nível (vazio) em vez de
   `mods/bfheroes/Objects_client.zip` — a ordem/prefixo dos mounts do `FileManager` é o que muda entre os
   dois caminhos;
3. `MAPADD` no CLIENTE ainda devolve `al=0` (`count 0 -> 0`): o `MapList::add` rejeita o nível e a maplist
   fica vazia (no dedicado funciona). Não bloqueia o `startLevel` (ele usa o nome direto), mas bloqueia o
   caminho `Game::loadLevel` → `MapList::current` — vale fechar junto com o scan de `Levels` do ModInfo.

---

## 4. Knobs novos (todos OFF por default)

| knob | efeito |
|---|---|
| `FORCELEVEL=1` | chama `LevelManager::startLevel` uma vez, `FORCELEVEL_AT` dispatches depois do FORCEJOIN (default `FORCEJOIN_AT+150`) |
| `FORCELEVEL_AT=<n>` | dispatch do disparo |
| `FORCELEVEL_NAME=<path>` | nível (default `Levels/seaside_skirmish/`) |
| `FORCELEVEL_DED=1` | liga `[0x1174d99]` (GSDedicated) **só durante** o `startLevel` e restaura (medido: pior — monta só `server.zip` e perde a tela de carregamento, `R125A`) |

Exportados de `bfh_easyweb.c` para o gatilho: `bfh_maplist_add_env(CPU*)` e `bfh_maplist_count_now(void)`.

---

## 5. Arquivos

```
win32_ext.c          (1) nc_recv_hook: preserva eax em volta de nc_tick_if_pending
                     (2) nc_recv2_hook: devolve o comprimento do corpo (ou SOCKET_ERROR) e
                         PRESERVA eax em volta de tx_drive_tick  <== o conserto do laço
                     (3) FORCELEVEL/FORCELEVEL_AT/_NAME/_DED (fj_level_tick)
bfh_easyweb.c        bfh_maplist_add_env / bfh_maplist_count_now (exportados)
R120_pair.sh         par do gate: SCRIPT GM completo + MAPADD/FORCELEVEL + watchdog de log
/tmp/R120A_* /tmp/R128A_*                  <- rodadas do gate (sem e com FORCELEVEL)
/tmp/R124A_* (com .con) /tmp/R128A_* (sem) <- A/B dos ClientArchives.con do nível
/tmp/R127A_client.log                      <- o BLKTRACE do startLevel
R120_match15/frame_{0400,0900,1400}.png    <- PNGs (e4f663df…)
```
