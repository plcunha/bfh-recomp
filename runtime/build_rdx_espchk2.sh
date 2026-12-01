#!/bin/bash
# card t_7bded549 — rebuild SÓ os shards do caminho HUD score com o guard de esp
# + RDX_ENTER nas 5 funcoes da cadeia.  Os demais .o vem prontos de /tmp/rdxobj.
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/rdx
OUT=${OUT:-/tmp/rdxchk2}
OBJ=$OUT/obj
mkdir -p "$OBJ"
cp -f /tmp/rdxobj/shard_*.o "$OBJ"/ 2>/dev/null
# instrumenta: leave -> ESP_SET_FROM_EBP(); entrada das 5 funcoes -> RDX_ENTER();
for sh in 0015 0008 0001 0000; do
  sed -e 's/c->esp = c->ebp;/ESP_SET_FROM_EBP();/g' \
      -e 's|^void sub_70006fb4(CPU \*restrict c) {|void sub_70006fb4(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_7000a353(CPU \*restrict c) {|void sub_7000a353(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_70001442(CPU \*restrict c) {|void sub_70001442(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_70004e21(CPU \*restrict c) {|void sub_70004e21(CPU *restrict c) { RDX_ENTER();|' \
      -e 's|^void sub_70001b22(CPU \*restrict c) {|void sub_70001b22(CPU *restrict c) { RDX_ENTER();|' \
      "$SRC/shard_$sh.c" > "$OUT/shard_$sh.c"
  if ! gcc -O0 -w -DNFSU2_ESPCHK -I/root/bfh-work/bfh-runtime -I"$SRC" \
        -I/root/bfh-work/nfsu2-web-src/gen/all2 -c "$OUT/shard_$sh.c" -o "$OBJ/shard_$sh.o"; then
    echo "FAIL shard_$sh"; exit 1
  fi
  echo "ok shard_$sh $(stat -c %s "$OBJ/shard_$sh.o")"
done
echo DONE
