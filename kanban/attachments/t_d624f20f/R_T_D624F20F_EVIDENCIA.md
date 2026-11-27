# t_d624f20f — RendDX9 `sub_701bf22d`: a varredura de heap não é corrupção do container; é o `edi` do CALLER destruído pelo retorno da própria função

**Medido, não inferido.** Binário novo `/tmp/bfh-walk8` (md5 `01813b673f3e785ebaec174c5595a1a3`),
sonda estendida em `pool_rdxwrap.c` (knobs novos: `RDXWALK`, `RDXSUMMARY`, `RDXGUARD`,
`RDXFIXREG`). Rodadas: RDA (repro crua), RDC (sonda de walk), RDD (shim de truncar lista — 
**rejeitado**), RDE (fix de registradores). Todas com `WALK=1 WALSNAP=1 WALKREG=1 FORCEJOIN=1
FJAT=400 FJSRV=350`, `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` conferido.

---

## 1. Resposta curta

**O container do RendDX9 não está corrompido.** `first/last/cap` ficam `0x4579e990 / 0x4579ed90 /
0x4579ee80` (256 elementos) do começo ao fim da caminhada; o log `[rdxw] MUT` só registra a
gravação inicial. O que vira lixo é **o registrador `edi` do chamador** — o ponteiro para esse
container — e quem o escreve é **o próprio `sub_701bf22d` no caminho de retorno**:

```
[rdxw] call #0  … edi=0x29ce05c8 (ok=1 first=0x4579e990 last=0x4579ed90)   ← edi = o container
[rdxw] regfix #0 edi 0x29ce05c8 -> 0x701bf2e5  esi 0x29cc7640 -> 0x3fff0000
[rdxw] call #1  … edi=0x701bf2e5 (ok=0 …)                                  ← edi virou endereço de CÓDIGO
```

`0x701bf2e5` é **o endereço de retorno que o corpo empilhou para a própria `call 0x1000b59b`
(0x101bf2e0)**, e `0x3fff0000` é **um float que o próprio corpo derramou** (`fstp [ebp+0x70]` etc.).
Ou seja: o epílogo restaura `edi/esi/ebx` de slots que caem **dentro do frame local da função**,
não dos valores que o `__SEH_prolog4` salvou. É defeito do lift, não lógica do jogo — o `.text`
original termina em `pop ecx; pop edi; pop esi; pop ebx; add ebp,0x74; leave; ret 4`
(`0x101bfbaf..0x101bfbc1`), isto é, a função **preserva** `edi/esi/ebx`.

Consequência no chamador (`sub_70125f2e`, o tick de render):

```
101262cd  mov eax,[edi+8]      ; edi = 0x701bf2e5  ->  lê bytes do .text do RendDX9 como "fim da lista"
101262d0  cmp [ebp-0x14],eax
101262d3  jne 0x10126296       ; nunca é igual -> o walk NUNCA termina
```

Com `edi` certo (`RDXFIXREG=1`) o walk termina no fim real da lista:

```
[rdxw] exit #15 iter=0x4579ed90 adv=+64 cont=0x29ce05c8 last=0x4579ed90 FIM
```

**Custo medido (host faults, mesmo cenário):**

| rodada | faults | chamadas a `sub_701bf22d` | desfecho |
|---|---|---|---|
| RDA repro crua (`RDXWALK`) | **275 000** | segue varrendo | congelado em `present 351` |
| RDC sonda de walk | **217 000** | 16 úteis + 60 000+ lixo | congelado em `present 351` |
| RDD shim de truncar lista (`RDXGUARD`) | **768 000** | idem | **pior — rejeitado** |
| RDE `RDXFIXREG=1` | **328** | 16 (um frame, fecha em `FIM`) | sem varredura; congela em OUTRO ponto |

328 vs 275 000 = **838× menos faults**, e a assinatura `rdi += 0x1000` desaparece.

---

## 2. O mecanismo completo (tudo medido)

### 2.1 Onde fica o quê (correção do card)

O card herdou "módulo carregado em guest `0x6FFC0000`; `sub_701bf22d` = RVA `0x1FF22D`". **Está
errado por 0x40000**: o header do runtime diz

```
[module] renddx9.dll mapped at 0x70000000-0x704b8000 from ./RendDX9.dll
```

então base = **`0x70000000`**, `sub_701bf22d` = RVA **`0x1BF22D`** (VA `0x101bf22d`), e o corpo vai
de `0x101bf22d` a `0x101bfbc1` (`ret 4`, 956 instruções no lift). Os endereços amostrados pelo HB
(`0x701bfb6d/78/8a`) são as três `call` do laço em `0x101bfb68/75/87` — batem com a RVA corrigida,
não com a do card.

### 2.2 O container e o walk (medido)

Chamador único: `0x101262b6` dentro de `sub_70125f2e`.

