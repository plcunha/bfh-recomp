#!/bin/bash
# Card t_4bd294c1 — TER23: sonda dentro de sub_70002194 (_Rb_tree_increment):
# conta as voltas dos dois lacos internos (desce-esquerda / sobe-pais) e corta
# em INCSPIN_CAP, para provar qual cadeia nao chega no sentinela.  RDXSPIN
# mostra se o find e' chamado em loop (chamada #N) ou se uma unica chamada trava.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER23
export BIN=/tmp/bfh-ter23
export MATCH=/tmp/matchTER23
export CLIT=520
export SRVT=460
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 RDXSPIN=1 RDXCAP=200000 INCSPIN=1 INCSPIN_CAP=2000000"
export GLDUMP=200,340,400,402,404,410,420
exec ./R_T7A97AC19_pair.sh
