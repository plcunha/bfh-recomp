# R73 — o dialeto do pump medido: tipo 5 (sem resposta, por desenho), tipo 7 → tipo 8 (par no fio) e tipo 15 (dado sequenciado)

Card `t_54f5d2d9`. Binário de trabalho **`/tmp/bfh-crt` md5 `09a788a6c8ede64444a66f0f59bb9a90`**
(594 503 928 B) = o do R72 (`a2af27b8…`) + **uma** correção de HLE descrita no §5 (32 bytes).
Backup do binário anterior do R72: `/tmp/bfh-crt.r73`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido nas duas rodadas
de baseline, §6).

Desmonte: `bfheroes.exe` de `/root/bfh-work/poc/game` (PE i386, `.text` `0x401000..0xd1e9af`),
sweep linear com `objdump -d -M intel` + extrator `xdis.py`; as faixas citadas estão em
`R73_desmonte.txt`.

---

## 1. O parser, do header comum aos quatro handlers

O `NetClient::step` (`0x82c55c`) roda o demux `0x829bd6` (objeto `nc+0x120`) sobre o datagrama de
`[nc+0xd4]`, reseta o **leitor de bits** (`nc+0xfc`) com `0x81408c(leitor, buf, len)`, marca
`leitor+0x38 = 1` e lê o header comum com `0x8492e9`:

```
0x8492e9: readBits(4) -> *out  (tipo)      ; 0x58ece1(leitor, n) = readBits(n), LSB-first
          readBits(8) -> edx    (hdr)
          se leitor+0x20 (flag de overflow) != 0 -> limpa e devolve 0
          devolve 1 -> o switch em 0x82c71a usa o out-param (o tipo)
```

> Correção do card/R72: o tipo **não** vem de `[nc+0xc0]`. `[nc+0xc0..0xcf]` é o **descritor de
> evento** que os handlers publicam — `{+0 len, +4 offset, +8 seq, +c code}` — e enfileiram em
> `[adapter+0x3c]` via `0x84845f` → `0x84f116`, que copia 0x18 B por entrada (com `0x8ae82a`
> copiando `len` bytes de payload de `src+0x14`).

| primitiva | o que faz |
|---|---|
| `0x58ece1(leitor, n)` | `readBits(n)` → `0x8139bb` (LSB-first, o mesmo do writer `0x813f05`) |
| `0x59da6e(leitor, std::string*)` | `readBits(16)` = tamanho, depois `tam*8` bits = chars (MSVC `std::string`, SSO 16 B) |
| `0x84931f(leitor, &a, &b, &c)` | `readBits(6)`, `readBits(6)`, `readBits(32)`; limpa o overflow e devolve 1 |
| `0x84924a(writer, tipo, byte)` | grava 4 bits tipo + 8 bits byte |
| `0x849290(writer, a, b, c)` | grava 6+6+32 (`a&0x3f`, `b&0x3f`, `c`) |

```
0x82c721  tipo 5  -> 0x82c1e2   code = readBits(32); readString(nc+0x134);
                                0x82b4e9(nc, code); 0x82b4e9(nc, 13); return 13
0x82c72a  tipo 7  -> 0x82b9e3   0x84931f(&ack6,&seq6,&bitmap32); flag=readBits(1); nonce=readBits(32);
                                se flag: 0x82b47a(nc, ack6)        ; contabiliza o NOSSO pacote
                                0x848c05(adapter, seq6, bitmap32)  ; contabiliza o pacote DELE
                                0x82b170(nc, nonce)                ; >>> MANDA TIPO 8 (echo) <<<
                                se o envio falhar: 0x82b4e9(nc, 6)
                                se flag == 0: [vtable+0x1c](nc, 13)
                                return 0
0x82c72e  tipo 8  -> 0x82c354   0x84931f(...); flag=readBits(1); echo=readBits(32); ts=readBits(32);
                                se flag: 0x82b47a(nc, ack6)
                                0x848c05(adapter, seq6, bitmap32)
                                0x826e42(adapter, now-echo)          ; RTT (min/max/soma em adapter+0x8c/0x98/0x90)
                                se [nc+0x10]: 0x82c21d(nc, &adapter+0x88, ts, now)  ; relógio
                                se flag == 0: [vtable+0x1c](nc, 13)
                                return 0                              (não manda nada)
0x82c783  tipo 15 -> 0x82baa1   [adapter+0x60]++; 0x84931f(&seq6,&ack6,&bitmap32);
                                delta = (seq6 - [adapter+0x4c]) & 0x3f;
                                delta==0 ou >0x1f -> [nc+0xc0]=0; return 11
                                0x848c05(adapter, ack6, bitmap32);
                                fila cheia -> [nc+0xc0]=0; [nc+0xcc]=14; return 14
                                senão: [nc+0xc0]=len, [nc+0xc4]=bits consumidos/8 (=7: offset do payload),
                                       [nc+0xc8]=seq6, [nc+0xcc]=0, [adapter+0x4c]=seq6,
                                       [adapter+0x64]++, [adapter+0x6c]+=len,
                                       0x826ea7(adapter, delta) ; janela de ack ([adapter+0xe8]<<=delta | 1)
                                       enfileira o evento e ZERA [nc+0xc0]; return 0
```

