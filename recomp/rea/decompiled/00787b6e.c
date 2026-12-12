// 00787b6e FUN_00787b6e [[00787b6e, 00787c0a]]

void FUN_00787b6e(void)

{
  int iVar1;
  undefined4 uVar2;
  int extraout_ECX;
  int unaff_EBP;
  undefined *puVar3;
  
  FUN_008adf90(0x3c);
  iVar1 = *(int *)(unaff_EBP + 8);
  if (*(int *)(extraout_ECX + 0x38) == iVar1) goto LAB_00787c03;
  *(int *)(extraout_ECX + 0x38) = iVar1;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -4) = 0;
  if (iVar1 == 0) {
    puVar3 = &UNK_00e37018;
LAB_00787bed:
    __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_PBD_Z(puVar3);
  }
  else {
    if (iVar1 == 1) {
      puVar3 = &UNK_00e37028;
      goto LAB_00787bed;
    }
    if (iVar1 == 2) {
      puVar3 = &UNK_00e37038;
      goto LAB_00787bed;
    }
    if (iVar1 == 3) {
      puVar3 = &UNK_00e37048;
      goto LAB_00787bed;
    }
    uVar2 = FUN_008593fe(unaff_EBP + -0x48,&UNK_00e37054,iVar1);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_ABV01__Z(uVar2);
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
LAB_00787c03:
  FUN_008ae013();
  return;
}


