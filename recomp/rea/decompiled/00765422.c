// 00765422 FUN_00765422 [[00765422, 00765429]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00765422(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x74;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99568) {
      if (iVar1 != 0) {
        return param_1 + 0x1d4;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0x6c;
      }
    }
    else if ((param_2 == 0x8c230) && (iVar1 != 0)) {
      return param_1 + 0x2fc;
    }
    iVar1 = 0;
  }
  return iVar1;
}


