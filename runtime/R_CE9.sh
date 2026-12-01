#!/bin/bash
# Card t_ce534133 — CE9: estado do guest em 401+ (base do CE2, que chegou a 4900 presents).
#  PRESENTBT=402     backtrace guest do laco no present 402 (quem chama Present)
#  COVRESET_AT=402   zera a amostragem de cobertura no frame 401
#  COVREPORT=<arq>   cobertura do regime estacionario 402..fim  -> "o que roda em 401+"
#  (FLOWLOG fica FORA: ele faz strncat de um ponteiro que neste build nao e' string e
#   gerou a tempestade de faults fatais do CE8)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE9}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402,4100}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 PRESENTBT=402 COVRESET_AT=402 COVREPORT=/tmp/CE9_cov.txt ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
