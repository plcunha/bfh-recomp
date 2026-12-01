#!/bin/bash
# Card t_ce534133 — SP1: nomear o ciclo que congela o cliente a partir do present 401.
#  TER9=1   hooks em 0x9cd7a7 (Ref2System vt+0x48) e 0x945dbf (BF2HudManager vt+0x1c):
#                   entrada/saida com esp/ebp de cada uma (o 50o 9cd7a7 nunca retorna).
#  SPINBT=1         quando o eip repete com esp andando, despeja a pilha (enderecos de
#                   codigo em ordem + histograma) -> nomeia o ciclo de recursao.
#  CENSUS/DRAWLOG/FXTRACE   frame 401+ do device (4 draws) para correlacionar com o loop.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-SP1}
export BIN=${BIN:-/tmp/bfh-spin1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-320}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 CSREG=1 TER9=1 SPINBT=1 PRESSTOP=1 AA4NULL=1 CENSUS=1 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=401,402,403 FXTRACE=402,403 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
