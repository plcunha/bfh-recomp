#!/bin/bash
# compile all chunk files of a generated tree at -m64 for the difftest harness
set -u
GEN=${1:-/root/bfh-work/recomp/lift/gen-exe-B}
OUT=${2:-/root/.hermes/cache/scratch/obj64}
mkdir -p "$OUT"
ls "$GEN"/fn_*.c | xargs -P 12 -I{} bash -c 'f={}; b=$(basename "$f" .c); clang-16 -std=c11 -O0 -w -c -I/root/bfh-work/recomp/lift/runtime "$f" -o "'"$OUT"'/$b.o" 2>/dev/null || echo "FAIL $f"'
ls "$OUT"/fn_*.o | wc -l
