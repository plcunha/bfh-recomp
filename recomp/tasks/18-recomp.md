Worker de engenharia reversa (PT-BR). Objetivo: preparar a RECOMPILAÇÃO ESTÁTICA do Battlefield Heroes para WebAssembly — o mesmo método de NosCore.ClientLab (github.com/NosCoreIO/NosCore.ClientLab, MIT: Ghidra → lift x86→C → Emscripten; Win32/D3D9 reimplementados sobre WebGL2, ~60 fps) e do port de Prince of Persia T2T (dev.to/djsmk123: D3D9→WebGPU). Estude esses dois projetos (clone em /root/bfh-work/recomp/ref) e reutilize o lifter/runtime quando a licença permitir.

Binários: /root/bfh-originals/archive-org/BFHeroes.zip — bfheroes.exe (1.42.217478.0) e DLLs: RendDX9.dll, dice_py.dll (Python embutido), AIDLL.dll, SoundEngine.dll, BFAudio.dll, EasyWeb.dll, CoreDLL.dll, MemoryDll.dll, PCRegExp.dll. Extraia em /root/bfh-work/recomp/bin. Ghidra 12 em /root/ghidra_12.1.4_PUBLIC, MCP REA, relatório anterior /root/bfh-work/out/03-rea-report.md.

Entregas, em ordem:
1. Inventário: por módulo, nº de funções (Ghidra headless), tamanho de .text, imports Win32/D3D9/DSound/DInput/WinSock usados, protecções/packers (MemoryDll/MemCheck?), C++ RTTI/vtables, x87/SSE.
2. Rode o lifter do NosCore.ClientLab (adaptado) no bfheroes.exe e numa DLL menor; meça % de funções liftadas sem erro e compile o C gerado nativamente (clang, Linux, sem rodar) para validar.
3. Plano de runtime: quais APIs precisam de host (lista priorizada), D3D9 → WebGL2/WebGPU (reaproveitar NosCore/POP3), Python embutido (dice_py: recompilar ou trocar por CPython wasm).
4. Estimativa honesta em etapas até menu e até mapa.
Regras: não executar binários Windows; disco máx 8 GB; sem Chromium (outro job usa); não tocar produção.
Entregue /root/bfh-work/out/18-recomp-report.md. Última linha: RECOMP-LIFT-<% funções liftadas>.
