#!/bin/bash
# card t_ea9ec990 — build de MEDICAO: shards do RendDX9 com o trace de delta de
# esp DENTRO de sub_701f6c0b (prep_oyd_trace.py) + o wrapper ABI do /Oy.
# Uso: RDXOBJ=/tmp/rdxobjOYD ./build_oyd.sh
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/rdx
RT=/root/bfh-work/bfh-runtime
OUT=${RDXOBJ:-/tmp/rdxobjOYD}
mkdir -p "$OUT" "$OUT/src"
rm -f "$OUT"/src/shard_*.c
DSTDIR="$OUT/src" python3 "$RT/prep_exe_espchk.py" "$SRC"/shard_*.c
python3 "$RT/prep_oyd_trace.py" "$OUT/src/shard_0011.c" sub_701f6c0b \
                               "$OUT/src/shard_0015.c" sub_7000b6d6 \
                               "$OUT/src/shard_0007.c" sub_7000ab8c || exit 1
ls "$OUT"/src/shard_*.c | xargs -P 6 -I{} sh -c '
  b=$(basename {} .c)
  if nice -n 19 gcc -O0 -w -DNFSU2_ESPCHK -I'"$RT"' -I'"$SRC"' -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o '"$OUT"'/$b.o 2> '"$OUT"'/$b.err; then
    echo "ok   $b $(stat -c %s '"$OUT"'/$b.o)"
  else
    echo "FAIL $b"; tail -5 '"$OUT"'/$b.err
  fi
'
SH11="$OUT/shard_0011.o"
if [ -f "$SH11" ] && nm "$SH11" | grep -q ' T sub_701f6c0b$'; then
  objcopy --redefine-sym sub_701f6c0b=sub_701f6c0b_lifted "$SH11" && \
    echo "  objcopy $SH11: sub_701f6c0b -> sub_701f6c0b_lifted (wrapper ABI /Oy)"
fi
echo DONE_OYD
