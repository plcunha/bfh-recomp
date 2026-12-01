#!/bin/bash
# Card t_a54aaa59 — SC3: mesma rodada do SC2 ((10,3) em dispatch 420), com a
# mesma UI, para medir ONDE o guest fica preso quando os presents congelam.
# O instrumento desta rodada e' externo (gdb no processo do cliente durante a
# fase congelada): cada funcao liftada e' um C chamado sub_XXXXXXXX, entao a
# pilha HOST de cada thread nomeia a funcao que esta' girando.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-G1}
export BIN=${BIN:-/tmp/bfh-sc1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-330}
export SRVT=${SRVT:-290}
export FJAT=${FJAT:-400}
export GLDUMP=${GLDUMP:-401,440,600}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 VIEWWATCH=1 SCPOST_AT=420 SCPOST_KEEP=1 DRAWLOG=440 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
