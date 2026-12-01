#!/bin/bash
# Card t_ce534133 — CE11: cobertura do regime 401+ (o que RODA nesse estado).
#  COVREPORT=<arq> liga o buffer de cobertura por funcao do guest (debug.c, 0x401000+i)
#  COVRESET_AT=402 zera em 402  -> o relatorio cobre 402..fim
#  COVTOP=60       lista as 60 funcoes mais chamadas
#  FORCEJOIN_QUIT=1 + FORCEJOIN_QUIT_AT=1200: saida LIMPA pelo teardown do engine
#  (o relatorio so' sai no cleanup; com `timeout` o SIGTERM mata antes e nao sai nada --
#   foi o que aconteceu no CE9).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE11}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402,900}
export FORCEJOIN_QUIT=1
export FJAT=${FJAT:-400}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 COVRESET_AT=402 COVREPORT=/tmp/CE11_cov.txt COVTOP=60 FORCEJOIN_QUIT_AT=1200 FORCEJOIN_EXIT_SECS=20 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
