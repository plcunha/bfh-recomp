#!/bin/bash
# Card t_7a97ac19 — TER14: SEHFIX3=1 (par SEH do exe 0x8adf27/0x8adf5a ->
# 0x8adfff: restaura ebp=P antes do epilogo e esi/edi/ebx depois) + SEH3DBG.
# Mede se o nivel fecha (presents > 351, census novo, PNG diferente).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER14
export BIN=/tmp/bfh-ter14
export MATCH=/tmp/matchTER14
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 SEHFIX3=1 SEH3DBG=1"
exec ./R_T7A97AC19_pair.sh
