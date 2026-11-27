# R80 — a resposta assíncrona do op: `this` capturado, estado **1→3** (`'queu'`), **1→2** (`stat=0`), e a rota do **estado 7** com o **gate `0x8b988c` ABERTO**

Card `t_d200d196`. Binário **`/tmp/bfh-crt` md5 `5ae3e66bc5be03fa1e1aafc806c1ce2b`**
(R79 `8484158d…` + a captura do `this`, o objeto de resultado, o pós-join `TID=9` e dois
hooks de símbolo novos). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto nos 5 caminhos** (game, game-full, analysis,
recomp/bin, bottleship-games/bfh). Baseline com todos os knobs OFF
(`/tmp/R80_base3.log`): **exit 0**, **32** `host fault`, 0 `[missing]`, 35 `SettingsManager.`,
367 `vsprintf_s`, 0 `[nc]`. `linkholes`: **99 símbolos, conjunto idêntico ao R79/R78**
(`diff` de `.holes` e `.holes.module` vazio) — os dois hooks novos não abriram buraco.

> **Resultado em uma linha:** o `this` de `0x8e9f2f` (= conexão+8) é capturado no **único**
> ponto onde ele existe antes de `[gm+0x1e8]`; com ele, `0x8e9461(conn8, res)` com
> `[res+0x20]='queu'` move **1→3** e a cadeia segue até `transport->vt[0x30]` (`0x8db89f`,
> medido com hook de símbolo: `a1=GID=1 a2=LID=1`), `stat=0` move **1→2**, `stat='fail'`
> **não move** e grava `[conn+0x208]=4` + o código — **que é a explicação do `+0x208=4` do
> R79**. E o caminho do **estado 7** fecha: `0x90a343` (= `vt[2]` do adapter vt `0xe962b8`)
> → **`0x8ecf0c` grava 7** e **o gate `0x8b988c(gm)` devolve a conexão (`0x10bb5a58`) — ABERTO**.
> Com o gate aberto o jogo **para de ser bloqueado** no caminho do Flash NetClient
> (`ret=0x7877dd`), mas `NetClient::send 0x787765` ainda **não** é chamado (`send=0 recv=0`):
> é a metade de transporte do exe, que fica para o card seguinte.

---

## 1. Item 1 — capturar o `this` de `0x8e9f2f`

`0x8e9f2f` é entrada de símbolo desde o card `t_2614471c` (`build_f3d.sh` renomeia o corpo
liftado para `sub_008e9f2f_lifted` e `win32_ext.c` ocupa o nome). O `this` chega em **`ecx`**:

```
[netop] conexao this=0x10bb5a58 (capturada 1 x em 0x8e9f2f | [gm+0x1e8]=0x00000000)
        vt=0x00e92768 estado[+0x14]=1 [+0x1c]=0 [+0x208]=0 [+0x20c]=0 [+0x210]=0 [+0xc]=0x10bb4ce0
```

* `0x10bb5a58` = objeto+8 (`0x10bb5a50` tem vt `0xe92838`; **conn8** tem vt `0xe92768`).
* `[+0xc]` do conn8 = **`0x10bb4ce0` = o GameManager** (é o `a1` de `0x8e9f2f` e o `ecx` de
  `0x8b94d7` no caminho `'queu'`).
* `[gm+0x1e8]` é **0** no instante do op — a captura é a única rota (a varredura de
  `[gm+0x21c]` não foi necessária).
* O store é incondicional na entrada do wrapper (só um global, nenhum efeito no fluxo);
  `NETCHAIN=1` mostra o log.

## 2. Item 2 — `0x8e9461(conn8, res)`: `'queu'` → 3, `0` → 2, resto → erro

O objeto de resultado tem de ser da **mesma classe do stream** (vt `0xe8dc38`) com texto
key-values e o status em `+0x20`. `0x8b502a` lê:
`GID`/`LID` por `0x8bb4da` (lista de `[res+0x30]`, **ou o texto de `[res+0xc]`**: `0x9f3804`
casa `"KEY="` case-insensitive), `REASON` por `0x8bb6e3` (1º char → código:
**c=2 f=0 h=10 q=9 r=1 t=5 w=3**), `QPOS`/`QLEN` (`+0x10`/`+0x14`).
O `netop_mkresult` copia o cabeçalho do stream e aponta `+0xc` para
`"GID=1\nLID=1\nREASON=queued\nQPOS=0\nQLEN=0\n"` (texto knobável em `NETOPIMPL_TEXT`).

### 2a. `[res+0x20] = 0x71756575` ('queu') → **estado 3** + a cadeia segue

