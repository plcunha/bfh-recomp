0072c8f1 PUSH 0x214
0072c8f6 MOV EAX,0xc44a1f
  DATA 00c44a1f u32=136598667 f32=4.9451335E-34 f64=-1.8821112971819432E-255
0072c8fb CALL 0x008adf27
  CALL 008adf27
0072c900 MOV ESI,ECX
0072c902 MOV EDI,dword ptr [EBP + 0x8]
0072c905 CMP dword ptr [EDI + 0x4],0x0
0072c909 JZ 0x0072cb94
0072c90f MOV ECX,dword ptr [EDI + 0x4]
0072c912 MOV EAX,dword ptr [ECX]
0072c914 CALL dword ptr [EAX + 0x78]
0072c917 PUSH EAX
0072c918 LEA ECX,[EBP + -0x7c]
0072c91b CALL 0x00473d18
  CALL 00473d18
0072c920 MOV ECX,dword ptr [EDI + 0x4]
0072c923 PUSH dword ptr [0x00e997fc]
  DATA 00e997fc u32=38081 f32=5.3363E-41 f64=8.0809843730354E-310
0072c929 MOV EAX,dword ptr [ECX]
0072c92b CALL dword ptr [EAX + 0xc]
0072c92e MOV EAX,dword ptr [EDI + 0x4]
0072c931 MOV ECX,dword ptr [EAX + 0x4c]
0072c934 MOV dword ptr [EBP + -0x3c],ECX
0072c937 TEST ECX,ECX
0072c939 JZ 0x0072cb94
0072c93f MOV EAX,dword ptr [ECX]
0072c941 CALL dword ptr [EAX + 0x58]
0072c944 PUSH EAX
0072c945 LEA ECX,[EBP + -0x20]
0072c948 CALL 0x0044e15a
  CALL 0044e15a
0072c94d MOV EAX,dword ptr [ESI + -0x4]
0072c950 LEA ECX,[EAX + 0x1c4]
0072c956 MOV EAX,dword ptr [ECX]
0072c958 PUSH 0x0
0072c95a CALL dword ptr [EAX + 0x84]
0072c960 FLDZ
0072c962 MOV EBX,EAX
0072c964 FST float ptr [EBP + 0x8]
0072c967 TEST EBX,EBX
0072c969 JZ 0x0072c9d6
0072c96b LEA ECX,[EBP + 0xfffffde0]
0072c971 FSTP ST0
0072c973 CALL 0x006c3e71
  CALL 006c3e71
0072c978 MOV EAX,dword ptr [EBX]
0072c97a AND dword ptr [EBP + -0x4],0x0
0072c97e LEA ECX,[EBP + 0xfffffde0]
0072c984 PUSH ECX
0072c985 PUSH dword ptr [ESI + -0x4]
0072c988 MOV ECX,EBX
0072c98a CALL dword ptr [EAX + 0x434]
0072c990 TEST EAX,EAX
0072c992 JZ 0x0072c9a3
0072c994 FLD float ptr [EBP + 0xfffffe18]
0072c99a FADD double ptr [0x00d2b190]
  DATA 00d2b190 u32=0 f32=0.0 f64=0.0
0072c9a0 FSTP float ptr [EBP + 0x8]
0072c9a3 OR dword ptr [EBP + -0x4],0xffffffff
0072c9a7 LEA ECX,[EBP + 0xfffffde0]
0072c9ad CALL 0x006afc73
  CALL 006afc73
0072c9b2 FLDZ
0072c9b4 FCOM float ptr [EBP + 0x8]
0072c9b7 FNSTSW AX
0072c9b9 TEST AH,0x44
0072c9bc JNP 0x0072c9d6
0072c9be FLD float ptr [ESI + 0x4]
0072c9c1 FADD float ptr [EBP + 0x8]
0072c9c4 FSTP float ptr [EBP + 0x8]
0072c9c7 FCOM float ptr [EBP + 0x8]
0072c9ca FNSTSW AX
0072c9cc TEST AH,0x41
0072c9cf JNZ 0x0072c9ea
0072c9d1 FST float ptr [EBP + 0x8]
0072c9d4 JMP 0x0072c9ea
0072c9d6 CMP byte ptr [EDI + 0x10],0x0
0072c9da JZ 0x0072c9e4
0072c9dc MOV EAX,dword ptr [ESI + 0x1c]
0072c9df FLD float ptr [EAX + 0x1c]
0072c9e2 JMP 0x0072c9e7
0072c9e4 FLD float ptr [ESI + 0x4]
0072c9e7 FSTP float ptr [EBP + 0x8]
0072c9ea FLD float ptr [0x00d7277c]
  DATA 00d7277c u32=1008981770 f32=0.01 f64=4.5251613362170186E-304
