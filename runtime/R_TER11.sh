#!/bin/bash
# Card t_7a97ac19 — TER11: TER9=1 (hooks + watchdog de 1 s com esp/ebp do CPU
# principal) + CSALL=1 (filtrado: so' ebp insano / callee-saved destruido fora
# do par SEH) + DSPCHK=1.  Binario /tmp/bfh-ter11.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER11
export BIN=/tmp/bfh-ter11
export MATCH=/tmp/matchTER11
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 DSPCHK=1 CSALL=1 CSALL_MAX=40"
exec ./R_T7A97AC19_pair.sh
