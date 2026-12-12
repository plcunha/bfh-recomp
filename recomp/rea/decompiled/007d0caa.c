// 007d0caa FUN_007d0caa [[007d0caa, 007d0d29]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d0caa(int *param_1)

{
  undefined4 uVar1;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  uVar1 = (**(code **)(*param_1 + 0x40))();
  FUN_0044e15a(uVar1);
  fStack_10 = fStack_28 - (float)param_1[0x1b];
  fStack_c = fStack_24 - (float)param_1[0x1c];
  fStack_8 = fStack_20 - (float)param_1[0x1d];
  fStack_14 = (float)_DAT_00d43d18;
  fStack_1c = fStack_10 * fStack_14;
  fStack_18 = fStack_c * fStack_14;
  fStack_14 = fStack_14 * fStack_8;
  FUN_006d1dd6(_DAT_00e537d8);
  FUN_004128d2(&fStack_1c);
  FUN_004128d2(&fStack_28);
  return;
}


