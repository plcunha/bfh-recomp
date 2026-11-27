# R31 — Card t_9959ae01: FESL / sessão → menu. O que a medição mostrou (e o que foi fechado)

Binário final: **`/tmp/bfh-crt` md5 `3ab252ca109f725ac8246cc480ca6458`** (563 971 096 bytes); o md5 do começo da rodada (só WinHTTP+D3DX) era `f8c07ca6efdfdbeb5607d9244ffd07a3`.
Gate do card, exatamente como escrito:
```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe
```

## 1. A premissa do card está errada — medido, não interpretado

O card diz que o cliente "para na camada de sessão" e que o `MemCheck` a cada 8 s é **retry**
porque devolvemos erro genérico. O log do próprio servidor FESL do POC
(`/root/bfh-work/poc/fesl.log`, mock `fesl_poc.py` em 127.0.0.1:18270) mostra o contrário:

| direção | mensagem | quem gera |
|---|---|---|
| `->N req fsys 0xc0000001` | `{TXN=Hello, clientString=bfwest-pc, sku=125170, …}` | cliente pede |
| `<-N res fsys 0x80000001` | `{TXN=Hello, domainPartition.domain=eagames, domainPartition.subDomain=bfwest, curTime=Nov-22-2026}` | **servidor responde** |
| `<-A fsys` | `{TXN=MemCheck, memcheck.[]=0, salt=…}` | **servidor empurra** (push, kind 0x00) |
| `->R res fsys 0x80000000` | `{TXN=MemCheck, result=}` | **cliente responde** ao push |
| `<-A gsum` | `{TXN=GetSessionId}` | servidor empurra |

Ou seja: `0x80000001`/`0x80000000` **não são códigos de erro nossos** — são o campo `dword`
do framing FESL (`kind<<24 | txn`): `0xC0` = request, `0x80` = response, `0x00` = push.
O `->R res` é a **resposta do cliente** ao MemCheck, não uma mensagem recebida dele.

E o intervalo de 8 s é o **heartbeat do protocolo**, definido pelo servidor: `fesl_poc.py`
(`keepalive()`) empurra MemCheck a cada 8 s porque "o spec diz 10 s nas DUAS direções e um
MemCheck ausente é tratado como perda de conexão". O cliente acompanha. Um cliente saudável
mostra exatamente a mesma cadência — por isso `grep -c MemCheck` **não pode** desabar como
critério de sucesso: 56 linhas em 240 s = ~28 ciclos, que é o esperado.

**Consequência:** não há respondedor FESL a implementar no HLE. A sessão já está servida
ponta a ponta (Hello → MemCheck → GetSessionId), inclusive o TLS do FESL: o mock termina o
TLS (`TLS handshake OK version=(3,0)`) porque o stack TLS do próprio executável fala por
`socket/recv/send` — o winsock do HLE é passthrough e não precisa (nem deve) sintetizar nada.
Também não há `GetSessionId` a responder: o cliente o **recebe** (push) e não responde push de
`gsum`, igual ao POC que serve o jogo em produção.

## 2. O muro real, medido: `WinHttpCrackUrl … -> FALSE`

Imediatamente depois do push `GetSessionId` o cliente chama o backend Magma ("nucleus"), e ali
o log parava:
```
[http] WinHttpCrackUrl "https://127.0.0.1/nucleus/authToken" flags=0x00000000 comp=0x05feeb74 -> FALSE
```
O HLE respondia `FALSE` para CrackUrl e `TRUE` com **0 bytes** para ReadData (stub documentado
do card t_31f52e70). O cliente não recebia token ⇒ nunca fazia `NuLogin`/`logIntoSoldier`.

## 3. O que foi implementado (win32.c + com.c)

**`win32.c` — WINHTTP virou um cliente HTTP/1.1 real sobre os sockets do host:**
- `WinHttpCrackUrl` divide a URL e preenche `URL_COMPONENTS` no layout x86 do guest
  (60 bytes; `lpszScheme/HostName/UrlPath`, `nPort`, `nScheme`). Os componentes vão para uma
  página de scratch do HLE (0x6F000000, slots rotativos, NUL-terminados) em vez de serem
  recortados do buffer do chamador — o Windows é livre para modificar aquele buffer, mas um
  literal em `.rdata` daria fault; assim as duas convenções (`len == -1` → aponta na string, ou
  buffer do chamador) recebem resposta bem formada.
- `WinHttpConnect` / `WinHttpOpenRequest` guardam host, porta, esquema, verbo e objeto (a URL
  absoluta em `pwszObjectName` tem precedência).
- `WinHttpSendRequest` faz a troca inteira: `getaddrinfo` (host que não resolve → 127.0.0.1
  com linha de log: o exe ainda nomeia hosts da EA no `.rdata`), connect com timeout de 3 s,
  **handshake TLS com OpenSSL** quando o esquema é `https` (`-lssl` entrou no `build_f3d.sh`),
  request line + headers (`AddRequestHeaders` acumula), e o corpo inteiro num buffer do host
  (dechunk quando o servidor manda `Transfer-Encoding: chunked`).
