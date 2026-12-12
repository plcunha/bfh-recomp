// 0079e676 FUN_0079e676 [[0079e676, 0079e694]]

undefined4 FUN_0079e676(void)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  
  iVar1 = FUN_0079e287();
  if (iVar1 == 0) {
    return 0xffffffff;
  }
  piVar2 = (int *)FUN_0079e287();
                    /* WARNING: Could not recover jumptable at 0x0079e692. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar3 = (**(code **)(*piVar2 + 0x60))();
  return uVar3;
}


