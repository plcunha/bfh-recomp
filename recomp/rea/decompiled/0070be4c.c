// 0070be4c FUN_0070be4c [[0070be4c, 0070be8b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 FUN_0070be4c(void)

{
  int *piVar1;
  int iVar2;
  float10 fVar3;
  
  piVar1 = (int *)FUN_0070bbab();
  if (piVar1 != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0070be60. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar3 = (float10)(**(code **)(*piVar1 + 0xa4))();
    return fVar3;
  }
  iVar2 = FUN_0091cb47();
  iVar2 = (**(code **)(**(int **)(iVar2 + 0x24) + 0x10))();
  if (iVar2 == _DAT_00e9966c) {
    fVar3 = (float10)FUN_006f5502();
    return fVar3;
  }
  return (float10)0;
}


