#!/bin/bash
# Card t_7a97ac19 — TER8: ESPCHK=1 na rodada herdada (TER7) para nomear quem
# quebra o esp.  A config vive AQUI (e nao no argv) porque o script par chama
# `pkill -9 -f "$BIN"` e um argv que contenha o caminho do binario mata o
# proprio shell que o chamou (medido duas vezes).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER8
export BIN=/tmp/bfh-ter6
export MATCH=/tmp/matchTER8
export CLIT=420
export SRVT=380
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 ESPCHK=1"
exec ./R_T7A97AC19_pair.sh