```
1012628b  mov eax,[edi+4]     ; cont->first
1012628e  mov [ebp-0x14],eax  ; iter = first
10126291  cmp eax,[edi+8]     ; == last ?  -> sai
10126296  mov eax,[ebp-0x14] ; iter
10126299  mov eax,[eax]       ; E  = *iter          (entrada de draw)
1012629b  mov eax,[eax]       ; R  = *E             (renderable; vt 0x7038e66c)
101262af  mov ecx,[ebp-0x20]  ; this = R
101262b2  lea eax,[ebp-0x14]
101262b5  push eax            ; ARG = &iter  (cursor in/out, passo 4)
101262b6  call 0x101bf22d
101262cd  mov eax,[edi+8]     ; <-- AQUI edi já foi destruído pelo callee
101262d0  cmp [ebp-0x14],eax ; jne 0x10126296
```

`cont = sub_1019220a([R+0x34c]) = [R+0x34c] + 0x38` (0x1019220a é literalmente `lea eax,[ecx+0x38]; ret`),
o mesmo objeto que o chamador guarda em `edi`. Medido: `cont=0x29ce05c8`, `first=0x4579e990`,
`last=0x4579ed90`, `cap=0x4579ee80`, **n=256**.

Dentro de `sub_701bf22d` o laço é: `E = *iter`; se `E[0] != R` sai; senão usa
`E[+0xf8] / E[+0x100] / E[+4]` como índice; `iter += 4`; se `iter == cont->last` sai.
Cada chamada consome **16 elementos** (`adv=+64`), 16 chamadas fecham os 256 (`FIM`).

### 2.3 O que acontece sem o fix (RDC, medido)

```
call #0..#15  R=<renderable válido, vt 0x7038e66c>  iter 0x4579e990 -> 0x4579ed90   (FIM em #15)
call #16      R=0x0007306b  iter=0x4579ed90 == last  ← o chamador ENTRA de novo, com elemento lixo
exit #16      adv=+240  (60 elementos)  iter -> 0x4579ee80 == cap
exit #17..#N  adv=+4/+8, iter percorrendo o heap
```

Os "dois passos" do card são o mesmo laço com amostragens diferentes:

* **passo 4** (WK4, `rdi=0x45867248, 0x45867298, 0x4586729c … 0x458672e8`): elementos da cauda
  `[last, cap)` e além, lidos como ponteiro de objeto → faults espalhados por ~2 GB;
* **passo 0x1000** (WK5, `rdi=0x496be000, 0x496bf000, …`): o pager de demanda commitando uma
  página por 0x1000 enquanto o cursor varre — 151 358 faults no MESMO rip.

O que os slots contêm depois de `last` (medido, dump `[rdxw] BAD!`):

```
[0] E=0x00000090          <- header de chunk do heap (size 0x90)
[3] E=0x4586be3e
[5] E=0x00004a46
E[+f8]=0x78697274 ("trip")  E[+100]=0x20347834 ("4x4 ")   <- texto/ascii do próprio jogo
```

E por que o laço não para nesses lixos: **com `R == 0` (metade das chamadas, `R0=26898` em 62000)
o teste de dono `E[0] == R` é satisfeito por QUALQUER dword zero** — página recém-commitada é
zero, então o "dono" sempre "bate" e o walk segue. É o mesmo cheiro do card pai: lista/iterador
inválido, não a lógica do walker.

### 2.4 O fix (ABI, não gambiarra)

`RDXFIXREG=1` no wrapper: guarda `edi/esi/ebx` na entrada e os restaura depois de
`sub_701bf22d_lifted`. É exatamente o contrato de chamada x86 (`edi/esi/ebx` são callee-saved) que
o `.text` original cumpre e cujo retorno o lift perdeu.

```
[rdxw] regfix #0 edi 0x29ce05c8 -> 0x701bf2e5  esi 0x29cc7640 -> 0x3fff0000
```

O `esi` clobberado (`0x3fff0000`, um float do próprio corpo) explica o que o card t_09a57850 viu
como "`sub_701bf22d` recebe `ecx/esi` = padrões de float (`0x3fff0000`, `0x7f800000`)": não era
argumento — era o `esi` que o frame anterior devolveu podre e o chamador reciclou.

### 2.5 O shim que NÃO serve (`RDXGUARD`)

Tentei truncar a lista no cursor quando o elemento é inválido (`[edi+8] = iter+4` + pular o corpo).
Funciona para *sair* do laço, mas re-entra a cada elemento e **piora**: 768 000 faults. Fica no
código, desligado, como contra-exemplo registrado.

---

## 3. Estado do critério de aceite — **NÃO cumprido**, com o próximo bloqueio nomeado

Com `RDXFIXREG=1` (e `WALSNAP=1`) o problema deste card desaparece, mas `presents` **continua 351**:

