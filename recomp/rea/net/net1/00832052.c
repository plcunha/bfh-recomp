// 00832052 FUN_00832052 [[00832052, 00832081]]

void FUN_00832052(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = FUN_00831efc(param_1,*(int *)(param_1 + 4),param_2);
  FUN_00831f3a(1);
  *(int *)(param_1 + 4) = iVar1;
  **(int **)(iVar1 + 4) = iVar1;
  return;
}


