// 0083186d FUN_0083186d [[0083186d, 0083192c]]

void FUN_0083186d(void)

{
  char cVar1;
  int iVar2;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x18);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  extraout_ECX[5] = 0;
  FUN_0083155b();
  iVar2 = Ordinal_23(2,2,0x11);
  extraout_ECX[5] = iVar2;
  if (iVar2 != -1) {
    if (*(short *)(unaff_EBP + -0x1e) == 0) {
LAB_008318e4:
      extraout_ECX[0x18] = (uint)*(ushort *)(unaff_EBP + -0x1e);
      iVar2 = Ordinal_2(extraout_ECX[5],unaff_EBP + -0x20,0x10);
      if (iVar2 == 0) {
        cVar1 = (**(code **)(*extraout_ECX + 0x30))(*(undefined4 *)(unaff_EBP + 0x24));
        if (cVar1 == '\0') {
          Ordinal_3(extraout_ECX[5]);
        }
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        goto LAB_00831925;
      }
    }
    else {
      *(undefined4 *)(unaff_EBP + -0x24) = 1;
      iVar2 = Ordinal_21(iVar2,0xffff,4,unaff_EBP + -0x24,4);
      if (iVar2 != -1) goto LAB_008318e4;
    }
    Ordinal_3(extraout_ECX[5]);
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
LAB_00831925:
  FUN_008ae013();
  return;
}