Emissores do lado cliente: `0x82b363` (tipo 4 = 4+8 **sid**), `0x82b3db(nc, valor32)` (tipo 5 =
4+8+32, sem string; `0x82b7eb` manda 3×), `0x848368` (tipo 7 = 4+8, 6+6+32, 1 flag, 32 `agora`,
chamado de `0x82b221` no timeout do step), `0x8483da` (tipo 8 = o mesmo + 32 echo + 32 `agora`),
`0x848716`/`0x8487d3` (fila do tipo 15 — dado confiável montado pelo jogo).

---

## 2. Tabela bit→campo — o que foi MEDIDO no fio

Datagramas montados por `R73_build.py` a partir do desmonte e injetados por `R73_server.py`, que
**só responde ao tipo 1** (accept) — nenhum eco genérico, então todo byte que volta é atribuível.
Decodificação conferida com `R73_decode.py`.

### tipo 5 — servidor→cliente (sessão `R73_t5_*`)

| bits (LSB-first) | n | campo | valor do teste |
|---|---|---|---|
| 0..3 | 4 | tipo | `0x5` |
| 4..11 | 8 | hdr | `0x1` |
| 12..43 | 32 | code | `0x2a` |
| 44..59 | 16 | strlen | `6` |
| 60..107 | 48 | texto | `"R73-T5"` |

```
request :  15 a0 02 00 00 60 00 20 75 33 d3 42 55 03      (14 B)
resposta:  NENHUMA — o handler não tem caminho de envio; o pcap mostra só o request
```

### tipo 7 → tipo 8 (mesma sessão, 12 s depois do tipo 5)

| bits | n | request (tipo 7) | valor |
|---|---|---|---|
| 0..3 | 4 | tipo | `0x7` |
| 4..11 | 8 | hdr | `0x1` |
| 12..17 | 6 | ack6 (nosso pacote confirmado) | `1` |
| 18..23 | 6 | seq6 (sequência dele) | `0` |
| 24..55 | 32 | bitmap32 | `0` |
| 56 | 1 | ack_valid | `1` |
| 57..88 | 32 | nonce | `0x55667788` |

```
request : 17 10 00 00 00 00 00 11 ef cc aa 00                 (12 B)
response: a8 f5 07 00 00 00 00 10 ef cc aa 00 00 00 00 dc     (16 B)   <<< o cliente respondeu
```

| bits | n | response (tipo 8) | valor medido |
|---|---|---|---|
| 0..3 | 4 | tipo | `0x8` |
| 4..11 | 8 | sid | `0x5a` (o do accept) |
| 12..17 | 6 | ack6 = `[adapter+0x54] & 0x3f` | `0x3f` (`[adapter+0x54] = -1`: o cliente nunca mandou dado confiável) |
| 18..23 | 6 | seq6 = `[adapter+0x4c]` | `1` — nesta sessão o `ack6=1` do request já escreve esse campo (`0x82b47a`); ver §4 para o outro caminho |
| 24..55 | 32 | bitmap32 = `[adapter+0xe8]` | `0` nesta sessão (sem tipo 15) / `1` na sessão com tipo 15 |
| 56 | 1 | flag = `[adapter+0x54] != -1` | `0` |
| 57..88 | 32 | **echo do nonce** | `0x55667788` — volta igual ao que foi enviado |
| 89..120 | 32 | relógio do cliente | `0` nesta rodada |

