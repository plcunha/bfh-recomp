006aa9b9 PUSH EBP
006aa9ba SUB ESP,0x64
006aa9bd PUSH 0x22c
006aa9c2 MOV EAX,0xc395b7
  DATA 00c395b7 u32=136598667 f32=4.9451335E-34 f64=-1.8821112971819432E-255
006aa9c7 CALL 0x008adf27
  CALL 008adf27
006aa9cc MOV EBX,ECX
006aa9ce MOV ESI,dword ptr [EBP + 0x70]
006aa9d1 XOR EDI,EDI
006aa9d3 MOV dword ptr [EBP + 0x44],EDI
006aa9d6 CMP ESI,EDI
006aa9d8 JZ 0x006abac5
006aa9de MOV EAX,dword ptr [ESI]
006aa9e0 MOV ECX,ESI
006aa9e2 CALL dword ptr [EAX + 0x484]
006aa9e8 TEST AL,AL
006aa9ea JNZ 0x006aaa0a
006aa9ec PUSH dword ptr [0x00e9958c]
  DATA 00e9958c u32=50040 f32=7.0121E-41 f64=1.06186791400416E-309
006aa9f2 MOV EAX,dword ptr [EBX]
006aa9f4 MOV ECX,EBX
006aa9f6 CALL dword ptr [EAX + 0xc]
006aa9f9 MOV ECX,dword ptr [EAX + 0x94]
006aa9ff CMP ECX,EDI
006aaa01 JZ 0x006aaa0a
006aaa03 MOV EAX,dword ptr [ECX]
006aaa05 PUSH 0x1
006aaa07 CALL dword ptr [EAX + 0x54]
006aaa0a MOV EAX,dword ptr [ESI]
006aaa0c PUSH 0x1
006aaa0e MOV ECX,ESI
006aaa10 CALL dword ptr [EAX + 0x480]
006aaa16 FLDZ
006aaa18 MOV EAX,dword ptr [EBP + 0x7c]
006aaa1b FLD float ptr [0x00d2b170]
  DATA 00d2b170 u32=3212836864 f32=-1.0 f64=1.0894996846207333E-14
006aaa21 AND EAX,0x4
006aaa24 MOV dword ptr [EBP],EAX
006aaa27 JNZ 0x006aaa97
006aaa29 FXCH
006aaa2b FCOM float ptr [EBX + 0x320]
006aaa31 FNSTSW AX
006aaa33 TEST AH,0x5
006aaa36 JP 0x006aaa61
006aaa38 FLD float ptr [EBX + 0x320]
006aaa3e FSUB float ptr [EBP + 0x78]
006aaa41 FSTP float ptr [EBP + 0x64]
006aaa44 FLD float ptr [EBP + 0x64]
006aaa47 FSTP float ptr [EBX + 0x320]
006aaa4d FCOM float ptr [EBP + 0x64]
006aaa50 FNSTSW AX
006aaa52 TEST AH,0x1
006aaa55 JNZ 0x006aaa61
006aaa57 FXCH
006aaa59 FST float ptr [EBX + 0x320]
006aaa5f FXCH
006aaa61 FCOM float ptr [EBX + 0x324]
006aaa67 FNSTSW AX
006aaa69 TEST AH,0x5
006aaa6c JP 0x006aaa9b
006aaa6e FLD float ptr [EBX + 0x324]
006aaa74 FSUB float ptr [EBP + 0x78]
006aaa77 FSTP float ptr [EBP + 0x64]
006aaa7a FLD float ptr [EBP + 0x64]
006aaa7d FSTP float ptr [EBX + 0x324]
006aaa83 FCOM float ptr [EBP + 0x64]
006aaa86 FNSTSW AX
006aaa88 TEST AH,0x1
006aaa8b JNZ 0x006aaa9b
006aaa8d FXCH
006aaa8f FSTP float ptr [EBX + 0x324]
006aaa95 JMP 0x006aaa9d
006aaa97 FSTP ST0
006aaa99 JMP 0x006aaa9d
006aaa9b FSTP ST1
006aaa9d LEA ECX,[EBX + 0x444]
006aaaa3 FCOM float ptr [ECX]
006aaaa5 FNSTSW AX
006aaaa7 TEST AH,0x5
006aaaaa JP 0x006aaaba
006aaaac FSTP ST0
006aaaae FLD float ptr [ECX]
006aaab0 FSUB float ptr [EBP + 0x78]
006aaab3 FSTP float ptr [ECX]
006aaab5 JMP 0x006abac5
006aaaba CMP dword ptr [EBX + 0x34],EDI
006aaabd FST float ptr [EBX + 0x2bc]
006aaac3 FSTP float ptr [EBX + 0x2b4]
006aaac9 SETNZ byte ptr [EBP + 0x5f]
006aaacd CMP byte ptr [EBP + 0x5f],0x0
006aaad1 JZ 0x006aaae2
006aaad3 MOV ECX,EBX
006aaad5 CALL 0x006a5f62
  CALL 006a5f62
006aaada TEST AL,AL
006aaadc JZ 0x006abac5
006aaae2 MOV EAX,dword ptr [EBX + 0x23c]
006aaae8 MOV EAX,dword ptr [EAX]
006aaaea MOV ESI,dword ptr [EAX + 0x10]
006aaaed CMP ESI,EDI
006aaaef JNZ 0x006aab6b
006aaaf1 PUSH 0xdec600
  DATA 00dec600 u32=1701667171 f32=7.0062333E22 f64=5.29361477367095E-310
006aaaf6 LEA ECX,[EBP + -0x28]
006aaaf9 CALL dword ptr [0x012b9514]
  DATA 012b9514 u32=15442522 f32=2.1639582E-38 f64=3.148323065532198E-304
006aaaff PUSH 0xdec608
  DATA 00dec608 u32=1834760803 f32=4.2598305E27 f64=3.557092828737409E180
006aab04 LEA ECX,[EBP + -0x44]
006aab07 MOV dword ptr [EBP + -0x4],EDI
006aab0a CALL dword ptr [0x012b9514]
006aab10 LEA EAX,[EBP + -0x28]
006aab13 PUSH EAX
006aab14 PUSH 0x3b5
006aab19 LEA EAX,[EBP + -0x44]
006aab1c PUSH EAX
006aab1d PUSH 0x5
006aab1f LEA ECX,[EBP + 0xfffffee0]
006aab25 MOV byte ptr [EBP + -0x4],0x1
006aab29 CALL 0x00864e67
  CALL 00864e67
006aab2e ADD EAX,0x40
006aab31 PUSH 0xdec5e4
  DATA 00dec5e4 u32=1663070062 f32=2.9595084E21 f64=1.1430186188255524E243
006aab36 PUSH EAX
006aab37 MOV byte ptr [EBP + -0x4],0x2
006aab3b CALL 0x004010d2
  CALL 004010d2
006aab40 POP ECX
006aab41 POP ECX
006aab42 LEA ECX,[EBP + 0xfffffee0]
006aab48 MOV byte ptr [EBP + -0x4],0x1
006aab4c CALL 0x0086527b
  CALL 0086527b
006aab51 LEA ECX,[EBP + -0x44]
006aab54 MOV byte ptr [EBP + -0x4],0x0
006aab58 CALL dword ptr [0x012b9510]
  DATA 012b9510 u32=15442448 f32=2.1639479E-38 f64=3.1481909517718192E-304
006aab5e OR dword ptr [EBP + -0x4],0xffffffff
006aab62 LEA ECX,[EBP + -0x28]
006aab65 CALL dword ptr [0x012b9510]
006aab6b PUSH dword ptr [0x00e9958c]
006aab71 MOV EAX,dword ptr [ESI]
006aab73 MOV ECX,ESI
006aab75 CALL dword ptr [EAX + 0xc]
006aab78 MOV EAX,dword ptr [EBX + 0x44]
006aab7b MOV ESI,dword ptr [EBP + 0x74]
006aab7e PUSH 0x46
006aab80 POP ECX
006aab81 LEA EDI,[EBP + 0xfffffdc8]
006aab87 MOVSD.REP ES:EDI,ESI
006aab89 TEST EAX,EAX
006aab8b JZ 0x006aab98
006aab8d JMP 0x006aac97
006aab98 PUSH 0xdec684
  DATA 00dec684 u32=1098147175 f32=15.274756 f64=1.6764735038261014E243
006aab9d LEA ECX,[EBP + -0x44]
006aaba0 CALL dword ptr [0x012b9514]
006aaba6 PUSH 0xdec698
  DATA 00dec698 u32=1834760803 f32=4.2598305E27 f64=3.557092828737409E180
