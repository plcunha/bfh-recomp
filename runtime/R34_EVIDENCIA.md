# R34 — card t_6d5775f1 (F4): DirectInput8 + loop principal rodando frames

Binário do gate: **`/tmp/bfh-f4d`** (564 060 960 B, md5 `3fd762cb1cbedb5da6351810163b6fb0`).
Logs: `/tmp/f4/GATE_F4.log` (gate), `/tmp/f4/run2.log` (selftest), `/tmp/f4/early2.log` (frames iniciais).
PNGs: `/tmp/f4/early/frame_0002.png`, `frame_0020.png`, `frame_0060.png`, `/tmp/f4/gate/frame_0040.png`.

```
cd /root/bfh-work/poc/game
env NFSU2_KEY_LOG=1 WM_GATE_REPORT=100 GLDUMP=40 GLDUMPDIR=/tmp/f4/gate \
    BFH_KEYSCRIPT=/tmp/f4/keys.txt nice -n 19 timeout 120 /tmp/bfh-f4d ./bfheroes.exe
OUT=/tmp/bfh-f4d ./build_f3d.sh          # (em /root/bfh-work/bfh-runtime)
```

## 1. O que era falso antes desta card

`bfh_stubs.c` respondia **todo** o DirectInput com no-op, com um comentário
explicando que o teclado e o `dinput_kbd.c` do NFSU2 "rodariam o código do jogo
errado". Consequência medida: o engine **criava** o device de teclado
(`CreateDevice GUID 6f1d2b61 -> KEYBOARD`, `SetDataFormat`,
`SetCooperativeLevel`, `Acquire` — todos "OK"), mas:

* `dikbd_call()` devolvia 0 **sem escrever** o buffer de estado do guest — o
  engine lia lixo do próprio stack;
* `kbd_set_key()` descartava toda tecla, então nem o autotest (`down KEY`) nem
  qualquer injeção chegava a algum lugar;
* `kbd_pump()` era vazio: nada de `WM_KEYDOWN/WM_KEYUP` na fila do guest.

O engine, portanto, tinha um device que sempre dizia "nenhuma tecla".

## 2. O que passou a ser real

Entraram no build (de `nfsu2-web-src/runtime`, que é o mesmo runtime do projeto
e **não** é uma reimplementação):

| arquivo | o que faz |
|---|---|
| `keyboard.c` | estado de tecla por fonte (KSRC_HOST/SCRIPT/LEGACY), anel de eventos `KbdEv` com `GetTickCount`+seq, fila host→guest e `kbd_pump()` |
| `dinput_kbd.c` | `IDirectInputDevice8` tipo 1 completo: parse de `DIDATAFORMAT`, `Acquire/Unacquire`, `GetDeviceState`, `GetDeviceData` bufferizado com `dwOfs` no formato **corrente**, `EnumObjects`, `GetObjectInfo`, `GetCapabilities`, action maps |
| `dikeys.c` | nomes DIK |

`bfh_input.c` (novo) fornece os dois símbolos que só existiam no host AppKit
(`hfr_note_input_read`, `kbdmac_layout_name` — mais os `kbdmac_synth_*` como
falha limpa, que antes caíam em slot `.plt.sec` **zerado**) e o injetor de teclas
por frame: `BFH_KEYS="<frame>:<down|up>:<DIK>,..."` ou `BFH_KEYSCRIPT=<arquivo>`,
aplicado no **frame boundary** (Present) com `kbd_set_key()` +
`WM_KEYDOWN/WM_KEYUP` — o mesmo caminho de uma tecla real.

`bfh_stubs.c`: saíram `dikbd_created/dikbd_call/dikbd_report/kbd_pump/kbd_set_key`.
O gamepad (`dipad_*`) continua stub: nada enumera controle neste build.

## 3. Selftest do contrato (`BFH_INPUT_SELFTEST=1`)

O engine neste build só usa o caminho **bufferizado**, então `GetDeviceState`,
`Acquire` e o mapeamento do `DIDATAFORMAT` ficariam sem prova. O selftest cria
um device pelo mesmo `com_new(IF_DIDEV,...)` e chama **o mesmo `dikbd_call()`**
que o dispatcher COM alcança:

```
[input-selftest] CreateDevice object allocated                  PASS
[input-selftest] SetDataFormat(2 objects, 256 bytes)            PASS
[input-selftest] GetDeviceState before Acquire -> NOTACQUIRED   PASS
[input-selftest] Acquire                                        PASS
[input-selftest] GetDeviceState: DIK_RETURN down, others 0      PASS
[input-selftest] GetDeviceData: 1 event for the held key        PASS  n=1 dwOfs=0x1c dwData=0x80
[input-selftest] GetDeviceState after release: all zero         PASS
[input-selftest] GetCapabilities: attached keyboard with buttons PASS  type=0x0413 buttons=114
[input-selftest] PASS (0 failure(s))
```

## 4. O loop principal, contado

A iteração do loop não era contável separada dos frames — e o gate desta card
pede exatamente isso. `win32_ext.c` agora conta `PeekMessageA`/`GetMessageA`
(`GetMessage` é o que o BFH usa: 2 413 iterações, `PeekMessage` 0),
`DispatchMessageA` e as mensagens entregues; imprime `[gate]` a cada
`WM_GATE_REPORT=<n>` iterações e anexa os contadores em cada `[stats]`.

```
  [stats] present=2400 draws=35900 settex ok=95611 null=16795 zero=35985 stage!=0=14 \
          tex0=0x00000000 metal0=0 vs=1 ps=1 stage=0,0,0 fxtex=2 \
          loop peek=0 hit=13 getmsg=2413 dispatch=13 msgs=13
[gate] loop iterations=2400 (PeekMessage=0 hit=13 GetMessage=2400 DispatchMessage=13 messages=13)
[gl] present=2400 draws_avg=0.0 frame_ms_avg=45.67 (21.9 fps) readback_ms=6.60
24 linhas [gate] (100..2400); SIGSEGV/[fatal] = 0; [missing] = 3 (baseline)
```

## 5. Input de ponta a ponta (medido, não descrito)

8 mudanças de tecla agendadas; **as 8 foram entregues ao engine** dentro do
`GetDeviceData` dele, com `dwOfs` no formato que o próprio engine declarou
(`SetDataFormat 0x00e8a59c: 256 objects, 256 bytes` → `dwOfs` = DIK):

```
[input] frame 30:  inject DOWN DIK 0x1c (vk 0x0d)
[dikbd] event down key 0x1c -> dwOfs 28 (raw)
[input] frame 60:  inject up   DIK 0x1c
[dikbd] event up   key 0x1c -> dwOfs 28 (raw)
[input] frame 90:  inject DOWN DIK 0x01 (vk 0x1b)
[dikbd] event down key 0x01 -> dwOfs 1 (raw)
[input] frame 120: inject up   DIK 0x01
[dikbd] event up   key 0x01 -> dwOfs 1 (raw)
[input] frame 150: inject DOWN DIK 0x39 (vk 0x20)
[dikbd] event down key 0x39 -> dwOfs 57 (raw)
[input] frame 200: inject up   DIK 0x39
[dikbd] event up   key 0x39 -> dwOfs 57 (raw)
[input] frame 260: inject DOWN DIK 0xc8 (vk 0x26)
[dikbd] event down key 0xc8 -> dwOfs 200 (raw)
[input] frame 320: inject up   DIK 0xc8
[dikbd] event up   key 0xc8 -> dwOfs 200 (raw)
```

`dispatch=13` = 5 mensagens de ativação da janela + 8 `WM_KEYDOWN/UP` das teclas
injetadas, todas despachadas para o `wndproc` do guest. Zero erro de DirectInput
(nenhum `0x8007xxxx` no log): o device fica `acquired` o run inteiro.

## 6. Achados de HLE no caminho (o que a F4 destravou)

1. **`SetDataFormat` nunca era lido.** O `com.c` só guardava o ponteiro; agora lê
   o `DIDATAFORMAT` do engine (`dwSize/objSize/flags/dataSize/objects/rgodf`) e
   loga. Medido: mouse = 11 objetos / 20 bytes (`0x00e8a9ac`), teclado = 256
   objetos / 256 bytes (`0x00e8a59c`).
