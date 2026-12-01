#!/bin/bash
# Card t_0c5c77dc — N4: A/B de CONTROLE.  MESMO binario/receita de N2 (bfh-bus2,
# FJAT=400) mas SEM os knobs de materializacao da rede (NETINIT/NETCONN/NETOPIMPL/
# NETTRANSPORT).  Com NCDBG=1/NCSEND=3/NCPARSE=1 o log mostra o ponto exato onde o
# datagrama morre: singleton[0x11fcce0] e [conn+0x164] do caminho do send.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-NET4}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-330}
export SRVT=${SRVT:-350}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403 SCENELOG=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
