006aa485 PUSH 0x138
006aa48a MOV EAX,0xc39518
  DATA 00c39518 u32=136598667 f32=4.9451335E-34 f64=-1.8821112971819432E-255
006aa48f CALL 0x008adf27
  CALL 008adf27
006aa494 MOV ESI,ECX
006aa496 LEA ECX,[ESI + 0x194]
006aa49c MOV EAX,dword ptr [ECX]
006aa49e CALL dword ptr [EAX + 0x120]
006aa4a4 TEST AL,AL
006aa4a6 JNZ 0x006aa4b0
006aa4a8 CMP byte ptr [ESI + 0x35c],AL
006aa4ae JZ 0x006aa4b5
006aa4b0 FLDZ
006aa4b2 FSTP float ptr [EBP + 0x14]
006aa4b5 PUSH 0x7
006aa4b7 MOV ECX,ESI
006aa4b9 CALL 0x006aa2b5
  CALL 006aa2b5
006aa4be FSTP float ptr [EBP + -0x10]
006aa4c1 FLD float ptr [ESI + 0x364]
006aa4c7 FLD float ptr [ESI + 0x368]
006aa4cd FCOMPP
006aa4cf FNSTSW AX
006aa4d1 TEST AH,0x41
006aa4d4 JNZ 0x006aa504
006aa4d6 FLD float ptr [ESI + 0x364]
006aa4dc LEA EAX,[ESI + 0x36c]
006aa4e2 FADD float ptr [EBP + 0x1c]
006aa4e5 FSTP float ptr [EBP + 0x1c]
006aa4e8 FLD float ptr [EBP + 0x1c]
006aa4eb FSTP float ptr [ESI + 0x364]
006aa4f1 FLD float ptr [EBP + -0x10]
006aa4f4 FSUB float ptr [EAX]
006aa4f6 FMUL float ptr [EBP + 0x1c]
006aa4f9 FDIV float ptr [ESI + 0x368]
006aa4ff FADD float ptr [EAX]
006aa501 FSTP float ptr [EBP + -0x10]
006aa504 CMP byte ptr [EBP + 0x8],0x0
006aa508 FLDZ
006aa50a FST float ptr [EBP + -0x2c]
006aa50d JZ 0x006aa552
006aa50f FCOM float ptr [ESI + 0x320]
006aa515 FNSTSW AX
006aa517 TEST AH,0x41
006aa51a JNZ 0x006aa552
006aa51c FCOM float ptr [ESI + 0x324]
006aa522 FNSTSW AX
006aa524 TEST AH,0x5
006aa527 JP 0x006aa552
006aa529 MOV ECX,dword ptr [ESI + 0x1a8]
006aa52f FSTP ST0
006aa531 MOV EAX,dword ptr [ECX]
006aa533 CALL dword ptr [EAX + 0x250]
006aa539 FLD float ptr [ESI + 0x324]
006aa53f FMUL double ptr [0x00d2b030]
  DATA 00d2b030 u32=0 f32=0.0 f64=0.5
006aa545 FMULP
006aa547 FSTP float ptr [EBP + -0x2c]
006aa54a FLD float ptr [EBP + -0x2c]
006aa54d FSTP float ptr [EBP + -0x10]
006aa550 FLDZ
006aa552 FCOMP float ptr [EBP + 0xc]
006aa555 MOV ECX,dword ptr [ESI + 0x1a8]
006aa55b FNSTSW AX
006aa55d TEST AH,0x44
006aa560 MOV EAX,dword ptr [ECX]
006aa562 JP 0x006aa56c
006aa564 CALL dword ptr [EAX + 0x228]
006aa56a JMP 0x006aa572
006aa56c CALL dword ptr [EAX + 0x224]
006aa572 FSTP float ptr [EBP + 0x1c]
006aa575 LEA EBX,[ESI + 0x2a4]
006aa57b FLD float ptr [EBP + 0xc]
006aa57e PUSH ECX
006aa57f FSUB float ptr [EBX]
006aa581 MOV ECX,EBX
006aa583 FMUL float ptr [EBP + 0x1c]
006aa586 FADD float ptr [EBX]
006aa588 FSTP float ptr [EBX]
006aa58a FLD float ptr [0x00d7218c]
  DATA 00d7218c u32=981668463 f32=0.001 f64=-5.0291320841942884E26
006aa590 FSTP float ptr [ESP]
006aa593 CALL 0x006ae15d
  CALL 006ae15d
