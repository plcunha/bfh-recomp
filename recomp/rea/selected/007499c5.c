// 007499c5 FUN_007499c5 [[007499c5, 0074b4e7]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float * __thiscall FUN_007499c5(int *param_1,undefined4 param_2,char param_3)

{
  int iVar1;
  int *piVar2;
  float fVar3;
  char cVar4;
  char cVar5;
  int *piVar6;
  int iVar7;
  float *pfVar8;
  undefined4 uVar9;
  float fVar10;
  float *pfVar11;
  int iVar12;
  float10 fVar13;
  float10 fVar14;
  undefined4 in_stack_fffffd68;
  undefined1 auStack_178 [12];
  undefined **ppuStack_16c;
  undefined4 uStack_168;
  undefined4 uStack_164;
  undefined1 uStack_160;
  float fStack_15c;
  float fStack_158;
  float fStack_154;
  float fStack_150;
  float fStack_14c;
  float fStack_148;
  float afStack_144 [4];
  float afStack_134 [4];
  float fStack_124;
  float fStack_120;
  float fStack_11c;
  undefined4 uStack_118;
  undefined1 auStack_114 [12];
  undefined **ppuStack_108;
  undefined4 uStack_104;
  undefined4 uStack_100;
  char cStack_fc;
  float fStack_f8;
  float fStack_f4;
  float fStack_f0;
  int iStack_ec;
  undefined1 auStack_e8 [12];
  float *pfStack_dc;
  float fStack_d8;
  float fStack_d4;
  float fStack_d0;
  undefined4 uStack_cc;
  float fStack_c8;
  float fStack_c4;
  float fStack_c0;
  float fStack_bc;
  float fStack_b8;
  float fStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined4 uStack_a8;
  int *piStack_a4;
  float fStack_a0;
  float fStack_9c;
  float fStack_98;
  float fStack_94;
  float fStack_90;
  float fStack_8c;
  int *piStack_88;
  float fStack_84;
  float fStack_80;
  float fStack_7c;
  float fStack_78;
  float fStack_74;
  float fStack_70;
  float fStack_6c;
  float fStack_68;
  float fStack_64;
  float fStack_60;
  float fStack_5c;
  float fStack_58;
  float fStack_54;
  char cStack_4d;
  int *piStack_4c;
  char cStack_45;
  float fStack_44;
  float fStack_40;
  float fStack_3c;
  int iStack_38;
  undefined1 uStack_31;
  int *piStack_30;
  int *piStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  int *piStack_1c;
  float fStack_18;
  char cStack_12;
  char cStack_11;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  cStack_12 = '\0';
  piVar6 = (int *)FUN_00465d6f();
  iVar12 = 0;
  piStack_88 = (int *)0x0;
  if (piVar6 != (int *)0x0) {
    piVar6 = (int *)(**(code **)(*piVar6 + 0x10))();
    piStack_88 = piVar6;
    iVar7 = (**(code **)(*DAT_0116f628 + 0x178))();
    if ((((iVar7 == 1) && (iVar7 = (**(code **)(*DAT_0116f628 + 0x17c))(), iVar7 == 3)) &&
        (piVar6 != (int *)0x0)) &&
       ((cVar4 = (**(code **)(*piVar6 + 0x7c))(), cVar4 == '\0' ||
        (cVar4 = (**(code **)(*piVar6 + 0x134))(), cVar4 != '\0')))) {
      pfVar8 = (float *)(**(code **)(*piVar6 + 0x418))();
      return pfVar8;
    }
  }
  iVar7 = param_1[9];
  iVar1 = *(int *)(iVar7 + 0x67c);
  piVar6 = param_1;
  if ((iVar1 != -1) && (0 < iVar1)) {
    do {
      piVar2 = (int *)piVar6[0xd];
      if (piVar2 == (int *)0x0) break;
      iVar12 = iVar12 + 1;
      piVar6 = piVar2;
    } while (iVar12 < iVar1);
  }
  iStack_ec = iVar7;
  pfVar8 = (float *)(**(code **)(*piVar6 + 0x78))();
  pfStack_dc = pfVar8;
  uVar9 = (**(code **)(*param_1 + 0x60))();
  FUN_0044e15a(uVar9);
  uVar9 = (**(code **)(*param_1 + 0x60))();
  FUN_0044e15a(uVar9);
  iStack_38 = 0;
  fStack_18 = 0.0;
  cStack_45 = '\0';
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  if (param_1[0xd] == 0) {
LAB_00749afc:
    cStack_11 = '\0';
  }
  else {
    iVar12 = (**(code **)(**(int **)(param_1[0xd] + 0x24) + 0x10))();
    cStack_11 = '\x01';
    if (iVar12 != DAT_00e99668) goto LAB_00749afc;
  }
  iVar12 = (**(code **)(*(int *)param_1[9] + 0x10))();
  if (iVar12 == DAT_00e99668) {
LAB_00749b27:
    cStack_11 = '\0';
    piVar6 = (int *)FUN_0091cb47();
    piVar6 = (int *)(**(code **)(*piVar6 + 0xc))(DAT_00e99878);
    if (piVar6 != (int *)0x0) {
      iStack_38 = (**(code **)(*piVar6 + 0x40))();
      goto LAB_00749b4d;
    }
  }
  else {
    iVar12 = FUN_0091cb47();
    iVar12 = (**(code **)(**(int **)(iVar12 + 0x24) + 0x10))();
    if (iVar12 == DAT_00e99668) goto LAB_00749b27;
LAB_00749b4d:
    if (cStack_11 != '\0') {
      iStack_38 = 4;
    }
  }
  FUN_0091cb47();
  piVar6 = (int *)FUN_00465d6f();
  (**(code **)(*piVar6 + 0x7c))(0);
  piStack_1c = (int *)FUN_0050e7ad();
  uStack_a8 = 0;
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  fStack_94 = 0.0;
  fStack_90 = 0.0;
  fStack_8c = 0.0;
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  cStack_11 = '\0';
  if ((piStack_88 != (int *)0x0) &&
     (iVar12 = (**(code **)(*piStack_88 + 0xc4))(), piVar6 = piStack_88, iVar12 != 0)) {
    piStack_30 = (int *)(**(code **)(*piStack_88 + 0xc4))();
    fVar10 = (float)(**(code **)(*piVar6 + 0x54))();
    pfVar8 = pfStack_dc;
    if (piStack_30 != (int *)fVar10) {
      cStack_11 = '\x01';
    }
  }
  uStack_104 = FUN_0091cb47();
  uStack_ac = 0;
  uStack_b0 = 0;
  uStack_100 = 0x100;
  cStack_fc = cStack_11;
  ppuStack_108 = &PTR_LAB_00dfbe8c;
  uStack_31 = 0;
  if ((piStack_1c == (int *)0x0) || (iVar12 = (**(code **)(*piStack_1c + 0x150))(), iVar12 == 0)) {
    piStack_2c = (int *)0x3f800000;
    if (_DAT_00d2b170 != *(float *)(iVar7 + 0x3b0 + iStack_38 * 4)) {
      fStack_10 = (float)param_1[0xf2] - (float)param_1[0xe2];
      fStack_c = (float)param_1[0xf3] - (float)param_1[0xe3];
      fStack_8 = (float)param_1[0xf4] - (float)param_1[0xe4];
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_30 = (int *)(float)fVar13;
      fVar10 = 0.0;
      if (0.0 <= 1.0 - (float)piStack_30 / *(float *)(iVar7 + 0x3b0 + iStack_38 * 4)) {
        fStack_10 = (float)param_1[0xf2] - (float)param_1[0xe2];
        fStack_c = (float)param_1[0xf3] - (float)param_1[0xe3];
        fStack_8 = (float)param_1[0xf4] - (float)param_1[0xe4];
        FUN_0048f7f6();
        fVar13 = (float10)_CIsqrt();
        piStack_30 = (int *)(float)fVar13;
        fVar10 = 1.0 - (float)piStack_30 / *(float *)(iVar7 + 0x3b0 + iStack_38 * 4);
      }
      fStack_18 = *(float *)(iVar7 + 0x3b0 + iStack_38 * 4);
      piStack_2c = (int *)fVar10;
    }
    uVar9 = FUN_005bddca(&fStack_84,iStack_38);
    FUN_004128d2(uVar9);
    if (iStack_38 != 1) {
      fVar10 = 0.0;
      goto LAB_00749ea7;
    }
    if (((piStack_88 != (int *)0x0) && (iVar12 = (**(code **)(*piStack_88 + 0xc4))(), iVar12 != 0))
       && (iVar12 = (**(code **)(*piStack_88 + 0xc4))(), *(int *)(iVar12 + 0x4c) != 0)) {
      iVar12 = (**(code **)(*piStack_88 + 0xc4))();
      uVar9 = (**(code **)(**(int **)(iVar12 + 0x4c) + 0x58))();
      FUN_0044e15a(uVar9);
      fStack_80 = 0.0;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_30 = (int *)(float)fVar13;
      if ((float)piStack_30 <= (float)_DAT_00d51230) {
        piStack_1c = (int *)((float)param_1[0xa9] - *(float *)(iVar7 + 0x66c));
        param_1[0xa9] = (int)piStack_1c;
        fVar10 = 0.0;
        if ((float)piStack_1c <= 0.0) goto LAB_00749ea7;
      }
      else {
        piStack_1c = (int *)(*(float *)(iVar7 + 0x66c) + (float)param_1[0xa9]);
        param_1[0xa9] = (int)piStack_1c;
        fVar10 = *(float *)(iVar7 + 0x668);
        if (fVar10 < (float)piStack_1c != (fVar10 == (float)piStack_1c)) {
          fVar10 = *(float *)(iVar7 + 0x668);
LAB_00749ea7:
          param_1[0xa9] = (int)fVar10;
        }
      }
    }
    fStack_c4 = (float)param_1[0xa9] + fStack_c4;
    FUN_0044e15a(&fStack_78);
    fStack_c = fStack_c - (float)_DAT_00e0b400;
    FUN_0044e15a(&fStack_c8);
    fStack_24 = fStack_24 + (float)_DAT_00e1ea58;
    uStack_168 = FUN_0091cb47();
    uStack_164 = 0x100;
    uStack_160 = 1;
    ppuStack_16c = &PTR_LAB_00dfbe8c;
    cVar4 = (**(code **)(*DAT_011fd0ac + 0x70))
                      (&uStack_a8,&fStack_f8,auStack_e8,&uStack_ac,&fStack_10,&fStack_28,
                       &ppuStack_16c,1,0,0,1,0);
    *(char *)(param_1 + 0x11b) = cVar4;
    if (cVar4 != '\0') {
      fVar10 = fStack_c4 - (float)_DAT_00e0b400;
      fStack_c4 = (fStack_f4 - fStack_c) - (float)_DAT_00e0b400;
      if (fVar10 < fStack_c4) {
        fStack_c4 = fVar10;
      }
      piStack_2c = (int *)0x3f800000;
    }
    uVar9 = FUN_005bce8b(&fStack_84,iStack_38);
    FUN_004128d2(uVar9);
    iVar12 = FUN_005be2e8(&fStack_84,iStack_38);
    piStack_4c = *(int **)(iVar12 + 8);
    iVar12 = FUN_005be2e8(auStack_178,iStack_38);
    fStack_60 = *(float *)(iVar12 + 4);
    pfVar11 = (float *)FUN_005be2e8(&fStack_d4,iStack_38);
    piStack_1c = (int *)*pfVar11;
    fStack_84 = (fStack_c8 - (float)piStack_1c) * (float)piStack_2c + (float)piStack_1c;
    fStack_80 = (fStack_c4 - fStack_60) * (float)piStack_2c + fStack_60;
    fStack_7c = (fStack_c0 - (float)piStack_4c) * (float)piStack_2c + (float)piStack_4c;
    FUN_004128d2(&fStack_84);
    iVar12 = FUN_005bd3a9(&fStack_d4,iStack_38);
    fStack_60 = *(float *)(iVar12 + 8);
    iVar12 = FUN_005bd3a9(auStack_178,iStack_38);
    piStack_1c = *(int **)(iVar12 + 4);
    pfVar11 = (float *)FUN_005bd3a9(&fStack_84,iStack_38);
    piStack_4c = (int *)*pfVar11;
    fStack_10 = (fStack_5c - (float)piStack_4c) * (float)piStack_2c + (float)piStack_4c;
    fStack_c = (fStack_58 - (float)piStack_1c) * (float)piStack_2c + (float)piStack_1c;
    fStack_8 = (fStack_54 - fStack_60) * (float)piStack_2c + fStack_60;
    FUN_004128d2(&fStack_10);
  }
  else {
    pfVar11 = (float *)(iVar7 + 0x3c8 + iStack_38 * 4);
    cStack_45 = '\x01';
    if (_DAT_00d2b170 != *pfVar11) {
      fStack_18 = *pfVar11;
      param_1[0xa6] = (int)fStack_18;
    }
    uVar9 = FUN_005be806(&fStack_10,iStack_38);
    FUN_004128d2(uVar9);
    uVar9 = FUN_005bd8c7(&fStack_10,iStack_38);
    FUN_004128d2(uVar9);
    uVar9 = FUN_005bddca(&fStack_10,iStack_38);
    FUN_004128d2(uVar9);
    uVar9 = FUN_005bce8b(&fStack_10,iStack_38);
    FUN_004128d2(uVar9);
    cStack_12 = '\x01';
  }
  FUN_0048f7f6();
  fVar13 = (float10)_CIsqrt();
  piStack_30 = (int *)(float)fVar13;
  if ((float)piStack_30 != _DAT_00d259c4) {
    uVar9 = FUN_0050e727(&fStack_c8,&fStack_c8);
    FUN_004128d2(uVar9);
  }
  FUN_0044e15a(&fStack_78);
  FUN_0048f7f6();
  fVar13 = (float10)_CIsqrt();
  piStack_30 = (int *)(float)fVar13;
  if ((float)piStack_30 != 0.0) {
    uVar9 = FUN_0050e727(auStack_114,auStack_114);
    FUN_004128d2(uVar9);
  }
  afStack_144[3] = 1.0;
  afStack_144[0] = 0.0;
  afStack_144[1] = 0.0;
  afStack_144[2] = 0.0;
  afStack_134[0] = 0.0;
  afStack_134[1] = 0.0;
  afStack_134[2] = 0.0;
  piStack_2c = (int *)afStack_144[3];
  if (param_3 != '\0') {
    piStack_2c = (int *)_DAT_00d2b170;
  }
  fStack_10 = *pfVar8 * fStack_6c;
  fStack_c = fStack_6c * pfVar8[1];
  fStack_8 = fStack_6c * pfVar8[2];
  fStack_64 = pfVar8[6] * fStack_68;
  fStack_84 = (float)piStack_2c * -pfVar8[8];
  fStack_80 = -pfVar8[9] * (float)piStack_2c;
  fStack_7c = -pfVar8[10] * (float)piStack_2c;
  fStack_6c = fStack_84 + pfVar8[4] * fStack_68;
  fStack_68 = fStack_80 + pfVar8[5] * fStack_68;
  fStack_64 = fStack_7c + fStack_64;
  fStack_28 = fStack_6c + fStack_10;
  fStack_24 = fStack_68 + fStack_c;
  fStack_20 = fStack_64 + fStack_8;
  afStack_134[3] = afStack_144[3];
  FUN_004128d2(&fStack_28);
  FUN_004975df();
  fVar10 = _DAT_00d2b170;
  if (param_3 == '\0') {
    fVar10 = 1.0;
  }
  fStack_6c = *pfVar8 * fStack_5c;
  fStack_68 = fStack_5c * pfVar8[1];
  fStack_64 = fStack_5c * pfVar8[2];
  fStack_84 = pfVar8[4] * fStack_58;
  fStack_80 = pfVar8[5] * fStack_58;
  fStack_7c = pfVar8[6] * fStack_58;
  fStack_10 = fVar10 * -pfVar8[8] + fStack_84;
  fStack_c = -pfVar8[9] * fVar10 + fStack_80;
  fStack_8 = -pfVar8[10] * fVar10 + fStack_7c;
  fStack_28 = fStack_10 + fStack_6c;
  fStack_24 = fStack_c + fStack_68;
  fStack_20 = fStack_8 + fStack_64;
  FUN_004128d2(&fStack_28);
  FUN_004975df();
  fVar14 = (float10)FUN_0048f7f6();
  fVar13 = (float10)0;
  pfVar8 = afStack_144;
  if (fVar13 < fVar14) {
    uStack_cc = 0x3f800000;
    fStack_d8 = (float)fVar13;
    fStack_d4 = (float)fVar13;
    fStack_d0 = (float)fVar13;
    FUN_0084f8bb(param_1 + 0x9a,pfVar8,0x3f800000);
    FUN_004975df();
    pfVar8 = &fStack_d8;
  }
  FUN_007313b5(pfVar8);
  fVar14 = (float10)FUN_0048f7f6();
  fVar13 = (float10)0;
  pfVar8 = afStack_134;
  if (fVar13 < fVar14) {
    uStack_cc = 0x3f800000;
    fStack_d8 = (float)fVar13;
    fStack_d4 = (float)fVar13;
    fStack_d0 = (float)fVar13;
    FUN_0084f8bb(param_1 + 0x9e,pfVar8,0x3f800000);
    FUN_004975df();
    pfVar8 = &fStack_d8;
  }
  FUN_007313b5(pfVar8);
  fVar10 = fStack_18;
  if (0.0 < (float)param_1[0xa2]) {
    if (((int *)param_1[0x13] != (int *)0x0) && (*_DAT_01124db4 != 0.0)) {
      uVar9 = (**(code **)(*(int *)param_1[0x13] + 0x74))();
      fVar13 = (float10)FUN_0048f7d2(uVar9);
      fStack_18 = fStack_18 - *_DAT_01124db4 * (float)fVar13;
    }
    fVar10 = (float)param_1[0xa2] * (float)_DAT_00d2b190 + fStack_18;
  }
  param_1[0xa2] = (int)fVar10;
  fVar10 = (float)param_1[0xa2];
  fStack_150 = (float)param_1[0x9a] * fVar10 + fStack_124;
  fStack_14c = fStack_120 + (float)param_1[0x9b] * fVar10;
  fStack_148 = fStack_11c + (float)param_1[0x9c] * fVar10;
  fVar10 = (float)param_1[0xa2];
  fStack_15c = (float)param_1[0x9e] * fVar10 + fStack_78;
  fStack_158 = fStack_74 + (float)param_1[0x9f] * fVar10;
  fStack_154 = fStack_70 + (float)param_1[0xa0] * fVar10;
  fStack_10 = 0.0;
  fStack_c = 1.0;
  fStack_8 = 0.0;
  FUN_00850ef1(&fStack_78,&fStack_10);
  fStack_10 = 0.0;
  fStack_c = 1.0;
  pfVar8 = (float *)(param_1 + 0xd6);
  fStack_8 = 0.0;
  FUN_00850ef1(&fStack_124,&fStack_10);
  iVar12 = (**(code **)(*(int *)param_1[9] + 0x10))();
  if (iVar12 == DAT_00e99668) {
LAB_0074a502:
    (**(code **)(*(int *)param_1[0xd] + 0x60))();
  }
  else {
    iVar12 = FUN_0091cb47();
    iVar12 = (**(code **)(**(int **)(iVar12 + 0x24) + 0x10))();
    if (iVar12 == DAT_00e99668) goto LAB_0074a502;
  }
  uStack_118 = (**(code **)(*DAT_011fd0ac + 0x11c))();
  fStack_6c = (float)param_1[0xf2] - fStack_44;
  fStack_68 = (float)param_1[0xf3] - fStack_40;
  fStack_64 = (float)param_1[0xf4] - fStack_3c;
  FUN_004975df();
  if (cStack_45 == '\0') {
    (**(code **)(*DAT_011fd0ac + 0x118))(2);
    if ((float)param_1[0xa6] < _DAT_00d2b098) {
      param_1[0xa6] = (int)fStack_18;
      param_1[0xa8] = _DAT_00d72188;
    }
    fStack_10 = (float)param_1[0xf2] - fStack_78;
    fStack_c = (float)param_1[0xf3] - fStack_74;
    fStack_8 = (float)param_1[0xf4] - fStack_70;
    FUN_004128d2(&fStack_10);
    FUN_004975df();
    uVar9 = FUN_0084f4ff();
    FUN_004128d2(uVar9);
    fStack_10 = fStack_6c * fStack_18;
    fStack_c = fStack_68 * fStack_18;
    fStack_8 = fStack_64 * fStack_18;
    (**(code **)(*DAT_011fd0ac + 0x70))
              (&uStack_a8,&fStack_f8,auStack_e8,&uStack_ac,&fStack_44,&fStack_10,&ppuStack_108,1,0,0
               ,1,0);
    fStack_10 = fStack_f8 - fStack_78;
    fStack_c = fStack_f4 - fStack_74;
    fStack_8 = fStack_f0 - fStack_70;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    if ((float)fVar13 < fStack_18 + (float)_DAT_00e1ea48) {
      fVar10 = (float)fVar13 / (fStack_18 + (float)_DAT_00e1ea48);
      if (1.0 < fVar10) {
        fVar10 = 1.0;
      }
      fVar10 = 1.0 - fVar10;
      param_1[0xa5] = (int)fVar10;
      param_1[0xa4] = 0;
      pfVar11 = (float *)FUN_005be2e8(&fStack_d4,iStack_38);
      fStack_84 = fVar10 * *pfVar11;
      fStack_80 = pfVar11[1] * fVar10;
      fStack_7c = pfVar11[2] * fVar10;
      fVar10 = (float)_DAT_00d2b030;
      fStack_28 = fStack_f8 - fStack_a0 * fVar10;
      fStack_24 = fStack_f4 - fStack_9c * fVar10;
      fStack_20 = fStack_f0 - fVar10 * fStack_98;
      fStack_10 = fStack_28 + fStack_84;
      fStack_c = fStack_24 + fStack_80;
      fStack_8 = fStack_20 + fStack_7c;
      FUN_004128d2(&fStack_10);
      fStack_10 = (float)param_1[0xe2] - fStack_78;
      fStack_c = (float)param_1[0xe3] - fStack_74;
      fStack_8 = (float)param_1[0xe4] - fStack_70;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      cStack_12 = '\x01';
      param_1[0xa6] = (int)(float)fVar13;
    }
  }
  piStack_2c = _DAT_00d743f4;
  fVar13 = (float10)(**(code **)(*DAT_011d8368 + 0x6c))(fStack_44,fStack_3c);
  fVar10 = (float)fVar13;
  if (fVar10 <= fStack_40) {
LAB_0074a9a2:
    if (cStack_12 != '\0') goto LAB_0074add0;
    fStack_10 = fStack_a0 * fStack_18;
    fStack_c = fStack_9c * fStack_18;
    fStack_8 = fStack_98 * fStack_18;
    fStack_5c = fStack_10 + fStack_44;
    fStack_58 = fStack_c + fStack_40;
    fStack_54 = fStack_8 + fStack_3c;
    uVar9 = FUN_0084f4ff();
    FUN_004128d2(uVar9);
    piStack_1c = _DAT_00d743f4;
    piStack_30 = _DAT_00d743f4;
    piStack_4c = _DAT_00d743f4;
    piStack_a4 = _DAT_00d743f4;
    cVar4 = (**(code **)(*DAT_011d8368 + 0x8c))
                      (&fStack_44,&fStack_5c,&fStack_94,&uStack_b0,auStack_e8,&uStack_31,1);
    if (cVar4 != '\0') {
      fStack_10 = fStack_44 - fStack_94;
      fStack_c = fStack_40 - fStack_90;
      fStack_8 = fStack_3c - fStack_8c;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_1c = (int *)((float)fVar13 - (float)_DAT_00e1ea50);
    }
    fStack_58 = fStack_58 - (float)_DAT_00d51230;
    uVar9 = FUN_0084f4ff();
    FUN_004128d2(uVar9);
    cStack_45 = (**(code **)(*DAT_011d8368 + 0x8c))
                          (&fStack_44,&fStack_5c,&fStack_94,&uStack_b0,auStack_e8,&uStack_31,1);
    if (cStack_45 != '\0') {
      fStack_10 = fStack_44 - fStack_94;
      fStack_c = fStack_40 - fStack_90;
      fStack_8 = fStack_3c - fStack_8c;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_30 = (int *)((float)fVar13 - (float)_DAT_00e1ea50);
    }
    fStack_60 = *_DAT_01124de0;
    fStack_10 = *pfVar8 * fStack_60;
    fStack_c = (float)param_1[0xd7] * fStack_60;
    fStack_8 = (float)param_1[0xd8] * fStack_60;
    fStack_28 = (float)param_1[0xf2] + fStack_10;
    fStack_24 = (float)param_1[0xf3] + fStack_c;
    fStack_20 = (float)param_1[0xf4] + fStack_8;
    FUN_004128d2(&fStack_28);
    uVar9 = FUN_0084f4ff();
    FUN_004128d2(uVar9);
    cStack_11 = (**(code **)(*DAT_011d8368 + 0x8c))
                          (&fStack_44,&fStack_5c,&fStack_94,&uStack_b0,auStack_e8,&uStack_31,1);
    if (cStack_11 != '\0') {
      fStack_10 = fStack_44 - fStack_94;
      fStack_c = fStack_40 - fStack_90;
      fStack_8 = fStack_3c - fStack_8c;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_4c = (int *)((float)fVar13 - (float)_DAT_00e1ea50);
    }
    fStack_60 = *_DAT_01124de0;
    fStack_28 = -*pfVar8 * fStack_60;
    fStack_24 = -(float)param_1[0xd7] * fStack_60;
    fStack_20 = -(float)param_1[0xd8] * fStack_60;
    fStack_10 = fStack_28 + (float)param_1[0xf2];
    fStack_c = (float)param_1[0xf3] + fStack_24;
    fStack_8 = (float)param_1[0xf4] + fStack_20;
    FUN_004128d2(&fStack_10);
    uVar9 = FUN_0084f4ff();
    FUN_004128d2(uVar9);
    cStack_4d = (**(code **)(*DAT_011d8368 + 0x8c))
                          (&fStack_44,&fStack_5c,&fStack_94,&uStack_b0,auStack_e8,&uStack_31,1);
    if (cStack_4d != '\0') {
      fStack_10 = fStack_44 - fStack_94;
      fStack_c = fStack_40 - fStack_90;
      fStack_8 = fStack_3c - fStack_8c;
      FUN_0048f7f6();
      fVar13 = (float10)_CIsqrt();
      piStack_a4 = (int *)((float)fVar13 - (float)_DAT_00e1ea50);
    }
    if (((cVar4 == '\0') && (cStack_45 == '\0')) && ((cStack_11 == '\0' && (cStack_4d == '\0'))))
    goto LAB_0074add0;
    if ((float)piStack_a4 <= (float)piStack_4c) {
      _param_3 = piStack_a4;
    }
    else {
      _param_3 = piStack_4c;
    }
    if ((float)_param_3 <= (float)piStack_30) {
      if ((float)piStack_a4 <= (float)piStack_4c) {
        _param_3 = piStack_a4;
      }
      else {
        _param_3 = piStack_4c;
      }
    }
    else {
      _param_3 = piStack_30;
    }
    piStack_2c = piStack_1c;
    if ((float)_param_3 <= (float)piStack_1c) {
      if ((float)piStack_a4 <= (float)piStack_4c) {
        _param_3 = piStack_a4;
      }
      else {
        _param_3 = piStack_4c;
      }
      piVar6 = piStack_30;
      if (((float)piStack_30 < (float)_param_3) ||
         (piVar6 = piStack_4c, piStack_2c = piStack_a4, (float)piStack_4c < (float)piStack_a4)) {
        piStack_2c = piVar6;
      }
    }
    piStack_2c = (int *)((float)piStack_2c - (float)param_1[0xa9]);
    fStack_10 = (float)piStack_2c * fStack_a0;
    fStack_c = fStack_9c * (float)piStack_2c;
    fStack_8 = fStack_98 * (float)piStack_2c;
    fStack_28 = fStack_10 + fStack_78;
    fStack_24 = fStack_c + fStack_74;
    fStack_20 = fStack_8 + fStack_70;
    FUN_004128d2(&fStack_28);
    fStack_10 = (float)param_1[0xe2] - fStack_78;
    fStack_c = (float)param_1[0xe3] - fStack_74;
    fStack_8 = (float)param_1[0xe4] - fStack_70;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    cStack_12 = '\x01';
  }
  else {
    cStack_12 = '\x01';
    fStack_40 = fVar10 + (float)_DAT_00d6c198;
    fStack_9c = -fStack_9c;
    fStack_10 = fStack_a0 * fStack_18;
    fStack_c = fStack_9c * fStack_18;
    fStack_8 = fStack_98 * fStack_18;
    fStack_5c = fStack_10 + fStack_44;
    fStack_54 = fStack_8 + fStack_3c;
    fStack_58 = fVar10 + (float)_DAT_00d2b090;
    if (fVar10 + (float)_DAT_00d2b090 <= fStack_c + fStack_40) {
      fStack_58 = fStack_c + fStack_40;
    }
    cVar4 = (**(code **)(*DAT_011d8368 + 0x8c))
                      (&fStack_44,&fStack_5c,&fStack_94,&uStack_b0,auStack_e8,&uStack_31,1);
    if (cVar4 == '\0') {
      fStack_9c = 0.0;
      FUN_004975df();
      fStack_10 = fStack_a0 * fStack_18;
      fStack_c = fStack_9c * fStack_18;
      fStack_8 = fStack_98 * fStack_18;
      fStack_28 = fStack_10 + fStack_44;
      fStack_24 = fStack_c + fStack_40;
      fStack_20 = fStack_8 + fStack_3c;
      FUN_004128d2(&fStack_28);
      fVar13 = (float10)(**(code **)(*DAT_011d8368 + 0x6c))(param_1[0xe2],param_1[0xe4]);
      fVar10 = (float)param_1[0xe3] + (float)_DAT_00d2b030;
      fVar3 = (float)_DAT_00d2b030 + (float)fVar13;
      if (fVar3 < fVar10) {
        fVar3 = fVar10;
      }
      param_1[0xe3] = (int)fVar3;
      goto LAB_0074a9a2;
    }
    fStack_10 = fStack_44 - fStack_94;
    fStack_c = fStack_40 - fStack_90;
    fStack_8 = fStack_3c - fStack_8c;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    piStack_2c = (int *)(float)fVar13;
    FUN_004128d2(&fStack_94);
    fVar13 = (float10)(**(code **)(*DAT_011d8368 + 0x6c))(fStack_94,fStack_8c);
    fVar10 = (float)param_1[0xe3] + (float)_DAT_00d2b030;
    fVar3 = (float)_DAT_00d2b030 + (float)fVar13;
    if (fVar3 < fVar10) {
      fVar3 = fVar10;
    }
    param_1[0xe3] = (int)fVar3;
    fStack_10 = (float)param_1[0xe2] - fStack_78;
    fStack_c = (float)param_1[0xe3] - fStack_74;
    fStack_8 = (float)param_1[0xe4] - fStack_70;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
  }
  param_1[0xa6] = (int)(float)fVar13;
LAB_0074add0:
  uVar9 = FUN_0084f4ff();
  FUN_0044e15a(uVar9);
  fStack_8 = *_DAT_01124de0;
  fStack_10 = fStack_8 * *pfVar8;
  fStack_c = (float)param_1[0xd7] * fStack_8;
  fStack_8 = (float)param_1[0xd8] * fStack_8;
  fStack_28 = fStack_10 + (float)param_1[0xf2];
  fStack_24 = (float)param_1[0xf3] + fStack_c;
  fStack_20 = (float)param_1[0xf4] + fStack_8;
  fStack_5c = fStack_28 - fStack_44;
  fStack_58 = fStack_24 - fStack_40;
  fStack_54 = fStack_20 - fStack_3c;
  FUN_004975df();
  fStack_10 = fStack_5c * fStack_18;
  fStack_c = fStack_58 * fStack_18;
  fStack_8 = fStack_54 * fStack_18;
  cStack_4d = (**(code **)(*DAT_011fd0ac + 0x70))
                        (&uStack_a8,&fStack_bc,auStack_e8,&uStack_ac,&fStack_44,&fStack_10,
                         &ppuStack_108,1,0,0,1,0);
  piStack_a4 = _DAT_00d743f4;
  if (cStack_4d != '\0') {
    fStack_10 = fStack_44 - fStack_bc;
    fStack_c = fStack_40 - fStack_b8;
    fStack_8 = fStack_3c - fStack_b4;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    piStack_a4 = (int *)(float)fVar13;
  }
  uVar9 = FUN_0084f4ff();
  FUN_004128d2(uVar9);
  fVar10 = *_DAT_01124de0;
  fStack_10 = -*pfVar8 * fVar10 + (float)param_1[0xf2];
  fStack_c = (float)param_1[0xf3] + -(float)param_1[0xd7] * fVar10;
  fStack_8 = (float)param_1[0xf4] + -(float)param_1[0xd8] * fVar10;
  fStack_28 = fStack_10 - fStack_44;
  fStack_24 = fStack_c - fStack_40;
  fStack_20 = fStack_8 - fStack_3c;
  FUN_004128d2(&fStack_28);
  FUN_004975df();
  fStack_10 = fStack_5c * fStack_18;
  fStack_c = fStack_58 * fStack_18;
  fStack_8 = fStack_54 * fStack_18;
  cVar4 = (**(code **)(*DAT_011fd0ac + 0x70))
                    (&uStack_a8,&fStack_bc,auStack_e8,&uStack_ac,&fStack_44,&fStack_10,&ppuStack_108
                     ,1,0,0,1,0);
  piStack_30 = _DAT_00d743f4;
  if (cVar4 != '\0') {
    fStack_10 = fStack_44 - fStack_bc;
    fStack_c = fStack_40 - fStack_b8;
    fStack_8 = fStack_3c - fStack_b4;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    piStack_30 = (int *)(float)fVar13;
  }
  uVar9 = FUN_0084f4ff();
  FUN_004128d2(uVar9);
  piStack_1c = (int *)*_DAT_01124de0;
  fStack_10 = -(float)param_1[0xda] * (float)piStack_1c + (float)param_1[0xf2];
  fStack_c = (float)param_1[0xf3] + -(float)param_1[0xdb] * (float)piStack_1c;
  fStack_8 = (float)param_1[0xf4] + -(float)param_1[0xdc] * (float)piStack_1c;
  fStack_28 = fStack_10 - fStack_44;
  fStack_24 = fStack_c - fStack_40;
  fStack_20 = fStack_8 - fStack_3c;
  FUN_004128d2(&fStack_28);
  FUN_004975df();
  fStack_10 = fStack_5c * fStack_18;
  fStack_c = fStack_58 * fStack_18;
  fStack_8 = fStack_54 * fStack_18;
  cVar5 = (**(code **)(*DAT_011fd0ac + 0x70))
                    (&uStack_a8,&fStack_bc,auStack_e8,&uStack_ac,&fStack_44,&fStack_10,&ppuStack_108
                     ,1,0,0,1,0);
  piStack_4c = _DAT_00d743f4;
  if (cVar5 != '\0') {
    fStack_10 = fStack_44 - fStack_bc;
    fStack_c = fStack_40 - fStack_b8;
    fStack_8 = fStack_3c - fStack_b4;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    piStack_4c = (int *)(float)fVar13;
  }
  if (((cVar4 != '\0') || (cStack_4d != '\0')) || (cVar5 != '\0')) {
    if ((float)piStack_a4 <= (float)piStack_30) {
      _param_3 = piStack_a4;
    }
    else {
      _param_3 = piStack_30;
    }
    if ((float)_param_3 <= (float)piStack_4c) {
      if ((float)piStack_a4 <= (float)piStack_30) {
        _param_3 = piStack_a4;
      }
      else {
        _param_3 = piStack_30;
      }
    }
    else {
      _param_3 = piStack_4c;
    }
    piVar6 = piStack_2c;
    if ((float)_param_3 <= (float)piStack_2c) {
      if ((float)piStack_a4 <= (float)piStack_30) {
        _param_3 = piStack_a4;
      }
      else {
        _param_3 = piStack_30;
      }
      piVar2 = piStack_4c;
      if (((float)piStack_4c < (float)_param_3) ||
         (piVar2 = piStack_30, piVar6 = piStack_a4, (float)piStack_30 < (float)piStack_a4)) {
        piVar6 = piVar2;
      }
    }
    piStack_1c = (int *)param_1[0xa5];
    pfVar11 = (float *)FUN_005be2e8(&fStack_d4,iStack_38);
    fStack_84 = (float)piStack_1c * *pfVar11;
    fStack_80 = pfVar11[1] * (float)piStack_1c;
    fStack_7c = pfVar11[2] * (float)piStack_1c;
    fVar10 = (float)piVar6 - (float)_DAT_00e1ea48;
    fStack_28 = fVar10 * fStack_6c + fStack_44;
    fStack_24 = fStack_68 * fVar10 + fStack_40;
    fStack_20 = fStack_64 * fVar10 + fStack_3c;
    fStack_10 = fStack_28 + fStack_84;
    fStack_c = fStack_24 + fStack_80;
    fStack_8 = fStack_20 + fStack_7c;
    FUN_004128d2(&fStack_10);
    fStack_10 = (float)param_1[0xe2] - fStack_78;
    fStack_c = (float)param_1[0xe3] - fStack_74;
    fStack_8 = (float)param_1[0xe4] - fStack_70;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    cStack_12 = '\x01';
    param_1[0xa6] = (int)(float)fVar13;
  }
  uVar9 = FUN_0084f4ff();
  FUN_004128d2(uVar9);
  cVar4 = (**(code **)(*DAT_011fd0ac + 0x70))
                    (&uStack_a8,&fStack_bc,auStack_e8,&uStack_ac,param_1 + 0xe2,param_1 + 0xda,
                     &ppuStack_108,1,0,0,1,0);
  *(char *)((int)param_1 + 0x46d) = cVar4;
  if (cVar4 != '\0') {
    if (fStack_b8 - (float)_DAT_00e0b400 < (float)param_1[0xe3]) {
      param_1[0xe3] = (int)(fStack_b8 - (float)_DAT_00e0b400);
    }
    fStack_10 = (float)param_1[0xe2] - fStack_78;
    fStack_c = (float)param_1[0xe3] - fStack_74;
    fStack_8 = (float)param_1[0xe4] - fStack_70;
    FUN_0048f7f6();
    fVar13 = (float10)_CIsqrt();
    cStack_12 = '\x01';
    param_1[0xa6] = (int)(float)fVar13;
  }
  if (cStack_12 == '\0') {
    if (((float)param_1[0xaa] - (float)param_1[0xa8]) / *(float *)(iStack_ec + 0x728) <= 1.0) {
      piStack_30 = (int *)(fStack_18 - (float)param_1[0xa7]);
      fVar13 = (float10)_CIsin();
      param_1[0xa6] = (int)((float)fVar13 * (float)piStack_30 + (fStack_18 - (float)piStack_30));
    }
    fStack_8 = fStack_68 + fStack_68;
    if (fStack_8 <= (float)param_1[0xa6]) {
      fStack_8 = (float)param_1[0xa6];
    }
    param_1[0xa6] = (int)fStack_8;
    fStack_10 = fStack_8 * fStack_a0;
    fStack_c = fStack_9c * fStack_8;
    fStack_8 = fStack_98 * fStack_8;
    fStack_28 = fStack_10 + fStack_78;
    fStack_24 = fStack_c + fStack_74;
    fStack_20 = fStack_8 + fStack_70;
    FUN_004128d2(&fStack_28);
  }
  else {
    param_1[0xa8] = param_1[0xaa];
    param_1[0xa7] = param_1[0xa6];
  }
  FUN_00473d18(pfStack_dc);
  piVar6 = piStack_88;
  FUN_007481ea(piStack_88,in_stack_fffffd68);
  (**(code **)(*DAT_011fd0ac + 0x118))(uStack_118);
  FUN_006cbe36((float)param_1[0x119] + (float)param_1[0x118] + (float)param_1[0x11a] +
               (float)param_1[0x101]);
  if (piVar6 != (int *)0x0) {
    iVar12 = *piVar6;
    FUN_00473d18(pfVar8);
    (**(code **)(iVar12 + 0x414))();
  }
  param_1[0xa3] = param_1[0xaa];
  return pfVar8;
}


