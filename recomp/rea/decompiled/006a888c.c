// 006a888c FUN_006a888c [[006a888c, 006a8933]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_006a888c(void)

{
  int iVar1;
  int iVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  iVar1 = *(int *)(unaff_EBP + 8);
  if (5 < iVar1) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dee174);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dee190);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar2 = FUN_00864e67(5,unaff_EBP + -0x44,0x1190,unaff_EBP + -0x28);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar2 + 0x40,&UNK_00dee154);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  return (iVar1 + 0x3f) * 0xc + *(int *)(extraout_ECX + 0x1a8);
}


