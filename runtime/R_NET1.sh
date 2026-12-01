#!/bin/bash
# Card t_0c5c77dc — N1: A/B do join de CLIENTE com os knobs de MATERIALIZACAO DA REDE
# que a receita canonica da epoca do gate (R101_pair.sh, R105A/R119A) usava:
#   NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1
# R_HOST.sh / R_B1.sh NAO os setam -> o transporte do netcode nao existe, o send
# devolve 1 sem enviar e o connect estoura o orcamento (status 4, 0 datagramas).
# Aqui: mesma receita host, mas com FJAT=400 (join de cliente) + os knobs.
#   esperado: connect eax=0, datagramas>0 no udp/18567, [0x116e390]!=0, draws=66.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-NET1}
export BIN=${BIN:-/tmp/bfh-g4}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-320}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 VIEWWATCH=1 COLLECTDBG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