006aabab LEA ECX,[EBP + -0x28]
006aabae MOV dword ptr [EBP + -0x4],0x3
006aabb5 CALL dword ptr [0x012b9514]
006aabbb LEA EAX,[EBP + -0x44]
006aabbe PUSH EAX
006aabbf PUSH 0x3ba
006aabc4 LEA EAX,[EBP + -0x28]
006aabc7 PUSH EAX
006aabc8 PUSH 0x5
006aabca LEA ECX,[EBP + 0xfffffee0]
006aabd0 MOV byte ptr [EBP + -0x4],0x4
006aabd4 CALL 0x00864e67
006aabd9 MOV EDI,EAX
006aabdb LEA ESI,[EBX + 0x194]
006aabe1 MOV EAX,dword ptr [ESI]
006aabe3 MOV ECX,ESI
006aabe5 MOV byte ptr [EBP + -0x4],0x5
006aabe9 CALL dword ptr [EAX + 0x10]
006aabec PUSH 0xdec66c
  DATA 00dec66c u32=1634496544 f32=2.7259444E20 f64=3.7151200354167365E-27
006aabf1 PUSH EBX
006aabf2 PUSH 0xdec678
  DATA 00dec678 u32=1684827987 f32=1.7445813E22 f64=1.972496903415887E-153
006aabf7 ADD EDI,0x40
006aabfa PUSH EDI
006aabfb MOV dword ptr [EBP + 0x64],EAX
006aabfe CALL 0x004010d2
006aac03 POP ECX
006aac04 POP ECX
006aac05 MOV ECX,EAX
006aac07 CALL dword ptr [0x012b9448]
  DATA 012b9448 u32=15453254 f32=2.1654621E-38 f64=3.1669615357794434E-304
006aac0d PUSH EAX
006aac0e CALL 0x004010d2
006aac13 POP ECX
006aac14 POP ECX
006aac15 MOV ECX,dword ptr [EBP + 0x64]
006aac18 MOV EDX,ECX
006aac1a MOV ECX,EAX
006aac1c CALL 0x0092b01e
  CALL 0092b01e
006aac21 MOV ECX,dword ptr [EAX]
006aac23 MOV ECX,dword ptr [ECX + 0x4]
006aac26 ADD ECX,EAX
006aac28 MOV EAX,dword ptr [ECX + 0x8]
006aac2b AND AL,0x6
006aac2d MOVSX EAX,AL
006aac30 NEG EAX
006aac32 SBB EAX,EAX
006aac34 NOT EAX
006aac36 TEST ECX,EAX
006aac38 JZ 0x006aac4a
006aac3a MOV EAX,dword ptr [ESI]
006aac3c MOV ECX,ESI
006aac3e CALL dword ptr [EAX + 0x10]
006aac41 MOV EDX,dword ptr [EAX]
006aac43 MOV ECX,EAX
006aac45 CALL dword ptr [EDX + 0x20]
006aac48 JMP 0x006aac5f
006aac4a PUSH 0xdec6fc
  DATA 00dec6fc u32=1701736302 f32=7.037367E22 f64=8.40769445E-315
006aac4f LEA ECX,[EBP + -0x60]
006aac52 CALL dword ptr [0x012b9514]
006aac58 MOV dword ptr [EBP + 0x44],0x1
006aac5f TEST byte ptr [EBP + 0x44],0x1
006aac63 JZ 0x006aac6e
006aac65 LEA ECX,[EBP + -0x60]
006aac68 CALL dword ptr [0x012b9510]
006aac6e LEA ECX,[EBP + 0xfffffee0]
006aac74 MOV byte ptr [EBP + -0x4],0x4
006aac78 CALL 0x0086527b
006aac7d LEA ECX,[EBP + -0x28]
006aac80 MOV byte ptr [EBP + -0x4],0x3
006aac84 CALL dword ptr [0x012b9510]
006aac8a OR dword ptr [EBP + -0x4],0xffffffff
006aac8e LEA ECX,[EBP + -0x44]
006aac91 CALL dword ptr [0x012b9510]
006aac97 MOV ECX,dword ptr [EBX + 0x44]
006aac9a TEST ECX,ECX
006aac9c JZ 0x006aba38
006aaca2 MOV EAX,dword ptr [ECX]
006aaca4 CALL dword ptr [EAX + 0x7c]
006aaca7 CMP EAX,0x1
006aacaa JZ 0x006aba38
006aacb0 MOV EAX,dword ptr [EBX + 0x25c]
006aacb6 MOV ESI,dword ptr [EAX]
006aacb8 MOV EDI,dword ptr [EBP + 0x70]
006aacbb CMP ESI,EAX
006aacbd JZ 0x006aad56
006aacc3 CMP dword ptr [ESI + 0x8],0x0
006aacc7 JNZ 0x006aad2f
006aacc9 PUSH 0xdec704
  DATA 00dec704 u32=7629098 f32=1.0690643E-38 f64=6.227849421499159E218
006aacce LEA ECX,[EBP + -0x44]
006aacd1 CALL dword ptr [0x012b9514]
006aacd7 PUSH 0xdec708
  DATA 00dec708 u32=1834760803 f32=4.2598305E27 f64=3.557092828737409E180
006aacdc LEA ECX,[EBP + -0x28]
006aacdf MOV dword ptr [EBP + -0x4],0x6
006aace6 CALL dword ptr [0x012b9514]
006aacec LEA EAX,[EBP + -0x44]
006aacef PUSH EAX
006aacf0 PUSH 0x3c1
006aacf5 LEA EAX,[EBP + -0x28]
006aacf8 PUSH EAX
006aacf9 PUSH 0x5
006aacfb LEA ECX,[EBP + 0xfffffee0]
006aad01 MOV byte ptr [EBP + -0x4],0x7
006aad05 CALL 0x00864e67
006aad0a LEA ECX,[EBP + 0xfffffee0]
006aad10 CALL 0x0086527b
006aad15 LEA ECX,[EBP + -0x28]
006aad18 MOV byte ptr [EBP + -0x4],0x6
006aad1c CALL dword ptr [0x012b9510]
006aad22 OR dword ptr [EBP + -0x4],0xffffffff
006aad26 LEA ECX,[EBP + -0x44]
006aad29 CALL dword ptr [0x012b9510]
006aad2f PUSH dword ptr [EBP + 0x7c]
006aad32 FLD float ptr [EBP + 0x78]
006aad35 MOV ECX,dword ptr [ESI + 0x8]
006aad38 MOV EAX,dword ptr [ECX]
006aad3a PUSH ECX
006aad3b FSTP float ptr [ESP]
006aad3e PUSH dword ptr [EBP + 0x74]
006aad41 PUSH EDI
006aad42 CALL dword ptr [EAX + 0xfc]
006aad48 MOV ESI,dword ptr [ESI]
006aad4a CMP ESI,dword ptr [EBX + 0x25c]
006aad50 JNZ 0x006aacc3
006aad56 MOV EAX,dword ptr [EDI]
006aad58 MOV ECX,EDI
006aad5a CALL dword ptr [EAX + 0x54]
006aad5d MOV dword ptr [EBP + 0x50],EAX
006aad60 MOV EAX,dword ptr [EDI]
006aad62 MOV ECX,EDI
006aad64 CALL dword ptr [EAX + 0xc4]
006aad6a CMP EAX,dword ptr [EBP + 0x50]
006aad6d JZ 0x006aadac
006aad6f MOV ECX,dword ptr [EBP + 0x50]
006aad72 CALL 0x00465d6f
  CALL 00465d6f
006aad77 TEST EAX,EAX
006aad79 JZ 0x006aadac
006aad7b MOV EDX,dword ptr [EAX]
006aad7d MOV ECX,EAX
006aad7f CALL dword ptr [EDX + 0x154]
006aad85 TEST AL,AL
006aad87 JZ 0x006aadac
006aad89 LEA EDI,[EBX + 0x194]
006aad8f MOV ESI,dword ptr [EDI]
006aad91 PUSH 0x28
006aad93 LEA ECX,[EBP + 0xfffffdc8]
006aad99 CALL 0x00501cd9
  CALL 00501cd9
006aad9e MOVZX EAX,AL
006aada1 PUSH EAX
006aada2 MOV ECX,EDI
006aada4 CALL dword ptr [ESI + 0x14c]
006aadaa JMP 0x006aadbe
006aadac LEA EDI,[EBX + 0x194]
006aadb2 MOV EAX,dword ptr [EDI]
006aadb4 PUSH 0x0
006aadb6 MOV ECX,EDI
006aadb8 CALL dword ptr [EAX + 0x14c]
006aadbe PUSH 0x9
006aadc0 LEA ECX,[EBP + 0xfffffdc8]
006aadc6 CALL 0x005182d1
  CALL 005182d1
006aadcb FSTP float ptr [EBP + 0x3c]
006aadce FLDZ
006aadd0 PUSH ECX
006aadd1 FSTP float ptr [EBP + 0x64]
006aadd4 LEA ECX,[EBP + 0x3c]
006aadd7 FLD float ptr [0x00d7218c]
  DATA 00d7218c u32=981668463 f32=0.001 f64=-5.0291320841942884E26
006aaddd FSTP float ptr [ESP]
006aade0 CALL 0x006ae15d
  CALL 006ae15d
