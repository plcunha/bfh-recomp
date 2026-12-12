// 006f29b0 FUN_006f29b0 [[006f29b0, 006f2a29]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006f29b0(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e65558) {
      if (param_1 != 0) {
        return param_1 + 0xa8;
      }
    }
    else if (param_2 == _DAT_00e995bc) {
      if (param_1 != 0) {
        return param_1 + 0x198;
      }
    }
    else if (param_2 == _DAT_00e995b4) {
      if (param_1 != 0) {
        return param_1 + 0x1c0;
      }
    }
    else if (param_2 == _DAT_00e997f8) {
      if (param_1 != 0) {
        return param_1 + 0x1c4;
      }
    }
    else if ((param_2 == _DAT_00d3aa50) && (param_1 != 0)) {
      return param_1 + 0x1c8;
    }
    param_1 = 0;
  }
  return param_1;
}


