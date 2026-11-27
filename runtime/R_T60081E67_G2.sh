#!/bin/bash
# Card t_60081e67 — rodada de ACEITE (G2). Mesmo caminho do TER17 (t_7a97ac19),
# com FAULTSTOP=1000 para encerrar no spin pos-load (rip unico) em vez de deixar
# 500k faults de um muro que nao e' o deste card.  GLDUMP=401 garante PNG novo.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G2
export BIN=/tmp/bfh-ter17
export MATCH=/tmp/matchG2
export LOGDIR=/tmp
export CLIT=420
export SRVT=380
export GLDUMP=200,340,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 FAULTSTOP=1000"
exec ./R_T60081E67_gate.sh