006aade5 FLD float ptr [0x00d7218c]
006aadeb PUSH ECX
006aadec FSTP float ptr [ESP]
006aadef LEA ECX,[EBP + 0x64]
006aadf2 CALL 0x006ae15d
006aadf7 FLD1
006aadf9 PUSH ECX
006aadfa PUSH ECX
006aadfb FSTP float ptr [ESP + 0x4]
006aadff LEA ECX,[EBP + 0xfffffdc8]
006aae05 FLD float ptr [0x00d2b170]
006aae0b FSTP float ptr [ESP]
006aae0e PUSH 0x3
006aae10 CALL 0x005182d1
006aae15 PUSH ECX
006aae16 FSTP float ptr [ESP]
006aae19 CALL 0x00406680
  CALL 00406680
006aae1e FSTP float ptr [EBP + 0x74]
006aae21 PUSH ECX
006aae22 FLD float ptr [EBP + 0x74]
006aae25 FSTP double ptr [EBP + 0x40]
006aae28 FLD float ptr [EBP + 0x74]
006aae2b FSTP float ptr [ESP]
006aae2e CALL 0x0065b179
  CALL 0065b179
006aae33 FLD double ptr [EBP + 0x40]
006aae36 PUSH ECX
006aae37 FMUL double ptr [EBP + 0x40]
006aae3a LEA ECX,[EBP + 0x74]
006aae3d FSTP float ptr [EBP + 0x7c]
006aae40 FMUL float ptr [EBP + 0x7c]
006aae43 FSTP float ptr [EBP + 0x74]
006aae46 FLD float ptr [0x00d7218c]
006aae4c FSTP float ptr [ESP]
006aae4f CALL 0x006ae15d
006aae54 MOV ESI,dword ptr [EBP + 0x70]
006aae57 MOV EAX,dword ptr [ESI]
006aae59 MOV ECX,ESI
006aae5b CALL dword ptr [EAX + 0x570]
006aae61 TEST AL,AL
006aae63 JZ 0x006aae6a
006aae65 FLDZ
006aae67 FSTP float ptr [EBP + 0x74]
006aae6a LEA EAX,[EBX + 0x3d0]
006aae70 CMP byte ptr [EAX],0x0
006aae73 JZ 0x006aae84
006aae75 FLD float ptr [EBP + 0x74]
006aae78 MOV byte ptr [EAX],0x0
006aae7b FDIV double ptr [0x00d72550]
  DATA 00d72550 u32=0 f32=0.0 f64=3.0
006aae81 FSTP float ptr [EBP + 0x74]
006aae84 FLD1
006aae86 PUSH ECX
006aae87 PUSH ECX
006aae88 FSTP float ptr [ESP + 0x4]
006aae8c FLD float ptr [0x00d2b170]
006aae92 LEA ECX,[EBP + 0xfffffdc8]
006aae98 FSTP float ptr [ESP]
006aae9b PUSH 0x0
006aae9d CALL 0x005182d1
006aaea2 PUSH ECX
006aaea3 FSTP float ptr [ESP]
006aaea6 CALL 0x00406680
006aaeab FSTP float ptr [EBP + 0x4c]
006aaeae PUSH ECX
006aaeaf FLD float ptr [EBP + 0x4c]
006aaeb2 FSTP double ptr [EBP + 0x40]
006aaeb5 FLD float ptr [EBP + 0x4c]
006aaeb8 FSTP float ptr [ESP]
006aaebb CALL 0x0065b179
006aaec0 FLD double ptr [EBP + 0x40]
006aaec3 PUSH ECX
006aaec4 FMUL double ptr [EBP + 0x40]
006aaec7 LEA ECX,[EBP + 0x4c]
006aaeca FSTP float ptr [EBP + 0x7c]
006aaecd FMUL float ptr [EBP + 0x7c]
006aaed0 FSTP float ptr [EBP + 0x4c]
006aaed3 FLD float ptr [0x00d7218c]
006aaed9 FSTP float ptr [ESP]
006aaedc CALL 0x006ae15d
006aaee1 MOV EAX,dword ptr [ESI]
006aaee3 MOV ECX,ESI
006aaee5 CALL dword ptr [EAX + 0x570]
006aaeeb TEST AL,AL
006aaeed JZ 0x006aaef4
006aaeef FLDZ
006aaef1 FSTP float ptr [EBP + 0x4c]
006aaef4 PUSH 0x4
006aaef6 LEA ECX,[EBP + 0xfffffdc8]
006aaefc CALL 0x005182d1
006aaf01 MOV EAX,[0x0111e3c4]
  DATA 0111e3c4 u32=18650412 f32=2.87597E-38 f64=2.605005225886139E-303
006aaf06 FMUL float ptr [EAX]
  DATA 011c952c u32=0 f32=0.0 f64=0.0
006aaf08 PUSH 0x5
006aaf0a LEA ECX,[EBP + 0xfffffdc8]
006aaf10 FSTP float ptr [EBP + 0x60]
006aaf13 CALL 0x005182d1
006aaf18 MOV EAX,[0x0111e3c8]
  DATA 0111e3c8 u32=18650416 f32=2.8759712E-38 f64=2.6050107885707866E-303
006aaf1d FMUL float ptr [EAX]
  DATA 011c9530 u32=0 f32=0.0 f64=0.0
006aaf1f PUSH ECX
006aaf20 LEA ECX,[EBP + 0x60]
006aaf23 FSTP float ptr [EBP + 0x58]
006aaf26 FLD float ptr [0x00d7218c]
006aaf2c FSTP float ptr [ESP]
006aaf2f CALL 0x006ae15d
006aaf34 FLD float ptr [0x00d7218c]
006aaf3a PUSH ECX
006aaf3b LEA ECX,[EBP + 0x58]
006aaf3e FSTP float ptr [ESP]
006aaf41 CALL 0x006ae15d
006aaf46 MOV EAX,dword ptr [EDI]
006aaf48 MOV ECX,EDI
006aaf4a CALL dword ptr [EAX + 0x10]
006aaf4d TEST EAX,EAX
006aaf4f JZ 0x006aaf6d
006aaf51 MOV ECX,EBX
006aaf53 CALL 0x006a8934
  CALL 006a8934
006aaf58 FSTP float ptr [EBP + 0x7c]
006aaf5b FLD float ptr [EBP + 0x7c]
006aaf5e FMUL float ptr [EBP + 0x60]
006aaf61 FSTP float ptr [EBP + 0x60]
006aaf64 FLD float ptr [EBP + 0x7c]
006aaf67 FMUL float ptr [EBP + 0x58]
006aaf6a FSTP float ptr [EBP + 0x58]
006aaf6d FLDZ
006aaf6f FCOM float ptr [EBX + 0x450]
006aaf75 FNSTSW AX
006aaf77 TEST AH,0x5
006aaf7a JP 0x006aaf7f
006aaf7c FST float ptr [EBP + 0x3c]
006aaf7f CMP byte ptr [EBX + 0x35c],0x0
006aaf86 JZ 0x006aaf8b
006aaf88 FST float ptr [EBP + 0x3c]
006aaf8b FCOM float ptr [EBP + 0x3c]
006aaf8e MOV byte ptr [EBP + 0x7f],0x0
006aaf92 MOV byte ptr [EBP + 0x10],0x0
006aaf96 FNSTSW AX
006aaf98 TEST AH,0x44
006aaf9b JNP 0x006aafad
006aaf9d CMP dword ptr [EBX + 0x2a8],0x0
006aafa4 MOV byte ptr [EBP + 0x7f],0x1
006aafa8 JZ 0x006aafad
006aafaa FST float ptr [EBP + 0x3c]
006aafad FCOM float ptr [EBP + 0x64]
006aafb0 FNSTSW AX
006aafb2 TEST AH,0x44
006aafb5 JNP 0x006aafbb
006aafb7 MOV byte ptr [EBP + 0x10],0x1
006aafbb CMP byte ptr [EBP + 0x5f],0x0
006aafbf JZ 0x006aafd4
006aafc1 FST float ptr [EBP + 0x4c]
006aafc4 MOV byte ptr [EBP + 0x7f],0x0
006aafc8 FST float ptr [EBP + 0x74]
006aafcb MOV byte ptr [EBP + 0x10],0x0
006aafcf FSTP float ptr [EBP + 0x3c]
006aafd2 JMP 0x006aafd6
006aafd4 FSTP ST0
006aafd6 MOV ECX,EBX
006aafd8 CALL 0x006a6334
  CALL 006a6334
006aafdd FADD float ptr [EBP + 0x60]
006aafe0 MOV ECX,EBX
006aafe2 FSTP float ptr [EBP + 0x60]
006aafe5 CALL 0x006a6376
  CALL 006a6376
006aafea FSTP float ptr [EBP + 0x64]
006aafed MOV EAX,[0x0111e37c]
  DATA 0111e37c u32=18650332 f32=2.8759476E-38 f64=2.6049050975624803E-303
