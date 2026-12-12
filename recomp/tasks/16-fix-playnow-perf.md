Worker de engenharia (PT-BR). Continue a POC de /root/bfh-work/out/12-poc-report.md (leia §11–13; o menu funciona, PLAY NOW inerte, mapa a 4,24 fps). Estado: bfheroes.exe no Boxedwine/Chromium, backend FESL+Theater+Magma local ok.

Objetivo único desta etapa: corrigir PLAY NOW e medir fps no mapa.
1. PLAY NOW inerte: o executor anterior disse "host in-process não dispara". Procure no binário (strings + REA) pelo handler de `pnow/Start` / `GameManagerHostedGame` / `hostServer` e veja o que mudou na UI/fluxo. Corrija no backend local (FESL `pnow/Start` → Theater → server) para o cliente disparar e hospedar o mapa gpm_tut.
2. Com a partida rodando, meça fps (preset Low, 800×600, 20 s). Tente flags do Boxedwine (JIT, threads, WebGPU se disponível), resolução/qualidade do jogo, desligar sombras/efeitos, cache do filesystem.
3. Se 20 fps não vier, liste o gargalo exato (JIT x86, WineD3D→WebGL/SwiftShader, áudio, threads) e estime ganho real de cada palpite.
Regras: não tocar produção; disco máx 6 GB; um Chromium por vez; exe só no emulador; evidencia em /root/bfh-work/poc/evidence/ (prints + JSON fps).
Atualize /root/bfh-work/out/12-poc-report.md com seção "PLAY NOW + fps". Última linha exatamente POC-PERF-<fps medido> se <20; POC-JOGAVEL se ≥20.