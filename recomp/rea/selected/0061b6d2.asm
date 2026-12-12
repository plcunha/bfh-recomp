0061b6d2 PUSH EBP
0061b6d3 MOV EBP,ESP
0061b6d5 SUB ESP,0x10
0061b6d8 CMP dword ptr [ECX + 0x20],0x4
0061b6dc JNZ 0x0061b738
0061b6de MOV EAX,dword ptr [ECX + 0x24]
0061b6e1 FLD float ptr [EAX]
0061b6e3 MOV EAX,dword ptr [ECX + 0x28]
0061b6e6 FSTP float ptr [EBP + -0x10]
0061b6e9 FLD float ptr [EAX]
0061b6eb MOV EAX,dword ptr [ECX + 0x2c]
0061b6ee FSTP float ptr [EBP + -0xc]
0061b6f1 FLD float ptr [EAX]
0061b6f3 MOV EAX,dword ptr [ECX + 0x30]
0061b6f6 FSTP float ptr [EBP + -0x8]
0061b6f9 FLD float ptr [EAX]
0061b6fb MOV byte ptr [ECX + 0xa0],0x0
0061b702 MOV ECX,dword ptr [0x00d3a8ec]
  DATA 00d3a8ec u32=50355 f32=7.0562E-41 f64=1.06855220074726E-309
0061b708 FSTP float ptr [EBP + -0x4]
0061b70b CALL 0x0091cc55
  CALL 0091cc55
0061b710 FLD float ptr [EBP + -0x4]
0061b713 MOV EDX,dword ptr [EAX]
0061b715 SUB ESP,0x10
0061b718 FSTP float ptr [ESP + 0xc]
0061b71c MOV ECX,EAX
0061b71e FLD float ptr [EBP + -0x8]
0061b721 FSTP float ptr [ESP + 0x8]
0061b725 FLD float ptr [EBP + -0xc]
0061b728 FSTP float ptr [ESP + 0x4]
0061b72c FLD float ptr [EBP + -0x10]
0061b72f FSTP float ptr [ESP]
0061b732 CALL dword ptr [EDX + 0x144]
0061b738 XOR EAX,EAX
0061b73a LEAVE
0061b73b RET