```
[opq] 0x8db89f transport->vt[0x30] this=0x10bb4b30 a1=0x00000001 a2=0x00000001 desc=0x05fee7b4 ret=0x008e9517
[netop] 0x8e9461(conn=0x10bb5a58, res=0x10bd5910) -> 0x00000000 | estado 1 -> 3
        | [conn+0xbc]=0x00000001 [conn+0xc0]=0x00000001 [conn+0x234]=0 [conn+0x238]=0
        | [+0x1c]=0 [+0x208]=0->0 [+0x20c]=0 | [gm+0x1e8]=0 | GATE 0x8b988c(gm)=0
```

Ou seja, o ramo `'queu'` de `0x8e9461` roda inteiro: `conn+0xbc/c0 = GID/LID = 1` (lidos do
texto), `conn+0x234/238 = QPOS/QLEN = 0`, `0x8b94d7(gm, conn8)` (desregistra o join
pendente do GM — `[gm+0x1e8]` já era 0 aqui), `0x8b0ef5()` (transporte `0x11fcce0`),
`0x8e8f1b(..., 0x8e71ef, 0)` (descritor com o callback) e **`transport->vt[0x30]` =
`0x8db89f`** com **`a1=1, a2=1`** — medido com hook de símbolo novo em
`build_f3d.sh`/`win32_ext.c` (knob `NETCHAIN`).

### 2b. `[res+0x20] = 0` → **estado 2** (e **sem** `0x8db89f`)

```
[netop] 0x8e9461(conn=0x10bb5a58, res=0x10bd5910) -> 0x00000001 | estado 1 -> 2
        | [conn+0xbc]=1 [conn+0xc0]=1 ... | [+0x208]=0->0 | GATE 0x8b988c(gm)=0
```

Nenhuma linha `[opq] 0x8db89f` nessa rodada: o `0x8db89f` pertence **só** ao ramo `'queu'`.
O mapeamento do card está confirmado nas duas direções.

### 2c. `[res+0x20] = 0x6661696c` ('fail') → erro: **a origem do `[conn+0x208] = 4`**

```
[netop] 0x8e9461(conn=0x10bb5a58, res=0x10bd5910) -> 0x00000009 | estado 1 -> 1
        | [+0x208]=0->4 [+0x20c]=0x6661696c | GATE=0
```

O ramo "outro status" chama `0x8e58cc(conn, 4, status)` → **`0x8e71ef(conn, a1, a2, a3)`**:

```
0x8e7214  and dword ptr [ecx + 0x210], 0
0x8e721b  mov dword ptr [ecx + 0x208], 4      ; FASE 4
0x8e7225  mov dword ptr [ecx + 0x20c], eax    ; $ codigo de erro
```

`0x8e71ef` é o **callback de conclusão do transporte** (o mesmo ponteiro que `0x8e8f1b`
empacota no descritor do `'queu'`): `a3 != 0` ⇒ **erro** ⇒ fase 4 + código. Isto explica,
com endereço e causa, o `[conn+0x208]=4` observado no R79 na entrega msg-shaped: aquele
registro foi despachado como **erro**, não como resposta. **O gate exige `[conn+0x208]==0`.**

## 3. Item 3 — o caminho até **7** e o gate `0x8b988c`

### 3a. O gate aceita 5, 7 **e** 8

```
0x8b988c(gm): eax=[gm+0x1e8]; se 0 -> 0
              [eax+0x208] != 0            -> 0
              [eax+0x14] == 5             -> devolve eax
              senao vt[0x4c]() ? devolve eax : 0
```

`conn8` tem vt **`0xe92768`**, cujo **`vt[0x4c] = 0x8e9e16`**:

```
0x8e9e16  mov eax,[ecx+0x14] ; cmp eax,8 ; je 1 ; cmp eax,7 ; je 1 ; xor eax,eax
```

**`vt[0x4c]` = `estado == 7 || estado == 8`.** Logo o gate abre com estado **5, 7 ou 8** —
o estado 7 do card é suficiente (e o R79 tinha razão em mirá-lo).

### 3b. Quem escreve 7 (dois escritores, medidos por varredura do .text)

| escritor | instrução | chamado de | pré-condições |
|---|---|---|---|
| **`0x8ecf0c`** | `mov [esi+0x1c],7` (0x8ecf88) | **só** de `0x90a350`, que é **`vt[2]` (0x90a343) da classe vt `0xe962b8`** | `vt[0x48]()` do `conn+8` (**`0x8e9e0f`** = `mov al,[ecx+0xb9]` = **`[conn+0xc1] != 0`**) **e** `arg1->vt[0x14]() == 0` |
| `0x8ed5ed` | `mov [esi+0x14],7` (0x8ed662) | `0x8edc21`, `0x8eddf8` | `[conn+0x174]==[conn+0x16c]` **e** `vt[0x48]()` |

