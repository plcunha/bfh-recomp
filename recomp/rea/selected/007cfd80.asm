007cfd80 MOV EDI,EAX
007cfd82 MOV EAX,dword ptr [ESI]
007cfd84 MOV ECX,ESI
007cfd86 CALL dword ptr [EAX + 0x3c]
007cfd89 MOV ECX,dword ptr [EAX + 0x4c]
007cfd8c MOV EAX,dword ptr [ECX]
007cfd8e CALL dword ptr [EAX + 0x48]
007cfd91 FLD float ptr [EDI]
007cfd93 LEA EBX,[EAX + 0x30]
007cfd96 FSUB float ptr [EBX]
007cfd98 XOR EAX,EAX
007cfd9a FSTP float ptr [EBP + 0x78]
007cfd9d FLD float ptr [EDI + 0x4]
007cfda0 FSUB float ptr [EBX + 0x4]
007cfda3 FSTP float ptr [EBP + 0x6c]
007cfda6 FLD float ptr [EDI + 0x8]
007cfda9 FSUB float ptr [EBX + 0x8]
007cfdac MOV dword ptr [EBP + -0x18],EAX
007cfdaf MOV dword ptr [EBP + -0x14],EAX
007cfdb2 MOV dword ptr [EBP + -0x10],EAX
007cfdb5 FSTP float ptr [EBP + 0x68]
007cfdb8 FLD float ptr [EBP + 0x78]
007cfdbb FSTP float ptr [EBP + 0x34]
007cfdbe FLD float ptr [EBP + 0x6c]
007cfdc1 FSTP float ptr [EBP + 0x38]
007cfdc4 FLD float ptr [EBP + 0x68]
007cfdc7 FSTP float ptr [EBP + 0x3c]
007cfdca MOV ECX,dword ptr [0x011fd0ac]
  DATA 011fd0ac u32=0 f32=0.0 f64=0.0
007cfdd0 MOV EAX,dword ptr [ECX]
007cfdd2 LEA EDX,[EBP + -0x1c]
007cfdd5 PUSH EDX
007cfdd6 LEA EDX,[EBP + 0x34]
007cfdd9 PUSH EDX
007cfdda PUSH EBX
007cfddb MOV dword ptr [EBP + -0x4],0x1
007cfde2 CALL dword ptr [EAX + 0x138]
007cfde8 FLDZ
007cfdea MOV EAX,dword ptr [EBP + -0x18]
007cfded FST float ptr [EBP + -0x4c]
007cfdf0 FST float ptr [EBP + -0x48]
007cfdf3 FST float ptr [EBP + -0x44]
007cfdf6 FST float ptr [EBP + -0x40]
007cfdf9 FST float ptr [EBP + -0x3c]
007cfdfc FSTP float ptr [EBP + -0x38]
007cfdff JMP 0x007cfed0
007cfe04 MOV EDI,dword ptr [EAX]
007cfe06 TEST EDI,EDI
007cfe08 JZ 0x007cfeca
007cfe0e MOV EAX,dword ptr [EDI]
007cfe10 PUSH 0x2
007cfe12 MOV ECX,EDI
007cfe14 CALL dword ptr [EAX + 0xc4]
007cfe1a TEST AL,AL
007cfe1c JZ 0x007cfeca
007cfe22 MOV EAX,dword ptr [EDI]
007cfe24 MOV ECX,EDI
007cfe26 CALL dword ptr [EAX + 0x60]
007cfe29 MOV ECX,dword ptr [EDI + 0x4c]
007cfe2c MOV dword ptr [EBP + 0x6c],EAX
007cfe2f MOV EAX,dword ptr [ECX]
007cfe31 CALL dword ptr [EAX + 0x48]
007cfe34 MOV ECX,dword ptr [EBP + 0x6c]
007cfe37 FLD float ptr [ECX]
007cfe39 FSUB float ptr [EAX + 0x30]
007cfe3c FSTP float ptr [EBP + 0x6c]
007cfe3f FLD float ptr [ECX + 0x4]
007cfe42 FSUB float ptr [EAX + 0x34]
007cfe45 FSTP float ptr [EBP + 0x68]
007cfe48 FLD float ptr [ECX + 0x8]
007cfe4b MOV ECX,EDI
007cfe4d FSUB float ptr [EAX + 0x38]
007cfe50 FSTP float ptr [EBP + 0x64]
007cfe53 FLD float ptr [EBP + 0x34]
007cfe56 FSUB float ptr [EBP + 0x6c]
007cfe59 FSTP float ptr [EBP + 0x6c]
007cfe5c FLD float ptr [EBP + 0x38]
007cfe5f FSUB float ptr [EBP + 0x68]
007cfe62 FSTP float ptr [EBP + 0x68]
007cfe65 FLD float ptr [EBP + 0x3c]
007cfe68 FSUB float ptr [EBP + 0x64]
007cfe6b FSTP float ptr [EBP + 0x64]
007cfe6e FLD float ptr [EBP + 0x6c]
007cfe71 FSTP float ptr [EBP + -0x28]
007cfe74 FLD float ptr [EBP + 0x68]
007cfe77 FSTP float ptr [EBP + -0x24]
007cfe7a FLD float ptr [EBP + 0x64]
007cfe7d FSTP float ptr [EBP + -0x20]
007cfe80 MOV EAX,dword ptr [EDI + 0x48]
007cfe83 MOV dword ptr [EBP + 0x6c],EAX
007cfe86 MOV EAX,dword ptr [EAX]
007cfe88 ADD EAX,0x58
007cfe8b MOV dword ptr [EBP + 0x68],EAX
007cfe8e XOR EAX,EAX
007cfe90 PUSH EAX
007cfe91 PUSH 0x1
007cfe93 PUSH EAX
007cfe94 PUSH EAX
007cfe95 LEA EAX,[EBP + 0x58]
007cfe98 PUSH EAX
007cfe99 LEA EAX,[EBP + 0x30]
007cfe9c PUSH EAX
007cfe9d LEA EAX,[EBP + -0x40]
007cfea0 PUSH EAX
007cfea1 LEA EAX,[EBP + -0x4c]
007cfea4 PUSH EAX
007cfea5 LEA EAX,[EBP + -0x28]
007cfea8 PUSH EAX
007cfea9 MOV EAX,dword ptr [EDI]
007cfeab PUSH EBX
007cfeac CALL dword ptr [EAX + 0x7c]
007cfeaf PUSH EAX
007cfeb0 MOV EAX,dword ptr [EDI]
007cfeb2 MOV ECX,EDI
007cfeb4 CALL dword ptr [EAX + 0x78]
007cfeb7 MOV ECX,dword ptr [EBP + 0x6c]
007cfeba PUSH EAX
007cfebb MOV EAX,dword ptr [EBP + 0x68]
007cfebe XOR EDI,EDI
007cfec0 INC EDI
007cfec1 PUSH EDI
007cfec2 PUSH 0x2
007cfec4 CALL dword ptr [EAX]
007cfec6 TEST AL,AL
007cfec8 JNZ 0x007cfede
007cfeca MOV EAX,dword ptr [EBP + 0x78]
007cfecd ADD EAX,0x4
007cfed0 MOV dword ptr [EBP + 0x78],EAX
007cfed3 CMP EAX,dword ptr [EBP + -0x14]
007cfed6 JNZ 0x007cfe04
007cfedc JMP 0x007cff4f
007cfede XOR EBX,EBX
007cfee0 CMP dword ptr [0x0116f628],EBX
  DATA 0116f628 u32=0 f32=0.0 f64=0.0
