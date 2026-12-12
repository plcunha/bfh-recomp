// 007d3252 FUN_007d3252 [[007d3252, 007d372c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d3252(int *param_1,float param_2)

{
  int *piVar1;
  float *pfVar2;
  char cVar3;
  int iVar4;
  undefined4 uVar5;
  float10 fVar6;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  undefined8 uStack_1c;
  int *piStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] == '\0') {
    return;
  }
  iVar4 = param_1[4];
  FUN_00658aed(iVar4);
  cVar3 = FUN_00658005(iVar4);
  if (cVar3 != '\0') {
    return;
  }
  piStack_14 = (int *)(**(code **)(*param_1 + 0x17c))();
  if (((-1 < param_1[0x1a]) && (param_1 == piStack_14)) &&
     (iVar4 = (**(code **)(**(int **)(param_1[4] + 0x24) + 0x10))(), iVar4 != _DAT_00e99668)) {
    if ((char)param_1[0x59] == '\0') {
      *(char *)(param_1 + 0x59) = '\x01';
      uVar5 = (**(code **)(*param_1 + 0x40))();
      FUN_004128d2(uVar5);
    }
    FUN_0044e15a(param_1 + 0x5a);
    uVar5 = (**(code **)(*param_1 + 0x40))();
    FUN_004128d2(uVar5);
    fStack_20 = fStack_20 - (float)param_1[0x5a];
    uStack_1c._4_4_ = uStack_1c._4_4_ - (float)param_1[0x5c];
    uStack_1c._0_4_ = (float)uStack_1c - (float)param_1[0x5b];
    FUN_004f8266(-param_2);
    FUN_00658dad(param_1 + param_1[0x7c] * 3 + 0x73);
    FUN_004128d2(&fStack_20);
    param_1[0x70] = (int)((float)param_1[0x70] + fStack_20);
    param_1[0x71] = (int)((float)uStack_1c + (float)param_1[0x71]);
    param_1[0x72] = (int)((float)param_1[0x72] + uStack_1c._4_4_);
    pfVar2 = _DAT_0112e3e4;
    param_1[0x7c] = (param_1[0x7c] + 1) % 3;
    uStack_1c = (double)*pfVar2;
    fVar6 = (float10)FUN_0048f7f6();
    fStack_10 = (float)((float10)_DAT_00d72550 *
                       (float10)uStack_1c * (float10)uStack_1c * (float10)_DAT_00d72550);
    if ((float10)fStack_10 <= fVar6) {
      iVar4 = *param_1;
    }
    else {
      FUN_00658dad(param_1 + (param_1[0x6f] + 0x20) * 3);
      FUN_004128d2(param_1 + 0x2f);
      FUN_00487dee(param_1 + 0x2f);
      pfVar2 = _DAT_0112e3e8;
      param_1[0x6f] = (param_1[0x6f] + 1) % 5;
      uStack_1c = (double)*pfVar2;
      fVar6 = (float10)FUN_0048f7f6();
      fStack_10 = (float)((float10)_DAT_00dce540 *
                         (float10)uStack_1c * (float10)uStack_1c * (float10)_DAT_00dce540);
      iVar4 = *param_1;
      if (fVar6 < (float10)fStack_10) {
        (**(code **)(iVar4 + 0x15c))();
        goto LAB_007d344d;
      }
    }
    (**(code **)(iVar4 + 0x160))();
  }