006aaff2 FLD float ptr [EBP + 0x64]
006aaff5 FADD float ptr [EBP + 0x58]
006aaff8 FSTP float ptr [EBP + 0x58]
006aaffb FLD float ptr [EBP + 0x60]
006aaffe FSTP float ptr [EBP + 0x48]
006ab001 FLD float ptr [EBP + 0x60]
006ab004 FSTP float ptr [EBX + 0x350]
006ab00a FLD float ptr [EBP + 0x58]
006ab00d FSTP float ptr [EBX + 0x354]
006ab013 FLD float ptr [EBP + 0x58]
006ab016 FADD float ptr [EBX + 0x2b0]
006ab01c FSTP float ptr [EBX + 0x2b0]
006ab022 FLD float ptr [0x00d72188]
  DATA 00d72188 u32=3323739136 f32=-9999.0 f64=7.703126738225966E-27
006ab028 FSTP float ptr [EBP + 0x58]
006ab02b FLD float ptr [0x00d72174]
  DATA 00d72174 u32=1176255488 f32=9999.0 f64=5.811474274E-315
006ab031 FSTP float ptr [EBP + 0x38]
006ab034 FLD float ptr [EAX + 0x4]
  DATA 011c94e0 u32=0 f32=0.0 f64=0.0
006ab037 FCHS
006ab039 FSTP float ptr [EBP + 0x64]
006ab03c FLD float ptr [EAX + 0x4]
006ab03f MOV EAX,dword ptr [EBX + 0x27c]
006ab045 FSTP float ptr [EBP + 0x44]
006ab048 TEST EAX,EAX
006ab04a JZ 0x006ab051
006ab04c MOV EAX,dword ptr [EAX + 0x4]
006ab04f JMP 0x006ab053
006ab051 XOR EAX,EAX
006ab053 MOV dword ptr [EBP + 0x54],EAX
006ab056 TEST EAX,EAX
006ab058 JZ 0x006ab193
006ab05e MOV ECX,dword ptr [EAX + 0x24]
006ab061 PUSH dword ptr [0x00e99828]
  DATA 00e99828 u32=50372 f32=7.0586E-41 f64=1.068912940031807E-309
006ab067 MOV EAX,dword ptr [ECX]
006ab069 CALL dword ptr [EAX + 0xc]
006ab06c MOV ESI,EAX
006ab06e TEST ESI,ESI
006ab070 JZ 0x006ab193
006ab076 MOV EAX,dword ptr [ESI]
006ab078 MOV ECX,ESI
006ab07a CALL dword ptr [EAX + 0xf0]
006ab080 FSTP float ptr [EBP + 0x58]
006ab083 MOV EAX,dword ptr [ESI]
006ab085 MOV ECX,ESI
006ab087 CALL dword ptr [EAX + 0xf8]
006ab08d FSTP float ptr [EBP + 0x38]
006ab090 MOV EAX,dword ptr [ESI]
006ab092 MOV ECX,ESI
006ab094 CALL dword ptr [EAX + 0x118]
006ab09a FSTP float ptr [EBP + 0x64]
006ab09d MOV EAX,dword ptr [ESI]
006ab09f MOV ECX,ESI
006ab0a1 CALL dword ptr [EAX + 0x110]
006ab0a7 FSTP float ptr [EBP + 0x44]
006ab0aa MOV ECX,dword ptr [EBP + 0x70]
006ab0ad MOV EAX,dword ptr [ECX]
006ab0af CALL dword ptr [EAX + 0xc4]
006ab0b5 CMP EAX,dword ptr [EBP + 0x50]
006ab0b8 JZ 0x006ab0cd
006ab0ba MOV EAX,dword ptr [EDI]
006ab0bc MOV ECX,EDI
006ab0be CALL dword ptr [EAX + 0x150]
006ab0c4 TEST AL,AL
006ab0c6 JZ 0x006ab0cd
006ab0c8 XOR EAX,EAX
006ab0ca INC EAX
006ab0cb JMP 0x006ab0cf
006ab0cd XOR EAX,EAX
006ab0cf FLD float ptr [EBX + 0x2b0]
006ab0d5 MOV EDX,dword ptr [ESI]
006ab0d7 PUSH EAX
006ab0d8 FSTP double ptr [EBP + 0x18]
006ab0db MOV ECX,ESI
006ab0dd CALL dword ptr [EDX + 0x108]
006ab0e3 FCOMP double ptr [EBP + 0x18]
006ab0e6 MOV ECX,dword ptr [EBP + 0x70]
006ab0e9 FNSTSW AX
006ab0eb TEST AH,0x5
006ab0ee MOV EAX,dword ptr [ECX]
006ab0f0 JP 0x006ab11f
006ab0f2 CALL dword ptr [EAX + 0xc4]
006ab0f8 CMP EAX,dword ptr [EBP + 0x50]
006ab0fb JZ 0x006ab110
006ab0fd MOV EAX,dword ptr [EDI]
006ab0ff MOV ECX,EDI
006ab101 CALL dword ptr [EAX + 0x150]
006ab107 TEST AL,AL
006ab109 JZ 0x006ab110
006ab10b XOR EAX,EAX
006ab10d INC EAX
006ab10e JMP 0x006ab112
006ab110 XOR EAX,EAX
006ab112 MOV EDX,dword ptr [ESI]
006ab114 PUSH EAX
006ab115 MOV ECX,ESI
006ab117 CALL dword ptr [EDX + 0x108]
006ab11d JMP 0x006ab18d
006ab11f CALL dword ptr [EAX + 0xc4]
006ab125 CMP EAX,dword ptr [EBP + 0x50]
006ab128 JZ 0x006ab13d
006ab12a MOV EAX,dword ptr [EDI]
006ab12c MOV ECX,EDI
006ab12e CALL dword ptr [EAX + 0x150]
006ab134 TEST AL,AL
006ab136 JZ 0x006ab13d
006ab138 XOR EAX,EAX
006ab13a INC EAX
006ab13b JMP 0x006ab13f
006ab13d XOR EAX,EAX
006ab13f FLD float ptr [EBX + 0x2b0]
006ab145 MOV EDX,dword ptr [ESI]
006ab147 PUSH EAX
006ab148 FSTP double ptr [EBP + 0x18]
006ab14b MOV ECX,ESI
006ab14d CALL dword ptr [EDX + 0x100]
006ab153 FCOMP double ptr [EBP + 0x18]
006ab156 FNSTSW AX
006ab158 TEST AH,0x41
006ab15b JNZ 0x006ab193
006ab15d MOV ECX,dword ptr [EBP + 0x70]
006ab160 MOV EAX,dword ptr [ECX]
006ab162 CALL dword ptr [EAX + 0xc4]
006ab168 CMP EAX,dword ptr [EBP + 0x50]
006ab16b JZ 0x006ab180
006ab16d MOV EAX,dword ptr [EDI]
006ab16f MOV ECX,EDI
006ab171 CALL dword ptr [EAX + 0x150]
006ab177 TEST AL,AL
006ab179 JZ 0x006ab180
006ab17b XOR EAX,EAX
006ab17d INC EAX
006ab17e JMP 0x006ab182
006ab180 XOR EAX,EAX
006ab182 MOV EDX,dword ptr [ESI]
006ab184 PUSH EAX
006ab185 MOV ECX,ESI
006ab187 CALL dword ptr [EDX + 0x100]
006ab18d FSTP float ptr [EBX + 0x2b0]
006ab193 FLD float ptr [EBP + 0x74]
006ab196 FABS
006ab198 FSTP float ptr [EBP + 0x50]
006ab19b FLD float ptr [EBP + 0x50]
006ab19e FCOMP float ptr [0x00d7277c]
  DATA 00d7277c u32=1008981770 f32=0.01 f64=4.5251613362170186E-304
006ab1a4 FNSTSW AX
006ab1a6 FLD float ptr [0x00dcadf8]
  DATA 00dcadf8 u32=1135869952 f32=360.0 f64=5.611943214E-315
