#!/bin/bash
# Card t_ea9737f1 — EA1: o global da logica ativa (0x115cdc8) por frame + pilha do laco ingame.
#   LOGICGL=20  ledger do global a cada 20 presents (null? qual vtable?)
#   INGBT=...   pilha guest nos presents dados (nome do laco que apresenta em 401+)
#   GTRACE      as duas atualizacoes de logica, para reconfirmar o corte no MESMO binario
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-EA1}
export BIN=${BIN:-/tmp/bfh-lg1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-4100}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=${INGBT:-410,1000,2600,4000} ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
