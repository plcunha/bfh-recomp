// 00765417 FUN_00765417 [[00765417, 00765421]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00765417(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x370;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99568) {
      if (iVar1 != 0) {
        return param_1 + -0x128;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0x368;
      }
    }
    else if ((param_2 == 0x8c230) && (iVar1 != 0)) {
      return param_1;
    }
    iVar1 = 0;
  }
  return iVar1;
}


