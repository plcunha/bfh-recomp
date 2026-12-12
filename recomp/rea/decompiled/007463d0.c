// 007463d0 FUN_007463d0 [[007463d0, 0074641c]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_007463d0(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  uVar1 = func_0x0072ec8b(*(undefined4 *)(unaff_EBP + 8));
  uVar2 = FUN_0072d91c(unaff_EBP + -0x28,*(undefined4 *)(unaff_EBP + 8));
  *(undefined4 *)(unaff_EBP + -4) = 0;
  (**(code **)(*(int *)(extraout_ECX + 0x248) + 0x10))(uVar2);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return uVar1;
}


