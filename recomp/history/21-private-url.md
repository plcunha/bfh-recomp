# 21 — URL privada do POC BottleShip/BFH (para medir fps com GPU real)

**Data:** 2026-11-17 · **Host:** VPS de produção (`pls.software`) · **Escopo:** só o protótipo
`bfheroes.exe` original no BottleShip. Produção do BFH 0.21.1 não foi tocada.

**URL (abrir no Chrome do Mac):**

```
https://pls.software/bfh-poc-c967a6352558c694/
```

Usuário: `joao`. A senha está em `/root/bfh-work/poc-private.env` (`BFH_POC_PASS`) — não é
reproduzida aqui, nem em log, nem em label legível: o Traefik recebe só o hash (apr1, arquivo
`/root/bfh-poc/conf/.auth`, modo 600).

---

## 1. Sumário

O protótipo está publicado numa URL privada, atrás de basicAuth, servindo um **build de
produção estático** do BottleShip (`vite build`, `base: "./"`) e o bundle do jogo (693 MB) pelo
mesmo caminho autenticado. O HLE `winhttp` e o relay FESL/Theater/Magma que hoje apontam para
`127.0.0.1`/`10.9.9.9` na VPS passaram a ser alcançados **pela mesma origem** da página
(`/bfh-poc-<slug>/relay/...`), sem abrir porta nova na internet.

Verificado de ponta a ponta: um Chromium (único, `nice 19`, display virtual) abriu a URL
pública, respondeu ao desafio de basicAuth, o jogo bootou pelo bundle servido por HTTPS, o
login foi feito com token real do Magma obtido **pelo relay**, o FESL conectou **pelo relay**
(WebSocket, HTTP 101 no access log), e o **menu principal apareceu** — comprovado pelo
discriminador do lado servidor (`RX acct/NuLoginPersona`) e por captura da superfície D3D9.

O fps do menu na VPS (SwiftShader, sem GPU) ficou em **4,8–5,7**; é exatamente esse número que
a GPU do Mac deve deixar para trás.

---

## 2. O que está no ar

### 2.1 Entrada (Traefik) — só adição, nada existente alterado

Container `traefik-global`, rede `traefik_proxy` (gateway `172.18.0.1`), cert resolvido pelo
resolver `global` já existente.

| Item | Valor |
|---|---|
| router | `bfh-poc` — `Host(\`pls.software\`) && PathPrefix(\`/bfh-poc-c967a6352558c694\`)`, entrypoint `websecure`, TLS `true`/`global`, prioridade `200` |
| middlewares | `bfh-poc-strip` (stripPrefix do slug) → `bfh-poc-auth` (basicAuth) → `bfh-poc-headers` |
| headers | `Cross-Origin-Opener-Policy: same-origin`, `Cross-Origin-Embedder-Policy: require-corp`, `Cross-Origin-Resource-Policy: same-origin` |

Routers/containers existentes (`bfh`, `bfh-authority`, `portfolio`, `plfy`, `traefik`)
intocados: `bfh-pls-software` continua `Up (healthy)` e `https://pls.software/bfh/` responde
200 (checado depois do deploy).

### 2.2 Origem (container `bfh-poc`)

`nginx:alpine`, `--memory 256m --memory-swap 256m --cpus 0.5 --restart unless-stopped`,
7,5 MiB em repouso. Monta:

| host | container | modo |
|---|---|---|
| `/root/bfh-poc/site` (launcher + `app/`) | `/srv/site` | ro |
| `/root/bfh-work/bottleship-games` (`bfh.wgb`) | `/srv/games` | ro |
| `/root/bfh-poc/conf/default.conf` | `/etc/nginx/conf.d/default.conf` | ro |

Rotas internas (depois do stripPrefix):

- `/` → launcher com instruções (Chrome desktop, aceleração, fps, PLAY NOW);
- `/app/` → build estático (25 MB, `base: "./"`, hashes nos assets);
- `/__wgb/?path=bfh.wgb` → o bundle, com **Range real** (206) direto do disco, sem cópia
  (o 693 MB não foi duplicado; só o diretório é montado). Nome validado por regex; traversal
  (`?path=../../etc/passwd`) → 403;
- `/relay/` → relay socket.io (polling + WebSocket);
- `/relay/magma/` → bridge HTTP do Magma;
- `/app/relay/…` → os mesmos dois destinos, porque é o caminho que o worker deriva da própria
  URL (ver §4.3).

### 2.3 Rede do jogo (mesma origem, sem porta pública nova)

| peça | bind | por quê |
|---|---|---|
| relay LAN (`bun packages/lan/src/cli.ts --config conf/lan-relay.json`) | `172.18.0.1:9101` | gateway da `traefik_proxy`; só o bridge do Docker alcança |
| bridge HTTP do Magma (cópia do `magma_http_bridge.py` com bind no gateway) | `172.18.0.1:9100` | idem; encaminha verbatim para o Magma POC em `127.0.0.1:443` |

`ufw` recebeu duas regras restritas (`in on br-4de56aa638e5 from 172.18.0.0/16 to 172.18.0.1
port {9100,9101}`) — nenhum `ALLOW Anywhere`, nada escutando em IP público.

O relay foi subido com a **mesma config de rotas** do POC (`zovix.ddns.net`/hosts EA →
`10.9.9.9`, portas 18270/18275/443/80 → `127.0.0.1:18270/18275/443/80`) e
`allowedOrigins: ["https://pls.software"]`. Backends reaproveitados sem alteração de contrato:
`fesl_poc.py:18270`, `theater_poc.py:18275`, `magma_https.py:443`.

