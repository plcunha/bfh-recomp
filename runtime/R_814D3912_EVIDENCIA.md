# R814D3912 — spawn do jogador local: porta real do engine, medida estágio por estágio, e o MURO

Card `t_814d3912` (filho de `t_969da078`). Rodadas desta série:

| rodada | binário | md5 | knob / objeto |
|---|---|---|---|
| WF49A | `/tmp/bfh-chain15` | `30b5c7dbce530daa850d2f415dff7504` | SPAWNPORT=5 (1ª versão, alvo errado: PM em vez de GameServer) |
| WF49B | `/tmp/bfh-chain16` | `6e1e69cf10c4944f32ae0c1d491dbd8d` | SPAWNPORT=5 + varredura do GameServer |
| WF49C | `/tmp/bfh-chain16` | idem | + HOSTMODE=1 |
| WF49D | `/tmp/bfh-chain17` | `10d9e49860a60a196108bd055e1fa03c` | + diag estágio1 (destrutivo, ver §6) |
| WF49E | `/tmp/bfh-chain18` | (mesma fonte do 17+arg fix) | diag com arg 0xff |
| WF49F | `/tmp/bfh-chain19` | `314c3f0f9a4857eb767102411f6a561f` | diag não destrutivo |
| WF49G | `/tmp/bfh-chain21` | `c2a52009fe2c7a6c8068670c8f39b886` | SPAWNPORT=5 + SPAWNTRY=0 |
| **WF49H** | **`/tmp/bfh-chain22`** | **`7d6d36a4ba35e64e26d09990bf721350`** | **+ estágio0 (a porta e o predicado)** |

Gate: `/tmp/WF49H_gate.txt` (cópia em `R_814D3912_GATE.txt`), log do cliente
`/tmp/WF49H_client.log`. `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7`
(intacto). 1 writer (flock `/tmp/bfh_run.lock`).

Knobs novos em `pool_local_probe.c`, **default OFF**: `SPAWNPORT=<type>`,
`SPAWNDIRECT=1` (força o atalho), `SPAWNFORCE=1` (ignora o muro medido),
`SPAWNPORT_NAME=<str>`. Os antigos (`WRFIELD`, `CMREG`, `CMAP`, `FPTEAM`) foram
reusados; `WRFIELD` só ganhou o dump do nome lido em `0x4e3d86`.

---

## 1. Correção de alvo: `[0x11fd0b4]` NÃO é o GameServer

WF49A provou em roda: `[[0x11fd0b4]]+0x20 = 0x004f5aee` (log
`[spawnport] ATALHO: GameServer.vt[0x20]=0x004f5aee`), enquanto `0x4e3d86` é slot
0x20 da **sub-vtable** `0xd6c084`:

```
ctor 0x4e97e4 (objeto de 0x208 B, alocado por 0x44ea40: new(0x208) -> ctor)
  0x4e9800  [esi+0xa8] = 0xd6bdbc   (transitório)
  0x4e9812  [esi+0xa8] = 0xd6c084   <== sub-vtable (GameServer)
  0x4e981a  [esi]      = 0xd6bf44   (vtable base)
```
e o `0x4e3d86` recebe `this` **ajustado**: `0x4e3d98 mov ebx,ecx` /
`0x4e3da3 add ebx,-0xa8` → objeto real = `ecx-0xa8`, i.e. `ecx == obj+0xa8`.

Varredura de heap (helper novo `lp_find_vt_obj`, valor `0xd6bf44` + checagem
`[obj+0xa8]==0xd6c084`):

```
[spawnport] PM[0x11fd0b4]=0x100a7990 localPlayer=0x40ac1800 holder[0x1175df4]=0x01175dcc
  cgl=0x1c38f470 gate(cgl.vt[0x158])=0x05feee01/al=1
  | GameServer(vt 0xd6bf44) objs=1 sub=0x1c7810e8 vt=0x00d6c084 slot20=0x004e3d86
```

1 instância, sub-vtable correta, slot 0x20 = `0x4e3d86` **exato**.
`[0x11fd0b4]` é o **PlayerManager** (é dele que sai `[+0x6c] = localPlayer`, como
o probe já usava) e o `vt[0x20]` dele (`0x4f5aee`) é
`findPlayerByKey(map em this+0x54) -> nó+0x10` — **não** cria nem spawna.

## 2. Como `GameServer::vt[0x20] = 0x4e3d86` é alcançado

Varredura de TODO o arquivo PE pelo dword `0x004e3d86`: **1 ocorrência**, em
`.rdata` VA `0xd6c0a4` = `vtable 0xd6c084 + 0x20`. Ou seja:

* **não existe `call` direto** para `0x4e3d86` no binário;
* ele só é alcançável por **dispatch virtual** — algum objeto/registro guarda o
  GameServer (sub-objeto `+0xa8`) e chama o slot 0x20;
