#!/bin/bash
# Card t_905fd3d8 — TER28: e se o CompileShader do D3DX FALHAR em vez de devolver
# um programa vazio?  Mede se o renderer tem um caminho fixed-function para o
# mundo (SetTransform != 0 / draws de cena com matriz) ou se simplesmente nada
# mais e' desenhado.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER28
export BIN=/tmp/bfh-t905c
export MATCH=/tmp/matchTER28
export CLIT=300
export SRVT=290
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 D3DXFAIL=1 RTLOG=1 RTDUMP=400 DRAWLOG=360,400 DRAWDUMP=400"
export GLDUMP=200,340,360,400,402
exec ./R_T7A97AC19_pair.sh