### tipo 15 — servidor→cliente (sessão `R73_t15_*`)

| bits | n | campo | valor |
|---|---|---|---|
| 0..3 | 4 | tipo | `0xf` |
| 4..11 | 8 | hdr | `0x1` |
| 12..17 | 6 | seq6 | `1` |
| 18..23 | 6 | ack6 | `0` |
| 24..55 | 32 | bitmap32 | `0` |
| 56.. | — | payload, byte-alinhado em **56/8 = byte 7** | `"R73-T15"` |

```
request : 1f 10 00 00 00 00 00 52 37 33 2d 54 31 35            (14 B)
resposta: NENHUMA (o handler não tem caminho de envio)
```

### tipo 8 e tipo 3 (desmonte; o tipo 8 foi medido como *resposta* do cliente)

- tipo 8: `4+8+6+6+32+1+32 echo+32 ts` — é exatamente o datagrama que o cliente emite como resposta
  ao tipo 7 (acima, decodificado bit a bit). Receber tipo 8 é o par do keepalive que ele emite em
  `0x82b221`; sem `flag=1` o handler chama `[vt+0x1c](nc,13)`.
- tipo 3 (disconnect): `readBits(32) + readBits(1) [+ readBits(256) = motivo]` em `0x82b2d8`, que
  **não está no switch do pump** e sim no step do connect (`0x82bfa5`, ramo `0x82c1d0`): zera
  `[adapter+0xa0]`, solta o endpoint (`[nc+0xd8]->vt[0](1)`, `[nc+0xd8]=0`) e grava o motivo em
  `nc+0x134`.

---

## 3. O tipo 5 no objeto vivo: **não há validação de corpo**

`R73_t5_state.txt`, 2 s depois do datagrama:

```
NetClient+0x134 : 52 37 33 2d 54 35 00 00 ...  06 00 00 00  0f 00 00 00
                  ^ "R73-T5"                   ^ size 6      ^ cap 0x0f (SSO)
NetClient+0x0c0 : 00 00 00 00 | 00 00 00 00 | 00 00 00 00 | 0d 00 00 00
                  len=0        offset=0       seq=0         code=0x0d (13)
fila do adapter ([adapter+0x3c]): contagem [queue+0] 0 -> 2; slots depois do datagrama:
  slot 0: code=0x00 (resto de evento anterior)
  slot 1: len=0 off=0 seq=0 code=0x2a   payload=0x10b1d400   <<< o campo de 32 bits do request
  slot 2: len=0 off=0 seq=0 code=0x0d   payload=0x10b1d9c0   <<< o status final do handler
  slot 3: code=0x00 (resto)
```

O handler **aceitou** o corpo inteiro: copiou a string de 6 bytes para `nc+0x134`, enfileirou os
32 bits como `code` e depois o 13. Não existe caminho de envio no corpo de `0x82c1e2` — o tipo 5 não
responde **por desenho**. A hipótese do card ("há validação de corpo que não passou") está errada: o
R72 tinha visto o mesmo com corpo zerado (`a5 05 00 00 00 00 00 00` → `code=0`, string vazia, os
mesmos dois eventos).

Assimetria medida: o **emissor** de tipo 5 do cliente (`0x82b3db`) manda 4+8+**32** e nenhuma string;
o **receptor** do cliente (`0x82c1e2`) sempre lê 32 + 16 + `len*8`.

---

## 4. O que o tipo 5 e o tipo 15 faziam com o laço — e o conserto (a parede do R72)

Antes do conserto, depois de um tipo 5 (ou de um tipo 15) o laço do pump morria em silêncio:
registradores 2 s depois (`R73_regs.py`, leitura de `g_cpureg`):

```
cpu#0 eax=00000000 ecx=000005c0 edx=0000000d ebx=8d9311b0 esp=600fefc4 ebp=600feff4
      esi=000005c0 edi=10b849d0 eip=0082c324
```

`esi` deveria ser o NetClient e valia `0x5c0` = 1472, **o comprimento do recv**; `ebx` lixo; `eip`
cravado em `0x82c324` (3 bytes depois de `call [eax+0x38]`, o call do step). O laço interno
`0x82c31d..0x82c32c` repete: `[esi]` com `esi=0x5c0` lê 0 ⇒ `[eax+0x38]=0` ⇒
`dispatch_indirect(0)` para sempre. gdb (`R73_bad.sh`) confirmou: 5 amostras de
`DIND-BAD addr=00000000` com pilha `dispatch_indirect ← sub_0082c2b9 ← dispatch_indirect ←
guest_thread_main`, e o breakpoint em `sub_0082c55c` nunca dispara (o step não é mais chamado).

