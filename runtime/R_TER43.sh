#!/bin/bash
# Card t_0f2b6f29 — TER43: primeira rodada do pipeline de vertice do mundo
# (SCENEXP): camera fit por vertex declaration + decode do POSITION0 empacotado,
# e o composite do back buffer ligando o alvo de cena como textura.
# Evidencia: [scene] (matriz + vertices transformados), [census] (scene=...),
# RTDUMP (rt26/rt27 com > 1 cor) e os PNGs de 360/380/400/401.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER43
export BIN=/tmp/bfh-t907
export MATCH=/tmp/matchTER43
export CLIT=300
export SRVT=290
export GLDUMP=360,380,400,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 GLRTDBG=1 GLRTNODEPTH=1 RTLOG=1 RTDUMP=400,401 DRAWLOG=400 TEXLOG=400"
exec ./R_T7A97AC19_pair.sh
