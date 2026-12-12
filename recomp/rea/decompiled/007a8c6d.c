// 007a8c6d FUN_007a8c6d [[007a8c6d, 007a9429]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007a8c6d(int *param_1)

{
  float fVar1;
  char cVar2;
  byte bVar3;
  int iVar4;
  int *piVar5;
  uint uVar6;
  float *pfVar7;
  float *pfVar8;
  float *pfVar9;
  undefined4 uVar10;
  int *piVar11;
  float10 fVar12;
  float *pfStack_78;
  float *pfStack_74;
  float *pfStack_70;
  float *pfStack_6c;
  float fStack_68;
  float fStack_64;
  float fStack_54;
  float fStack_50;
  float fStack_4c;
  float fStack_48;
  float fStack_44;
  float fStack_40;
  float fStack_3c;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  undefined8 uStack_20;
  undefined8 uStack_18;
  float *pfStack_10;
  float fStack_c;
  float fStack_8;
  
  fStack_64 = 1.1254328e-38;
  iVar4 = FUN_0091cb47();
  if ((*(byte *)(iVar4 + 0x14) & 1) != 0) {
    return;
  }
  pfStack_10 = (float *)0x3f800000;
  fStack_64 = 1.125436e-38;
  piVar5 = (int *)FUN_00465d6f();
  if (piVar5 != (int *)0x0) {
    fStack_64 = 0.0;
    fStack_68 = 1.1254381e-38;
    cVar2 = (**(code **)(*piVar5 + 0x18))();
    if (cVar2 == '\0') {
      fStack_64 = 1.1254397e-38;
      cVar2 = (**(code **)(*piVar5 + 0x1c))();
      if (cVar2 == '\0') {
        pfStack_10 = (float *)0x0;
      }
    }
  }
  fStack_64 = 1.125442e-38;
  iVar4 = FUN_0091cb47();
  piVar5 = *(int **)(iVar4 + 0x4c);
  if (piVar5 == (int *)0x0) {
    return;
  }
  if (*(char *)(param_1[0x96] + 0x7d8) != '\0') {
    fStack_64 = 1.1254466e-38;
    iVar4 = (**(code **)(*param_1 + 0x78))();
    if (*(float *)(iVar4 + 0x24) < 0.0) {
      return;
    }
  }
  fStack_64 = 1.1254512e-38;
  bVar3 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  if ((bVar3 & 1) == 0) {
    return;
  }
  fStack_64 = 1.1254533e-38;
  fStack_64 = (float)(**(code **)(*param_1 + 0x60))();
  fStack_68 = 1.1254545e-38;
  FUN_0044e15a();
  uStack_20 = (double)fStack_38;
  fStack_64 = fStack_34;
  fStack_68 = fStack_3c;
  pfStack_6c = (float *)0x7a8d3b;
  fVar12 = (float10)(**(code **)(*_DAT_011d8368 + 0x98))();
  if (fVar12 <= (float10)uStack_20) {
    pfStack_6c = (float *)0x7a8d61;
    uVar6 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    if ((uVar6 & 8) != 0) {
      uStack_20 = (double)CONCAT44(ABS((float)param_1[0x9b]),(float)uStack_20);
      if (_DAT_00d721a0 < ABS((float)param_1[0x9b])) {
        iVar4 = 0x3f800000;
        goto LAB_007a8d82;
      }
    }
  }
  else {
    pfStack_6c = (float *)0x7a8d56;
    uVar6 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    if ((uVar6 & 8) == 0) {
      iVar4 = 0;
LAB_007a8d82:
      param_1[0x9b] = iVar4;
      return;
    }
  }
  pfStack_6c = (float *)0x7a8d9e;
  uVar6 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
  if ((uVar6 & 0x20) == 0) {
    pfStack_6c = (float *)0x7a92c0;
    iVar4 = (**(code **)(*param_1 + 0x78))();
    pfStack_6c = (float *)(iVar4 + 0x20);
    pfStack_70 = (float *)0x7a92cc;
    FUN_0044e15a();
    pfStack_6c = &fStack_48;
    pfStack_70 = (float *)0x7a92e6;
    uStack_20._4_4_ = (float *)*(float *)(param_1[0x96] + 0x6e8);
    (**(code **)(*piVar5 + 0x58))();
    pfStack_70 = (float *)0x7a92ed;
    fVar12 = (float10)FUN_0048f7d2();
    uStack_18 = (double)fVar12;
    pfStack_6c = (float *)fStack_38;
    pfStack_70 = (float *)0x7a92fe;
    fVar12 = (float10)FUN_007a8935();
    pfStack_74 = (float *)(float)((fVar12 * (float10)uStack_18) / (float10)(float)uStack_20._4_4_);
    uStack_18 = (double)CONCAT44(pfStack_74,(undefined4)uStack_18);
    pfStack_6c = (float *)_DAT_00d2b0b0;
    pfStack_70 = (float *)*_DAT_0112aafc;
    pfStack_78 = (float *)0x7a932a;
    fVar12 = (float10)FUN_00406680();
    uStack_18 = (double)CONCAT44((float)fVar12,(undefined4)uStack_18);
    pfStack_6c = &fStack_48;
    fVar1 = (float)param_1[0x9b] - (float)fVar12;
    uStack_20 = (double)CONCAT44(&pfStack_78,(float)uStack_20);
    fStack_8 = ABS((float)param_1[0x9b]) * (float)_DAT_00d6c198 + ABS(fVar1) * fVar1;
    fStack_54 = fStack_48 * fStack_8;
    fStack_50 = fStack_44 * fStack_8;
    fStack_4c = fStack_40 * fStack_8;
    FUN_0044e15a(&fStack_54);
    FUN_007a8a4b();
    pfStack_6c = (float *)0x7a93a6;
    iVar4 = (**(code **)(*param_1 + 0x78))();
    pfStack_6c = (float *)(iVar4 + 0x20);
    pfStack_70 = (float *)0x7a93b2;
    FUN_004128d2();
    pfStack_6c = (float *)0x7a93bc;
    fVar12 = (float10)(**(code **)(*param_1 + 0x1b8))();
    pfStack_78 = (float *)(float)(fVar12 * (float10)fStack_8);
    uStack_20 = (double)CONCAT44(pfStack_78,(float)uStack_20);
    FUN_004975a8();
    pfStack_78 = (float *)0x7a93d8;
    piVar11 = (int *)FUN_00465d6f();
    if (piVar11 != (int *)0x0) {
      pfStack_78 = (float *)0x7a93e8;
      cVar2 = (**(code **)(*piVar11 + 0x120))();
      if (cVar2 == '\x01') {
        pfStack_78 = (float *)0x7a93f6;
        fVar12 = (float10)(**(code **)(*piVar11 + 0x134))();
        pfStack_78 = (float *)(float)fVar12;
        FUN_004975a8();
      }
    }
    pfStack_78 = pfStack_10;
    FUN_004975a8();
    pfStack_78 = &fStack_54;
    pfVar7 = &fStack_3c;
  }
  else {
    pfStack_6c = (float *)0x7a8dad;
    iVar4 = (**(code **)(*param_1 + 0x78))();
    pfStack_6c = (float *)(iVar4 + 0x20);
    pfStack_70 = (float *)0x7a8db9;
    FUN_0044e15a();
    pfStack_6c = &fStack_3c;
    pfStack_70 = (float *)0x7a8dc7;
    pfStack_70 = (float *)(**(code **)(*piVar5 + 0xac))();
    pfStack_74 = (float *)0x7a8dd0;
    FUN_0044e15a();
    pfStack_70 = (float *)0x7a8de1;
    cVar2 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x3c))();
    if (cVar2 == '\x01') {
      uStack_20 = (double)CONCAT44(*(undefined4 *)(param_1[0x96] + 0x740),(float)uStack_20);
      pfStack_70 = (float *)0x7a8dfb;
      pfVar7 = (float *)(**(code **)(*piVar5 + 0x58))();
      fStack_4c = 1.0 - (float)uStack_20._4_4_;
      fStack_54 = fStack_4c * *pfVar7;
      fStack_50 = pfVar7[1] * fStack_4c;
      fStack_4c = pfVar7[2] * fStack_4c;
      fStack_48 = fStack_48 - fStack_54;
      fStack_44 = fStack_44 - fStack_50;
      fStack_40 = fStack_40 - fStack_4c;
    }
    uStack_18._4_4_ = *(float *)(param_1[0x96] + 0x6e8);
    pfStack_70 = (float *)0x0;
    pfStack_74 = (float *)0x7a8e5f;
    uStack_20._4_4_ = (float *)param_1[0xa0];
    fVar12 = (float10)FUN_007a8bd9();
    fVar1 = 0.0 - ((ABS((float)uStack_20._4_4_) + (float)_DAT_00d2b090) *
                  (fStack_28 * fStack_40 + fStack_30 * fStack_48 + fStack_2c * fStack_44)) /
                  uStack_18._4_4_;
    uStack_20 = (double)CONCAT44(fVar1,(float)uStack_20);
    fStack_8 = (float)(fVar12 * (float10)(float)param_1[0xa0] + (float10)fVar1);
    pfStack_70 = (float *)fStack_38;
    pfStack_74 = (float *)0x7a8eb0;
    fVar12 = (float10)FUN_007a8935();
    fStack_2c = (float)(fVar12 * (float10)fStack_2c);
    pfStack_70 = (float *)0x7a8ebd;
    pfStack_70 = (float *)(**(code **)(*piVar5 + 0x58))();
    pfStack_74 = (float *)0x7a8ec6;
    FUN_0044e15a();
    iVar4 = param_1[0x96];
    fStack_50 = 0.0;
    pfStack_70 = (float *)0x3f800000;
    pfStack_74 = (float *)0x0;
    pfStack_78 = (float *)0x7a8ee4;
    FUN_0048f7f6();
    pfStack_78 = (float *)0x7a8ee9;
    fVar12 = (float10)_CIsqrt();
    pfStack_78 = (float *)((float)fVar12 / *(float *)(iVar4 + 0x744));
    uStack_20._4_4_ = pfStack_78;
    fVar12 = (float10)FUN_004873c3();
    pfStack_74 = (float *)(float)fVar12;
    pfStack_78 = (float *)0x7a8f0d;
    fVar12 = (float10)FUN_0050104d();
    fStack_8 = (float)(((float10)1 - fVar12) * (float10)fStack_8);
    if ((float)param_1[0x9b] < _DAT_00e45380) {
      fStack_8 = fStack_8 * (float)_DAT_00d78bc8;
      pfStack_70 = (float *)0x7a8f3d;
      iVar4 = (**(code **)(*piVar5 + 0x34))();
      pfStack_70 = (float *)0x7a8f46;
      (**(code **)(*piVar5 + 0x58))();
      pfStack_70 = (float *)(iVar4 + 0x10);
      pfStack_74 = (float *)0x7a8f51;
      fVar12 = (float10)FUN_0048f7d2();
      uStack_18._4_4_ = (float)fVar12;
      iVar4 = param_1[0x96];
      if ((_DAT_00e45380 < *(float *)(iVar4 + 0x720)) &&
         (uStack_20._4_4_ = (float *)ABS(uStack_18._4_4_), _DAT_00d494ac < (float)uStack_20._4_4_))
      {
        fStack_8 = uStack_18._4_4_ * *(float *)(iVar4 + 0x720) + fStack_8;
      }
    }
    pfStack_70 = (float *)0x7a8f9f;
    cVar2 = (**(code **)(*(int *)(iVar4 + 0x370) + 0x3c))();
    if (cVar2 == '\0') {
      if ((fStack_8 < *_DAT_0112aad0) && (0.0 < *(float *)(param_1[0x96] + 0x728))) {
        pfStack_70 = (float *)0x7a9090;
        pfStack_70 = (float *)(**(code **)(*piVar5 + 0x58))();
        pfStack_74 = (float *)0x7a9099;
        FUN_0044e15a();
        iVar4 = param_1[0x96];
        fStack_44 = 0.0;
        uStack_20._4_4_ = *(float **)(iVar4 + 0x730);
        pfStack_70 = (float *)0x7a90b5;
        FUN_0048f7f6();
        pfStack_70 = (float *)0x7a90ba;
        fVar12 = (float10)_CIsqrt();
        pfStack_70 = (float *)(float)fVar12;
        fStack_c = (float)pfStack_70;
        uStack_18._4_4_ = (float)pfStack_70;
        if ((float)pfStack_70 < (float)uStack_20._4_4_) {
          if (_DAT_00d7277c < (float)pfStack_70) {
            pfStack_74 = (float *)0x7a90f9;
            FUN_004f8266();
            uStack_18._4_4_ = *(float *)(iVar4 + 0x734) * fStack_c;
            if ((float)uStack_20._4_4_ * (float)_DAT_00d2b030 < fStack_c) {
              uStack_18._4_4_ =
                   uStack_18._4_4_ -
                   (*(float *)(iVar4 + 0x734) + *(float *)(iVar4 + 0x734)) *
                   (fStack_c - (float)uStack_20._4_4_ * (float)_DAT_00d2b030);
            }
            pfStack_70 = pfStack_10;
            pfStack_74 = (float *)0x7a9144;
            FUN_004975a8();
            fStack_24 = fStack_48 * uStack_18._4_4_;
            pfStack_70 = &fStack_24;
            pfStack_74 = &fStack_3c;
            uStack_20._0_4_ = fStack_44 * uStack_18._4_4_;
            uStack_20._4_4_ = (float *)(fStack_40 * uStack_18._4_4_);
            pfStack_78 = (float *)0x7a9171;
            (**(code **)(*piVar5 + 0xa0))();
          }
          uStack_20._4_4_ = (float *)(*(float *)(param_1[0x96] + 0x728) * _DAT_0112aaa8);
          pfStack_70 = (float *)0x7a918d;
          iVar4 = (**(code **)(*piVar5 + 0x34))();
          pfStack_70 = (float *)0x3f800000;
          pfStack_74 = (float *)0x0;
          pfStack_78 = *(float **)(iVar4 + 0x14);
          fVar12 = (float10)FUN_00406680();
          pfStack_70 = (float *)(float)fVar12;
          pfStack_74 = (float *)0x7a91b0;
          fVar12 = (float10)FUN_0050e6d0();
          uStack_18._4_4_ = (float)fVar12;
          if (uStack_18._4_4_ < (float)uStack_20._4_4_) {
            uStack_20 = (double)CONCAT44((((float)_DAT_00df6640 / (float)uStack_20._4_4_) /
                                         *(float *)(param_1[0x96] + 0x72c)) * uStack_18._4_4_,
                                         (float)uStack_20);
            pfStack_70 = (float *)0x7a91eb;
            fVar12 = (float10)_CIfmod();
            uStack_18._4_4_ = (float)fVar12;
            uStack_20 = (double)CONCAT44(uStack_18._4_4_,(float)uStack_20);
            pfStack_70 = (float *)0x7a91fc;
            fVar12 = (float10)_CIsin();
            pfVar7 = (float *)(float)fVar12;
            fStack_30 = (float)pfVar7 * fStack_30;
            fStack_28 = (float)pfVar7 * fStack_28;
            uStack_20._4_4_ = pfVar7;
          }
        }
      }
      fStack_8 = fStack_8 * (float)pfStack_10;
      pfStack_70 = &fStack_48;
      pfStack_74 = &fStack_3c;
      fStack_48 = fStack_30 * fStack_8;
      fStack_44 = fStack_2c * fStack_8;
      fStack_40 = fStack_28 * fStack_8;
      pfStack_78 = (float *)0x7a9247;
      (**(code **)(*piVar5 + 0xa0))();
      if ((float)param_1[0x9b] <= _DAT_00e45380) {
        return;
      }
      pfStack_78 = (float *)0x7a926f;
      fVar12 = (float10)(**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x44))();
      iVar4 = *piVar5;
      pfStack_78 = &fStack_48;
      uStack_20 = (double)CONCAT44(fStack_8 * (float)pfStack_10,(float)uStack_20);
      fStack_40 = (float)((fVar12 - (float10)_DAT_00d2b090) *
                         (float10)(fStack_8 * (float)pfStack_10));
      uStack_18 = (double)CONCAT44(fStack_40,(undefined4)uStack_18);
      fStack_48 = fStack_40 * fStack_30;
      fStack_44 = fStack_40 * (float)_DAT_00d2b190;
      fStack_40 = fStack_28 * fStack_40;
      uVar10 = FUN_0084f4ff();
      (**(code **)(iVar4 + 0xa4))(uVar10);
      return;
    }
    pfStack_70 = &fStack_48;
    uStack_20 = (double)CONCAT44(fStack_8 * (float)_DAT_00d2b030,(float)uStack_20);
    pfStack_74 = &fStack_3c;
    fStack_8 = fStack_8 * (float)_DAT_00d2b030 * (float)pfStack_10;
    fStack_48 = fStack_30 * fStack_8;
    fStack_44 = fStack_2c * fStack_8;
    fStack_40 = fStack_28 * fStack_8;
    pfStack_78 = (float *)0x7a8fe9;
    (**(code **)(*piVar5 + 0xa0))();
    fVar1 = -fStack_8;
    uStack_18 = (double)CONCAT44(fVar1,(undefined4)uStack_18);
    fStack_24 = fVar1 * fStack_30;
    uStack_20 = (double)CONCAT44(fStack_28 * fVar1,fStack_2c * fVar1);
    pfStack_78 = (float *)0x7a9013;
    pfVar8 = (float *)(**(code **)(*piVar5 + 0x40))();
    pfStack_78 = (float *)0x7a901c;
    pfVar9 = (float *)(**(code **)(*piVar5 + 0x40))();
    fStack_48 = *pfVar8 + *pfVar9;
    pfStack_78 = &fStack_24;
    pfVar7 = &fStack_30;
    fStack_44 = pfVar8[1] + pfVar9[1];
    fStack_40 = pfVar8[2] + pfVar9[2];
    fStack_30 = fStack_48 - fStack_3c;
    fStack_2c = fStack_44 - fStack_38;
    fStack_28 = fStack_40 - fStack_34;
  }
  (**(code **)(*piVar5 + 0xa0))(pfVar7);
  return;
}


