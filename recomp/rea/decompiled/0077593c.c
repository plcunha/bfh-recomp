// 0077593c FUN_0077593c [[0077593c, 00775951]]

int __fastcall FUN_0077593c(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x28) = *(int *)(param_1 + 0x28) + -1;
  iVar1 = *(int *)(param_1 + 0x28);
  if (iVar1 == 0) {
    FUN_0077591c(1);
  }
  return iVar1;
}


