// 00662e36 FUN_00662e36 [[00662e36, 00662e6c] [00662e72, 00662f11]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_00662e36(void)

{
  int iVar1;
  code *pcVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  iVar3 = *(int *)(unaff_EBP + 8);
  if ((iVar3 < 0) || (*(int *)(extraout_ECX + 0x10) - *(int *)(extraout_ECX + 0xc) >> 2 <= iVar3)) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dcd990);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dcd928);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar4 = FUN_00864e67(5,unaff_EBP + -0x44,0x5e,unaff_EBP + -0x28);
    iVar1 = *(int *)(extraout_ECX + -0x248);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    uVar5 = (**(code **)(iVar1 + 0x28))();
    uVar5 = thunk_FUN_00402f3a(iVar4 + 0x40,&UNK_00dcd90c,uVar5);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar5);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  else if (*(int *)(extraout_ECX + 0x10) - *(int *)(extraout_ECX + 0xc) >> 2 <= iVar3) {
    pcVar2 = (code *)swi(3);
    iVar3 = (*pcVar2)();
    return iVar3;
  }
  return *(int *)(*(int *)(extraout_ECX + 0xc) + iVar3 * 4) + 0x28;
}


