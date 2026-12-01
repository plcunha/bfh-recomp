#!/bin/bash
# Card t_0c5c77dc — N5: discriminador do PARK pos-join.  Igual a N2/N3 (mesmo
# binario, FJAT=400, transporte materializado) mas com NETOPIMPL=1: o shim do
# ServiceHub NAO injeta a completion falsa do pos-join (netop_postjoin so' roda em
# NETOPIMPL>=8).  Medido em N3: essa completion chama 0x8e9461, leva a conexao
# 5 -> 3 e ZERA [gm+0x1e8] (GATE 0x8b988c -> 0) logo depois do "GM: Sent roster
# ack".  Se o frame voltar a apresentar com draws=66, o park e' o shim.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-NET5}
export BIN=${BIN:-/tmp/bfh-bus2}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-480}
export SRVT=${SRVT:-500}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,500,600}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,500 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=1 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
