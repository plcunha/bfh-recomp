// 007aa035 FUN_007aa035 [[007aa035, 007aa9b3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007aa035(int *param_1,float param_2,uint param_3)

{
  float fVar1;
  int *piVar2;
  int *piVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  float *pfVar8;
  int iVar9;
  undefined4 uVar10;
  float10 fVar11;
  float10 fVar12;
  float10 fVar13;
  float10 fVar14;
  float10 fVar15;
  float10 fVar16;
  float fVar17;
  float fVar18;
  float fStack_20;
  float fStack_8;
  
  if ((((param_3 >> 2 & 1) == 0) && (0.0 < (float)param_1[0xa7])) &&
     (fVar18 = (float)param_1[0xa7], param_1[0xa7] = (int)(fVar18 - param_2),
     fVar18 - param_2 <= 0.0)) {
    param_1[0xa7] = (int)_DAT_00d2b170;
    (**(code **)(*param_1 + 0x54))(0,0x800);
    return;
  }
  iVar6 = FUN_0091cb47();
  fStack_20 = 0.0;
  piVar2 = *(int **)(iVar6 + 0x4c);
  if ((char)param_1[0xac] == '\0') {
    uVar7 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    if (((uVar7 & 0x20) != 0) && ((char)param_1[0x97] != '\0')) {
      iVar6 = param_1[0x96];
      fVar18 = *(float *)(iVar6 + 0x738);
      if (*(int *)(iVar6 + 0x718) == 0x40) {
        fVar17 = (float)param_1[0x6e];
      }
      else {
        fVar17 = (float)param_1[0x6c];
      }
      if (((*(char *)(iVar6 + 0x71c) == '\0') || (_DAT_00e123b8 <= fVar17)) ||
         (iVar6 = (**(code **)(*piVar2 + 0x58))(), fVar18 <= ABS(*(float *)(iVar6 + 4)))) {
        bVar4 = false;
      }
      else {
        bVar4 = true;
      }
      iVar6 = FUN_0074e8f0();
      fVar11 = (float10)0;
      fVar18 = _DAT_00d2b170;
      if (fVar11 < (float10)*(float *)(iVar6 + 8)) {
        fVar18 = 1.0;
      }
      if (!bVar4) {
        iVar6 = param_1[0x96];
        fVar11 = (float10)(**(code **)(*(int *)(iVar6 + 0x370) + 0x2c))();
        fVar17 = (float)fVar11;
        fVar11 = (float10)(**(code **)(*(int *)(iVar6 + 0x370) + 0x24))(fVar17);
        fVar11 = (float10)FUN_007a79c6((float)param_1[0x6e] * fVar18,(float)fVar11,fVar17);
      }
      if (bVar4) {
        fVar18 = *(float *)(param_1[0x96] + 0x73c);
      }
      else {
        fVar18 = *(float *)(param_1[0x96] + 0x714);
      }
      if (fVar18 <= 0.0) {
        fVar11 = (float10)(float)fVar11;
      }
      else {
        fVar11 = (float10)FUN_007a7c4d((float)fVar11,param_2,param_1[0xa0],fVar18);
      }
      param_1[0xa0] = (int)(float)fVar11;
      iVar6 = FUN_0074e8f0();
      fVar18 = _DAT_00d2b170;
      if (0.0 < *(float *)(iVar6 + 8)) {
        fVar18 = 1.0;
      }
      param_1[0x6e] = (int)fVar18;
    }
    if (((char)param_1[0xac] == '\0') &&
       (uVar7 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))(), (uVar7 & 0x10) != 0)) {
      param_1[0x6e] = 0x3f800000;
    }
  }
  if (param_1[0xd] == 0) {
    return;
  }
  if ((char)param_1[0xac] != '\0') {
    param_1[0x6c] = 0;
    param_1[0x6d] = 0;
    param_1[0x6e] = param_1[0xab];
  }
  iVar6 = param_1[0x6e];
  param_1[0x6e] = (int)((float)param_1[0x6e] * (float)param_1[0xa3]);
  pfVar8 = (float *)FUN_0074eb18();
  if (*pfVar8 != 0.0) {
    FUN_00659357(param_1[0x96],0,param_2);
  }
  iVar9 = FUN_0074eb18();
  if (*(float *)(iVar9 + 4) != 0.0) {
    FUN_00659357(param_1[0x96],1,param_2);
  }
  iVar9 = FUN_0074eb18();
  if (*(float *)(iVar9 + 8) != 0.0) {
    FUN_00659357(param_1[0x96],2,param_2);
  }
  fStack_8 = (float)param_1[0x6e];
  if (0.0 < *(float *)(param_1[0x96] + 0x2b0)) {
    fStack_20 = (float)param_1[0x66] / *(float *)(param_1[0x96] + 0x2b0);
  }
  param_1[0x6e] = iVar6;
  cVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  uVar10 = _DAT_00d2b0ec;
  if (cVar5 < '\0') {
    uVar10 = _DAT_00e45a48;
  }
  FUN_007a9e46(param_1[0x6e],uVar10);
  if ((char)param_1[0xac] == '\0') {
    uVar7 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    if (((uVar7 & 0x20) == 0) || (*(char *)(param_1[0x96] + 0x724) == '\0')) {
      fVar11 = (float10)FUN_007a9c96();
      param_1[0xa5] = 0;
      param_1[0xa6] = 0;
      cVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
      if (cVar5 < '\0') {
        FUN_007a9d31(fStack_8,param_2);
        fVar18 = (float)param_1[0x9b];
        if (ABS(fVar18) < (float)_DAT_00d78bc8) {
          if ((param_1[0xa4] != 1) || (_DAT_00d72778 <= (float)param_1[0x6e])) {
            if ((param_1[0xa4] == 0) && ((float)_DAT_00dcae00 < (float)param_1[0x6e])) {
              param_1[0xad] = 1;
            }
          }
          else {
            param_1[0xad] = -1;
          }
        }
        fVar17 = *(float *)(param_1[0x96] + 0x764);
        fVar1 = (float)param_1[0xa3];
        fVar11 = (float10)FUN_004873c3(0,(ABS((float)fVar11) - fVar17) /
                                         (*(float *)(param_1[0x96] + 0x768) - fVar17));
        fStack_8 = (float)(((float10)1 - (float10)fVar1) * (float10)ABS(fVar18) +
                          fVar11 * (float10)fVar1);
        if (param_1[0xa4] != 0) goto LAB_007aa5a1;
        fVar11 = -(float10)fStack_8;
      }
      else {
        FUN_007a9d31(fStack_8,param_2);
        fVar16 = (float10)(**(code **)(*param_1 + 0x1a0))(param_1[0xa4]);
        fVar12 = (float10)(**(code **)(*param_1 + 0x1a0))(param_1[0xa4]);
        fVar13 = (float10)(**(code **)(*param_1 + 0x1a4))();
        fVar18 = *_DAT_011d5d7c;
        fVar14 = (float10)(**(code **)(*param_1 + 0x1a0))(1);
        fVar15 = (float10)(**(code **)(*param_1 + 0x1a0))(1);
        fVar11 = (float10)FUN_00406680((fStack_8 - (float)fVar11) *
                                       (float)(((float10)(double)(fVar13 * (float10)fVar18 *
                                                                  (float10)(float)fVar16 *
                                                                 (float10)(float)fVar12) /
                                               (fVar15 * (float10)(double)fVar14)) /
                                              (float10)_DAT_00d593b0) + (float)param_1[0x9b],
                                       _DAT_00d2b170,0x3f800000);
      }
    }
    else {
      fVar11 = (float10)1;
    }
    fStack_8 = (float)fVar11;
  }