Ambos rodam sob `bfh-poc-backend.service` (systemd, `Restart=always`, `Nice=19`) — sobrevivem a
reboot e a queda de processo, e o container tem `unless-stopped`.

---

## 3. Testes na VPS (evidência bruta em `out/21-curl.txt`)

```
URL base: https://pls.software/bfh-poc-c967a6352558c694/
launcher                    com-auth=200  sem-auth=401
app index                   com-auth=200  sem-auth=401
app js                      com-auth=200  sem-auth=401
wasm engine (v86.wasm)      com-auth=200  sem-auth=401
wgb (range 0-1023)          com-auth=206  sem-auth=401
relay health                com-auth=200  sem-auth=401
socket.io handshake         com-auth=200  sem-auth=401
magma token                 com-auth=200  sem-auth=401
```

Headers no launcher (idênticos nos assets):

```
HTTP/2 200
cross-origin-embedder-policy: require-corp
cross-origin-opener-policy: same-origin
cross-origin-resource-policy: same-origin
```

O 206 prova o contrato que o loader exige: `content-range: bytes 0-1023/693453537`,
`accept-ranges: bytes`. O WebSocket do relay subiu de verdade — no access log do nginx:
`GET /relay/socket.io/?EIO=4&transport=websocket&sid=… → 101`.

Uso medido durante a sessão de teste: **934 requisições Range ≈ 926 MB** do bundle (streaming
sob demanda, sem download integral) e **110 chamadas** ao Magma pelo relay.

---

## 4. Teste do navegador (VPS, um Chromium, `nice 19`)

### 4.1 Como foi feito

Chrome 151 num display virtual (`Xvfb :99`), flags de WebGPU por software
(`--enable-unsafe-webgpu --enable-features=Vulkan --use-angle=vulkan --enable-unsafe-swiftshader`),
perfil novo. `--headless=new` **não** foi usado de propósito: neste container o compositor
headless não apresenta canvas WebGPU (achado do §4 do relatório 17) — com Xvfb o compositor é
real e a captura de superfície é válida. O basicAuth foi respondido como um browser faz: um
desafio (`Fetch.authRequired`) → credencial em cache → o resto da sessão é tráfego normal.

### 4.2 Resultado (run limpo, `out/21-run.json`)

| marco | tempo |
|---|---|
| launcher renderizado (após o 401) | 2,6 s |
| app aberto (`crossOriginIsolated: true`, SAB, WebGPU) | 5,6 s |
| **1º frame do guest** | **50,2 s** |
| **tela de herói** (`RX acct/NuLogin` no backend) | **70,0 s** |
| **MENU PRINCIPAL** (`RX acct/NuLoginPersona`) | **130,9 s** |

`crash: null`, `gpuErrors: 0` (nenhum device lost, nenhum erro de WGSL).

Fps do menu medido por contador de `Present` (janelas de 20–25 s): **4,8** e **5,7**. Sem GPU
real, isso é raster em SwiftShader — o mesmo teto que os relatórios anteriores já atribuíam a
raster, não a emulação.

### 4.3 Cadeia que provou o relay (log do backend)

```
04:43:44 RX fsys/Hello                     clientString 'bfwest-pc'
04:43:44 RX acct/NuLogin                   encryptedInfo 'POC-TOKEN-0001'   ← token veio do Magma via /relay/magma
04:43:45 RX acct/NuGetPersonas / NuGetAccount
04:43:45 RX rank/GetStats (c7 farm… 11 chaves)
04:51:46 RX acct/NuLoginPersona            {'name': 'POCHero'}              ← menu liberado
```

O token `POC-TOKEN-0001` é o que o `magma_https.py` emite; o guest o obteve por
`https://pls.software/bfh-poc-<slug>/relay/magma/nucleus/authToken` — ou seja, **nenhum**
`127.0.0.1` do Mac foi usado.

### 4.4 Captura visual

- `out/21-menu.png` (800×600, 806 KB de PNG, 70336 cores, 96,6 % de pixels não-pretos):
  HUD do **menu principal** — `Home · My Stuff · Store · Friends · Options · PLAY NOW · Play
  Tutorial · Battlefunds`.
- `out/21-hero.png`: tela de escolha de herói (o passo anterior, para comparação).
- `out/21-fps-overlay.png`: captura do espelho de tela (966×725) com o **overlay de frame time
  do BottleShip** legível (`255.8ms`, `min`, `Last`, eixo `0-20`). Ressalva honesta: neste
  container o espelho não traz os pixels do jogo (só o overlay) — por isso a prova visual do
  menu é a captura da superfície D3D9, e a do overlay é esta.

---

## 5. Mudanças no fork (todas pequenas, justificadas pelo deploy)

O build não podia depender de "está na raiz do domínio". Cada mudança remove uma suposição:

