#!/bin/bash
# Card t_60081e67 — rodada de gate G2B com o binario de aceite do card pai (T9FIX).
# Wrapper obrigatorio: o pair script faz `pkill -9 -f "$BIN"`; passar o caminho do
# binario no argv do shell chamador mata o proprio shell (medido 2x no board).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G2B
export BIN=/tmp/bfh-ter17
export MATCH=/tmp/matchG2B
export CLIT=260
export SRVT=380
export GLDUMP=200,340,400
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1"
exec ./R_T60081E67_gate.sh
