// 006a83e6 FUN_006a83e6 [[006a83e6, 006a8503]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_006a83e6(void)

{
  char cVar1;
  int iVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xf8);
  iVar2 = *(int *)(extraout_ECX + 0x2a8);
  if (iVar2 == 0) {
    cVar1 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x120))();
    if (cVar1 == '\0') {
      cVar1 = FUN_006a615c();
      *(uint *)(extraout_ECX + 0x360) = 3 - (uint)(cVar1 != '\0');
    }
    else {
      *(undefined4 *)(extraout_ECX + 0x360) = 4;
    }
  }
  else if (iVar2 == 1) {
    *(undefined4 *)(extraout_ECX + 0x360) = 1;
  }
  else if (iVar2 == 2) {
    *(undefined4 *)(extraout_ECX + 0x360) = 0;
  }
  else if (iVar2 == 3) {
    cVar1 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x120))();
    *(uint *)(extraout_ECX + 0x360) = (cVar1 != '\0') + 5;
  }
  else {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dedf74);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dedf78);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar2 = FUN_00864e67(5,unaff_EBP + -0x44,0xf6e,unaff_EBP + -0x28);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar2 + 0x40,&UNK_00dedf64);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  return;
}


