#!/bin/bash
# Card t_392ed144 — G2: o caminho HOST (fase SERVIDOR do 0x408d3b em dispatch 350)
# da ao cliente um player local/PCO/camera?  O A/B B1 x B3 ja' provou que o corte
# 66->4 e' a fase CLIENTE falhando e zerando [0x116e390].  Aqui: NAO joinar
# (FJAT=6000), deixar o ramo SERVIDOR montar o GameClient + nivel, e medir
# getLocalPlayer / PCO / Soldier / Camera / views / HUD no MESMO processo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-G2}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-200}
export SRVT=${SRVT:-210}
export FJAT=${FJAT:-6000}
export GLDUMP=${GLDUMP:-401,900}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 DRAWLOG=401,900 PLDBG=-1 BKWATCH=1 HUDDBG=-1 VIEWPROBE=1 VIEWWATCH=1 COLLECTDBG=1 HEAPSCAN=0xdf363c,0xe06254,0xdee8dc,0xe1eb3c HEAPSCAN_AT=700 HEAPSCAN_EVERY=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
