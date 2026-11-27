#!/bin/bash
# Card t_60081e67 — rodada de gate G3 com o binario /tmp/bfh-ter24 (card pai
# t_4bd294c1: wrappers _Tree::_Erase + CLRSPIN/CLRCAP no clear da RendDX9).
# Nao passe o caminho do binario no argv do shell chamador: o pair script faz
# `pkill -9 -f "$BIN"` e mataria o proprio shell.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G3
export BIN=/tmp/bfh-ter24
export MATCH=/tmp/matchG3
export CLIT=560
export SRVT=500
export GLDUMP=200,340,400,402,410,420,440
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000"
exec ./R_T60081E67_gate.sh
