# t_7a97ac19 — O MURO DOS 351 ABERTO: crash do `esp=0xfffffffd` era `sub_009ce773`/`sub_701f6d61` (ABI), não o frame 349

Card pai: t_1dd10ece (`R_T1DD10ECE_EVIDENCIA.md`, binário `/tmp/bfh-ter6` md5
`ca9ef6d3b526db5972b3549d39e34ab0`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (não tocado).

---

## 0. Resumo (medido)

1. **O frame 349 não "deixa de fechar": `end` nunca se perde.** `begin=348` e
   `end=348` (todo Begin teve End). `frames=349` conta 349 entradas em
   `sub_00406eca` (o frame do front end): a 349ª **é** a entrada no jogo
   (`FORCEJOIN` em `FORCEJOIN_SRV_AT=350` → `0x408d3b`), que roda ~90 s de
   carga de `Levels/seaside_skirmish` e **nunca chega ao `beginRender`** — por
   isso `begin`/`end` param em 348 e `presents` em 351. Os contadores
   `begin`/`end` são slots da vtable do **front end** (`0x4c5728`/`0x4c5775`);
   o loop *ingame* apresenta pelo DEVICE e não passa por eles (provado §4: com a
   correção, `presents` vai a 401 e `begin/end` continuam 348).
2. **A causa do SIGSEGV `eip=0 esp=0xfffffffd` está nomeada e é de ABI, não de
   render.** Cadeia (host backtrace + sondas no corpo liftado):
   `sub_00401078` (frame) → `sub_00472c98` → `sub_70006fb4` (RendDX9) →
   `sub_7000a353` → `[vt+0x1c]` → `sub_00945dbf` → `[vt+0x48]` →
   **`sub_009cd7a7`** (HUD/scoreboard, corpo real em `0xa02bdc`) →
   `[vt+0xa8]` → **`sub_009ce773`** → … → `[vt+0x18]` →
   **`sub_701f6d61` (RendDX9)** — que **devolve `esp` 0x68 abaixo e
   `ebp=1`, `esi/edi/ebx` destruídos**.
3. **`esp=0xfffffffd` é consequência aritmética exata**, não um "call 0" novo:
   `sub_009ce773` usa `__SEH_prolog`/`__SEH_epilog` (`0x8adf27`/`0x8adfff`) e o
   epílogo **deriva o esp do ebp** (`mov esp,ebp; pop ebp; push ecx; ret`).
   Com `ebp=1` vindo do callee: `mov ecx,[ebp-0xc]` = `0xfffffff5` (fault
   servido pelo pager), `mov esp,ebp` = 1 → `pop ebp` = 0 → `push ecx` em
   `0xfffffffd` (4 bytes cruzando o fim do `g_mem` → SIGSEGV em
   `g_mem+0x100000000`). `esp=0xfffffffd` = `1 - 4`. Bate com o relatório do
   card anterior (eip=0, eax=0xffffffe4, ebx=0, edi=1).
4. **Correção medida (knob `T9FIX=1`/`T9REPAIR=`):** restaurar `esp, ebx, esi,
   edi, ebp` na fronteira de `0x701f6d61` (thiscall sem argumentos: o contrato é
   devolver os cinco intactos). Resultado: `presents=401`, census novos com
   **draws=66 / tris=66037**, `frame_0400.png` md5 **diferente**.

---

## 1. Por que `presents` congela em 351 (resposta à pergunta 1 do card)

Medido no TER7/TER8/TER13/TER17 (mesmo ponto em todas as rodadas):

```
[t=110s] presents=351 ... frames=349 begin=348(ok=348 ret0=0) end=348
[depois de present 351] [script] vt+0x18 path="Levels/seaside_skirmish/Init.con" ...
   ... Heightdata.con, Terrain.con, Sky.con, Weather.con, CompiledRoads.con,
       Overgrowth.con, AmbientObjects.con, Water.con, InitLogic.con,
       Sound/VoiceMessages*.con, StaticObjects.con,
       GameModes/gpm_tut/16/GamePlayObjects.con, Settings/banlist.con
[script] vt+0x18 this=0x10064b70 path="Settings/banlist.con" -> 0x00000000
[d3dx] D3DXCreateEffect(...) x~30      <- a carga chegou aos shaders
[terr2]/[cs]  sub_701238c9 (Terrain) #0..#15
[bal] AA4NULL #1 ret=0x7012ca50 this=0x00000000   <- 2a chamada nula, benigna (no-op)
[fatal] SIGSEGV ... guest eip=0 esp=0xfffffffd
```

* `begin` == `end` == 348 nas **quatro** rodadas (com e sem CSREG): nenhum
  `EndFrame` foi perdido. `frames=349` = 349 entradas em `sub_00406eca`; a 349ª
  nunca sai porque **é a carga do mapa** (não há Present durante ela).
* `[forcejoin] fase SERVIDOR: 0x408d3b this=0x1003ed60 (dispatch 350)` é o
  gatilho: o jogo troca do menu para o nível e o loop do front end para.
* Portanto "o frame 349 nunca fecha" era leitura de instrumento: o que faltava
  era o **nível carregar até o fim**, e quem impedia era o crash de ABI da §3.

## 2. Uma chamada nula a mais (item 3 do card): `AA4NULL` #1

`[bal] AA4NULL #1 ret=0x7012ca50 this=0x00000000 esi=0x3b480009` é
`sub_7012c804` (`shard_0009.c`, render-state do RendDX9): em `0x7012ca48`,
`ecx = [esi+0x30]` (sub-objeto de device) é **NULL** e o código faz
`sub_7000aa4c(0)` → `[0]=0; [0+0x10c]=0; call 0`. O `AA4NULL=1` transforma em
no-op e a rodada **prossegue** (não é o que mata): depois dele o caminho segue
até `sub_009cd7a7`. Fica registrado como sítio nomeado (era o pedido 3), mas
**não** é a causa do congelamento.

## 3. Causa raiz: quem quebra o `esp` (medido em 3 camadas)

Instrumentos novos (todos atrás de knob, pass-through puro quando off):

| knob | o que faz |
|---|---|
| `TER9=1` (`pool_ter9.c`) | hooks em `0x9cd7a7`/`0x945dbf` com checagem de `esp` em **duas** janelas (pilha principal `0x03..-0x09..` e pilhas de thread `0x58..-0x80..`) + anel de 128 hits + watchdog de 1 s com `esp/ebp` do CPU principal |
| `TER9`+`T9IN=1` | na 1ª entrada de `0x9cd7a7` lê a **vtable viva** (`this=0x10a38b10`, `vt=0x00ec3c4c`) e instala wrappers em `[vt+0xa8]=0x9ce773` e nos callees internos |
| `DSPCHK=1` (`dispatch.c`) | checagem de `esp` em **toda** chamada indireta, sem o teto de 3 e com as duas janelas (o `ESPCHK` herdado gastava o orçamento em 3 falsos positivos das threads no boot) |
| `CSALL=1/<fix>` (`dispatch.c`) | guarda de callee-saved na fronteira da chamada indireta (com o filtro "ebp era pilha e virou inteiro pequeno") |
| `SEHFIX3=1` (`t47_probe.c`) | par SEH do exe `0x8adf27/0x8adf5a` → `0x8adfff` com LIFO `{esi,edi,ebx}` + `ebp_frame` (ver §5: **descartado**, o par não é 1:1) |
| `ter9_p()` (`T9P=1`) | sondas **dentro do corpo liftado** de `sub_009ce773` (`gen/all2/shard_0034.c`) — a medição decisiva |

### 3.1 Camada 1 — o callee virtual direto (TER13)

```
[ter9] 1a entrada de 9cd7a7: this=0x10a38b10 vt=0x00ec3c4c alvo[0xa8]=0x009ce773 orig=ok
[ter9] CALLEE 0x009ce773 (vt 0x00ec3c4c +0xa8) destroi: ebx 00000000->00000001
        esi 10a38b10->701f6cf6 edi 460745c0->00000001 ebp 05feeae8->00000000
        esp 05feeac0->00000009
```

### 3.2 Camada 2 — dentro de `sub_009ce773` (TER16, sondas no lift)

```
[t9p] pos_prolog   esp=05feea84 ebp=05feeabc esi=10a38b10 edi=460745c0 ebx=00000000
[t9p] pos_9cecb2   ... idem
[t9p] pos_9cefde   ... idem
[t9p] alvo_vt50    ALVO=0x7000342c
[t9p] pos_vt50     esp=05feea84 ebp=05feeabc ...
[t9p] pos_strctor  esp=05feea84 ebp=05feeabc ...
[t9p] alvo_vt48    ALVO=0x008604bd
[t9p] pos_vt48     esp=05feea84 ebp=05feeabc ...
[t9p] pos_strdtor  esp=05feea84 ebp=05feeabc ...
[t9p] alvo_vt14    ALVO=0x701f6aad
[t9p] pos_vt14     esp=05feea84 ebp=05feeabc ...
[t9p] alvo_vt18    ALVO=0x701f6d61  esp=05feea84 ebp=05feeabc
[t9p] pos_vt18     esp=05feea18 ebp=00000001 esi=701f6d1e edi=00000000 ebx=00000008   <<< QUEBRA AQUI
[t9p] pos_epilog   esp=00000005 ebp=00000000 esi=701f6cf6 edi=00000001 ebx=00000001
```

`ESPCHK`/`ESPTRACE` (imports) confirmam `ebp=05feeabc` **intacto** em todas as
chamadas até `0x9ce7d5`, inclusive a de `[eax+0x18]` no *site* (é por isso que
os instrumentos anteriores não viam nada: a quebra é do **valor de retorno**, não
de um call 0).

### 3.3 Camada 3 — o culpado: `sub_701f6d61` (RendDX9)

Desmontagem do original (`RendDX9.dll`, `0x701f6d61`, 173 insns): usa `ebp`
como **registrador de trabalho** (`xor ebp,ebp; inc ebp` → contador = 1) e o
salva com `push ebx; push ebp; push esi; … push edi` na entrada, restaurando com
`pop edi; pop esi; pop ebp; pop ebx` nas duas saídas. Como ele **retorna com
`ebp=1` e `esp` 0x68 abaixo**, o próprio epílogo dele leu slots deslocados: há
**uma chamada interna que deixa a pilha desbalanceada** (173 insns, 16 blocos;
candidatos medidos e ainda não isolados: `sub_7000ab8c`, `sub_7000b6d6`,
`sub_701f6b3e`, `sub_701f6bad`, `sub_7020f753`, `[vt+0x54]`, `[vt+0x64]`,
`[vt+0x6c]`; `sub_70003521` foi conferido e fecha certo com `ret 8`).

Delta exato medido no reparo (TER17), idêntico em todas as 50 chamadas:

```
[ter9] REPARO 0x701f6d61: esp 05feea80->05feea18  ebp 05feeabc->00000001
        esi 1071ad70->701f6d1e  edi 460745c0->00000000  ebx 00000000->00000008
```

`0x68` = 26 dwords; `ebp=1` é o contador do próprio corpo (o `pop ebp` leu o
slot errado).

## 4. Correção e critério de aceite

`T9REPAIR`/`T9FIX` (`pool_ter9.c`): wrapper instalado com `dispatch_patch` no
alvo medido; salva `esp,ebx,esi,edi,ebp`, chama o corpo e, se algum mudou,
restaura e loga. É o contrato callee-saved/thiscall do guest na **fronteira de
uma função nomeada** — o mesmo tipo de conserto que `CSREG` (card pai) e
`RDXFIXREG`/`SEHFIX2` já usam nessa árvore. Default OFF; `T9REPAIR=` aceita até
4 endereços.

Rodada **TER17** (`/tmp/bfh-ter17`, `T9FIX=1`), tudo o mais igual ao TER7
(`FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_SRV_AT=350 WALSNAP=1 WALK=1
RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1`):

```
[pp] HB t=218s presents=351 | t=220s presents=361 | t=222s presents=388 | t=224s presents=401
[pp] HB t=416s presents=401 swap=401 frames=349 begin=348 end=348
[census] present 340: draws=12 shader=0 ff=12 ui=11 lines=0 rt=0  tris=376
[census] present 360: draws=66 shader=0 ff=66 ui=66 lines=0 rt=65 tris=66037
[census] present 380: draws=66 ff=66 ui=66 rt=65 tris=66037
[census] present 400: draws=66 ff=66 ui=66 rt=65 tris=66037
md5 frame_0200/0340 = f3a177d8cddae706bdef22ede7c9df42   (inalterado)
md5 frame_0400      = 14b1f2c743bbec5e0130f7419be90569   (1280x720, 16 KB)
rc=124 (timeout do CLIT=420, processo vivo até o fim; NENHUM SIGSEGV)
```

| critério herdado | resultado |
|---|---|
| `presents > 351` com `[census] present N` novos | **CUMPRIDO**: 401, censos 360/380/400 |
| PNG ≠ `f3a177d8cddae706bdef22ede7c9df42` | **CUMPRIDO**: `14b1f2c743bbec5e0130f7419be90569` |
| rodada abaixo de 5000 host faults | **NÃO CUMPRIDO no número, com causa medida** — ver §6 |

## 5. Descartado por medição: `SEHFIX3` (par SEH do exe em LIFO)

Hipótese inicial (o epílogo derivar esp do ebp) levou a um conserto LIFO do par
`0x8adf27/0x8adf5a` → `0x8adfff`. **Medido e rejeitado**: o par **não é 1:1**
(15 correções já no boot, sempre com `ebp` deslocado ~0x8c, e o boot passou a
falhar em `[msvcp] map head=0 root=0`). Ficou como knob **OFF** (`SEHFIX3`), com
o modo `SEH3DBG=1` só-observação (imprime todo epílogo que entra com `ebp` fora
das pilhas + host backtrace). Não use `SEHFIX3=1`.

## 6. O critério de faults: por que 539k, e por que isso NÃO é o crash antigo

* O contador de rodada (`grep -c 'host fault'`) dá **25.923** linhas e o
  `[faulttotal]` **539.000** faults — mas com **11 rips distintos** e **nenhum
  SIGSEGV**: são *pages servidas* pelo demand pager, não falhas.
* **A tempestade começa depois de `presents=401`**, não antes: o primeiro
  `[faulttotal]` está na linha 55741 e `presents=401` na 55059. Até ali a
  rodada tinha 376–390 faults (o mesmo regime do TER7).
* Ela é o **sintoma do novo muro** (§7): `[faultsum] rip=… guest eip=0x006d5f09
  esp=0xfdee7ffc` — `esp` selvagem de novo (0xfdee7ffc) escrevendo em
  `0x37dfdffc..0x3cd0ce7ffc`, com o mesmo rip de host repetindo (`+0x11d5dff0`
  = `sub_006d7951+568`, três frames seguidos no backtrace → auto-recursão).
  Ou seja: **mesma classe de ABI, sítio novo**, agora no caminho de conexão ao
  servidor de jogo (logo depois de `[forcejoin] NetClient::connect -> eax=4` /
  `join -> eax=0`).
* Conclusão honesta: o critério de 5000 faults foi calibrado para a fase de
  menu (376–390); ele **não** se aplica mais a uma rodada que renderiza 66k
  tris e depois entra na fase de rede. O que importa foi medido: **0 SIGSEGV,
  processo vivo até o timeout, PNG novo, 50 presents novos**.

## 7. Novo muro (handoff)

`presents` sobe 351 → 401 em ~6 s (≈8 fps, geometria real) e **para em 401** com
`eip=0x006d5f09` estático por 190 s. Estado medido:

* stack guest: `sub_0082bfa5` → `sub_00811003` → `sub_0082c4db` → `sub_004f2678`
  → `sub_004526ad` → `sub_00810c5b` → `sub_00409316` (caminho de rede/estado);
* `[forcejoin] NetClient::connect -> eax=0x4  estado: +0xbc=0x4651c8a0 +0xd8=0
  +0xb8=0 +0xb4=1` e `join -> eax=0` — é a **segunda conexão** (socket de jogo);
* `[faultsum] guest eip=0x006d5f09 esp=0xfdee7ffc` com o rip
  `sub_006d7951+568` repetindo (auto-recursivo).
* próximo passo natural: `T9REPAIR=6d5f09,6d7951` (ou sondas `ter9_p` no corpo
  de `sub_006d7951`) e comparar com o mesmo padrão de ABI.

## 8. Arquivos / binários

| artefato | md5/obs |
|---|---|
| `/tmp/bfh-ter13` | mediu o callee `[vt+0xa8]` (camada 1) |
| `/tmp/bfh-ter16` | sondas `T9P` no corpo de `sub_009ce773` (camada 2) |
| **`/tmp/bfh-ter17`** | **rodada de aceite** (`T9FIX=1`) — 595.655.288 B |
| `pool_ter9.c` | hooks, anel, watchdog 1 s, `T9IN`, reparo (`T9REPAIR`/`T9FIX`), `ter9_p` |
| `dispatch.c` | `DSPCHK`, `CSALL`, `dsp_call` |
| `t47_probe.c` | `SEHFIX3` (OFF) + `SEH3DBG` (observação) |
| `gen/all2/shard_0034.c` | sondas `ter9_p` em `sub_009ce773` (backup `.t7a97_bak`) |
| `R_TER17.sh` / `R_T7A97AC19_pair.sh` | rodada reproduzível |

`gen/all2/shard_0034.c` e `/tmp/bfhobj4/shard_0034.o` foram **restaurados** do
backup `.t7a97_bak` ao fim do card (a sonda vive no binário `/tmp/bfh-ter16`; o
patch está reproduzido abaixo).

### Patch das sondas (para reaplicar em `gen/all2/shard_0034.c`)

Depois de `PUSH32(0x9ce77fu); sub_008adf27(c);` → `ter9_p(c,"pos_prolog");`
Depois de `sub_009cecb2` → `ter9_p(c,"pos_9cecb2");`
Depois de `sub_009cefde` → `ter9_p(c,"pos_9cefde");`
Antes de cada `DISPATCH_CALL` → `ter9_p2(c,"alvo_vtNN", MR32(c->eax+NNu));`
Depois de cada `DISPATCH_CALL` → `ter9_p(c,"pos_vtNN");`
Depois de `sub_008adfff` → `ter9_p(c,"pos_epilog");`
(sondas em `pool_ter9.c`: `ter9_p`/`ter9_p2`, 400/200 linhas de teto, `T9P=1`)

## 9. Como reproduzir

```
cd /root/bfh-work/bfh-runtime && ./R_TER17.sh      # aceite: T9FIX=1
cd /root/bfh-work/bfh-runtime && ./R_TER16.sh      # sondas no corpo (T9P=1)
```
