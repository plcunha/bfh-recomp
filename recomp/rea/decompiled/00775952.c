// 00775952 FUN_00775952 [[00775952, 00775959]]

int __fastcall FUN_00775952(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x24) = *(int *)(param_1 + 0x24) + -1;
  iVar1 = *(int *)(param_1 + 0x24);
  if (iVar1 == 0) {
    FUN_0077591c(1);
  }
  return iVar1;
}


