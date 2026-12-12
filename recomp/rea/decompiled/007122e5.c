// 007122e5 FUN_007122e5 [[007122e5, 00712318]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_007122e5(int param_1,int param_2)

{
  if ((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e99598)) {
    if (((param_2 == _DAT_00d3a8d4) || (param_2 == _DAT_00d3a944)) && (param_1 != 0)) {
      param_1 = param_1 + 0x10;
    }
    else {
      param_1 = 0;
    }
  }
  return param_1;
}


