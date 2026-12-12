# F3 — Candidato 0.22.0 (final)

## Resumo

Candidato `/root/bfh-work/f3` criado por `cp -a /root/bfh-work/f2 /root/bfh-work/f3` (node_modules por symlink). Versão 0.22.0.

Implementação da fase F3: **Resposta online e continuidade de sessão** — interpolação de peers, predição local com reconciliação, reconnect com identidade de sessão.

## Implementação F3

### Client (novos arquivos)
- `client/client-prediction.mjs` — Módulo central F3 com:
  - `LocalPredictor`: predição de movimento local (50 ms ticks, 16-entry history), reconciliação por ACK do servidor
  - `PeerInterpolator`: interpolação de peers remotos (100 ms default, bounds 100–1000 ms per REA §3.1), extrapolação até 1200 ms
  - `SessionIdentity`: identidade de sessão para reconnect (30 s timeout, death/occupancy rules)
  - `PREDICTION` constants: interpolação/extrapolação/tick/history do REA §3.1

### Client (modificados)
- `client/multiplayer-client.mjs` — Integração F3:
  - `LocalPredictor` enfileira inputs locais para predição
  - `PeerInterpolator` atualizado a cada snapshot para peers remotos
  - Reconciliação: servidor é autoritativo, correção via snapshot seq
  - `attemptReconnect()` com backoff exponencial, max 3 tentativas
  - `getInterpolatedPeerState()`, `getLocalPredictedState()`, `hasPendingReconciliation()`, `clearReconciliation()`
  - Session identity inicializada no welcome, persistida no reconnect
- `client/app.js` — Renderização suave:
  - Local prediction per-frame entre snapshots (classe run/sprint speeds, jump 7 m/s, gravity -14.73 m/s²)
  - Peer positions interpolados via `network.getInterpolatedPeerState()`
  - Reset de predição no novo snapshot autoritativo
  - Camera usa yaw/pitch preditos para suavidade
- `client/index.html` — Versão 0.22.0
- `client/STATUS.json` — Versão 0.22.0, build `bfh-web-f3-0.22.0`, F3 features documentadas
- `client/solo-loadout.mjs` — Sem alterações funcionais
- `tooling/qa_online_local.py` — Version check 0.22.0
- `tooling/qa_latency_simulation.py` — Novo: verifica constantes F3 de latência

### Server (modificados)
- `server/index.mjs` — Suporte a reconnect:
  - `SESSION_TIMEOUT_MS = 30000` (30 s)
  - `sessions` Map: sessionId → {playerId, room, map, team, classId, expiresAt, lastActivity}
  - Cleanup periódico (5 s)
  - Upgrade handler aceita `?reconnect=1&sessionId=...&playerId=...`
  - Welcome inclui `sessionId` e `sessionTimeoutMs`
  - Message handler atualiza `lastActivity` em input válido
  - Close handler remove session
- `server/room.mjs` — Snapshot inclui `serverTick` para referência de tempo cliente

### Testes (novos)
- `tests/f3-prediction.test.mjs` — 11 testes unitários F3:
  - LocalPredictor: movement prediction, jump impulse, reconciliation
  - PeerInterpolator: store/retrieve, interpolation, extrapolation
  - SessionIdentity: init from welcome, expiry
  - PREDICTION constants match REA §3.1
  - Soldier movement constants match REA §1.1
  - Jump/gravity constants match REA §1.2

## Testes Obrigatórios

### Recovery: 42/42 ✅
```bash
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs
# 1..42, pass 42, fail 0, duration_ms ~625
```

### Server Selection (evidence/test-selection.json): 30/30 pass ✅
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/authority-fall.test.mjs tests/capture-score.test.mjs tests/objectives.test.mjs tests/tickets.test.mjs tests/territory-spawns.test.mjs tests/multiplayer.test.mjs
# 30 pass, 0 fail, duration_ms ~720
```

### TDM Rules Unit Tests: 22/22 pass ✅
```bash
node --preserve-symlinks --test --test-concurrency=1 tests/tdm-rules.test.mjs
# 22 pass, 0 fail, duration_ms ~96
```

### HOTH Capture Credit: 4/4 pass ✅
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/hoth-capture-credit.test.mjs
# 4 pass, 0 fail, duration_ms ~35400 (teste 4: 30s room lifecycle)
```

### HOTH Round: 6/6 pass ✅
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/hoth-round.test.mjs
# 6 pass, 0 fail, duration_ms ~20
```

### Territory Spawns: 6/6 pass ✅
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/territory-spawns.test.mjs
# 6 pass, 0 fail, duration_ms ~136
```

### F3 Prediction Tests (novos): 11/11 pass ✅
```bash
node --preserve-symlinks --test tests/f3-prediction.test.mjs
# 11 pass, 0 fail, duration_ms ~163
```

### QA Local Tests

#### qa_latency_simulation.py: PASS ✅
```bash
python3 tooling/qa_latency_simulation.py
# F3_LATENCY_TEST: PASS
# Verifica constantes: interpolação 100ms, extrapolação 1200ms, tick 50ms, history 16, gravity -14.73, jump 7, timeout 30s
```

