// 00789508 FUN_00789508 [[00789508, 00789727]]

void FUN_00789508(void)

{
  char cVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined4 uVar5;
  uint uVar6;
  int iVar7;
  int iVar8;
  int *extraout_ECX;
  int unaff_EBP;
  undefined *puVar9;
  
  FUN_008adf90(0x4c);
  *(int **)(unaff_EBP + -0x30) = extraout_ECX;
  piVar2 = (int *)FUN_00475a7c();
  piVar2 = (int *)(**(code **)(*piVar2 + 0x34))();
  piVar2 = (int *)(**(code **)(*piVar2 + 4))(*(undefined4 *)(unaff_EBP + 8));
  if (piVar2 == (int *)0x0) goto LAB_0078953a;
  cVar1 = (**(code **)(*extraout_ECX + 0x7c))();
  if (cVar1 == '\0') {
LAB_007895df:
    *(undefined4 *)(unaff_EBP + -0x44) = 0;
    *(undefined4 *)(unaff_EBP + -0x40) = 0;
    *(undefined4 *)(unaff_EBP + -0x3c) = 0;
    *(undefined4 *)(unaff_EBP + -4) = 4;
    iVar4 = FUN_007887e5();
    *(undefined4 *)(unaff_EBP + -0x18) = 0xffffffff;
    *(undefined4 *)(unaff_EBP + -0x14) = 0;
    *(int *)(unaff_EBP + -0x1c) = iVar4 + 0x1c;
    *(undefined **)(unaff_EBP + -0x20) = &UNK_00e39504;
    FUN_0078ccb3(unaff_EBP + -0x20);
    FUN_007887e5();
    uVar5 = FUN_00787dc1(6);
    *(undefined4 *)(unaff_EBP + -0x18) = 0xffffffff;
    *(undefined4 *)(unaff_EBP + -0x14) = 0;
    *(undefined4 *)(unaff_EBP + -0x1c) = uVar5;
    *(undefined **)(unaff_EBP + -0x20) = &UNK_00e39504;
    FUN_0078ccb3(unaff_EBP + -0x20);
    uVar6 = (**(code **)(*piVar2 + 4))();
    piVar3 = extraout_ECX;
    if ((uVar6 & 7) == 0) {
      FUN_007887e5();
      uVar5 = (**(code **)(*piVar2 + 4))();
      uVar5 = FUN_00787dc1(uVar5);
      *(undefined4 *)(unaff_EBP + -0x18) = 0xffffffff;
      *(undefined4 *)(unaff_EBP + -0x14) = 0;
      *(undefined4 *)(unaff_EBP + -0x1c) = uVar5;
      *(undefined **)(unaff_EBP + -0x20) = &UNK_00e39504;
      FUN_0078ccb3(unaff_EBP + -0x20);
      piVar3 = *(int **)(unaff_EBP + -0x30);
    }
    *(undefined4 *)(unaff_EBP + -0x54) = 0;
    *(undefined4 *)(unaff_EBP + -0x50) = 0;
    *(undefined4 *)(unaff_EBP + -0x4c) = 0;
    iVar4 = *(int *)(unaff_EBP + -0x44);
    *(undefined1 *)(unaff_EBP + -4) = 9;
    for (iVar7 = *(int *)(unaff_EBP + -0x40) - iVar4 >> 4; iVar7 != 0; iVar7 = iVar7 + -1) {
      iVar8 = *(int *)(unaff_EBP + 0xc);
      if (iVar8 == 0) {
        iVar8 = *(int *)(unaff_EBP + 8);
      }
      *(int *)(iVar4 + 0xc) = iVar8;
      *(int *)(unaff_EBP + -0x30) = iVar4;
      FUN_0078c81a(unaff_EBP + -0x30);
      iVar4 = iVar4 + 0x10;
    }
    piVar2 = (int *)FUN_00475a7c();
    iVar4 = *piVar2;
    uVar5 = (**(code **)(*piVar3 + 0x108))(unaff_EBP + -0x38);
    cVar1 = (**(code **)(iVar4 + 0x5c))(*(undefined4 *)(unaff_EBP + 8),unaff_EBP + -0x58,uVar5);
    if ((cVar1 != '\0') && (*(int *)(unaff_EBP + -0x38) != 1)) {
      *(undefined4 *)(unaff_EBP + -0x38) = 4;
    }
    FUN_0078b6db();
    FUN_0078bba4();
    goto LAB_0078953a;
  }
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e376a0);
  iVar4 = *extraout_ECX;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar3 = (int *)(**(code **)(iVar4 + 0xa4))();
  iVar4 = (**(code **)(*piVar3 + 0x54))(*(undefined4 *)(unaff_EBP + 8));
  *(int *)(unaff_EBP + -0x34) = iVar4;
  if (iVar4 == 0x3ef) {
    cVar1 = (**(code **)(*piVar2 + 0x30))();
    if (cVar1 != '\0') {
      puVar9 = &UNK_00e376b0;
      goto LAB_00789591;
    }
    *(undefined4 *)(unaff_EBP + -0x34) = 0;
LAB_007895b8:
    if (*(int *)(unaff_EBP + -0x34) == 0) {
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      goto LAB_007895df;
    }
  }
  else {
    if (iVar4 == 0x1393) {
      puVar9 = &UNK_00e376e4;
    }
    else {
      if (iVar4 != 0x1396) goto LAB_007895b8;
      puVar9 = &UNK_00e376d0;
    }
LAB_00789591:
    __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_PBD_Z(puVar9);
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
LAB_0078953a:
  FUN_008ae013();
  return;
}


