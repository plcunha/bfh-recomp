#!/bin/bash
# Card t_7a97ac19 — TER9: hooks TER9 (0x9cd7a7 / 0x945dbf, checagem de esp +
# anel) e EBPGUARD=1 (ebp virou inteiro pequeno com backtrace guest) no
# binario /tmp/bfh-ter9.  Config no arquivo (nao no argv) porque o script par
# chama `pkill -9 -f "$BIN"`.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER9
export BIN=/tmp/bfh-ter9
export MATCH=/tmp/matchTER9
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 EBPGUARD=1"
exec ./R_T7A97AC19_pair.sh