2. **`GetDeviceState` do mouse chutava o layout.** Só preenchia quando `cb` era
   exatamente 20 ou 16; o engine pede **272** (`DIJOYSTATE2`). Agora preenche
   pelos objetos do formato do device (eixos por `dwOfs`, botões por `dwOfs`),
   com `DIMOUSESTATE2` como fallback. **Não exercitado neste build**: o engine
   não chama `GetDeviceState` na mouse (0 ocorrências no log do gate) — está
   implementado, não provado em execução; está anotado como tal.
3. **O relógio de frame (`FETICK`/`FIXFRAMETIME`) estava num caminho morto.** Os
   dois knobs só existiam dentro de `IDirect3DDevice9::Present`, que o BFH
   **nunca** chama (ele apresenta pelo `IDirect3DSwapChain9` de
   `CreateAdditionalSwapChain`). Virou `com_frame_tick()`, chamado no frame
   boundary real — uma vez por frame, com guarda para não tickar duas vezes se
   os dois presenters aparecerem. E `FIXFRAMETIME` não escreve mais lixo:
   `[0x7fb710]` (o "default 1/120" que o comentário do NFSU2 supunha) contém
   `-1.5e23` **neste** build, então um default insano é recusado em vez de virar
   o frame time.
4. **Efeito colateral observado:** com o device real, o engine cria **um** par
   de devices (mouse `0x30006670` + teclado `0x30006710`) em vez dos dois pares
   da rodada anterior (`...6710/...67b0` + `...6850`). O segundo par só aparecia
   enquanto `GetCapabilities`/`EnumObjects` devolviam nada sem escrever — é
   consistente com um caminho de retry, mas **não** foi provado como tal.

## 7. Gate (medido)

| item | valor |
|---|---|
| iterações do loop principal | **2 413** (`GetMessageA`; `PeekMessageA` = 0) |
| presents do renderer | **2 400** em 120 s → 20 fps (`frame_ms_avg` 45.7 ms) |
| mensagens despachadas ao wndproc | 13 (5 ativação + 8 teclas injetadas) |
| eventos DirectInput entregues ao engine | 8 de 8 agendados, `dwOfs` = DIK, `dwData` 0x80/0 |
| draws por frame | 15 |
| SIGSEGV / `[fatal]` | **0** |
| `[missing]` | 3 (baseline inalterado) |
| memória | sem crescimento observado; processo morto pelo `timeout` (EXIT=124) |

PNG do mesmo run (renderer, 1280x720): `frame_0002.png` (tela de carregamento,
retrato do personagem + **"Initializing..."** legível, 11 185 cores distintas),
`frame_0020.png` (11 159 cores: o texto da faixa já saiu) e `frame_0060.png`
(diálogo "Error"/"OK", 5 540 cores). Entre os frames 2 e 20 mudam **1 384
pixels** na faixa 532..672 × 260..275 — o loop não é um repaint estático.

## 8. Limites honestos (o que continua aberto)

1. **O front end está parado num diálogo "Error"/"OK" estático** a partir do
   frame ~60, então **não é possível mostrar a tecla causando um efeito visível**:
   a prova de input termina no contrato do device (evento entregue e consumido
   pelo `GetDeviceData` do engine), não na UI. Também não há como distinguir
   "tick do front end congelado" de "este diálogo é estático por natureza" com
   o que existe hoje — `[0x8651a8]`/`[0x865558]` são endereços do tree do NFSU2 e
   não se provaram o relógio do front end do BFH (`TICKLOG=1` mostra o valor que
   o `FETICK` escreve, não um avanço do próprio engine).
2. **Só o formato "raw"** do teclado é exercitado: o engine nunca chama
   `BuildActionMap`/`SetActionMap` (0 ocorrências), então o caminho de action
   maps do `dinput_kbd.c` está linkado mas não usado neste jogo.
3. **Gamepad continua stub** (`dipad_*`), e nada o enumera.
4. **Mouse**: `GetDeviceState` não é chamado pelo engine; `GetDeviceData` da
   mouse devolve 0 eventos (sem fila de mouse implementada). Clique de mouse no
   menu, portanto, não existe ainda.
5. `PeekMessageA` = 0: o BFH bombeia por `GetMessageA`. Não investigado se existe
   um segundo ponto de bombeamento em outra thread.