006aa598 FLDZ
006aa59a MOV ECX,dword ptr [ESI + 0x1a8]
006aa5a0 FCOMP float ptr [EBP + 0x14]
006aa5a3 FNSTSW AX
006aa5a5 TEST AH,0x44
006aa5a8 MOV EAX,dword ptr [ECX]
006aa5aa JP 0x006aa5b4
006aa5ac CALL dword ptr [EAX + 0x228]
006aa5b2 JMP 0x006aa5ba
006aa5b4 CALL dword ptr [EAX + 0x224]
006aa5ba FSTP float ptr [EBP + 0x1c]
006aa5bd LEA EDI,[ESI + 0x2a0]
006aa5c3 FLD float ptr [EBP + 0x14]
006aa5c6 PUSH ECX
006aa5c7 FSUB float ptr [EDI]
006aa5c9 MOV ECX,EDI
006aa5cb FMUL float ptr [EBP + 0x1c]
006aa5ce FADD float ptr [EDI]
006aa5d0 FSTP float ptr [EDI]
006aa5d2 FLD float ptr [0x00d7218c]
006aa5d8 FSTP float ptr [ESP]
006aa5db CALL 0x006ae15d
006aa5e0 MOV EAX,dword ptr [EBP + 0x18]
006aa5e3 FLD float ptr [EDI]
006aa5e5 FSTP float ptr [EBP + 0x14]
006aa5e8 FLD float ptr [EAX]
006aa5ea FMUL float ptr [EBP + 0x14]
006aa5ed FSTP float ptr [EBP + 0x1c]
006aa5f0 FLD float ptr [EAX + 0x4]
006aa5f3 FMUL float ptr [EBP + 0x14]
006aa5f6 FSTP float ptr [EBP + -0x40]
006aa5f9 FLD float ptr [EAX + 0x8]
006aa5fc MOV EAX,dword ptr [EBP + 0x10]
006aa5ff FMUL float ptr [EBP + 0x14]
006aa602 FSTP float ptr [EBP + -0x3c]
006aa605 FLD float ptr [EBX]
006aa607 FSTP float ptr [EBP + 0x14]
006aa60a FLD float ptr [EAX]
006aa60c FMUL float ptr [EBP + 0x14]
006aa60f FSTP float ptr [EBP + 0xc]
006aa612 FLD float ptr [EAX + 0x4]
006aa615 FMUL float ptr [EBP + 0x14]
006aa618 FSTP float ptr [EBP + 0x18]
006aa61b FLD float ptr [EAX + 0x8]
006aa61e FMUL float ptr [EBP + 0x14]
006aa621 FSTP float ptr [EBP + 0x14]
006aa624 FLD float ptr [EBP + 0xc]
006aa627 FADD float ptr [EBP + 0x1c]
006aa62a FSTP float ptr [EBP + 0xc]
006aa62d FLD float ptr [EBP + 0x18]
006aa630 FADD float ptr [EBP + -0x40]
006aa633 FSTP float ptr [EBP + 0x1c]
006aa636 FLD float ptr [EBP + 0x14]
006aa639 FADD float ptr [EBP + -0x3c]
006aa63c FSTP float ptr [EBP + 0x14]
006aa63f FLD float ptr [EBP + 0xc]
006aa642 FSTP float ptr [EBP + -0x28]
006aa645 FLD float ptr [EBP + 0x1c]
006aa648 FSTP float ptr [EBP + -0x24]
006aa64b FLD float ptr [EBP + 0x14]
006aa64e FSTP float ptr [EBP + -0x20]
006aa651 FLD float ptr [EBX]
006aa653 FLD float ptr [EDI]
006aa655 FLD ST0
006aa657 FMULP
006aa659 FLD ST1
006aa65b FMULP ST2
006aa65d FADDP
006aa65f FSTP float ptr [EBP + 0x14]
006aa662 FLD float ptr [EBP + 0x14]
006aa665 CALL 0x008ae842
  CALL 008ae842
006aa66a FSTP float ptr [EBP + 0x14]
006aa66d FLD float ptr [EBP + 0x14]
006aa670 FSTP float ptr [EBP + 0x14]
006aa673 FLD1
006aa675 FCOMP float ptr [EBP + 0x14]
006aa678 FNSTSW AX
006aa67a TEST AH,0x5
006aa67d JP 0x006aa698
006aa67f FLD float ptr [EBP + 0x14]
006aa682 PUSH ECX
006aa683 FLD1
006aa685 LEA ECX,[EBP + -0x28]
006aa688 FDIVRP
006aa68a FSTP float ptr [EBP + 0x14]
006aa68d FLD float ptr [EBP + 0x14]
006aa690 FSTP float ptr [ESP]
006aa693 CALL 0x004975a8
  CALL 004975a8
006aa698 MOV EDI,dword ptr [ESI + 0x50]
006aa69b TEST EDI,EDI
006aa69d JNZ 0x006aa726
006aa6a3 PUSH 0xdee018
  DATA 00dee018 u32=1886610802 f32=3.0130999E29 f64=5.039427920807747E180
