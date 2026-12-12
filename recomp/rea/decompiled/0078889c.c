// 0078889c FUN_0078889c [[0078889c, 0078890f]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_0078889c(void)

{
  int iVar1;
  int *piVar2;
  undefined4 *puVar3;
  undefined4 uVar4;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  iVar1 = (**(code **)(*extraout_ECX + 0xc0))();
  if ((iVar1 != 0) && (piVar2 = (int *)FUN_007887e5(), -1 < *piVar2)) {
    puVar3 = (undefined4 *)FUN_007887e5();
    return *puVar3;
  }
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e381d8);
  uVar4 = _DAT_00d2b170;
  iVar1 = *extraout_ECX;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  (**(code **)(iVar1 + 0x34))(unaff_EBP + -0x28,uVar4);
  uVar4 = FUN_008ae610();
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return uVar4;
}


