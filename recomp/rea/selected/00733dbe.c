// 00733dbe FUN_00733dbe [[00733dbe, 00734451]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00733dbe(void)

{
  float fVar1;
  undefined1 uVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  float fVar6;
  float fVar7;
  char cVar8;
  float *pfVar9;
  char *pcVar10;
  undefined1 *puVar11;
  float *pfVar12;
  int extraout_ECX;
  float *unaff_EBP;
  int *piVar13;
  undefined8 uVar14;
  float fVar15;
  
  FUN_008adf27(0x80);
  if (*(char *)(extraout_ECX + -0x20) != '\0') goto LAB_0073443d;
  uVar3 = *(undefined4 *)(extraout_ECX + -0x14);
  *(undefined4 *)(extraout_ECX + -4) = uVar3;
  unaff_EBP[0x15] = *(float *)(*(int *)(extraout_ECX + 8) + 0x4c);
  unaff_EBP[10] = (float)(extraout_ECX + -0x40);
  uVar14 = FUN_00731ffb(uVar3);
  pfVar12 = (float *)uVar14;
  unaff_EBP[8] = (float)pfVar12;
  if (pfVar12 == (float *)0x0) goto LAB_0073443d;
  pfVar9 = (float *)FUN_00731ffb((int)((ulonglong)uVar14 >> 0x20) - 1U & 3);
  unaff_EBP[9] = (float)pfVar9;
  if (pfVar9 == (float *)0x0) goto LAB_0073443d;
  unaff_EBP[0x16] = 0.0;
  if ((int *)unaff_EBP[0x15] != (int *)0x0) {
    uVar4 = *(uint *)(extraout_ECX + -0x18);
    unaff_EBP[0x14] = 0.0;
    if ((1 < uVar4) && (unaff_EBP[0x16] = *pfVar12 - *pfVar9, 0.0 < unaff_EBP[0x16])) {
      unaff_EBP[0x14] = unaff_EBP[0x16] / (float)_DAT_00d2b180;
      unaff_EBP[0x14] = (pfVar12[0x11] - pfVar9[0x11]) / unaff_EBP[0x14];
    }
    cVar8 = (**(code **)(*(int *)unaff_EBP[0x15] + 0x164))();
    if (cVar8 != '\0') {
      if (unaff_EBP[0x16] <= 0.0) {
        (**(code **)(*(int *)unaff_EBP[0x15] + 0x5c))(pfVar12 + 5);
        piVar13 = (int *)unaff_EBP[0x15];
      }
      else {
        *unaff_EBP = pfVar12[2] - pfVar9[2];
        unaff_EBP[0xd] = pfVar12[3] - pfVar9[3];
        unaff_EBP[0x17] = pfVar12[4] - pfVar9[4];
        unaff_EBP[0xe] = *unaff_EBP;
        unaff_EBP[0xf] = unaff_EBP[0xd];
        unaff_EBP[0x10] = unaff_EBP[0x17];
        unaff_EBP[0x17] = unaff_EBP[0x16] / (float)_DAT_00d2b180;
        FUN_0065b1f5(unaff_EBP + 0x11,unaff_EBP[0x17]);
        piVar13 = (int *)unaff_EBP[0x15];
        (**(code **)(*piVar13 + 0x5c))(unaff_EBP + 0x11);
      }
      iVar5 = *piVar13;
      unaff_EBP[0xe] = 0.0;
      unaff_EBP[0xf] = unaff_EBP[0x14];
      unaff_EBP[0x10] = 0.0;
      (**(code **)(iVar5 + 0x6c))(unaff_EBP + 0xe);
    }
  }
  if ((_DAT_011d39d8 & 1) == 0) {
    _DAT_011d39d8 = _DAT_011d39d8 | 1;
    unaff_EBP[-1] = 0.0;
    *(undefined1 *)((int)unaff_EBP + 99) = 1;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
              ("GSVariableGhostUpdate");
    iVar5 = *DAT_011df15c;
    *(undefined1 *)(unaff_EBP + -1) = 1;
    pcVar10 = (char *)(**(code **)(iVar5 + 0x50))(unaff_EBP + 1,(int)unaff_EBP + 99);
    DAT_011d39d4 = *pcVar10;
    *(undefined1 *)(unaff_EBP + -1) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    unaff_EBP[-1] = -NAN;
  }
  if (DAT_011d39d4 == '\0') {
    fVar15 = *(float *)(DAT_011dc64c + 0x50);
  }
  else {
    fVar6 = *(float *)(extraout_ECX + 0x2c);
    fVar15 = *(float *)(DAT_011dc64c + 0x50);
    if ((uint)fVar15 <= (uint)fVar6) {
      unaff_EBP[0x17] = 1.4013e-43;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                ("GSMinimumInterpolationTime");
      iVar5 = *DAT_011df15c;
      unaff_EBP[-1] = 2.8026e-45;
      pfVar9 = (float *)(**(code **)(iVar5 + 0x10))(unaff_EBP + 1,unaff_EBP + 0x17);
      *(bool *)((int)unaff_EBP + 99) = (uint)fVar6 < (uint)*pfVar9;
      unaff_EBP[-1] = -NAN;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      fVar15 = fVar6;
      if (*(char *)((int)unaff_EBP + 99) != '\0') {
        unaff_EBP[0x17] = 1.4013e-43;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                  ("GSMinimumInterpolationTime");
        iVar5 = *DAT_011df15c;
        unaff_EBP[-1] = 4.2039e-45;
        pfVar9 = (float *)(**(code **)(iVar5 + 0x10))(unaff_EBP + 1,unaff_EBP + 0x17);
        fVar15 = *pfVar9;
        unaff_EBP[-1] = -NAN;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      unaff_EBP[0x17] = 1.4013e-42;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                ("GSMaximumInterpolationTime");
      iVar5 = *DAT_011df15c;
      unaff_EBP[-1] = 5.60519e-45;
      pfVar9 = (float *)(**(code **)(iVar5 + 0x10))(unaff_EBP + 1,unaff_EBP + 0x17);
      *(bool *)((int)unaff_EBP + 99) = (uint)*pfVar9 < (uint)fVar15;
      unaff_EBP[-1] = -NAN;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      if (*(char *)((int)unaff_EBP + 99) != '\0') {
        unaff_EBP[0x17] = 1.4013e-42;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                  ("GSMaximumInterpolationTime");
        iVar5 = *DAT_011df15c;
        unaff_EBP[-1] = 7.00649e-45;
        pfVar9 = (float *)(**(code **)(iVar5 + 0x10))(unaff_EBP + 1,unaff_EBP + 0x17);
        fVar15 = *pfVar9;
        unaff_EBP[-1] = -NAN;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
    }
  }
  unaff_EBP[0x17] = fVar15;
  fVar6 = (float)(int)unaff_EBP[0x17];
  if ((int)fVar15 < 0) {
    fVar6 = fVar6 + _DAT_00d26090;
  }
  unaff_EBP[0x14] = fVar6;
  fVar6 = unaff_EBP[0x1b] - unaff_EBP[0x14];
  *(double *)(unaff_EBP + 0xc) = (double)fVar6;
  if (fVar6 <= *pfVar12) {
    unaff_EBP[0x1b] = fVar6;
    cVar8 = FUN_00731f36(unaff_EBP[0x1b],unaff_EBP + 0x17,unaff_EBP + 0x1b);
    if (cVar8 != '\0') {
      pfVar12 = (float *)FUN_00731ffb(unaff_EBP[0x1b]);
      pfVar9 = (float *)FUN_00731ffb(unaff_EBP[0x17]);
      if (((pfVar12 != (float *)0x0) && (pfVar9 != (float *)0x0)) &&
         (unaff_EBP[0x16] = *pfVar12 - *pfVar9, 0.0 < unaff_EBP[0x16])) {
        fVar15 = 1.0;
        if (1.0 < unaff_EBP[0x16]) {
          fVar15 = ((float)*(double *)(unaff_EBP + 0xc) - *pfVar9) / unaff_EBP[0x16];
        }
        unaff_EBP[0x1b] = fVar15;
        FUN_00469c37();
        unaff_EBP[0x17] = (pfVar12[0x14] - pfVar9[0x14]) * unaff_EBP[0x1b] + pfVar9[0x14];
        fVar15 = unaff_EBP[0x17];
        unaff_EBP[0x17] = (pfVar12[0x11] - pfVar9[0x11]) * unaff_EBP[0x1b] + pfVar9[0x11];
        FUN_00850abe(unaff_EBP[0x17],fVar15,0);
        unaff_EBP[0xe] = pfVar12[2] - pfVar9[2];
        unaff_EBP[0xf] = pfVar12[3] - pfVar9[3];
        unaff_EBP[0x10] = pfVar12[4] - pfVar9[4];
        unaff_EBP[0x11] = unaff_EBP[0xe] * unaff_EBP[0x1b];
        unaff_EBP[0x12] = unaff_EBP[0xf] * unaff_EBP[0x1b];
        unaff_EBP[0x13] = unaff_EBP[0x10] * unaff_EBP[0x1b];
        unaff_EBP[0xe] = unaff_EBP[0x11] + pfVar9[2];
        unaff_EBP[0xf] = pfVar9[3] + unaff_EBP[0x12];
        unaff_EBP[0x10] = pfVar9[4] + unaff_EBP[0x13];
        FUN_004128d2(unaff_EBP + 0xe);
        if ((*(int *)(*(int *)(extraout_ECX + 8) + 0x34) == 0) &&
           (*(int *)(*(int *)(extraout_ECX + 8) + 0x2cc) == 0)) {
          FUN_007320bd();
          *(undefined4 *)(extraout_ECX + 0x10) = 2;
        }
        fVar15 = unaff_EBP[0x1b];
        goto LAB_00734289;
      }
      pfVar12 = (float *)unaff_EBP[8];
    }
  }
  else {
    fVar1 = *pfVar12;
    unaff_EBP[0x1b] = (float)((int)fVar15 * 2);
    fVar7 = (float)(int)unaff_EBP[0x1b];
    if ((int)fVar15 * 2 < 0) {
      fVar7 = fVar7 + (float)_DAT_00d2b188;
    }
    if (fVar6 - fVar1 <= fVar7) {
      if (unaff_EBP[0x16] == 0.0) {
        unaff_EBP[0x16] = unaff_EBP[0x14];
      }
      if ((*(int *)(*(int *)(extraout_ECX + 8) + 0x34) == 0) &&
         (*(int *)(*(int *)(extraout_ECX + 8) + 0x2cc) == 0)) {
        unaff_EBP[0xe] = 0.0;
        unaff_EBP[0xf] = 0.0;
        unaff_EBP[0x10] = 0.0;
        *(undefined1 *)((int)unaff_EBP + 0x6f) = 1;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                  ("GSUseAlternativeExtrapolation");
        iVar5 = *DAT_011df15c;
        unaff_EBP[-1] = 8.40779e-45;
        puVar11 = (undefined1 *)(**(code **)(iVar5 + 0x50))(unaff_EBP + 1,(int)unaff_EBP + 0x6f);
        uVar2 = *puVar11;
        unaff_EBP[-1] = -NAN;
        *(undefined1 *)((int)unaff_EBP + 99) = uVar2;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        if (*(char *)((int)unaff_EBP + 99) == '\0') {
          unaff_EBP[0x1b] = ((float)*(double *)(unaff_EBP + 0xc) - *pfVar12) / unaff_EBP[0x16];
          unaff_EBP[0x15] = unaff_EBP[0x16] / (float)_DAT_00d2b180;
          unaff_EBP[0x11] = pfVar12[5] * unaff_EBP[0x15];
          unaff_EBP[0x12] = pfVar12[6] * unaff_EBP[0x15];
          unaff_EBP[0x13] = pfVar12[7] * unaff_EBP[0x15];
          unaff_EBP[0xb] = unaff_EBP[0x11] * unaff_EBP[0x1b];
          unaff_EBP[0xc] = unaff_EBP[0x12] * unaff_EBP[0x1b];
          unaff_EBP[0xd] = unaff_EBP[0x13] * unaff_EBP[0x1b];
          unaff_EBP[0x11] = unaff_EBP[0xb] + pfVar12[2];
          unaff_EBP[0x12] = pfVar12[3] + unaff_EBP[0xc];
          unaff_EBP[0x13] = pfVar12[4] + unaff_EBP[0xd];
          FUN_004128d2(unaff_EBP + 0x11);
          pfVar9 = (float *)unaff_EBP[9];
        }
        else {
          pfVar9 = (float *)unaff_EBP[9];
          unaff_EBP[0x1b] = ((float)*(double *)(unaff_EBP + 0xc) - *pfVar12) / (*pfVar12 - *pfVar9);
          unaff_EBP[0xb] = pfVar12[2] - pfVar9[2];
          unaff_EBP[0xc] = pfVar12[3] - pfVar9[3];
          unaff_EBP[0xd] = pfVar12[4] - pfVar9[4];
          unaff_EBP[0x11] = unaff_EBP[0xb] * unaff_EBP[0x1b];
          unaff_EBP[0x12] = unaff_EBP[0xc] * unaff_EBP[0x1b];
          unaff_EBP[0x13] = unaff_EBP[0xd] * unaff_EBP[0x1b];
          unaff_EBP[0xb] = unaff_EBP[0x11] + pfVar12[2];
          unaff_EBP[0xc] = pfVar12[3] + unaff_EBP[0x12];
          unaff_EBP[0xd] = pfVar12[4] + unaff_EBP[0x13];
          FUN_004128d2(unaff_EBP + 0xb);
        }
        FUN_00469c37();
        if (((*(int *)(*(int *)(extraout_ECX + 8) + 0x2cc) == 0) && (pfVar12[0x17] != 0.0)) &&
           (pfVar9[0x17] != 0.0)) {
          FUN_004128d2(unaff_EBP + 0xe);
          FUN_007320bd();
        }
        *(undefined4 *)(extraout_ECX + 0x10) = 1;
      }
      fVar15 = 0.0;
      pfVar9 = (float *)0x0;
LAB_00734289:
      FUN_00733cfb(*(undefined4 *)(extraout_ECX + 8),pfVar9,pfVar12,fVar15);
      goto LAB_0073443d;
    }
  }
  if (*(int *)(*(int *)(extraout_ECX + 8) + 0x34) == 0) {
    if (*(int *)(*(int *)(extraout_ECX + 8) + 0x2cc) == 0) {
      FUN_00469c37();
      FUN_004128d2(pfVar12 + 2);
      FUN_007320bd();
    }
    *(undefined4 *)(extraout_ECX + 0x10) = 0;
  }
  FUN_00733cfb(*(undefined4 *)(extraout_ECX + 8),0,pfVar12,0);
  FUN_0091d03d();
LAB_0073443d:
  ExceptionList = (void *)unaff_EBP[-3];
  return;
}


