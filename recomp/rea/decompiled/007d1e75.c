// 007d1e75 FUN_007d1e75 [[007d1e75, 007d1f82]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __thiscall FUN_007d1e75(int *param_1,float *param_2)

{
  int *piVar1;
  float *pfVar2;
  undefined4 uVar3;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  piVar1 = (int *)(**(code **)(*param_1 + 0x17c))();
  pfVar2 = (float *)(**(code **)(*piVar1 + 0x40))();
  fStack_28 = *param_2 - *pfVar2;
  fStack_24 = param_2[1] - pfVar2[1];
  fStack_20 = param_2[2] - pfVar2[2];
  pfVar2 = &fStack_28;
  fStack_1c = 0.0;
  fStack_18 = 0.0;
  fStack_14 = 0.0;
  uVar3 = (**(code **)(*piVar1 + 0x80))(pfVar2);
  FUN_006cbcd1(uVar3,pfVar2);
  FUN_006d1dd6(_DAT_00e537d8);
  fStack_10 = 0.0;
  fStack_c = 0.0;
  fStack_8 = 0.0;
  uVar3 = (**(code **)(*piVar1 + 0x68))();
  FUN_006cbcd1(uVar3,&fStack_28);
  FUN_0044e15a(&fStack_10);
  FUN_006cbcd1(uVar3,&fStack_28);
  FUN_006d1dd6(_DAT_00e537d8);
  pfVar2 = (float *)(**(code **)(*piVar1 + 0x74))();
  fStack_28 = *pfVar2 + fStack_10;
  fStack_24 = pfVar2[1] + fStack_c;
  fStack_20 = pfVar2[2] + fStack_8;
  fStack_10 = fStack_28 + fStack_1c;
  fStack_c = fStack_24 + fStack_18;
  fStack_8 = fStack_20 + fStack_14;
  FUN_004128d2(&fStack_10);
  return param_1 + 0x56;
}


