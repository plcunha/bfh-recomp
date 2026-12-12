// 00723e56 FUN_00723e56 [[00723e56, 00723eae]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * __thiscall FUN_00723e56(int param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined1 auStack_10 [12];
  
  *param_2 = 0;
  param_2[1] = 0;
  param_2[2] = 0;
  if (*(int *)(param_1 + 0x130) == 0) {
    uVar1 = (**(code **)(*(int *)(param_1 + -0x19c) + 0x60))();
    FUN_004128d2(uVar1);
    param_2[1] = (float)param_2[1] - (float)_DAT_00d2b090;
  }
  else {
    uVar1 = FUN_0087bd25(auStack_10);
    FUN_004128d2(uVar1);
  }
  return param_2;
}


