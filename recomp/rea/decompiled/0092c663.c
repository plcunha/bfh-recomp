// 0092c663 FUN_0092c663 [[0092c663, 0092c8a6]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 FUN_0092c663(void)

{
  uint uVar1;
  char cVar2;
  int *piVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  int *extraout_ECX;
  int unaff_EBP;
  float10 fVar7;
  
  FUN_008adf27(0x104);
  uVar1 = extraout_ECX[5];
  if ((uVar1 & 1) != 0) {
    extraout_ECX[0x44] = (int)(float)(float10)0;
    extraout_ECX[5] = uVar1 | 0x40000;
    return (float10)0;
  }
  if ((uVar1 & 0x40000) == 0) goto LAB_0092c89b;
  piVar3 = (int *)extraout_ECX[0x12];
  *(undefined4 *)(unaff_EBP + -0x10) = 0;
  if (piVar3 == (int *)0x0) {
    if ((int *)extraout_ECX[0x10] != (int *)0x0) {
      piVar3 = (int *)(**(code **)(*(int *)extraout_ECX[0x10] + 0x3c))();
      iVar6 = *piVar3;
      *(int **)(unaff_EBP + -0x14) = piVar3;
      cVar2 = (**(code **)(iVar6 + 0x28))();
      if (cVar2 == '\0') {
        return (float10)0;
      }
      fVar7 = (float10)(**(code **)(*(int *)extraout_ECX[0x10] + 0x48))();
      *(float *)(unaff_EBP + -0x10) = (float)fVar7;
      if (*(float *)(unaff_EBP + -0x10) <= 0.0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e414);
        *(undefined4 *)(unaff_EBP + -4) = 0;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e428);
        piVar3 = (int *)extraout_ECX[9];
        *(undefined1 *)(unaff_EBP + -4) = 1;
        iVar4 = FUN_00864e67(5,unaff_EBP + -0x50,0x3ba,unaff_EBP + -0x34);
        iVar6 = *piVar3;
        *(undefined1 *)(unaff_EBP + -4) = 2;
        uVar5 = (**(code **)(iVar6 + 0x28))();
        thunk_FUN_00402f3a(iVar4 + 0x40,&UNK_00e9e19c,*(undefined4 *)(unaff_EBP + -0x10),
                           &UNK_00e9e3ec,uVar5);
        uVar5 = __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_M_Z();
        uVar5 = thunk_FUN_00402f3a(uVar5);
        ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                  (uVar5);
        *(undefined1 *)(unaff_EBP + -4) = 1;
        FUN_0086527b();
        *(undefined1 *)(unaff_EBP + -4) = 0;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        piVar3 = *(int **)(unaff_EBP + -0x14);
      }
      fVar7 = (float10)(**(code **)(*piVar3 + 0xfc))();
      goto LAB_0092c7cf;
    }
  }
  else {
    fVar7 = (float10)(**(code **)(*piVar3 + 0x74))();
    *(float *)(unaff_EBP + -0x10) = (float)fVar7;
    if (((int *)extraout_ECX[0x10] != (int *)0x0) &&
       (piVar3 = (int *)(**(code **)(*(int *)extraout_ECX[0x10] + 0x3c))(), piVar3 != (int *)0x0)) {
      fVar7 = (float10)(**(code **)(*piVar3 + 0xfc))();
LAB_0092c7cf:
      *(float *)(unaff_EBP + -0x10) = (float)(fVar7 + (float10)*(float *)(unaff_EBP + -0x10));
    }
  }
  fVar7 = (float10)(**(code **)(*extraout_ECX + 0x94))();
  iVar6 = *extraout_ECX;
  *(float *)(unaff_EBP + -0x10) = (float)(fVar7 + (float10)*(float *)(unaff_EBP + -0x10));
  for (piVar3 = (int *)(**(code **)(iVar6 + 0xec))(); piVar3 != (int *)0x0;
      piVar3 = (int *)piVar3[0xe]) {
    iVar6 = (**(code **)(*piVar3 + 0x10))();
    if (iVar6 != _DAT_00e99830) {
      fVar7 = (float10)(**(code **)(*piVar3 + 0x8c))();
      *(float *)(unaff_EBP + -0x14) = (float)fVar7;
      if (0.0 < *(float *)(unaff_EBP + -0x14)) {
        (**(code **)(*piVar3 + 0xdc))();
        FUN_0048f7f6();
        fVar7 = (float10)_CIsqrt();
        *(float *)(unaff_EBP + -0x18) = (float)fVar7;
        *(float *)(unaff_EBP + -0x14) =
             *(float *)(unaff_EBP + -0x18) + *(float *)(unaff_EBP + -0x14);
        if (*(float *)(unaff_EBP + -0x10) < *(float *)(unaff_EBP + -0x14)) {
          *(undefined4 *)(unaff_EBP + -0x10) = *(undefined4 *)(unaff_EBP + -0x14);
        }
      }
    }
  }
  *(float *)(unaff_EBP + -0x18) = *(float *)(unaff_EBP + -0x10) - (float)extraout_ECX[0x44];
  *(float *)(unaff_EBP + -0x18) = ABS(*(float *)(unaff_EBP + -0x18));
  if ((float)_DAT_00dcade0 < *(float *)(unaff_EBP + -0x18)) {
    iVar6 = *(int *)(unaff_EBP + -0x10);
    extraout_ECX[5] = extraout_ECX[5] | 0x100000;
    extraout_ECX[0x44] = iVar6;
  }
  extraout_ECX[5] = extraout_ECX[5] & 0xfffbffff;
LAB_0092c89b:
  return (float10)(float)extraout_ECX[0x44];
}


