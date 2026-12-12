// 00775881 FUN_00775881 [[00775881, 007758bd]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00775881(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99834)) {
    if (param_2 == _DAT_00d3ab28) {
      if (param_1 != 0) {
        return param_1 + 4;
      }
    }
    else if ((param_2 == _DAT_00d3ab60) && (param_1 != 0)) {
      return param_1 + 0x24;
    }
    param_1 = 0;
  }
  return param_1;
}


