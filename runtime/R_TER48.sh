#!/bin/bash
# Card t_958b2604 — TER48: o fix da cor do passe de cena ja mostra rt26/rt27 com conteudo; o PNG de
# present 400 e a tela de carregamento, e o cliente chega a present 4080+, entao o frame do
# nivel e mais tarde. Dump de 1000/2000/3000/4000 + RTDUMP 1000/2000/4000.
# e PNG de present 400/401 com o nivel visivel. GLMINI desligado (ele pinta magenta).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER48
export BIN=/tmp/bfh-t907
export MATCH=/tmp/matchTER48
export CLIT=300
export SRVT=290
export GLDUMP=1000,2000,3000,4000
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 GLRTDBG=1 RTLOG=1 RTDUMP=1000,2000,4000"
exec ./R_T7A97AC19_pair.sh
