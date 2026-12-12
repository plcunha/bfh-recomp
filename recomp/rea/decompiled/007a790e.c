// 007a790e FUN_007a790e [[007a790e, 007a799c]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_007a790e(void)

{
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  FUN_00658e8f();
  (**(code **)(*extraout_ECX + 0x19c))();
  if (*(char *)((int)extraout_ECX + 0x25d) != '\0') {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e44e1c);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e44e38);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_00864e67(5,unaff_EBP + -0x44,0x6e,unaff_EBP + -0x28);
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  return;
}