006ab1ac TEST AH,0x41
006ab1af JNZ 0x006ab1c5
006ab1b1 FLDZ
006ab1b3 FCOMP float ptr [EBX + 0x2b8]
006ab1b9 FNSTSW AX
006ab1bb TEST AH,0x44
006ab1be JNP 0x006ab23c
006ab1c0 JMP 0x006ab313
006ab1c5 CMP dword ptr [EBP + 0x54],0x0
006ab1c9 FLD float ptr [EBP + 0x60]
006ab1cc FADD float ptr [EBX + 0x2b8]
006ab1d2 FSTP float ptr [EBP + 0x50]
006ab1d5 FLD float ptr [EBP + 0x50]
006ab1d8 FST float ptr [EBX + 0x2b8]
006ab1de JZ 0x006ab2f7
006ab1e4 FLD float ptr [EBP + 0x58]
006ab1e7 FABS
006ab1e9 FSTP float ptr [EBP + 0x54]
006ab1ec FXCH
006ab1ee FCOM float ptr [EBP + 0x54]
006ab1f1 FNSTSW AX
006ab1f3 TEST AH,0x41
006ab1f6 JP 0x006ab20e
006ab1f8 FCOM float ptr [EBP + 0x54]
006ab1fb FNSTSW AX
006ab1fd TEST AH,0x41
006ab200 JP 0x006ab20e
006ab202 FSTP ST1
006ab204 FLDZ
006ab206 FSTP float ptr [EBX + 0x2b8]
006ab20c JMP 0x006ab23c
006ab20e FLD ST1
006ab210 FADD float ptr [EBX + 0x29c]
006ab216 FLD float ptr [EBP + 0x38]
006ab219 FCOMPP
006ab21b FNSTSW AX
006ab21d TEST AH,0x5
006ab220 JP 0x006ab2a8
006ab226 FSTP ST1
006ab228 FLD float ptr [EBP + 0x38]
006ab22b FSUB float ptr [EBX + 0x29c]
006ab231 FSTP float ptr [EBX + 0x2b8]
006ab237 FLDZ
006ab239 FSTP float ptr [EBP + 0x48]
006ab23c FLD float ptr [EBX + 0x2c0]
006ab242 FSTP float ptr [EBP + 0x64]
006ab245 FLD float ptr [EBP + 0x64]
006ab248 FABS
006ab24a FSTP float ptr [EBP + 0x64]
006ab24d FLD float ptr [EBP + 0x64]
006ab250 FCOMP float ptr [0x00d259c4]
  DATA 00d259c4 u32=0 f32=0.0 f64=1.216031835647895E-152
006ab256 FNSTSW AX
006ab258 TEST AH,0x41
006ab25b JNZ 0x006ab359
006ab261 FSTP ST0
006ab263 PUSH ECX
006ab264 FLD float ptr [EBX + 0x2c0]
006ab26a FSTP float ptr [ESP]
006ab26d CALL 0x0065b179
006ab272 MOV EAX,[0x0111e378]
  DATA 0111e378 u32=18650328 f32=2.8759465E-38 f64=2.6048884095085402E-303
006ab277 FMUL float ptr [EAX]
  DATA 011c94d8 u32=0 f32=0.0 f64=0.0
006ab279 PUSH ECX
006ab27a PUSH ECX
006ab27b FSTP float ptr [EBP + 0x60]
006ab27e FLDZ
006ab280 FCOMP float ptr [EBP + 0x60]
006ab283 FNSTSW AX
006ab285 FLD float ptr [EBX + 0x2c0]
006ab28b FSTP float ptr [ESP + 0x4]
006ab28f FLD float ptr [EBP + 0x60]
006ab292 FSTP float ptr [ESP]
006ab295 TEST AH,0x5
006ab298 JP 0x006ab324
006ab29e CALL 0x0050104d
  CALL 0050104d
006ab2a3 JMP 0x006ab329
006ab2a8 FLD float ptr [EBX + 0x29c]
006ab2ae FADDP ST2,ST0
006ab2b0 FLD float ptr [EBP + 0x58]
006ab2b3 FCOMP ST2
006ab2b5 FNSTSW AX
006ab2b7 FSTP ST1
006ab2b9 TEST AH,0x41
006ab2bc JNZ 0x006ab2c6
006ab2be FLD float ptr [EBP + 0x58]
006ab2c1 JMP 0x006ab22b
006ab2c6 FLD float ptr [EBX + 0x2b8]
006ab2cc FLD float ptr [EBP + 0x44]
006ab2cf FCOMPP
006ab2d1 FNSTSW AX
006ab2d3 TEST AH,0x1
006ab2d6 JNZ 0x006ab23c
006ab2dc FLD float ptr [EBX + 0x2b8]
006ab2e2 FLD float ptr [EBP + 0x64]
006ab2e5 FCOMPP
006ab2e7 FNSTSW AX
006ab2e9 TEST AH,0x41
006ab2ec JP 0x006ab23c
006ab2f2 JMP 0x006ab237
006ab2f7 FLD float ptr [EBP + 0x44]
006ab2fa FCOMP
006ab2fc FNSTSW AX
006ab2fe TEST AH,0x41
006ab301 JNP 0x006ab319
006ab303 FLD float ptr [EBP + 0x64]
006ab306 FCOMPP
006ab308 FNSTSW AX
006ab30a TEST AH,0x1
006ab30d JNZ 0x006ab237
006ab313 FLD float ptr [EBX + 0x2b8]
006ab319 FSTP float ptr [EBX + 0x2c0]
006ab31f JMP 0x006ab23c
006ab324 CALL 0x004873c3
  CALL 004873c3
006ab329 FSTP float ptr [EBP + 0x60]
006ab32c FLD float ptr [EBX + 0x2c0]
006ab332 FSUB float ptr [EBP + 0x60]
006ab335 FSTP float ptr [EBX + 0x2c0]
006ab33b FLD float ptr [EBX + 0x2b8]
006ab341 FSUB float ptr [EBP + 0x60]
006ab344 FSTP float ptr [EBX + 0x2b8]
006ab34a FLD float ptr [EBP + 0x60]
006ab34d FADD float ptr [EBP + 0x48]
006ab350 FSTP float ptr [EBP + 0x48]
006ab353 FLD float ptr [0x00dcadf8]
006ab359 FLD float ptr [EBX + 0x29c]
006ab35f FADD float ptr [EBP + 0x48]
006ab362 FSTP float ptr [EBP + 0x64]
006ab365 FLD float ptr [EBP + 0x64]
006ab368 FSTP float ptr [EBX + 0x29c]
006ab36e FCOM float ptr [EBP + 0x64]
006ab371 FNSTSW AX
006ab373 FLD double ptr [0x00dcadf0]
  DATA 00dcadf0 u32=0 f32=0.0 f64=360.0
006ab379 TEST AH,0x41
006ab37c JNP 0x006ab384
006ab37e FSTP ST1
006ab380 JMP 0x006ab3a3
006ab382 FXCH
006ab384 FLD float ptr [EBX + 0x29c]
006ab38a FSUB ST0,ST1
006ab38c FSTP float ptr [EBX + 0x29c]
006ab392 FXCH
006ab394 FCOM float ptr [EBX + 0x29c]
006ab39a FNSTSW AX
006ab39c TEST AH,0x41
006ab39f JNP 0x006ab382
006ab3a1 FSTP ST0
006ab3a3 FLD float ptr [0x00dcade8]
  DATA 00dcade8 u32=3283353600 f32=-360.0 f64=1.622192217E-314
006ab3a9 FCOM float ptr [EBX + 0x29c]
006ab3af FNSTSW AX
006ab3b1 TEST AH,0x1
006ab3b4 JNZ 0x006ab3c6
006ab3b6 FLD float ptr [EBX + 0x29c]
006ab3bc FADD ST0,ST2
006ab3be FSTP float ptr [EBX + 0x29c]
006ab3c4 JMP 0x006ab3a9
006ab3c6 FSTP ST1
006ab3c8 FSTP ST0
006ab3ca FLD float ptr [EBX + 0x29c]
006ab3d0 FLD float ptr [EBP + 0x58]
006ab3d3 FCOMPP
006ab3d5 FNSTSW AX
006ab3d7 TEST AH,0x41
006ab3da JNZ 0x006ab3e1
006ab3dc FLD float ptr [EBP + 0x58]
006ab3df JMP 0x006ab3f6
006ab3e1 FLD float ptr [EBX + 0x29c]
006ab3e7 FLD float ptr [EBP + 0x38]
006ab3ea FCOMPP
006ab3ec FNSTSW AX
006ab3ee TEST AH,0x5
006ab3f1 JP 0x006ab3fc
006ab3f3 FLD float ptr [EBP + 0x38]
006ab3f6 FSTP float ptr [EBX + 0x29c]
006ab3fc MOV ECX,EBX
006ab3fe CALL 0x006a8e56
  CALL 006a8e56
006ab403 CMP byte ptr [EBP + 0x5f],0x0
006ab407 JNZ 0x006ab9e8
006ab40d MOV EDI,dword ptr [EBX + 0x4c]
006ab410 MOV ESI,dword ptr [EBX + 0x50]
006ab413 MOV dword ptr [EBP + 0x44],ESI
006ab416 TEST EDI,EDI
006ab418 JNZ 0x006ab480
006ab41a PUSH 0xdec76c
  DATA 00dec76c u32=1937336432 f32=1.9760134E31 f64=8.363332537690307E69
006ab41f LEA ECX,[EBP + -0x44]
006ab422 CALL dword ptr [0x012b9514]
006ab428 PUSH 0xdec778
  DATA 00dec778 u32=1834760803 f32=4.2598305E27 f64=3.557092828737409E180
