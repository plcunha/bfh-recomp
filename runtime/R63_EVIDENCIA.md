# R63 — `startLevel` devolve **1**: o print de console roda e o `loadTemplates("Objects/")` carrega

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `c371a06a376f0ebab31c88a5f04ba529`, 594 453 448 B).

Baseline do binário final (**sem env**, com o `BFH_CMDLINE` da rodada, `/tmp/R63_base_fin.log`):
`exit 0`, **0 SIGSEGV**, **0 `[missing]`**, **35 `SettingsManager.`**, **367 `vsprintf_s`**,
5 `UNRESOLVED`, 1 `bad string` (os mesmos do R62), `guest exit(0)` (`ret=0x008ae335`),
21 856 645 import calls, 1554 linhas. `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé; **18567 ausente**.

Rodada do gate (`/tmp/R63_gate_final.log`, o comando do card **+ `LVLSTACK=1`**):
`loadTemplates("Objects/") -> al=1` e **`startLevel(0x51415e) -> al=1`**; depois o
SIGSEGV de §5 (determinístico) e **18567 ausente**.

---

## 1. Resposta curta

O alvo do card **`startLevel` (0x51415e) = 1** foi atingido, e o
`loadTemplates("Objects/")` (**vt+0x374 = 0x515578**) roda e devolve 1:

```
[mount] archive(0x805922) ... path="Levels/seaside_skirmish/server.zip" -> eax=0x122fd650
[level] loadTemplates(0x515578) this=0x122a8110 dir="Objects/" -> al=1
[level] startLevel(0x51415e) this=0x122a8110 level="Levels/seaside_skirmish/"
        vt=0x00d721b4 v374=0x00515578 v380=0x0050ebd4 df164=0x10044080 -> al=1
```

O **listener no 18567** ainda **não** subiu: o caminho agora morre **depois**, num
SIGSEGV determinístico em `Game::loadLevel` (0x4e9339) com `esi=0xffffffff`
(§5). Mas o muro que o card nomeou caiu — e **não era o print**: era a perda do
**`ebx` (callee-saved)**, causada por um `nargs` errado do `?sputn@` no HLE de
MSVCP90 (§2).

Duas correções de causa raiz:
1. **`?sputn@basic_streambuf` é um *forwarder* virtual** (`mov eax,[ecx] ;
   jmp [eax+0x20]`) e o `?xsputn@` do `msvcp90.dll` termina em **`ret 8`**: o
   callee popa **2 dwords**. A tabela gerada deixa `nargs=0` (o gerador só lê o
   epílogo do próprio export e um forwarder não tem epílogo), então cada
   `sputn` deixava o frame de quem chama **8 bytes torto**, e o
   `__SEH_epilog4` (0x8adfff) do corpo de
   `operator<<(ostream&, char const*)` (0x402f3a) restaurava
   `ebx/esi/edi` dos slots errados. Knob: **`LVLSTACK=1`** (§2.4).
2. **`sub_0093f3ce` (0x93f3ce-0x9403e5) foi liftada sem `JTSWITCH=1`**: o
   switch em 0x93f440 (`jmp dword [eax*4+0x9403e6]`) virava `DISPATCH_TAIL` e o
   case 0 (0x93f447) era um tail dispatch sem corpo. Agora
   `sub_0093f3ce_full.c` é a mesma função com a tabela resolvida (§3).

Também fechei um `[missing]` real: **0x50fdd4** (tick por frame do servidor,
chamado de 0x864b66 dentro de 0x864b0a) entrou no `missing_targets.txt` (§4).

---

## 2. Causa raiz 1 — o `ebx` morre dentro do `operator<<` e o `[eax+0x374]` lê 0

### 2.1 O que o card media (e o que era de fato)

O card partia de "o `startLevel` morre no print `[0x11df164]->vt+0x14` =
0x8689bd". Medido agora com `CALLTRACE`, o print **não** morre: ele é resolvido
pelo *fast path* do dispatcher (não aparece no `[ct]`) e a execução **continua**.
O que acontece de verdade é que os **dois calls indiretos seguintes leem a
tabela errada**, porque `ebx` (o `this` do `LevelManager`) já não vale mais
0x122a8110:

```
[ct]  67 site=0x00514b64 -> 0x00000000     ; call [eax+0x380]  (eax = [ebx] = 0)
[ct]  68 site=0x00514b8c -> 0xf00000cb     ; std::string ctor
[ct]  69 site=0x00514b9e -> 0x00000000     ; call [eax+0x374] = loadTemplates  <- alvo lido 0
```

`[reg]` (`BFHREG=ebx,514700,515100`) localiza a perda:

```
[reg] ebx=122a8110 at site=00514746 (was 00000000)     <- entrada do startLevel
[reg] ebx=011dbcf0 at site=00514809 (was 122a8110)     <- 1a iteração do loop
[reg] ebx=00000014 at site=00514809 (was 011dbcf0)     <- 2a iteração
[site] 00514b9e: this=00000014 vtbl=00000000 target=00000000
```

Entre o último ponto bom (0x5147f1, `mov ecx,eax; call [0x12b93fc]`) e o
primeiro ponto ruim (site 0x514809, `?str@` do ostringstream) existe **uma**
chamada: `0x5147f2 call 0x4010d2`, que é o thunk `jmp 0x402f3a` =
**`std::operator<<(ostream&, char const*)`** — o corpo que o `startLevel` usa no
laço que monta o nome do gamemode (`[vsprintf_s] "GameModes/gpm_tdm/16/"`).

### 2.2 Por que o epílogo restaura errado (medido, não inferido)

Sondas novas (wrappers objcopy, knob `EBXTRACE=1`) em `sub_004010d2` (o thunk
acima) e em `sub_008adfff` (`__SEH_epilog4`) mostram, na invocação que quebra:

```
[ebx]   epilog in esp=0x05fee7ac ebp=0x05fee7e8 ebx=0x00000000
        d0=00403027 d1=00d75984 d2=00000014 d3=55e04d69 d4=011dbcf0 d5=f00000ed
