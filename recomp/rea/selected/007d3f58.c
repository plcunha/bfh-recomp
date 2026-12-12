// 007d3f58 FUN_007d3f58 [[007d3f58, 007d4181]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d3f58(int *param_1,float param_2,float param_3,float param_4,float param_5)

{
  float fVar1;
  int iVar2;
  float *pfVar3;
  float10 fVar4;
  undefined1 auStack_40 [12];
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
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar2 = (**(code **)(*param_1 + 0x34))();
    fStack_34 = (float)param_1[8] * param_5;
    fStack_30 = (float)param_1[9] * param_5;
    fStack_2c = (float)param_1[10] * param_5;
    pfVar3 = (float *)(**(code **)(*DAT_011d6a34 + 0x24))(auStack_40);
    fStack_28 = fStack_34 - *pfVar3;
    fStack_24 = fStack_30 - pfVar3[1];
    fStack_20 = fStack_2c - pfVar3[2];
    FUN_0048f7f6();
    fVar4 = (float10)_CIsqrt();
    fVar1 = ((float)param_1[0x14] * (float)_DAT_00d2afc0 * (float)fVar4) / (float)param_1[0x15];
    fStack_10 = 0.0;
    fStack_c = 0.0;
    fStack_8 = 0.0;
    FUN_0044e15a(&fStack_28);
    FUN_006cbd6c(iVar2);
    FUN_004975a8(fVar1 * param_4);
    fStack_10 = fStack_1c + 0.0;
    fStack_c = fStack_18 + 0.0;
    fStack_8 = fStack_14 + 0.0;
    FUN_004128d2(&fStack_28);
    FUN_006cbd6c(iVar2 + 0x10);
    FUN_004975a8(fVar1 * param_3);
    fStack_10 = fStack_10 + fStack_1c;
    fStack_c = fStack_18 + fStack_c;
    fStack_8 = fStack_14 + fStack_8;
    FUN_004128d2(&fStack_28);
    FUN_006cbd6c(iVar2 + 0x20);
    FUN_004975a8(fVar1 * param_2);
    fStack_10 = fStack_10 + fStack_1c;
    fStack_c = fStack_18 + fStack_c;
    fStack_8 = fStack_14 + fStack_8;
    FUN_004f8266(_DAT_00d2b114);
    if (0.0 <= (float)param_1[8]) {
      fVar4 = (float10)FUN_0050104d(fStack_10,param_1[8]);
    }
    else {
      fVar4 = (float10)FUN_004873c3(fStack_10,param_1[8]);
    }
    fStack_10 = (float)fVar4;
    if (0.0 <= (float)param_1[9]) {
      fVar4 = (float10)FUN_0050104d(fStack_c,param_1[9]);
    }
    else {
      fVar4 = (float10)FUN_004873c3(fStack_c,param_1[9]);
    }
    fStack_c = (float)fVar4;
    if (0.0 <= (float)param_1[10]) {
      fVar4 = (float10)FUN_0050104d(fStack_8,param_1[10]);
    }
    else {
      fVar4 = (float10)FUN_004873c3(fStack_8,param_1[10]);
    }
    fStack_8 = (float)_DAT_00d43d18;
    fStack_10 = fStack_10 * fStack_8;
    fStack_c = fStack_c * fStack_8;
    fStack_8 = fStack_8 * (float)fVar4;
    (**(code **)(*param_1 + 0x7c))(&fStack_10);
  }
  return;
}


