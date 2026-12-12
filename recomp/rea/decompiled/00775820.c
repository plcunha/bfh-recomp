// 00775820 FUN_00775820 [[00775820, 00775827]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00775820(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x18;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99598)) {
    if (param_2 == _DAT_00d3ab30) {
      if (iVar1 != 0) {
        return param_1 + -0x14;
      }
    }
    else if ((param_2 == _DAT_00d3ab58) && (iVar1 != 0)) {
      return param_1;
    }
    iVar1 = 0;
  }
  return iVar1;
}


