// 007a942a FUN_007a942a [[007a942a, 007a9c2b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007a942a(int *param_1,float param_2,float param_3)

{
  float fVar1;
  byte bVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  float *pfVar6;
  int iVar7;
  int *piVar8;
  bool bVar9;
  float10 fVar10;
  float fVar11;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  int *piStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  byte bStack_5;
  
  bStack_5 = (byte)((uint)param_3 >> 2) & 1;
  if (((((uint)param_3 >> 2 & 1) == 0) && (0.0 < (float)param_1[0xa7])) &&
     (fVar11 = (float)param_1[0xa7], param_1[0xa7] = (int)(fVar11 - param_2),
     fVar11 - param_2 <= 0.0)) {
    param_1[0xa7] = (int)_DAT_00d2b170;
    (**(code **)(*param_1 + 0x54))(0,0x800);
    return;
  }
  iVar4 = FUN_0091cb47();
  piVar8 = *(int **)(iVar4 + 0x4c);
  fStack_10 = 0.0;
  piStack_18 = piVar8;
  uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  if (((uVar5 & 0x20) != 0) && ((char)param_1[0x97] != '\0')) {
    iVar4 = param_1[0x96];
    fStack_14 = *(float *)(iVar4 + 0x738);
    if (*(int *)(iVar4 + 0x718) == 0x40) {
      fVar11 = (float)param_1[0x6e];
    }
    else {
      fVar11 = (float)param_1[0x6c];
    }
    if ((*(char *)(iVar4 + 0x71c) == '\0') || (_DAT_00e123b8 <= fVar11)) {
LAB_007a9529:
      bVar9 = false;
    }
    else {
      iVar4 = (**(code **)(*piVar8 + 0x58))();
      bVar9 = true;
      if (fStack_14 <= ABS(*(float *)(iVar4 + 4))) goto LAB_007a9529;
    }
    iVar4 = FUN_0074e8f0();
    fVar10 = (float10)0;
    fStack_c = _DAT_00d2b170;
    if (fVar10 < (float10)*(float *)(iVar4 + 8)) {
      fStack_c = 1.0;
    }
    if (!bVar9) {
      iVar4 = param_1[0x96];
      fVar10 = (float10)(**(code **)(*(int *)(iVar4 + 0x370) + 0x2c))();
      fVar11 = (float)fVar10;
      fVar10 = (float10)(**(code **)(*(int *)(iVar4 + 0x370) + 0x24))(fVar11);
      fStack_14 = (float)param_1[0x6e] * fStack_c;
      fVar10 = (float10)FUN_007a79c6(fStack_14,(float)fVar10,fVar11);
    }
    fStack_c = (float)fVar10;
    if (bVar9) {
      fVar11 = *(float *)(param_1[0x96] + 0x73c);
    }
    else {
      fVar11 = *(float *)(param_1[0x96] + 0x714);
    }
    if (fVar11 <= 0.0) {
      fVar10 = (float10)fStack_c;
    }
    else {
      fStack_14 = (float)param_1[0xa0];
      fVar10 = (float10)FUN_007a7c4d(fStack_c,param_2,fStack_14,fVar11);
    }
    param_1[0xa0] = (int)(float)fVar10;
    iVar4 = FUN_0074e8f0();
    fVar11 = _DAT_00d2b170;
    if (0.0 < *(float *)(iVar4 + 8)) {
      fVar11 = 1.0;
    }
    param_1[0x6e] = (int)fVar11;
  }
  uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  if ((uVar5 & 0x10) != 0) {
    param_1[0x6e] = 0x3f800000;
  }
  if (param_1[0xd] == 0) {
    return;
  }
  pfVar6 = (float *)FUN_0074eb18();
  if (*pfVar6 != 0.0) {
    FUN_00659357(param_1[0x96],0,param_2);
  }
  iVar4 = FUN_0074eb18();
  if (*(float *)(iVar4 + 4) != 0.0) {
    FUN_00659357(param_1[0x96],1,param_2);
  }
  iVar4 = FUN_0074eb18();
  if (*(float *)(iVar4 + 8) != 0.0) {
    FUN_00659357(param_1[0x96],2,param_2);
  }
  iVar4 = param_1[0x96];
  fVar11 = (float)param_1[0x68];
  fVar1 = *(float *)(iVar4 + 0x2b8);
  if (0.0 < *(float *)(iVar4 + 0x2b0)) {
    fStack_10 = (float)param_1[0x66] / *(float *)(iVar4 + 0x2b0);
  }
  if ((bStack_5 == 0) && (0.0 < (float)param_1[0xa3])) {
    fStack_14 = (float)param_1[0xa3] - param_2 / *(float *)(iVar4 + 0x538);
    fVar10 = (float10)FUN_004873c3(fStack_14,0);
    param_1[0xa3] = (int)(float)fVar10;
  }
  if ((((float)param_1[0x6e] < (float)_DAT_00e456a0) && (0.0 < (float)param_1[0x9b])) ||
     (((float)_DAT_00d784e0 < (float)param_1[0x6e] && ((float)param_1[0x9b] < 0.0)))) {
    *(undefined1 *)(param_1 + 0xa1) = 1;
  }
  else {
    *(undefined1 *)(param_1 + 0xa1) = 0;
  }
  bVar2 = (**(code **)(*(int *)(iVar4 + 0x370) + 0x14))();
  fStack_c = (float)param_1[0x9c];
  bVar9 = (bVar2 & 6) == 6;
  uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  if (((uVar5 & 0x20) == 0) || (*(char *)(param_1[0x96] + 0x724) == '\0')) {
    pfVar6 = _DAT_0112aaf4;
    if (bVar9) {
      fStack_c = *_DAT_0112aadc * fStack_c;
      (**(code **)(*piVar8 + 0x58))();
      FUN_0048f7f6();
      fVar10 = (float10)_CIsqrt();
      if ((_DAT_011d5d38 & 1) == 0) {
        _DAT_011d5d38 = _DAT_011d5d38 | 1;
        _DAT_011d5d34 = *(float *)(param_1[0x96] + 0x528) * (float)_DAT_00d51238;
      }
      fStack_14 = _DAT_0112ab24 - (float)fVar10 / _DAT_011d5d34;
      fVar10 = (float10)FUN_00406680(fStack_14,0,0x3f800000);
      fStack_c = (float)(fVar10 * (float10)fStack_c);
      pfVar6 = _DAT_0112aaf8;
    }
    fStack_14 = *pfVar6;
    param_3 = ((fVar11 / fVar1 - fStack_c) - (float)param_1[0x9b] * (float)_DAT_00d2b030) *
              fStack_14 + (float)param_1[0x9b];
  }
  else {
    param_3 = 1.0;
  }
  if (((bVar9) && (fStack_14 = ABS(param_3), _DAT_00d7277c < fStack_14)) &&
     (((byte)param_1[0xaf] & 3) == 3)) {
    fVar10 = (float10)FUN_007a9c2c();
    fStack_c = (float)(fVar10 * (float10)*(float *)(param_1[0x96] + 0x760));
    iVar4 = (**(code **)(*piVar8 + 0x68))();
    fStack_14 = ABS(*(float *)(iVar4 + 4));
    if (fStack_14 < fStack_c) {
      fVar10 = (float10)FUN_007a9c2c();
      fStack_c = (float)((float10)*(float *)(param_1[0x96] + 0x75c) * (float10)fStack_10 * fVar10);
      if (param_3 < 0.0) {
        fStack_c = -fStack_c;
      }
      pfVar6 = (float *)(**(code **)(*piVar8 + 0x80))();
      fStack_20 = pfVar6[1] + fStack_c;
      fStack_1c = pfVar6[2] + 0.0;
      fStack_24 = *pfVar6 + 0.0;
      fStack_14 = fStack_20;
      fStack_c = fStack_1c;
      (**(code **)(*piVar8 + 0x84))(&fStack_24);
    }
  }
  FUN_007a89d3();
  if ((char)param_1[0x97] == '\0') {
    if ((int *)param_1[0x22] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0x22] + 0x40))(0);
    }
    param_3 = 0.0;
    param_1[0x9b] = 0;
    param_1[0xa0] = 0;
  }
  fVar11 = _DAT_00d2b170;
  fVar10 = (float10)FUN_0050104d(param_3,_DAT_00df4f00);
  fVar10 = (float10)FUN_004873c3((float)fVar10,fVar11);
  iVar4 = param_1[0x96];
  param_3 = (float)fVar10;
  fStack_14 = *(float *)(iVar4 + 0x6f0);
  iVar7 = 0;
  if (0.0 < fStack_14) {
    fStack_14 = ABS(param_3) * fStack_14 + (float)param_1[0x98];
    param_1[0x98] = (int)fStack_14;
    fStack_c = fStack_14 - *(float *)(iVar4 + 0x6f4);
    param_1[0x98] = (int)fStack_c;
    if (NAN(fStack_c) || 1.0 < fStack_c == (fStack_c == 1.0)) {
      if (0.0 <= fStack_c) goto LAB_007a9a63;
    }
    else {
      *(undefined1 *)(param_1 + 0x97) = 0;
      param_3 = 0.0;
      iVar7 = 0x3f800000;
    }
    param_1[0x98] = iVar7;
  }
