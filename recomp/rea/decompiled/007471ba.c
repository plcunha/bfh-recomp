// 007471ba FUN_007471ba [[007471ba, 00747273]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007471ba(void)

{
  int *piVar1;
  int iVar2;
  char cVar3;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x28);
  piVar1 = *(int **)(unaff_EBP + 8);
  cVar3 = func_0x0072d88c(piVar1);
  if (cVar3 != '\0') {
    (**(code **)(*piVar1 + 0x10))(extraout_ECX + 0x260,1);
    (**(code **)(*piVar1 + 0x10))(unaff_EBP + -0x34,4);
    *(undefined4 *)(unaff_EBP + -0x30) = 0;
    if (0 < *(int *)(unaff_EBP + -0x34)) {
      do {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        *(undefined4 *)(unaff_EBP + -4) = 4;
        FUN_00694ecb();
        (**(code **)(*(int *)(extraout_ECX + 0x248) + 0x10))(unaff_EBP + -0x2c);
        iVar2 = *(int *)(*(int *)(extraout_ECX + 0x254) + _DAT_011d4038 * 4);
        (**(code **)(*piVar1 + 0x10))(iVar2 + 0x24,4);
        (**(code **)(*piVar1 + 0x10))(iVar2 + 0x28,0x40);
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        *(int *)(unaff_EBP + -0x30) = *(int *)(unaff_EBP + -0x30) + 1;
      } while (*(int *)(unaff_EBP + -0x30) < *(int *)(unaff_EBP + -0x34));
    }
  }
  FUN_008ae013();
  return;
}


