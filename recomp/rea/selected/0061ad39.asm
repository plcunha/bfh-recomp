0061ad39 PUSH EBP
0061ad3a MOV EBP,ESP
0061ad3c SUB ESP,0x18
0061ad3f CMP dword ptr [ECX + 0x20],0x6
0061ad43 JNZ 0x0061adbd
0061ad45 MOV EAX,dword ptr [ECX + 0x24]
0061ad48 FLD float ptr [EAX]
0061ad4a MOV EAX,dword ptr [ECX + 0x28]
0061ad4d FSTP float ptr [EBP + -0x18]
0061ad50 FLD float ptr [EAX]
0061ad52 MOV EAX,dword ptr [ECX + 0x2c]
0061ad55 FSTP float ptr [EBP + -0x14]
0061ad58 FLD float ptr [EAX]
0061ad5a MOV EAX,dword ptr [ECX + 0x30]
0061ad5d FSTP float ptr [EBP + -0x10]
0061ad60 FLD float ptr [EAX]
0061ad62 MOV EAX,dword ptr [ECX + 0x34]
0061ad65 FSTP float ptr [EBP + -0xc]
0061ad68 FLD float ptr [EAX]
0061ad6a MOV EAX,dword ptr [ECX + 0x38]
0061ad6d FSTP float ptr [EBP + -0x8]
0061ad70 FLD float ptr [EAX]
0061ad72 MOV byte ptr [ECX + 0xa0],0x0
0061ad79 MOV ECX,dword ptr [0x00d3a8ec]
  DATA 00d3a8ec u32=50355 f32=7.0562E-41 f64=1.06855220074726E-309
0061ad7f FSTP float ptr [EBP + -0x4]
0061ad82 CALL 0x0091cc55
  CALL 0091cc55
0061ad87 FLD float ptr [EBP + -0x4]
0061ad8a MOV EDX,dword ptr [EAX]
0061ad8c SUB ESP,0x18
0061ad8f FSTP float ptr [ESP + 0x14]
0061ad93 MOV ECX,EAX
0061ad95 FLD float ptr [EBP + -0x8]
0061ad98 FSTP float ptr [ESP + 0x10]
0061ad9c FLD float ptr [EBP + -0xc]
0061ad9f FSTP float ptr [ESP + 0xc]
0061ada3 FLD float ptr [EBP + -0x10]
0061ada6 FSTP float ptr [ESP + 0x8]
0061adaa FLD float ptr [EBP + -0x14]
0061adad FSTP float ptr [ESP + 0x4]
0061adb1 FLD float ptr [EBP + -0x18]
0061adb4 FSTP float ptr [ESP]
0061adb7 CALL dword ptr [EDX + 0x100]
0061adbd XOR EAX,EAX
0061adbf LEAVE
0061adc0 RET
