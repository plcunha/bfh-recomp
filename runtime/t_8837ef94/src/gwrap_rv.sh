#!/bin/bash
# gdb wrapper: o cliente roda sob gdb com o script dos watchpoints do RenderView
# (fov +0x24, zf +0x2c, frustum +0x23c, vptr) armados no 1o frame em que o RV
# esta' mapeado.  GW_BIN escolhe o binario (default /tmp/bfh-g2).
exec gdb -batch -nx -x /tmp/watch_rv.gdb --args "${GW_BIN:-/tmp/bfh-g2}" "$@"
