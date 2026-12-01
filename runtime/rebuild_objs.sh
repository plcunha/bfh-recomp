#!/bin/bash
# card t_f6fa51c0 — regenera os diretorios de objetos auxiliares apagados pela
# limpeza de /tmp: /tmp/rdxrt, /tmp/swfobj, /tmp/dpobj (+ /tmp/rdxobj, que
# tambem estava vazio).  Idempotente: so' compila o que falta.
set -e
RT=/root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen
mkdir -p /tmp/rdxrt /tmp/swfobj /tmp/dpobj /tmp/rdxobj /tmp/bfhobj4
NPROC=${NPROC:-8}

say(){ echo "[$(date +%H:%M:%S)] $*"; }

# 1) exe shards (gen/all2) -> /tmp/bfhobj4
say "all2 -> /tmp/bfhobj4"
ls $GEN/all2/shard_*.c | xargs -P $NPROC -I{} sh -c '
  b=$(basename {} .c); out=/tmp/bfhobj4/$b.o
  if [ -f "$out" ] && [ "$out" -nt {} ]; then exit 0; fi
  nice -n 19 gcc -O0 -w -I'"$RT"' -I'"$GEN"'/all2 -c {} -o "$out"' || { echo "FAIL all2 $b"; exit 1; }

# 2) RendDX9 shards (gen/rdx) -> /tmp/rdxobj
say "rdx -> /tmp/rdxobj"
ls $GEN/rdx/shard_*.c | xargs -P $NPROC -I{} sh -c '
  b=$(basename {} .c); out=/tmp/rdxobj/$b.o
  if [ -f "$out" ] && [ "$out" -nt {} ]; then exit 0; fi
  nice -n 19 gcc -O0 -w -I'"$RT"' -I'"$GEN"'/rdx -c {} -o "$out"' || { echo "FAIL rdx $b"; exit 1; }

# 3) SwiffPlayer shards (gen/swf) -> /tmp/swfobj
say "swf -> /tmp/swfobj"
ls $GEN/swf/shard_*.c | xargs -P $NPROC -I{} sh -c '
  b=$(basename {} .c); out=/tmp/swfobj/$b.o
  if [ -f "$out" ] && [ "$out" -nt {} ]; then exit 0; fi
  nice -n 19 gcc -O0 -w -I'"$RT"' -I'"$GEN"'/swf -c {} -o "$out"' || { echo "FAIL swf $b"; exit 1; }

# 4) dice_py shards (gen/dpjt) -> /tmp/dpobj
say "dpjt -> /tmp/dpobj"
ls $GEN/dpjt/shard_*.c | xargs -P $NPROC -I{} sh -c '
  b=$(basename {} .c); out=/tmp/dpobj/$b.o
  if [ -f "$out" ] && [ "$out" -nt {} ]; then exit 0; fi
  nice -n 19 gcc -O0 -w -I'"$RT"' -I'"$GEN"'/dpjt -c {} -o "$out"' || { echo "FAIL dpjt $b"; exit 1; }

# 4b) auxiliares (fntab/impargs/modinfo) de swf e dp -> /tmp/{swf,dp}obj
# (card t_c722120a) o passo acima so' compila shard_*.c; modinfo/impargs VELHOS
# ficavam de fora (g_dpmodinfo ≠ g_dp_modinfo) e by_name() dereferenciava lixo
# no boot de um build "limpo".  Compila os tres aqui tambem.
say "swf/dp aux (fntab/impargs/modinfo)"
for mod in swf dpjt; do
  case $mod in swf) d=/tmp/swfobj;; *) d=/tmp/dpobj;; esac
  for f in fntab impargs modinfo; do
    [ -f $GEN/$mod/$f.c ] || continue
    out=$d/$f.o
    if [ -f "$out" ] && [ "$out" -nt $GEN/$mod/$f.c ]; then continue; fi
    nice -n 19 gcc -O0 -w -I"$RT" -I$GEN/$mod -c $GEN/$mod/$f.c -o "$out"
  done
done

# 5) rdxrt: fntab/impargs/modinfo do RendDX9
say "rdxrt (fntab/impargs/modinfo)"
for f in fntab impargs modinfo; do
  out=/tmp/rdxrt/rdx_$f.o
  if [ -f "$out" ] && [ "$out" -nt $GEN/rdx/$f.c ]; then continue; fi
  nice -n 19 gcc -O0 -w -I"$RT" -I$GEN/rdx -I$GEN/all2 -c $GEN/rdx/$f.c -o "$out"
done

say "objetos prontos: bfhobj4=$(ls /tmp/bfhobj4/*.o | wc -l) rdxobj=$(ls /tmp/rdxobj/*.o | wc -l) swfobj=$(ls /tmp/swfobj/*.o | wc -l) dpobj=$(ls /tmp/dpobj/*.o | wc -l) rdxrt=$(ls /tmp/rdxrt/*.o | wc -l)"
