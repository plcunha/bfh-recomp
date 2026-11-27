# R69 — QUAL dos `push 4` dispara (medido): o de `0x82c0bc`, por TIMEOUT de retries; o `connect` nunca esteve bloqueado — e o 1º datagrama do cliente na 18567 está capturado

Binário: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `51b3ba22aed58bf5f5ab17debc08c560`**, 594 490 896 B
(R68 era `264a8a6e…`, 594 481 464 B). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` (intacto).
Arquivos tocados no `bfh-runtime`: `win32_ext.c`, `build_f3d.sh` (+ scripts `R69_nc.sh`,
`R69_bridge.sh`, `R69_rx.sh`, `R69_listen.py`).

Baseline canônico (`R69_base_bare.log`, só `BFH_CMDLINE` com `+dedicated 1`, knobs OFF):
**exit 0, 33 `[fatal] host fault` (= R68), 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`,
0 `[forcejoin]`, 0 `[nc]`** — idêntico ao R68 nos contadores.

---

## 0. Resposta curta

**Nenhum bloqueio no `connect`: o adaptador estava ligado, o endereço foi criado e o pacote FOI
montado e entregue.** O `eax=4` vem do `push 4` de **`0x82c0bc`**, e ele dispara por **estouro do
orçamento de retries** (`[NetClient+0xb8]`, que nasce 3 e chega a 0) porque o servidor não responde
— não por `createAddr` nulo (esse é o `push 4` de `0x82c066`) e não por `[adapter+0xa0]==1` na
entrada (medido: **0** na primeira chamada).

E o 1º datagrama do cliente existe, com tamanho e destino certos:
`/tmp/cap.pcap` → 3 × `127.0.0.1:50432 > 127.0.0.1:18567: UDP, length 78`, payload de 78 bytes
(hexdump em §3). Para ele sair do processo foi preciso uma ponte na HLE (`NCSEND=2`), porque o
**envio do próprio engine é inerte** (§4) — medido, com endereço.

---

## 1. Por que `dispatch_patch` em `0x82bfa5` nunca funcionou (e o que resolveu)

`objdump` do exe, `0x82c4db` (NetClient::connect):

```
82c4de  cmpb $0x0,0x10(%ebp)   ; arg3 (a3=1 medido) != 0 -> ramo de retry
82c4ff  e8 a1 fa ff ff         call 0x82bfa5          <<< CHAMADA DIRETA
82c504  mov %eax,%esi
82c506  cmp $0x12,%esi ; 82c509 je 0x82c4e8   <<< REPETE enquanto 18
82c554  mov %esi,%eax ; ret $0x1c            ; connect devolve o que o step devolveu
```

O `call` é **direto**, então o `dispatch_patch(0x82bfa5, fj_conn2)` do R68 não tinha como disparar
(por isso 0 linhas `connectStep` no `R68_probe_join.log`). Conserto: `build_f3d.sh` renomeia
`sub_0082bfa5 -> sub_0082bfa5_lifted` em `shard_0012.o` (mesma técnica dos hooks de
`sub_004b398b`/`sub_004b398b`), e `win32_ext.c` fornece `sub_0082bfa5` como wrapper: assim **todos**
os call-sites (o direto de `0x82c4ff`, o segundo de `0x82c53d` e a fntab) passam pelo log.

## 2. Qual `push 4` dispara — medido, chamada por chamada (`NCDBG=1`)

```
[nc] #1 ENTRADA 0x82bfa5 self=0x10b1b380 addr="127.0.0.1" port=18567 a3=1 a4=0x05feec8c
                a5=0x00001388 a6=0x05feeba8 a7=0x00000001 |
                adapter=0x10b1b500 +0xa0=0 +0xb8=0 +0xb4=0 +0xd8=0x00000000 +0xd4=0x10b849d0
[nc] #1 SAIDA   eax=18 (0x12) adapter=0x10b1b500 +0xa0=1 +0xb8=3 +0xd8=0x10b856b0 createAddr_delta=1
[nc] #2 ENTRADA ... adapter+0xa0=1 +0xb8=3 +0xb4=0 +0xd8=0x10b856b0 createAddr_n=1
...
[nc] #1503 SAIDA eax=18 ... +0xb8=0 +0xb4=1
[nc] #1504 SAIDA eax=4 (0x04) -> push 4 em 0x82c0bc ([+0xb8] <= 0)
                               | adapter=0x10b1b500 +0xa0=0 +0xb8=0 +0xb4=1 +0xd8=0x00000000
```

