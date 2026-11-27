# Rodada 20 — evidências medidas (BFH frontend: nenhum frame apresentado)

Binário: `/tmp/bfh-crt` md5 `2ac7d1b349d0223ae122865fbce7183f` (cópia `/tmp/bfh-crt-r20`).
Gate r20 = r19: 1556 linhas, nullobj=5, CANNOT OPEN=26, setctor=0, `[missing]=3`,
`[gs]=0`, 0 SIGSEGV, exit 124. `CRTSTEST=1` PASS (0 failures). `FILETEST=1`
`1 opens, 1 failed`. Shards restaurados (`gen/all2/shard_0010.c` md5
`d2457f6388efbc8b42ff19f0c91ecee8`, intocado).

## 1. EndFrame/Present: 1 hit cada (o boot), em ~2000 frames

`BFHCNT=1` com `bfh_cnt` na entrada de `0x700035a3` (EndFrame), `0x70003738`
(Present) e de `0x70004e35` (BeginFrame):

```
[cnt] 0000b001 #1 val=10218860     EndFrame  (entrada, this=device)  -> 1 no run
[cnt] 0000b003 #1 val=00000001     EndFrame  fim OK                 -> 1
[cnt] 0000b010 #1 val=10218860     Present   (entrada)              -> 1
[cnt] 0000b012 #1 val=00000001     Present   chega no call real     -> 1
[cnt] 0000b013 #1 val=00000001     Present   sucesso                -> 1
```

Device `[0x7043d060]` = `0x10218860`, vtbl `0x702ea0ec`:
`+0xd4 = 0x70004e35` BeginFrame, `+0xd8 = 0x700035a3` EndFrame,
`+0xdc = 0x70003738` Present.

## 2. O frame chama a cena todo frame, e o begin roda; só o fim é barrado

`sub_00401078` → `0x410270 call sub_00406eca` (todo frame) → `[0x115cdc8]`
(MainMenuLogic, vtbl `0x00d5a164`):

| slot | função | o que faz |
|---|---|---|
| +0x28 | `0x4c570c` | update |
| +0x2c | `0x4c5728` | beginRender: `[this+0x14]+0xd8` = `0x7018bf35` → device `+0xd4` BeginFrame (retorna 1) e **gate** `[this+0xc]+0x2c` = `0x70504764` = `return [this+0x14] != 0` |
| +0x30 | `0x4c576d` | forward para `[this+0xc]+0x28` |
| +0x34 | `0x4c5775` | endRender: `[this+0x14]+0xdc` = `0x7018a523` → device `+0xd8` EndFrame e `+0xdc` Present |

Medições (BFHCNT tags):

```
[cnt] 00009006 #... val=00000000   player+0x2c (0x70504764) -> 0  (TODO frame)
[cnt] 00009007                    NUNCA imprime  => 0x4c5728 nunca devolve 1
[cnt] 00009008 #2000+             irmão de falha, sempre
[cnt] 00009002 #2.. val=00000001  BeginFrame devolve 1 (device aceita)
[cnt] 0000900d val=10a11190       scene+0xc  = player (vtbl 705eb6c4)
[cnt] 0000900f val=10a11630       scene+0x14 = renderer (vtbl 70387094)
```

Conclusão: quem apresenta o frame do menu no jogo original é o **mesmo
`sub_00406eca`**; não existe outro apresentador. Ele apresenta se — e somente se
— o SwiffPlayer tiver um filme (`player+0x14 != 0`).

## 3. O filme nunca é carregado porque o `esi` do init morre

`MainMenuLogic::init` = vtbl `0x00d5a164` slot `+0x14` = `0x4c51ac`, roda 1×:

```
[cnt] 00009200 #1 val=10a10f80   init entrou (this = MainMenuLogic)
[cnt] 00009201 #1 val=10a11190   [this+0xc] = player criado
[cnt] 00009206 #1 val=10a11630   [this+0x14] = renderer criado
[cnt] 00009207 #1 val=10a10f80   esi antes de [[esi+0x14]]->+0x10
[cnt] 00009209 #1 val=7018b1e9   alvo = renderer init (RendDX9)
[cnt] 0000920a #1 val=00000000   esi DEPOIS  -> 0   <-- destruído pelo callee
[cnt] 00009202 #1 val=00000000   [esi+0xc] no site do LoadMovie -> 0
[cnt] 00009203 #1 val=00000000   [esi+0x14] no site do LoadMovie -> 0
[cnt] 0000a100                    Player->LoadMovie (0x70504d13): NUNCA entra
```

Ou seja: `0x4c5467 push "mainMenu_west.dfm"; call [[esi+0xc]]->+0x20` é chamado
com `ecx = 0`.

## 4. Como o `esi` morre: epílogo SEH com esp 0x10 abaixo

Em `0x7018b1e9` (init do renderer RendDX9, vtbl `0x70387094` +0x10):

```
[cnt] 0000a200 #1 val=10a10f80   esi na entrada
[cnt] 0000a202 #1 val=10a11630   esi = ecx (this)
[cnt] 0000a206 #1 val=05feeb6c   ebp do frame (SEH prolog 0x702160f1)
[cnt] 0000a208 #1 val=10a10f80   slot salvo de esi [ebp-0x58] (correto!)
[cnt] 0000a203 #1 val=10a11630   esi antes do epílogo
[cnt] 0000a204 #1 val=05feeafc   esp antes do epílogo (esperado 0x05feeb0c)
[cnt] 0000a220 #1 val=00000000   esi restaurado pelo epílogo (0x702161c9)
[cnt] 0000a207 #1 val=00000000   esi ao voltar para o chamador
```

`esp` desce exatamente 0x10 por causa de dois calls de 2 argumentos cujo alvo não
é código; o dispatcher engole o call (só `POP32` do retorno) e os argumentos
ficam na pilha:

```
0x7018b631  D3DXCreateLine(device, &renderer[0x5c])   thunk 0x70216ff4 = jmp [0x7046c1ac]
0x7018b63b  call [[renderer+0x5c]]->+0x34   alvo medido = 0x10a0e920 (heap)
0x7018b645  call [[renderer+0x5c]]->+0x3c   alvo medido = 0x00000000
```

`d3dx9_29!D3DXCreateLine` não é implementado:

```
[hle] UNIMPLEMENTED d3dx9_29.dll!D3DXCreateLine (first call, from 0x701fe993, frame 0)
```

`renderer+0x5c` (out-pointer) fica com lixo, o jogo chama a "vtable" do lixo e o
`esp` do frame SEH chega 0x10 baixo no epílogo → `pop esi` lê o slot errado.

## 5. Cadeia causal

`D3DXCreateLine` ausente → 2 calls em vtable de lixo → esp − 0x10 → epílogo SEH
restaura `esi = 0` → `LoadMovie("mainMenu_west.dfm")` com `ecx = 0` (nunca entra)
→ `player+0x14 = 0` → `0x4c5728` devolve 0 → EndFrame/Present nunca chamados →
BeginScene+Clear 100×/s sem EndScene (menu preto) e zero geometria.

## 6. Correção do diagnóstico da r19

`0x40ffb6 cmp BYTE [esi+0x86], al` com **AL = 0** (só se chega ali quando
`test al,al; jne 0x4100a0` não foi tomado) — não AL = 1. E `0x41005d` (render) e
`0x4100a0` (fallback Tick) rodam no **mesmo** frame; `0x4100a0` é o "else" de
`[ebp+0x4b] == 0`. O render de verdade também é pulado quando
`[0x115cdc8] != 0` (`0x40ffb0 jne`), o que explica o `[ebp+0x4b]` ficar 0.
