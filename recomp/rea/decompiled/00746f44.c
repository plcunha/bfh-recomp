// 00746f44 FUN_00746f44 [[00746f44, 00746fd6]]

void FUN_00746f44(void)

{
  int iVar1;
  int extraout_ECX;
  undefined4 *puVar2;
  int unaff_EBP;
  
  FUN_008adf90(0x2c);
  *(undefined4 *)(unaff_EBP + -0x38) = *(undefined4 *)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -0x30) = *(undefined4 *)(unaff_EBP + 0xc);
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  puVar2 = *(undefined4 **)(extraout_ECX + 0xc);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  if (puVar2 != *(undefined4 **)(extraout_ECX + 0x10)) {
    do {
      *(undefined4 *)(unaff_EBP + -0x34) = *puVar2;
      iVar1 = FUN_0085924a();
      if (iVar1 == 0) {
        __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_ABV01__Z
                  (*(undefined4 *)(unaff_EBP + -0x30));
        FUN_00532dc1();
      }
      puVar2 = puVar2 + 1;
    } while (puVar2 != *(undefined4 **)(extraout_ECX + 0x10));
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_008ae013();
  return;
}


