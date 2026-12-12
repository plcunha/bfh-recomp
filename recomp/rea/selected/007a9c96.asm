007a9c96 PUSH EBP
007a9c97 MOV EBP,ESP
007a9c99 PUSH ECX
007a9c9a MOV EAX,dword ptr [ECX + 0x298]
007a9ca0 MOV dword ptr [EBP + -0x4],EAX
007a9ca3 TEST EAX,EAX
007a9ca5 JLE 0x007a9cb2
007a9ca7 FLD float ptr [ECX + 0x294]
007a9cad FIDIV dword ptr [EBP + -0x4]
007a9cb0 JMP 0x007a9cb4
007a9cb2 FLDZ
007a9cb4 FSTP float ptr [EBP + -0x4]
007a9cb7 FLD float ptr [EBP + -0x4]
007a9cba LEAVE
007a9cbb RET
