// 0092c8a7 FUN_0092c8a7 [[0092c8a7, 0092c8d7] [0092c8de, 0092c99e] [0092c9a1, 0092cacf]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0092c8a7(void)

{
  int *piVar1;
  int *piVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  undefined4 uVar6;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(500);
  piVar1 = *(int **)(unaff_EBP + 8);
  *(int **)(unaff_EBP + -0x10) = extraout_ECX;
  piVar2 = extraout_ECX;
  while (piVar2 != (int *)0x0) {
    if (*(int *)(*(int *)(unaff_EBP + -0x10) + 0x24) == piVar1[9]) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e568);
      *(undefined4 *)(unaff_EBP + -4) = 0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e598);
      piVar2 = (int *)piVar1[9];
      *(undefined1 *)(unaff_EBP + -4) = 1;
      uVar6 = FUN_00864e67(5,unaff_EBP + -0x80,0x43f,unaff_EBP + -100);
      *(undefined4 *)(unaff_EBP + 8) = uVar6;
      iVar5 = *piVar2;
      *(undefined1 *)(unaff_EBP + -4) = 2;
      uVar6 = (**(code **)(iVar5 + 0x28))();
      uVar6 = thunk_FUN_00402f3a(*(int *)(unaff_EBP + 8) + 0x40,&UNK_00e9e520,uVar6);
      ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                (uVar6);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    piVar2 = *(int **)(*(int *)(unaff_EBP + -0x10) + 0x34);
    *(int **)(unaff_EBP + -0x10) = piVar2;
  }
  cVar4 = (**(code **)(*extraout_ECX + 0x38))();
  if (cVar4 == '\0') {
    cVar4 = (**(code **)(*extraout_ECX + 0x38))();
    if (cVar4 != '\0') {
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
  }
  else {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e644);
    *(undefined4 *)(unaff_EBP + -4) = 3;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e660);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    iVar5 = FUN_00864e67(5,unaff_EBP + -0x2c,0x443,unaff_EBP + -0x48);
    *(undefined1 *)(unaff_EBP + -4) = 5;
    thunk_FUN_00402f3a(iVar5 + 0x40,&UNK_00e9e600);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 3;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  (**(code **)(*_DAT_011d6a30 + 0x18))(piVar1);
  (**(code **)(*piVar1 + 0x168))(extraout_ECX);
  if ((int *)extraout_ECX[0xf] == (int *)0x0) {
    extraout_ECX[5] = extraout_ECX[5] | 0x800000;
    extraout_ECX[0xf] = (int)piVar1;
  }
  else {
    (**(code **)(*(int *)extraout_ECX[0xf] + 0x160))(piVar1);
  }
  if ((*(byte *)(extraout_ECX + 5) & 8) != 0) {
    (**(code **)(*piVar1 + 0x54))(0x10,0);
  }
  if ((piVar1[5] & 0x400U) != 0) {
    (**(code **)(*_DAT_0120027c + 0x10c))(piVar1);
  }
  (**(code **)(*piVar1 + 0x54))(0,0x8000);
  iVar5 = *piVar1;
  uVar6 = FUN_00851232();
  (**(code **)(iVar5 + 0xe8))(uVar6);
  FUN_0091cb1d();
  FUN_0092b39a();
  if ((int *)piVar1[0x13] != (int *)0x0) {
    (**(code **)(*(int *)piVar1[0x13] + 0x148))(1);
  }
  if ((int *)piVar1[0x14] != (int *)0x0) {
    (**(code **)(*(int *)piVar1[0x14] + 0x1c))();
  }
  return;
}


