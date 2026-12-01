#!/bin/bash
# Card t_958b2604 — TER46: o repro EGL minimo DESENHA (alvo inteiro pintado), entao o
# delta esta no estado que o backend deixa entre o clear do guest e o draw. GLMINI=1 roda
# um experimento escalonado no MESMO FBO do rt26 (clear magenta -> triangulo estatico ->
# clear magenta -> draw do guest), com leitura crua de pixels em vez de "distinct=1".
# Evidencia: linhas [mini] no log do cliente.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER46
export BIN=/tmp/bfh-t907
export MATCH=/tmp/matchTER46
export CLIT=300
export SRVT=290
export GLDUMP=400
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 GLRTDBG=1 GLMINI=1"
exec ./R_T7A97AC19_pair.sh
