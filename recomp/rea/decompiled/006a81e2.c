// 006a81e2 FUN_006a81e2 [[006a81e2, 006a8223] [006a8229, 006a82d7]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_006a81e2(void)

{
  int *piVar1;
  code *pcVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0xfc);
  *(int *)(unaff_EBP + -0x10) = extraout_ECX;
  piVar1 = *(int **)(extraout_ECX + 0x24);
  if (piVar1 != (int *)0x0) {
    iVar3 = (**(code **)(*piVar1 + 0x88))();
    if (*(int *)(iVar3 + 0x14) == 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dedbf0);
      *(undefined4 *)(unaff_EBP + -4) = 0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dedc48);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      iVar4 = FUN_00864e67(5,unaff_EBP + -0x2c,0xdfb,unaff_EBP + -0x48);
      iVar3 = *piVar1;
      *(undefined1 *)(unaff_EBP + -4) = 2;
      uVar5 = (**(code **)(iVar3 + 0x28))();
      uVar5 = thunk_FUN_00402f3a(iVar4 + 0x40,&UNK_00dedbbc,uVar5);
      ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                (uVar5);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    else {
      iVar3 = (**(code **)(*piVar1 + 0x88))();
      if (*(int *)(iVar3 + 0x14) == 0) {
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
    }
    iVar3 = (**(code **)(*piVar1 + 0x88))();
    if (*(int *)(iVar3 + 0x14) != 0) {
      FUN_0092f975();
    }
  }
  return;
}


