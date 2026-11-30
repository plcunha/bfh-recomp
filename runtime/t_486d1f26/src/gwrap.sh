#!/bin/bash
# card t_486d1f26 — BIN wrapper: o cliente roda sob gdb com o script do
# watchpoint de hardware; os argumentos do par continuam os mesmos.
# GW_BIN escolhe o binario (default /tmp/bfh-vp4 = VPW_CTOR + VPR).
exec gdb -batch -nx -x /tmp/w1.gdb --args "${GW_BIN:-/tmp/bfh-vp4}" "$@"
