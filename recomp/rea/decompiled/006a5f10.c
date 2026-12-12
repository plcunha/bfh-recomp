// 006a5f10 FUN_006a5f10 [[006a5f10, 006a5f51]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006a5f10(int param_1,undefined4 param_2)

{
  char cVar1;
  
  if ((*(int *)(param_1 + 0x2cc) != 0) && (_DAT_0116f628 != (int *)0x0)) {
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if (cVar1 == '\0') {
      FUN_0087ebab();
    }
  }
  FUN_00725bef(param_2,1);
  return;
}


