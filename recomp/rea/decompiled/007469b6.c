// 007469b6 FUN_007469b6 [[007469b6, 00746bd5]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007469b6(void)

{
  int *piVar1;
  int iVar2;
  char cVar3;
  int *piVar4;
  uint uVar5;
  undefined4 uVar6;
  int iVar7;
  int unaff_EBP;
  code *pcVar8;
  
  FUN_008adf90(0xac);
  iVar7 = *(int *)(unaff_EBP + 8);
  piVar1 = *(int **)(unaff_EBP + 0xc);
  __0__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAE_H_Z(2,1);
  iVar2 = *_DAT_011fd0b0;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar4 = (int *)(**(code **)(iVar2 + 0x3c))(iVar7 + 4);
  if (piVar4 == (int *)0x0) {
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    ___D__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
  }
  else {
    cVar3 = (**(code **)(*piVar4 + 0x44))();
    if (((cVar3 < '\0') || (uVar5 = (**(code **)(*piVar4 + 0x44))(), (uVar5 & 1) != 0)) ||
       (uVar5 = (**(code **)(*piVar4 + 0x44))(), (uVar5 & 0x400) != 0)) {
      pcVar8 = _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref;
      uVar6 = thunk_FUN_00402f3a(unaff_EBP + -0xb8,&UNK_00e1d758,iVar7 + 4,
                                 _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref
                                );
      ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                (uVar6);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
      if ((((*(float *)(iVar7 + 0x58) < _DAT_00e1d948) || (_DAT_00d7218c < *(float *)(iVar7 + 0x58))
           ) || ((*(float *)(iVar7 + 0x5c) < _DAT_00e1d948 ||
                 ((_DAT_00d7218c < *(float *)(iVar7 + 0x5c) ||
                  (*(float *)(iVar7 + 0x60) < _DAT_00e1d948)))))) ||
         (_DAT_00d7218c < *(float *)(iVar7 + 0x60))) {
        thunk_FUN_00402f3a(unaff_EBP + -0xb8,&UNK_00e1d774,
                           _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref,
                           pcVar8);
        FUN_0045c25f();
        __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
      }
      FUN_004ebdce();
      if (((((*(float *)(unaff_EBP + -0x38) < _DAT_00e1d944) ||
            (_DAT_00d7277c < *(float *)(unaff_EBP + -0x38))) ||
           (*(float *)(unaff_EBP + -0x34) < _DAT_00e1d944)) ||
          ((_DAT_00d7277c < *(float *)(unaff_EBP + -0x34) ||
           (*(float *)(unaff_EBP + -0x30) < _DAT_00e1d944)))) ||
         (_DAT_00d7277c < *(float *)(unaff_EBP + -0x30))) {
        FUN_004ebdce();
        thunk_FUN_00402f3a(unaff_EBP + -0xb8,&UNK_00e1d790,
                           _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref)
        ;
        FUN_0045c25f();
        __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
      }
      _str___basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__2_XZ
                (unaff_EBP + -0x2c);
      iVar7 = *(int *)(unaff_EBP + -0x28);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      if (*(uint *)(unaff_EBP + -0x14) < 0x10) {
        iVar7 = unaff_EBP + -0x28;
      }
      (**(code **)(*piVar1 + 0x14))(iVar7,*(undefined4 *)(unaff_EBP + -0x18));
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    ___D__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
  }
  FUN_008ae013();
  return;
}