0072c9f0 FCOMP float ptr [EBP + 0x8]
0072c9f3 FNSTSW AX
0072c9f5 TEST AH,0x5
0072c9f8 JP 0x0072cb3a
0072c9fe MOV ECX,dword ptr [0x0116e390]
  DATA 0116e390 u32=0 f32=0.0 f64=0.0
0072ca04 FSTP ST0
0072ca06 MOV EAX,dword ptr [ECX]
0072ca08 CALL dword ptr [EAX + 0x68]
0072ca0b ADD EAX,dword ptr [EDI + 0x8]
0072ca0e AND EAX,0x3ff
0072ca13 FLD float ptr [EAX*0x4 + 0x11d2398]
  DATA 011d2398 u32=0 f32=0.0 f64=0.0
0072ca1a INC EAX
0072ca1b AND EAX,0x800003ff
0072ca20 FMUL float ptr [EBP + 0x8]
0072ca23 FSTP float ptr [EBP + -0x14]
0072ca26 JNS 0x0072ca2f
0072ca28 DEC EAX
0072ca29 OR EAX,0xfffffc00
0072ca2e INC EAX
0072ca2f CMP byte ptr [EDI + 0x10],0x0
0072ca33 FLD float ptr [EAX*0x4 + 0x11d2398]
0072ca3a FMUL float ptr [EBP + 0x8]
0072ca3d FSTP float ptr [EBP + 0x8]
0072ca40 JZ 0x0072ca50
0072ca42 FLD float ptr [EBP + -0x14]
0072ca45 FSTP float ptr [ESI + 0xc]
0072ca48 FLD float ptr [EBP + 0x8]
0072ca4b FSTP float ptr [ESI + 0x10]
0072ca4e JMP 0x0072ca62
0072ca50 FLD float ptr [ESI + 0xc]
0072ca53 FADD float ptr [EBP + -0x14]
0072ca56 FSTP float ptr [EBP + -0x14]
0072ca59 FLD float ptr [ESI + 0x10]
0072ca5c FADD float ptr [EBP + 0x8]
0072ca5f FSTP float ptr [EBP + 0x8]
0072ca62 MOV EAX,dword ptr [ESI + -0x4]
0072ca65 LEA ECX,[EAX + 0x1c4]
0072ca6b MOV EAX,dword ptr [ECX]
0072ca6d CALL dword ptr [EAX + 0x1f8]
0072ca73 FDIV double ptr [0x00d44520]
  DATA 00d44520 u32=0 f32=0.0 f64=100.0
