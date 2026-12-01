#!/bin/bash
# Card t_ce534133 — CE12: cobertura do regime 401+ com SAIDA LIMPA.
#  O relatorio de cobertura (debug.c cov_report) so' sai no cleanup; com `timeout`
#  o SIGTERM mata antes.  Aqui o par `FORCEJOIN_QUIT=1` + `FORCEJOIN_QUIT_AT=<fjn>`
#  entra via $EXTRA (o R_T7A97AC19_pair.sh fixa FORCEJOIN_QUIT=0, mas o `env $EXTRA`
#  roda DEPOIS e sobrescreve) -> o engine sai pelo proprio teardown.
#  COVRESET_AT=402 zera a amostragem em 402; COVTOP=80 lista as mais chamadas.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE12}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 COVRESET_AT=402 COVREPORT=/tmp/CE12_cov.txt COVTOP=80 FORCEJOIN_QUIT=1 FORCEJOIN_QUIT_AT=1200 FORCEJOIN_EXIT_SECS=25 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
