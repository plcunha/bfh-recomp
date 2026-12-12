// 0074e380 FUN_0074e380 [[0074e380, 0074e38a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0074e380(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -600;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e99570) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if ((param_2 == _DAT_00e65558) && (iVar1 != 0)) {
      return param_1 + -0x1b0;
    }
    iVar1 = 0;
  }
  return iVar1;
}


