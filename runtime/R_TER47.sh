#!/bin/bash
# Card t_958b2604 — TER47: fix da cor do passe de cena (com.c escrevia a cor em out->*
# e o tail do else sobrescrevia com col[]=0 do decl do mundo). Prova exigida:
# GLRTDBG (draw/pre-draw), RTDUMP=400,401 (rt26/rt27 com > 1 cor, back buffer composto)
# e PNG de present 400/401 com o nivel visivel. GLMINI desligado (ele pinta magenta).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER47
export BIN=/tmp/bfh-t907
export MATCH=/tmp/matchTER47
export CLIT=300
export SRVT=290
export GLDUMP=360,380,400,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 GLRTDBG=1 RTLOG=1 RTDUMP=395,400,401"
exec ./R_T7A97AC19_pair.sh
