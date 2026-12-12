#!/bin/bash
# Runs the WebAssembly build of the recompiled client under Node.
#   run_wasm_node.sh [logfile]
# NODERAWFS is on, so the guest's file APIs hit the real filesystem and the client reads mods/bfheroes directly.
set -e
HOST=/root/bfh-work/recomp/host
LOG=${1:-$HOST/out/boot-wasm.log}
cd "$HOST"
NODE=${NODE:-/root/emsdk/node/24.19.0_64bit/bin/node}
[ -x "$NODE" ] || NODE=$(command -v node)
BFH_BOOT_LOG="$LOG" BFH_EXE=${BFH_EXE:-/root/bfh-work/poc/game/bfheroes.exe} \
  timeout 900 "$NODE" bfh-host.js "$@" > "${LOG%.log}.out" 2>&1 || echo "exit=$?"
tail -20 "${LOG%.log}.out"