Causa: a ponte do runtime **substitui** `0x787a10` (vt+0x10, o recv do pump) por um hook e, quando
entrega datagrama, não chama o original — mas a função substituída termina em `ret 8`. Sem o pop do
endereço de retorno + 8 bytes de argumento, a pilha do chamador fica 8 bytes baixa e o epílogo do
step restaura registradores do lugar errado. O caminho comum ao tipo 5 e ao tipo 15 (e ausente no
tipo 7) é justamente o que **entrega dado ao jogo**: os dois publicam evento, o tipo 7 só responde.

Conserto (em `win32_ext.c`, dentro do hook que já é gated por `NCDBG`/`NCSEND` — baseline não passa
por ele):

```c
static void nc_ret8(CPU *c){ POP32(c->eip); c->esp += 8u; }   /* o `ret 8` de 0x787a10 */
...
            c->eax = m;
            nc_ret8(c);      /* só no hook do vt+0x10, que NÃO chama o original */
            return;
```

Armadilha medida: emular o `ret 8` **também** no hook do vt+0xc (`nc_recv_hook`) trava o connect —
ali o original é chamado primeiro e já faz o pop, então o pop duplo desalinha a pilha
(`[thread] start` nunca aparece e o `NetClient::connect` não retorna). Binário do erro:
`6af81b6d…`; binário final: `09a788a6…`.

Prova do conserto (sessão `R73_session_*`, um único cliente): tipo 5 em +10 s, tipo 15 em +20 s,
tipo 7 em +32 s → **o cliente respondeu o tipo 8** em +46.9 s, e depois de cada um dos três o pump
continuou vivo (`eip=0x66d7bf`, bloqueado no `Wait` de 3 s do laço):

```
17:12:00  cliente > servidor  78 B   (connect)
17:12:00  servidor > cliente   7 B   (accept)
17:12:00  cliente > servidor   2 B   (tipo 4)
17:12:10  servidor > cliente  14 B   (tipo 5  — sem resposta)
17:12:20  servidor > cliente  14 B   (tipo 15 — sem resposta)
17:12:32  servidor > cliente  12 B   (tipo 7)
17:12:34  cliente > servidor  16 B   (tipo 8)   a8 f5 07 01 00 00 00 10 ef cc aa 00 00 00 00 dc
```

O que amarra os três tipos no mesmo estado é o **bitmap**: `bitmap32 = 1` quando o tipo 15 desta
sessão (seq 1) foi processado — o handler grava `[adapter+0x4c]=seq6` e faz
`[adapter+0xe8] = [0xe8]*2 | 1` (`0x826ea7`), e o tipo 8 reporta `[adapter+0xe8]`. Na sessão
`R73_t5_*` (tipo 5 + tipo 7, **sem** tipo 15) o mesmo campo vem `0`. (`seq6` sozinho não serve de
prova nessa comparação: o `ack6=1` do request de tipo 7 também escreve `[adapter+0x4c]` via
`0x82b47a`.)

---

## 5. Efeito no estado do NetClient (medido campo por campo)

