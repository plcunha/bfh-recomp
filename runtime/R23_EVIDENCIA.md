# R23 — o switch de `sub_00401078` estava fora do lift (JTSWITCH) e as funções só-vtable também

Card `t_cd2ae44f`. Binário de partida `/tmp/bfh-crt` md5 `707e07bcf31a422dbd2ac52ee95ad98e`
(preservado em `/tmp/bfh-crt-r22`). Gate novo: `/tmp/bfh-crt` md5
`58a2d99123f85f487a592a0851427c97` (cópia `/tmp/bfh-w23c`).
Nenhum shard gerado foi tocado: `gen/all2/shard_0010.c` continua
`d2457f6388efbc8b42ff19f0c91ecee8`; os `gen/swf/shard_0000,0010,0013` batem com
`/tmp/orig_shards/swf_shard_*.c`.

## 1. O `[missing]` de 0xa8fd75cc era um case de switch que não existia no lift

`sub_00401078` (o "tick" do front end, 1732 insns) tem, em 0x41035d, um switch de MSVC:

```
41035d  mov eax,[ebp+8]
410360  add eax,-2
410363  cmp eax,0x17
410366  ja  0x410693                    ; default
41036c  jmp dword [eax*4+0x410a77]      ; 24 entradas de 4 bytes, em .text
```

`gen/all2/shard_0010.c` foi gerado **sem `JTSWITCH=1`**, então essa tabela virou
`DISPATCH_TAIL(c, MR32(c->eax*4+0x410a77u))`: os 24 alvos (0x410373 … 0x41068c)
não são blocos da função nem funções em `g_dtab`. **Nenhum dos 24 existia**
(52 blocos ausentes). O evento de menu que cai no case 6 (0x4103b2) era engolido
pelo dispatcher — nada do front end acontecia, nenhum EndFrame/Present, e o
`MainMenuLogic::init` seguia para o teardown da SwiffPlayer.

O `feita de 0xa8fd75cc` era **artefato do instrumento**, não corrupção: num tail
dispatch não existe endereço de retorno na pilha, então `MR32(c->esp)` (o que a
mensagem antiga imprimia como "chamado de") é o topo do frame do chamador. Medido:
`esp=0x05feebb8`, topo `0x7018cba6`, um endereço 4 bytes antes de um `call` de
RendDX9 — nada a ver com 0xa8fd75cc. O dispatcher agora distingue os dois casos:

```
[missing] chamada indireta a 0x...... feita de 0x......            (call: retorno na pilha)
[missing] tail dispatch a 0x......: sem retorno na pilha (esp=..., topo=...)   (switch/tail)
```

## 2. O exe não tem `.reloc` — e por isso toda função só-vtable ficou fora do lift

Com o switch dentro do lift o run foi mais longe e parou no alvo seguinte:

```
[missing] tail dispatch a 0x004b8dfc ... topo=0x7018cba6
```

0x4b8dfc é um getter (`[ecx+0x324] / [ecx+0x325]`, `ret`) que **só** é alcançado
pelo slot `0xd59624` de uma vtable em `.rdata`. Causa: `bfheroes.exe` **não tem
seção `.reloc`** (o diretório de relocação foi zerado), então `tools/reloc2.py`
escreve `out/relocs.txt` **vazio** (`wc -l` = 0) e o `genall.py` nunca vê os
ponteiros de vtable — a descoberta por CFG não os alcança. É o mesmo mecanismo do
0x4ba644 da rodada 17, que tinha sido consertado à mão; agora está sistemático.

Medido numa rodada inteira com `MISSFILE` (lista completa, não só os 16 primeiros):
4 alvos — os 3 do baseline da r21 (0x00949b5c, 0x0040100a, 0x00b00001) mais
0x4b8dfc. Ele é o slot `0x30 → 0x4c576d → [this+0xc] → vtable 0x705eb6c4` do
renderizador do menu.

## 3. Correções

| arquivo | o que é |
|---|---|
| `sub_00401078_full.c` (novo) | `sub_00401078` **inteira**, liftada com `JTSWITCH=1`. Diff contra o shard: os 160 blocos que já existiam são **byte-idênticos**; a única diferença são os 52 blocos novos (os 24 cases + corpos), ligados pelo `switch` em 0x41036c. |
| `build_f3d.sh` | `objcopy --redefine-sym sub_00401078=sub_00401078_partial` em `/tmp/bfhobj4/shard_0010.o` (backup `shard_0010.o.pristine`) — assim os 4 call-sites **diretos** (shard_0013/shard_0039, `PUSH32(0x402488)`) e a `fntab` resolvem para o corpo completo, sem tocar o `.c` gerado. |
| `tools/lift_missing.py` (novo) | gera o C das funções só-vtable e uma `missing_install()` que as registra em `g_dtab` via `dispatch_patch`. Lê `missing_targets.txt`. |
| `missing_targets.txt` (novo) | a lista (hoje: `0x4b8dfc`), com o porquê de cada endereço. |
| `sub_missing.c` (gerado) | os corpos; regenerado pelo build quando a lista é mais nova. |
| `main.c` | `missing_install()` antes do primeiro frame. |
| `dispatch.c` | `MISSFILE=<path>` (lista completa de alvos ausentes) + a mensagem nova de tail dispatch. |
| `gtrace.c` | `GTRACE` agora aceita função de **DLL liftada** (corpo resolvido no 1º call, via `module_fn_at`, porque a SwiffPlayer só é carregada pela guest) e `GTRACE_THIS=<off>` imprime um campo do `this` **depois** do corpo — é o que mede `player+0x14`. |

