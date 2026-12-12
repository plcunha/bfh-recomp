// 00775828 FUN_00775828 [[00775828, 0077582f]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_00775828(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -4;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99598)) {
    if (param_2 == _DAT_00d3ab30) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if ((param_2 == _DAT_00d3ab58) && (iVar1 != 0)) {
      return param_1 + 0x14;
    }
    iVar1 = 0;
  }
  return iVar1;
}


