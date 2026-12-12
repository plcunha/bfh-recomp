#!/bin/bash
# Builds the native (Linux x86-32) host around the recompiled client.
#   host/obj32/*.o  ->  host/bfh-host
set -e
RECOMP=/root/bfh-work/recomp
GEN=${GEN:-$RECOMP/lift/gen-exe-C}
RT=$RECOMP/lift/runtime
HOST=$RECOMP/host
OBJ=$HOST/obj32
JOBS=${JOBS:-$(nproc)}
CC=${CC:-clang-16}
FLAGS="-m32 -O0 -w -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -I$RT -I$HOST"

mkdir -p "$OBJ"

if [ "$1" != "linkonly" ]; then
  echo "compiling generated C ($(ls $GEN/*.c | wc -l) files) with $JOBS jobs"
  ls "$GEN"/*.c | xargs -P "$JOBS" -I{} sh -c \
    'o="'"$OBJ"'/$(basename {} .c).o"; [ -f "$o" ] && [ "$o" -nt "{}" ] && [ "$o" -nt "'"$RT"'/rt.h" ] && exit 0; '"$CC $FLAGS"' -c "{}" -o "$o"' \
    || { echo "generated compile failed"; exit 1; }
  echo "compiling the runtime and the host"
  for f in "$RT/rt.c" "$HOST/host.c" "$HOST/hle_crt.c" "$HOST/hle_kernel32.c" "$HOST/hle_user32.c" "$HOST/hle_misc.c"; do
    $CC $FLAGS -c "$f" -o "$OBJ/$(basename $f .c).o"
  done
fi

echo "linking"
$CC -m32 -no-pie -Wl,-Ttext-segment=0x50000000 -o "$HOST/bfh-host" "$OBJ"/*.o -lpthread -lm
ls -la "$HOST/bfh-host"
