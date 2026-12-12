// 0070bc67 FUN_0070bc67 [[0070bc67, 0070be4b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0070bc67(void)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0xa0);
  piVar1 = *(int **)(unaff_EBP + 8);
  __0__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAE_H_Z(2,1);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  cVar2 = FUN_0072b5b7(piVar1);
  if (cVar2 != '\0') {
    if (*(float *)(extraout_ECX + 0x68) != 1.0) {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.abilityCost ",
                         *(undefined4 *)(extraout_ECX + 0x68),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_M_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    if (_DAT_00d2b170 != *(float *)(extraout_ECX + 0x6c)) {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.timeToStayActive ",
                         *(undefined4 *)(extraout_ECX + 0x6c),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_M_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    if (_DAT_00d2b170 != *(float *)(extraout_ECX + 0x70)) {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.usageInterval ",
                         *(undefined4 *)(extraout_ECX + 0x70),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_M_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    if (*(char *)(extraout_ECX + 0x74) != '\0') {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.taxOnEnable ",
                         *(char *)(extraout_ECX + 0x74),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01__N_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    if (*(char *)(extraout_ECX + 0x75) != '\0') {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.taxOnReload ",
                         *(char *)(extraout_ECX + 0x75),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01__N_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    if (*(char *)(extraout_ECX + 0x76) != '\0') {
      thunk_FUN_00402f3a(unaff_EBP + -0xac,"ObjectTemplate.ammo.taxOnFire ",
                         *(char *)(extraout_ECX + 0x76),
                         _endl_std__YAAAV__basic_ostream_DU__char_traits_D_std___1_AAV21__Z_exref);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01__N_Z();
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_P6AAAV01_AAV01__Z_Z();
    }
    _str___basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__2_XZ
              (unaff_EBP + -0x2c);
    iVar3 = *(int *)(unaff_EBP + -0x28);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    if (*(uint *)(unaff_EBP + -0x14) < 0x10) {
      iVar3 = unaff_EBP + -0x28;
    }
    (**(code **)(*piVar1 + 0x14))(iVar3,*(undefined4 *)(unaff_EBP + -0x18));
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  ___D__basic_ostringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
  FUN_008ae013();
  return;
}