006ab42d LEA ECX,[EBP + -0x28]
006ab430 MOV dword ptr [EBP + -0x4],0x8
006ab437 CALL dword ptr [0x012b9514]
006ab43d LEA EAX,[EBP + -0x44]
006ab440 PUSH EAX
006ab441 PUSH 0x498
006ab446 LEA EAX,[EBP + -0x28]
006ab449 PUSH EAX
006ab44a PUSH 0x5
006ab44c LEA ECX,[EBP + 0xfffffee0]
006ab452 MOV byte ptr [EBP + -0x4],0x9
006ab456 CALL 0x00864e67
006ab45b LEA ECX,[EBP + 0xfffffee0]
006ab461 CALL 0x0086527b
006ab466 LEA ECX,[EBP + -0x28]
006ab469 MOV byte ptr [EBP + -0x4],0x8
006ab46d CALL dword ptr [0x012b9510]
006ab473 OR dword ptr [EBP + -0x4],0xffffffff
006ab477 LEA ECX,[EBP + -0x44]
006ab47a CALL dword ptr [0x012b9510]
006ab480 MOV CL,byte ptr [EBX + 0x35c]
006ab486 MOV AL,byte ptr [ESI + 0xfa]
006ab48c MOV byte ptr [EBX + 0x35c],AL
006ab492 TEST CL,CL
006ab494 JZ 0x006ab4a5
006ab496 TEST AL,AL
006ab498 JNZ 0x006ab4a5
006ab49a LEA ECX,[EBX + 0x19c]
006ab4a0 MOV EAX,dword ptr [ECX]
006ab4a2 CALL dword ptr [EAX + 0x48]
006ab4a5 CMP byte ptr [EBX + 0x35c],0x0
006ab4ac JZ 0x006ab579
006ab4b2 CMP dword ptr [EBX + 0x2a8],0x3
006ab4b9 JZ 0x006ab59d
006ab4bf MOV ECX,EBX
006ab4c1 CALL 0x00465d6f
006ab4c6 TEST EAX,EAX
006ab4c8 JZ 0x006ab566
006ab4ce MOV EDX,dword ptr [EAX]
006ab4d0 PUSH 0x0
006ab4d2 MOV ECX,EAX
006ab4d4 CALL dword ptr [EDX + 0x7c]
006ab4d7 MOV ESI,EAX
006ab4d9 TEST ESI,ESI
006ab4db JZ 0x006ab566
006ab4e1 MOV ECX,dword ptr [ESI + 0x24]
006ab4e4 MOV EAX,dword ptr [ECX]
006ab4e6 CALL dword ptr [EAX + 0x10]
006ab4e9 CMP EAX,dword ptr [0x00e99674]
  DATA 00e99674 u32=38099 f32=5.3388E-41 f64=8.08480396546003E-310
006ab4ef JNZ 0x006ab566
006ab4f1 MOV ECX,ESI
006ab4f3 CALL 0x006edc7a
  CALL 006edc7a
006ab4f8 LEA ECX,[ESI + 0x1c4]
006ab4fe MOV dword ptr [EBP + 0x64],EAX
006ab501 MOV EAX,dword ptr [ECX]
006ab503 CALL dword ptr [EAX + 0x5c]
006ab506 TEST AL,AL
006ab508 JNZ 0x006ab510
006ab50a CMP dword ptr [EBP + 0x64],0x3
006ab50e JNZ 0x006ab566
006ab510 CMP dword ptr [EBP + 0x64],0x3
006ab514 JNZ 0x006ab51d
006ab516 MOV ECX,ESI
006ab518 CALL 0x006ed75e
  CALL 006ed75e
006ab51d MOV ECX,EBX
006ab51f CALL 0x006a8341
  CALL 006a8341
006ab524 MOV dword ptr [EBP + 0x64],EAX
006ab527 TEST EAX,EAX
006ab529 JZ 0x006ab566
006ab52b LEA ECX,[EBX + 0x194]
006ab531 MOV ESI,dword ptr [ECX]
006ab533 PUSH EAX
006ab534 MOV byte ptr [EBX + 0x3d1],0x1
006ab53b MOV byte ptr [EBX + 0x35c],0x0
006ab542 CALL dword ptr [ESI + 0x1bc]
006ab548 PUSH EAX
006ab549 PUSH dword ptr [EBP + 0x64]
006ab54c LEA ECX,[EBX + 0x194]
006ab552 CALL dword ptr [ESI + 0x80]
006ab558 MOV byte ptr [EBX + 0x3d1],0x0
006ab55f MOV byte ptr [EBX + 0x35c],0x1
006ab566 MOV dword ptr [EBX + 0x2ac],0x3
006ab570 MOV byte ptr [EBX + 0x439],0x0
006ab577 JMP 0x006ab592
006ab579 CMP dword ptr [EBX + 0x2a8],0x3
006ab580 JZ 0x006ab58b
006ab582 CMP dword ptr [EBX + 0x2ac],0x3
006ab589 JNZ 0x006ab59d
006ab58b AND dword ptr [EBX + 0x2ac],0x0
006ab592 LEA ECX,[EBX + 0x19c]
006ab598 MOV EAX,dword ptr [ECX]
006ab59a CALL dword ptr [EAX + 0x48]
006ab59d MOV EAX,dword ptr [EDI]
006ab59f MOV ECX,EDI
006ab5a1 CALL dword ptr [EAX + 0x58]
006ab5a4 MOV ECX,EBX
006ab5a6 MOV dword ptr [EBP + 0x54],EAX
006ab5a9 CALL 0x006a8da4
  CALL 006a8da4
006ab5ae MOV ESI,EAX
006ab5b0 LEA EAX,[ESI + 0x20]
006ab5b3 PUSH EAX
006ab5b4 LEA ECX,[EBP + 0x2c]
006ab5b7 MOV dword ptr [EBP + 0x38],EAX
006ab5ba CALL 0x0044e15a
  CALL 0044e15a
006ab5bf FLDZ
006ab5c1 LEA ECX,[EBP + 0x2c]
006ab5c4 FSTP float ptr [EBP + 0x30]
006ab5c7 CALL 0x004975df
  CALL 004975df
006ab5cc PUSH ESI
006ab5cd LEA ECX,[EBP + 0x4]
006ab5d0 CALL 0x0044e15a
006ab5d5 FLDZ
006ab5d7 LEA ECX,[EBP + 0x4]
006ab5da FSTP float ptr [EBP + 0x8]
006ab5dd CALL 0x004975df
006ab5e2 MOV ECX,EBX
006ab5e4 CALL 0x006a83e6
  CALL 006a83e6
006ab5e9 MOV EAX,dword ptr [EBP + 0x44]
006ab5ec CMP byte ptr [EAX + 0xf9],0x0
006ab5f3 JZ 0x006ab7f3
006ab5f9 FLDZ
006ab5fb FCOMP float ptr [EBP + 0x3c]
006ab5fe FNSTSW AX
006ab600 TEST AH,0x44
006ab603 JNP 0x006ab7f3
006ab609 MOV ECX,dword ptr [EBX + 0x1a8]
006ab60f MOV EAX,dword ptr [ECX]
006ab611 CALL dword ptr [EAX + 0x264]
006ab617 FSTP float ptr [EBX + 0x44c]
006ab61d MOV ECX,dword ptr [EBX + 0x1a8]
006ab623 MOV EAX,dword ptr [ECX]
006ab625 CALL dword ptr [EAX + 0x274]
006ab62b FSTP float ptr [EBX + 0x45c]
006ab631 FLD float ptr [0x00d2b0d4]
  DATA 00d2b0d4 u32=1073741824 f32=2.0 f64=3.963168359280804E17
006ab637 MOV EAX,dword ptr [EBP + 0x44]
006ab63a FSTP float ptr [EBX + 0x324]
006ab640 FLD float ptr [EAX + 0xc8]
006ab646 FCOMP double ptr [0x00dee5c0]
  DATA 00dee5c0 u32=2684354560 f32=-1.0842022E-19 f64=0.800000011920929
006ab64c FNSTSW AX
006ab64e TEST AH,0x5
006ab651 JP 0x006ab65f
006ab653 FLD float ptr [0x00d2b088]
  DATA 00d2b088 u32=1056964608 f32=0.5 f64=5.222099017E-315
006ab659 FSTP float ptr [EBX + 0x320]
006ab65f FLDZ
006ab661 MOV ECX,dword ptr [EBP + 0x54]
006ab664 MOV ESI,dword ptr [EBX + 0x1a8]
006ab66a FST float ptr [EBP + 0x20]
006ab66d LEA EAX,[EBP + 0x2c]
006ab670 FST float ptr [EBP + 0x24]
006ab673 PUSH EAX
006ab674 FSTP float ptr [EBP + 0x28]
006ab677 CALL 0x0048f7d2
  CALL 0048f7d2
