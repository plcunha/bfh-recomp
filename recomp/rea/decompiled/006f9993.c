// 006f9993 FUN_006f9993 [[006f9993, 006f999a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006f9993(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x74;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99564)) {
    if (param_2 == _DAT_00e99574) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if (param_2 == _DAT_00e9987c) {
      if (iVar1 != 0) {
        return param_1 + 0x230;
      }
    }
    else if (param_2 == _DAT_00e99568) {
      if (iVar1 != 0) {
        return param_1 + 0x1d4;
      }
    }
    else if ((param_2 == _DAT_00e65558) && (iVar1 != 0)) {
      return param_1 + -0x6c;
    }
    iVar1 = 0;
  }
  return iVar1;
}