```
[pp] HB t=294.0s presents=351 swap=351 frames=349 begin=348(ok=348 ret0=0) end=348 eip=0x70041cb3
64 amostras consecutivas de HB no MESMO eip
[census] último: present 340 draws=11 shader=0 ff=11 ui=9 tris=290
frame_0200.png / frame_0340.png = 1cfe5fedfdc973ec464a528e0207898d  (inalterado)
```

O congelamento mudou de lugar e de natureza — **não há mais fault** (328 no total) e não é mais
no walk de render objects. O novo ponto é

```
101bf…  (nada)
10041c99: eax = [ecx+4] ; esi = [eax+4] ; edi = eax
10041ca5: loop: push [esp+0xc] ; push esi+0xc ; call [0x1046bca0]   ; ?? operator<(const std::string&, const std::string&)
10041cb3: pop ecx ; pop ecx ; test al,al
          se al: esi = [esi+8]  senão { edi = esi ; esi = [esi] }
10041cc2: cmp BYTE [esi+0x39],0 ; je loop
```

`0x1046bca0` foi resolvido na IAT do RendDX9: **`MSVCP90.dll ??
$?MDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@…@0@0@Z`** =
`std::operator<(const std::string&, const std::string&)`. Ou seja: descida de
**`std::map<std::string, …>`** (lower_bound/find) que nunca encontra o nó-sentinela:
`byte[esi+0x39]` nunca fica ≠0, `[esi]`/`[esi+8]` reciclam e o laço fica preso sem fault nenhum.

Contexto do ponto: com o fix o carregamento foi **muito** além — 2 845 objetos `.con` abertos,
terminando em `Sound/AudioTweak.con` — e o stall acontece dentro do carregamento síncrono
(pilha guest: `sub_00840f34 → sub_00c5ef74 → sub_0084165c → sub_0085a230 → sub_00859255 →
sub_00c5effb → sub_00804abf → sub_00411492`), não no tick de render.

Isso é um **segundo defeito, de outro subsistema** (mapa nome→recurso da carga), e é o que um
card seguinte precisa fechar. Registrado como card filho `t_…` (ver comentário do card).

---

## 4. Instrumento entregue (herdar, não reescrever)

`/tmp/bfh-walk8` — `pool_rdxwrap.c` com:

| knob | o que faz |
|---|---|
| `RDXWALK=<n>` | detalhe por chamada nas <n> primeiras + em toda chamada com estado inválido (máx 200): `R`, `vt`, `&iter`, `iter`, `cont` **validado** (`cont_ok`: triple first/last/cap plausível), `edi` do chamador com o seu próprio `first/last`, `bound` da caminhada em curso, `esp/ebp`. Imprime `exit #n iter=… adv=… FIM|continua` **depois** do corpo — é isso que mostra se o walk fecha. |
| `RDXSUMMARY=1` | uma linha a cada 2000 chamadas com os contadores. |
| `RDXFIXREG=1` | **o fix**: restaura `edi/esi/ebx` ao valor de entrada (ABI do callee). |
| `RDXGUARD=1` | shim de truncar a lista — **pior**, medido; só como contra-exemplo. |
| `RDXPROBE/RDXKILL/RDXZEROFLAG` | herdados do card t_09a57850, intactos. |

Armadilha registrada: ler `cont` de `[R+4]+0x34c+0x38` **sem validar** produz "containers" falsos
a partir do momento em que `R` é lixo (a primeira versão desta sonda reportou cont=0x2e74639d e
"mutações" inexistentes). Use `cont_ok()`.

Armadilha de convivência: outros cards rodam `pkill -9 -x exe` **antes** de pegar
`/tmp/bfh_run.lock`, e `main.c:bfh_big_stack` re-executa com `execv("/proc/self/exe")` — o que faz
`comm` virar literalmente `exe` e a rodada ser morta no meio. Rodar com `ulimit -s unlimited` +
`BFH_BIGSTACK=1` mantém `comm=bfh-walk8` e a rodada sobrevive (ver `R_D624F20F_pair.sh`).

---

## 5. Arquivos

| arquivo | conteúdo |
|---|---|
| `RDX_EXCERTOS.txt` | RDE: `regfix`, 16 `call`/`exit` com `FIM` em #15, 328 faults, último `.con`, eip novo |
| `RDX_EXCERTOS_semfix.txt` | RDC: 16 chamadas úteis + `call #16` com elemento lixo + headers de chunk + 217 000 faults |
| `RDX_EXCERTOS_guard.txt` | RDD: o shim que piora (768 000 faults) |
| `RDX_EXCERTOS_repro.txt` | RDA: repro crua (275 000 faults, `present 351`) |
| `pool_rdxwrap.c` | a sonda/fix (fonte) |
| `R_D624F20F_pair.sh` | script de rodada (servidor + cliente + lock + isolamento de `comm`) |
| `FROZEN_frame0340_RDE.png` | a tela ainda congelada depois do fix (md5 `1cfe5fed…`) |
