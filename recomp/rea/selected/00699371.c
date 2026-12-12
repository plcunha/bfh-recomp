// 00699371 FUN_00699371 [[00699371, 006993c8]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_00699371(void)

{
  int *piVar1;
  int iVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x20);
  *(undefined4 *)(unaff_EBP + -0x10) = 10;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00de7f18);
  iVar2 = *DAT_011df15c;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar1 = (int *)(**(code **)(iVar2 + 0x10))(unaff_EBP + -0x2c,unaff_EBP + -0x10);
  iVar2 = *piVar1;
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  if (iVar2 == 0) {
    iVar2 = *(int *)(extraout_ECX + 0x14);
  }
  return iVar2;
}


