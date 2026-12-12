// 0078b196 FUN_0078b196 [[0078b196, 0078b1df]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

float10 FUN_0078b196(void)

{
  int iVar1;
  int *extraout_ECX;
  int unaff_EBP;
  float10 fVar2;
  
  FUN_008adf27(0x20);
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e39710);
  iVar1 = *extraout_ECX;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  fVar2 = (float10)(**(code **)(iVar1 + 0x34))(unaff_EBP + -0x2c,0);
  *(float *)(unaff_EBP + -0x10) = (float)fVar2;
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return (float10)*(float *)(unaff_EBP + -0x10);
}


