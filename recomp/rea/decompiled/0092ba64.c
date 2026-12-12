// 0092ba64 FUN_0092ba64 [[0092ba64, 0092ba70]]

void FUN_0092ba64(void)

{
  int iVar1;
  
  iVar1 = FUN_0091cb47();
                    /* WARNING: Could not recover jumptable at 0x0092ba6e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(**(int **)(iVar1 + 0x24) + 0x34))();
  return;
}


