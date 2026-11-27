#!/bin/bash
# Card t_7a97ac19 — TER10: CSALL=1 (mede quem destroi ebx/esi/edi/ebp na
# fronteira de toda chamada indireta; NAO conserta) + DSPCHK=1 (esp fora das
# duas janelas legitimas) no /tmp/bfh-ter10.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER10
export BIN=/tmp/bfh-ter10
export MATCH=/tmp/matchTER10
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 DSPCHK=1 CSALL=1 CSALL_MAX=60"
exec ./R_T7A97AC19_pair.sh
