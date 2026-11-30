#!/usr/bin/env python3
# card t_8837ef94 — instrumenta uma COPIA do shard_0006.c gerado (nunca o original)
# para medir o SEGUNDO portao de sub_70195238 (AABB x plano) in situ.
#
# Pontos inseridos (todos guardados por G2=1 e G2_CAP):
#   * entrada do portao 2 (L_7019527b): this, node, flag[this+0x75], frustum
#     [this+0x58], ponto [this+0x5c], bbox min/max do node e o T em 0x702c96fc
#   * L_701952bd = veredito VISIVEL pelo teste 2D (ponto dentro do retangulo x/z)
#   * L_701952d0 = vai ao teste dos 6 planos
#   * apos o dot+w do canto 0 de cada plano: d (e o T)
#   * L_701954cf = fim dos 8 cantos de um plano: indice e count (d>T)
#   * L_70195569 = SAIDA DESCARTADO / L_701954f9 = DISPATCH (visivel)
import sys

SRC = sys.argv[1]
DST = sys.argv[2]

src = open(SRC, 'r', encoding='utf-8', errors='surrogateescape').read()

HDR = r'''
/* ===== card t_8837ef94 — trace do SEGUNDO portao (AABB x plano) ===== */
#include <stdio.h>
#include <stdlib.h>
static int g2_on(void){ static int v = -1; if (v < 0){ const char *e = getenv("G2"); v = (e && *e && *e != '0'); } return v; }
static long g2_cap(void){ static long v = -1; if (v < 0){ const char *e = getenv("G2_CAP"); v = (e && *e) ? atol(e) : 24; } return v; }
static long g2_calls, g2_planes;
#define G2F(...) do{ fprintf(stderr, __VA_ARGS__); fflush(stderr); }while(0)
'''

# 1) header + local flag, right after the function prologue's first line
old = "void sub_70195238(CPU *restrict c) {\n    goto L_70195238;"
new = ("void sub_70195238(CPU *restrict c) {\n"
       "    int g2_show = 0;\n"
       "    goto L_70195238;")
assert src.count(old) == 1
src = src.replace(old, new)

# 2) entry of the second gate
old = "L_7019527b:; /* --- block --- */\n"
new = ("L_7019527b:; /* --- block --- */\n"
       "    g2_show = (g2_on() && g2_calls < g2_cap());\n"
       "    if (g2_show){ g2_calls++; g2_planes = 0;\n"
       "        unsigned this_ = c->edi, node_ = c->ebx;\n"
       "        unsigned F_ = (this_ && mem_is_committed(this_+0x5fu)) ? MR32(this_+0x58u) : 0u;\n"
       "        unsigned P_ = (this_ && mem_is_committed(this_+0x5fu)) ? MR32(this_+0x5cu) : 0u;\n"
       "        G2F(\"[g2] #%ld gate2 this=%08x node=%08x flag75=%u F=%08x P=%08x T=%.6g\\n\",\n"
       "            g2_calls, this_, node_, MR8(this_+0x75u), F_, P_, (double)MRF32(0x702c96fcu));\n"
       "        if (node_ && mem_is_committed(node_+0x67u))\n"
       "            G2F(\"[g2]   bbox min=(%.6g %.6g %.6g) max=(%.6g %.6g %.6g) f4=%u fc=%u\\n\",\n"
       "                (double)MRF32(node_+0x50u),(double)MRF32(node_+0x54u),(double)MRF32(node_+0x58u),\n"
       "                (double)MRF32(node_+0x5cu),(double)MRF32(node_+0x60u),(double)MRF32(node_+0x64u),\n"
       "                MR8(node_+0xf4u), MR8(node_+0xfcu));\n"
       "        if (P_ && mem_is_committed(P_+0xbu))\n"
       "            G2F(\"[g2]   ponto=(%.6g %.6g %.6g)\\n\",\n"
       "                (double)MRF32(P_),(double)MRF32(P_+4u),(double)MRF32(P_+8u));\n"
       "    }\n")
assert src.count(old) == 1
src = src.replace(old, new)

# 3) verdict: visible by the 2D rect test
old = "L_701952bd:; /* --- block --- */\n"
new = ("L_701952bd:; /* --- block --- */\n"
       "    if (g2_show) G2F(\"[g2]   -> VISIVEL pelo teste 2D (p.x/p.z dentro do rect do bbox)\\n\");\n")
assert src.count(old) == 1
src = src.replace(old, new)

# 4) entering the 6-plane test
old = "L_701952d0:; /* --- block --- */\n"
new = ("L_701952d0:; /* --- block --- */\n"
       "    if (g2_show) G2F(\"[g2]   -> teste dos 6 planos (frustum=%08x)\\n\",\n"
       "                     (c->edi && mem_is_committed(c->edi+0x5fu)) ? MR32(c->edi+0x58u) : 0u);\n")
assert src.count(old) == 1
src = src.replace(old, new)

# 5) d of corner 0 (min,min,min) after each dot+w store (two sites, same text)
old = ("    PUSH32(0x701952feu); sub_700c1aa3(c);\n"
       "    { double _d=ST(0), _s=((double)MRF32(c->edi+0xcu)); ST(0)=x87_r2(_d,_s,_d + _s); }\n"
       "    MRF32(c->ebp+0x8u) = (float)ST(0);\n"
       "    FPOP();\n")
new = old + ("    if (g2_show) G2F(\"[g2]     plano #%ld canto0 d=%.6g (T=%.6g) w=%.6g\\n\",\n"
             "                     g2_planes, (double)MRF32(c->ebp+0x8u), (double)MRF32(0x702c96fcu),\n"
             "                     (double)MRF32(c->edi+0xcu));\n")
assert src.count(old) == 2, src.count(old)
src = src.replace(old, new)

# 6) end of a plane's 8 corners: index + count
old = "L_701954cf:; /* --- block --- */\n"
new = ("L_701954cf:; /* --- block --- */\n"
       "    if (g2_show) G2F(\"[g2]     plano #%ld: cantos com d>T = %u\\n\",\n"
       "                     g2_planes, MR32(c->ebp+0x8u));\n"
       "    if (g2_show) g2_planes++;\n")
assert src.count(old) == 1
src = src.replace(old, new)

# 7) dispatch (visible) vs return (culled)
old = "L_701954f9:; /* --- block --- */\n"
new = ("L_701954f9:; /* --- block --- */\n"
       "    if (g2_show) G2F(\"[g2]   => PASSOU o portao 2: type[this+0x70]=%u f4=%u fc=%u -> dispatch\\n\",\n"
       "                     MR32(c->edi+0x70u), MR8(c->ebx+0xf4u), MR8(c->ebx+0xfcu));\n")
assert src.count(old) == 1
src = src.replace(old, new)

old = "L_70195569:; /* --- block --- */\n"
new = ("L_70195569:; /* --- block --- */\n"
       "    if (g2_show) G2F(\"[g2]   => DESCARTADO (retorno cedo) f4=%u fc=%u\\n\",\n"
       "                     (c->ebx && mem_is_committed(c->ebx+0xfdu)) ? MR8(c->ebx+0xf4u) : 0u,\n"
       "                     (c->ebx && mem_is_committed(c->ebx+0xfdu)) ? MR8(c->ebx+0xfcu) : 0u);\n")
assert src.count(old) == 1
src = src.replace(old, new)

# insert the header right after the #includes at the top of the file
marker = '#include <math.h>\n'
assert src.count(marker) == 1
src = src.replace(marker, marker + HDR, 1)

open(DST, 'w', encoding='utf-8', errors='surrogateescape').write(src)
print("patched ->", DST, len(src), "bytes")
