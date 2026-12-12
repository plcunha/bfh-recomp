Worker de engenharia (PT-BR). Continue a recompilação estática do Battlefield Heroes. Leia /root/bfh-work/out/18-recomp-report.md inteiro (artefatos em /root/bfh-work/recomp: lift/, work/, ghidra/, difftest/, ref/).

Execute a Fase 0 e depois a Fase 1 do §4:
Fase 0: implementar as 6 formas faltantes no lifter (fcomi, fcmovb, fcmovnb, pushad, push esp, mov seg) até 0 rt_unimpl; rodar o difftest contra Unicorn e reportar % de formas aprovadas (meta ≥99%).
Fase 1: host portátil (PE loader, TEB, heap, arquivos, threads/eventos/TLS, tempo, CRT C++), dice_py recompilado ou CPython 2.x wasm, stubs para render/áudio/IA/Flash, até o processo recompilado rodar NATIVAMENTE no Linux (build nativo do C gerado, x86-32 ou com -m32) e escrever log de boot até o ponto de criar a janela, lendo /root/bfh-work/poc/game/mods/bfheroes. Depois o mesmo com Emscripten (wasm) em Node.

Regras: nunca executar binários Windows originais (o C recompilado é código próprio, pode rodar); não tocar produção; disco máx 8 GB; sem Chromium.
Atualize /root/bfh-work/out/18-recomp-report.md com seção "Fase 0/1" e números reais. Última linha exatamente: RECOMP-BOOT-WASM se o wasm logou até criar janela; RECOMP-BOOT-NATIVO se só o nativo; senão RECOMP-F0 e o bloqueio exato.
