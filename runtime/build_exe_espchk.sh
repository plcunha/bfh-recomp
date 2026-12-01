#!/bin/bash
# card t_eb093bc6: recompile os shards do EXE (gen/all2) com o guard de esp
# (-DNFSU2_ESPCHK), num OBJ isolado (/tmp/bfhobjEXE) que e' copia de /tmp/bfhobj4.
#
# Instrumentacao (prep_exe_espchk.py, 1 linha -> 1 linha; __LINE__ mapeia 1:1 no
# gen/all2/shard_XXXX.c):
#   1. `c->esp = c->ebp;`        -> ESP_SET_FROM_EBP();   (leave)
#   2. `c->esp = (uint32_t)(X);` -> ESP_SETQ(X);          (mov/pop/xchg/and/add/sub esp)
#   3. entrada de cada funcao    -> RDX_ENTER();
# V2 (10:05): item 2 e 3 entraram depois que a medicao mostrou esp=0x30/0x3c em
# pops SEM nenhum leave/pop ruim antes -- a escrita de esp nao era push/pop/leave.
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/all2
RT=/root/bfh-work/bfh-runtime
OUT=${OUT:-/tmp/bfhobjEXE}
mkdir -p "$OUT" "$OUT/src"
for f in /tmp/bfhobj4/shard_*.o; do
  b=$(basename "$f")
  [ -f "$OUT/$b.espchk" ] || cp -f "$f" "$OUT/$b"
done
rm -f "$OUT"/src/shard_*.c
DSTDIR="$OUT/src" python3 "$RT/prep_exe_espchk.py" "$SRC"/shard_*.c
ls "$OUT"/src/shard_*.c | xargs -P 6 -I{} sh -c '
  b=$(basename {} .c)
  if nice -n 19 gcc -O0 -w -DNFSU2_ESPCHK -I'"$RT"' -I'"$SRC"' -c {} -o '"$OUT"'/$b.o 2> '"$OUT"'/$b.err; then
    touch '"$OUT"'/$b.espchk
    echo "ok   $b $(stat -c %s '"$OUT"'/$b.o)"
  else
    echo "FAIL $b"; tail -5 '"$OUT"'/$b.err
  fi
'
# rename que o /tmp/bfhobj4 tinha por fora do build_f3d (sub_0093f3ce_full.c
# substitui o corpo do shard_0011)
if nm "$OUT/shard_0011.o" 2>/dev/null | grep -q ' T sub_0093f3ce$'; then
  objcopy --redefine-sym sub_0093f3ce=sub_0093f3ce_partial "$OUT/shard_0011.o"
  echo "  objcopy shard_0011.o: sub_0093f3ce -> sub_0093f3ce_partial"
fi
echo DONE_EXE_ESPCHK
