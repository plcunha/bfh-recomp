#!/bin/bash
# Card t_848200e0 — TER61: por que o caminho de CENA nao pega os draws de 401+.
#  GATE=402          imprime, condicao por condicao, o resultado do gate de cena
#  ANAT=401,402,20   anatomia dos draws
#  TRIDBG=402        areas NDC por triangulo (o que realmente chegou ao raster)
#  GLDUMP=400,402    regressao do frame do nivel + PNG do frame de 4 draws
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-TER61}
export BIN=${BIN:-/tmp/bfh-t916}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=300
export SRVT=290
export GLDUMP=400,402
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,403 TRIDBG=402 GATE=402 ANAT=401,402,20 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
