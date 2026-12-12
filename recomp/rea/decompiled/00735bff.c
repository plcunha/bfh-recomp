// 00735bff FUN_00735bff [[00735bff, 00735c34]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __thiscall FUN_00735bff(uint param_1,int param_2)

{
  if (param_2 != _DAT_00e78f80) {
    if (param_2 == _DAT_00e655b4) {
      if (param_1 == 0) {
        param_1 = 0;
      }
      else {
        param_1 = param_1 + 0x40;
      }
    }
    else {
      param_1 = ~-(uint)(param_2 != _DAT_00e655b0) & param_1;
    }
  }
  return param_1;
}


