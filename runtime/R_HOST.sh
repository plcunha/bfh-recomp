#!/bin/bash
# Card t_392ed144 — RECEITA CANONICA do 401+ ingame: caminho HOST.
# Medido (R322): a fase SERVIDOR do 0x408d3b (dispatch 350) cria o GameClient, carrega o
# nivel, faz nascer o player local (vt 0xdf363c) com PCO (+a4) / kit (+b0) / OverheadCamera
# (0xe1fe6c) / FreeCamera (0xe20024), e o 0x4882de passa a empurrar 1 view por frame.
# A fase CLIENTE (join) NAO roda aqui (FJAT=6000) porque o NetClient::connect devolve 4
# (timeout, 0 datagramas no udp/18567) e o ramo de falha ZERA [0x116e390].
#   desejado: draws=66 (66.037 tris) em 401+, getLocalPlayer != 0, list n=1, faults < 5000.
# uso: TAG=HOST CLIT=420 ./R_HOST.sh
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-HOST}
export BIN=${BIN:-/tmp/bfh-g4}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-420}
export SRVT=${SRVT:-430}
export FJAT=${FJAT:-6000}          # NAO joinar: o join de cliente apaga o GameClient
export FJSRV=${FJSRV:-350}         # ramo SERVIDOR: cria GameClient + nivel + player local
export GLDUMP=${GLDUMP:-401,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 VIEWWATCH=1 COLLECTDBG=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
