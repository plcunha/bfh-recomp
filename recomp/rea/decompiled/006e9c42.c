// 006e9c42 FUN_006e9c42 [[006e9c42, 006e9c4c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006e9c42(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x194;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0xec;
      }
    }
    else if ((param_2 == _DAT_00e997fc) && (iVar1 != 0)) {
      return param_1;
    }
    iVar1 = 0;
  }
  return iVar1;
}


