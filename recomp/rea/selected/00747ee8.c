// 00747ee8 FUN_00747ee8 [[00747ee8, 00747f1b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00747ee8(int param_1,float param_2,int param_3)

{
  undefined4 uStack_8;
  
  uStack_8 = param_2;
  if (param_2 < _DAT_00d2b098) {
    uStack_8 = _DAT_00d7277c;
  }
  *(float *)(param_1 + 0x3b0 + param_3 * 4) = uStack_8;
  return;
}