006ab67c FSTP float ptr [EBP + 0x64]
006ab67f MOV EAX,dword ptr [ESI]
006ab681 MOV ECX,ESI
006ab683 CALL dword ptr [EAX + 0x220]
006ab689 FMUL float ptr [EBP + 0x64]
006ab68c MOV ECX,dword ptr [EBP + 0x54]
006ab68f MOV ESI,dword ptr [EBX + 0x1a8]
006ab695 FSTP float ptr [EBP + 0x64]
006ab698 LEA EAX,[EBP + 0x4]
006ab69b FLD float ptr [EBP + 0x2c]
006ab69e PUSH EAX
006ab69f FMUL float ptr [EBP + 0x64]
006ab6a2 FSTP float ptr [EBP + 0x14]
006ab6a5 FLD float ptr [EBP + 0x30]
006ab6a8 FMUL float ptr [EBP + 0x64]
006ab6ab FSTP float ptr [EBP + 0x18]
006ab6ae FLD float ptr [EBP + 0x34]
006ab6b1 FMUL float ptr [EBP + 0x64]
006ab6b4 FSTP float ptr [EBP + 0x1c]
006ab6b7 FLD float ptr [EBP + 0x14]
006ab6ba FADD float ptr [EBP + 0x20]
006ab6bd FSTP float ptr [EBP + 0x20]
006ab6c0 FLD float ptr [EBP + 0x18]
006ab6c3 FADD float ptr [EBP + 0x24]
006ab6c6 FSTP float ptr [EBP + 0x24]
006ab6c9 FLD float ptr [EBP + 0x1c]
006ab6cc FADD float ptr [EBP + 0x28]
006ab6cf FSTP float ptr [EBP + 0x28]
006ab6d2 CALL 0x0048f7d2
006ab6d7 MOV EAX,dword ptr [ESI]
006ab6d9 FSTP float ptr [EBP + 0x64]
006ab6dc MOV ECX,ESI
006ab6de CALL dword ptr [EAX + 0x220]
006ab6e4 FMUL float ptr [EBP + 0x64]
006ab6e7 LEA ECX,[EBP + 0x20]
006ab6ea FSTP float ptr [EBP + 0x64]
006ab6ed FLD float ptr [EBP + 0x4]
006ab6f0 FMUL float ptr [EBP + 0x64]
006ab6f3 FSTP float ptr [EBP + 0x14]
006ab6f6 FLD float ptr [EBP + 0x8]
006ab6f9 FMUL float ptr [EBP + 0x64]
006ab6fc FSTP float ptr [EBP + 0x18]
006ab6ff FLD float ptr [EBP + 0xc]
006ab702 FMUL float ptr [EBP + 0x64]
006ab705 FSTP float ptr [EBP + 0x1c]
006ab708 FLD float ptr [EBP + 0x14]
006ab70b FADD float ptr [EBP + 0x20]
006ab70e FSTP float ptr [EBP + 0x20]
006ab711 FLD float ptr [EBP + 0x18]
006ab714 FADD float ptr [EBP + 0x24]
006ab717 FSTP float ptr [EBP + 0x24]
006ab71a FLD float ptr [EBP + 0x1c]
006ab71d FADD float ptr [EBP + 0x28]
006ab720 FSTP float ptr [EBP + 0x28]
006ab723 CALL 0x0048f7f6
  CALL 0048f7f6
006ab728 CALL 0x008ae842
  CALL 008ae842
006ab72d FSTP float ptr [EBP + 0x64]
006ab730 MOV ECX,dword ptr [EBX + 0x1a8]
006ab736 FLD float ptr [EBP + 0x64]
006ab739 MOV EAX,dword ptr [ECX]
006ab73b FSTP float ptr [EBP + 0x54]
006ab73e CALL dword ptr [EAX + 0x220]
006ab744 FSTP double ptr [EBP + 0x18]
006ab747 PUSH 0x7
006ab749 MOV ECX,EBX
006ab74b CALL 0x006aa2b5
  CALL 006aa2b5
006ab750 FMUL double ptr [EBP + 0x18]
006ab753 FSTP float ptr [EBP + 0x64]
006ab756 FLD float ptr [EBP + 0x54]
006ab759 FLD float ptr [EBP + 0x64]
006ab75c FCOMPP
006ab75e FNSTSW AX
006ab760 TEST AH,0x5
006ab763 JP 0x006ab77d
006ab765 FLD float ptr [EBP + 0x64]
006ab768 PUSH ECX
006ab769 FDIV float ptr [EBP + 0x54]
006ab76c LEA ECX,[EBP + 0x20]
006ab76f FSTP float ptr [EBP + 0x64]
006ab772 FLD float ptr [EBP + 0x64]
006ab775 FSTP float ptr [ESP]
006ab778 CALL 0x004975a8
  CALL 004975a8
006ab77d MOV ECX,dword ptr [EBX + 0x1a8]
006ab783 MOV EAX,dword ptr [ECX]
006ab785 CALL dword ptr [EAX + 0x21c]
006ab78b FMUL double ptr [0x00dee5b8]
  DATA 00dee5b8 u32=0 f32=0.0 f64=6.0
006ab791 MOV ESI,dword ptr [EDI]
006ab793 ADD ESI,0xc8
006ab799 FSTP float ptr [EBP + 0x24]
006ab79c CALL 0x0084f4ff
  CALL 0084f4ff
006ab7a1 PUSH EAX
006ab7a2 MOV ECX,EDI
006ab7a4 CALL dword ptr [ESI]
006ab7a6 MOV EAX,dword ptr [EDI]
006ab7a8 LEA ECX,[EBP + 0x20]
006ab7ab PUSH ECX
006ab7ac MOV ECX,EDI
006ab7ae CALL dword ptr [EAX + 0x78]
006ab7b1 MOV EAX,dword ptr [EDI]
006ab7b3 LEA ECX,[EBP + 0x20]
006ab7b6 PUSH ECX
006ab7b7 MOV ECX,EDI
006ab7b9 CALL dword ptr [EAX + 0x5c]
006ab7bc FLD float ptr [EBX + 0x3c8]
006ab7c2 MOV EAX,dword ptr [EBX + 0x1a8]
006ab7c8 FSUB float ptr [EAX + 0x358]
006ab7ce PUSH ECX
006ab7cf PUSH ECX
006ab7d0 FSTP float ptr [EBP + 0x64]
006ab7d3 FLD float ptr [EBP + 0x64]
006ab7d6 FSTP float ptr [ESP + 0x4]
006ab7da FLDZ
006ab7dc FSTP float ptr [ESP]
006ab7df CALL 0x004873c3
006ab7e4 PUSH ECX
006ab7e5 LEA ECX,[EBX + 0x3b0]
006ab7eb FSTP float ptr [ESP]
006ab7ee CALL 0x0079e018
  CALL 0079e018
006ab7f3 MOV EAX,dword ptr [EBP + 0x44]
006ab7f6 CMP byte ptr [EAX + 0xf9],0x0
006ab7fd JNZ 0x006ab808
006ab7ff CMP byte ptr [EBX + 0x35c],0x1
006ab806 JNZ 0x006ab82c
006ab808 FLD float ptr [EBP + 0x78]
006ab80b PUSH ECX
006ab80c FSTP float ptr [ESP]
006ab80f LEA EAX,[EBP + 0x4]
006ab812 FLD float ptr [EBP + 0x4c]
006ab815 PUSH EAX
006ab816 PUSH ECX
006ab817 FSTP float ptr [ESP]
006ab81a LEA EAX,[EBP + 0x2c]
006ab81d FLD float ptr [EBP + 0x74]
006ab820 PUSH EAX
006ab821 PUSH ECX
006ab822 FSTP float ptr [ESP]
006ab825 PUSH 0x0
006ab827 JMP 0x006ab8e0
006ab82c CMP byte ptr [EBX + 0x378],0x0
006ab833 JZ 0x006ab89f
006ab835 PUSH dword ptr [EBP + 0x38]
006ab838 LEA ECX,[EBP + 0x2c]
006ab83b CALL 0x0044e15a
006ab840 FLDZ
006ab842 FCOM float ptr [EBP + 0x30]
006ab845 FNSTSW AX
006ab847 TEST AH,0x5
006ab84a JP 0x006ab859
006ab84c LEA ECX,[EBP + 0x2c]
006ab84f FSTP float ptr [EBP + 0x30]
006ab852 CALL 0x004975df
006ab857 JMP 0x006ab85b
006ab859 FSTP ST0
006ab85b MOV ECX,dword ptr [EBX + 0x1a8]
006ab861 MOV EAX,dword ptr [ECX]
006ab863 CALL dword ptr [EAX + 0x230]
006ab869 FSTP float ptr [EBP + 0x70]
006ab86c FLD float ptr [EBP + 0x2c]
006ab86f MOV ESI,dword ptr [EDI]
006ab871 FMUL float ptr [EBP + 0x70]
006ab874 LEA EAX,[EBP + 0x4]
006ab877 PUSH EAX
006ab878 ADD ESI,0xa4
006ab87e FSTP float ptr [EBP + 0x4]
006ab881 FLD float ptr [EBP + 0x30]
006ab884 FMUL float ptr [EBP + 0x70]
006ab887 FSTP float ptr [EBP + 0x8]
006ab88a FLD float ptr [EBP + 0x34]
006ab88d FMUL float ptr [EBP + 0x70]
006ab890 FSTP float ptr [EBP + 0xc]
006ab893 CALL 0x0084f4ff
006ab898 PUSH EAX
006ab899 MOV ECX,EDI
006ab89b CALL dword ptr [ESI]
006ab89d JMP 0x006ab8e7
006ab89f MOV ESI,dword ptr [EBP + 0x70]
006ab8a2 MOV EAX,dword ptr [ESI]
006ab8a4 MOV ECX,ESI
006ab8a6 CALL dword ptr [EAX + 0xc4]
006ab8ac MOV EDI,EAX
006ab8ae MOV EAX,dword ptr [ESI]
006ab8b0 MOV ECX,ESI
006ab8b2 CALL dword ptr [EAX + 0xc4]
006ab8b8 CMP EDI,EAX
006ab8ba JNZ 0x006ab8c1
006ab8bc FLDZ
006ab8be FSTP float ptr [EBP + 0x4c]
006ab8c1 FLD float ptr [EBP + 0x78]
006ab8c4 PUSH ECX
006ab8c5 FSTP float ptr [ESP]
006ab8c8 LEA EAX,[EBP + 0x4]
006ab8cb FLD float ptr [EBP + 0x4c]
006ab8ce PUSH EAX
006ab8cf PUSH ECX
006ab8d0 FSTP float ptr [ESP]
006ab8d3 LEA EAX,[EBP + 0x2c]
006ab8d6 FLD float ptr [EBP + 0x74]
006ab8d9 PUSH EAX
006ab8da PUSH ECX
006ab8db FSTP float ptr [ESP]
006ab8de PUSH 0x1
006ab8e0 MOV ECX,EBX
006ab8e2 CALL 0x006aa485
  CALL 006aa485