A classe **`0xe962b8`** (0xb4 B) é o **"join request"**: ctor `0x90af71`
(`vt[0]=0x90aead`=`[this+8]`, `vt[1]=0x90a32f`, **`vt[2]=0x90a343`** = "submeter"),
criada por **`0x8ec061` = slot 30 (0x78) da vtable `0xe92410`**, que inicializa o adapter em
**C+8** e copia o descritor por `0x8ebbcf` (`+4` = conexão, `+8` = objeto do request).
`0x90a343` faz `push 1; call vt[0]` (⇒ `[ad+8]`), `ecx=[ad+4]`, `push eax`, `call 0x8ecf0c`
— o `ret 8` de `0x8ecf0c` consome o `1` e o `eax`.

### 3c. **Estado 7 medido** e gate ABERTO (`/tmp/R76_r79u_client.log`)

Pós-join (depois que `[gm+0x1e8]` passa a existir), com o adapter fabricado **pelo ctor
real** (`0x90af71`, 0xb4 B), `+4` = conexão crua e `+8` = objeto mínimo da mesma classe com
`+0xc = +0x14 = 0` (o `vt[0x14]`/`vt[0xc]` que `0x8ecf0c` consulta):

```
[netop] POS-JOIN: gm=0x10bb4ce0 conn=0x10bb5a58 estado=3 [+0x208]=0 | GATE 0x8b988c(gm)=0x00000000
[netop] LVL9: adapter NAO existe na memoria (0 objetos); fabricando pelo ctor real (0x90af71, 0xb4 B).
        R=res do nivel 7=0x10bd5910 vt=0x00e8dc38 vt[0x14]=0x0064252e -> 0xffffffff | [conn+0xc1]=0
[netop] LVL9 ad=0x10bd7a30 vt=0x00e962b8 +4=0x10bb5a50 (conn_raw=0x10bb5a50) +8=0x10bd5910
[netop] LVL9(a) 0x90a343 -> 0x10bb4601 | estado 3 -> 3 [+0x1c]=0 [+0x208]=0 | GATE=0
[netop] LVL9(b): [conn+0xc1] 0 -> 1 (flag de plataforma; e' o vt[0x48] que 0x8ecf0c consulta)
[netop] LVL9(c): arg1 = objeto minimo B=0x10bd7af0 (vt 0xe962b8, +0xc=0, +0x14=0) -> vt[0x14]()=0
[netop] LVL9 0x90a343(ad=0x10bd7a30) -> 0x10bb4601 | estado 3 -> 7
        [+0x1c]=0 [+0x208]=0 [+0x20c]=0
        | GATE 0x8b988c(gm) 0 -> 0x10bb5a58 <== ABERTO
[netconn] 0x8b988c(gm) = 0x10bb5a58  (o gate do send)      <-- lido de novo pelo bloco NETCONN
```

Três fatos medidos que importam para o card seguinte:

1. **A classe `0xe962b8` nunca é instanciada neste boot** — a varredura de toda a memória
   guest comprometida (0x04000000..0x20000000) achou **0 objetos** com esse vptr. O "join
   request" é 100% camada de plataforma: nada no exe monta o descritor (o criador `0x8ec061`
   só é alcançado pelo slot 30 da vtable `0xe92410`).
2. Com `[conn+0xc1] = 0` (natural) o mesmo submit **não** grava 7 (`LVL9(a)`): o
   `vt[0x48]` de `0x8ecf0c` barra. `[conn+0xc1]` é a flag de "conexão armada/segura" da
   plataforma.
3. O objeto de resultado do nível 7 (`vt 0xe8dc38`) **não serve** como `arg1` de `0x8ecf0c`:
   o slot `0x14` dessa vtable é **dado** (`0x0064252e` = `"%d."`), não código — o `arg1` do
   fluxo real é um objeto de propriedades próprio do request.

## 4. A outra rota (estado 5) e o que falta dela

`0x8f94b0` (handler do port) monta a mensagem e tira o **id de despacho de uma propriedade
do TEXTO**: `[0x1136114]` aponta para a string **`"TID"`**, `vt[2]` de `0x1136118`
(`0xe952f4` → `0x8f9ea2`) faz `0x8bb572(msg,"TID",0)`; o registro da tabela é
`0x8e99fa` e mapeia **TID 8 → `0x8eb0a1`, TID 9 → `0x8eb6d0`, TID 10 → …**.
`0x8eb6d0` imprime **"GM: Received join complete for player %i."** (string `0xe92a1c`) e
**grava estado 5** (`[esi+0x14]=5`, desde que `vt[0x4c]()==0`).

