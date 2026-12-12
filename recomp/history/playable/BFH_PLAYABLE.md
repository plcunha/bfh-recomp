# BFH jogável no BottleShip — ambiente + receita de entrada

**Verificado em 2026-12-03 nesta máquina** (4 vCPU, sem GPU, `d3d9` sobre WebGPU/SwiftShader).
Estado: emulador vivo, mapa renderizando (~1,1 fps medido agora), herói respondendo a teclado.

Caminho: **BottleShip** = HLE Win32/CRT/D3D9 + v86 (x86 real em WASM). Não é render lifted
(`bfh-runtime`/board `bfh-render` continua sem mundo: lá o x86 não executa e `d3dx9` é stub HLE).

---

## 1. Environment (ordem de subida)

```bash
# 1. display virtual + Chrome com WebGPU em software, CDP :9333
bash /root/bfh-work/poc/launch_bs.sh

# 2. Vite dev na 5174 — precisa das raízes de bundle
cd /root/bfh-work/bottleship
BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort

# 3. relay LAN de DEV na 9001 (o de produção mora na 9101 e NÃO serve)
cd /root/bfh-work/bottleship
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json

# 4. backend FESL/Teatro (login + host in-process)
cd /root/bfh-work/poc
./venv/bin/python fesl_poc.py --port 18270 --tls auto
./theater_poc.py --port 18275 ; ./magma_https.py 443 ; ./magma_http_bridge.py 8080
```

O harness atacha no Chrome já aberto:

```bash
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts <cmd>
```

### Preflight automatizado

```bash
bash /root/bfh-work/out/playable/preflight.sh   # sai 0 se o caminho está inteiro
```

Checa os 4 elos: bundle 206 pela rota do Vite, handshake engine.io na 9001, presença do relay de
produção na 9101 (aviso), e `present` do d3d9 avançando em 15 s (prova de que o guest desenha).
Rodado agora: `bundle 206` / `relay 9001 OK` / `present 4169 -> 4186` (17 frames/15 s ≈ 1,13 fps).

---

## 2. Os 3 elos que quebram (cada um custa uma sessão)

1. **Bundle tem de vir pela rota do Vite, não pelo sidecar.**
   `http://localhost:3001/wgb?path=…` → **403**, e `harness openWgb <caminho>` morre em
   `Bundle load failed`. Rota que serve:
   `http://localhost:5174/__wgb/bfh.wgb?path=%2Froot%2Fbfh-work%2Fbottleship-games%2Fbfh.wgb`
   → **206 Partial Content**, `Content-Range: bytes 0-1024/693453537` (693 MB, com ranges: o loader
   exige `content-range` + `accept-ranges`, e por isso `gzip` no proxy quebra o carregamento).

2. **Relay de dev na 9001, não o de produção na 9101.**
   O processo que "já está no ar" costuma ser `bfh-poc/conf/lan-relay.json` (`172.18.0.1:9101`,
   `allowedOrigins: https://pls.software`). Com ele o cliente morre em **"Unable to connect. (1002)"**.
   Dev correto: `poc/lan-gateway.json` → `127.0.0.1:9001`, `allowedOrigins: http://localhost:5174`,
   transports `[polling, websocket]`.
   **Os dois podem coexistir** — confirmar sempre *qual* está sendo usado, não "se há um relay".

3. **Config de rede vai na URL, não no manifest** (`src/network-config.ts`):
   `&lanServer=http://127.0.0.1:9001&room=bfh`. Sem esses params o 1002 volta.

---

## 3. Receita de entrada (medida, superfície 800×600, origem em (14,52))

```bash
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts move 590 232
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts clickHere 700     # herói      → client (576,180)
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts move 724 114
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts clickHere 700     # PLAY NOW   → client (710,62)
```

- `(724,114)` é o **único** ponto de PLAY NOW que funciona nesta build: **68%** de mudança de pixels.
- Testados e inertes: `(744,94)`, `(714,92)`, `(724,64)` → **≤2%** (ruído do fundo animado).
- Coordenada de tela = coordenada de superfície **+ (14,52)**; injetar coordenada de superfície
  acerta o popup `BFHeroes.Frame` (65537) e **arrasta a janela**, contaminando todas as medições.
- Clique do herói é flaky: precisa do cliente assentado (60–120 s depois da tela aparecer).
- Teclado só funciona como **hold**: `keyHold 87 2500` (W). `injectKeyTap` (down+up no mesmo tick)
  é invisível a 3–4 fps.

---

## 4. Prova de que está jogável (números medidos)

| Sinal | Medida |
|---|---|
| loading "Next Up — Seaside Skirmish" | `mean≈127`, ~87k cores (`loading_seaside.png`: 86.929 cores), estável |
| cutscene de entrada | 40–50% de mudança/frame (câmera andando) — **não** é o mapa |
| mapa parado | **1,49%** de mudança entre capturas com 60 s de intervalo |
| `keyHold 87 2500` (W) | **28,91%** de mudança → herói controlável |
| `d3d9.api.present` (agora) | 4169 → 4186 em 15 s ≈ **1,13 fps**; `drawIndexedPrimitive` 501.552 → 505.661 |
| superfície capturada via `d3d9Split` | 800×600, 86.664 cores, `crash: null`, `dllLoadFailures: []` |

Sobre o % de mudança: o número depende do **limiar** de diferença por pixel. Com limiar `L>12`
(mesmo par `mapa_antes` × `mapa_depois_W`) o valor sai **42,78%** em vez de 28,91%. Compare sempre
com a mesma metodologia — a conclusão ("mudou muito ≠ ruído") não muda, o número sim.

---

## 5. Artefatos

```
/root/bfh-work/out/playable/loading_seaside.png   800x600  loading "Next Up — Seaside Skirmish"
/root/bfh-work/out/playable/mapa_antes.png        800x600  mapa parado (baseline)
/root/bfh-work/out/playable/mapa_depois_W.png     800x600  após keyHold 87 (W)
/root/bfh-work/out/playable/preflight.sh          checagem dos 4 elos
/root/bfh-work/bottleship/logs/debug/live_now.png captura d3d9Split do estado atual (03/12 03:04)
```

Screenshot de canvas **não** serve como prova (WebGPU não compõe sem `/dev/dri`): `harness shot`
traz só o overlay de fps. A superfície real vem de
`harness d3d9Split '{"capture":"nome"}'` → `logs/debug/nome.png`.

---

## 6. Por que aqui funciona e no render lifted não

| | BottleShip (este caminho) | `bfh-runtime` (render lifted) |
|---|---|---|
| x86 | executado de verdade (v86/WASM) | não executado |
| `d3dx9` | **`d3dx9_29.dll` real** do jogo (`manifest.emulator.appDirDlls`) | HLE (stub) |
| D3D9 | HLE → WebGPU | reimplementado |

É o mesmo arranjo do NFSU2 web: x86 real + d3dx9 real + D3D9 em WebGPU. Por isso o mundo aparece
aqui e não lá.

---

## 7. Custos/limites conhecidos

- Mapa ≈ teto de **raster**, não de emulação: GPU SwiftShader ~298% de um núcleo, ~2,5 core·s/frame.
  Com GPU real o raster deixa de ser o teto.
- Guest ocioso no mapa consome ~3,4 de 4 vCPU: após a evidência, devolva a aba a `about:blank`.
- Não rode OCR/tesseract no mesmo host enquanto o emulador roda (já inflou loading de ~8 para ~13 min).
- `[STUCK] GetQueuedCompletionStatus` (espera infinita, sem completion packet) segue aberto; não
  bloqueia mapa/fps/input.
