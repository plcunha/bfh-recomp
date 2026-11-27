# R36 — card t_b402c487: EasyWeb core no HLE + sanidade do relógio do guest (e o 1002, medido)

Binário do gate: **`/tmp/bfh-crt`** (564 100 704 B, `built /tmp/bfh-crt`, 22/11 14:08).

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 180 /tmp/bfh-crt ./bfheroes.exe > /tmp/EASY_GATE.log 2>&1
```

| item do gate | resultado |
|---|---|
| (a) `EasyWeb!setLogger` / `createEasyWebCore` fora de UNIMPLEMENTED | **PASS** — 0 linhas `UNIMPLEMENTED EasyWeb`; o core é criado e chamado |
| (b) erro `1002` desaparece | **FALHA** — `[backenderr] code=1002 msg="Failed to get nucleus auth token - magma rejected request"` |
| (c) `NuLogin` no `fesl.log` | **FALHA** — 0 `NuLogin`, 0 conexão com a 18275 |

Estado medido (nada regrediu): `present=3900` em 180 s (21,7 fps), **15 draws/frame** (58 384),
`SIGSEGV`/`[fatal]` **0**, `[missing]` **3** (os três de sempre: 0x949b5c, 0xb00001, 0x40100a),
`UNIMPLEMENTED` **16 → 13** (saíram `EasyWeb!setLogger`, `EasyWeb!createEasyWebCore`, `MSVCR90!_difftime64`).

---

## 1. Muro A — `EasyWeb.dll`: contrato medido no binário, objeto real na memória do guest (PASS)

O que o cliente importa é só isto (objdump -p RendDX9.dll, bloco `DLL Name: EasyWeb.dll`):
`vma 0x46f6b6 -> createEasyWebCore`, `vma 0x46f6aa -> setLogger`. O call site é
`RendDX9 sub_700baaac` (init do wrapper do front end):

```
100baaac: push esi
100baaad: push 0x1042f600      ; &ILogger do próprio wrapper
100baab4: call ds:0x1046ba4c   ; setLogger(ILogger*)
100baaba: pop  ecx
100baabb: call ds:0x1046ba48   ; createEasyWebCore()   -- SEM argumentos
100baac1: mov  [esi+8],eax     ; o wrapper guarda o core
100baac6: setne al             ; sucesso == core != 0
```

Do `.text` da `EasyWeb.dll` (não inventado):

* **`setLogger`** (RVA 0x84fdf0) = `mov eax,[esp+4]; mov ds:0x10a4c480,eax; ret` — só guarda o ponteiro.
* **`createEasyWebCore`** (RVA 0x854e40) = `push 0x34; call operator new; if(!p) return 0; ctor(p); return p`
  — objeto de **0x34 bytes**, ctor em RVA 0x853b50 instalando a vtable **RVA 0xa22b94**.

**Vtable medida** (8 entradas; o dword seguinte é o literal `"en-US"` que o ctor passa ao WebKit, então a
vtable acaba mesmo em +0x1c). Os contagens de argumento são o `ret N` de cada epílogo:

| slot | RVA | args | `ret` |
|---|---|---|---|
| +0x00 | 0x10010220 | 1 | `ret 4` (dtor escalar) |
| +0x04 | 0x108553d0 | 0 | `ret` (tail-jmp p/ 0x10854f50, `ret`) |
| +0x08 | 0x10854e60 | 3 | `ret 0xc` — **é a que o front end chama** (`core->[+8](a,b,c)`) |
| +0x0c | 0x10854780 | 0 | `ret` |
| +0x10 | 0x10854870 | 2 | `ret 8` |
| +0x14 | 0x10854980 | 2 | `ret 8` |
| +0x18 | 0x100014a0 | 1 | `ret 4` (segundo dtor) |
| +0x1c | 0x10010240 | 0 | `ret` |

Implementação (`bfh-runtime/bfh_easyweb.c`): `setLogger` guarda o ponteiro; `createEasyWebCore` aloca
0x34 bytes no heap do guest e devolve um objeto cuja **vtable vive na memória do guest** com slots
`0xF1000000+slot`; `dispatch.c` roteia essa faixa para `easyweb_vcall` (mesma ponte do `IMP_MAGIC` dos
IATs, uma faixa acima). O `mov eax,[ecx]; call [eax+8]` do guest acha corpo de verdade.

**Modelo, honesto:** o original é WebKit (strings internas da DLL: "Destroying Web Thread", "Releasing
WebKit Client", "Binding ScriptObject"). Não há browser aqui: os métodos respondem com o contrato certo e
o desfecho honesto — nenhuma página foi carregada. Log do gate:

```
[easyweb] setLogger(0x7042f600) -> stored (vtable 0x7035b208, sink 0x700bb504) [from 0x700baaba]
[easyweb] createEasyWebCore() -> 0x104157a0 (vtable 0x10415770, 8 slots, no WebKit behind it) [from 0x700baac1]
[easyweb] core[+0x04] call(this=0x104157a0) -> 0
```

O front end **passa a usar o core** (o slot +0x04, 0 args, é pollado a cada frame; era ele que abortava
antes). **A URL nunca é pedida**: nenhuma chamada ao slot +0x08 (o "load") aparece no run inteiro — o
front end para antes de pedir página. Ou seja: o EasyWeb não é o que trava o login.

## 2. Muro B — o relógio: uma base só, e a incoerência que existia (PASS nos APIs, residual no parse)

O que estava errado, medido no código:

1. **`GetSystemTimeAsFileTime`** (caminho do exe, `win32_ext.c`) era um contador privado que começava em
   `130000000000000000` (= **2012-12-15**) e andava **10 ms por CHAMADA**. `time()/_time64`,
   `GetTickCount` e `QueryPerformanceCounter` já respondiam tempo real do host: o guest via **dois
   relógios com ~14 anos de diferença**. Agora responde UTC real (mesma fonte que os módulos liftados).
2. **`GetLocalTime`/`GetSystemTime`** devolviam um `2026-08-24 12:00` **hardcoded** (com wday/ms zerados).
   Agora vêm do relógio real.
3. **`_time64` não escrevia `EDX`** — e `__time64_t` é 64 bits mesmo em build 32 bits. Todo chamador que
   guarda o par (`mov [ebp-8],eax; mov [ebp-4],edx`) recebia um valor cujo **meio alto era lixo**
   (medido: 0x13146E7D, um ponteiro de heap). Consequência em cadeia, medida: `_gmtime64` rejeita o
   valor, o `tm` fica zerado, e o cliente imprime `JAN-01-1900` com `Time Difference (Seconds)` de
   **-56 anos**.
4. **`_difftime64`** era UNIMPLEMENTADO (voltava com `ST(0)` intacto). Implementado: `1795374411 -
   1795363611 = 10800 s` — exatamente o offset UTC-3 do host, que é o valor correto para essa conta.

Como os valores agora são coerentes (medidos no run, `CLOCKLOG=1`):

```
[clock] GetSystemTimeAsFileTime -> 01dd7a9b6f812b4a = 2026-11-22 16:06:30 UTC
[clock] _time64 -> 1795363590 (edx=00000000)
[clock] _difftime64(1795374411, 1795363611) -> 10800 s
FESL Hello: curTime=Nov-22-2026          <- o que o servidor disse
```

**Residual medido (não é mais o relógio):** o cliente ainda imprime

```
Current Time: Nov-22-2026
Adjusted Local Time (Local Timezone): OCT-31-1970 21:00:00 UTC
Adjusted Local Time (Server Timezone, UTC): NOV-01-1970 00:00:00 UTC
Time Difference (Seconds): -1769102058
```

O `1970-11-01` é a **conversão da string `curTime`**, não o relógio: mês aplicado (Nov=11) e
dia/ano deixados no default de `gmtime(0)` (1970-01-01) — assinatura de um parse que só preenche o mês.
Os APIs de relógio que o card pediu para conferir estão coerentes entre si e com o `curTime` do FESL.

## 3. O `1002`: medido, e **não é EasyWeb nem o relógio**

Cadeia completa, com instrumentação (wrappers `objcopy` em `build_f3d.sh`, `MAGMADBG=1` liga os prints):

```
[hle] backenderr hook -> sub_004b398b(this, code, msg)   (exe 0x4b398b: grava code em this+0x10, msg em this+0x20)
[backenderr] code=1002 (0x3ea) msg="Failed to get nucleus auth token - magma rejected request"
```

* `1002` = `"Backend Error #%d"` em **EABackend.cpp**; as duas únicas fontes do código são
  `"magma->requestNewNucleusToken() did not fire"` e `"Failed to get nucleus auth token - "`.
* O motivo (`"magma rejected request"`, exe 0xd56518) só existe **num** lugar: `sub_004b742f`, logo
  depois de `sub_00689ea5` (o `MagmaNewNucleusTokenResult`) e do teste `[obj+8] != 0`.
* Códigos que esse parser grava (medidos no `sub_0068809c`, o parse TiXml do corpo):
  `0x1770` sem documento, **`0x1771` TiXml falhou**, **`0x1773` sem `<success>`**, `0x1774` raiz sem
  texto, e `0x3f2` token vazio.
* A resposta do Magma (PoC em `magma_https.py`) **chega intacta**: o buffer do `WinHttpReadData` tem os
  104 bytes exatos do corpo (`[magma] read buffer ... = "<?xml version=...<success><token ...>"`).

Duas falhas reais, medidas:

1. **A declaração XML derruba o TiXml do cliente**: com `<?xml version="1.0" encoding="UTF-8"?>\n` o
   parse devolve `code=0x1771`; **sem a declaração** o parse passa (`code=0`, `[tixml] result != 0`).
   Todos os XMLs do próprio jogo que esse TiXml parseia **não têm declaração** (medido: `<mod>`, `<map>`,
   `<vectors>`, `<weapons>`). Fix de servidor aplicado: `XML_HEAD = ""` no `magma_https.py`.
2. **A checagem "raiz == success" falha mesmo com o parse OK** (`code=0x1773`, token com len=0).
   Instrumentando a cópia do nome da raiz (`sub_0066758c` → `wrapper+4`), o valor que o TiXml do cliente
   produz **carrega o `>`**: `"mod>"`, `"map>"` (len 4, cap 15, bytes `6d 6f 64 3e`). Com esse `>` extra,
   `strcmp(valor, "success")` (0x85945a + literal 0xde0944) **nunca** casa → 0x1773 → "rejected" →
   1002. Para o documento do Magma a cópia do nome da raiz nem chega a rodar, mas o sintoma é o mesmo
   código 0x1773.

## 4. O que fica aberto (próximo dado que decide)

O `1002` está **nomeado e localizado** num contrato do lado Magma/TiXml, com instrumentação pronta:

* `MAGMADBG=1` imprime: `[tixml] Parse(...)`, `[tixml] result -> ...`, `[magma] parse -> code=...`,
  `[magma] token len=... code=...`, e `[tixml] rootname(wrapper, root) len/cap/"texto"` + hexdump.
* `/tmp/magma_token_body.xml`, se existir, **substitui o corpo do authToken** (hook no
  `magma_https.py`, lido a cada request) — dá para varrer formas de corpo sem reiniciar nada.
* Pista principal: o **valor de nó do TiXml do cliente inclui o `>` final** (`"map>"`). Isso é código
  guest do próprio exe rodando no emulador; se for o nosso HLE de string/CRT perdendo o teste de `'>'`
  em `ReadName`, o conserto resolve *todas* as comparações de nome de raiz do cliente de uma vez (e
  provavelmente explica também o parse do `curTime`, que só aplica o mês).
* Verificar com um XML de teste que tenha declaração: se o TiXml (guest) do cliente aceitar a declaração
  fora do nosso runtime, o problema é nosso; se recusar, o contrato do servidor é sem declaração.

Knobs desta rodada: `MAGMADBG=1` (prints do caminho Magma/TiXml), `CLOCKLOG=1` (todo valor de relógio
lido pelo guest), `VSFMT=1|2` (formato + call site + backtrace de cada `vsprintf_s`), `NEXTBYTES=1`
(bytes depois do corpo HTTP), `EWLOG=1` (todo método do core), `EWLOAD=<n>` (retorno do "load").

---

## 5. Avanço no contrato (medido depois da primeira versão deste anexo)

O scan de nome do TiXml do cliente (`ReadName`, exe 0x7855b3) só para de verdade em **`\n`/`\r`**:
`IsWhiteSpace` cai em `isspace` (import 0x12b989c) e os testes `'/'`/`'>'` não seguram o nome, então o
valor do nó engole o resto da linha (`"map>"`, e no corpo de uma linha só o documento inteiro). Duas
consequências medidas, com o mesmo binário `/tmp/bfh-crt`:

| corpo do `authToken` | raiz copiada | código do parser |
|---|---|---|
| `<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>` | `"success><token code=..."` (67) | **0x1773** sem `<success>` |
| `<success\n><token\ncode="NEW_TOKEN">POC-TOKEN-0001</token></success\n>` | **`"success"` (7)** | **0x3f2** token vazio |

Ou seja: **a checagem da raiz passa** quando o `>` da tag raiz vem depois de um `\n` (o único terminador
que o scan respeita), e o erro **muda de código** (0x1773 → 0x3f2). O que falta é o mesmo tratamento no
elemento `<token>`/no texto dele: o `FirstChildElement("token")` (exe 0x6671ec) não acha o filho e cai no
elemento vazio estático, então o `std::string` do token fica com len=0.

Próximo passo exato: fazer o `<token>` ser encontrado com o texto não vazio (tentar o `\n` imediatamente
após o nome da tag e/ou o texto em linha própria), validando pelos dois números que já estão impressos:
`[magma] token(this=...) len=.. code=..` tem de sair `len=14 code=0`. Depois disso o `sub_004b742f` vai
para o ramo de sucesso e o `NuLogin` deve sair — a cadeia até lá já está toda mapeada neste anexo.