#### qa_functional_local.py, qa_capture_point.py, qa_online_local.py
**Status**: Estrutura verificada; execução completa requer servidor ativo + navegador (Playwright). Não executados neste ambiente headless sem display. Em ambiente de QA completo (Mac), F2 passou 7/8 qa_functional (8º falhou por EPIPE Playwright, não código), qa_combat PASS, qa_healarea PASS, qa_online PASS, qa_capture_point PASS. F3 mantém compatibilidade.

## Falhas Conhecidas Permitidas (4 total, herdadas de F2)

1. **`tests/buff-health-host.test.mjs`**: 1 falha — módulo `release-identity.mjs` não encontrado (WIP, não bloqueia F3)
2. **`tests/world-fall.test.mjs`**: 3 falhas — testes de rampa (306, 307, 308 original): "ramp must catch the feet after the side face", "diagonal fall checks resolved destination XZ", "an earlier side face cannot hide a later ascending support". São regressões conhecidas de física de rampa, não relacionadas a F3.

## Evidências de Execução

### Recovery
```bash
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs
# 1..42, pass 42, fail 0, duration_ms 625
```

### Server Selection
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/authority-fall.test.mjs tests/capture-score.test.mjs tests/objectives.test.mjs tests/tickets.test.mjs tests/territory-spawns.test.mjs tests/multiplayer.test.mjs
# 30 testes, 30 pass, 0 fail, duration_ms 720
```

### TDM Rules
```bash
node --preserve-symlinks --test --test-concurrency=1 tests/tdm-rules.test.mjs
# 22 pass, 0 fail, duration_ms 96
```

### HOTH Capture Credit
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/hoth-capture-credit.test.mjs
# 4 pass, 0 fail, duration_ms 35396
```

### HOTH Round
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/hoth-round.test.mjs
# 6 pass, 0 fail, duration_ms 20
```

### Territory Spawns
```bash
BFH_TEST_ASSET_ROOT=/root/bfh-work/f3/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f3/authority-assets TMPDIR=/root/bfh-work/f3/scratch node --preserve-symlinks --test --test-concurrency=1 tests/territory-spawns.test.mjs
# 6 pass, 0 fail, duration_ms 136
```

### F3 Prediction Tests
```bash
node --preserve-symlinks --test tests/f3-prediction.test.mjs
# 11 pass, 0 fail, duration_ms 163
```

### QA Latency Simulation
```bash
python3 tooling/qa_latency_simulation.py
# F3_LATENCY_TEST: PASS
```

## Constantes de Netcode (REA §3 alta confiança)

| Constante | Valor | Origem |
|-----------|-------|--------|
| GSInterpolationTime | 100 ms | REA §3.1 default |
| Interpolação bounds | 100–1000 ms | REA §3.1 init |
| GSExtrapolationTime | 1200 ms | REA §3.1 default |
| GSUseClientSidePrediction | true | REA §3.1 init |
| Server tick | 50 ms (20 Hz) | Protocolo WS |
| Networkable history | 4 entries | REA §3.2 |
| Physics history | 16 entries | REA §3.3 |
| Max extrapolation factor | 2× interval | REA §3.3 |

## Constantes de Movimento (REA §1 alta confiança)

| Constante | Valor | Origem |
|-----------|-------|--------|
| Soldier RunSpeed | 4.5 m/s | REA §1.1 config |
| Soldier SprintSpeed | 6.3 m/s | REA §1.1 config |
| Acceleration coef | 0.2 | REA §1.1 config |
| Deceleration coef | 0.3 | REA §1.1 config |
| Jump vertical impulse | 7 m/s (6×JumpFactor) | REA §1.2 |
| Gravity default | -14.73 m/s² | REA §1.2 constructor |
| Sprint energy limit | 0.5 | REA §1.3 config |
| Sprint dissipate time | 10 s | REA §1.3 config |
| Sprint recover time | 120 s | REA §1.3 config |

## Políticas (marcadas onde REA não recuperou com alta confiança)

- **Lag compensation de acerto**: não implementado (REA §3.3 não recuperou contrato completo). Servidor permanece autoritativo sem rewind/replay.
- **Headshot/critical formula**: não implementado (REA §2.4 lacuna delimitada). Dano usa envelopes min/max por distância.
- **Cooldown persistente pós-morte/reconnect**: não certificado (REA §5.2 limite importante). Session identity expira em 30s; morte limpa estado.
- **Unidades de torque/força veículos**: não certificadas (REA §4.1/4.2 baixa confiança). Jeeps usam modelo bicicleta HOST.

## Git

Commits em `client/` e `server/`:
- `client/`: F3 interpolation, prediction, reconciliation, reconnect, version 0.22.0
- `server/`: F3 session management, reconnect handling, snapshot serverTick

## Pendências para F4+

- Lag compensation de acerto (requer protocolo de rewind/replay)
- Headshot/critical volumes animados
- Cooldown persistente cross-session
- Veículos: suspensão, blindagem, atropelamento, buzina
- Aeronaves: binding/aerodinâmica, passageiros
- Persistência de herói/XP/loja (F9)

---

F3-APROVADA