006ab8e7 FLD float ptr [0x00dee5b4]
  DATA 00dee5b4 u32=1153130496 f32=1499.0 f64=5.69722163E-315
006ab8ed SUB ESP,0xc
006ab8f0 FSTP float ptr [ESP + 0x8]
006ab8f4 FLD float ptr [0x00dee5b0]
  DATA 00dee5b0 u32=3300614144 f32=-1499.0 f64=1.2927483784367296E23
006ab8fa FSTP float ptr [ESP + 0x4]
006ab8fe FLD float ptr [EBP + 0x48]
006ab901 FDIV float ptr [EBP + 0x78]
006ab904 FSTP float ptr [EBP + 0x70]
006ab907 FLD float ptr [EBP + 0x70]
006ab90a FSTP float ptr [ESP]
006ab90d CALL 0x00406680
006ab912 FSTP float ptr [EBP + 0x70]
006ab915 FLDZ
006ab917 MOV ECX,dword ptr [EBX + 0x4c]
006ab91a FST float ptr [EBP + 0x2c]
006ab91d LEA EDX,[EBP + 0x2c]
006ab920 FLD float ptr [EBP + 0x70]
006ab923 PUSH EDX
006ab924 FSTP float ptr [EBP + 0x30]
006ab927 FSTP float ptr [EBP + 0x34]
006ab92a MOV EAX,dword ptr [ECX]
006ab92c CALL dword ptr [EAX + 0x6c]
006ab92f CMP byte ptr [EBP + 0x7f],0x0
006ab933 MOV byte ptr [EBP + 0x73],0x0
006ab937 JZ 0x006ab97b
006ab939 CMP dword ptr [EBX + 0x2a8],0x2
006ab940 JNZ 0x006ab97b
006ab942 FLDZ
006ab944 FCOMP float ptr [EBX + 0x454]
006ab94a FNSTSW AX
006ab94c TEST AH,0x1
006ab94f JNZ 0x006ab97b
006ab951 LEA ESI,[EBX + 0x1a8]
006ab957 MOV ECX,dword ptr [ESI]
006ab959 MOV EAX,dword ptr [ECX]
006ab95b MOV byte ptr [EBP + 0x73],0x1
006ab95f CALL dword ptr [EAX + 0x268]
006ab965 FSTP float ptr [EBX + 0x450]
006ab96b MOV ECX,dword ptr [ESI]
006ab96d MOV EAX,dword ptr [ECX]
006ab96f CALL dword ptr [EAX + 0x278]
006ab975 FSTP float ptr [EBX + 0x460]
006ab97b PUSH 0x28
006ab97d LEA ECX,[EBP + 0xfffffdc8]
006ab983 CALL 0x005182d1
006ab988 FCOMP float ptr [0x00d259c4]
006ab98e XOR ECX,ECX
006ab990 FNSTSW AX
006ab992 TEST AH,0x44
006ab995 JNP 0x006ab998
006ab997 INC ECX
006ab998 MOV AL,byte ptr [EBP + 0x73]
006ab99b OR AL,CL
006ab99d MOVZX EAX,AL
006ab9a0 PUSH EAX
006ab9a1 PUSH dword ptr [EBP + 0x10]
006ab9a4 MOV ECX,EBX
006ab9a6 CALL 0x006a8661
  CALL 006a8661
006ab9ab MOV ECX,EBX
006ab9ad CALL 0x006a7a42
  CALL 006a7a42
006ab9b2 CMP dword ptr [EBP],0x0
006ab9b6 JNZ 0x006abac5
006ab9bc ADD EBX,0x1fc
006ab9c2 MOV dword ptr [EBP + 0x70],0x3
006ab9c9 MOV ECX,dword ptr [EBX]
006ab9cb TEST ECX,ECX
006ab9cd JZ 0x006aba2b
006ab9cf CALL 0x0050e7ad
  CALL 0050e7ad
006ab9d4 TEST EAX,EAX
006ab9d6 JZ 0x006aba2b
006ab9d8 CMP byte ptr [EBP + 0x7f],0x0
006ab9dc JNZ 0x006aba0a
006ab9de CMP byte ptr [EBP + 0x10],0x0
006ab9e2 JNZ 0x006aba0a
006ab9e4 XOR CL,CL
006ab9e6 JMP 0x006aba0d
006ab9e8 MOV EAX,dword ptr [EBX + 0x2a8]
006ab9ee MOV byte ptr [EBX + 0x35c],0x0
006ab9f5 CMP EAX,dword ptr [EBX + 0x2ac]
006ab9fb JZ 0x006ab9ab
006ab9fd LEA ECX,[EBX + 0x19c]
006aba03 MOV EAX,dword ptr [ECX]
006aba05 CALL dword ptr [EAX + 0x48]
006aba08 JMP 0x006ab9ab
006aba0a XOR ECX,ECX
006aba0c INC ECX
006aba0d MOV EDX,dword ptr [EAX]
006aba0f PUSH ECX
006aba10 SUB ESP,0x118
006aba16 PUSH 0x46
006aba18 POP ECX
006aba19 MOV EDI,ESP
006aba1b LEA ESI,[EBP + 0xfffffdc8]
006aba21 MOVSD.REP ES:EDI,ESI
006aba23 MOV ECX,EAX
006aba25 CALL dword ptr [EDX + 0x108]
006aba2b ADD EBX,0x4
006aba2e DEC dword ptr [EBP + 0x70]
006aba31 JNZ 0x006ab9c9
006aba33 JMP 0x006abac5
006aba38 PUSH 0x4
006aba3a LEA ECX,[EBP + 0xfffffdc8]
006aba40 CALL 0x005182d1
006aba45 MOV EAX,[0x0111e3c4]
006aba4a FMUL float ptr [EAX]
006aba4c PUSH 0x5
006aba4e LEA ECX,[EBP + 0xfffffdc8]
006aba54 FSTP float ptr [EBP + 0x70]
006aba57 CALL 0x005182d1
006aba5c MOV EAX,[0x0111e3c8]
006aba61 FMUL float ptr [EAX]
006aba63 PUSH ECX
006aba64 LEA ECX,[EBP + 0x70]
006aba67 FSTP float ptr [EBP + 0x78]
006aba6a FLD float ptr [0x00d7218c]
006aba70 FSTP float ptr [ESP]
006aba73 CALL 0x006ae15d
006aba78 FLD float ptr [0x00d7218c]
006aba7e PUSH ECX
006aba7f LEA ECX,[EBP + 0x78]
006aba82 FSTP float ptr [ESP]
006aba85 CALL 0x006ae15d
006aba8a FLDZ
006aba8c FST float ptr [EBX + 0x350]
006aba92 LEA EAX,[EBX + 0x2b8]
006aba98 FST float ptr [EBX + 0x354]
006aba9e MOV ECX,EBX
006abaa0 FST float ptr [EBX + 0x29c]
006abaa6 FSTP float ptr [EBX + 0x2c0]
006abaac FLD float ptr [EBP + 0x70]
006abaaf FADD float ptr [EAX]
006abab1 FSTP float ptr [EAX]
006abab3 LEA EAX,[EBX + 0x2b0]
006abab9 FLD float ptr [EBP + 0x78]
006ababc FADD float ptr [EAX]
006ababe FSTP float ptr [EAX]
006abac0 CALL 0x006a8e56
006abac5 MOV ECX,dword ptr [EBP + -0xc]
006abac8 MOV dword ptr FS:[0x0],ECX
  DATA ffdff000 u32=0 f32=0.0 f64=0.0
006abacf POP ECX
006abad0 POP EDI
006abad1 POP ESI
006abad2 POP EBX
006abad3 ADD EBP,0x68
006abad6 LEAVE
006abad7 RET 0x10
