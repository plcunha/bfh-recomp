// 0079f6e9 FUN_0079f6e9 [[0079f6e9, 0079f73c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0079f6e9(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e995b4) {
      if (param_1 != 0) {
        return param_1 + 0x170;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (param_1 != 0) {
        return param_1 + 0xa8;
      }
    }
    else if ((param_2 == _DAT_00d3ab20) && (param_1 != 0)) {
      return param_1 + 0x174;
    }
    param_1 = 0;
  }
  return param_1;
}