[ebx]   epilog out ebx=0x011dbcf0 ebp=0x05fee9b4
[ebx] 0x4010d2 ret=0x005147f7 ebx 0x122a8110 -> 0x011dbcf0
```

O frame do `operator<<` está com `esp = ebp-0x3c` no epílogo, mas o prólogo
(`sub_008adf5a`, `__SEH_prolog4`) empilhou os saves em `ebp-0x24..-0x2c`: os
`pop edi/edi/esi/ebx` leem os slots de cima (o `push 0x14` do tamanho do frame,
0x00d75984 do chamador, etc.) e `ebx` sai com lixo. O `ESPRANGE=402f00,403120`
mostra a origem do deslocamento:

```
[esp] ?sputn@?$basic_streambuf@DU? site=00402fe8 esp=05fee7b0 (after pop: 05fee7b0)   <- nargs=0!
[esp] ?setstate@?$basic_ios@DU?$ch site=00403014 esp=05fee7a8 (after pop: 05fee7b0)   <- nargs=2 ok
```

`after pop == esp` significa `nargs=0`: o HLE **não popa nada**, embora o exe
tenha empurrado 2 dwords (0x402fdf `push edi` = count, 0x402fe0 `push [ebp+0xc]`
= ptr; o único call site de `?sputn@` no `bfheroes.exe` é **0x402fe2**). Cada
`sputn` empurra o frame 8 bytes para baixo e o epílogo do `operator<<` fecha
torto.

### 2.3 A prova de que o pop é 8 (no binário real, não por convenção)

`?sputn@?$basic_streambuf@DU...` em `msvcp90.dll` (RVA 0x6342) é um **forwarder
de 7 bytes**:

```
6342: 8b ff        mov edi,edi
6344: 55           push ebp
6345: 8b ec        mov ebp,esp
6347: 8b 01        mov eax,DWORD PTR [ecx]
6349: 5d           pop ebp
634a: ff 60 20     jmp DWORD PTR [eax+0x20]      ; -> virtual ?xsputn@
```

e o `?xsputn@` (RVA 0x7519) termina em **`ret 8`** (0x7595) — 2 dwords, os dois
que o exe empurra. `?sputc@` (RVA 0x6e04) termina em `ret 4` (1 dword) e a
tabela já tinha `nargs=1`, por isso só o `sputn` quebrava.

### 2.4 A correção e o knob

`msvcp_str.c`, no ramo de `?sputc@`/`?sputn@` (que responde EOF para o laço do
chamador terminar):

```c
{ static int on = -1; if (on < 0) on = getenv("LVLSTACK") ? 1 : 0;
  if (on && strstr(n, "?sputn@")){ c->eax = 0xFFFFFFFFu;
                                   c->esp += 8u;      /* xsputn ret 8 */
                                   return 1; } }
```

**Por que atrás de knob**: com o pop correto o *front end* (sem `BFH_CMDLINE`)
vai um passo além no shutdown e morre em **0x4024c0** (`ebp=1`, `esp=0x10`,
`or [ebp-4],-1` logo depois de `[0x11df2c0]->vt+0x28`). A regra do card é o
baseline sem env continuar `exit 0` / 0 SIGSEGV, então o pop do `sputn` fica
ligado só com **`LVLSTACK=1`** (que a rodada do gate passa a usar). O gerador
(`tools/gen_import_args.py`) ganhou o comentário com o endereço e a razão de não
haver entrada para o forwarder.

---

## 3. Causa raiz 2 — `sub_0093f3ce` sem `JTSWITCH=1` (tail dispatch para 0x93f447)

Depois de o `loadTemplates` devolver 1, o `startLevel` segue para 0x514bba/… e
cai num decodificador de fluxo comprimido (testa o magic 0x8b1f = gzip) com
switch de MSVC:

```
93f440  jmp dword ptr [eax*4 + 0x9403e6]      ; tabela em .text, 29 casos
```

Com o shard atual (sem `JTSWITCH=1`) isso virava `DISPATCH_TAIL`, o case 0
(0x93f447) não existe como função registrada e o dispatcher engolia o `jmp`:

```
[missing] tail dispatch a 0x0093f447 (dentro do .text, FORA do lift):
          sem retorno na pilha (esp=0x05fee310, topo=0x00000144)
