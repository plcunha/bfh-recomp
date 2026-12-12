// 006ac1d9 FUN_006ac1d9 [[006ac1d9, 006ac210] [006ac216, 006ac3ee]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_006ac1d9(void)

{
  code *pcVar1;
  int iVar2;
  undefined4 uVar3;
  int *piVar4;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1f8);
  piVar4 = (int *)(extraout_ECX + 0x19c);
  iVar2 = (**(code **)(*piVar4 + 0x38))();
  if (iVar2 == 0) {
    iVar2 = (**(code **)(*piVar4 + 0x38))();
    if (iVar2 != 0) {
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
  }
  else {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec2bc);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec2d0);
    iVar2 = *piVar4;
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar2 = (**(code **)(iVar2 + 0x38))();
    piVar4 = *(int **)(iVar2 + 0x24);
    *(undefined4 *)(unaff_EBP + -0x10) = *(undefined4 *)(extraout_ECX + 0x24);
    uVar3 = FUN_00864e67(5,unaff_EBP + -0x68,0x18c,unaff_EBP + -0x30);
    *(undefined4 *)(unaff_EBP + -0x14) = uVar3;
    iVar2 = *piVar4;
    *(undefined1 *)(unaff_EBP + -4) = 2;
    uVar3 = (**(code **)(iVar2 + 0x28))();
    uVar3 = (**(code **)(**(int **)(unaff_EBP + -0x10) + 0x28))(&UNK_00dec274,uVar3);
    uVar3 = thunk_FUN_00402f3a(*(int *)(unaff_EBP + -0x14) + 0x40,&UNK_00dec280,uVar3);
    uVar3 = ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                      (uVar3);
    uVar3 = thunk_FUN_00402f3a(uVar3);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar3);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  FUN_006abc54();
  if (*(int *)(extraout_ECX + 0x264) != 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec370);
    *(undefined4 *)(unaff_EBP + -4) = 3;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec378);
    piVar4 = *(int **)(*(int *)(extraout_ECX + 0x264) + 0x24);
    *(undefined4 *)(unaff_EBP + -0x14) = *(undefined4 *)(extraout_ECX + 0x24);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    uVar3 = FUN_00864e67(5,unaff_EBP + -0x84,399,unaff_EBP + -0x4c);
    *(undefined4 *)(unaff_EBP + -0x10) = uVar3;
    iVar2 = *piVar4;
    *(undefined1 *)(unaff_EBP + -4) = 5;
    uVar3 = (**(code **)(iVar2 + 0x28))();
    uVar3 = (**(code **)(**(int **)(unaff_EBP + -0x14) + 0x28))(&UNK_00dec334,uVar3);
    uVar3 = thunk_FUN_00402f3a(*(int *)(unaff_EBP + -0x10) + 0x40,&UNK_00dec33c,uVar3);
    uVar3 = ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                      (uVar3);
    uVar3 = thunk_FUN_00402f3a(uVar3);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar3);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 3;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  FUN_006a729e();
  FUN_006d42d8();
  iVar2 = *(int *)(extraout_ECX + 0x230);
  if (iVar2 == 0) {
    iVar2 = 0;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  if (iVar2 != 0) {
    iVar2 = *(int *)(extraout_ECX + 0x230);
    if (iVar2 == 0) {
      piVar4 = (int *)0x0;
    }
    else {
      piVar4 = *(int **)(iVar2 + 4);
    }
    (**(code **)(*piVar4 + 0x30))(1);
  }
  FUN_00781332();
  return;
}


