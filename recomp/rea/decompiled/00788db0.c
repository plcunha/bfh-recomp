// 00788db0 FUN_00788db0 [[00788db0, 00788dc1]]

void FUN_00788db0(void)

{
  int iVar1;
  
  iVar1 = FUN_007887e5();
  if ((int *)(iVar1 + 0x68) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00788dbe. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(*(int *)(iVar1 + 0x68) + 0x14))();
    return;
  }
  return;
}


