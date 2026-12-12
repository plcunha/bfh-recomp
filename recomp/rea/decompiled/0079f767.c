// 0079f767 FUN_0079f767 [[0079f767, 0079f771]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0079f767(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x174;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e995b4) {
      if (iVar1 != 0) {
        return param_1 + -4;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0xcc;
      }
    }
    else if ((param_2 == _DAT_00d3ab20) && (iVar1 != 0)) {
      return param_1;
    }
    iVar1 = 0;
  }
  return iVar1;
}


