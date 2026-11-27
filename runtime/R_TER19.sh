#!/bin/bash
# Card t_4bd294c1 — TER19: renomeia APENAS a DEFINICAO de sub_006d7951 em
# gen/all2/shard_0054.c (call-sites intactos), entao a chamada recursiva de
# _Tree::_Erase passa pelo wrapper de pool_treewrap.c (TREE1=1).  O wrapper
# conta profundidade, prova o ciclo, corta em TREE_CAP e devolve o controle ao
# chamador.  Se presents passar de 401, o congelamento E' a recursao.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER19
export BIN=/tmp/bfh-ter19
export MATCH=/tmp/matchTER19
export CLIT=480
export SRVT=420
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200"
export GLDUMP=200,340,400,402,404,410
exec ./R_T7A97AC19_pair.sh