| arquivo | mudança |
|---|---|
| `vite.config.ts` | `base: process.env.BS_BASE ?? "/"` — base por build (usei `./`) |
| `src/asset-url.ts` *(novo)* | resolve arquivos de `public/` a partir da URL do próprio módulo (`<app>/assets/…` → `<app>/…`); dev continua no caminho literal |
| `emulator.worker.ts`, `dxt-kernel.ts`, `aot-cache.ts`, `unpack-*.ts`, `installer-opfs.ts`, `wgb-build.ts`, `video-engine.ts`, `games-catalog.ts`, `deployment-config.ts`, `SettingsAboutSection.tsx`, `GameSelectScreen.tsx` | usam `appAssetUrl(...)` no lugar de `"/v86.wasm"`, `"/dxt-kernel.wasm"`, `"/bios/…"` etc. Sem isso o emulador não boota sob prefixo (404 fora do mount, sem mensagem clara) |
| `src/worker/modules/winhttp.ts` | `sameOriginMount()`: quando o worker roda de um bundle (`…/assets/x.js`), todo host roteado vira `<app>/relay/magma<path>`; no dev continua `127.0.0.1:8080` |
| `src/worker/net/relay-link.ts` | aceita mount no `serverUrl` e usa `path: <mount>/socket.io` |
| `src/network-config.ts` | permite caminho no `lanServer` (proxy reverso), sem query/credenciais |
| `src/worker/runtime/filesystem/wgb-cache-policy.ts` | rota de disco (`/__wgb/`, `/wgb`) casa pelo **último segmento**: sob prefixo o bundle continuaria sendo "remoto" e seria copiado inteiro para o OPFS |
| `src/app/App.tsx` | `?stats=1` liga o overlay de fps no boot (e empurra o estado ao worker quando ele fica `ready`) |

`bun run typecheck` limpo (`tsgo -p tsconfig.json --noEmit`, exit 0). Nada disso altera o
comportamento de um build servido na raiz.

---

## 6. Como usar (Mac do João)

1. Abrir `https://pls.software/bfh-poc-c967a6352558c694/` no **Chrome desktop**; usuário
   `joao`, senha em `/root/bfh-work/poc-private.env`.
2. Ler a página de instruções e clicar **Iniciar o POC** (o botão monta a URL com os
   parâmetros: bundle, relay, sala e overlay de fps — não precisa digitar nada).
3. Esperar: ~1 min até a tela de herói, ~2–3 min até o menu. **Clicar na linha do herói**
   (`POCHero`) para entrar no menu.
4. **FPS** no canto superior direito do canvas (overlay do BottleShip: janela de 148 frames,
   tempo de frame e gráfico).
5. Para medir mapa: **PLAY NOW!** + marcar **Play Tutorial** → o cliente hospeda Seaside
   Skirmish; o loading do mapa leva alguns minutos (é I/O de textura do guest, não rede).

Atenção: aceleração de hardware ligada é obrigatória (`chrome://gpu` deve mostrar WebGPU
habilitado). Sem isso a página avisa e não inicia.

---

## 7. Operação

```bash
# origem estática (já persistente)
nice -n 19 /root/bfh-poc/start.sh            # recria o container bfh-poc (labels + mounts)
docker logs -f bfh-poc                       # access log (auth, 206, relay)

# backends (systemd)
systemctl status bfh-poc-backend             # relay :9101 + bridge :9100 no gateway do docker
journalctl -u bfh-poc-backend -f

# teste automatizado (sobe Chrome sob Xvfb, roda o caminho até o menu)
/root/bfh-poc/launch-chrome.sh
POC_URL=… POC_USER=… POC_PASS=… nice -n 19 bun /root/bfh-poc/drive2.mjs --minutes=14
```

Remover tudo, se precisar: `docker rm -f bfh-poc; systemctl disable --now bfh-poc-backend;
ufw delete allow in on br-4de56aa638e5 from 172.18.0.0/16 to 172.18.0.1 port 9101 proto tcp`
(idem 9100). Nenhum outro container é afetado.

Disco usado: **~320 MB** (`dist-poc` 25 MB + `/root/bfh-poc` 297 MB, incluindo perfil de teste
e capturas) — o bundle de 693 MB não foi copiado.

---

## 8. Limites conhecidos

1. **`--headless=new` não serve para este jogo** neste host (canvas WebGPU não compõe). O teste
   usou Xvfb + Chrome normal, que é o caminho que produz captura válida.
2. **Espelho de tela sai preto** neste container; a evidência visual é a superfície D3D9
   (`d3d9Split`) e o overlay vem do espelho. No Mac, com GPU, os dois devem coincidir.
3. **Fps daqui não é o fps do Mac**: 4,8–5,7 é SwiftShader em CPU. O número do Mac é o que vale.
4. **Relay é obrigatório**: se `bfh-poc-backend` cair, o cliente mostra "Unable to connect.
   (11001)" — o jogo não reconecta sozinho; basta recarregar a página.
5. Esquivar o basicAuth do WebSocket não foi necessário: o Chromium reusa a credencial em
   cache no handshake (provado pelo `101` no log).
6. `PLAY NOW` + tutorial leva ao mapa (comportamento já medido nos relatórios 19/20); **não**
   foi refeito nesta tarefa porque o objetivo era abrir o menu pela URL pública.

---

## 9. Re-verificação independente (continuação, 2026-11-17 05:09–05:20)

Nada foi alterado nesta passagem: o deploy já estava de pé. O que foi feito aqui é a
**reexecução integral da verificação**, para que o veredito não dependa do log da sessão
anterior.

### 9.1 Estado do deploy, reconferido agora

