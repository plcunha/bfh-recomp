#!/bin/bash
# (card t_6237ddee) espera o build/porta ficarem livres e roda UMA rodada do gate.
set -u
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-R322A}
DEADLINE=$(( $(date +%s) + ${WAITMAX:-1500} ))
while [ "$(date +%s)" -lt "$DEADLINE" ]; do
  if ! pgrep -x exe >/dev/null && ! pgrep -f R100_server.py >/dev/null; then
    sleep 2                 # deixa o outro worker terminar o pkill/limpeza
    if ! pgrep -x exe >/dev/null && ! pgrep -f R100_server.py >/dev/null; then
      echo "[wait] livre em $(date +%H:%M:%S) -> rodando $TAG"
      mkdir -p /tmp/match39
      TAG=$TAG BIN=${BIN:-/tmp/bfh-nivel} FORCEJOIN_QUIT=0 CLIT=${CLIT:-110} SRVT=${SRVT:-200} \
      MATCH=/tmp/match39 GLDUMP=900,1400,2000,2600 \
      EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 OPENBT=1 VFSPROBE=1 VFSPROBE_AT=1120" \
      nice -n 19 ./R290_pair.sh 2>&1 | tail -30
      echo "[wait] $TAG terminou $(date +%H:%M:%S)"
      exit 0
    fi
  fi
  sleep 5
done
echo "[wait] DESISTIU: build/porta ocupados ate $(date +%H:%M:%S)"
exit 1
