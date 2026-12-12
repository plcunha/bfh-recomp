// 006ee7a3 FUN_006ee7a3 [[006ee7a3, 006ee839]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_006ee7a3(void)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 uVar3;
  int extraout_ECX;
  int unaff_EBP;
  int *piVar4;
  
  FUN_008adf27(0x28);
  uVar1 = *(undefined4 *)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  *(undefined4 *)(unaff_EBP + -0x18) = uVar1;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -0x10) = 0;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar4 = (int *)(extraout_ECX + 0x1c4);
  iVar2 = *piVar4;
  *(undefined4 *)(unaff_EBP + -0x14) = 1;
  iVar2 = (**(code **)(iVar2 + 0xcc))();
  if (0 < iVar2) {
    do {
      uVar3 = (**(code **)(*piVar4 + 0xc0))(*(undefined4 *)(unaff_EBP + -0x10));
      uVar3 = FUN_008593fe(unaff_EBP + -0x34,&UNK_00dff13c,uVar3);
      *(undefined4 *)(unaff_EBP + -4) = 1;
      __Y__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_ABV01__Z(uVar3);
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      iVar2 = *piVar4;
      *(int *)(unaff_EBP + -0x10) = *(int *)(unaff_EBP + -0x10) + 1;
      iVar2 = (**(code **)(iVar2 + 0xcc))();
    } while (*(int *)(unaff_EBP + -0x10) < iVar2);
  }
  return uVar1;
}


