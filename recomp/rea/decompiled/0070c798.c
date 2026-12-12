// 0070c798 FUN_0070c798 [[0070c798, 0070c7cb]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0070c798(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99598)) {
    if (((param_2 == _DAT_00d3a8d4) || (param_2 == _DAT_00d3a934)) && (param_1 != 0)) {
      param_1 = param_1 + 0x10;
    }
    else {
      param_1 = 0;
    }
  }
  return param_1;
}


