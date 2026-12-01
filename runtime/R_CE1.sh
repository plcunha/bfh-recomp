#!/bin/bash
# Card t_ce534133 — CE1: por que o scoreboard (present 401+) nao submete draw de UI.
#  FXTRACE=402,403  toda chamada ao device nesse frame (ordem completa)
#  VSFMT=1          call site + formato de todo vsprintf_s (quem monta os .tga)
#  TEXLOG=400,401,402  bind de textura por draw
#  DRAWLOG=401,404  draw a draw
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE1}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 PRESSTOP=1 AA4NULL=1 CENSUS=1 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,404 FXTRACE=402,403 VSFMT=1 TEXLOG=400,401,402 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
