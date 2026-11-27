#!/bin/bash
# Card t_0f2b6f29 — TER30: dump do STREAM cru de cada vertex declaration do mundo
# (VBFILE) + as matrizes view/proj do renderer resolvidas como o Terrain faz
# (MATPROBE), midiendo dentro do present 400 (nivel montado, antes do FORCEJOIN).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER30
export BIN=/tmp/bfh-t906
export MATCH=/tmp/matchTER30
export CLIT=300
export SRVT=290
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 VBFILE=/tmp/vb460 MATPROBE=400 RTLOG=1 RTDUMP=400 DRAWLOG=400"
exec ./R_T7A97AC19_pair.sh