* medido com `WRFIELD` em todas as rodadas em que **não** o invocamos: **0
  chamadas**. Nenhum caminho espontâneo deste cliente chega nele.

O candidato natural que aparecia como "chamador" no disasm (`0x4806a3`, dentro de
`0x480608(this=[0x1175df4]=0x01175dcc, type, id)`) é, na verdade:

```
0x480693  mov eax,[esi]              ; entry->[0] = &nome (std::string)
0x480695  mov ecx,[0x11fd0b4]        ; ecx = **PlayerManager**
0x4806a3  call [eax+0x20]            ; PlayerManager.vt[0x20] = 0x4f5aee
                                     ;   = acha Player por NOME
```
`0x480608` = "notifica evento de jogador por nome/id" (tem 18 call sites, todos
emissores do **lado servidor**: `0x4f96da` type 5, `0x4fb724` type 0x17,
`0x6bf693` type 7, `0x6d0a46`, `0x6e39dc`, `0x6e3e06`, `0x6e3e7f`, `0x6e3fd5`,
`0x6e40ce`, `0x6e40ff`, `0x6e41cc`, `0x6e4265`, `0x6e42be`, `0x6e4354`,
`0x6e444b`, `0x6e450a`, `0x6e45a4`, `0x6e4610`). A porta do **spawn** continua
sendo `GameServer.vt[0x20]`, não esse call site.

## 3. `0x480608(type=5, id=0)` — medido: não emite evento

```
[spawnport]  estagio0 0x48030c(this=0x01175dcc, type=5) -> entrada=0x100eaf00
                       | predicado 0x4802a6 -> 0
[spawnport] 0x480608(type=5,id=0) -> ret=0x00000000 | spawn-deser #0 apply #0 | [+0x164]=0xffffffff
```
A entrada do tipo 5 **existe** (`0x100eaf00`), o gate `cgl->vt[0x158]` está aberto
(`al=1`) mas o **predicado `0x4802a6` é 0** → `0x480452` devolve 0 → `0x480608`
retorna sem construir o evento (type 9) e sem tocar em Player. `HOSTMODE=1`
(WF49C) não muda nada.

## 4. Atalho rotulado no deserializador: `0x4e3d86(this=GameServer+0xa8, &"POCHero", 0)`

Com o objeto achado por varredura, a cadeia **do jogo** roda e para num ponto
exato:

```
[wf] spawn-deserializer 0x4e3d86 #1 this=0x1c7810e8 a1=0x05fedba0("POCHero") a2=0x00000000 ret=0x004947c0
[spawnport]  estagio2  ClassManager[0x11df160] vt[0x48](0x008604bd)("Backend") -> 0x1004b870
[spawnport]  estagio2b classe=0x1004b870 vt=0x00d565b4 vt[0x20]=0x004b79b2 -> 0x1c4537e0
                       | vt=0x00dd3c1c vt[0x18]=0x0066f1f5 -> 0x00000000
[spawnport]  estagio3  GameServer.vt[0x34]=0x004e5019(0xff) -> 0x00000000
```

Passo a passo:

1. `0x4e3dac` → `0x4e36fd(this=GS-0xa8, &nome, 0xff)`: acha/cria o `hfe::Player`
   (em WF49E a chamada devolveu um Player real, `0x40ac42d0`; o nome livre é
   procurado com `_%d` de 0 até 0x17 — visível no log como
   `[vsprintf_s] "_255"`, `"_0"` … `"_23"`).
2. `0x4e3e46..0x4e3e82`: `ClassManager([0x11df160]).vt[0x48]("Backend")`
   devolve a **classe** (`0x1004b870`) — OK.
3. `0x4e3e8e`: `classe->vt[0x20]()` = `0x4b79b2` → `0x1c4537e0`.
4. `0x4e3ea4`: `esse->vt[0x18]()` = **`0x66f1f5`**, cujo corpo é:

```
66f1f5:  mov eax,[ecx+0x38]
66f1f8:  cmp eax,0xffffffff
66f1fb:  jne 0x66f200
66f1fd:  xor eax,eax          <== [+0x38] == -1  =>  devolve 0
66f1ff:  ret
```

`0x4e3eab: je 0x4e3f68` → **desiste do spawn**; `applySpawnData 0x6b4751`
(`0x4e3f56`) **nunca roda** e `[+0x164]` fica `0xffffffff`.

**Causa raiz medida:** a classe `Backend` existe, mas **não tem instância**
(`[+0x38] == -1`; o ctor que grava `[+0x38]` é `0x66f2b9: mov [esi+0x38],eax` com
o id em `[ebp+8]`). Sem instância do `Backend`, o deserializador de spawn do
próprio engine é no-op. Não é protocolo NETPROTO, não é `[Player+0x140]`, não é
`[+0x164]`.

