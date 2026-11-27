#!/bin/bash
# Card t_905fd3d8 — TER27: o DECL e os VERTICES CRUS do draw do mundo
# (elements==0 => o shader nao roda e o offset e' adivinhado), e o conteudo do
# back buffer/alvos nos presents 400/401/402.  Curto de proposito: o join
# forcado acontece em t~220 s.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER27
export BIN=/tmp/bfh-t905b
export MATCH=/tmp/matchTER27
export CLIT=300
export SRVT=290
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 RTLOG=1 RTDUMP=400,401,402 GUESTBT=402 DRAWDUMP=400 DRAWLOG=360,400,402 TEXLOG=400,402"
export GLDUMP=360,400,401,402
exec ./R_T7A97AC19_pair.sh