0072ca79 MOV EAX,dword ptr [ESI + -0x4]
0072ca7c LEA ECX,[EAX + 0x1c4]
0072ca82 FSTP float ptr [EBP + -0x10]
0072ca85 FLD float ptr [EBP + -0x6c]
0072ca88 FMUL float ptr [EBP + -0x10]
0072ca8b FSTP float ptr [EBP + -0x38]
0072ca8e FLD float ptr [EBP + -0x68]
0072ca91 FMUL float ptr [EBP + -0x10]
0072ca94 FSTP float ptr [EBP + -0x34]
0072ca97 FLD float ptr [EBP + -0x64]
0072ca9a FMUL float ptr [EBP + -0x10]
0072ca9d FSTP float ptr [EBP + -0x30]
0072caa0 FLD float ptr [EBP + -0x38]
0072caa3 FMUL float ptr [EBP + -0x14]
0072caa6 FSTP float ptr [EBP + -0x2c]
0072caa9 FLD float ptr [EBP + -0x34]
0072caac FMUL float ptr [EBP + -0x14]
0072caaf FSTP float ptr [EBP + -0x28]
0072cab2 FLD float ptr [EBP + -0x30]
0072cab5 FMUL float ptr [EBP + -0x14]
0072cab8 FSTP float ptr [EBP + -0x24]
0072cabb FLD float ptr [EBP + -0x2c]
0072cabe FADD float ptr [EBP + -0x20]
0072cac1 FSTP float ptr [EBP + -0x20]
0072cac4 FLD float ptr [EBP + -0x28]
0072cac7 FADD float ptr [EBP + -0x1c]
0072caca FSTP float ptr [EBP + -0x1c]
0072cacd FLD float ptr [EBP + -0x18]
0072cad0 FADD float ptr [EBP + -0x24]
0072cad3 FSTP float ptr [EBP + -0x18]
0072cad6 MOV EAX,dword ptr [ECX]
0072cad8 CALL dword ptr [EAX + 0x1f8]
0072cade FDIV double ptr [0x00d44520]
0072cae4 FSTP float ptr [EBP + -0x10]
0072cae7 FLD float ptr [EBP + -0x7c]
0072caea FMUL float ptr [EBP + -0x10]
0072caed FSTP float ptr [EBP + -0x2c]
0072caf0 FLD float ptr [EBP + -0x78]
0072caf3 FMUL float ptr [EBP + -0x10]
0072caf6 FSTP float ptr [EBP + -0x28]
0072caf9 FLD float ptr [EBP + -0x74]
0072cafc FMUL float ptr [EBP + -0x10]
0072caff FSTP float ptr [EBP + -0x24]
0072cb02 FLD float ptr [EBP + -0x2c]
0072cb05 FMUL float ptr [EBP + 0x8]
0072cb08 FSTP float ptr [EBP + -0x38]
0072cb0b FLD float ptr [EBP + -0x28]
0072cb0e FMUL float ptr [EBP + 0x8]
0072cb11 FSTP float ptr [EBP + -0x34]
0072cb14 FLD float ptr [EBP + -0x24]
0072cb17 FMUL float ptr [EBP + 0x8]
0072cb1a FSTP float ptr [EBP + -0x30]
0072cb1d FLD float ptr [EBP + -0x38]
0072cb20 FADD float ptr [EBP + -0x20]
0072cb23 FSTP float ptr [EBP + -0x20]
0072cb26 FLD float ptr [EBP + -0x34]
0072cb29 FADD float ptr [EBP + -0x1c]
0072cb2c FSTP float ptr [EBP + -0x1c]
0072cb2f FLD float ptr [EBP + -0x30]
0072cb32 FADD float ptr [EBP + -0x18]
0072cb35 FSTP float ptr [EBP + -0x18]
0072cb38 FLDZ
0072cb3a MOV ECX,dword ptr [ESI + 0x1c]
0072cb3d FLD float ptr [ECX + 0x8]
0072cb40 FADD float ptr [ESI + 0x8]
0072cb43 FSTP float ptr [EBP + 0x8]
0072cb46 FLD float ptr [EBP + 0x8]
0072cb49 FSTP float ptr [ESI + 0x8]
0072cb4c FCOM float ptr [ECX + 0x8]
0072cb4f FNSTSW AX
0072cb51 TEST AH,0x5
0072cb54 JP 0x0072cb69
0072cb56 FLD float ptr [EBP + 0x8]
0072cb59 FLD float ptr [ECX + 0x10]
0072cb5c FCOMPP
0072cb5e FNSTSW AX
0072cb60 TEST AH,0x5
0072cb63 JP 0x0072cb69
0072cb65 FSTP ST0
0072cb67 JMP 0x0072cb82
0072cb69 FCOMP float ptr [ECX + 0x8]
0072cb6c FNSTSW AX
0072cb6e TEST AH,0x41
0072cb71 JNZ 0x0072cb88
0072cb73 FLD float ptr [EBP + 0x8]
0072cb76 FLD float ptr [ECX + 0x10]
0072cb79 FCOMPP
0072cb7b FNSTSW AX
0072cb7d TEST AH,0x41
0072cb80 JNZ 0x0072cb88
0072cb82 FLD float ptr [ECX + 0x10]
0072cb85 FSTP float ptr [ESI + 0x8]
0072cb88 MOV ECX,dword ptr [EBP + -0x3c]
0072cb8b MOV EAX,dword ptr [ECX]
0072cb8d LEA EDX,[EBP + -0x20]
0072cb90 PUSH EDX
0072cb91 CALL dword ptr [EAX + 0x5c]
0072cb94 CALL 0x008adfff
  CALL 008adfff
0072cb99 RET 0x4