| item | medido |
|---|---|
| `bfh-poc` | `Up`, `nginx:alpine`, `Memory=256 MiB` / `MemorySwap=256 MiB` / `NanoCpus=0.5e9` / `unless-stopped`, **7,5 MiB** em repouso, 0 % de CPU ocioso |
| `bfh-poc-backend` | `active`, `Restart=always`, `Nice=19` |
| binds | `172.18.0.1:9101` (relay, bun) e `172.18.0.1:9100` (bridge Magma) — **nenhum** em `0.0.0.0` |
| `ufw` | só duas regras restritas `from 172.18.0.0/16` na interface do bridge; nenhum `ALLOW Anywhere` novo |
| produção BFH 0.21.1 | `bfh-pls-software` `Up (healthy)`, `https://pls.software/bfh/` → **200** (intocada) |
| disco | `/root/bfh-poc` 298 MB + `dist-poc` 25 MB (bundle de 693 MB não copiado), bem abaixo do teto de +2 GB |

### 9.2 Matriz HTTP reexecutada (`out/21b-curl.txt`)

```
rota                             com-auth   sem-auth
launcher                         200        401
app index                        200        401
app js (assets/index-CtsUars-.js) 200       401
wasm engine (/app/v86.wasm)      200        401
wgb (range 0-1023)               206        401
relay health                     200        401
socket.io handshake              200        401
magma token                      200        401
path=../../etc/passwd            403        —
```

Headers no launcher **e** no 206 do bundle:

```
cross-origin-embedder-policy: require-corp
cross-origin-opener-policy: same-origin
cross-origin-resource-policy: same-origin
content-range: bytes 0-1023/693453537
```

### 9.3 Run novo no Chromium, pela URL pública (`out/21b-run.json`, `out/21b-run.log`)

Um único Chrome (`nice 19`, Xvfb :99), caminho completo a partir da página pública:

| marco | tempo |
|---|---|
| desafio de basicAuth respondido → launcher | 2,5 s |
| app aberto (`crossOriginIsolated: true`, SAB, `navigator.gpu` ok) | 5,6 s |
| 1º frame do guest | 55,4 s |
| tela de herói (`RX acct/NuLogin`) | 76,6 s |
| **MENU PRINCIPAL** (`RX acct/NuLoginPersona` + `rank/GetStats`) | **128,8 s** |

`crash: null`, `gpuErrors.total: 0`. O cliente seguiu vivo no menu depois do run
(`present` continuou avançando, `report.present = 745`).

### 9.4 Prova visual

- `out/21b-menu-rerun.png` — superfície D3D9 do **menu principal**, aba `My Stuff`, com a barra
  `Home · My Stuff · Store · Friends · Options · PLAY NOW!` e `POC Hero` / `0 / 6.000` / `BF 0`.
- `out/21b-overlay-rerun.png` — frame composto 966×725 com o **overlay de fps do BottleShip**:
  `FPS 4`, `ft 233.4ms`, `1% 2`, `min 2`, `148f 34.5s` e o gráfico de frame time.
  O overlay entra sozinho porque o launcher monta a URL com `&stats=1` (conferido no
  `index.html` e no `App.tsx`: `statsOverlayEnabled` inicial = `?stats=1`).

Ressalva honesta: o `d3d9Split` disparado 6 s após o clique na persona ainda pegou o frame
anterior (tela de herói) — `out/21b-first-capture.png`. A captura refeita com o menu já
assentado mostra a barra de navegação, e a prova de estado continua sendo o backend
(`NuLoginPersona` seguido de `rank/GetStats` do personagem), não a semelhança da imagem.

### 9.5 Relay pela mesma origem, reconferido no access log

```
GET  /relay/socket.io/?EIO=4&transport=websocket&sid=… → 101   (X-Forwarded-For: IP público)
POST /app/relay/magma/relationships/status/nucleus:1   → 200   (caminho derivado da URL do worker)
```

Acumulado no container: **7 handshakes 101** e **1004 respostas 206** do bundle. O log também
registrou um cliente externo real (Chrome 157) abrindo a URL e chegando ao login FESL — o
caminho não depende do meu harness.

Disco da re-verificação: +3 PNGs e dois JSON, ~1 MB.

---

## 10. Login e cliques (sessão de 05:30–07:20, 2026-11-17)

Os dois defeitos relatados pelo dono (login intermitente na recarga; nenhum clique do menu
funcionando) foram reproduzidos, diagnosticados e corrigidos. **Três recargas seguidas pela URL
pública chegaram ao menu** e, na mesma sessão, cliques reais marcaram *Play Tutorial* e levaram ao
loading do **Seaside Skirmish**.

### 10.1 O que a recarga que falhou mostrou

Log do FESL (`poc/fesl.log`, 05:24:34 local = 08:24:34 UTC):

```
05:24:34 == connection from ('127.0.0.1', 37842)
05:24:34 TLS handshake OK version=(3,0)        ← ProtoSSL do cliente
05:24:34 RX fsys/Hello  {'clientString': 'bfwest-pc', ...}
05:24:34 RX fsys/MemCheck (ignorado pelo servidor)
05:24:42 … 05:25:14  TX push fsys MemCheck ×5, todas respondidas
05:25:15 !! client … TLSAbruptCloseError       ← o CLIENTE fechou o TLS
```

e, no mesmo intervalo, **nenhuma** linha `acct/NuLogin` no FESL e **nenhuma** requisição a
`/relay/magma/nucleus/authToken` no access log do nginx. Ou seja: o cliente parou no meio do
login, antes da etapa HTTP, e ~41 s depois desistiu → `Unable to connect (1002)`.

### 10.2 Causa A1 — o túnel do jogo morria na troca de transporte do relay

