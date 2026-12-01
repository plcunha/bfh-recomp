#!/bin/bash
# Card t_ea9737f1 — EA3: a logica de INGAME (ClientGameLogic) e' tickada alguma vez?
#   0x513bcc = GameLogic[8]  (implementacao base de update; slot 10 de ClientGameLogic)
#   0x504a7e = ClientGameLogic slot 10
#   0x504a52 = ClientGameLogic slot 12 (o que a cadeia do FORCEJOIN chama)
#   0x50fdd4 = callback que posta a mensagem (10,4) -- o pedido de tick de logica
#   LOGICGL=20 -> ledger do global da logica ativa
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-EA3}
export BIN=${BIN:-/tmp/bfh-lg1}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-290}
export GLDUMP=${GLDUMP:-}
export EXTRA="PRESSTOP=1 CENSUS=1 LOGICGL=20 GTRACE=0x513bcc,0x504a7e,0x504a52,0x50fdd4 GTRACE_ARGS=0 GTRACE_REGS=0 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
