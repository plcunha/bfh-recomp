#!/bin/bash
# Card t_905fd3d8 — TER25: o quadro preto e' (a) alvo errado na captura,
# (b) composite final faltando ou (c) nivel desmontado depois de montado?
# Mede com pixels: DRAWLOG (cada draw + op de alvo/clear, em ordem, com o alvo
# ligado e o eip do guest), RTDUMP (conteudo do back buffer E de cada target
# que o frame escreveu) e PRESENTBT (quem chama Present no laco de 90 fps).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER25
export BIN=/tmp/bfh-t905
export MATCH=/tmp/matchTER25
export CLIT=560
export SRVT=500
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 DRAWLOG=340,360,400,402 RTDUMP=340,400,402 RTLOG=1 PRESENTBT=402"
export GLDUMP=200,400,402,420,440
exec ./R_T7A97AC19_pair.sh