- `WinHttpReceiveResponse` reporta o desfecho; `WinHttpReadData` entrega o corpo em fatias ao
  guest e **0 bytes no fim** (fim de corpo documentado); `CloseHandle` libera o buffer.
- `WinHttpSetTimeouts` passou a aceitar **request/connect/session** (medido: o cliente chama no
  handle de request; com a checagem antiga, que exigia sessão, ele descartava o request e abria
  um novo para sempre).

**`com.c` — o caminho D3DX de textura que o renderer da UI usa:**
- `com_d3dx_upload_surface` (para `D3DXLoadSurfaceFromMemory`): copia as linhas com o **pitch de
  origem** para o buffer de nível que o `LockRect` entrega (`texture + 32 + 4*level`), respeita
  `pDestRect`, e sobe para a GPU quando há back end.
- `com_d3dx_copy_surface` (`D3DXLoadSurfaceFromSurface`): cópia real entre níveis; devolve
  `E_NOTIMPL` (e diz no log) quando a origem não tem pixels legíveis — nada inventado.
- `D3DXCreateTexture` (8 args, era UNIMPLEMENTED → S_OK nunca aparecia e `*ppTexture` ficava
  com lixo), `D3DXFilterTexture`/`D3DXFillTexture` (S_OK com log honesto de no-op).

## 4. Selftest do WINHTTP (`HTTPSELFTEST=1`) — PASS, 0 falhas

Contra o backend Magma local de verdade (127.0.0.1:443), não contra fixture:
```
[httpsel] WinHttpOpen -> hSession=0x57485401 esp+=20  OK
[httpsel] WinHttpCrackUrl -> 1 host="127.0.0.1" port=443 scheme=2 esp+=16  OK
[httpsel] WinHttpConnect -> hConnect=0x57485402 esp+=16  OK
[httpsel] WinHttpOpenRequest -> hRequest=0x57485403 esp+=28  OK
[httpsel] GET /nucleus/authToken -> 1/1/1 total=104 body=<?xml version="1.0" encoding="UTF-8"?>
[httpsel] bogus handle -> Send=0 Close=0  OK
[httpsel] Close request/connect/session -> 1/1/1  OK
[httpsel] WINHTTP: PASS (0 failures)
```
(Os 11 `nargs` da tabela seguem OK: 5/4/5/7/7/4/2/4/4/4/1.)

## 5. Gate: números, com o cliente de fato falando com o backend

```
exit 124 · 2 229 linhas
TXN=MemCheck 56 (heartbeat de 8 s do servidor, não retry)
GetSessionId 1 · NuLogin 0 · logIntoSoldier 0
SetTexture 0 · DrawPrimitive 0 (as 2 linhas são [draw-name] de binding, não desenho) · Present 0
SIGSEGV 0 · _CxxThrowException 0 · [missing] 3 (baseline) · Magma PROD 2
```
Regressões do ponto de partida: **nenhuma** (PROD 2, throws 0, missing 3 iguais).

O que mudou de verdade, medido no mesmo run:
```
[http] WinHttpCrackUrl "https://127.0.0.1/nucleus/authToken" -> TRUE host=127.0.0.1 port=443 path=/nucleus/authToken
[http] GET 127.0.0.1:443 -> 200, 104 body bytes "…<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>"
[d3dx] D3DXCreateTexture(dev=0x30000840 64x64 levels=1 fmt=0x15 pool=1) -> 0x30007320  from 0x7018ba60
[d3dx] upload surface 0x300073e0 (tex 0x30007320 level 0) 64x64 at 0,0 pitch=256 -> buffer 0x38647700
```
O cliente **busca o authToken por HTTPS/TLS de verdade** (antes: FALSE e zero bytes) e o
RendDX9 (0x7018ba60) cria e preenche texturas de 64×64 pela cadeia D3DX, o que antes morria em
UNIMPLEMENTED.

## 6. Onde o cliente para agora (nomeado)

1. `Hello` → resposta do servidor ✔
2. `MemCheck` (heartbeat) ✔ — responde a cada push
3. `gsum GetSessionId` recebido ✔ (o cliente não responde push de gsum; é o mesmo comportamento
   do mock que serve o jogo em produção)
4. `GET https://127.0.0.1/nucleus/authToken` → **200 + token real** ✔ (novo)
5. **`NuLogin` nunca é enviado** (`NuLogin 0`, nenhuma requisição Magma seguinte) e **nenhum
   `logIntoSoldier`** (o TXN de login do BFH no fsys) chega ao servidor
6. `Present 0`: o jogo **nunca entra no laço de render**

A thread que fez a requisição Magma (`tid=103 entry=0x00867c1b`) termina
(`[thread] end tid=103 (returned, eax=0)`) e o resultado não vira transação nenhuma. Enquanto
isso a **thread principal está dentro do AVM2 do SwiffPlayer** (amostras de `gdb -p`:
`sub_7059d1c7 ↔ sub_7058f988` recursando, com `sub_7018ab60 → com_call` e
`sub_705aaec6 → fileio_call` embaixo), a ~85 % de um core, chamada a partir do frame do app
(`sub_004c57xx`). Isto é o mesmo ponto que o R30 já havia nomeado (§4b): é execução de
ActionScript da UI, não espera de rede.