* **1504** chamadas a `0x82bfa5`, **3** envios, e **1** `createAddr` (só na #1).
* A #1 entra com `adapter=0x10b1b500` (não nulo), `adapter+0xa0=0`, `+0xb8=0`, `+0xd8=0` → segue o
  caminho normal de `0x82bfa5`: `call 0x84896c`, `[adapter+0xa0]=1` (é o **próprio step** quem liga,
  em `0x82bfdf`), monta `"127.0.0.1:18567"`, `createAddr` devolve objeto, `[+0xb8]=3`, `[+0xb4]=1`.
* As #2..#1503 entram com `+0xa0=1` → `je 0x82c096` (caminho de "já iniciado") e poll de `recv`.
* A #1504 entra com `+0xa0=1` e `+0xb8=0` → em `0x82c098` o `jg` não é tomado → cai em
  `0x82c0a0..0x82c0c4`: zera `[adapter+0xa0]`, destrói o endereço (`[+0xd8]=0`) e **`push 4`**.
  O estado final bate exatamente com o bloco de `0x82c0a0` (`+0xa0=0, +0xd8=0`), o que confirma o
  sítio medido.

Quem mexe em `[+0xb8]`: `0x82c07f` grava 3, e `0x82c1b8` (`decl 0xb8(%esi)`) decrementa quando o
tempo decorrido passa de `arg5/3` (`0x82c17d..0x82c191`, arg5=5000 ms). Três estouros → 3 → 0 → `4`.
Os 3 envios medidos (`14:16:46.95`, `48.18`, `49.40`) são o pacote inicial + 2 reenvios, um por
estouro: o `connect` **está fazendo o retry certo**, só não há servidor para responder.

**Premissa do card refutada com medição**: `[adapter+0xa0]==1` NÃO bloqueia o primeiro `connect`
(entra 0); `0x84896c` é chamado em `0x82bfd4` e o **retorno dele é descartado** no próprio código
(`mov 0xbc(%esi),%ecx` logo depois) — quem põe `+0xa0=1` é o `movl $1,0xa0(%eax)` de `0x82bfdf`,
dentro do step. Nada a corrigir na origem: `[NetClient+0xbc]` está ligado e o init do R68 devolvia 0.

## 3. O datagrama (entregável): 78 bytes para `127.0.0.1:18567`

`tcpdump -r /tmp/cap.pcap -nn`:

```
14:16:46.953400 IP 127.0.0.1.50432 > 127.0.0.1.18567: UDP, length 78
14:16:48.186378 IP 127.0.0.1.50432 > 127.0.0.1.18567: UDP, length 78
14:16:49.403802 IP 127.0.0.1.50432 > 127.0.0.1.18567: UDP, length 78
```

Payload (idêntico nos 3, `datagram_1.bin`):

```
0000: 11 20 00 01 00 00 60 18 a5 51 00 00 e9 10 5c dd
0010: bf 00 d6 0a 17 82 63 dd bf a0 03 5c 11 00 f4 da
0020: 0c 20 46 6b 3c 96 20 60 e0 01 70 36 16 82 91 dd
0030: bf 00 d6 0a 17 42 00 00 e9 f0 0f 00 20 00 00 00
0040: 00 00 00 00 00 00 00 00 00 e0 4d 62 50 07
```

De onde ele vem (estático + hook): `0x82c0ec call 0x82b82f` (montador do pacote) → em `0x82b9a7`
lê o bit stream `[NetClient+0x100]` (`[+0x18]`=bits, `[+0]`=buffer, `0x82b9c9` converte para bytes,
`(bits+7)/8` = 78) → `0x82b9cb call *0x8(addrObj)` = **o envio**. O bit stream recebe
`movl $0x1002,-0x54` + campos de `[NetClient+0xa8]`, `ebp+8`, `ebp-0x58`, dois blocos de 0x100 bits
(`0x813f05` = bit writer) — é por aí que a próxima rodada decodifica a mensagem.

Observação honesta para o próximo card: nos 3 reenvios os **primeiros 0x21 bytes são estáveis** e o
resto varia, com `dd bf` (padrão de ponteiro de pilha) repetido — ou seja, o writer emite também
lixo de pilha no fim do pacote; o comprimento (78) vem do contador de bits, não de um payload
fechado. Isso é uma pista concreta de que a mensagem de `connect` do cliente é curta e o resto é
resíduo.

## 4. Por que o envio do engine é INERTE (e a ponte `NCSEND=2`)

Vtable do objeto de endereço (medida em `createAddr`, `this=0x10b856b0`):

```
vt=0x00e36c7c  [00]=0x00787a34 [04]=0x007876f4 [08]=0x007877d1 [0c]=0x00787a22
               [10]=0x00787a10 [14]=0x00787a06 [18]=0x00787719 [1c]=0x007879b2 ...
```

`vt+0x8 = 0x7877d1` é o envio:

```
7877d8  call 0x787765            ; == 0 -> NAO envia nada (e ainda assim retorna 1)
7877e3  cmpl $0x4af,0xc(%ebp)    ; len > 0x4af -> nao envia
7877f0  call *0x44(vt)           ; "conectado?"
787814  call *0x28(vt)           ; envio pelo peer
787829  mov $1,%al               ; retorno 1 SEMPRE
```

e `0x787765` = `call 0x7875dc; call 0x8b0ef5; mov (%eax),%edx; call *0x34(vt)`, com
`0x8b0ef5 = mov 0x11fcce0,%eax`. **Medido no hook: `singleton[0x11fcce0]=0x00000000`** — não existe
transporte de cliente. Resultado: `SEND -> eax=1` (o engine acha que enviou) e **0 linhas `[net]`,
pcap vazio** (a rodada do `NCSEND=1`, `/tmp/R69_bridge.log` mostra isso literalmente).

Conserto de diagnóstico (knob, off por padrão): a HLE faz o datagrama sair de verdade por um
`socket(AF_INET,SOCK_DGRAM)` próprio — `NCSEND=2` só envia, `NCSEND=3` também devolve o que chega
para o `recv` do jogo. Log:

```
[nc] SEND target=0x007877d1 this=0x10b856b0 vt=0x00e36c7c buf=0x10b85080 len=78
     singleton[0x11fcce0]=0x00000000
[nc] SEND -> eax=0x00000001
[nc] bridge socket fd=8 local=0.0.0.0:50432 -> 127.0.0.1:18567
[nc] BRIDGE sendto(127.0.0.1:18567, 78 bytes) -> ok
```

E o listener em Python recebeu (não é eco do tcpdump, é o datagrama chegando):

```
RX #1 from 127.0.0.1:50432 len=78
  0000: 11 20 00 01 00 00 60 18 a5 51 00 00 e9 10 5c dd
  ...
```

### 4.1 O `recv` do jogo aceita bytes (medido com `NCSEND=3` + servidor que ecoa)

```
[nc] RX from 127.0.0.1:18567 78 bytes (entregues 78 ao jogo)     (3×)
```

O caminho de `0x82c126` (processa pacote recebido) **roda**, mas o `connect` continua devolvendo 4:
um eco do próprio pacote do cliente não é uma resposta válida do protocolo. Ou seja, o lado de
entrega está pronto — o que falta é **traduzir o payload** (próximo card).

## 5. Como reproduzir

```
# 1) só medir o step (hexdump do que o cliente manda, sem ponte)
cd /root/bfh-work/poc/game && pkill -9 -x exe; sleep 1
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 NCDBG=1 NCSEND=1 nice -n 19 timeout 40 /tmp/bfh-crt ./bfheroes.exe > /tmp/X.log 2>&1
grep -E '\[nc\] (#1 |SEND|SAIDA)' /tmp/X.log | head

# 2) capturar o datagrama de verdade (pcap + listener)
/root/bfh-work/bfh-runtime/R69_bridge.sh          # -> /tmp/cap.pcap

# 3) exercitar o recv do jogo com resposta
/root/bfh-work/bfh-runtime/R69_rx.sh             # -> /tmp/cap_rx.pcap
```

## 6. Knobs (todos OFF por padrão)

| knob | efeito |
|---|---|
| `NCDBG=1` | log por chamada de `0x82bfa5` (entrada/saída, caminho, `+0xb8`, `+0xa0`, vtable) |
| `NCSEND=1` | hook de `vt+8`/`vt+0xc` do objeto de endereço + hexdump do datagrama |
| `NCSEND=2` | idem + **ponte**: envia o datagrama por socket UDP real para `ip:port` do connect |
| `NCSEND=3` | idem + entrega ao `recv` do jogo o que chegar nesse socket |
| `FORCEJOIN*` | do R68, sem mudança |

## 7. O que NÃO foi feito / próximo degrau, com endereço

1. **Decodificar o bit stream** de `0x82b82f` (`[NetClient+0x100]`, magic `0x1002`, campos
   `[NetClient+0xa8]`/`ebp+8`/`ebp-0x58` + 2 × 0x100 bits) e responder no `np_deliver`/`NCSEND=3`
   com a mensagem que o cliente aceita em `0x82c126`.
2. **Enviar de dentro do engine** em vez da ponte: materializar o transporte que `0x11fcce0` deveria
   apontar (é o objeto que `0x7875dc`/`0x8b0ef5` procuram) — é o conserto "na origem" do lado
   cliente, análogo ao `NETLISTEN` do lado servidor.
3. Depois disso, `Levels/seaside_skirmish/client.zip`.
