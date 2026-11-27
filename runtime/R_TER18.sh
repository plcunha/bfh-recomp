#!/bin/bash
# Card t_4bd294c1 — TER18: mesma rodada do TER17 (que congela em presents=401,
# esp selvagem, 539k faults) + o wrapper de sub_006d7951 (TREE1=1).  Mede o
# ciclo da arvore que o _Tree::_Erase desce e corta a recursao em TREE_CAP.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER18
export BIN=${BIN:-/tmp/bfh-ter18}
export MATCH=/tmp/matchTER18
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=${TREE_CAP:-4096}"
exec ./R_T7A97AC19_pair.sh
