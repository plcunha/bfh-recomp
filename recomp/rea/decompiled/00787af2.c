// 00787af2 FUN_00787af2 [[00787af2, 00787b63]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int FUN_00787af2(void)

{
  int iVar1;
  int *piVar2;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  iVar1 = (**(code **)(*extraout_ECX + 0xc0))();
  if (iVar1 != 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e36fa8);
    iVar1 = *_DAT_011df160;
    *(undefined4 *)(unaff_EBP + -4) = 0;
    piVar2 = (int *)(**(code **)(iVar1 + 0x48))(unaff_EBP + -0x28);
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    if ((piVar2 != (int *)0x0) && (iVar1 = (**(code **)(*piVar2 + 0x20))(), iVar1 != 0)) {
      piVar2 = (int *)(**(code **)(*piVar2 + 0x20))();
      iVar1 = (**(code **)(*piVar2 + 0x34))();
      return iVar1;
    }
  }
  return extraout_ECX[0x19];
}


