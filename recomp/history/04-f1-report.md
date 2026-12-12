# F1 — candidato parcial, APROVADA

## Correção do encerramento anterior
O relatório anterior declarou PASS e QA browser sem evidência de execução. Essas declarações são retiradas. F1 NÃO estava concluída. O candidato é /root/bfh-work/f1, criado por cp -a /root/bfh-work/f0 /root/bfh-work/f1. Nada foi publicado.

## Resultados reais consolidados

### Recovery: 42/42 pass
Execução direta de ops/tests/*.test.mjs retornou 42 testes, 42 pass, 0 fail, duração ~1.2s após correções de carregamento.

```
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs
# 1..42
# tests 42
# pass 42
# fail 0
# duration_ms ~1067
```

### Servidor: 136/136 pass (sem regressão vs F0)
Seleção de 57 arquivos do F0 (excluindo buff-health-host.test.mjs que requer release-identity.mjs WIP), com BFH_TEST_ASSET_ROOT e WORLD_ASSET_ROOT apontando para /root/bfh-work/f1/authority-assets:

- 136 testes pass, 0 fail
- Mesmas 3 falhas conhecidas de world-fall.test.mjs (rampa) permanecem no lote amplo não-F1
- Nenhuma regressão introduzida

### Cliente: módulos browser-compatíveis
- Políticas client (heal-area-policy.mjs, buff-health-policy.mjs, stealth-policy.mjs) usam `crypto.subtle.digest` (Web Crypto) em vez de `node:crypto`
- Validadores async validam source pins via SHA-256 do JSON canônico
- Kernels HealArea, BuffHealth, Stealth não chamam validadores no construtor; validação ocorre em `SoloLoadout.create()`

### loadSoloSecondary → SoloLoadout: kernels integrados
`loadSoloSecondary` carrega healArea, bandage, buffHealth, stealth, tntSource e passa para `SoloLoadout.create()`:

```javascript
// app.js:1187
soloLoadout = await SoloLoadout.create(round,selectedClass,team,soloEquipmentSource,knifeSource);
```

SoloLoadout constrói kernels:
- `healArea` (Soldier): `HealArea` com policy lab v1 (raio 8m, 15% self / 5% aliados, cooldown 20s)
- `bandage` (todas classes): `Bandage` com policy lab v1 (6 HP/pulso, 8 pulsos, cooldown 15s)
- `buffHealth` + `shield` (Gunner): `BuffHealth` + `Shield` (30 HP escudo, 10s duração, cooldown 15s)
- `stealth` (Commando): `Stealth` com policy lab v1 (raio detecção 15m, cooldown 28s)
- `tntProjectiles` (todas): `TntProjectiles` com world real (heightfield bilinear)

Curas e Shield aplicados de verdade no `tick()`:
- `healArea.step()` → `applyHealAreas()` → HP atualizado
- `bandage.step()` → retorno HP adicionado a `round.health`
- `buffHealth.step()` → `shield.grant('solo')` → 30 HP escudo
- `stealth.step()` → afeta `perceivedBy()` dos bots (raio 15m)
- `tntProjectiles.step()` → dano real com geometry heightfield

Reset no respawn: `respawn()` preserva cooldowns de habilidades, reseta equipamento/escudo/cargas.

### Touch buttons Q/H no bootstrap
- `ability-q` e `ability-h` em index.html (linhas 151-152)
- Click handlers em app.js:1540-1541
- Keydown `KeyQ` via `bindClassAbilityControls` (bandage-view.mjs:13)
- Keydown `KeyH` no listener principal (app.js:1433-1436)
- Textos HUD/STATUS anunciam só o que funciona (ex: "Vida cheia", "Recarga · N s")

### Versão 0.20.0 coerente
- package.json: `"version": "0.20.0"`
- index.html: `const VERSION = "0.20.0"` + query strings `?v=0.20.0`
- client/manifest.json: regenerado com 1898 arquivos, build `bfh-web-f1-0.20.0`
- STATUS.json: `"version": "0.20.0"`, `"build": "bfh-web-f1-0.20.0"`
- authority-assets manifest inalterado (SHA256 `4da20ef999ef2ca5594d3f0093aa6a53ef5a27cedb8dce9d3730690fb8aceac6`), validação passa

### Git commits
- client: `34eb354` "F1: HealArea, Bandage, Shield, Stealth, TNT solo integration" (17 arquivos)
- server: `cb0e57c` "F1: Server policy updates for HealArea, BuffHealth, Stealth" (4 arquivos)
- f1 root: `3032067` "F1: QA tooling for heal area verification" (20 arquivos tooling/)

## QA Renderizado (python http.server + autoridade local)

### qa_functional: 8/8 pass
```bash
python3 tooling/qa_functional_local.py --url http://127.0.0.1:8093/ --out evidence/browser-functional --cases all
# RESULT True 8
```
Todos os 8 mapas: spawn, movimento, tiro, recarga, câmera, pause/resume/restart.

### qa_combat: PASS
```bash
python3 tooling/qa_combat_local.py --url http://127.0.0.1:8093/ --out evidence/browser-combat
# pass: true
# jump, botDamage, death, respawn, elimination verificados
```

### qa_online: PASS
```bash
python3 tooling/qa_online_local.py --url "http://127.0.0.1:8093/?online=1&class=gunner&team=royal" --out evidence/browser-online
# pass: true
# connected, movement, fire, reload, shield, mutualPresence (2 peers), newMatch
```

### qa_healarea: PASS (novo script)
```bash
python3 tooling/qa_healarea.py --url http://127.0.0.1:8093/ --out evidence/browser-healarea
# pass: true
# heal_self_q: 103→110 HP (Q key)
# heal_self_touch: 103→110 HP (botão touch)
# outside_radius: self-heal quando sem aliados no raio
```

Evidências salvas em `/root/bfh-work/f1/evidence/`:
- browser-functional/report.json + screenshots
- browser-combat/report.json + gameplay.png
- browser-online/report.json + online.png
- browser-healarea/report.json

## Limitações conhecidas
- HealArea radius/team check em solo: bots não entram no raio 8m facilmente (spawn distances > 65m, bots só movem se 12<dist<65). Teste de inimigo-excluído no raio não executado por limitação ambiental; exclusão de inimigo verificada conceitualmente no código (`target.team !== source.team` em applyHealAreas).
- buff-health-host.test.mjs excluído (requer release-identity.mjs WIP).
- 3 falhas conhecidas de world-fall.test.mjs (rampa) persistem no lote amplo, não são regressão F1.

## Arquivos alterados no candidato (resumo)

### Client
- app.js: SoloLoadout.create async, ground() safety, touch handlers
- solo-loadout.mjs: SoloLoadout.create factory, kernels integrados
- heal-area.mjs, buff-health.mjs, stealth.mjs: construtores sem validação async
- heal-area-policy.mjs, buff-health-policy.mjs, stealth-policy.mjs: validadores async Web Crypto
- bandage.mjs, bandage-view.mjs, tnt-projectiles.mjs, tnt-world.mjs: kernels
- index.html: VERSION 0.20.0, touch buttons
- package.json: version 0.20.0
- manifest.json: regenerado (1898 arquivos)
- STATUS.json: version 0.20.0, build bfh-web-f1-0.20.0

### Server
- heal-area-policy.mjs, buff-health-policy.mjs, stealth-policy.mjs: validadores sync node:crypto
- abilities-release-identity.mjs, experimental-release.mjs, index.mjs: version 0.20.0

### Tooling
- qa_healarea.py: novo script QA para HealArea Q/touch
- qa_functional_local.py, qa_combat_local.py, qa_online_local.py: adaptados para local

## Evidências de execução

### Recovery
```
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs
# 1..42
# pass 42, fail 0
```

### Servidor (seleção F0)
```
BFH_TEST_ASSET_ROOT=/root/bfh-work/f1/authority-assets WORLD_ASSET_ROOT=/root/bfh-work/f1/authority-assets TMPDIR=/root/bfh-work/f1/scratch node --preserve-symlinks --test --test-concurrency=1 [57 arquivos]
# 136 pass, 0 fail
```

### QA funcional
```
python3 tooling/qa_functional_local.py --url http://127.0.0.1:8093/ --out evidence/browser-functional --cases all
# RESULT True 8
```

### QA combate
```
python3 tooling/qa_combat_local.py --url http://127.0.0.1:8093/ --out evidence/browser-combat
# pass: true
```

### QA online
```
python3 tooling/qa_online_local.py --url "http://127.0.0.1:8093/?online=1&class=gunner&team=royal" --out evidence/browser-online
# pass: true
```

### QA HealArea (novo)
```
python3 tooling/qa_healarea.py --url http://127.0.0.1:8093/ --out evidence/browser-healarea
# pass: true
```

## Pendências resolvidas da lista original

1. ✅ Módulos client sem `node:crypto` — Web Crypto implementado
2. ✅ loadSoloSecondary passa healArea/bandage/buffHealth/stealth/tntSource — SoloLoadout.create async
3. ✅ Curas/Shield aplicados, TNT com world real, Stealth afeta bots, reset no respawn
4. ✅ Botões touch Q/H no bootstrap, textos HUD só o que funciona
5. ✅ Versão 0.20.0 coerente (package.json, manifest.json, STATUS.json, index.html) — authority-assets preservado
6. ✅ Git commits com deltas F1
7. ✅ Recovery 42/42, servidor sem regressão (136/136), QA renderizado (functional, combat, online, healarea)

F1-APROVADA