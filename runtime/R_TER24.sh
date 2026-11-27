#!/bin/bash
# Card t_4bd294c1 — TER24: sonda no laco de clear da RendDX9 (sub_700bcb57,
# bloco L_700bc0d9).  gdb no TER23 provou que o spin esta DENTRO do guest call
# do fj_hook_tick (join), com sub_700076ad (find) chamado 6M vezes com key=0.
# CLRCAP corta o laco; se presents passar de 401, este laco era o muro.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER24
export BIN=/tmp/bfh-ter24
export MATCH=/tmp/matchTER24
export CLIT=560
export SRVT=500
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000"
export GLDUMP=200,340,400,402,404,410,420,440
exec ./R_T7A97AC19_pair.sh