LAB_007aa5a1:
  if ((char)param_1[0x97] == '\0') {
    if ((int *)param_1[0x22] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0x22] + 0x40))(0);
    }
    fStack_8 = 0.0;
    if ((char)param_1[0xac] == '\0') {
      param_1[0x9b] = 0;
      param_1[0xa0] = 0;
    }
  }
  fVar18 = _DAT_00d2b170;
  fVar11 = (float10)FUN_0050104d(fStack_8,_DAT_00df4f00);
  fVar11 = (float10)FUN_004873c3((float)fVar11,fVar18);
  iVar6 = param_1[0x96];
  fStack_8 = (float)fVar11;
  if (0.0 < *(float *)(iVar6 + 0x6f0)) {
    fVar18 = ABS(fStack_8) * *(float *)(iVar6 + 0x6f0) + (float)param_1[0x98];
    param_1[0x98] = (int)fVar18;
    fVar18 = fVar18 - *(float *)(iVar6 + 0x6f4);
    param_1[0x98] = (int)fVar18;
    if (NAN(fVar18) || 1.0 < fVar18 == (fVar18 == 1.0)) {
      if (fVar18 < 0.0) {
        param_1[0x98] = 0;
      }
    }
    else {
      fStack_8 = 0.0;
      *(undefined1 *)(param_1 + 0x97) = 0;
      param_1[0x98] = 0x3f800000;
    }
  }
  if ((char)param_1[0xac] == '\0') {
    param_1[0x9b] = (int)fStack_8;
    param_1[0x9f] = (int)fStack_20;
  }
  if ((((float)param_1[0xa3] < 1.0) || (param_1[0xad] != 0)) || ((char)param_1[0xa1] == '\x01')) {
    iVar9 = param_1[0xad];
    if ((iVar9 == 0) && ((char)param_1[0xa1] != '\x01')) {
      fVar11 = (float10)FUN_0050104d((param_2 + param_2) / *(float *)(iVar6 + 0x538) +
                                     (float)param_1[0xa3],0x3f800000);
      fStack_8 = (float)fVar11;
      if ((float)_DAT_00e1a240 < fStack_8) {
        param_1[0xae] = 0x3f800000;
      }
    }
    else {
      fVar11 = (float10)FUN_004873c3((float)param_1[0xa3] -
                                     (param_2 + param_2) / *(float *)(iVar6 + 0x538),0);
      fStack_8 = (float)fVar11;
    }
    param_1[0xa3] = (int)fStack_8;
  }
  else {
    iVar9 = 0;
  }
  if ((((char)param_1[0xac] == '\0') && ((char)param_1[0xa1] == '\x01')) &&
     (((float)param_1[0xa3] < (float)_DAT_00d78bc8 && ((float)param_1[0x9b] < (float)_DAT_00d6c198))
     )) {
    param_1[0xa4] = 1;
  }
  if ((iVar9 != 0) &&
     ((float)param_1[0xa3] < (float)_DAT_00d78bc8 != ((float)param_1[0xa3] == (float)_DAT_00d78bc8))
     ) {
    param_1[0xa4] = param_1[0xa4] + iVar9;
    param_1[0xad] = 0;
  }
  if ((((float)param_1[0x9b] <= *(float *)(iVar6 + 0x530)) ||
      (*(int *)(iVar6 + 0x524) <= param_1[0xa4])) || ((float)param_1[0xa3] <= (float)_DAT_00e1a240))
  {
    iVar6 = param_1[0xa4];
    fVar18 = (float)param_1[0x9b];
    fVar11 = (float10)(**(code **)(*param_1 + 0x1a0))(iVar6);
    fVar16 = (float10)(**(code **)(*param_1 + 0x1a0))(iVar6 + -1);
    if ((((float10)_DAT_00e45a40 <= (fVar16 * (float10)fVar18) / (float10)(float)fVar11) ||
        (iVar6 = param_1[0xa4], iVar6 < 2)) || ((float)param_1[0xa3] <= (float)_DAT_00e1a240))
    goto LAB_007aa8eb;
    param_1[0xad] = -1;
  }
  else {
    iVar6 = FUN_0091cb47();
    piVar3 = *(int **)(iVar6 + 0x4c);
    iVar6 = (**(code **)(*param_1 + 0x78))();
    if (*_DAT_0112ab80 <= *(float *)(iVar6 + 0x24)) {
      uVar10 = (**(code **)(*piVar3 + 0x58))();
      fVar11 = (float10)FUN_0048f7d2(uVar10);
      if (fVar11 < (float10)_DAT_00d259c4 == (fVar11 == (float10)_DAT_00d259c4)) goto LAB_007aa8eb;
    }
    iVar6 = param_1[0xa4];
    param_1[0xad] = 1;
  }
  fVar11 = (float10)(**(code **)(*param_1 + 0x1a0))(iVar6);
  fVar16 = (float10)(**(code **)(*param_1 + 0x1a0))(param_1[0xad] + iVar6);
  param_1[0xae] = (int)(float)(fVar16 / (float10)(float)fVar11);
LAB_007aa8eb:
  if ((param_3 >> 2 & 1) == 0) {
    FUN_007a81b3();
  }
  if ((param_1[0xa9] != 0) &&
     (iVar6 = (**(code **)(**(int **)(param_1[0xa9] + 0x170) + 0x160))(), iVar6 == 2)) {
    FUN_007a62eb(ABS((float)param_1[0x9a]) * (float)_DAT_00d72548 + (float)_DAT_00d6c198);
  }
  param_1[0x9d] = param_1[0x9c];
  param_1[0x9c] = 0;
  param_1[0x9e] = 0;
  if (((_DAT_00d7218c < ABS((float)param_1[0x6e])) ||
      ((float)_DAT_00d78bc8 <= ABS((float)param_1[0x9b]))) &&
     (cVar5 = (**(code **)(*piVar2 + 0x14c))(), cVar5 == '\x01')) {
    (**(code **)(*piVar2 + 0x160))();
  }
  return;
}


