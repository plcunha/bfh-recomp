// 0092b4d8 FUN_0092b4d8 [[0092b4d8, 0092b586]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_0092b4d8(void)

{
  int iVar1;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  iVar1 = *(int *)(unaff_EBP + 8);
  *(int *)(extraout_ECX + 0x30) = iVar1;
  if (iVar1 == 0) {
    *(undefined4 *)(extraout_ECX + 0x154) = 0;
  }
  else {
    if (*(int *)(extraout_ECX + 0x154) != 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9dd34);
      *(undefined4 *)(unaff_EBP + -4) = 0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9dd50);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      FUN_00864e67(5,unaff_EBP + -0x44,499,unaff_EBP + -0x28);
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    *(uint *)(extraout_ECX + 0x154) = *(uint *)(extraout_ECX + 0x14) & 0xcfc3ffdf | 0x40000000;
  }
  return;
}


