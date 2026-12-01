#!/bin/bash
# Card t_848200e0 — TER59: anatomia do frame de 401+ (4 draws) para achar um
# discriminador de ESPACO que nao seja a magnitude da coordenada.
#  ANAT=401,403,40  por draw: site do guest, alvo/tex/vs/ps/decl/fvf, a
#                   declaracao elemento a elemento (POSITION vs POSITIONT,
#                   usage/usageIndex/type/method), faixa do campo de posicao em
#                   todo o stream, dwords crus dos 3 primeiros vertices, a matriz
#                   que o device tem (c0..c3) e os ultimos uploads de constantes
#  DRAWLOG=401,405  identidade draw a draw dos presents seguintes
#  XFORMAT=401      todo SetTransform do frame 401 (V/P/W)
#  GLDUMP=400,401,402  PNG do frame do nivel e dos frames de 4 draws
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER59
export BIN=/tmp/bfh-t914
export MATCH=/tmp/matchTER59
export CLIT=300
export SRVT=290
export GLDUMP=400,401,402
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,405 XFORMAT=401 ANAT=401,403,40 PSC0=1"
exec ./R_T7A97AC19_pair.sh
