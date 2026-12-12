// 0078898c FUN_0078898c [[0078898c, 00788a0a]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint FUN_0078898c(void)

{
  undefined4 uVar1;
  int iVar2;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  iVar2 = (**(code **)(*extraout_ECX + 0xc0))();
  if ((iVar2 != 0) && (iVar2 = FUN_007887e5(), -1 < *(int *)(iVar2 + 8))) {
    iVar2 = FUN_007887e5();
    return *(uint *)(iVar2 + 8);
  }
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e381e0);
  uVar1 = _DAT_00d2b170;
  iVar2 = *extraout_ECX;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  (**(code **)(iVar2 + 0x34))(unaff_EBP + -0x28,uVar1);
  iVar2 = FUN_008ae610();
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return iVar2 >> 8 & 0xff;
}


