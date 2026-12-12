// 007d09c1 FUN_007d09c1 [[007d09c1, 007d09e5]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d09c1(int param_1,uint param_2)

{
  if (*_DAT_0112e28c == 1) {
    param_2 = *(uint *)(param_1 + 100);
  }
  else {
    param_2 = -(uint)(*_DAT_0112e288 != 1) & param_2;
  }
  *(uint *)(param_1 + 0x68) = param_2;
  return;
}


