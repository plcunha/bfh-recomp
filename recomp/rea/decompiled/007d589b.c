// 007d589b FUN_007d589b [[007d589b, 007d5ccf]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d589b(int *param_1)

{
  float fVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined4 uVar6;
  int *piVar7;
  int iVar8;
  float *pfVar9;
  float *pfVar10;
  float *pfVar11;
  float10 fVar12;
  float10 fVar13;
  undefined4 uStack_5c;
  undefined4 uStack_58;
  undefined4 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 uStack_48;
  undefined4 uStack_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  int *piStack_38;
  float fStack_34;
  undefined4 uStack_30;
  float fStack_2c;
  undefined4 uStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  undefined8 uStack_14;
  char cStack_9;
  float fStack_8;
  
  if (0.0 < *(float *)(param_1[0x98] + 0x394)) {
    if (param_1[0x97] == -1) {
      iVar3 = FUN_008649c7();
      iVar4 = FUN_008ae646();
      param_1[0x97] = iVar3 - iVar4;
      return;
    }
    uVar5 = FUN_008649c7();
    if (uVar5 < (uint)param_1[0x97]) {
      return;
    }
  }
  piStack_38 = (int *)(**(code **)(*param_1 + 0x17c))();
  if (piStack_38 != (int *)0x0) {
    iVar3 = *param_1;
    uVar6 = (**(code **)(*piStack_38 + 0x158))();
    (**(code **)(iVar3 + 0x154))(uVar6);
  }
  cVar2 = (**(code **)(*param_1 + 0x14c))();
  if (cVar2 == '\0') {
    iVar3 = *(int *)(param_1[0x99] + 600);
    fVar12 = (float10)(**(code **)(*_DAT_011d6a34 + 0x1c))();
    fStack_34 = (float)((((float10)*(float *)(iVar3 + 0x374) + (float10)*(float *)(iVar3 + 0x370)) *
                        fVar12) / (float10)_DAT_00e57178);
    uStack_5c = 0;
    uStack_58 = 0;
    uStack_54 = 0;
    fStack_18 = 0.0;
    uStack_14 = 0.0;
    uStack_50 = 0;
    uStack_4c = 0;
    uStack_48 = 0;
    uStack_44 = 0;
    uStack_40 = 0;
    uStack_3c = 0;
    FUN_00469c37();
    FUN_00469c37();
    uStack_30 = 0;
    fStack_2c = 0.0;
    uStack_28 = 0;
    (**(code **)(*param_1 + 0x28))();
    piVar7 = (int *)FUN_0091cb47();
    iVar4 = (**(code **)(*piVar7 + 0x78))();
    iVar8 = (**(code **)(*param_1 + 0x3c))();
    iVar3 = param_1[0x98];
    fStack_24 = *(float *)(iVar3 + 0x37c) + *(float *)(iVar8 + 0x30);
    fStack_20 = *(float *)(iVar3 + 0x380) + *(float *)(iVar8 + 0x34);
    fStack_1c = *(float *)(iVar3 + 900) + *(float *)(iVar8 + 0x38);
    FUN_004128d2(&fStack_24);
    FUN_004f8292(&uStack_5c,&fStack_18);
    iVar3 = (**(code **)(*param_1 + 0x28))();
    pfVar9 = (float *)(**(code **)(**(int **)(iVar3 + 0x34) + 0x60))();
    fStack_24 = *pfVar9 + fStack_18;
    fStack_20 = pfVar9[1] + (float)uStack_14;
    fStack_1c = pfVar9[2] + uStack_14._4_4_;
    FUN_004128d2(&fStack_24);
    uStack_14 = (double)fStack_2c;
    cStack_9 = '\0';
    fVar12 = (float10)(**(code **)(*_DAT_011d8368 + 0x98))(uStack_30,uStack_28);
    if (fVar12 <= (float10)uStack_14) {
      pfVar10 = (float *)(**(code **)(*_DAT_011d6a34 + 0x24))(&uStack_5c);
      pfVar11 = (float *)(**(code **)(*param_1 + 0xac))(&uStack_30);
      fStack_24 = *pfVar11 - *pfVar10;
      fStack_20 = pfVar11[1] - pfVar10[1];
      pfVar9 = &fStack_24;
      fStack_1c = pfVar11[2] - pfVar10[2];
    }
    else {
      cStack_9 = '\x01';
      pfVar9 = (float *)(**(code **)(*param_1 + 0xac))(&uStack_30);
    }
    FUN_004128d2(pfVar9);
    FUN_0044e15a(param_1 + 0x9e);
    fVar12 = (float10)FUN_007d575d(&fStack_24,fStack_34);
    fStack_8 = (float)fVar12;
    if (cStack_9 == '\0') {
      uStack_14 = (double)fStack_2c;
      fVar13 = (float10)(**(code **)(*_DAT_011d6a34 + 0x2c))();
      fVar12 = (float10)uStack_14;
      uStack_14 = (double)CONCAT44((float)(fVar12 / fVar13),(float)uStack_14);
      if (1.0 < (float)(fVar12 / fVar13)) {
        uStack_14 = (double)CONCAT44(0x3f800000,(float)uStack_14);
      }
      if (uStack_14._4_4_ < 0.0) {
        uStack_14 = (double)((ulonglong)uStack_14 & 0xffffffff);
      }
      fStack_8 = (1.0 - uStack_14._4_4_) * fStack_8;
    }
    else {
      fStack_8 = *_DAT_0112e698 * fStack_8;
    }
    if ((float)_DAT_00df35a8 < fStack_8) {
      fStack_8 = _DAT_00d784d4;
    }
    if (fStack_8 < (float)_DAT_00e57718) {
      fStack_8 = _DAT_00e57710;
    }
    fStack_24 = 0.0;
    fStack_20 = -fStack_8;
    fStack_1c = 0.0;
    FUN_004f8292(&fStack_24,&uStack_50);
    if (piStack_38 == (int *)0x0) {
      iVar3 = *param_1;
    }
    else {
      iVar3 = *piStack_38;
    }
    (**(code **)(iVar3 + 0xa0))(&uStack_30,&uStack_50);
    if (*(char *)(param_1[0x98] + 0x388) != '\0') {
      FUN_0048f7f6();
      fVar12 = (float10)_CIsqrt();
      piStack_38 = (int *)(float)fVar12;
      uStack_14 = (double)CONCAT44(piStack_38,(float)uStack_14);
      fStack_24 = *(float *)(iVar4 + 0x20) * (float)piStack_38;
      fStack_20 = *(float *)(iVar4 + 0x24) * (float)piStack_38;
      fStack_1c = *(float *)(iVar4 + 0x28) * (float)piStack_38;
      FUN_004128d2(&fStack_24);
      fVar12 = (float10)FUN_007d575d(param_1 + 0x9e,fStack_34);
      fStack_8 = (float)fVar12;
      fVar12 = (float10)FUN_007ab0fb(&uStack_44,-*(float *)(param_1[0x98] + 0x378),fStack_34);
      fStack_8 = (float)(fVar12 * (float10)*(float *)(param_1[0x98] + 0x390) + (float10)fStack_8);
      fVar12 = (float10)(**(code **)(*_DAT_011d6a34 + 0x1c))();
      fVar1 = (float)((((float10)*(float *)(param_1[0x98] + 0x38c) + (float10)fStack_8) * fVar12) /
                     (float10)_DAT_00e537f0);
      if (1.0 < fVar1) {
        fVar1 = 1.0;
      }
      if (fVar1 < _DAT_00d2b170) {
        fVar1 = _DAT_00d2b170;
      }
      *(float *)(param_1[4] + 0x25c) = fVar1;
    }
  }
  return;
}