**Portanto o próximo muro não é sessão nem FESL: é a UI Flash (SwiffPlayer/AVM2) que não
retorna ao laço de render** — sem `Present`, nenhum `SetTexture`/`DrawPrimitive` pode sair de
zero, com ou sem login.

## 7. Arquivos tocados

`win32.c` (cliente WinHTTP real + selftest + handlers D3DX de textura),
`com.c` (`com_d3dx_upload_surface`/`com_d3dx_copy_surface`), `build_f3d.sh` (`-lssl`),
`ESTADO.md`, `R31_EVIDENCIA.md`. Nada em `gen/`, nada em `/root/bfh-recovery` nem em
`/root/pool/projects/bfh-browser`. `fesl_poc.py`/`theater_poc.py`/`magma_https.py` **não foram
modificados** (seguem rodando como estavam).

## 8. Anexo: o que a UI Flash está fazendo (medido com `BFH_FILETRACE=1`)

O menu Flash **está construindo a própria UI** durante o "giro": o log de arquivos mostra o
carregamento dos painéis e das fontes do `FlashMenu`:
```
[file] trace "mods\bfheroes\Menu\External\FlashMenu\images\panels\01_fgLines.png" from 0x008371eb
[file] trace "mods\bfheroes\Menu\External\FlashMenu\images\panels\01_fgTabWide.png" from 0x008371eb
[file] trace "mods\bfheroes\Fonts\westLargeScore_16.dif"  + "…\westlargescore_16.dds"
```
Isto é carregamento de asset, não espera de rede — coerente com a thread principal dentro do
AVM2. E **não é um caminho quebrado**: `01_fgLines.png`/`01_fgTabWide.png` abrem.

O que falta de verdade nessa instalação (checado no disco, `find -iname`): `blank.png`,
`currency_ap_small.png`, `currency_xp_small.png` — só existem `currency_hp_small.png` e
`currency_vp_small.png` em `Menu/External/FlashMenu/images/icons/`. São **dados ausentes do
build do jogo**, não um bug do HLE: o `CANNOT OPEN` é honesto e a UI segue sem esses ícones.
(Essas telas de moeda são da tela de herói, não da tela de login.)

## 9. CORREÇÃO IMPORTANTE: os três números do gate estavam medindo o log, não o render

Depois de fechar o WinHTTP sobrou uma dúvida: se o cliente fala com o backend e carrega os assets
do menu, por que `Present`/`SetTexture`/`DrawPrimitive` davam 0? A resposta é instrumentação:

| métrica | como era medida | o que era, de fato |
|---|---|---|
| `Present` | o handler do **device** (`IDirect3DDevice9::Present`) imprime nas 3 primeiras; o da **swap chain** fazia `g_present++` e **não imprimia nada** | o jogo **apresenta pela swap chain** → todo gate lia 0. Agora a swap chain passa pelo mesmo caminho de evidência: `com: IDirect3DSwapChain9::Present #n`. Medido com `F2_PRESENTLOG=1`: **759 presents em ~35 s (~21 fps)** |
| `DrawPrimitive` | `[draw-name]` só imprime o **primeiro** call de cada método distinto | as 2 linhas ("DrawPrimitiveUP", "DrawPrimitive") são **prova de que os dois foram chamados** — o card lia "2" como zero |
| `SetTexture` | o caminho do **device** rastreava `g_cur_tex` e **nunca imprimia**; o `[fx] SetTexture` do *effect* exige `D3DXFXLG` | agora o device imprime os binds não-nulos. Medido: **todos os SetTexture do render têm `tex = NULL`** (8/8, estágio 0–7, de `0x7004b867`), e **nenhum bind não-nulo** ocorreu |

Ou seja: o jogo **está rodando e apresentando frames a ~21 fps**; o que falta para pixel não é
laço, não é sessão e não é FESL — é o **RendDX9 não ligar nenhuma textura** (`SetTexture(…, NULL)`
em todos os estágios) antes de desenhar. Esse é o próximo alvo nomeado, e é mensurável agora:
`grep -c "SetTexture] NON-ZERO"` no gate.

### Números finais (binário `3ab252ca109f725ac8246cc480ca6458`, 563 971 096 bytes)

```
DSET=1, 240 s: 2 233 linhas · SIGSEGV 0 · _CxxThrowException 0 · [missing] 3 · Magma PROD 2
Present # 3 (com F2_PRESENTLOG: 759 em 35 s ≈ 21 fps)
[SetTexture] 8 (todos tex=NULL; NON-ZERO = 0) · [draw-name] 2 (DrawPrimitiveUP, DrawPrimitive)
TXN=MemCheck 56 (heartbeat) · GetSessionId 1 · NuLogin 0 · logIntoSoldier 0
```