```

Seguido de um laço de `[fatal] host fault` com o mesmo `rip`. **Conserto**:
`sub_0093f3ce_full.c` = a MESMA função liftada com `JTSWITCH=1` (4 087 linhas,
29 casos resolvidos para `L_0093xxxx`), o símbolo do shard vira
`sub_0093f3ce_partial` em `build_f3d.sh` e o corpo bom é o do arquivo novo —
mesmo tratamento de `sub_00401078_full.c` / `sub_008ba509_full.c` /
`sub_0067b598_full.c`.

---

## 4. O `[missing]` 0x50fdd4 (tick por frame do servidor) entrou no lift

`missing_targets.txt` ganhou `0x50fdd4`: é o alvo do `call [esi]` de
`sub_00864b0a` (o gate de tempo que dispara a cada N segundos), uma função real
de 0x50fdd4 a 0x50ff4d com prolog /GS+SEH próprio, que lê `[0x115ca84]`,
`[0x116e390]`, `[0x11e2418]` e monta as strings `GameModes/<mode>/<16>/`.
O `lift_missing.py` passou a liftá-la (28 funções, 0 falhas) e o
`[missing] chamada indireta a 0x0050fdd4` sumiu do log.

---

## 5. O muro seguinte (medido, para o próximo card)

Determinístico (3/3 rodadas), **depois** de `startLevel` devolver 1:

```
[fatal] SIGSEGV addr=<g_mem + 0x100000000>  g_mem=...  GSZ=0x100000000
[fatal] guest eip=0x004e9339 esp=0x05feea2c ebp=0x05feeab0
        eax=00000000 ebx=1d13c3d6 ecx=ffffffff edx=00e7a6b4 esi=ffffffff edi=00000002
    guest stack trace (esp=0x05feea2c):
      [ 0] +0x0004  return 0x004e926a   (sub_004e8f5f + 0x30b)   <- Game::loadLevel
      ...
      [13] +0x0138  return 0x00868a78   (sub_008689bd + 0xbb)   <- print de console
```

* `0x4e9339` é `cmp BYTE PTR [esi+0x9c], bl` com `esi=0xffffffff`: um acesso de
  4 bytes em 0xFFFFFFFF atravessa o fim do `g_mem` (4 GB) → o fault aparece em
  `g_mem+0x100000000`.
* Antes dele, `0x4e931c call 0x4e4f3c` (que salva/restaura `esi` corretamente)
  e `0x4e9263 call 0x4e1a9e` com `ecx = esi`. `sub_004e1a9e` começa com
  `push esi; mov esi,ecx; mov eax,[esi]` — com `esi=0xFFFFFFFF` o `MR32` é o
  acesso que cruza o limite.
* Ou seja: **o `esi` do `Game::loadLevel` já está 0xFFFFFFFF quando ele chama
  0x4e1a9e** (o abort do load) — é a mesma classe de defeito do §2 (um callee
  que devolve o registrador errado), mas num caminho novo: o `loadLevel`
  chegou mais longe porque o `startLevel` agora devolve 1.

Nada disso é o listener: 18567 continua ausente (`ss -tlnp | grep 18567` vazio).

---

## 6. Sondas / mudanças de infraestrutura desta rodada

| mudança | o que faz |
|---|---|
| `LVLSTACK=1` (`msvcp_str.c`) | liga o pop de 8 bytes do `?sputn@` (o `xsputn` real termina em `ret 8`). Sem ele o `ebx` do `startLevel` morre no `operator<<` e o `loadTemplates` nunca é chamado. Desligado por padrão: o baseline tem de continuar limpo. |
| `sub_0093f3ce_full.c` | a função 0x93f3ce liftada com `JTSWITCH=1` (29 casos); o shard vira `sub_0093f3ce_partial`. |
| `missing_targets.txt` += `0x50fdd4` | tick por frame do servidor, liftado pelo `lift_missing.py`. |
| `build_f3d.sh`: dependência de **headers** | qualquer `*.h` mais novo que um `.o` força recompilar. Foi assim que o conserto do `msvcp_args.h` ficou **fora** do binário por uma rodada (build dizia OK e o bug continuava). |
| `EBXTRACE=1` (wrappers `sub_004010d2` / `sub_008adfff`) | usados no diagnóstico (§2.2) e **removidos** depois: com eles o shutdown do front end morria em 0x4024c0. O código dos wrappers está documentado aqui, não no runtime. |

Hooks objcopy **novos** que ficaram: nenhum (os dois do `EBXTRACE` saíram).
Hooks que **saíram**: `sub_004010d2`, `sub_008adfff` (eram só sondas).

---

## 7. Regras respeitadas

`nice -n 19` em tudo; 1 writer; `/root/bfh-recovery` e
`/root/bfh-pool/projects/bfh-browser` não tocados; `python/bf2/__init__.py`
intacto (md5 `612c22961dcc64fd13ed129175d6c4f7`); knobs novos env-gated e
desligados por padrão; baseline sem env medido no binário final (§ topo);
18270/18275 de pé; **18567 ausente**.
