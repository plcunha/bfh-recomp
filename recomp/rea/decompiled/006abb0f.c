// 006abb0f FUN_006abb0f [[006abb0f, 006abbdc]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006abb0f(void)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x20);
  piVar1 = (int *)(**(code **)(*extraout_ECX + 0x14))(*(undefined4 *)(unaff_EBP + 8));
  if (piVar1 != (int *)0x0) {
    if ((int *)piVar1[0xd] == extraout_ECX + -0x66) {
      (**(code **)(extraout_ECX[-0x66] + 0xf4))(piVar1);
    }
    iVar2 = (**(code **)(extraout_ECX[-1] + 0x10))();
    if (iVar2 == 0) {
      uVar4 = (**(code **)(extraout_ECX[-0x66] + 0x58))();
    }
    else {
      piVar3 = (int *)(**(code **)(extraout_ECX[-1] + 0x10))();
      uVar4 = (**(code **)(*piVar3 + 0x20))();
    }
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z(uVar4);
    *(undefined4 *)(extraout_ECX[0x36] + *(int *)(unaff_EBP + 8) * 4) = 0;
    uVar4 = _DAT_00e995b4;
    iVar2 = *piVar1;
    *(undefined4 *)(unaff_EBP + -4) = 3;
    piVar3 = (int *)(**(code **)(iVar2 + 0xc))(uVar4);
    (**(code **)(*piVar3 + 0x2c))();
    FUN_00698dbf();
    iVar2 = FUN_0050e7ad();
    if (iVar2 != 0) {
      FUN_006aa3e4(piVar1);
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  FUN_008ae013();
  return;
}


