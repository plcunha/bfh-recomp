#!/bin/bash
# Card t_ce534133 — CE4: o tick do filme depois da transicao.
#  DTTRACE=1  cada chamada de MainMenuLogic::update (0x4c570c): ret (quem chama),
#             this, vt, player=[this+0xc], pvt[0x24]; resumo a cada 500.
#  SWFIV=1    conta movie::advance (0x70598ae0) e imprime o movie por amostra.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE4}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 DTTRACE=1 SWFIV=1 DRAWLOG=402,404 TEXLOG=402 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
