#!/bin/bash
# Card t_392ed144 — G1: por que o join do cliente NAO manda datagrama?
#   O A/B dos logs B1 x B3 mostra que o corte 66->4 e' [0x116e390] (GameClient)
#   indo para 0 quando a fase CLIENTE do 0x408d3b falha (NetClient::connect
#   devolve 4 = orcamento de timeout).  Aqui: NETTS=1 (linha do tempo de TODA
#   operacao de socket + contadores sendto/connect) na janela do join.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-G1}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-170}
export SRVT=${SRVT:-170}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,403}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 NETTS=1 NETDBG=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,403 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
