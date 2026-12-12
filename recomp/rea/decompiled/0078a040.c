// 0078a040 FUN_0078a040 [[0078a040, 0078a29b]]

void FUN_0078a040(void)

{
  undefined1 uVar1;
  char cVar2;
  undefined4 uVar3;
  int *piVar4;
  int iVar5;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x70);
  if ((*(byte *)(extraout_ECX + 0x17) & 4) != 0) {
    FUN_007887e5();
    func_0x00789e21(unaff_EBP + -0x2c,1,0,1);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    if (*(int *)(unaff_EBP + -0x18) == 0) {
      __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_PBD_Z(&UNK_00e371a4);
    }
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e374c8);
    iVar5 = *extraout_ECX;
    *(undefined1 *)(unaff_EBP + -4) = 1;
    uVar1 = (**(code **)(iVar5 + 0x40))(unaff_EBP + -0x60,unaff_EBP + -0x2c);
    *(undefined1 *)(unaff_EBP + -0x2d) = uVar1;
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    if (*(char *)(unaff_EBP + -0x2d) != '\0') {
      extraout_ECX[0x17] = extraout_ECX[0x17] & 0xfffffffb;
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  if ((*(byte *)(extraout_ECX + 0x17) & 8) != 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e374d0);
    *(undefined4 *)(unaff_EBP + -4) = 2;
    FUN_007887e5();
    uVar3 = func_0x00789e21(unaff_EBP + -0x2c,6,0,1);
    iVar5 = *extraout_ECX;
    *(undefined1 *)(unaff_EBP + -4) = 3;
    uVar1 = (**(code **)(iVar5 + 0x40))(unaff_EBP + -0x60,uVar3);
    *(undefined1 *)(unaff_EBP + -0x2d) = uVar1;
    *(undefined1 *)(unaff_EBP + -4) = 2;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    if (*(char *)(unaff_EBP + -0x2d) != '\0') {
      extraout_ECX[0x17] = extraout_ECX[0x17] & 0xfffffff7;
    }
  }
  if ((*(byte *)(extraout_ECX + 0x17) & 0x10) != 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e374d8);
    *(undefined4 *)(unaff_EBP + -4) = 4;
    FUN_007887e5();
    uVar3 = func_0x00789e21(unaff_EBP + -0x2c,8,0,1);
    iVar5 = *extraout_ECX;
    *(undefined1 *)(unaff_EBP + -4) = 5;
    uVar1 = (**(code **)(iVar5 + 0x40))(unaff_EBP + -0x60,uVar3);
    *(undefined1 *)(unaff_EBP + -0x2d) = uVar1;
    *(undefined1 *)(unaff_EBP + -4) = 4;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    if (*(char *)(unaff_EBP + -0x2d) != '\0') {
      extraout_ECX[0x17] = extraout_ECX[0x17] & 0xffffffef;
    }
  }
  if ((*(byte *)(extraout_ECX + 0x17) & 0x20) != 0) {
    FUN_007887e5();
    FUN_004bff5f();
    *(undefined4 *)(unaff_EBP + -4) = 6;
    cVar2 = FUN_0079743a(unaff_EBP + -0x44,extraout_ECX);
    if (cVar2 != '\0') {
      piVar4 = (int *)**(int **)(unaff_EBP + -0x40);
      *(int **)(unaff_EBP + -0x38) = piVar4;
      if (piVar4 != *(int **)(unaff_EBP + -0x40)) {
        do {
          *(undefined4 *)(unaff_EBP + -0x34) = *(undefined4 *)((int)piVar4 + 0x28);
          (**(code **)(*extraout_ECX + 0x48))((int)piVar4 + 0xc,(float)*(int *)(unaff_EBP + -0x34));
          FUN_00469b16();
          piVar4 = *(int **)(unaff_EBP + -0x38);
        } while (piVar4 != (int *)*(int *)(unaff_EBP + -0x40));
      }
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    FUN_0046da2a();
  }
  if ((extraout_ECX[0x17] & 0x200U) != 0) {
    iVar5 = FUN_007887e5();
    if (*(char *)(iVar5 + 0x1f8) != '\0') {
      *(float *)(unaff_EBP + -0x34) = (float)*(int *)(iVar5 + 0x1e8);
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e374e0);
      iVar5 = *extraout_ECX;
      *(undefined4 *)(unaff_EBP + -4) = 7;
      uVar1 = (**(code **)(iVar5 + 0x44))(unaff_EBP + -0x7c,*(undefined4 *)(unaff_EBP + -0x34),0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      *(undefined1 *)(unaff_EBP + -0x2d) = uVar1;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      if (*(char *)(unaff_EBP + -0x2d) == '\0') goto LAB_0078a275;
    }
    extraout_ECX[0x17] = extraout_ECX[0x17] & 0xfffffdff;
  }
LAB_0078a275:
  if (*(char *)(unaff_EBP + 8) != '\0') {
    if ((int *)extraout_ECX[0x14] != (int *)0x0) {
      (**(code **)(*(int *)extraout_ECX[0x14] + 0x48))(0);
    }
    if ((int *)extraout_ECX[0x13] != (int *)0x0) {
      (**(code **)(*(int *)extraout_ECX[0x13] + 0x48))(0);
    }
  }
  FUN_008ae013();
  return;
}