LAB_007a9a63:
  FUN_006ae15d(_DAT_00d7277c);
  param_1[0x9b] = (int)param_3;
  param_1[0x9f] = (int)fStack_10;
  if ((*(float *)(iVar4 + 0x530) < param_3) && ((float)param_1[0xa3] == 0.0)) {
    iVar7 = param_1[0xa4];
    if (iVar7 < *(int *)(iVar4 + 0x524)) {
      param_1[0xa4] = iVar7 + 1;
    }
  }
  if (param_3 < *(float *)(iVar4 + 0x534)) {
    iVar4 = param_1[0xa4];
    if (1 < iVar4) {
      param_1[0xa4] = iVar4 + -1;
    }
  }
  if (bStack_5 == 0) {
    FUN_007a81b3();
  }
  if ((param_1[0xa9] != 0) &&
     (iVar4 = (**(code **)(**(int **)(param_1[0xa9] + 0x170) + 0x160))(), iVar4 == 2)) {
    FUN_007a62eb(ABS((float)param_1[0x9a]) * (float)_DAT_00d72548 + (float)_DAT_00d6c198);
  }
  param_1[0x9d] = param_1[0x9c];
  param_1[0x9c] = 0;
  param_1[0x9e] = 0;
  (**(code **)(*param_1 + 0x1b4))(param_2);
  cVar3 = (**(code **)(*piVar8 + 0x14c))();
  if (cVar3 == '\x01') {
    iVar4 = FUN_0091cb47();
    cVar3 = '\x01';
    if ((iVar4 != 0) &&
       (iVar7 = (**(code **)(**(int **)(iVar4 + 0x24) + 0x10))(), iVar7 == _DAT_00e99820)) {
      cVar3 = (**(code **)(*(int *)(iVar4 + 0x194) + 0x18))(0);
      cVar3 = '\x01' - (cVar3 != '\0');
    }
    if (0.0 < (float)param_1[0xa7]) {
      cVar3 = '\0';
    }
    piVar8 = piStack_18;
    if (cVar3 == '\x01') {
      (**(code **)(*param_1 + 0x54))(0,0x800);
      piVar8 = piStack_18;
    }
  }
  if (_DAT_00d7277c <= ABS((float)param_1[0x9b])) {
    cVar3 = (**(code **)(*piVar8 + 0x14c))();
    if (cVar3 == '\x01') {
      (**(code **)(*piVar8 + 0x160))();
    }
    if ((0.0 < (float)param_1[0xa7]) && ((float)param_1[0xa7] < 1.0)) {
      param_1[0xa7] = 0x3f800000;
    }
  }
  return;
}


