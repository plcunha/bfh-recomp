#!/bin/bash
# Card t_e45b2718 — JP1: o laço de frame do front end depois do join OK.
# Igual a NET3 (mesmo binário bus2 + knobs de rede + ponte), com o probe novo
# JPROBE=1 (pool_joinprobe.c) que mede, na entrada do corpo de sub_00401078:
#   [esi+0x48] (bail do laço), [esi+0x86] (Sleep 100), [esi+0x8c] (gate do tick),
#   [esi+0x84], [0x115cdc8], [0x10f1474] ("precisa redesenhar"), GameClient,
#   o id de evento do switch de 24 casos e o busy-wait de frame rate.
# CIGATE=1 junto: estado do EABackend (state180/168/17c) antes/depois do park.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-JP4}
export BIN=${BIN:-/tmp/bfh-jp4}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-230}
export SRVT=${SRVT:-500}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,405,410,420,430,440,500}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,500 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 SCREENRESTORE=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
