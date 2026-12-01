#!/bin/bash
# Card t_0c5c77dc — N7: o teste LIMPO.  Transporte do PROPRIO JOGO, sem a ponte
# HLE de send (NCSEND ausente => g_nc_bridge/g_nc_rx desligados):
#   NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1   (cria [gm+0x1e8] e o
#   [conn+0x164] do transporte, que e' o campo exigido por 0x8e5aae)
# Medido em N4 (sem knobs, com ponte): [gm+0x1e8]=0 -> GATE 0x8b988c=0 -> send
# nao sai; os 4 datagramas do servidor vinham todos da ponte (mesmo port origem).
# Aqui a pergunta e': o send do JOGO (0x7877d1 -> ... -> sendto) entrega?
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-NET7}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-450}
export SRVT=${SRVT:-470}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,500,600}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,500 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCPARSE=1 NETTS=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
