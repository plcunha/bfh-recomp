#!/bin/bash
# Card t_0c5c77dc — N8: transporte do PROPRIO JOGO (sem ponte de send) + NPPAUTO=1
# no servidor.  Medido em N7: o transporte do jogo ENVIA (sendto 78 B ok) mas o
# servidor nao mandava o CHALLENGE porque ele so' reconhecia "socket#2" por PORT
# de origem diferente -- aqui o jogo fala tudo pelo MESMO socket (35915).  O
# NPPAUTO do R100_server responde o NPP a QUALQUER datagrama de classe 1.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-NET8}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-450}
export SRVT=${SRVT:-470}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export NPPAUTO=${NPPAUTO:-1}
export GLDUMP=${GLDUMP:-401,500,600}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,500 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCPARSE=1 NETTS=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
