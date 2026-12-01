#!/bin/bash
# Wrapper para rodar com um BIN novo sem que o caminho do binario apareca na
# linha de comando do shell chamador (o R_T7A97AC19_pair.sh faz `pkill -9 -f
# "$BIN"`, e isso mataria o proprio worker se o path estivesse na cmdline dele).
# Uso: ./run_tag.sh <TAG> <BIN> [VAR=val ...]
set -u
TAG="$1"; shift
while IFS= read -r line; do
  [ -z "$line" ] && continue
  case "$line" in \#*) continue;; esac
  export "$line"
done < /tmp/runtag.cfg
export TAG
cd /root/bfh-work/bfh-runtime || exit 1
exec ./R_SCR21.sh
