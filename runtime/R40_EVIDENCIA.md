# R40 — card t_6c68b0e0: o `USER` do Theater, o ticket certo e onde o front end para

**GATE CUMPRIDO** — e a premissa do card estava errada num ponto importante: o `USER` **já saía**
(medido no R39B às 16:36:27, no `fesl.log`, linha 74210 — o card só não viu a linha). O defeito
real era **de quem é o ticket**: o cliente autentica o Theater com o ticket da **persona**
(`acct/NuLoginPersona`), e o servidor comparava com o ticket da **conta** (`fsys/Login`), então
toda autenticação boa era registrada como `MISMATCH`.

Rodada de gate `R40` (17:24:14 → 17:27:22), binário `/tmp/bfh-crt` md5
`59dd2a9464c5e07b83628d4a157c4092` (o mesmo do R39; **nada do runtime mudou nesta rodada**):

```
17:25:11 RX acct/NuLoginPersona no=8 kind=0xc0 {'name': 'POCHero'}
17:25:11   acct/NuLoginPersona name='POCHero' -> persona ticket POC-PLKEY-0001-1
17:25:11 == THEATER connection from ('127.0.0.1', 33575)
17:25:11 RX theater CONN no=0 kind=0x40 {'PROT': '2', 'PROD': 'bfwest-pc', 'VERS': '"1.42.217478.0 "', ...}
17:25:11   -> theater TX CONN {'TIME': '1795379111', 'activityTimeoutSecs': '3600', 'PROT': '2', 'TID': '1'}
17:25:11 RX theater USER no=0 kind=0x40 {'CID': '', 'MAC': '$34e8d4b69ad3', 'SKU': '125170',
                                        'LKEY': 'POC-PLKEY-0001-1', 'NAME': '', 'TID': '2'}
17:25:11   theater USER lkey=match (presented 'POC-PLKEY-0001-1',
                                    tickets ['POC-LKEY-0001', 'POC-PLKEY-0001-1'])
17:25:11   -> theater TX USER {'NAME': 'POCHero', 'CID': '1', 'TID': '2'}
17:25:32 theater UDP RX ECHO from ('127.0.0.1', 39983) (plain) {'TID': '1', 'TYPE': '1', 'UID': '1'}
17:27:22 theater closed ('127.0.0.1', 33575)          <- o cliente morreu no `timeout 210`, não sozinho
```

Saúde da rodada: **131 s vivo depois do `USER`** (17:25:11 → 17:27:22, morto pelo `timeout`),
**0 SIGSEGV**, `[missing]` **2** (exatamente os dois de baseline do R39: `0x00949b5c` de
`0x00948ec7` e o tail dispatch `0x00b00020`), **2580 presents**, **0 `[COM] invalid interface`**.
O fps médio desta rodada foi 13,2 contra 19,9 no R39B com o *mesmo* binário; a diferença é carga da
máquina (as rodadas de probe rodaram na mesma janela) — o que prova ausência de regressão é o
conjunto `[missing]`=2 (os mesmos dois), `[COM] invalid`=0 e 0 SIGSEGV, não o fps.

Artefatos: `R40_GATE.log` (run inteiro), `R40_THEATER.log` (recorte do `fesl.log`),
`R40_frame_0900.png` (menu), `R40_frame_1700.png` (diálogo com retrato e "NO"),
`R40_frame_2400.png` (lobby, estado final), `R40_probe.log` (experimento de framing).

## 1. Causa raiz: dois tickets no mesmo session, e o servidor só conhecia um

Uma sessão FESL emite **dois** tickets, e o cliente está certo em usá-los assim:

| ticket | quem emite | valor | quem apresenta |
|---|---|---|---|
| conta | `fsys/Login` / `acct/NuLogin` | `POC-LKEY-<userId>` | nada (fica no FESL) |
| persona | `acct/NuLoginPersona` | `POC-PLKEY-<userId>-<personaId>` | **o `USER` do Theater** |

