# R79 — a interface `Net` no HLE: `vt[9]` implementado, datagrama de 78 B NA WIRE pelo `NetSocket` do guest; a completion foi mapeada de ponta a ponta

Card `t_0f3b22de`. Binário **`/tmp/bfh-crt` md5 `8484158df4a6d5bb50465e04c9ce7332`**
(R78 `a8923a3d…` + o knob `NETOPIMPL`; OFF por padrão). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto**. Baseline com todos os knobs OFF
(`/tmp/R79_base2.log`): exit 0, **32** `host fault`, 0 `[missing]`, 35 `SettingsManager.`,
367 `vsprintf_s`, 0 `[nc]` — igual ao R74/R78. Linkholes: 99 símbolos indefinidos, o
**mesmo** conjunto do binário do R78 (`diff` de `linkholes.sh` vazio, só o nome do arquivo muda).

> **Resultado em uma linha:** o op do runner agora tem corpo — `NETOPIMPL=3` serializa o
> stream do job (`tag` + `flags` + o texto key-values) e manda os **78 B** pelo **`NetSocket`
> do próprio jogo** (`0x831423` ctor → `0x83192d` open+destino → `0x8316c1` sendto), que cai no
> `sendto` (#20) do WS2_32 que a HLE já implementa: **pcap com o datagrama e `RX #1 len=78` no
> servidor, sem `NCSEND`**. A completion foi mapeada até o consumidor (`0x9fbbac` → fila →
> `0x8f94b0`): entregar um registro no formato de mensagem faz o jogo processá-lo (ele escreve
> `[conexão+0x208]=4`), mas o **estado não sai de 1** — e o motivo, com endereço, é a
> **metade de recepção da camada de plataforma**: o objeto de mensagem `{tag, flags, char* texto}`
> e o objeto de *resultado* assíncrono (`[res+0x20] == 'queu'`) que `0x8e9461` espera.

---

## 1. O que foi implementado (`win32_ext.c`, knob `NETOPIMPL`, OFF por padrão)

`dispatch_patch(0x8b10ad, netop_vt9)` — `0x8b10ad` **só aparece no slot 9 da vtable
`0xe8abc4`** (medido com `tools/vtable_of.py`), então o patch não afeta mais nada. O corpo
host emula o `ret 8` do stub (popa o retorno e os 8 bytes dos args) e roda nos níveis:

| nível | o que faz |
|---|---|
| `1` | só MEDE o que chega (devolve 0 = mesmo comportamento do stub, comparação honesta) |
| `2` | devolve **1 = "iniciado"** (o caminho que o runner trata como op em voo: `incl [runner+0x20]`) |
| `3` | **serializa e envia**: monta os 78 B a partir do stream e chama o `NetSocket` do guest |
| `4` | posta na fila do port via `0x9fbbac(fila, d0, d1, len, data)` (mede a fila) |
| `5` | entrega o registro **cru** direto no handler `0x8f94b0` |
| `6` | entrega o registro no **formato de mensagem** `{tag, flags, char* texto}` |
| `7` | chama o callback assíncrono `0x8e9461` com um objeto de resultado marcado (`NETOPIMPL_STAT`) |

Knobs auxiliares (todos OFF/uso explícito): `NETOPIMPL_IP`, `NETOPIMPL_PORT` (default
`127.0.0.1:18567`), `NETOPIMPL_OV`, `NETOPIMPL_KEY`, `NETOPIMPL_REPLY=<hex>`,
`NETOPIMPL_STAT`.

### Contrato confirmado (desmonte + execução)

```
0x8f9159  call 0x8b1d97           ; singleton do Net (0x11fc828, vt 0xe8abc4)
0x8f9173  esi += 0x24             ; slot 9
0x8f9176  call *0x14(X)           ; X = [runner+0x28] = 0x01136118 -> o "port" do op (A[16])
0x8f917d  push edi                ; a1 = o STREAM/descritor do op (0x05feeac8)
0x8f917c  push eax                ; a2 = A[16] (0x10bb49e0)
0x8f917e  call *(%esi)            ; Net->vt[9](stream, A16)  <- aqui entra o HLE
0x8f9180  [job+0x58] = eax        ; != 0 -> op em voo (incl [runner+0x20]); 0 -> -111
```

Medido no nível 2: o op devolve 1, o runner **não** re-enfileira o job com -111 e o log
muda (`NetClient::connect -> eax=4` em vez de `0x12`). O estado da conexão continua 1.

## 2. Item 2 — o dado a serializar (medido na memória viva)

`/tmp/R76_r79c_client.log`, nível 1/2 (dump do handler):

```
a1/stream = 0x05feeac8  vt=0x00e8dc38
  +000: 00e8dc38 00000000 00000000 05fee8c8      ; +0xc = ponteiro do texto
  +010: 00000200 00000046 4547414d 40000000      ; +0x10=cap 0x200  +0x14=**len 70**
                                                 ; +0x18=tag 0x4547414d ("EGAM" na tela)
                                                 ; +0x1c=flags 0x40000000
  +020: 00000000 00000001 00000000 05feeb00      ; +0x20 = STATUS (ver §5)
payload (70 B, texto com '\n' como separador, NAO ", "):
  PORT=18567\nR-INT-PORT=18567\nR-INT-IP=192.168.0.1\nPTYPE=P\nTYPE=G\nTID=1\n
```

**Datagrama = 8 B de cabeçalho + payload**: `4d 41 47 45` ("MAGE" na wire; o dword é
`0x4547414d`) + `00 00 00 40` (0x40000000) + 70 B de texto = **78 B** — exatamente o tamanho
que o critério pede. O dump do jogo (`->N EGAM 0x40000000 {PORT=18567, …}`) é a versão
humana do mesmo objeto (`0x8f8861`).

## 3. Item 1 — o I/O: 78 B na wire pelo `NetSocket` do GUEST

Desmonte da classe `NetSocket` (vtable `0xe6e060`), toda ela **com corpo liftado**
(`tools/fnof.py` confirma: `0x831423`, `0x8317d8`, `0x8316c1` estão no fntab) — por isso
`net_guest_call` executa o **código do jogo**, não uma ponte host:

| símbolo | o que é |
|---|---|
| `0x831423` | ctor (`vt 0xe6e060`, `fd` em `+0x14 = -1`, dois `sockaddr` em `+0x18`/`+0x38`, flag `+0x34`) |
| `0x8317d8` | `open(arg)` = `socket(AF_INET, SOCK_DGRAM, 17)` + `bind(0.0.0.0:0)` + `vt[0x30](arg)` |
| `0x83192d` | `open(0)` **e copia 16 B do `sockaddr*` para `+0x38`** (o destino) |
| `0x8316c1` | `sendto([+0x14], buf, len, 0, &obj+0x38, 16)` → import #20 do WS2_32 |
| `0x835982` | factory do jogo: `new 0x64` + ctor + `open(0)` |

Implementado assim (`netop_send_guest`), com o `sockaddr` (AF_INET, porta em big-endian, IP)
alocado no heap do jogo (`0x8cbd8e` = operator new do jogo):

```
[netop] datagrama 78 B (tag=0x4547414d flags=0x40000000 payload=70) -> 127.0.0.1:18567
[netop] dgram:
 4d 41 47 45 00 00 00 40 50 4f 52 54 3d 31 38 35
 36 37 0a 52 2d 49 4e 54 2d 50 4f 52 54 3d 31 38 … 54 49 44 3d 31 0a
[net] socket(af=2, type=2, proto=17) -> 0x5a0c0004 (fd 9) [ret=0x0083181d]
[net] bind(h=0x5a0c0004, addr=0x05fee7c0, len=16) / bind(0.0.0.0:0) -> bound
[netop] NetSocket obj=0x10bd5890 fd=[+0x14]=0x5a0c0004 destino=127.0.0.1:18567
[net] sendto(h=0x5a0c0004 len=78 to 127.0.0.1:18567) -> 78 bytes
[netop] 0x8316c1 NetSocket::sendto(obj=0x10bd5890, buf=0x10bd5840, len=78) -> al=1
        | sendto=1 sockets=2
```

E na wire (`/tmp/R76_r79c.pcap`, sem nenhum `NCSEND`):

```
20:38:07.823989 IP 127.0.0.1.54830 > 127.0.0.1.18567: UDP, length 78
    4d41 4745 0000 0040 504f 5254 3d31 3835 3637  MAGE...@PORT=18567
    0a52 2d49 4e54 2d50 4f52 543d …            .R-INT-PORT=…
```

Servidor (`R73_server.py`, `/tmp/R76_r79c_server.log`): `RX #1 from 127.0.0.1:54830
len=78 t=+13.3s` com o corpo hexdumpado. **Primeira vez que o cliente põe um datagrama na
wire sem `NCSEND`.** Repetido em 6 das 7 rodadas com `NETOPIMPL>=3` (a que não mandou,
`r79f`, era `NETOPIMPL=1`, só medição).

O `R73_server.py` **não responde** a esse pacote: ele só faz `accept` quando o nibble baixo
do 1º byte é 1 (o `connect` binário do Flash, tipo 1). O `MAGE` começa com `0x4d` → tipo 13.
Ou seja, o 78 B do op e o 78 B do connect do Flash NetClient são **pacotes de dois níveis
diferentes** (o texto `MAGE` é o exchange de endereços/NAT do ServiceHub; o binário é o
protocolo do netcode do front end). Isso só ficou claro nesta rodada.

## 4. A completion: mapa completo (o que o card pedia)

```
[hub+0xe0] = 0x10bacf60, vt 0xe95238 = [0x8f9987 vt0, 0x8f9752 vt1(set callback),
                                        0x8f9826 vt2(**pump**), 0x8f97fc vt3(post do jogo),
                                        0x8f975c vt4(arma recv), 0x8f97b8 vt5(reset),
                                        0x8f97de vt6(timeout), 0x8f97f7 vt7]
  +0x04 = 0x10bb12c4  = interface de callback (= runner+4, vt 0xe94fd4)
  +0x08 = 0x10bacf80  = objeto da FILA
  +0x10 = 0x3a980 (240000 ms), +0x18 = 0x100
runner [hub+0xe4] = 0x10bb12c0, vt 0xe94fe8 = [0x8f8dbb,0x8f8f5b,**0x8f9094** (vt2=process),
                                             0x8f91cd,0x8f7eaa,0x8f9416,0x8f80ac,0x8f807a,
                                             0x8f857f,0x8f929a]
  runner+4 vt 0xe94fd4 → vt[4] = **0x8f94b0** = o handler de completion
```

* **pump** `0x8f9826` ([hub+0xe0]->vt[2]): `0x9fbcb5(fila,&ov,&key,&bytes)` → se `ov == -1`
  e `key == -1` chama `[port+4]->vt[1]()`; se `key == -1` chama `[port+4]->vt[4](&ov)`;
  depois `0x9fbd7a(fila,&ov,&key,0)` libera o registro.
* **post** = `0x9fbbac(fila, d0, d1, len, data)`: escreve um registro de **12 B**
  (`d0`,`d1`,`len` big-endian) + `len` bytes de payload no anel da fila
  (`+0x70` usado, `+0x74` lido, `+0x78` **capacidade**, `+0x7c` base).
* **handler** `0x8f94b0(this=port+4, &registro)`: monta a mensagem, chama
  `X->vt[3]/vt[2]/vt[8]` (`X = [runner+0x28] = 0x01136118`) e o dispatcher `0x8f8f02`.
* **dump do jogo** `0x8f8861(registro, prefixo)`: imprime
  `<-A <tag> <flags> {<texto>}` — o objeto de mensagem é **`{+0 tag, +4 flags, +8 char* texto}`**
  e o texto é copiado por `0x9f398c` (strncpy com toggle de aspas — **não** é iterador de
  propriedades; essa hipótese custou duas rodadas).

Medições da entrega (níveis 5 e 6):

| nível | registro | o que o jogo fez |
|---|---|---|
| 5 | `{d0=0,d1=0,len=78,payload=MAGE…}` | processou e imprimiu `<-A 0x00000000 {}` (tag 0, corpo vazio): **não** despachou |
| 6 | `{tag=0x4547414d, flags=0x40000000, +8=char* texto}` | imprimiu `<-A MAGE 0x40000000 {8..}` e **escreveu `[conexão+0x208] = 4`** (antes 0) — o estado da conexão NÃO mudou (1) |

Conclusão medida: `0x9fbbac` devolve **-1** nos dois casos porque `[fila+0x78]`
(capacidade do anel) é **0** — **o anel é criado pela camada de plataforma que falta**
(nada no exe escreve esses campos). Por isso o nível 6 entrega direto ao handler.

## 5. O que falta: o objeto de RESULTADO assíncrono (`0x8e9461`)

Desmonte de `0x8e9461` (o callback que `0x8e9f2f` registra com timeout `0x2710`, `ret 8`,
`this` = conexão):

```
0x8b502a(&out, res)          ; decodifica o TEXTO do resultado -> codigo numerico
0x8bb55b(res)                ; = ([res+0x20] != 0)
  se 0  -> [conn+0xbc]=out[0]; estado=2; [conn+0xc0]=out[1]      (sem status)
0x8bb564(res) == 0x71756575  ; 'queu' = "queued"  -> estado=3 (SUCESSO)
  senao -> 0x8e58cc(conn, 4, status)                              (erro)
```

O objeto de resultado é da **mesma classe do stream** (vt `0xe8dc38`): o campo `+0x20` é o
status (dword) e o texto do stream é o que `0x8b502a` decodifica (primeiro char: `c`/`f`/`h`/
`q`/`r`/`t`/`w`, mapeados em `0x8b50a3…0x8b50ce`). Ou seja: **o "aceito/queued" que move
1→3 é `0x71756575` em `[res+0x20]`**, e `0x8ecf0c` (que grava 7) só é alcançado por
`0x90a350` depois disso.

**Por que o nível 7 ainda não fecha:** `0x8e9461` precisa de `this` = conexão+8, e
`[gm+0x1e8]` (o único caminho barato até ela) **só é escrito DEPOIS que a entrada de join
retorna** — medido: no instante do op `[gm+0x1e8]=0` e no pós-call `0x10bb5a58`
(`r79i`, log `[netop] sem conexao`). O próximo card tem de **capturar o `this` de `0x8e9f2f`**
(hook de símbolo como `sub_0082b82f`/`sub_008c9eba` já fazem no `build_f3d.sh`, com
`objcopy --redefine-sym`) ou achar a conexão pela lista `[gm+0x21c]` (o vetor onde
`0x8b9ae9` insere) — e então chamar `0x8e9461(conn8, res)` com `[res+0x20]='queu'`.

## 6. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R76_r79a_client.log` | `NETINIT=3 NETCONN=8 NETPOSTFIX=2 NETOPIMPL=1` | op chamado 1×, stream dumpado, 0 I/O (retorno 0 do stub) |
| `/tmp/R76_r79b_client.log` | idem, `NETOPIMPL=2` | op devolve 1; job **não** volta com -111; estado 1; 0 I/O |
| `/tmp/R76_r79c_client.log` | idem, `NETOPIMPL=3` | **78 B na wire** (pcap + `RX #1`), `sendto=1 sockets=2 binds=1` |
| `/tmp/R76_r79d_client.log` | `NETOPIMPL=4 NETPUMP=6 GTRACE=0x9fbbac,…` | post `0x9fbbac` → **-1** (anel `[fila+0x78]=0`); pump 6× → 0 |
| `/tmp/R76_r79e_client.log` | `NETOPIMPL=5 GTRACE=0x8f94b0,0x8e9461,0x8ecf0c,0x8f8f02` | entrega crua → jogo imprime `<-A 0x00000000 {}`; estado 1 |
| `/tmp/R76_r79g/client.log` | `NETOPIMPL=6` | entrega msg-shaped → `<-A MAGE 0x40000000 {…}`; **`[conn+0x208]=4`** |
| `/tmp/R76_r79h_client.log` | `NETOPIMPL=6` (com `+8` = ponteiro de texto) | idem, `[conn+0x208]=4`, estado 1 |
| `/tmp/R76_r79i_client.log` | `NETOPIMPL=7` | 78 B na wire; `0x8e9461` **não** chamado (`[gm+0x1e8]=0` no instante do op) |
| `/tmp/R79_base2.log` | knobs OFF, `+dedicated 1` | exit 0, 32 `host fault`, 0 `[missing]`, 0 `[nc]` |

## 7. Armadilhas novas

* **Dois pacotes de 78 B diferentes.** O texto `MAGE` (8 B fixos + 70 B de key-values) é o
  exchange do ServiceHub; o `connect` binário do Flash NetClient (tipo 1, bit-packed) é outro.
  A coincidência de tamanho não é identidade — o `R73_server.py` só aceita o segundo.
* **O `0x831423/0x8317d8/0x8316c1` estão no fntab** (ao contrário do `0x8b45fa`), então
  `net_guest_call` funciona neles e o `sendto` sai pelo import do guest (contador + pcap).
  `0x83192d` é o que **abre** o socket e **copia o destino** para `+0x38`; `open(0)` sozinho
  deixa o destino `0.0.0.0:0`.
* **`0x9f398c` não é iterador de propriedades**: é `strncpy` com toggle de aspas. O campo
  `+8` do objeto de mensagem é **ponteiro de string C**, não objeto.
* **`0x9fbb51d`** (sic: `0x9fb51d`) é o getter por nome de 4 chars: `'addr'`, `'pryc'`
  (crypto), `'fubi'`/`'fubo'` (buf), `'rdal'`/`'rdlr'`, `'trpl'`, `'trop'` (= `port`),
  `'uces'` (= `secu`), `'tats'` (= **`stat`**). É como o resultado assíncrono expõe o status.
* **`[gm+0x1e8]` não existe no instante do op**: o join só o grava depois de `0x8e9f2f`
  retornar. Qualquer código de completion dentro de `vt[9]` tem de receber a conexão por
  outro caminho.
* **A fila do port não tem anel** (`[fila+0x78]=0`): `0x9fbbac` (e portanto `port->vt[3]`)
  devolve -1 sempre. Quem cria o anel é a plataforma.

## 8. Arquivos tocados

`win32_ext.c` (bloco `NETOPIMPL`, ~200 linhas comentadas; OFF por padrão), `R79_EVIDENCIA.md`.
Nada mais. `python/bf2/__init__.py` intacto; `linkholes` idêntico ao R78.
