// 0092ba71 FUN_0092ba71 [[0092ba71, 0092ba7d]]

void FUN_0092ba71(void)

{
  int iVar1;
  
  iVar1 = FUN_0091cb47();
                    /* WARNING: Could not recover jumptable at 0x0092ba7b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(**(int **)(iVar1 + 0x24) + 0x38))();
  return;
}


