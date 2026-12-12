// 007d4552 FUN_007d4552 [[007d4552, 007d47a2]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d4552(int *param_1,float param_2)

{
  float *pfVar1;
  int iVar2;
  char cVar3;
  undefined4 uVar4;
  float10 fVar5;
  float fStack_3c;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  int *piStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    fVar5 = (float10)FUN_0048f7f6();
    fStack_8 = (float)fVar5;
    if ((float)_DAT_00d449c0 < fStack_8) {
      fVar5 = (float10)_CIsqrt();
      fStack_8 = (float)_DAT_00d2b180 / (float)fVar5;
      FUN_004975a8(fStack_8);
    }
    pfVar1 = (float *)(param_1 + 0x31);
    fVar5 = (float10)FUN_0048f7f6();
    if ((float10)_DAT_00e56e08 < fVar5) {
      *pfVar1 = 0.0;
      param_1[0x32] = 0;
      param_1[0x33] = 0;
    }
    piStack_c = param_1 + 0xe;
    (**(code **)(*param_1 + 0x60))(piStack_c);
    FUN_0044e15a(param_1 + 8);
    fStack_24 = (float)param_1[0xb] + *pfVar1;
    fStack_20 = (float)param_1[0x32] + (float)param_1[0xc];
    fStack_1c = (float)param_1[0x33] + (float)param_1[0xd];
    fStack_30 = fStack_24 * param_2;
    fStack_2c = fStack_20 * param_2;
    fStack_28 = fStack_1c * param_2;
    (**(code **)(*param_1 + 0x60))(&fStack_30);
    fVar5 = (float10)FUN_0050104d(param_1[0x17],0x3f800000);
    fStack_8 = (float)fVar5;
    if ((float)_DAT_00d78bc8 < fStack_8) {
      fVar5 = (float10)FUN_004873c3(fStack_8,_DAT_00d2b088);
      fStack_8 = (float)fVar5;
    }
    fStack_8 = *_DAT_0112e4ac * fStack_8 + (1.0 - fStack_8) * *_DAT_0112e4a8;
    FUN_004975a8(fStack_8);
    fStack_24 = (float)param_1[8] + fStack_3c;
    fStack_20 = (float)param_1[9] + fStack_38;
    fStack_1c = (float)param_1[10] + fStack_34;
    fStack_34 = (float)_DAT_00d2b030;
    fStack_3c = fStack_24 * fStack_34;
    fStack_38 = fStack_20 * fStack_34;
    fStack_34 = fStack_34 * fStack_1c;
    FUN_004128d2(&fStack_3c);
    (**(code **)(*param_1 + 0xe4))();
    uVar4 = FUN_0091cb47();
    FUN_00658aed(uVar4);
    cVar3 = FUN_00658005(uVar4);
    if (cVar3 != '\0') {
      uVar4 = (**(code **)(*param_1 + 0xd8))();
      FUN_00487dee(uVar4);
    }
    uVar4 = (**(code **)(*param_1 + 0x40))();
    FUN_0044e15a(uVar4);
    fStack_24 = (float)param_1[0x11] * param_2;
    fStack_20 = (float)param_1[0x12] * param_2;
    fStack_1c = (float)param_1[0x13] * param_2;
    fStack_18 = fStack_24 + fStack_18;
    fStack_14 = fStack_14 + fStack_20;
    fStack_10 = fStack_10 + fStack_1c;
    (**(code **)(*param_1 + 0x44))(&fStack_18);
    iVar2 = param_1[0x27];
    if (0 < iVar2) {
      param_1[0x27] = iVar2 + -1;
    }
    iVar2 = param_1[0x29];
    if (0 < iVar2) {
      param_1[0x29] = iVar2 + -1;
    }
    param_1[0xb] = 0;
    param_1[0xc] = 0;
    param_1[0xd] = 0;
    *pfVar1 = 0.0;
    param_1[0x32] = 0;
    param_1[0x33] = 0;
    *piStack_c = 0;
    piStack_c[1] = 0;
    piStack_c[2] = 0;
  }
  return;
}


