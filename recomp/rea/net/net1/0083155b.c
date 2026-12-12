// 0083155b FUN_0083155b [[0083155b, 008315d9]]

void FUN_0083155b(void)

{
  undefined2 uVar1;
  int iVar2;
  undefined4 uVar3;
  undefined4 extraout_ECX;
  undefined4 *extraout_EDX;
  int unaff_EBP;
  
  FUN_008adf90(0x24);
  *(undefined4 *)(unaff_EBP + -0x30) = extraout_ECX;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -4) = 0;
  *extraout_EDX = 0;
  extraout_EDX[1] = 0;
  extraout_EDX[2] = 0;
  extraout_EDX[3] = 0;
  FUN_008314ab(unaff_EBP + -0x30);
  if (*(int *)(unaff_EBP + -0x18) == 0) {
    extraout_EDX[1] = 0;
  }
  else {
    iVar2 = *(int *)(unaff_EBP + -0x28);
    if (*(uint *)(unaff_EBP + -0x14) < 0x10) {
      iVar2 = unaff_EBP + -0x28;
    }
    uVar3 = Ordinal_11(iVar2);
    extraout_EDX[1] = uVar3;
  }
  uVar3 = *(undefined4 *)(unaff_EBP + -0x30);
  *(undefined2 *)extraout_EDX = 2;
  uVar1 = Ordinal_9(uVar3);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  *(undefined2 *)((int)extraout_EDX + 2) = uVar1;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_008ae013();
  return;
}


