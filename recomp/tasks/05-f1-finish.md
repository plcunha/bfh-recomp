Worker de engenharia (PT-BR). TERMINE a fase F1 no candidato /root/bfh-work/f1. Leia /root/bfh-work/out/04-f1-report.md: a seção "Defeitos de integração" (7 itens) e "Aceites pendentes" são sua lista de trabalho. Contexto: /root/bfh-work/out/01-plan.md (F1), 02-f0-report.md, 03-rea-report.md.

Obrigatório:
1. Módulos de cliente sem `node:crypto` (use Web Crypto ou mova a validação para fora do bundle browser).
2. loadSoloSecondary passa healArea/bandage/buffHealth/stealth/tnt ao SoloLoadout; curas e Shield aplicados de verdade; TNT com slot, dano e geometria real do mapa; Stealth afeta a percepção dos bots; reset no respawn.
3. Botões touch Q/H ligados no bootstrap; textos do HUD/STATUS só anunciam o que funciona.
4. Versão 0.20.0 coerente (package.json, manifests, STATUS, index) sem quebrar a validação dos authority-assets — se precisar, gere o manifesto novo do candidato.
5. Commit git no candidato com os deltas F1.
6. Testes: recovery 42/42; servidor sem regressão vs F0 (≤ as falhas conhecidas); testes novos de F1; e QA RENDERIZADO contra instância local (python http.server + autoridade local): qa_functional.py, qa_combat.py, qa_online.py de /root/bfh-recovery-ops, mais um script novo que use Q e o botão touch e verifique cura em self/aliado, inimigo excluído, fora do raio. Uma sessão Chromium por vez. Salve saídas em /root/bfh-work/f1/evidence/.

Proibido: editar produção, /root/bfh-recovery, /root/pool/projects/bfh-browser ou containers; publicar; declarar PASS sem saída real.

Reescreva /root/bfh-work/out/04-f1-report.md com mudanças, comandos e números reais. SOMENTE se todos os itens 1–6 passaram com evidência, a última linha deve ser exatamente: F1-APROVADA. Caso contrário termine com: F1-PENDENTE e a lista do que falta.