Medido: `->N USER 0x40000000 {..., LKEY=POC-LKEY-0002, TID=2}` no R39B (o `NuLoginPersona` daquela
rodada devolvia o literal `POC-LKEY-0002`) e `LKEY=POC-PLKEY-0001-1` no R40. O `fesl_poc.py` guardava
só `_identity["lkey"]` (o da conta) e comparava `presented == lkey` → **MISMATCH** em 100% das
autenticações do cliente recompilado. O servidor respondia o `USER` de qualquer forma, então o
cliente seguia — mas o log mentia sobre a autenticação e o gate do card ficava impossível de cumprir.

### O conserto (`/root/bfh-work/poc/fesl_poc.py`)

```python
_theater_tickets = {"POC-LKEY-0001"}      # todo ticket que o Theater pode aceitar neste processo

# nu acct/NuLogin, fsys/Login e acct/NuLoginPersona:
with _identity_lock:
    _identity.update({...})
    _theater_tickets.add(lkey)           # (ou .add(plkey))

# TheaterConn.handle, cmd == "USER":
ok = bool(presented) and presented in tickets
log(f"  theater USER lkey={'match' if ok else 'MISMATCH'} "
    f"(presented {presented!r}, tickets {sorted(tickets)})")
```

`NuLoginPersona` deixou de devolver um literal fixo e passou a emitir
`POC-PLKEY-<userId>-<personaId>`, **registrando** o ticket. O `/acct/NuLogin` e o `fsys/Login`
continuam registrando o ticket de conta, então o cliente do BottleShip (que apresenta
`POC-LKEY-0001`, medido às 12:29:57) e o recompilado (que apresenta o da persona) passam os dois.
Servidor reiniciado pelo supervisor normal: `systemctl restart bfh-poc-backend` (nada de `pkill`).

## 2. O framing da resposta do `CONN` é restrito — e isso foi medido, não suposto

Experimento controlado, sem tocar no backend: `theater_probe.py` em `127.0.0.1:18290` com
`iptables -t nat -A OUTPUT -p tcp/udp -d 127.0.0.1 --dport 18275 -j REDIRECT --to-ports 18290`.

| variante da resposta ao `CONN` | resultado medido no cliente |
|---|---|
| `kind=0x00`, `number=0` (o que o servidor de produção faz) | `USER` sai em <1 s, UI avança, 0 `[missing]` novo |
| `kind=0x40`, `number=0x40000000` (ecoando o tipo do pedido) | **`USER` nunca sai**; a conexão fecha, o cliente abre outra e reconecta; `present` para em 1260; 4 `[missing]` novos no caminho (`0x00949b5c`, `0x008f97b8` de `0x008c8df3`, `0x008cbb29` de `0x008c9718`, tail dispatch `0x00b00020`) |

Ou seja: a resposta deve ir com o byte de tipo **0x00** e o número **0** — o cliente não casa por
`number`. Com esse framing o `USER` sai com o ticket da persona e o servidor agora diz `match`.

## 3. Os diálogos do front end: mapa do que foi medido (e onde para)

Estados de frame (md5 do PNG 1280x720, `GLDUMP`), todos reproduzidos em ≥2 rodadas:

| md5 | quando | o que é |
|---|---|---|
| `52f4dfa0` | frame ~860 e de novo 1060..1420 | menu: logo BATTLE recortado, painel bege, linha `POCHero / 0`, scrollbar |
| `d28f4bc3` | frame ~1000 | clique 1 na linha da persona abre o dropdown vazio |
| `cbd14c8b` | frame ~1480 em diante | retrato grande do herói + a opção **"NO"** em (551,470) |
| `5adf06f0` | frame ~1480 em diante (rodadas 4/6/7) | lobby renderizado parcialmente: painel bege, retrato em faixas, "PocHoro", números 0/1, linhas ciano/verde/vermelha no topo direito |

Receita que leva ao diálogo (dois cliques, não um — o card herdava só o primeiro):

