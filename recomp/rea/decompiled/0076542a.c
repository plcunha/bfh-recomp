// 0076542a FUN_0076542a [[0076542a, 00765434]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0076542a(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x248;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99568) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0x240;
      }
    }
    else if ((param_2 == 0x8c230) && (iVar1 != 0)) {
      return param_1 + 0x128;
    }
    iVar1 = 0;
  }
  return iVar1;
}


