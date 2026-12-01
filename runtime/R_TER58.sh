#!/bin/bash
# Card t_2bdeff39 — TER56: o frame do NIVEL e o que apresenta em 400 (66 draws,
# cena em rt26/rt27). MEDE:
#  TRIDBG=400  area em NDC de cada triangulo dos 66 draws + bbox da camera por
#              draw + teste A/B/C/D/E de layout do POSITION0 empacotado no 1o draw
#  BLITDBG=401,402,20  os dois blits do frame seguinte (uv + amostra real da textura)
#  COMPDBG=1 + RTDUMP=400  back buffer vs composite e ink por alvo
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER58
export BIN=/tmp/bfh-t913
export MATCH=/tmp/matchTER58
export CLIT=300
export SRVT=290
export GLDUMP=399,400,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1 DRAWLOG=400,401 RTLOG=1 RTDUMP=400 TRIDBG=400 BLITDBG=401,402,20"
exec ./R_T7A97AC19_pair.sh