```
BFH_MOUSE="900:move:900,222;905:click:900,222;1000:click:900,222"
```

### O que foi tentado para destravar, e o resultado medido

* **176 pontos de hover** cobrindo a tela inteira (`x=60..1220` passo 80, `y=60..660` passo 60),
  um PNG 6 frames depois de cada: **177/177 frames idênticos ao base** (0 pixel de diferença).
* **Clique em (551,470)** — o texto "NO" desenhado: nenhum pixel muda em 800 frames seguintes.
* **Teclado** (`DIK_RETURN 0x1c`, `DIK_ESCAPE 0x01`, `DIK_SPACE 0x39`): nenhum pixel muda.
* **Cliques** em (640,360), (1000,660), (1060,690), (300,650): nenhum pixel muda.
* **`GLST` empurrado pelo servidor** 1 s depois do `USER` (probe): o cliente recebe, responde
  `UDP ECHO`, e a tela não muda.

### O achado que muda o diagnóstico: depois do `USER` o cliente **entra no lobby**

Não é a tela de login que está travada. No mesmo frame em que a UI vira `5adf06f0`, o log do
cliente mostra a entrada do lobby:

```
17:25:32 GM: GameManager listening on port 39983           <- GameManager do jogo (host local)
         [http] GET 127.0.0.1:443 /nucleus/entitlements/1 -> 200 (994 bytes)
         [http] GET 127.0.0.1:443 /nucleus/wallets/1      -> 200
         [http] GET 127.0.0.1:443 /ofb/products           -> 200
         [http] GET 127.0.0.1:443 /relationships/roster/nucleus:1 -> 200
         [http] POST /relationships/status/nucleus:1      -> 200
```

Ou seja: front end logado, persona autenticada, Theater autenticado, Magma respondendo tudo. O que
**não** sai é o pedido da lista de servidores: o cliente nunca manda `GLST`, `GDAT` nem `EGAM`
(confirmado no `fesl.log` desta rodada e nas 7 rodadas anteriores). Como `GDAT`/`EGAM` são os que
levam ao "entrar no jogo", é aí que o fluxo para — e não é protocolo do Theater, é a tela de lobby
que não chega a montar a lista nem o botão de jogar.

## 4. O que fica para o próximo card

1. **Tela de lobby (`5adf06f0`/`cbd14c8b`)**: ela não reage a hover, clique nem tecla, e o render
   está incompleto — retrato em faixas, "PocHoro" (glifos trocados), linhas coloridas soltas. O
   suspeito número 1 é o caminho de desenho do menu do lobby (`Meme`/`FlashMenu`), não a rede.
   A pista de ouro: os desenhos de UI têm `raw x` até 20479,5 (16x de 1280) no `[ui-space]` — há
   um fator de escala inconsistente entre as camadas.
2. **Quem pede a lista**: mapear no exe quem chama o `GLST` (o caso existe em `0x907ad9`, no
   dispatcher do Theater) e que condição de UI o dispara. Alternativa: `pnow/Start` no FESL.
3. Só depois disso faz sentido servir `GDAT`/`EGAM` de verdade e apontar para um game server.

## 5. Knobs e comandos usados

```
BFH_MOUSE="<frame>:move|x,y;<frame>:click|x,y"   injetor de mouse (frame boundary)
BFH_MOUSE_LOG=1                                  loga o que foi despachado
BFH_KEYS="<frame>:down:0x1c,<frame>:up:0x1c"     injetor de teclado (DIK)
GLDUMP="f1,f2,..." GLDUMPDIR=<dir>               PNG por frame
DSET=1                                           dataset do front end
nice -n 19 timeout 210 /tmp/bfh-crt ./bfheroes.exe
```

Probe isolado (não toca no backend): `/tmp/r40/theater_probe.py` em 18290 + `iptables -t nat`
`OUTPUT REDIRECT` de 18275; `PUSH=glst|glst_pre|none`.
