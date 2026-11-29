#!/bin/bash
# card t_69ad9b7b — lê a rodada CP3A e imprime o gate (ou o que faltou).
L=/tmp/CP3A_client.log
M=/tmp/matchCP3A
echo "=== [gate] campose: quem escreveu o que ==="
grep -E "^\[cp\] (campose|sub_009cefde|Matrix4|Player::vt)" "$L" | head -12
echo "=== [gate] o site do passe do mundo (0x472ddc) e a matriz de origem ==="
grep -A4 "ret=0x00472ddc" "$L" | head -24
echo "=== [gate] CAMV2: a view do jogo (view[0..3]) ==="
grep -E "^  \[camreal\] (present|view\[|M\[|proj)" "$L" | head -40
echo "=== [gate] census (draws/tris) ==="
grep -E "\[census\] present" "$L" | tail -6
echo "=== [gate] host faults ==="
grep -c "host fault" "$L"
grep -E "\[faulttotal\]|\[faultsum\]" "$L" | tail -3
echo "=== [gate] frames ==="
for f in "$M"/frame_*.png; do [ -f "$f" ] && { md5sum "$f"; python3 - "$f" <<'EOF'
import sys,zlib,struct
p=sys.argv[1]
d=open(p,'rb').read()
# conta cores distintas sem PIL
try:
    from collections import Counter
    import subprocess
    w=struct.unpack('>I',d[16:20])[0]; h=struct.unpack('>I',d[20:24])[0]
    print("   %s %dx%d %d B"%(p.split('/')[-1],w,h,len(d)))
except Exception as e: print("  ",e)
EOF
}; done
echo "=== [gate] rc ==="
tail -3 /tmp/CP3A_outer.log
