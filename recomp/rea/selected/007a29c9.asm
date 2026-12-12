007a29c9 PUSH EBP
007a29ca MOV EBP,ESP
007a29cc FLD float ptr [EBP + 0xc]
007a29cf PUSH ESI
007a29d0 PUSH dword ptr [EBP + 0x24]
007a29d3 MOV ESI,ECX
007a29d5 PUSH ECX
007a29d6 PUSH ECX
007a29d7 FSTP float ptr [ESP + 0x4]
007a29db FLD float ptr [EBP + 0x8]
007a29de FSTP float ptr [ESP]
007a29e1 CALL 0x007a2195
  CALL 007a2195
007a29e6 FLD float ptr [EBP + 0x14]
007a29e9 MOV EAX,dword ptr [EBP + 0x28]
007a29ec FSTP float ptr [ESI + 0x1c]
007a29ef MOV dword ptr [ESI + 0x24],EAX
007a29f2 FLD float ptr [EBP + 0x18]
007a29f5 MOV EAX,dword ptr [EBP + 0x20]
007a29f8 FSTP float ptr [ESI + 0x20]
007a29fb MOV dword ptr [ESI + 0x2c],EAX
007a29fe FLD float ptr [EBP + 0x10]
007a2a01 MOV dword ptr [ESI],0xe4345c
007a2a07 FSTP float ptr [ESI + 0x18]
007a2a0a MOV EAX,ESI
007a2a0c FLD float ptr [EBP + 0x1c]
007a2a0f FSTP float ptr [ESI + 0x28]
007a2a12 POP ESI
007a2a13 POP EBP
007a2a14 RET 0x24
