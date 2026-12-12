007a2a57 PUSH EBP
007a2a58 MOV EBP,ESP
007a2a5a FLD float ptr [EBP + 0xc]
007a2a5d PUSH ESI
007a2a5e PUSH dword ptr [EBP + 0x28]
007a2a61 MOV ESI,ECX
007a2a63 PUSH ECX
007a2a64 PUSH ECX
007a2a65 FSTP float ptr [ESP + 0x4]
007a2a69 FLD float ptr [EBP + 0x8]
007a2a6c FSTP float ptr [ESP]
007a2a6f CALL 0x007a2195
  CALL 007a2195
007a2a74 FLD float ptr [EBP + 0x10]
007a2a77 MOV EAX,dword ptr [EBP + 0x2c]
007a2a7a FSTP float ptr [ESI + 0x18]
007a2a7d MOV dword ptr [ESI + 0x30],EAX
007a2a80 FLD float ptr [EBP + 0x14]
007a2a83 MOV dword ptr [ESI],0xe43498
007a2a89 FSTP float ptr [ESI + 0x1c]
007a2a8c MOV EAX,ESI
007a2a8e FLD float ptr [EBP + 0x18]
007a2a91 FSTP float ptr [ESI + 0x20]
007a2a94 FLD float ptr [EBP + 0x1c]
007a2a97 FSTP float ptr [ESI + 0x24]
007a2a9a FLD float ptr [EBP + 0x20]
007a2a9d FSTP float ptr [ESI + 0x28]
007a2aa0 FLD float ptr [EBP + 0x24]
007a2aa3 FSTP float ptr [ESI + 0x2c]
007a2aa6 POP ESI
007a2aa7 POP EBP
007a2aa8 RET 0x28