## 4. Medição (mesmo binário/build, `DSET=1`, log `/tmp/w23_run8.log`)

| métrica | r22 (antes) | r23 (depois) |
|---|---|---|
| `[missing]` | 4 (1 com caller lixo) | **3** (o baseline da r21; nenhum com caller fora de `.text`) |
| `[missing]` alvo 0x4103b2 (case 6) | engolido | **executa** |
| LoadMovie `0x70504d13` | (r22: entra e o caminho completa) | entra com `ecx=0x10a11140`, arg `"mainMenu_west.dfm"`, **retorna** (`eax=05feea01`, `al=1`) |
| `player+0x14` no retorno | — | **`0x11469a10` (≠ 0)** — o Filme está no player |
| `0x4c5728` (beginRender) | nunca retornava | **retorna 1**, 2708 chamadas medidas (`[gt]< 004c5728 eax=00000001`) |
| `0x4c576d` (endRender) | — | chamado 1× por frame → tail p/ `player->vtable[0x28]` = `0x705054a2` (render do Flash), 2144 chamadas |
| `EndFrame 0x700035a3` | 1 hit | **2145 hits** (1 do boot + 2144 por frame, `ret=0x7018a537`) |
| `Present` | 1 hit | **2669 frames** (`com_report`: `Present (frames): 2669`, swapchain) |
| `Draw*` | 1 (boot) | **2** — ✗ ainda ~0 por frame |
| linhas do log | 1723 | **1776** |
| nullobj / setctor / `[gs]` / SIGSEGV | 5 / 0 / 0 / 0 | **5 / 0 / 0 / 0** |
| `BIG alloc >= 0x04000000` | 0 | **0** (`arena exhausted` 0) |
| CANNOT OPEN | 50 | 50 |
| `CRTSTEST=1` | PASS | **PASS (0 failures)** |
| `FILETEST=1` | OK | **OK** (2 opens, 1 failed = esperado) |
| `[module] SwiffPlayer DllMain(PROCESS_DETACH)` | acontecia (teardown) | **não acontece mais** — o menu fica com o player montado e apresentando |

## 5. Muro seguinte (medido, não resolvido)

O filme é renderizado por frame (`0x705054a2` 2144×) mas **não submete geometria**:
`Draw* calls: 2` no run inteiro e `COM calls in total: 34785` para 2669 frames
(≈13 chamadas/frame, só estados). Candidatos, todos medidos nesta rodada:

* `[hle] UNIMPLEMENTED MSVCR90.dll!qsort (first call, from 0x7059baf3)` — chamado
  pela SwiffPlayer durante o LoadMovie; o HLE não ordena nada (a comparação é um
  ponteiro de função do guest, então a implementação tem de chamar a guest).
* `[hle] UNIMPLEMENTED MemoryDll.dll!?nextVisualFrame@memory@hfe@dice@@YAXXZ
  (from 0x00410a02)`, 1×/frame.
* `[hle] UNIMPLEMENTED d3dx9_29.dll!D3DXMatrixMultiply (from 0x7018ae1d)`.

Nenhum deles foi tocado nesta rodada para não misturar causas — o card fechava o
muro do `LoadMovie`/`player+0x14`/EndFrame/Present, e ele fechou.

## 6. Instrumentos que ficam

* `MISSFILE=<arquivo>` (`dispatch.c`): uma linha `"<alvo> <topo>"` por alvo
  ausente do lift, a rodada inteira (o log só mostra 16). É o que dá a lista para
  `missing_targets.txt` em uma rodada.
* `tools/lift_missing.py` + `missing_targets.txt` + `sub_missing.c` (gerado no
  build): funções só-vtable viram corpo C registrado em `g_dtab`.
* `GTRACE=0x…,…` com função de **DLL** liftada + `GTRACE_THIS=<offset>`
  (campo do `this` no retorno), `GTRACE` do exe como antes.
* `SITECNT`, `MSGROW`, `READLOG`, `W32LOG`, `FILELIST`, `COMTRACE`, `PACKLOG`,
  `BFHCNT`, `BFHSEQ` — inalterados.
