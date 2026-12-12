0079e134 PUSH EBP
0079e135 MOV EBP,ESP
0079e137 FLD float ptr [EBP + 0x8]
0079e13a FSTP float ptr [ECX]
0079e13c FLD float ptr [EBP + 0xc]
0079e13f FSTP float ptr [ECX + 0x4]
0079e142 FLD float ptr [EBP + 0x10]
0079e145 FSTP float ptr [ECX + 0x8]
0079e148 FLD float ptr [EBP + 0x14]
0079e14b FSTP float ptr [ECX + 0xc]
0079e14e FLD float ptr [EBP + 0x18]
0079e151 FSTP float ptr [ECX + 0x10]
0079e154 POP EBP
0079e155 RET 0x14
