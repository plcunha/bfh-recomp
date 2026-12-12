// 006a5b87 FUN_006a5b87 [[006a5b87, 006a5bed]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006a5b87(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e99878) {
      if (param_1 != 0) {
        return param_1 + 0x19c;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (param_1 != 0) {
        return param_1 + 0xa8;
      }
    }
    else if (param_2 == _DAT_00e995b8) {
      if (param_1 != 0) {
        return param_1 + 0x198;
      }
    }
    else if ((param_2 == _DAT_00e9982c) && (param_1 != 0)) {
      return param_1 + 0x194;
    }
    param_1 = 0;
  }
  return param_1;
}


