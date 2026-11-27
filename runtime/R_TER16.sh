#!/bin/bash
# Card t_7a97ac19 — TER16: sondas T9P no CORPO liftado de sub_009ce773
# (gen/all2/shard_0034.c): mede esp/ebp/esi/edi/ebx depois de cada chamada e o
# alvo real de [eax+0x50]/[eax+0x48]/[eax+0x14]/[eax+0x18].
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER16
export BIN=/tmp/bfh-ter16
export MATCH=/tmp/matchTER16
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1"
exec ./R_T7A97AC19_pair.sh
