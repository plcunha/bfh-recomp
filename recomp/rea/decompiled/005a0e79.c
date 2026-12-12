// 005a0e79 FUN_005a0e79 [[005a0e79, 005a0ea4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_005a0e79(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e655b0)) {
    if ((param_2 == _DAT_00e655b4) && (param_1 != 0)) {
      param_1 = param_1 + 0x40;
    }
    else {
      param_1 = 0;
    }
  }
  return param_1;
}


