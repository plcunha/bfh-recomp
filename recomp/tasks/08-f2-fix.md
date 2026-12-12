Worker de engenharia (PT-BR). Candidato /root/bfh-work/f2 (versão 0.21.0). O relatório 07-f2-report.md declarou F2-APROVADA, mas a bateria completa do servidor (log em /root/bfh-work/f2/evidence/unit-server-orch.log) dá 300/308 com 4 REGRESSÕES NOVAS em relação à F1:
- 92: four input-only sockets: blocked/three captures, natural result/reset and forged credit rejection
- 109: Room result/reset preserves identities and class ammo while resetting HOTH scores, tickets and source ownership
- 221: original TDM callbacks: warnings-preserve-twenty-not-prior-low-digit
- 231: rejects ambiguous/unbound/oversized/nonfinite/extra-field definitions and invalid requests
As 4 falhas conhecidas (buff-health-host e as 3 de rampa world-fall) podem continuar.

Corrija o CÓDIGO da F2 (objectives.mjs, room.mjs, tdm-*.mjs, territory-spawns.mjs etc.) para que essas 4 voltem a passar sem perder a captura/tickets/vitória da F2. Não altere nem enfraqueça os testes antigos. Não edite produção nem publique.

Comando de verificação (rode da raiz /root/bfh-work/f2):
FILES=$(python3 -c "import json;print(' '.join(json.load(open('evidence/test-selection.json'))['selected']))"); BFH_TEST_ASSET_ROOT=$PWD/authority-assets WORLD_ASSET_ROOT=$PWD/authority-assets TMPDIR=$PWD/scratch node --preserve-symlinks --test --test-concurrency=1 $FILES tests/*tdm*.test.mjs tests/*f2*.test.mjs
Depois repita qa_capture_point.py e qa_functional_local.py contra instância local. Commit em client/ e server/.

Atualize /root/bfh-work/out/07-f2-report.md com números reais. Última linha exatamente F2-APROVADA somente se o servidor tiver no máximo as 4 falhas conhecidas e os QA passarem; senão F2-PENDENTE.
