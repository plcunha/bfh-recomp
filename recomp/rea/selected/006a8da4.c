// 006a8da4 FUN_006a8da4 [[006a8da4, 006a8e55]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_006a8da4(void)

{
  int iVar1;
  int *piVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  piVar2 = *(int **)(**(int **)(extraout_ECX + 0x23c) + 0x10);
  if (piVar2 == (int *)0x0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec7f8);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec800);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar1 = FUN_00864e67(5,unaff_EBP + -0x44,0x603,unaff_EBP + -0x28);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar1 + 0x40,&UNK_00dec7dc);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  piVar2 = (int *)(**(code **)(*piVar2 + 0xc))(DAT_00e9958c);
  (**(code **)(*piVar2 + 0x78))();
  return;
}


