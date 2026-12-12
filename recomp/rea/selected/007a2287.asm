007a2287 PUSH EBP
007a2288 MOV EBP,ESP
007a228a FLD float ptr [EBP + 0xc]
007a228d PUSH ESI
007a228e PUSH dword ptr [EBP + 0x20]
007a2291 MOV ESI,ECX
007a2293 PUSH ECX
007a2294 PUSH ECX
007a2295 FSTP float ptr [ESP + 0x4]
007a2299 FLD float ptr [EBP + 0x8]
007a229c FSTP float ptr [ESP]
007a229f CALL 0x007a2195
  CALL 007a2195
007a22a4 MOV EAX,dword ptr [EBP + 0x24]
007a22a7 FLD float ptr [EBP + 0x14]
007a22aa FSTP float ptr [ESI + 0x24]
007a22ad MOV dword ptr [ESI + 0x28],EAX
007a22b0 MOV EAX,dword ptr [EBP + 0x1c]
007a22b3 FLD float ptr [EBP + 0x18]
007a22b6 MOV dword ptr [ESI + 0x30],EAX
007a22b9 FSTP float ptr [ESI + 0x2c]
007a22bc MOV EAX,dword ptr [EBP + 0x10]
007a22bf MOV dword ptr [ESI],0xe43360
007a22c5 FLD float ptr [EAX]
007a22c7 FSTP float ptr [ESI + 0x18]
007a22ca FLD float ptr [EAX + 0x4]
007a22cd FSTP float ptr [ESI + 0x1c]
007a22d0 FLD float ptr [EAX + 0x8]
007a22d3 MOV EAX,ESI
007a22d5 FSTP float ptr [ESI + 0x20]
007a22d8 POP ESI
007a22d9 POP EBP
007a22da RET 0x20
