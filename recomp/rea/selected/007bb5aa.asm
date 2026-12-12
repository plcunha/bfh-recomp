007bb5aa PUSH EBP
007bb5ab MOV EBP,ESP
007bb5ad PUSH ECX
007bb5ae MOV EAX,dword ptr [ECX + 0x20]
007bb5b1 TEST EAX,EAX
007bb5b3 JNZ 0x007bb5d5
007bb5b5 PUSH ESI
007bb5b6 MOV byte ptr [ECX + 0xa0],0x1
007bb5bd LEA ESI,[ECX + 0xa4]
007bb5c3 MOV ECX,dword ptr [0x011d6a34]
  DATA 011d6a34 u32=0 f32=0.0 f64=0.0
007bb5c9 MOV EAX,dword ptr [ECX]
007bb5cb CALL dword ptr [EAX + 0x1c]
007bb5ce FSTP float ptr [ESI]
007bb5d0 MOV EAX,ESI
007bb5d2 POP ESI
007bb5d3 LEAVE
007bb5d4 RET
007bb5d5 CMP EAX,0x1
007bb5d8 JNZ 0x007bb5fb
007bb5da MOV EAX,dword ptr [ECX + 0x24]
007bb5dd FLD float ptr [EAX]
007bb5df MOV byte ptr [ECX + 0xa0],0x0
007bb5e6 MOV ECX,dword ptr [0x011d6a34]
007bb5ec FSTP float ptr [EBP + -0x4]
007bb5ef FLD float ptr [EBP + -0x4]
007bb5f2 MOV EAX,dword ptr [ECX]
007bb5f4 PUSH ECX
007bb5f5 FSTP float ptr [ESP]
007bb5f8 CALL dword ptr [EAX + 0x18]
007bb5fb XOR EAX,EAX
007bb5fd LEAVE
007bb5fe RET
