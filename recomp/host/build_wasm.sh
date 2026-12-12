#!/bin/bash
# Builds the same host for WebAssembly with Emscripten and runs it under Node.
#   host/objwasm/*.o  ->  host/bfh-host.js + .wasm
set -e
RECOMP=/root/bfh-work/recomp
GEN=${GEN:-$RECOMP/lift/gen-exe-C}
RT=$RECOMP/lift/runtime
HOST=$RECOMP/host
OBJ=$HOST/objwasm
EMSDK=/root/emsdk
EMCC=$EMSDK/upstream/emscripten/emcc
NODE=$EMSDK/node/24.19.0_64bit/bin/node
JOBS=${JOBS:-$(nproc)}
# Everything the guest owns lives below GLOBAL_BASE; the runtime's own stack and heap sit above it.
# --no-stack-first (the default with -sGLOBAL_BASE): static data at GLOBAL_BASE, the runtime stack directly below it.
# The guest window is 0x00400000..0x10000000, so the stack has to live in the hole between the end of the image
# (0x012C3000) and the guest heap.
CFLAGS="-O1 -w -c -I$RT -I$HOST -sGLOBAL_BASE=67108864"
LDFLAGS="-O1 -sGLOBAL_BASE=67108864 -sINITIAL_MEMORY=268435456 -sALLOW_MEMORY_GROWTH=0 \
  -sSTACK_SIZE=46137344 -sNODERAWFS=1 -sEXIT_RUNTIME=1 -sENVIRONMENT=node -sASSERTIONS=0"

mkdir -p "$OBJ"
if [ "$1" != "linkonly" ]; then
  echo "compiling generated C ($(ls $GEN/*.c | wc -l) files) with $JOBS jobs"
  ls "$GEN"/*.c | xargs -P "$JOBS" -I{} sh -c \
    'o="'"$OBJ"'/$(basename {} .c).o"; [ -f "$o" ] && [ "$o" -nt "{}" ] && [ "$o" -nt "'"$RT"'/rt.h" ] && exit 0; '"$EMCC $CFLAGS"' "{}" -o "$o"' \
    || { echo "generated compile failed"; exit 1; }
  echo "compiling the runtime and the host"
  for f in "$RT/rt.c" "$HOST/host.c" "$HOST/hle_crt.c" "$HOST/hle_kernel32.c" "$HOST/hle_user32.c" "$HOST/hle_misc.c" "$HOST/gaps.c"; do
    "$EMCC" $CFLAGS "$f" -o "$OBJ/$(basename $f .c).o"
  done
fi

echo "linking"
"$EMCC" $LDFLAGS "$OBJ"/*.o -o "$HOST/bfh-host.js"
ls -la "$HOST/bfh-host.js" "$HOST/bfh-host.wasm"