O `relay-link` subia em **long-polling** e deixava o engine.io fazer *upgrade* para WebSocket
alguns segundos depois. A sessão socket.io é o que carrega os fluxos TCP do guest (FESL/Theater),
e a correlação no access log é de **um segundo**:

```
08:25:15  GET /relay/socket.io/?EIO=4&transport=websocket&sid=-Khls… → 101   (upgrade)
05:25:15  !! client … TLSAbruptCloseError  /  closed                        (túnel FESL morre)
```

Recarga que deu certo (08:27:49), o socket já estava em WebSocket em 3 s e o token saiu em
08:28:39. O cliente é um state machine de 4-5 fps: quando o túnel cai no meio do login, ele
aborta o fluxo inteiro — e a requisição do token simplesmente nunca acontece.

**Correção:** `src/worker/net/relay-link.ts` abre **WebSocket direto**
(`transports: ["websocket","polling"]`, `upgrade: false`) — o polling fica como fallback de rede,
mas não existe mais troca de transporte no meio da sessão. Confirmado no nginx: as conexões
novas são `GET /relay/socket.io/?EIO=4&transport=websocket` (sem `sid`), enquanto as antigas
eram `transport=polling` → `&transport=websocket&sid=…`.

### 10.3 Causa A2 — o FESL não tinha dono de sessão

O `fesl_poc` respondia `NuLogin` para qualquer cliente, sem noção de "esta persona já está
logada". Numa recarga o browser nunca manda `Goodbye`, então a sessão antiga continuava viva:
dois donos da mesma conta, o segundo login derrubava o primeiro (o erro **1000** que o dono viu)
e o cliente novo ficava numa sessão que não era dele.

**Correção:** `poc/fesl_poc.py` agora tem tabela `token → (persona, userId)` e um **takeover**:
`NuLogin` da mesma persona fecha a sessão anterior (shutdown+close) e mantém a nova; `finally`
libera o registro. Teste de protocolo (`poc/fesl_relogin_test.py`, duas conexões TLS reais com o
mesmo token):

```
[relogin] A personas: [('acct','NuGetPersonas','POCHero')]
[relogin] B: connected (same account) → nlogin NuLogin, personas POCHero
[relogin] A after B login: CLOSED(TLSClosedConnectionError) (drained 0B)
RESULT new_session_ok=True old_session_dropped=True
```

Para poder testar sem derrubar o herói do dono, o Magma POC passou a escolher a persona por um
hint no `Accept-Language` (`poc-test` → `POC-TOKEN-0002`/`POCTest`); o Chrome do João (pt-BR)
continua `POCHero`. É afordância de teste, não muda o fluxo do jogo.

### 10.4 Causa B — todo clique real caía 14/52 px fora do alvo

O browser publica o ponteiro no espaço da **superfície apresentada** (o canvas mostra a
superfície 1:1). O HLE roteia por **coordenadas de tela**. Em BFH a superfície D3D é a janela
`BFHeroes (v1.42…)` (hwnd 65538), cuja área cliente fica em **(14,52)** dentro do popup
`Battlefield - Heroes` (65537):

```
hwnd 65537  BFHeroes.Frame        x=0  y=0   w=800 h=600
hwnd 65538  BFHeroes (v1.42…)     x=14 y=52  w=800 h=600   ← superfície D3D, ativa/focada
```

Antes: clique em (576,180) da imagem → `WM_LBUTTONDOWN` em 65538 com lParam **(562,128)** — 52 px
acima. Na faixa superior caía no 65537, cujo WndProc só faz `SetCapture`+`MoveWindow` (arrasta a
janela). Depois da correção, o mesmo clique chega com lParam **(576,180)**, medido em `wmTrace`:

```
wmTrace: WM_LBUTTONDOWN hwnd=65538 lParam=11797056 x=590 y=232   → client (576,180)
```

**Correção:** `src/worker/core/present-surface.ts` (novo) registra a janela em que o device D3D
apresenta (`hFocusWindow`/`hDeviceWindow` no `CreateDevice`/`Reset` e `hDestWindowOverride` no
`Present`); `runtime/input/input-manager.ts` soma a origem dessa janela ao ponteiro publicado
pelo host (superfície→tela) e faz a conversão inversa nos caminhos sintéticos do harness — as
receitas antigas (`move 590 232` etc.) continuam valendo, e `getPublishedPointer()` devolve tela.

Junto: **overlay de fps movido** de canto superior direito (onde cobria o PLAY NOW) para o canto
**inferior esquerdo**, margem 12 px, em `backends/webgpu/webgpu-backend.ts`.

### 10.5 Provas desta sessão

**3 recargas seguidas, URL pública, clicks reais (`poc/run_all.mjs`, `out/22-verify.json`):**

| recarga | tela de herói | cliques no herói | `NuLoginPersona` | menu na tela (diff vs herói) |
|---|---|---|---|---|
| 1 | 70,0 s | 5 | sim | **sim** (0,512) |
| 2 | 74,1 s | 5 | sim | **sim** (0,513) |
| 3 | 74,0 s | 5 | sim | **sim** (0,511) |

O "menu na tela" é o discriminador de pixel (o `NuLoginPersona` chega ~20-60 s antes de o menu
substituir a tela de herói a 5 fps), não semelhança visual.

**Menu → Play Tutorial → PLAY NOW → loading (`poc/finish2.mjs`, sessão única):**

