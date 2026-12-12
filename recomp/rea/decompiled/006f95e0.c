// 006f95e0 FUN_006f95e0 [[006f95e0, 006f9642]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006f95e0(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99574) {
      if (param_1 != 0) {
        return param_1 + 0x74;
      }
    }
    else if (param_2 == _DAT_00e9987c) {
      if (param_1 != 0) {
        return param_1 + 0x2a4;
      }
    }
    else if (param_2 == _DAT_00e99568) {
      if (param_1 != 0) {
        return param_1 + 0x248;
      }
    }
    else if ((param_2 == _DAT_00e65558) && (param_1 != 0)) {
      return param_1 + 8;
    }
    param_1 = 0;
  }
  return param_1;
}