Medido: entregar pelo `0x8f94b0` um registro com `flags=0` (status de sucesso) e texto
`TID=9\nGID=1\nLID=1\nREASON=queued\n…` **devolve 1** (o dispatcher achou handler e chamou),
mas **`0x8eb6d0` nunca é chamado** (hook de símbolo novo, 0 entradas em
`/tmp/R76_r79w_client.log`) e o estado fica em 3. Ou seja: a propriedade `TID` **não sai do
texto do registro como eu montei** — o `std::string` local que `0x8f94b0` monta
(`0x8bb13b` + `0x8d7adc`) não é lido por `0x8bb4da` do mesmo jeito que o texto do stream.
Esse é o gancho exato para o card seguinte (rota do estado **5** pela resposta `TID=9`).

## 5. Item 4 — o `send` do Flash NetClient (medido, ainda não fecha)

Com o gate aberto, o caminho de envio do NetClient **deixa de ser barrado**:

```
[gt]> 008b988c ret=007877dd ecx=10bb4ce0 a1=00000100 a2=10c35b90 a3=05feeaec
[gt]< 008b988c eax=10bb5a58            <-- o gate devolve a conexao (ABERTO), 4x
[gt]> 00787765  -> 0 ocorrencias         <-- NetClient::send nunca chamado
[netconn] HLE: sockets=2 binds=1 sendto=1 recvfrom=0 send=0 recv=0
```

Antes (estado 3) as mesmas chamadas devolviam **0**. Agora o gate não é mais o bloqueio;
`NetClient::send 0x787765` continua **não** sendo chamado e não há `send`/`recv` novos — é a
metade de transporte do exe (socket do cliente Flash), como o card previa.

## 6. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R76_r79r_client.log` | `NETOPIMPL=7 NETCHAIN=1` | `'queu'` → **1→3**, `[opq] 0x8db89f a1=1 a2=1` |
| `/tmp/R76_r79s_client.log` | `NETOPIMPL=7 NETOPIMPL_STAT=0` | → **estado 2**, sem `0x8db89f` |
| `/tmp/R76_r79t_client.log` | `NETOPIMPL=7 NETOPIMPL_STAT=0x6661696c` | erro: estado 1, **`[+0x208]=4`**, `[+0x20c]`=código |
| `/tmp/R76_r79u_client.log` | `NETOPIMPL=9` | adapter pelo ctor real → **estado 7**, **GATE ABERTO** |
| `/tmp/R76_r79v_client.log` | `NETOPIMPL=9 NETPUMP=4 GTRACE=0x8b988c,0x787765` | gate aberto 4× no caminho `0x7877dd`; `0x787765` 0× |
| `/tmp/R76_r79w_client.log` | `NETOPIMPL=8 NETCHAIN=1` | `TID=9` → `0x8f94b0` devolve 1, `0x8eb6d0` **não** chamado |
| `/tmp/R80_base3.log` | knobs OFF | exit 0, 32 `host fault`, 0 `[missing]`, 0 `[nc]` |

## 7. Armadilhas novas

* **O estado mora em `conn8+0x14`** (= objeto cru `+0x1c`). `0x8e9f2f`/`0x8e9461` escrevem
  `[esi+0x14]` com `esi = conn8`; `0x8ecf0c` escreve `[esi+0x1c]` com `esi = conn` (cru).
  Confundir os dois faz "estado 7" parecer outro campo.
* **`[conn+0x208]` é a FASE** (0 = ok, 1 = `0x8e5905`, 4 = erro por `0x8e721b`), não o
  estado. `0x8e9574` faz switch sobre ela. O gate exige **0**.
* **`vt[0x4c]` do conn8 não é "isConnected" trivial**: é `estado ∈ {7,8}` (`0x8e9e16`).
* **`vt[0x14]` da vtable `0xe8dc38` (stream) é dado**, não código — o slot só é função em
  classes com vtable "cheia". Não usar o stream como request.
* **O id de despacho do ServiceHub é o `TID` do TEXTO** (`[0x1136114]`="TID"), e o
  `[rec+4]` vira **status** da mensagem (`0x8bb568`), não id: status != 0 manda o dispatch
  para o caminho de erro (`-0x67`).

## 8. Arquivos tocados

`win32_ext.c` (captura do `this`, `netop_mkresult`, nível 7 reescrito, `netop_postjoin`
níveis 8/9, hooks `sub_008db89f` e `sub_008eb6d0`), `build_f3d.sh` (dois `objcopy
--redefine-sym`), `R80_EVIDENCIA.md`. `python/bf2/__init__.py` intacto nos 5 caminhos;
`linkholes` idêntico (99); baseline intacto.