006aa6a8 LEA ECX,[EBP + -0x68]
006aa6ab CALL dword ptr [0x012b9514]
  DATA 012b9514 u32=15442522 f32=2.1639582E-38 f64=3.148323065532198E-304
006aa6b1 AND dword ptr [EBP + -0x4],EDI
006aa6b4 PUSH 0xdee028
  DATA 00dee028 u32=1834760803 f32=4.2598305E27 f64=3.557092828737409E180
006aa6b9 LEA ECX,[EBP + 0xffffff7c]
006aa6bf CALL dword ptr [0x012b9514]
006aa6c5 LEA EAX,[EBP + -0x68]
006aa6c8 PUSH EAX
006aa6c9 PUSH 0xfa6
006aa6ce LEA EAX,[EBP + 0xffffff7c]
006aa6d4 PUSH EAX
006aa6d5 PUSH 0x5
006aa6d7 LEA ECX,[EBP + 0xfffffebc]
006aa6dd MOV byte ptr [EBP + -0x4],0x1
006aa6e1 CALL 0x00864e67
  CALL 00864e67
006aa6e6 ADD EAX,0x40
006aa6e9 PUSH 0xdedfdc
  DATA 00dedfdc u32=1684827987 f32=1.7445813E22 f64=2.195274813563563E-152
006aa6ee PUSH EAX
006aa6ef MOV byte ptr [EBP + -0x4],0x2
006aa6f3 CALL 0x004010d2
  CALL 004010d2
006aa6f8 POP ECX
006aa6f9 POP ECX
006aa6fa LEA ECX,[EBP + 0xfffffebc]
006aa700 MOV byte ptr [EBP + -0x4],0x1
006aa704 CALL 0x0086527b
  CALL 0086527b
006aa709 LEA ECX,[EBP + 0xffffff7c]
006aa70f MOV byte ptr [EBP + -0x4],0x0
006aa713 CALL dword ptr [0x012b9510]
  DATA 012b9510 u32=15442448 f32=2.1639479E-38 f64=3.1481909517718192E-304
006aa719 OR dword ptr [EBP + -0x4],0xffffffff
006aa71d LEA ECX,[EBP + -0x68]
006aa720 CALL dword ptr [0x012b9510]
006aa726 CMP byte ptr [EBP + 0x8],0x0
006aa72a JNZ 0x006aa786
006aa72c FLD float ptr [EBP + -0x28]
006aa72f MOV ECX,dword ptr [ESI + 0x1a8]
006aa735 FMUL float ptr [EBP + -0x10]
006aa738 MOV EAX,dword ptr [ECX]
006aa73a FSTP float ptr [EBP + -0x1c]
006aa73d FLD float ptr [EBP + -0x24]
006aa740 FMUL float ptr [EBP + -0x10]
006aa743 FSTP float ptr [EBP + -0x18]
006aa746 FLD float ptr [EBP + -0x20]
006aa749 FMUL float ptr [EBP + -0x10]
006aa74c FSTP float ptr [EBP + -0x14]
006aa74f CALL dword ptr [EAX + 0x218]
006aa755 MOV EAX,dword ptr [EDI]
006aa757 FSTP float ptr [EBP + 0x8]
006aa75a FLD float ptr [EBP + -0x1c]
006aa75d LEA ECX,[EBP + -0x28]
006aa760 FMUL float ptr [EBP + 0x8]
006aa763 PUSH ECX
006aa764 MOV ECX,EDI
006aa766 FSTP float ptr [EBP + -0x28]
006aa769 FLD float ptr [EBP + -0x18]
006aa76c FMUL float ptr [EBP + 0x8]
006aa76f FSTP float ptr [EBP + -0x24]
006aa772 FLD float ptr [EBP + -0x14]
006aa775 FMUL float ptr [EBP + 0x8]
006aa778 FSTP float ptr [EBP + -0x20]
006aa77b CALL dword ptr [EAX + 0x84]
006aa781 JMP 0x006aa8ac
006aa786 FLDZ
006aa788 FCOM float ptr [ESI + 0x320]
006aa78e FNSTSW AX
006aa790 TEST AH,0x41
006aa793 JNZ 0x006aa8aa
006aa799 FCOMP float ptr [ESI + 0x324]
006aa79f FNSTSW AX
006aa7a1 TEST AH,0x5
006aa7a4 JP 0x006aa8ac
006aa7aa MOV ECX,dword ptr [ESI + 0x4c]
006aa7ad MOV EAX,dword ptr [ECX]
006aa7af CALL dword ptr [EAX + 0x58]
006aa7b2 PUSH EAX
006aa7b3 LEA ECX,[EBP + -0x1c]
006aa7b6 CALL 0x0044e15a
  CALL 0044e15a