| campo | antes | tipo 5 | tipo 7 (resposta) | tipo 15 |
|---|---|---|---|---|
| `[nc+0x00]` vtable | `0x00e6c434` | igual | igual | igual |
| `vt+0x38` (step) | `0x0082c55c` | igual (`5c c5 82 00`) | igual | igual |
| `[nc+0x104]` sessão | `1` | `1` | `1` | `1` |
| `[nc+0x110]` flag de saída | `0` | `0` (pump vivo) | thread termina depois de responder | `0` (pump vivo) |
| sid no fio | `0x5a` | — | `0x5a` | — |
| `[nc+0xc0..0xcc]` | 0 | `{0,0,0,13}` | — | `{0,7,1,0}` |
| `[nc+0x134]` string | vazia | `"R73-T5"` size 6 | — | — |
| `[adapter+0x3c]` fila | 0 eventos | +2 (`0x2a`, `0xd`) | — | +1 (`{14,7,1,0}`) |
| `[adapter+0x4c]` seq dele | `0` | `0` | `1` (escrito pelo `ack6=1` do request) | `1` |
| `[adapter+0x50]` último recebido | `0` | `0` | `0` | `0` |
| `[adapter+0x54]` último enviado | `-1` | `-1` | `-1` | `-1` |
| `[adapter+0x60]` | `0` | `0` | `0` | `1` |
| `[adapter+0x64]` pacotes confiáveis | `0` | `0` | `0` | `1` |
| `[adapter+0x6c]` bytes confiáveis | `0` | `0` | `0` | `14` |
| `[adapter+0x70]` / `[adapter+0xe8]` janela | `0` / `0` | `0` / `0` | `1` / `0` (só `0x82b47a`) | `0` / `1` (só `0x826ea7`) |
| `[adapter+0x90]` / `[adapter+0x94]` | `2` / `0x5a` | igual | igual | igual |
| `[adapter+0xa0]` estado | `2` (conectado) | `2` | `2` | `2` |

`[nc+0xa0]` não é escrito por nenhum dos quatro handlers (conferido corpo a corpo no desmonte).

Depois de responder o tipo 8 a thread do pump termina (`[thread] end tid=101 (returned, eax=0)`):
mesma assinatura do accept duplicado do R72, cuja única escrita de 1 em `[nc+0x110]` no `.text` é
`0x82b525` (`0x82b508`, o close do NetClient). Quem pede o close continua não instrumentado.

---

## 6. Baseline (knobs OFF) e regras do board

`BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'`, sem knob,
binário final `09a788a6…`:

| log | exit | `host fault` | `[missing]` | `SettingsManager.` | `vsprintf_s` | `[nc]` | `[ncwait]` |
|---|---|---|---|---|---|---|---|
| `R73_base1.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 |
| `R73_base2.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 |

(com o binário intermediário `6af81b6d…` e com o do R72 `a2af27b8…` os mesmos números.)

- `nice -n 19` em toda rodada; `pkill -9 -x exe` antes e depois.
- Único arquivo de runtime tocado: `win32_ext.c` (o `nc_ret8` do §4, dentro de hook já gated).
  Nada em `/root/bfh-recovery` nem em `/root/bfh-pool/projects/bfh-browser`.
- `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` — inalterado.

---

## 7. Instrumentos deste card

| arquivo | o que faz |
|---|---|
| `R73_build.py` | monta os datagramas a partir do desmonte e imprime a tabela bit→campo |
| `R73_decode.py` | decodifica um datagrama capturado na mesma tabela |
| `R73_server.py` | UDP 18567: aceita o tipo 1 com o accept e injeta uma lista declarada `delay:hex`; não responde mais nada |
| `R73_run.py` | rodada completa: tcpdump + servidor + cliente `NCDBG=1 NCSEND=3` + snapshots da memória guest em tempos fixos |
| `R73_guest.py` | hexdump da memória guest viva (`g_mem + addr`) |
| `R73_regs.py` | registradores de cada thread guest (`g_cpureg`) — foi assim que o ESI perdido apareceu |
| `R73_bad.sh` + `/tmp/r73bad.gdb` | gdb em `dispatch_indirect` com alvo fora do `.text` (nomeia o `addr=0` do laço) |
| `R73_base.sh` | baseline com todos os knobs OFF |
| `R73_desmonte.txt` | desmonte das faixas citadas (`xdis.py`) |

Artefatos: `R73_t5_*` (tipo 5 + tipo 7 na mesma sessão), `R73_t15_*`, `R73_session_*` (5+15+7),
`R73_base1.log`/`R73_base2.log`.

## 8. O que continua aberto

1. **Emissor do tipo 5** (`0x82b3db`, 4+8+32) e o `0x82b7eb` que manda 3× — qual código/estado o
   jogo passa ali não foi instrumentado.
2. **Quem fecha o NetClient** depois da resposta do tipo 8 (`0x82b525` é a escrita do flag).
3. **Transporte de origem** (`0x11fcce0`) continua nulo: o pump só recebe pela ponte do runtime.
4. Tipos 3 e 6..14 servidor→cliente não foram injetados; 6 e 9..14 nem aparecem no switch do pump
   (status 11 = "tipo desconhecido").