```
calibration try 1: k=(1.212,1.206) o=(214.5,142.1) err=0.5px
click guest(576,180) ×5 → persona true → menu true {"ratio":0.511}
tutorial box = 0.3 (UNCHECKED → clicking)
tutorial box after click = 145.8        ← caixa marcada (vazia ≈127.6, marcada ≈145.8)
PLAY NOW: pnow/Start 24 → 24 (TUTORIAL PATH)
```

`pnow/Start` **não** sai no FESL com o tutorial marcado — é o próprio cliente hospedando o
match. As capturas batem com a referência do relatório 39:

| captura | vs menu principal | vs `out/39-loading-seaside.png` |
|---|---|---|
| `poc/evidence/f2-menu.png` | 0,026 | 0,764 |
| `poc/evidence/f2-playnow.png` | 0,011 | 0,764 |
| `poc/evidence/f2-loading-a.png` | 0,763 | **0,027** |
| `poc/evidence/f2-loading-b.png` | 0,763 | **0,026** |

**Cliques que funcionam (todos por `Input.dispatchMouseEvent` reais, nenhum pelo harness):**

| alvo | ponto no guest | efeito medido |
|---|---|---|
| linha do herói | (576,180) | `acct/NuLoginPersona` no FESL → menu |
| PLAY NOW | (710,74) | tela trocada (93 % dos pixels) → matchmaking |
| Cancel | (477,393) | volta ao menu (0,008 de diferença) |
| Play Tutorial | (669,67) | caixa 127,6 → 145,8 |
| aba da barra superior | (240,40) | seção inteira trocada (34,8 % dos pixels; `evidence/tab-240-40.png`) |

Ressalva honesta: o rótulo daquela aba não foi lido na captura (o `tesseract` não roda com o
emulador ocupando as 4 vCPUs — medido antes, relatório 20). O que está provado é que o clique
real aciona a barra e troca a seção; **não** afirmo que a aba é "My Stuff".

### 10.6 O que continua frágil (e como o teste lida)

1. **O clique no herói é flaky no cliente**, não no mapeamento: a mesma coordenada que abre o
   menu na 2ª tentativa falha na 1ª. O `run_all`/`finish2` insistem até 5-6 vezes, com movimento
   novo a cada tentativa (o Flash ignora o clique quando o ponteiro não *entrou* no botão).
2. **A tela de menu demora** 20-60 s para substituir a de herói a 5 fps; o teste espera por
   pixel, não por mensagem do backend.
3. **Não foi provado** o mecanismo exato que impede a requisição do token quando o login já está
   degradado: o que se mediu é a sequência (Hello → MemCheck → nada → TLS fechado pelo cliente) e
   a correlação de um segundo entre a morte do túnel e o upgrade de transporte. A correção
   removeu o gatilho correlacionado (transporte estável) e o dono de sessão — 3/3 recargas é o
   resultado, não uma prova de teoria única.

### 10.7 Operação (reproduzível)

`/root/bfh-poc/start-backend.sh` agora sobe e supervisiona **os cinco** processos — antes ele
subia só relay+bridge e FESL/Theater/Magma viviam como processos manuais (morriam no reboot):

```bash
systemctl restart bfh-poc-backend      # FESL 18270, Theater 18275, Magma 443, relay 9101, bridge 9100
tail -f /root/bfh-work/poc/fesl.log    # RX fsys/Hello, acct/NuLogin, account=…, NuLoginPersona
grep '^\[lan\]' /root/bfh-poc/relay.log  # + / - por clientId, takeover, motivo do disconnect
```

Repetir o teste (um Chromium `nice 19`, perfil próprio, display :99):

```bash
bun /root/bfh-work/poc/run_all.mjs --reloads=3    # 3 recargas → menu, aba, PLAY NOW
bun /root/bfh-work/poc/finish2.mjs                # sessão única: herói → menu → tutorial → loading
./venv/bin/python /root/bfh-work/poc/fesl_relogin_test.py POC-TOKEN-0001
```

Fork: `bun run typecheck` limpo e build `BS_BASE=./ bunx --bun vite build --outDir dist-poc`
publicado em `/root/bfh-poc/site/app`. Arquivos tocados: `core/present-surface.ts` (novo),
`modules/d3d9/device.ts`, `runtime/input/input-manager.ts`, `backends/webgpu/webgpu-backend.ts`,
`net/relay-link.ts`, `packages/lan/src/server.ts` (log de conexão/recusa/takeover). Backend:
`poc/fesl_poc.py`, `poc/magma_https.py`, `poc/fesl_relogin_test.py` (novo),
`/root/bfh-poc/start-backend.sh`. BFH 0.21.1 (`bfh-pls-software`) segue `Up (healthy)` e
`https://pls.software/bfh/` responde 200; disco: `dist-poc` 25 MB + perfil de teste 272 MB +
capturas 254 MB (perfil antigo de 906 MB removido).

---

## 11. Segunda passagem: ExitProcess ao jogar, e o que faltava do login (2026-11-17 06:40–08:20)

