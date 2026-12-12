// 006e9b61 FUN_006e9b61 [[006e9b61, 006e9ba1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006e9b61(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e65558) {
      if (param_1 != 0) {
        return param_1 + 0xa8;
      }
    }
    else if ((param_2 == _DAT_00e997fc) && (param_1 != 0)) {
      return param_1 + 0x194;
    }
    param_1 = 0;
  }
  return param_1;
}


