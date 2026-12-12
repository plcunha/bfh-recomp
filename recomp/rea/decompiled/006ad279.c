// 006ad279 FUN_006ad279 [[006ad279, 006ad402]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006ad279(void)

{
  int *piVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  int iVar5;
  int iVar6;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x28);
  piVar1 = *(int **)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -0x30) = 0;
  if (piVar1 == (int *)0x0) goto LAB_006ad3fb;
  iVar5 = extraout_ECX[-1];
  *(int **)(unaff_EBP + -0x30) = extraout_ECX + -1;
  piVar3 = (int *)(**(code **)(iVar5 + 0x10))();
  if (piVar3 == (int *)0x0) {
    uVar4 = (**(code **)(extraout_ECX[-0x66] + 0x58))();
  }
  else {
    uVar4 = (**(code **)(*piVar3 + 0x20))();
  }
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z(uVar4);
  *(undefined4 *)(unaff_EBP + -4) = 2;
  iVar5 = FUN_004753e9();
  if (iVar5 != 0) {
    iVar5 = (**(code **)(*(int *)piVar1[9] + 0x10))();
    if (iVar5 != _DAT_00d3ab24) {
      if (*(int *)(unaff_EBP + 0xc) < 0) {
        iVar5 = func_0x006a6e80();
        *(int *)(unaff_EBP + 0xc) = iVar5;
        if (iVar5 < 0) goto LAB_006ad2d9;
      }
      iVar5 = FUN_0050e7ad();
      *(int *)(unaff_EBP + -0x34) = iVar5;
      if (iVar5 != 0) {
        if ((piVar3 != (int *)0x0) &&
           (iVar5 = (**(code **)(*piVar3 + 0x454))(*(undefined4 *)(piVar1[9] + 0x398)), -1 < iVar5))
        {
          *(int *)(unaff_EBP + 0xc) = iVar5;
        }
        (**(code **)(**(int **)(unaff_EBP + -0x34) + 0x1e8))(*(undefined4 *)(unaff_EBP + 0xc));
      }
      iVar5 = *(int *)(unaff_EBP + 0xc);
      if ((iVar5 < 0) || (extraout_ECX[0x37] - extraout_ECX[0x36] >> 2 <= iVar5)) {
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      else {
        iVar6 = (**(code **)(*extraout_ECX + 0x14))(iVar5);
        if (iVar6 != 0) {
          (**(code **)(*extraout_ECX + 0x1c))(iVar5);
        }
        *(int **)(extraout_ECX[0x36] + iVar5 * 4) = piVar1;
        cVar2 = FUN_00698c8d();
        if (cVar2 != '\0') {
          FUN_00698e4a();
        }
        if (*(int *)(unaff_EBP + -0x34) != 0) {
          (**(code **)(**(int **)(unaff_EBP + -0x30) + 0x70))(piVar1);
        }
        (**(code **)(*piVar1 + 0x54))(0,0x100);
        FUN_0091cae6(0x100);
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      goto LAB_006ad3fb;
    }
    func_0x006ac7f8(piVar1);
  }
LAB_006ad2d9:
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
LAB_006ad3fb:
  FUN_008ae013();
  return;
}