LAB_007d344d:
  cVar3 = (**(code **)(*param_1 + 0x14c))();
  if ((cVar3 == '\0') && (param_1 == piStack_14)) {
    iVar4 = (**(code **)(*param_1 + 0x28))();
    iVar4 = (**(code **)(**(int **)(iVar4 + 0x24) + 0x10))();
    if (iVar4 == _DAT_00e99820) {
      (**(code **)(*param_1 + 0x28))();
      FUN_0091d03d();
    }
    if (0.0 < (float)param_1[0x14]) {
      if ((((int *)param_1[4])[5] & 0x2000000U) == 0) {
        (**(code **)(*(int *)param_1[4] + 0xc4))(1);
        piVar1 = *(int **)(param_1[4] + 0x48);
        iVar4 = (**(code **)(*piVar1 + 0x54))(1);
        FUN_0044e15a(iVar4 + 0xc);
        uVar5 = (**(code **)(*piVar1 + 0x54))(1);
        FUN_0044e15a(uVar5);
        fStack_8 = fStack_28 - fStack_34;
        uStack_1c = (double)fStack_8;
        cVar3 = FUN_006d500d(fStack_8,0,_DAT_00d7277c);
        if (cVar3 == '\0') {
          fStack_8 = (float)param_1[0x17] / fStack_8;
        }
        else {
          fStack_8 = 0.0;
        }
        fVar6 = (float10)FUN_0050104d(fStack_8,0x3f800000);
        fStack_8 = (float)fVar6;
        fStack_c = (float)((float10)uStack_1c * (float10)_DAT_00e0d5e0 * (float10)_DAT_00d51240 *
                          ((float10)fStack_24 - (float10)fStack_30)) * (float)param_1[0x44];
        fVar6 = ((float10)fStack_2c - (float10)fStack_38) * (float10)_DAT_00e0d5e0 *
                (float10)_DAT_00d51240;
        fStack_10 = (float)(((float10)fStack_24 - (float10)fStack_30) * fVar6) *
                    (float)param_1[0x45];
        piStack_14 = (int *)((float)(fVar6 * (float10)uStack_1c) * (float)param_1[0x46]);
        fVar6 = (float10)FUN_007d095c(fStack_8);
        fStack_8 = (float)fVar6;
        FUN_007d230c(piStack_14,fStack_10,fStack_c,fStack_8);
        FUN_007d25d2(piStack_14,fStack_10,fStack_c,fStack_8);
      }
      else {
        FUN_007d0af4(_DAT_00d2b0ec,0x3f800000);
      }
    }
    param_1[0x93] = 0;
    param_1[0x94] = 0;
    param_1[0x95] = 0;
    param_1[0x2a] = 0;
    param_1[0x2b] = 0;
    param_1[0x2c] = 0;
    FUN_007d2a4d(param_2);
    FUN_007d27e0(param_2);
    param_2 = 1.0;
    cVar3 = (**(code **)(*param_1 + 0x1a8))();
    if (((cVar3 == '\x01') && ((char)param_1[0x92] == '\x01')) &&
       (iVar4 = (**(code **)(*param_1 + 0x58))(), *(float *)(iVar4 + 4) < 0.0)) {
      param_2 = *_DAT_0112e3f8;
    }
    *(undefined1 *)(param_1 + 0x92) = 0;
    fVar6 = (float10)(**(code **)(*_DAT_011d6a34 + 0x1c))();
    param_1[0xc] = (int)(float)((float10)(float)param_1[0x16] * (float10)param_2 * fVar6 +
                               (float10)(float)param_1[0xc]);
    *(undefined1 *)((int)param_1 + 0x249) = 1;
  }
  else {
    if (piStack_14 != (int *)0x0) {
      iVar4 = *param_1;
      uVar5 = (**(code **)(*piStack_14 + 0x158))();
      (**(code **)(iVar4 + 0x154))(uVar5);
    }
    cVar3 = (**(code **)(*param_1 + 0x14c))();
    if (cVar3 != '\0') {
      (**(code **)(*param_1 + 0x148))(0);
    }
    iVar4 = (**(code **)(*param_1 + 0x28))();
    piVar1 = *(int **)(iVar4 + 0x50);
    iVar4 = (**(code **)(*piVar1 + 0x20))();
    if (((iVar4 == _DAT_00e53a80) && (iVar4 = piVar1[0x3d], iVar4 != 0)) &&
       ((iVar4 = *(int *)(iVar4 + 4), iVar4 == 0 ||
        (cVar3 = (**(code **)(**(int **)(iVar4 + 0x4c) + 0x14c))(), cVar3 == '\0')))) {
      (**(code **)(*param_1 + 0x160))();
      FUN_007d3d5d();
    }
  }
  return;
}


