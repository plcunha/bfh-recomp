// 00765313 FUN_00765313 [[00765313, 00765364]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00765313(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99568) {
      if (param_1 != 0) {
        return param_1 + 0x248;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (param_1 != 0) {
        return param_1 + 8;
      }
    }
    else if ((param_2 == 0x8c230) && (param_1 != 0)) {
      return param_1 + 0x370;
    }
    param_1 = 0;
  }
  return param_1;
}


