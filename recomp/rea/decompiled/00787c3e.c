// 00787c3e FUN_00787c3e [[00787c3e, 00787cf6]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_00787c3e(void)

{
  char cVar1;
  int *piVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined4 uVar5;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x20);
  if (*(int *)(extraout_ECX + 0x68) != 0) goto LAB_00787cee;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38060);
  iVar4 = *_DAT_011df160;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar2 = (int *)(**(code **)(iVar4 + 0x48))(unaff_EBP + -0x2c);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  puVar3 = (undefined4 *)(**(code **)(*piVar2 + 0xa0))();
  cVar1 = (**(code **)*puVar3)();
  if (cVar1 == '\0') {
    iVar4 = FUN_0040329c(0xa4);
    *(int *)(unaff_EBP + -0x10) = iVar4;
    *(undefined4 *)(unaff_EBP + -4) = 4;
    if (iVar4 == 0) goto LAB_00787ce9;
    uVar5 = func_0x00793f7e(extraout_ECX);
  }
  else {
    iVar4 = FUN_0040329c(0x78);
    *(int *)(unaff_EBP + -0x10) = iVar4;
    *(undefined4 *)(unaff_EBP + -4) = 3;
    if (iVar4 == 0) {
LAB_00787ce9:
      uVar5 = 0;
    }
    else {
      uVar5 = (**(code **)(*piVar2 + 0xa0))();
      uVar5 = func_0x007b6536(extraout_ECX,uVar5);
    }
  }
  *(undefined4 *)(extraout_ECX + 0x68) = uVar5;
LAB_00787cee:
  return *(undefined4 *)(extraout_ECX + 0x68);
}


