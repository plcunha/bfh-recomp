// 007758d8 FUN_007758d8 [[007758d8, 007758df]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_007758d8(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -4;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99834)) {
    if (param_2 == _DAT_00d3ab28) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if ((param_2 == _DAT_00d3ab60) && (iVar1 != 0)) {
      return param_1 + 0x20;
    }
    iVar1 = 0;
  }
  return iVar1;
}