007cfee6 JZ 0x007cff4f
007cfee8 MOV EAX,dword ptr [ESI]
007cfeea MOV ECX,ESI
007cfeec CALL dword ptr [EAX + 0x3c]
007cfeef FLDZ
007cfef1 PUSH EDI
007cfef2 PUSH EBX
007cfef3 PUSH EDI
007cfef4 PUSH EDI
007cfef5 PUSH EBX
007cfef6 PUSH 0x4e
007cfef8 SUB ESP,0xc
007cfefb MOV EDX,ESP
007cfefd FST float ptr [EDX]
007cfeff MOV dword ptr [EBP + 0x78],ESP
007cff02 FLD1
007cff04 FSTP float ptr [EDX + 0x4]
007cff07 FSTP float ptr [EDX + 0x8]
007cff0a MOV ECX,dword ptr [0x0116f628]
007cff10 MOV EDI,dword ptr [ECX]
007cff12 MOV EDX,dword ptr [EAX]
007cff14 MOV ECX,EAX
007cff16 ADD EDI,0xec
007cff1c CALL dword ptr [EDX + 0x60]
007cff1f SUB ESP,0xc
007cff22 MOV ECX,ESP
007cff24 MOV dword ptr [EBP + 0x78],ESP
007cff27 PUSH EAX
007cff28 CALL 0x0044e15a
  CALL 0044e15a
007cff2d FLD float ptr [0x00d51258]
  DATA 00d51258 u32=1148846080 f32=1000.0 f64=5.676053805E-315
007cff33 MOV EAX,dword ptr [ESI]
007cff35 PUSH EBX
007cff36 PUSH EBX
007cff37 PUSH EBX
007cff38 PUSH -0x1
007cff3a PUSH EBX
007cff3b PUSH EBX
007cff3c PUSH EBX
007cff3d PUSH ECX
007cff3e MOV ECX,ESI
007cff40 FSTP float ptr [ESP]
007cff43 CALL dword ptr [EAX + 0x3c]
007cff46 MOV ECX,dword ptr [0x0116f628]
007cff4c PUSH EAX
007cff4d CALL dword ptr [EDI]
007cff4f LEA ECX,[EBP + -0x1c]
007cff52 CALL 0x004140da
  CALL 004140da
007cff57 MOV ECX,dword ptr [EBP + -0xc]
007cff5a MOV dword ptr FS:[0x0],ECX
007cff61 POP ECX
007cff62 POP EDI
007cff63 POP ESI
007cff64 POP EBX
007cff65 ADD EBP,0x70
007cff68 LEAVE
007cff69 RET 0x4