## 5. Alternativa mínima (item 3 do card, **rotulada**) — é ela que fecha o write

```
[spawntry] localPlayer=0x40ac1800 [+0x164] antes=0xffffffff
[wf] applySpawnData 0x6b4751 #1 this=0x40ac1800 info=0x05fee9a0 (+0x34(ctlId)=0x00000000 +0x38=0x00000000)
[wf] setControlObjectId 0x6b7179 #1 this=0x40ac1800 arg=0x00000000
     (+0x140=0x00000000 +0x164=0xffffffff) ret=0x006b4776   <== E' O LOCAL PLAYER
[spawntry] ret=0x00000001 | [+0x164] depois=0x00000000  [+0x140]=0x00000000
```

O write é do **setter do jogo** (`0x6b7179`), com endereço de retorno
`0x006b4776` (dentro de `applySpawnData`, `0x6b4770`) e `this == localPlayer`
(comparado em roda com `[[0x11fd0b4]+0x6c]`). A invocação de entrada é nossa —
rotulada no card como diagnóstico.

## 6. O que NÃO virou prova (honesto)

* Chamar `0x4e36fd` "na mão" **antes** do `0x4e3d86` (WF49D/E) é destrutivo: cria
  um segundo Player, o `0x4e3d86` seguinte gasta os 24 nomes (`_0.._23`) e o
  cliente entra em fault loop (host faults caem de ~45k para ~490 e o stderr
  morre). A rodada final usa diagnóstico **não destrutivo** (só leitura e
  `vt[0x20]/vt[0x18]` da classe) e **não** invoca `0x4e3d86` quando o muro está
  medido (a menos de `SPAWNFORCE=1`).
* O spawn **natural** (código de jogo sozinho) não aconteceu: `0x4e3d86` só rodou
  por invocação nossa (rotulada), e parou no muro acima.

## 7. Gate

```
(a) [+0x164] != 0xffffffff E WRFIELD mostra 0x6b7179 com this == localPlayer:
    PASS — pela alternativa MINIMA rotulada (item 3 do card), rodada WF49H:
      setControlObjectId 0x6b7179 #1 this=0x40ac1800 arg=0x00000000
        (+0x140=0x00000000 +0x164=0xffffffff) ret=0x006b4776  <== E' O LOCAL PLAYER
      [+0x164]: 0xffffffff -> 0x00000000
(b) cascade: V/P/W != 0 ou PNG novo: NAO
    [census] present 1040: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332
            | xform V=0 P=0 W=0
    PNG frame_0900.png md5 1cfe5fedfdc973ec464a528e0207898d  (lista de exclusao)
    rc=124 (cliente vivo ate o timeout). Host faults 20 753 nesta rodada
    (baseline da serie 85-180k; aqui menor porque o cliente nao chegou na cauda
    pesada do nivel).
Spawn NATURAL: NAO — fallback honesto abaixo.
```

### Fallback honesto (endereço + args exatos)

* **Porta que o cliente não executa:** `GameServer::vt[0x20] = 0x4e3d86`, vtable
  `0xd6c084` (única referência no PE: `.rdata 0xd6c0a4`), objeto `= sub+0xa8`
  (medido `0x1c7810e8`), args `(std::string* nome, uint32 id)`, `ret 8`.
  `id == 0` é o branch que faz resolução de spawn + `applySpawnData`
  (`0x4e3e1f: cmp byte [ebp+0xc],0 ; jne 0x4e3f79`).
* **Pré-requisito que falha (medido):** instância da classe `Backend` —
  `ClassManager.vt[0x48]("Backend")` = `0x1004b870` (classe OK),
  `classe->vt[0x20]()` = `0x1c4537e0`,
  `->vt[0x18]()` = `0x66f1f5` lê `[+0x38] == 0xffffffff` → 0 →
  desiste em `0x4e3eab`.
* **Caminho alternativo também fechado:** `0x480608(this=0x01175dcc, type=5, id=0)`
  → ret 0 porque `0x4802a6(entrada 0x100eaf00) == 0`.
* O muro do **frame** continua independente: o renderer nunca declara
  `SetTransform` WORLD/VIEW/PROJECTION.

## 8. Próximo endereço

1. **Criar a instância do `Backend`** antes do spawn: ctor `0x66f2b9` grava
   `[+0x38] = id`; a criação de instância por classe no engine é
   `ClassManager.vt[0x40](descriptor)` (precedente medido: `0x408f22` cria o
   `Game` por esse caminho). Com instância, repetir `SPAWNPORT=5` e ver
   `0x4e3d86` chegar em `0x4e3f56` sem atalho.
2. Descobrir quem liga o predicado `0x4802a6` da entrada tipo 5 (estado de sessão
   do lado servidor que `CGLSRV=1`/`HOSTMODE=1` não ligam).
