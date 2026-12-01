#!/bin/bash
# card t_283f7bbd — ENG1: montar o nivel pelo MOTOR depois do GM Game Start.
# Unica diferenca em relacao ao RUN_NET2 (baseline GS1): a linha de comando do
# engine ganha as opcoes NATIVAS +loadLevel / +gameMode (tabela de opcoes do
# BF2Engine::parseCommandLine, strings em 0x9275c0 "loadLevel" e 0x927774
# "gameMode"; o help diz "Set the level to load" / "Sets the game mode").
# EXTRA e EXTRAK sao IDENTICOS ao RUN_NET2: A/B limpo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ENG1}
export BIN=${BIN:-/tmp/bfh-net2}
export MATCH=${MATCH:-/tmp/matchENG1}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-0}
export CLIT=${CLIT:-560}
export GLDUMP=${GLDUMP:-400,401,402,620,640,660,700,760,820,900}
mkdir -p "/tmp/match${TAG}"
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
GS=""
for d in 5 8 12 18 25 35 50 70 100 140; do GS="$GS,$d:18:00"; done
for d in 10 20 40 80; do GS="$GS,$d:22:00"; done
for d in 15 30 60; do GS="$GS,$d:19:00"; done
export SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000$GS"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} OYCHAIN=1 OYCCAP=400 OYCPER=100 OYHDBG=1 OYHCAP=60 DSPTGT=${DSPTGT:-50000000,58000000} DSPTGT_MAX=${DSPTGT_MAX:-40} SCRLOADGAME=${SCRLOADGAME} SCRLOADGAME_NAME=seaside_skirmish NCHTAB=1 NCRECD=1 ${EXTRAK:-}"
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,430,440,460,480,500,520 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 SCRTRACE=1 SCREENNEW=0 SCRF5TRACE=1 SCRFORCE=1 SCRLEVEL=0 SCRRESTORE=0 $EXTRAK"
# opcoes nativas do engine (A/B: so esta linha muda)
export BFH_CMDLINE=${BFH_CMDLINE:-"bfheroes.exe +sessionId=0 +autoLogin 1 +gameMode=1 +soldierName POCHero +loadLevel seaside_skirmish"}
exec ./R_T7A97AC19_pair.sh
