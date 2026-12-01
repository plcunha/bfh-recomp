#!/bin/bash
# card t_504589ee — recarga REAL do nivel pos-join (Game::loadLevel) + sonda de
# matriz/call-site do frame.  BIN mora aqui (pkill -9 -f "$BIN" mataria o shell).
#   SCRLOADGAME=402 -> em present>=402 chama Game::loadLevel("seaside_skirmish")
#   SCNLOG_AT=...   -> despeja [scnlogat] M/v0 naqueles presents
#   GUESTBT=...     -> call-site (pilha guest) dos 6 primeiros draws desses presents
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-LG1}
export BIN=${BIN:-/tmp/bfh-cam2}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export CLIT=${CLIT:-480}
export GLDUMP=${GLDUMP:-400,401,402,404,410,420,460,520,600,700}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} SCNLOG_AT=${SCNLOG_AT:-402,404,410} GUESTBT=${GUESTBT:-402,404} SCRLOADGAME=${SCRLOADGAME:-402} ${EXTRAK:-}"
exec ./R_SCR21.sh
