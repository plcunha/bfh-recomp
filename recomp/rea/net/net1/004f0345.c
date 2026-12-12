// 004f0345 FUN_004f0345 [[004f0345, 004f0372]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_004f0345(int param_1,int param_2)

{
  if ((param_2 != DAT_00e78f80) && (param_2 != _DAT_00d3a700)) {
    if ((param_2 == _DAT_00d3a704) && (param_1 != 0)) {
      param_1 = param_1 + 0xa8;
    }
    else {
      param_1 = 0;
    }
  }
  return param_1;
}