006aa7bb FLD float ptr [EBP + -0x18]
006aa7be FSTP float ptr [EBP + 0xc]
006aa7c1 LEA ECX,[EBP + -0x1c]
006aa7c4 FLDZ
006aa7c6 FSTP float ptr [EBP + -0x18]
006aa7c9 CALL 0x0048f7f6
  CALL 0048f7f6
006aa7ce CALL 0x008ae842
006aa7d3 FSTP float ptr [EBP + 0x8]
006aa7d6 FLD float ptr [EBP + 0x8]
006aa7d9 MOV ECX,dword ptr [ESI + 0x1a8]
006aa7df MOV EAX,dword ptr [ECX]
006aa7e1 FSTP float ptr [EBP + 0x14]
006aa7e4 FLD float ptr [EBP + -0x28]
006aa7e7 MOV EDI,dword ptr [ESI + 0x4c]
006aa7ea FMUL float ptr [EBP + -0x10]
006aa7ed FSTP float ptr [EBP + -0x1c]
006aa7f0 FLD float ptr [EBP + -0x10]
006aa7f3 FMUL double ptr [0x00d2b190]
  DATA 00d2b190 u32=0 f32=0.0 f64=0.0
006aa7f9 FSTP float ptr [EBP + -0x18]
006aa7fc FLD float ptr [EBP + -0x20]
006aa7ff FMUL float ptr [EBP + -0x10]
006aa802 FSTP float ptr [EBP + -0x14]
006aa805 CALL dword ptr [EAX + 0x218]
006aa80b FSTP float ptr [EBP + 0x8]
006aa80e LEA ECX,[EBP + -0x4c]
006aa811 FLD float ptr [EBP + -0x1c]
006aa814 PUSH ECX
006aa815 FMUL float ptr [EBP + 0x8]
006aa818 MOV ECX,EDI
006aa81a FSTP float ptr [EBP + -0x4c]
006aa81d FLD float ptr [EBP + -0x18]
006aa820 FMUL float ptr [EBP + 0x8]
006aa823 FSTP float ptr [EBP + -0x48]
006aa826 FLD float ptr [EBP + -0x14]
006aa829 FMUL float ptr [EBP + 0x8]
006aa82c FSTP float ptr [EBP + -0x44]
006aa82f MOV EAX,dword ptr [EDI]
006aa831 CALL dword ptr [EAX + 0x60]
006aa834 MOV ECX,dword ptr [ESI + 0x4c]
006aa837 MOV EAX,dword ptr [ECX]
006aa839 CALL dword ptr [EAX + 0x58]
006aa83c PUSH EAX
006aa83d LEA ECX,[EBP + -0x38]
006aa840 CALL 0x0044e15a
006aa845 FLDZ
006aa847 LEA ECX,[EBP + -0x38]
006aa84a FSTP float ptr [EBP + -0x34]
006aa84d CALL 0x0048f7f6
006aa852 CALL 0x008ae842
006aa857 FSTP float ptr [EBP + 0x8]
006aa85a FLD float ptr [EBP + 0x8]
006aa85d FSTP float ptr [EBP + 0x8]
006aa860 FLD float ptr [EBP + 0x14]
006aa863 FLD float ptr [EBP + -0x2c]
006aa866 FCOMPP
006aa868 FNSTSW AX
006aa86a TEST AH,0x5
006aa86d JP 0x006aa8ac
006aa86f FLD float ptr [EBP + 0x8]
006aa872 FLD float ptr [EBP + 0x14]
006aa875 FCOMPP
006aa877 FNSTSW AX
006aa879 TEST AH,0x5
006aa87c JP 0x006aa8ac
006aa87e FLD float ptr [EBP + 0x14]
006aa881 PUSH ECX
006aa882 FDIV float ptr [EBP + 0x8]
006aa885 LEA ECX,[EBP + -0x38]
006aa888 FSTP float ptr [EBP + 0x8]
006aa88b FLD float ptr [EBP + 0x8]
006aa88e FSTP float ptr [ESP]
006aa891 CALL 0x004975a8
006aa896 FLD float ptr [EBP + 0xc]
006aa899 MOV ECX,dword ptr [ESI + 0x4c]
006aa89c FSTP float ptr [EBP + -0x34]
006aa89f MOV EAX,dword ptr [ECX]
006aa8a1 LEA EDX,[EBP + -0x38]
006aa8a4 PUSH EDX
006aa8a5 CALL dword ptr [EAX + 0x5c]
006aa8a8 JMP 0x006aa8ac
006aa8aa FSTP ST0
006aa8ac CALL 0x008adfff
  CALL 008adfff
006aa8b1 RET 0x18
