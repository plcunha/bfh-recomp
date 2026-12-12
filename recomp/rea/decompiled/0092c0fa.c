// 0092c0fa FUN_0092c0fa [[0092c0fa, 0092c2ab]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0092c0fa(void)

{
  int *piVar1;
  code *pcVar2;
  char cVar3;
  undefined4 uVar4;
  int iVar5;
  int *piVar6;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0xbc);
  *(undefined4 *)(unaff_EBP + -0x30) = *(undefined4 *)(unaff_EBP + 8);
  __0__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAE_H_Z(2,1);
  pcVar2 = _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref;
  iVar5 = **(int **)(extraout_ECX + -0x84);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  uVar4 = (**(code **)(iVar5 + 0x28))(&UNK_00e9dc6c,pcVar2);
  uVar4 = thunk_FUN_00402f3a(unaff_EBP + -200,&UNK_00e9ddac,uVar4);
  uVar4 = ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                    (uVar4);
  thunk_FUN_00402f3a(uVar4);
  __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
  piVar1 = (int *)(extraout_ECX + -0xa8);
  iVar5 = (**(code **)(*piVar1 + 0x58))();
  if (*(int *)(iVar5 + 0x14) != 0) {
    uVar4 = (**(code **)(*piVar1 + 0x58))
                      (_endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
    uVar4 = thunk_FUN_00402f3a(unaff_EBP + -200,&UNK_00e9ddbc,uVar4);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar4);
    __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
  }
  (**(code **)(*piVar1 + 0x60))
            (_endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
  thunk_FUN_00402f3a(unaff_EBP + -200,&UNK_00e9ddcc);
  FUN_0045c25f();
  __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
  (**(code **)(*piVar1 + 0x78))();
  FUN_004ebdce();
  *(undefined4 *)(unaff_EBP + -0x3c) = 0;
  *(undefined4 *)(unaff_EBP + -0x38) = 0;
  *(undefined4 *)(unaff_EBP + -0x34) = 0;
  cVar3 = FUN_00591e21(unaff_EBP + -0x3c);
  if (cVar3 == '\0') {
    thunk_FUN_00402f3a(unaff_EBP + -200,&UNK_00e9dde8,
                       _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
    FUN_0045c25f();
    __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
  }
  _str___basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__2_XZ
            (unaff_EBP + -0x2c);
  iVar5 = *(int *)(unaff_EBP + -0x28);
  *(undefined1 *)(unaff_EBP + -4) = 1;
  if (*(uint *)(unaff_EBP + -0x14) < 0x10) {
    iVar5 = unaff_EBP + -0x28;
  }
  piVar1 = *(int **)(unaff_EBP + -0x30);
  (**(code **)(*piVar1 + 0x14))(iVar5,*(undefined4 *)(unaff_EBP + -0x18));
  if (*(int *)(extraout_ECX + -0x68) != 0) {
    piVar6 = (int *)(**(code **)(**(int **)(extraout_ECX + -0x68) + 0xc))(_DAT_00e65558);
    if (piVar6 != (int *)0x0) {
      (**(code **)(*piVar6 + 0x10))(piVar1);
    }
  }
  *(undefined1 *)(unaff_EBP + -4) = 0;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  ___D__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
  FUN_008ae013();
  return;
}


