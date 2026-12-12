// 00788cf7 FUN_00788cf7 [[00788cf7, 00788d1c]]

void __thiscall FUN_00788cf7(int param_1,undefined4 param_2,undefined4 param_3)

{
  char cVar1;
  
  FUN_007887e5();
  cVar1 = FUN_007975dc(param_2,param_3);
  if (cVar1 != '\0') {
    *(uint *)(param_1 + 0x5c) = *(uint *)(param_1 + 0x5c) | 0x20;
  }
  return;
}


