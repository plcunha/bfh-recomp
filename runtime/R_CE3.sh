#!/bin/bash
# Card t_ce534133 — CE3: quem toca o filme do scoreboard?
#  GTRACE=0x705871b8 (SwiffRender do SwiffPlayer) e 0x70598ae0 (movie::advance)
#  -> diz, por frame, se o render e o advance do filme sao chamados e com que objeto (ecx).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE3}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x705871b8,0x70598ae0 DRAWLOG=402,404 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
