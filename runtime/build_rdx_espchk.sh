#!/bin/bash
# card t_7bded549: recompile the lifted RendDX9 shards with the ESP guard.
# The generated .c files are not edited: each shard is copied and the only
# change is `c->esp = c->ebp;` -> ESP_SET_FROM_EBP(); (same line count, so
# __LINE__ in the log maps 1:1 to gen/rdx/shard_XXXX.c).
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/rdx
OUT=${OUT:-/tmp/rdxchk_all}
mkdir -p "$OUT/src" "$OUT/obj"
cd "$SRC" || exit 1
for f in shard_*.c; do
  sed 's/c->esp = c->ebp;/ESP_SET_FROM_EBP();/g' "$f" > "$OUT/src/$f"
done
echo "copies: $(ls "$OUT/src" | wc -l)  substitutions total: $(grep -h -c 'ESP_SET_FROM_EBP()' "$OUT"/src/*.c | paste -sd+ | bc)"
ls "$OUT"/src/*.c | xargs -P 4 -I{} sh -c '
  b=$(basename {})
  o='"$OUT"'/obj/${b%.c}.o
  [ -f "$o" ] && [ "$o" -nt {} ] && exit 0
  if gcc -O0 -w -DNFSU2_ESPCHK -I/root/bfh-work/bfh-runtime -I'"$SRC"' -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o "$o" 2> '"$OUT"'/obj/${b%.c}.err; then
    echo "ok   $b $(stat -c %s "$o")"
  else
    echo "FAIL $b"; tail -3 '"$OUT"'/obj/${b%.c}.err
  fi
'
echo DONE_ESPCHK > "$OUT/obj/done.txt"
