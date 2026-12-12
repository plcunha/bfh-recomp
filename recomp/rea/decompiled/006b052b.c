// 006b052b FUN_006b052b [[006b052b, 006b0535]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_006b052b(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = param_1 + -0x19c;
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e9958c)) {
    if (param_2 == _DAT_00e99878) {
      if (iVar1 != 0) {
        return param_1;
      }
    }
    else if (param_2 == _DAT_00e65558) {
      if (iVar1 != 0) {
        return param_1 + -0xf4;
      }
    }
    else if (param_2 == _DAT_00e995b8) {
      if (iVar1 != 0) {
        return param_1 + -4;
      }
    }
    else if ((param_2 == _DAT_00e9982c) && (iVar1 != 0)) {
      return param_1 + -8;
    }
    iVar1 = 0;
  }
  return iVar1;
}


