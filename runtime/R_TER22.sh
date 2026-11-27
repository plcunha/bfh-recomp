#!/bin/bash
# Card t_4bd294c1 — TER22: com as duas arvores tratadas (TER21: presents fica
# em 401 e o guest gira em sub_700076ad, eip=0x70038333 const, esp const),
# sonda RDXSPIN mede o laco de find (sentinela [this+0x20], nos +0x28/+0x2d) e
# corta em RDXCAP pelo epilogo "nao achou".  Se presents passar de 401, o laco
# de find da RendDX9 (mapa corrompido/ciclico) e' o muro.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER22
export BIN=/tmp/bfh-ter22
export MATCH=/tmp/matchTER22
export CLIT=600
export SRVT=540
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 RDXSPIN=1 RDXCAP=200000"
export GLDUMP=200,340,400,402,404,410,420,440
exec ./R_T7A97AC19_pair.sh
