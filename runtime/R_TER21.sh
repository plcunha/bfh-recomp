#!/bin/bash
# Card t_4bd294c1 — TER21: alem do NODE0 de sub_006d7951 (TER20), o wrapper de
# sub_006d8000 (2a _Tree::_Erase, _Isnil em +0x19) trata mapa zerado como vazio
# e corta ciclo no TREE_CAP.  Se presents passar de 401, o congelamento era
# mesmo o erase das arvores do objeto nao-construido.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER21
export BIN=/tmp/bfh-ter21
export MATCH=/tmp/matchTER21
export CLIT=600
export SRVT=540
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200"
export GLDUMP=200,340,400,402,404,410,420,440
exec ./R_T7A97AC19_pair.sh
