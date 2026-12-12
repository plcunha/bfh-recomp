// 0092b1f7 thunk_FUN_0092c2ac [[0092b1f7, 0092b1fb]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void thunk_FUN_0092c2ac(void)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined4 uVar4;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  if ((int *)extraout_ECX[0xd] != (int *)0x0) {
    (**(code **)(*(int *)extraout_ECX[0xd] + 0xf4))(extraout_ECX);
  }
  while (iVar2 = (**(code **)(*extraout_ECX + 0xec))(), iVar2 != 0) {
    (**(code **)(*extraout_ECX + 0xec))();
    FUN_0092c2ac();
  }
  if ((extraout_ECX[5] & 0x200U) == 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e124);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e1a8);
    piVar1 = (int *)extraout_ECX[9];
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar3 = FUN_00864e67(5,unaff_EBP + -0x44,0x31a,unaff_EBP + -0x28);
    iVar2 = *piVar1;
    *(undefined1 *)(unaff_EBP + -4) = 2;
    uVar4 = (**(code **)(iVar2 + 0x28))();
    uVar4 = thunk_FUN_00402f3a(iVar3 + 0x40,&UNK_00e9dff4,uVar4);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar4);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  (**(code **)(*extraout_ECX + 0x54))(1,0x17e18);
  (**(code **)(*extraout_ECX + 8))();
  return;
}


