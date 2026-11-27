#!/bin/bash
# Card t_0f2b6f29 — TER29: dumpar o FONTE HLSL de TODOS os efeitos que o renderer
# compila durante a carga do nivel (inclui os do mundo, que nao existiam no
# /tmp/fxsrc do front end), e reconfirmar decl/raw vertices + pixels do alvo.
# Curto: o join forcado acontece em t~220 s; CLIT=300 chega ao present 402.
cd /root/bfh-work/bfh-runtime || exit 1
mkdir -p /tmp/fxworld
export TAG=TER29
export BIN=/tmp/bfh-t905
export MATCH=/tmp/matchTER29
export CLIT=300
export SRVT=290
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 FXSRC=/tmp/fxworld RTLOG=1 RTDUMP=400,401 DRAWDUMP=400 DRAWLOG=360,400 TEXLOG=360"
exec ./R_T7A97AC19_pair.sh
