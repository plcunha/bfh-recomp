#!/bin/bash
# card t_283f7bbd — ENG2: montar o nivel pelo MOTOR, DEPOIS do GM Game Start.
# Unica diferenca em relacao ao RUN_NET2/GS1: GUESTCALL=40acff:&115ca84:250000
#   - 0x40acff = BF2Engine::startTutorial -> hostServer("seaside_skirmish","gpm_tut")
#     -> start-game 0x408d3b -> ramo SERVIDOR (GSIsServer=1, o getter NAO esta
#     interceptado fora da janela do FORCEJOIN) -> GameServer::start ->
#     maplist -> Game::loadLevel 0x4e8f5f -> LevelManager::startLevel 0x51415e.
#   - &115ca84 = [0x115ca84] = o BF2Engine (`this`), lido em runtime.
#   - 250000 ms = ~250 s de host time: depois do join (~200 s) e do Game Start
#     (~205 s), com o objeto de view pos-join ja' criado (dispatch ~676).
# Tudo o mais identico ao GS1/ENG1: A/B limpo na linha de comando tambem
# (BFH_CMDLINE volta ao baseline, sem +loadLevel).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ENG2}
export BIN=${BIN:-/tmp/bfh-net2}
export MATCH=${MATCH:-/tmp/matchENG2}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-0}
export CLIT=${CLIT:-620}
export GLDUMP=${GLDUMP:-400,401,402,700,760,820,900,1000}
mkdir -p "/tmp/match${TAG}"
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
GS=""
for d in 5 8 12 18 25 35 50 70 100 140; do GS="$GS,$d:18:00"; done
for d in 10 20 40 80; do GS="$GS,$d:22:00"; done
for d in 15 30 60; do GS="$GS,$d:19:00"; done
export SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000$GS"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} OYCHAIN=1 OYCCAP=400 OYCPER=100 OYHDBG=1 OYHCAP=60 DSPTGT=${DSPTGT:-50000000,58000000} DSPTGT_MAX=${DSPTGT_MAX:-40} SCRLOADGAME=${SCRLOADGAME} SCRLOADGAME_NAME=seaside_skirmish NCHTAB=1 NCRECD=1 ${EXTRAK:-}"
export GUESTCALL=${GUESTCALL:-'40acff:&115ca84:250000'}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,430,440,460,480,500,520 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 SCRTRACE=1 SCREENNEW=0 SCRF5TRACE=1 SCRFORCE=1 SCRLEVEL=0 SCRRESTORE=0 $EXTRAK"
export BFH_CMDLINE=${BFH_CMDLINE:-"bfheroes.exe +sessionId=0 +autoLogin 1 +gameMode=1 +soldierName POCHero"}
exec ./R_T7A97AC19_pair.sh
