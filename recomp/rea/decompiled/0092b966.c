// 0092b966 FUN_0092b966 [[0092b966, 0092b9fe]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0092b966(void)

{
  bool bVar1;
  char cVar2;
  undefined4 uVar3;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x20);
  *(undefined1 *)((int)extraout_ECX + 0x16a) = *(undefined1 *)(unaff_EBP + 8);
  uVar3 = (**(code **)(*_DAT_0116e390 + 0xf8))();
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z(uVar3);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  cVar2 = ____8DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                    (unaff_EBP + -0x2c,&UNK_00e9e51c);
  if (cVar2 == '\0') {
    cVar2 = ____8DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                      (unaff_EBP + -0x2c,&UNK_00e9e79c);
    if (cVar2 == '\0') {
      cVar2 = ____8DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                        (unaff_EBP + -0x2c,&UNK_00e9e5f4);
      bVar1 = false;
      if (cVar2 == '\0') goto LAB_0092b9d4;
    }
  }
  bVar1 = true;
LAB_0092b9d4:
  if ((*(char *)((int)extraout_ECX + 0x16a) != '\0') && (bVar1)) {
    (**(code **)(*extraout_ECX + 0x30))(1);
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_008ae013();
  return;
}


