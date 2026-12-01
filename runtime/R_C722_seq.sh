#!/bin/bash
# card t_c722120a — roda os TRES gates na build limpa /tmp/bfh-c722, em serie,
# cada um com o flock de /tmp/bfh_run.lock do pair script (1 rodada por vez).
#   CL2  : SEM FAULTBATCH (env -u)          -> certifica o default compilado
#   CL3  : FAULTBATCH=262144 explicito      -> tem que dar o MESMO frame do CL2
#   CL0B : FAULTBATCH=0                     -> contraste (~37k faults)
cd /root/bfh-work/bfh-runtime || exit 1
BIN=/tmp/bfh-c722
LOGD=/root/bfh-work/bfh-runtime/runtime/t_c722120a/driver
mkdir -p "$LOGD"

run(){
  local tag="$1"; shift
  echo "[driver] $(date +%H:%M:%S) start $tag env: $*" >&2
  env -u FAULTBATCH "$@" TAG="$tag" BIN="$BIN" ./R_CL_t_c722120a.sh
  local rc=$?
  echo "[driver] $(date +%H:%M:%S) end $tag rc=$rc" >&2
}

run CL2 CLIT=920
run CL3 CLIT=920 FAULTBATCH=262144
run CL0B CLIT=1500 FAULTBATCH=0
echo "[driver] $(date +%H:%M:%S) all done" >&2