Continuação da sessão acima. O dono reportou às 05:30 que **os cliques já funcionam** no Chrome do
Mac, mas que ao clicar para jogar o jogo fecha com
`Game exited — The process called ExitProcess (code 0), last call kernel32:ExitProcess`. A causa
conhecida para esse sintoma (skill `bottleship-bfh`) é o prefixo long-path `\\?\` no VFS. Esta
passagem verificou isso no **build de produção**, corrigiu dois elos que ainda estavam frágeis e
refez a prova de ponta a ponta.

### 11.1 O bundle servido tem a correção do `resolvePath`? Sim — e o maplist/Levels estão lá

Código: `resolvePath()` em `src/worker/runtime/filesystem/vfs.ts` descarta `\\?\`/`\\.\`
(remontando UNC) antes da letra de unidade. Isso está **no worker minificado que o container serve**
(`dist-poc/assets/emulator.worker-Dx5Pq23S.js`, deploy 06:10, lido no offset 522887):

```
resolvePath(e){let t=e.trim().replace(/\\//g,`\\`);/^\\\\\\\\[?.]\\\\/.test(t)&&(t=t.slice(4),/^UNC\\\\/i.test(t)&&(t=`\\\\\\\\${t.slice(4)}`));…
```

Runtime do build de produção (harness sobre o worker real, não dev server):

| caminho pedido (forma do engine) | resultado |
|---|---|
| `\\?\C:\mods` | existe, dir, **1 entrada** (`bfheroes`) — era 0 antes da correção |
| `\\?\C:\mods\bfheroes\Settings\maplist.con` | existe, **48 B**, `source=rom`, conteúdo `maplist.append "seaside_skirmish" "gpm_tut" 16` |
| `\\?\C:\mods\bfheroes\Levels` | existe, dir, **16 mapas** |
| `\\?\C:\mods\bfheroes\Levels\seaside_skirmish\Info\seaside_skirmish.desc` | existe, **601 B**, `source=rom` |

Inventário do `.wgb` servido (`bun tools/wgb.ts list bfh.wgb`, 693.398.243 B): **64 entradas** de
`rom/mods/bfheroes/Levels/…` (incluindo `seaside_skirmish/{client.zip 24,5 MB, server.zip 428 kB,
Info/seaside_skirmish.desc}`) e `rom/mods/bfheroes/Settings/maplist.con` (48 B). Ou seja: a cadeia
long-path → listagem vazia → *No maps in maplist* → `ExitProcess(0)` **não existe** neste build.

Ressalva medida: `fsList('C:\\')` ainda mostra um diretório literal `?`, sobra de uma execução
anterior à correção que ficou no overlay OPFS do perfil. É inerte (nada o lê) e não se reproduz num
perfil novo; fica registrado porque é o rastro do defeito antigo.

### 11.2 Dois elos do login que ainda estavam frágeis

**A) O takeover do FESL (§10.3) matava a conexão que o próprio cliente estava usando.** O cliente
abre mais de um socket (um para o fluxo `fsys`, outro para `acct`) e repete o login numa recarga;
fechar o socket perdedor no instante em que o novo autentica foi medido matando o login novo
1 s depois (`NuLogin` → `NuGetPersonas` → conexão fechada, três vezes em 40 s, sem pedir o token).
Correção em `poc/fesl_poc.py`: takeover **com janela de graça** (`RELOGIN_GRACE_S = 6.0`) — o novo
entra no registro imediatamente, o antigo é aposentado depois, e **só se o novo continuar vivo**;
se o novo morrer antes, a persona volta para o antigo. Teste:

```
[relogin] A personas: [('acct','NuGetPersonas','POCTest')]
[relogin] B: connected (same account) → nlogin NuLogin, personas POCTest
[relogin] A after B login: CLOSED(TLSClosedConnectionError)
RESULT new_session_ok=True old_session_dropped=True
fesl.log: (re-login: POCTest taken over from ('127.0.0.1', 36034); retiring it in 6.0s)
```

**B) O token podia vir do cache HTTP do browser.** `/nucleus/authToken` é credencial de uso único e
a resposta não tinha política de cache; uma segunda carga podia ser respondida pelo cache — e aí
**nenhuma requisição chega ao relay** (o que o dono viu como "a 2ª carga nunca pede authToken").
Correção em `/root/bfh-poc/conf/default.conf`, nas duas rotas do Magma (`/relay/magma/` e
`/app/relay/magma/`): `Cache-Control: no-store, max-age=0` + `Pragma: no-cache`. Verificado:

```
$ curl -D- .../app/relay/magma/nucleus/authToken
HTTP/2 200
cache-control: no-store, max-age=0
pragma: no-cache
```

Atenção operacional: `default.conf` é **bind-mount de arquivo**; editar no host não chega ao
container (o mount aponta para o inode antigo). A aplicação exige `bash /root/bfh-poc/start.sh`
(recria o container). O backend não mudou de forma: `start-backend.sh` continua supervisionando os
cinco processos e `systemctl restart bfh-poc-backend` é a recuperação.

### 11.3 3 recargas seguidas pela URL pública — cada uma pediu o token e chegou ao menu

Mesmo Chromium (`nice 19`, Xvfb :99, perfil reaproveitado = o caso real de recarga), básicaAuth
respondido como browser, herói `POCTest` (a conta do dono não é usada nem derrubada):

| recarga | tela de herói | cliques no herói | `authToken` no relay | `NuLoginPersona` | menu capturado |
|---|---|---|---|---|---|
| 1 | 70,4 s | 5 | 07:25:39 | 07:26:54 | `out/23-reload1-menu.png` |
| 2 | 70,7 s | 4 | 07:28:18 | 07:29:17 | `out/23-reload2-menu.png` |
| 3 | 88,1 s | 5 | 07:30:56 | 07:32:14 | `out/23-reload3-menu.png` |

`crash: null` nas três; `present` 406 / 292 / 346 no instante da captura. **3/3** — e o discriminador
é do servidor (linha do Magma para cada carga + `NuLoginPersona` no FESL), não a aparência da tela.
O `pnow/Start` fica em 24→26 nesta fase, ou seja, nenhuma dessas cargas entrou em matchmaking.

### 11.4 Cliques reais até o loading do mapa — e nenhum ExitProcess

Correção de uma coordenada do §10.5: **o "Play Tutorial" não está em (669,67)**. Na frontend de
produção ele só aparece no painel que **expande no hover** do botão PLAY NOW; o checkbox fica em
**(578,68)** da superfície. Clicar em (669,67) não marca nada (a caixa continua preta) e o
PLAY NOW seguinte vai para matchmaking — foi assim que a primeira tentativa desta passagem caiu em
"matchmaking: searching for a suitable game".

Caminho que funcionou, tudo por `Input.dispatchMouseEvent` reais (nada do harness):

| passo | ponto | efeito medido |
|---|---|---|
| aba superior | (210,40) | seção inteira trocada — **34,7 %** dos pixels |
| hover no painel de PLAY NOW | (730,42) | painel expande — **33,7 %** dos pixels; "Play Tutorial" aparece |
| Play Tutorial | (578,68) | caixa marcada (mudança local de 7,7 % na região da caixa) |
| PLAY NOW | (730,42) | `pnow/Start` **não** sai no FESL → o cliente hospeda o match |

Depois do PLAY NOW o cliente descarrega o `swiffplayer`, sobe o host in-process e a superfície vira
a tela de **loading**, estável a partir de ~19 s:

```
OCR do rodapé (out/23-loading-seaside.png): "Next Up … Skirmish) … Server hosted by … PRETZELS"
comparação com out/39-loading-seaside.png: 2,7 % de diferença
```

E o principal: **não houve `ExitProcess`**. Observação de 12 minutos sobre o loading
(`poc/watch-exit.mjs`, `out/ev23/watch.json`):

```
t+19s   present=653   (superfície já é o loading)
t+696s  present=1472
t+720s  no exit during the watch window      exitInfo: null
```

O caminho **sem** o tutorial também não sai: matchmaking real (`pnow/Start` + Theater `GDAT`/`EGAM`,
`EGAM: client 1 directed to game server 127.0.0.1:18567`) ficou 14 min vivo, `present` 581→3434,
`crash: null`. Comparação: a falha de `maplist` da sessão antiga matava o processo em segundos.

### 11.5 Estado do deploy depois desta passagem

| item | medido |
|---|---|
| `bfh-poc` | `Up`, `nginx:alpine`, recriado por `start.sh` (config nova: `no-store`) |
| `bfh-poc-backend` | `active`; FESL 18270, Theater 18275, Magma 443, relay `172.18.0.1:9101`, bridge `172.18.0.1:9100` |
| produção BFH 0.21.1 | `bfh-pls-software` `Up (healthy)`, `https://pls.software/bfh/` → **200** (intocada) |
| disco | `/root/bfh-poc` 294 MB + `dist-poc` 25 MB + `out` 142 MB (bundle de 693 MB não copiado) |

Artefatos desta passagem: `out/23-reload{1,2,3}-menu.png`, `out/23-menu-mystuff.png`,
`out/23-playnow-panel-hover.png`, `out/23-loading-seaside.png`, `out/23-flow.json`,
`out/ev23/watch.json` (sem overlay e sem crash em 12 min), `out/ev23/f{1,2,3}-menu.png`.
Ferramentas novas em `poc/`: `flow2.mjs` (3 recargas + cliques), `poc-drv.mjs` (CDP de um comando,
calibração pela geometria do canvas — a `inputSab` não existe no bundle de produção),
`play-attempt.mjs`, `watch-exit.mjs`, `nav.mjs`.

### 11.6 O que continua não provado

1. **A causa exata do `ExitProcess` no Mac do dono não foi reproduzida aqui.** O que está provado é
   que a causa *conhecida* (long-path → maplist vazio) está corrigida no build servido, que o host
   in-process chega ao loading do Seaside Skirmish **nesta** máquina, e que não houve saída em 12 min
   nem no caminho tutorial nem no matchmaking. Se o Mac ainda sair, o próximo dado útil é o
   `exit report` do próprio overlay (botão *Copy report*) — nele vem o `lastThunk`, a pilha e as
   chamadas recentes, que é o que separa "maplist" de qualquer outra saída limpa.
2. **A geometria do painel de PLAY NOW não é estável entre telas.** O checkbox só é clicável com o
   painel expandido (hover) e as coordenadas acima são as medidas nesta build de 800×600; qualquer
   mudança de layout invalida (669,67)/(578,68) — por isso os scripts verificam o efeito (pixel e
   `pnow/Start`) em vez de confiar na coordenada.
3. O clique no herói continua flaky (4–5 tentativas): é o cliente a 5 fps, não o mapeamento.
4. `out/23-reloads-SUPERSEDED.json` é lixo de um primeiro harness desta passagem: ele detectou a
   tela de herói pelo log (1,5 s, casando com a sessão FESL de **outro** cliente que estava na
   máquina) e por isso falhou as 8 tentativas de persona (`allMenus=false`). Não contradiz a §11.3 —
   a rodada válida é a do `flow2.mjs`, que só marca herói depois de `acct/NuLogin` do próprio load.
   O arquivo fica renomeado justamente para não ser lido como resultado.

PRIVADA-JOGAVEL
