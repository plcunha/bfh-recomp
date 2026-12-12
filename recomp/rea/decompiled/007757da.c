// 007757da FUN_007757da [[007757da, 00775816]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_007757da(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99598)) {
    if (param_2 == _DAT_00d3ab30) {
      if (param_1 != 0) {
        return param_1 + 4;
      }
    }
    else if ((param_2 == _DAT_00d3ab58) && (param_1 != 0)) {
      return param_1 + 0x18;
    }
    param_1 = 0;
  }
  return param_1;
}


