#!/bin/bash
# Card t_ce534133 — SP2: dump da pilha no primeiro eip repetido (recursao do present 401).
#  TER9=1 TER9V=1  hooks 0x9cd7a7/0x945dbf com entrada/saida (o rodape e' o mesmo do SP2 que chegou a 401)
#  SPINBT=1        despeja a pilha na primeira repeticao de eip com esp na janela legitima
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-SP5}
export BIN=${BIN:-/tmp/bfh-spin2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-340}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 CSREG=1 TER9=1 TER9V=1 SPINBT=1 PRESSTOP=1 AA4NULL=1 CENSUS=1 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,402,403 FXTRACE=402,403 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
