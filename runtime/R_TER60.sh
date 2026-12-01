#!/bin/bash
# Card t_848200e0 — TER60: valida o discriminador de espaco por DECLARACAO e o
# reset por-present da tabela de bbox da camera de cena.
#  ANAT=401,402,20   anatomia dos draws (decl elemento a elemento, faixa do
#                    campo de posicao, sitio do guest)
#  TRIDBG=402        area NDC por triangulo + bbox da camera + dump do VBO
#  BTAT=402          backtrace guest do 1o draw do frame (quem submete)
#  GLDUMP=400,402,403  PNG: frame do nivel (regressao) e os frames de 4 draws
#  SCNUNION=1 quando pedido (A/B da camera: por-decl vs uniao do frame)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-TER60}
export BIN=${BIN:-/tmp/bfh-t915}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=300
export SRVT=290
export GLDUMP=400,402,403
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,403 TRIDBG=402 BTAT=402 ANAT=401,402,20 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
