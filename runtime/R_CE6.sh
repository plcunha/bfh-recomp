#!/bin/bash
# Card t_ce534133 — CE6: quem deveria produzir UI no ingame e por que nao produz.
#  PLDBG=-1        Player LOCAL de verdade (getLocalPlayer) a cada 300 dispatches
#  COLLECTDBG=2    o vetor de views que a coleta 0x4882de ve (a cada 200 chamadas)
#  HUDDBG=-1       estado do BF2HudManager (vt, +428, +b8/+c0) a cada 300 dispatches
#  HEAPSCAN        existem instancias vivas de SwiffPlayer (0x705eb6c4) e do
#                  AdsViewer/EasyWeb (0x7060985c) no ingame?  snapshots em varios
#                  dispatches (front end + nivel + 401+).
#  DTTRACE=1 SWFIV=1  movie::advance por frame (front end vs ingame)
#  CENSUS=1        draws/UI por present (vem do pair script)
#  GLDUMP=402      PNG do frame de 4 draws
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CE6}
export BIN=${BIN:-/tmp/bfh-t918}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-402}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 PRESSTOP=1 AA4NULL=1 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 DRAWLOG=402,404 PLDBG=-1 COLLECTDBG=2 HUDDBG=-1 HEAPSCAN=0x705eb6c4,0x7060985c HEAPSCAN_AT=600 HEAPSCAN_EVERY=900 DTTRACE=1 SWFIV=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
