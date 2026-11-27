#!/bin/bash
# Card t_7a97ac19 — TER13: hook automatico do callee virtual [vt+0xa8] de
# sub_009cd7a7 (instalado na 1a entrada, com dispatch_patch, que o fast path de
# DISPATCH_CALL respeita) + TER9 + DSPCHK.  Mede se o callee devolve ebp=1.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER13
export BIN=/tmp/bfh-ter13
export MATCH=/tmp/matchTER13
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 DSPCHK=1 CSALL=1 CSALL_MAX=20"
exec ./R_T7A97AC19_pair.sh
