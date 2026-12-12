// 00788d9c FUN_00788d9c [[00788d9c, 00788daf]]

undefined4 FUN_00788d9c(void)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = FUN_007887e5();
  if ((int *)(iVar1 + 0x68) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00788daa. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (**(code **)(*(int *)(iVar1 + 0x68) + 0x10))();
    return uVar2;
  }
  return 0;
}


