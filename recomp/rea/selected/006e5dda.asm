006e5dda PUSH EBP
006e5ddb MOV EBP,ESP
006e5ddd FLD float ptr [EBP + 0xc]
006e5de0 FSUB float ptr [EBP + 0x8]
006e5de3 FMUL float ptr [ECX + 0x27c]
006e5de9 FADD float ptr [EBP + 0x8]
006e5dec FSTP float ptr [EBP + 0x8]
006e5def FLD float ptr [EBP + 0x8]
006e5df2 POP EBP
006e5df3 RET 0x8
