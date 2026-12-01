#!/bin/bash
# card t_eb093bc6 — guard de esp nos 18 shards do RendDX9 com a instrumentacao
# COMPLETA (leave + toda escrita de esp via ESP_SETQ + RDX_ENTER na entrada).
# A rodada do card pai (build_rdx_espchk.sh) so' cobria pop/push/leave, e a
# medicao CSALL mostrou que o esp morre numa chamada INDIRETA cujo alvo e'
# sub_701f7b5d (RendDX9) chamado de 0x701f7316 (`call *0x10(%eax)`).
set -u
SRC=/root/bfh-work/nfsu2-web-src/gen/rdx
RT=/root/bfh-work/bfh-runtime
OUT=${OUT:-/tmp/rdxobjESP}
mkdir -p "$OUT" "$OUT/src"
rm -f "$OUT"/src/shard_*.c
DSTDIR="$OUT/src" python3 "$RT/prep_exe_espchk.py" "$SRC"/shard_*.c
ls "$OUT"/src/shard_*.c | xargs -P 6 -I{} sh -c '
  b=$(basename {} .c)
  if nice -n 19 gcc -O0 -w -DNFSU2_ESPCHK -I'"$RT"' -I'"$SRC"' -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o '"$OUT"'/$b.o 2> '"$OUT"'/$b.err; then
    echo "ok   $b $(stat -c %s '"$OUT"'/$b.o)"
  else
    echo "FAIL $b"; tail -5 '"$OUT"'/$b.err
  fi
'
echo DONE_RDX_ESPCHK4

# (card t_58b3e962) ABI do /Oy: o corpo de sub_701f6c0b (RendDX9, `ebp` como
# registrador) e' chamado de 0x701f7c79 dentro de sub_701f7b5d; se ele devolver
# ebp/esp diferente da entrada, o __EH_epilog seguinte faz `mov esp,ebp`.  O
# wrapper (pool_mapwrap.c) mede/corrige a fronteira; aqui a DEFINICAO e'
# renomeada no objeto (os call-sites estao em shard_0001.c, outro TU, e a
# fntab.c referencia o simbolo -> resolvem para o wrapper).
SH11="$OUT/shard_0011.o"
if [ -f "$SH11" ] && nm "$SH11" | grep -q ' T sub_701f6c0b$'; then
  cp -p "$SH11" "$SH11.pristine"
  objcopy --redefine-sym sub_701f6c0b=sub_701f6c0b_lifted "$SH11" && \
    echo "  objcopy $SH11: sub_701f6c0b -> sub_701f6c0b_lifted (wrapper ABI /Oy)"
fi
