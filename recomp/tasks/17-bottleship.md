Worker de engenharia (PT-BR). Objetivo: rodar o bfheroes.exe ORIGINAL no navegador com desempenho jogável usando BottleShip (github.com/jenissimo/bottleship, Apache-2.0): carrega o PE direto, CPU x86 via fork do v86 em WASM, e reimplementa Win32 + Direct3D 3–9 sobre WebGPU (sem Wine). Deve ser bem mais rápido que o Boxedwine atual (1–4 fps, SwiftShader).

Contexto: /root/bfh-work/out/12-poc-report.md (POC Boxedwine: menu ok, backend local FESL/Theater/Magma em /root/bfh-work/poc — reutilize esse backend). Jogo: /root/bfh-originals/archive-org/BFHeroes.zip (extraído em /root/bfh-work/poc/game). Ghidra /root/ghidra_12.1.4_PUBLIC, MCP REA disponível.

Passos:
1. Clone em /root/bfh-work/bottleship, build (Bun), leia docs/compatibility. Sirva local com COOP/COEP.
2. Carregue bfheroes.exe + DLLs. Liste as APIs Win32/D3D9/DInput/WinHTTP/GDI+ que faltam (log de import/HLE). Implemente os stubs/HLE mínimos necessários (no fork local) para chegar ao menu. EasyWeb.dll (navegador embutido) pode ser stubbed se o menu Flash/HTML não depender dele — documente.
3. Meça: tempo até o menu, fps no menu e, se chegar, no mapa (Chromium headless aqui usa SwiftShader; registre MIPS/CPU e separe custo de CPU x render).
Regras: não tocar produção; disco máx 5 GB; um Chromium por vez; exe só dentro do runtime wasm.
Entregue /root/bfh-work/out/17-bottleship-report.md. Última linha exatamente: BS-MENU, BS-MAPA-<fps> ou BS-BLOQUEADA com a API/causa exata.
