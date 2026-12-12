// 006f2ad3 FUN_006f2ad3 [[006f2ad3, 006f2add]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006f2ad3(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x198;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0xf0;
      }
    }
    else if (param_2 == _DAT_00e995bc) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if (param_2 == _DAT_00e995b4) {
      if (iVar1 != 0) {
        return param_1 + 0x28;
      }
    }
    else if (param_2 == _DAT_00e997f8) {
      if (iVar1 != 0) {
        return param_1 + 0x2c;
      }
    }
    else if ((param_2 == _DAT_00d3aa50) && (iVar1 != 0)) {
      return param_1 + 0x30;
    }
    iVar1 = 0;
  }
  return iVar1;
}


