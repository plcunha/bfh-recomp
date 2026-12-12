Worker de engenharia (PT-BR). Continue a POC de /root/bfh-work/out/12-poc-report.md (leia §11 e a skill boxedwine-bfh-poc). Estado: bfheroes.exe original no Boxedwine/Chromium carrega Seaside Skirmish (gpm_tut) e o herói anda (evidência poc/evidence/s6-hero-map-evidence.png), mas a 1,0–1,3 fps; boot até o menu ~12 min.

Objetivo: desempenho jogável. Meça antes/depois em cada mudança (fps no mapa, tempo de boot) com o mesmo roteiro.
1. Perfil: onde vai o tempo (CPU do JIT x86, WineD3D→WebGL, áudio, threads). Use o profiler do Chromium.
2. Ganhos baratos primeiro: resolução/qualidade gráfica do jogo (Settings/*.con), desligar sombras/efeitos, flags do Boxedwine (JIT, threads, cache de prefixo/disco para o boot), cache do filesystem.
3. Se o gargalo for render: avaliar caminho WebGL2 mais direto ou WebGPU.
4. Corrigir o herói sem roupa (entitlements padrão no Magma local) se for simples.
Regras: não tocar produção; disco máx 6 GB; um Chromium por vez; exe só dentro do emulador. Leitura de screenshot pode alucinar: confirme por métricas/pixels.

Acrescente a seção "Desempenho" ao relatório 12. Última linha exatamente POC-JOGAVEL se o mapa rodar a ≥20 fps sustentados medidos; senão POC-PERF-<fps medido> e o próximo gargalo.
