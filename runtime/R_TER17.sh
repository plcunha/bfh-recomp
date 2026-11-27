#!/bin/bash
# Card t_7a97ac19 — TER17: T9FIX=1 no alvo medido no TER16 (0x701f6d61, que
# devolve esp 0x68 abaixo e ebp=1).  Prova que a restauracao de ABI na
# fronteira libera o frame 349 (presents > 351 / census novo / PNG diferente).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER17
export BIN=/tmp/bfh-ter17
export MATCH=/tmp/matchTER17
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1"
exec ./R_T7A97AC19_pair.sh
