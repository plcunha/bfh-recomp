Worker de engenharia reversa (PT-BR). Análise ESTÁTICA apenas: nunca execute o .exe nem DLLs (sem Wine).

Binário: /root/bfh-originals/archive-org/exe/bfheroes.exe (PE32 i386, versão 1.42.217478.0, imutável; leia, não modifique). Zip completo (393 arquivos, inclui DLLs e mods/bfheroes): /root/bfh-originals/archive-org/BFHeroes.zip — extraia só membros pequenos necessários para /root/bfh-work/rea/ (limite 2 GB).
Ferramentas: MCP REA (open_binary, list_procedures, procedure_pseudo_code, xrefs, search_strings) e Ghidra headless em /root/ghidra_12.1.4_PUBLIC (projeto em /root/bfh-work/rea/ghidra).
Contexto: /root/bfh-work/out/01-plan.md lista as lacunas da reconstrução browser (/root/bfh-recovery). Os dados .con/.tweak já são lidos; o que falta é COMPORTAMENTO DO MOTOR.

Entregue /root/bfh-work/out/03-rea-report.md com, para cada item abaixo, endereço(s) da função, pseudo-código resumido em palavras próprias, constantes extraídas e grau de confiança:
1. Movimento do soldado (velocidades, aceleração, pulo, gravidade, sprint) e câmera 3ª pessoa.
2. Disparo/dano: dispersão, recuo, queda de dano por distância, hitbox/headshot.
3. Netcode cliente: taxa de tick, formato de snapshot/input, interpolação/predição (se recuperável).
4. Veículos (jipe/tanque/avião): física básica.
5. Sistema de habilidades (como .tweak é consumido; cooldown/duração).
Marque inferências. Não copie trechos longos de código descompilado. Termine com DONE.
