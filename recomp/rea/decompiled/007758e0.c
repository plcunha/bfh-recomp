// 007758e0 FUN_007758e0 [[007758e0, 007758e7]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_007758e0(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x24;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99834)) {
    if (param_2 == _DAT_00d3ab28) {
      if (iVar1 != 0) {
        return param_1 + -0x20;
      }
    }
    else if ((param_2 == _DAT_00d3ab60) && (iVar1 != 0)) {
      return param_1;
    }
    iVar1 = 0;
  }
  return iVar1;
}


