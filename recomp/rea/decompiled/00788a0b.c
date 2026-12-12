// 00788a0b FUN_00788a0b [[00788a0b, 00788a80]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_00788a0b(void)

{
  int iVar1;
  undefined4 uVar2;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  iVar1 = (**(code **)(*extraout_ECX + 0xc0))();
  if ((iVar1 != 0) && (iVar1 = FUN_007887e5(), -1 < *(int *)(iVar1 + 0x10))) {
    iVar1 = FUN_007887e5();
    return *(undefined4 *)(iVar1 + 0x10);
  }
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e381e4);
  uVar2 = _DAT_00d2b170;
  iVar1 = *extraout_ECX;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  (**(code **)(iVar1 + 0x34))(unaff_EBP + -0x28,uVar2);
  uVar2 = FUN_008ae610();
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return uVar2;
}


