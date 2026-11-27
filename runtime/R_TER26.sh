#!/bin/bash
# Card t_905fd3d8 — TER26: QUEM submete cada draw (guest stack), o que o
# composite final realmente desenha (DRAWDUMP: vertices/constantes), qual
# textura cada draw recebe (TEXLOG) e o conteudo do back buffer E dos alvos
# nos presents 340 (menu, funciona), 360/400 (66 draws) e 401/402 (pos-join).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER26
export BIN=/tmp/bfh-t905
export MATCH=/tmp/matchTER26
export CLIT=470
export SRVT=440
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 RTLOG=1 RTDUMP=340,360,400,401,402,404 GUESTBT=360,400,402 DRAWDUMP=400 TEXLOG=400,402 DRAWLOG=401,402"
export GLDUMP=340,360,400,401,402,420
exec ./R_T7A97AC19_pair.sh
